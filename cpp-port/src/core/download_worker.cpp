#include "download_worker.h"
#include "sources.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QSet>

#include <algorithm>
#include <stdexcept>

namespace osu {
namespace {

QString levelName(LogLevel level)
{
    switch (level) {
    case LogLevel::Debug: return QStringLiteral("DEBUG");
    case LogLevel::Info: return QStringLiteral("INFO");
    case LogLevel::Warning: return QStringLiteral("WARNING");
    case LogLevel::Error: return QStringLiteral("ERROR");
    case LogLevel::Success: return QStringLiteral("OK");
    case LogLevel::Skip: return QStringLiteral("SKIP");
    }
    return {};
}

QString reserveCollectionFolder(const QDir &output, const QString &name)
{
    auto candidate = name;
    for (int suffix = 1; ; ++suffix) {
        const auto path = output.filePath(candidate);
        if (output.mkdir(candidate)) {
            return path;
        }
        const QFileInfo entry(path);
        if (!entry.exists() && !entry.isSymLink()) {
            throw std::runtime_error(QStringLiteral("Could not create collection folder: %1").arg(path).toStdString());
        }
        candidate = QStringLiteral("%1 (%2)").arg(name).arg(suffix);
    }
}

}

DownloadWorker::DownloadWorker(DownloadRequest request, QObject *parent)
    : QThread(parent), request_(std::move(request))
{
}

bool DownloadWorker::togglePause()
{
    const std::lock_guard lock(mutex_);
    if (stopped_) {
        return false;
    }
    paused_ = !paused_;
    resumed_.notify_one();
    return paused_;
}

void DownloadWorker::stopAfterCurrent()
{
    {
        const std::lock_guard lock(mutex_);
        stopped_ = true;
    }
    resumed_.notify_one();
}

void DownloadWorker::shutDown()
{
    shuttingDown_ = true;
    stopAfterCurrent();
}

bool DownloadWorker::awaitNextJob()
{
    std::unique_lock lock(mutex_);
    resumed_.wait(lock, [this] { return !paused_ || stopped_; });
    return !stopped_;
}

void DownloadWorker::run()
{
    const auto &request = request_;
    QFile logFile(QStringLiteral("logs/downloader.log"));
    const bool logOpen = QDir().mkpath(QStringLiteral("logs")) && logFile.open(QIODevice::WriteOnly | QIODevice::Append);
    const auto log = [this, &logFile, logOpen](LogLevel level, const QString &message) {
        if (logOpen) {
            const auto time = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
            const auto line = QStringLiteral("%1 [%2] %3\n").arg(time, levelName(level), message);
            logFile.write(line.toUtf8());
            logFile.flush();
        }
        emit logReceived(level, message);
    };
    const auto recordError = [this, &log](const QString &message) {
        ++summary_.errors;
        log(LogLevel::Error, message);
        emit statsChanged(summary_.ok, summary_.errors);
    };

    try {
        auto queue = request.resumeQueue;
        if (!queue.hasWork()) {
            queue.outputDir = QDir(request.config.outputDir).absolutePath();
            queue.collectionIds = request.collectionIds;
            queue.createCollectionCopy = request.createCollectionCopy;
            auto direct = readBeatmapIds(request.linksFile);
            direct.append(parseBeatmapIds(request.pastedLinks));
            direct.removeDuplicates();
            for (const auto &id : direct) {
                queue.jobs.append({id, queue.outputDir});
            }
            if (!queue.hasWork()) {
                summary_.emptyInput = true;
                return;
            }
        }

        summary_.folder = queue.outputDir;
        summary_.ok = queue.ok;
        summary_.skipped = queue.skipped;
        summary_.remaining = queue;
        emit statsChanged(summary_.ok, summary_.errors);
        auto config = request.config;
        config.outputDir = queue.outputDir;
        BeatmapDownloader downloader(config, log, [this] { return stopping(); },
                                     [this] { return shuttingDown_.load(); });
        DownloadQueue remaining;
        remaining.outputDir = queue.outputDir;
        remaining.createCollectionCopy = queue.createCollectionCopy;
        qsizetype collectionIndex = 0;
        for (; collectionIndex < queue.collectionIds.size(); ++collectionIndex) {
            if (!awaitNextJob()) {
                break;
            }
            const auto &id = queue.collectionIds[collectionIndex];
            try {
                const auto collection = downloader.fetchCollection(id);
                const QDir output(queue.outputDir);
                const auto name = collectionFolderName(collection.name, id);
                const auto folder = queue.createCollectionCopy && !collection.ids.isEmpty()
                    ? reserveCollectionFolder(output, name) : output.filePath(name);
                log(LogLevel::Info, QStringLiteral("[collector] %1: %2 -> %3").arg(id, collection.name, folder));
                for (const auto &beatmapId : collection.ids) {
                    queue.jobs.append({beatmapId, folder});
                }
                if (collection.ids.isEmpty()) {
                    log(LogLevel::Warning, QStringLiteral("Collection %1: no beatmapsets found.").arg(id));
                }
            } catch (const std::exception &error) {
                if (stopping()) {
                    break;
                }
                remaining.collectionIds.append(id);
                recordError(QStringLiteral("Collection %1: %2").arg(id, QString::fromUtf8(error.what())));
            }
        }
        remaining.collectionIds.append(queue.collectionIds.sliced(collectionIndex));

        QList<DownloadJob> pending;
        QHash<QString, QSet<QString>> seen;
        qsizetype checked = 0;
        for (; checked < queue.jobs.size(); ++checked) {
            if (!awaitNextJob()) {
                break;
            }
            const auto &job = queue.jobs[checked];
            auto folderKey = QDir::cleanPath(job.folder);
#ifdef Q_OS_WIN
            folderKey = folderKey.toCaseFolded();
#endif
            auto &ids = seen[folderKey];
            if (ids.contains(job.id)) {
                continue;
            }
            const auto archive = downloader.existingArchive(job.id, job.folder);
            if (stopping()) {
                break;
            }
            ids.insert(job.id);
            if (archive.isEmpty()) {
                pending.append(job);
            } else {
                ++summary_.skipped;
                log(LogLevel::Skip, QStringLiteral("SKIP (already exists)  %1 -> %2").arg(job.id, archive));
            }
        }

        log(LogLevel::Info, QStringLiteral("Beatmapsets to download: %1").arg(pending.size()));
        qsizetype i = 0;
        for (; i < pending.size(); ++i) {
            if (!awaitNextJob()) {
                break;
            }
            const auto &job = pending[i];
            const auto position = QStringLiteral("[%1/%2]").arg(i + 1).arg(pending.size());
            log(LogLevel::Info, QStringLiteral("%1 %2").arg(position, job.id));
            const auto prefix = QStringLiteral("%1 %2.osz  ").arg(position, job.id);
            int previous = -1;
            if (job.folder != queue.outputDir) {
                summary_.folder = job.folder;
            }
            try {
                const auto result = downloader.download(job.id, job.folder, [&](qint64 received, qint64 total) {
                    const auto fraction = std::clamp(double(received) / double(total), 0.0, 1.0);
                    const int percent = int(fraction * 100);
                    if (percent != previous) {
                        previous = percent;
                        emit progressChanged((i + fraction) / pending.size() * 100,
                                             prefix + QString::number(percent) + u'%');
                    }
                });
                if (result.outcome == DownloadResult::Outcome::Interrupted) {
                    break;
                }
                if (result.outcome == DownloadResult::Outcome::Downloaded) {
                    ++summary_.ok;
                    log(LogLevel::Success, QStringLiteral("%1  %2 -> %3").arg(request.successWord, job.id, result.path));
                    emit statsChanged(summary_.ok, summary_.errors);
                } else {
                    remaining.jobs.append(job);
                    recordError(QStringLiteral("%1  %2: %3").arg(request.errorWord, job.id, result.reason));
                }
            } catch (const std::exception &error) {
                remaining.jobs.append(job);
                recordError(QStringLiteral("%1  %2: %3").arg(request.errorWord, job.id, QString::fromUtf8(error.what())));
            }
            emit progressChanged(double(i + 1) / pending.size() * 100,
                                 QStringLiteral("%1 %2").arg(position, request.progressDone));
        }
        remaining.jobs.append(pending.sliced(i));
        remaining.jobs.append(queue.jobs.sliced(checked));
        summary_.completed = !stopping();
        if (stopping()) {
            log(LogLevel::Warning, QStringLiteral("Stopped by user."));
        } else if (pending.isEmpty() && summary_.skipped > 0) {
            emit progressChanged(100, request.progressDone);
        }
        remaining.ok = summary_.ok;
        remaining.skipped = summary_.skipped;
        remaining.retryErrorsOnly = summary_.completed;
        summary_.remaining = std::move(remaining);
    } catch (const std::exception &error) {
        summary_.remaining.retryErrorsOnly = !stopping();
        recordError(QStringLiteral("Download error: %1").arg(QString::fromUtf8(error.what())));
    }
}

}

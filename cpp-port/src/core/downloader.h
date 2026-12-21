#pragma once

#include <QStringList>

#include <functional>
#include <memory>

namespace osu {

enum class LogLevel { Debug, Info, Warning, Error, Success, Skip };
using LogSink = std::function<void(LogLevel, const QString &)>;
using CancelCheck = std::function<bool()>;
using DownloadProgress = std::function<void(qint64, qint64)>;

struct DownloadConfig {
    QString outputDir;
    QString proxy;
    QString mirror = QStringLiteral("direct");
    int timeoutSeconds = 20;
    int retries = 3;
};

struct Collection {
    QString name;
    QStringList ids;
};

struct DownloadResult {
    enum class Outcome { Downloaded, Failed, Interrupted };
    Outcome outcome;
    QString path;
    QString reason;
};

QStringList mirrorNames();
void ensureFolder(const QString &path);

class BeatmapDownloader {
public:
    BeatmapDownloader(DownloadConfig config, LogSink log, CancelCheck stopping, CancelCheck shuttingDown);
    ~BeatmapDownloader();
    QString existingArchive(const QString &id, const QString &folder) const;
    Collection fetchCollection(const QString &id);
    DownloadResult download(const QString &id, const QString &folder, const DownloadProgress &progress);

private:
    struct Http;
    std::unique_ptr<Http> http_;
    DownloadConfig config_;
    LogSink log_;
    CancelCheck stopping_;
    CancelCheck shuttingDown_;
};

}

#include "download_queue.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>

#include <algorithm>

namespace osu {
namespace {

using namespace Qt::StringLiterals;

QString queuePath()
{
    return QDir(QCoreApplication::applicationDirPath()).filePath(u"download-queue.json"_s);
}

bool validId(const QString &id)
{
    static const QRegularExpression digits(u"\\A[0-9]+\\z"_s);
    return digits.match(id).hasMatch();
}

}

DownloadQueue loadDownloadQueue()
{
    QFile file(queuePath());
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    const auto json = QJsonDocument::fromJson(file.readAll()).object();
    DownloadQueue queue;
    queue.outputDir = json.value(u"output_dir"_s).toString();
    if (!QDir::isAbsolutePath(queue.outputDir)) {
        return {};
    }
    for (const auto &entry : json.value(u"jobs"_s).toArray()) {
        const auto object = entry.toObject();
        const auto id = object.value(u"id"_s).toString();
        const auto folder = object.value(u"folder"_s).toString();
        if (validId(id) && QDir::isAbsolutePath(folder)) {
            queue.jobs.append({id, folder});
        }
    }
    for (const auto &entry : json.value(u"collections"_s).toArray()) {
        const auto id = entry.toString();
        if (validId(id) && id != u"0"_s) {
            queue.collectionIds.append(id);
        }
    }
    queue.collectionIds.removeDuplicates();
    queue.ok = std::max(0, json.value(u"ok"_s).toInt());
    queue.skipped = std::max(0, json.value(u"skipped"_s).toInt());
    queue.createCollectionCopy = json.value(u"create_collection_copy"_s).toBool();
    queue.retryErrorsOnly = json.value(u"retry_errors_only"_s).toBool();
    return queue;
}

bool saveDownloadQueue(const DownloadQueue &queue)
{
    const auto path = queuePath();
    if (!queue.hasWork()) {
        return !QFile::exists(path) || QFile::remove(path);
    }
    QJsonArray jobs;
    for (const auto &job : queue.jobs) {
        jobs.append(QJsonObject{{u"id"_s, job.id}, {u"folder"_s, job.folder}});
    }
    QJsonArray collections;
    for (const auto &id : queue.collectionIds) {
        collections.append(id);
    }
    const auto data = QJsonDocument(QJsonObject{
        {u"output_dir"_s, queue.outputDir}, {u"jobs"_s, jobs}, {u"collections"_s, collections},
        {u"ok"_s, queue.ok}, {u"skipped"_s, queue.skipped}, {u"retry_errors_only"_s, queue.retryErrorsOnly},
        {u"create_collection_copy"_s, queue.createCollectionCopy}
    }).toJson();
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size() && file.commit();
}

}

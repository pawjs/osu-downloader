#pragma once

#include <QStringList>

namespace osu {

struct DownloadJob {
    QString id;
    QString folder;
};

struct DownloadQueue {
    QString outputDir;
    QList<DownloadJob> jobs;
    QStringList collectionIds;
    int ok = 0;
    int skipped = 0;
    bool createCollectionCopy = false;
    bool retryErrorsOnly = false;

    bool hasWork() const { return !jobs.isEmpty() || !collectionIds.isEmpty(); }
};

DownloadQueue loadDownloadQueue();
bool saveDownloadQueue(const DownloadQueue &queue);

}

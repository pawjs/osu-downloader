#pragma once

#include "download_queue.h"
#include "downloader.h"

#include <QThread>

#include <atomic>
#include <condition_variable>
#include <mutex>

namespace osu {

struct DownloadRequest {
    DownloadConfig config;
    QString linksFile;
    QString pastedLinks;
    QStringList collectionIds;
    bool createCollectionCopy = false;
    DownloadQueue resumeQueue;
    QString successWord;
    QString errorWord;
    QString progressDone;
};

struct DownloadSummary {
    int ok = 0;
    int errors = 0;
    int skipped = 0;
    bool completed = false;
    bool emptyInput = false;
    QString folder;
    DownloadQueue remaining;
};

class DownloadWorker final : public QThread {
    Q_OBJECT

public:
    explicit DownloadWorker(DownloadRequest request, QObject *parent = nullptr);
    bool togglePause();
    void stopAfterCurrent();
    void shutDown();
    const DownloadSummary &summary() const { return summary_; }

signals:
    void logReceived(osu::LogLevel level, const QString &message);
    void statsChanged(int ok, int errors);
    void progressChanged(double percent, const QString &text);

private:
    void run() override;
    bool awaitNextJob();
    bool stopping() const { return stopped_.load(); }

    DownloadRequest request_;
    DownloadSummary summary_;
    std::mutex mutex_;
    std::condition_variable resumed_;
    bool paused_ = false;
    std::atomic_bool stopped_{false};
    std::atomic_bool shuttingDown_{false};
};

}

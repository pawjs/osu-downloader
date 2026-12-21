#pragma once

#include "dialogs.h"
#include "settings.h"
#include "../core/download_worker.h"

#include <QImage>
#include <QPointer>
#include <QTimer>

class QCheckBox;
class QComboBox;
class QLineEdit;
class QProgressBar;
class QResizeEvent;

namespace osu {

class HeaderLinkButton;
class StatusBadge;

class MainWindow final : public QWidget {
public:
    MainWindow();
    ~MainWindow() override;

private:
    enum class DownloadState { Idle, Running, Paused, Stopping };

    void buildUi();
    void restoreInputs();
    void saveInputs();
    void applyTheme(bool save);
    void updateSurfaceStyle();
    void resizeEvent(QResizeEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    bool setBackground(const QString &path, bool notify);
    void renderBackground();

    void openLog();
    void openAppearance();
    void appendLog(LogLevel level, const QString &message);
    void startDownload();
    void beginDownload(DownloadRequest request);
    void stopDownload();
    void togglePause();
    void updateDownloadControls();
    void finishDownload();
    void setStats(int ok, int errors);

    Settings settings_;
    Palette palette_;
    Backdrop backdrop_;
    QTimer backgroundTimer_;
    QList<LogEntry> history_;
    QList<HeaderLinkButton *> headerLinks_;
    QPointer<LogWindow> logs_;
    QPointer<AppearanceWindow> appearance_;
    DownloadWorker *worker_ = nullptr;
    DownloadQueue resumeQueue_;
    DownloadState downloadState_ = DownloadState::Idle;
    QString openFolderLabel_;
    bool closing_ = false;
    QString previousStatus_;
    int previousProgress_ = 0;
    int previousOk_ = 0;
    int previousErrors_ = 0;

    QLineEdit *file_ = nullptr;
    QLineEdit *collection_ = nullptr;
    QPlainTextEdit *pasted_ = nullptr;
    QLineEdit *output_ = nullptr;
    QLineEdit *proxy_ = nullptr;
    QComboBox *mirror_ = nullptr;
    QPushButton *start_ = nullptr;
    QPushButton *stop_ = nullptr;
    QPushButton *pause_ = nullptr;
    QCheckBox *copyCollection_ = nullptr;
    QCheckBox *openFolder_ = nullptr;
    StatusBadge *okBadge_ = nullptr;
    StatusBadge *errorsBadge_ = nullptr;
    QProgressBar *progress_ = nullptr;
    QLabel *status_ = nullptr;
};

}

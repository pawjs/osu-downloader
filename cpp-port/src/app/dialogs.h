#pragma once

#include "backdrop.h"
#include "settings.h"
#include "../core/downloader.h"

#include <QDialog>
#include <QTimer>

class QLabel;
class QPlainTextEdit;
class QPushButton;
class QRadioButton;

namespace osu {

struct LogEntry {
    LogLevel level;
    QString message;
};

class LogWindow final : public QDialog {
public:
    LogWindow(QWidget *parent, const QList<LogEntry> &history, const Palette &palette);
    void append(const LogEntry &entry);
    void applyPalette(const Palette &palette);
    void setBackdrop(const QImage &image, double dim, double blur);

private:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void updateSurfaceStyle();
    void insert(const LogEntry &entry);
    QPlainTextEdit *text_;
    Palette palette_;
    Backdrop backdrop_;
    QTimer backdropTimer_;
    double dim_ = 0;
    double blur_ = 0;
    QList<LogEntry> visibleHistory_;
};

class AppearanceWindow final : public QDialog {
public:
    AppearanceWindow(QWidget *parent, Settings &settings, std::function<void()> themeChanged,
                     std::function<void()> backgroundChanged, std::function<bool(const QString &)> setBackground,
                     std::function<bool()> hasBackground);
    void applyPalette(const Palette &palette);

private:
    void updateBackgroundLabel();
    Settings &settings_;
    std::function<bool()> hasBackground_;
    QHash<QString, QPushButton *> swatches_;
    QHash<QString, QRadioButton *> radios_;
    QLabel *path_ = nullptr;
};

}

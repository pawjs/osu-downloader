#include "main_window.h"
#include "messages.h"
#include "widgets.h"
#include "../core/sources.h"

#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QImageReader>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <cmath>
#include <tuple>

namespace osu {
namespace {

using namespace Qt::StringLiterals;

const QString appTitle = u"osu! Beatmap Downloader"_s;

QLabel *caption(Text text, const QString &role = {})
{
    auto *widget = new QLabel(label(text));
    if (!role.isEmpty()) {
        widget->setProperty("role", role);
        widget->setFont(uiFont(9));
    }
    return widget;
}

QHBoxLayout *formRow(Card card, Text title, bool top = false)
{
    auto *row = new QHBoxLayout;
    row->setSpacing(0);
    auto *name = caption(title);
    name->setFixedWidth(174);
    row->addWidget(name, 0, top ? Qt::AlignTop : Qt::AlignVCenter);
    card.body->addSpacing(top ? 6 : 4);
    card.body->addLayout(row);
    card.body->addSpacing(top ? 2 : 4);
    return row;
}

QLineEdit *entry(const QString &name)
{
    auto *input = new QLineEdit;
    input->setObjectName(name);
    input->setFixedHeight(23);
    return input;
}

void raiseDialog(QDialog *dialog)
{
    dialog->showNormal();
    dialog->raise();
    dialog->activateWindow();
}

}

MainWindow::MainWindow()
{
    setWindowTitle(appTitle);
    setWindowIcon(QIcon(u":/app/osu.png"_s));
    setFont(uiFont());
    setMinimumSize(780, 610);
    resize(920, 700);
    buildUi();
    restoreInputs();
    connect(copyCollection_, &QCheckBox::toggled, this, &MainWindow::saveInputs);
    resumeQueue_ = loadDownloadQueue();
    updateDownloadControls();
    backgroundTimer_.setSingleShot(true);
    connect(&backgroundTimer_, &QTimer::timeout, this, &MainWindow::renderBackground);
    applyTheme(false);
    const auto path = settings_.string(u"bg_image"_s);
    if (!path.isEmpty()) {
        setBackground(path, false);
    }
}

MainWindow::~MainWindow()
{
    if (worker_) {
        worker_->shutDown();
        worker_->wait();
    }
}

void MainWindow::buildUi()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 18, 24, 14);
    layout->setSpacing(0);

    auto *header = new QWidget;
    header->setProperty("surface", u"header"_s);
    header->setFixedHeight(53);
    auto *heading = new QHBoxLayout(header);
    heading->setContentsMargins(0, 0, 0, 0);
    heading->setSpacing(0);
    auto *logo = new QLabel(u"osu!"_s);
    logo->setProperty("role", u"accent"_s);
    logo->setFont(uiFont(26, true));
    logo->setFixedWidth(74);
    logo->setContentsMargins(3, 0, 0, 0);
    auto *title = new QLabel(u" Beatmap Downloader"_s);
    title->setFont(uiFont(18));
    title->setContentsMargins(0, 6, 0, 0);
    heading->addWidget(logo);
    heading->addWidget(title);
    heading->addStretch();
    auto *headerButtons = new QHBoxLayout;
    headerButtons->setContentsMargins(0, 8, 0, 0);
    headerButtons->setSpacing(0);
    heading->addLayout(headerButtons);
    for (const auto &[name, url, asset] : std::array{
             std::tuple{u"Telegram"_s, u"https://t.me/YADERE"_s, u":/social/telegram.png"_s},
             std::tuple{u"GitHub"_s, u"https://github.com/pawjs"_s, u":/social/github.png"_s}}) {
        auto *link = new HeaderLinkButton(name, asset);
        link->setObjectName(name.toLower() + u"Link"_s);
        headerLinks_.append(link);
        headerButtons->addWidget(link);
        connect(link, &QPushButton::clicked, this, [url] { QDesktopServices::openUrl(QUrl(url)); });
    }
    auto *appearance = flatButton(label(Text::settings_btn));
    appearance->setObjectName(u"appearance"_s);
    headerButtons->addWidget(appearance);
    connect(appearance, &QPushButton::clicked, this, &MainWindow::openAppearance);
    layout->addWidget(header);
    layout->addSpacing(8);
    auto *line = new QWidget;
    line->setProperty("role", u"accentBar"_s);
    line->setFixedHeight(3);
    layout->addWidget(line);
    layout->addSpacing(14);

    auto *outer = new QWidget;
    auto *body = new QVBoxLayout(outer);
    body->setContentsMargins(0, 0, 0, 0);
    body->setSpacing(0);
    layout->addWidget(outer, 1);

    const auto sources = makeCard(label(Text::sources));
    body->addWidget(sources.frame);
    body->addSpacing(10);
    auto *fileRow = formRow(sources, Text::links_file);
    file_ = entry(u"linksFile"_s);
    fileRow->addWidget(file_, 1);
    fileRow->addSpacing(8);
    auto *browseFile = flatButton(label(Text::browse));
    fileRow->addWidget(browseFile);
    connect(browseFile, &QPushButton::clicked, this, [this] {
        const auto path = QFileDialog::getOpenFileName(this, label(Text::select_links), {},
                                                       u"Text files (*.txt);;All files (*)"_s);
        if (!path.isEmpty()) {
            file_->setText(QDir::toNativeSeparators(path));
        }
    });

    auto *collectionRow = formRow(sources, Text::collector_id);
    collection_ = entry(u"collectionIds"_s);
    collection_->setFixedWidth(146);
    collectionRow->addWidget(collection_);
    collectionRow->addStretch();
    auto *pasteRow = formRow(sources, Text::quick_paste, true);
    pasted_ = new QPlainTextEdit;
    pasted_->setObjectName(u"quickUrls"_s);
    pasted_->setProperty("role", u"links"_s);
    pasted_->setFont(monoFont());
    pasted_->setLineWrapMode(QPlainTextEdit::NoWrap);
    pasted_->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    pasted_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    pasted_->setFixedHeight(3 * pasted_->fontMetrics().lineSpacing() + 6);
    pasteRow->addWidget(pasted_, 1);

    const auto destination = makeCard(label(Text::destination));
    body->addWidget(destination.frame);
    body->addSpacing(10);
    auto *outputRow = formRow(destination, Text::save_to);
    output_ = entry(u"outputDir"_s);
    output_->setProperty("role", u"destination"_s);
    output_->setFixedHeight(33);
    outputRow->addWidget(output_, 1);
    outputRow->addSpacing(8);
    auto *browseOutput = flatButton(label(Text::browse));
    outputRow->addWidget(browseOutput);
    connect(browseOutput, &QPushButton::clicked, this, [this] {
        const auto path = QFileDialog::getExistingDirectory(this, label(Text::select_folder), output_->text());
        if (!path.isEmpty()) {
            output_->setText(QDir::toNativeSeparators(path));
        }
    });

    const auto network = makeCard(label(Text::network));
    body->addWidget(network.frame);
    body->addSpacing(16);
    auto *proxyRow = formRow(network, Text::proxy_label);
    proxy_ = entry(u"proxy"_s);
    proxy_->setFixedWidth(244);
    proxyRow->addWidget(proxy_);
    proxyRow->addSpacing(8);
    auto *hint = caption(Text::proxy_hint, u"muted"_s);
    hint->setWordWrap(true);
    proxyRow->addWidget(hint, 1);
    auto *mirrorRow = formRow(network, Text::mirror);
    mirror_ = new MirrorComboBox;
    mirror_->setFixedSize(139, 29);
    mirror_->addItems(mirrorNames());
    mirrorRow->addWidget(mirror_);
    mirrorRow->addSpacing(8);
    mirrorRow->addWidget(caption(Text::mirror_hint, u"muted"_s));
    mirrorRow->addStretch();

    auto *actions = new QHBoxLayout;
    actions->setSpacing(8);
    start_ = flatButton(label(Text::start), true);
    start_->setObjectName(u"startDownload"_s);
    stop_ = flatButton(label(Text::stop));
    stop_->setObjectName(u"stopDownload"_s);
    pause_ = flatButton(label(Text::pause));
    pause_->setObjectName(u"pauseDownload"_s);
    stop_->setEnabled(false);
    pause_->setEnabled(false);
    actions->addWidget(start_);
    actions->addWidget(stop_);
    actions->addWidget(pause_);
    auto folderLabel = label(Text::open_folder);
    const QFont folderFont = uiFont(9);
    if (QFontMetrics(folderFont).horizontalAdvance(folderLabel) > 115) {
        const auto wrap = folderLabel.lastIndexOf(u' ', folderLabel.size() / 2 + 2);
        if (wrap >= 0) {
            folderLabel[wrap] = u'\n';
        }
    }
    openFolderLabel_ = folderLabel;
    copyCollection_ = new QCheckBox(label(Text::create_collection_copy));
    copyCollection_->setObjectName(u"copyCollection"_s);
    copyCollection_->setFont(folderFont);
    openFolder_ = new QCheckBox(openFolderLabel_);
    openFolder_->setObjectName(u"openFolder"_s);
    openFolder_->setFont(folderFont);
    auto *folderOptions = new QVBoxLayout;
    folderOptions->setSpacing(2);
    folderOptions->addWidget(copyCollection_);
    folderOptions->addWidget(openFolder_);
    actions->addLayout(folderOptions);
    actions->addStretch(1);
    okBadge_ = new StatusBadge(true);
    errorsBadge_ = new StatusBadge(false);
    actions->addWidget(okBadge_);
    actions->addSpacing(2);
    actions->addWidget(errorsBadge_);
    actions->addSpacing(4);
    auto *log = flatButton(label(Text::log_btn));
    log->setObjectName(u"openLog"_s);
    actions->addWidget(log);
    auto *controls = new QWidget;
    controls->setProperty("surface", u"controls"_s);
    auto *controlsLayout = new QVBoxLayout(controls);
    controlsLayout->setContentsMargins(0, 0, 0, 0);
    controlsLayout->setSpacing(0);
    controlsLayout->addLayout(actions);
    controlsLayout->addSpacing(10);

    connect(start_, &QPushButton::clicked, this, &MainWindow::startDownload);
    connect(stop_, &QPushButton::clicked, this, &MainWindow::stopDownload);
    connect(pause_, &QPushButton::clicked, this, &MainWindow::togglePause);
    connect(log, &QPushButton::clicked, this, &MainWindow::openLog);

    progress_ = new QProgressBar;
    progress_->setObjectName(u"downloadProgress"_s);
    progress_->setRange(0, 1000);
    progress_->setValue(0);
    progress_->setTextVisible(false);
    progress_->setFixedHeight(18);
    controlsLayout->addWidget(progress_);
    controlsLayout->addSpacing(4);
    status_ = new QLabel;
    status_->setObjectName(u"downloadStatus"_s);
    status_->setProperty("role", u"muted"_s);
    status_->setFont(uiFont(9));
    status_->setFixedHeight(21);
    controlsLayout->addWidget(status_);
    body->addWidget(controls);
    body->addStretch(1);
}

void MainWindow::restoreInputs()
{
    file_->setText(settings_.string(u"links_file"_s));
    collection_->setText(settings_.string(u"collector_ids"_s));
    output_->setText(settings_.outputDirectory());
    proxy_->setText(settings_.string(u"proxy"_s));
    pasted_->setPlainText(settings_.string(u"quick_urls"_s));
    const auto mirror = mirror_->findText(settings_.string(u"mirror"_s));
    if (mirror >= 0) {
        mirror_->setCurrentIndex(mirror);
    }
    copyCollection_->setChecked(settings_.createCollectionCopy());
    openFolder_->setChecked(settings_.openFolder());
}

void MainWindow::saveInputs()
{
    settings_.set(u"links_file"_s, file_->text());
    settings_.set(u"collector_ids"_s, collection_->text());
    settings_.setOutputDirectory(output_->text());
    settings_.set(u"proxy"_s, proxy_->text());
    settings_.set(u"quick_urls"_s, pasted_->toPlainText());
    settings_.set(u"mirror"_s, mirror_->currentText());
    settings_.set(u"create_collection_copy"_s, copyCollection_->isChecked());
    settings_.set(u"open_folder"_s, openFolder_->isChecked());
    settings_.save();
}

void MainWindow::applyTheme(bool save)
{
    palette_ = settings_.palette();
    if (save) {
        saveInputs();
    }
    updateSurfaceStyle();
    applyTitleBar(this, palette_);
    okBadge_->applyPalette(palette_);
    errorsBadge_->applyPalette(palette_);
    if (logs_) {
        logs_->applyPalette(palette_);
    }
    if (appearance_) {
        appearance_->applyPalette(palette_);
    }
    for (auto *link : headerLinks_) {
        link->applyPalette(palette_);
    }
    update();
}

void MainWindow::updateSurfaceStyle()
{
    const auto style = themeStyleSheet(palette_, backdrop_.hasImage() ? std::optional(settings_.dim()) : std::nullopt);
    if (styleSheet() != style) {
        setStyleSheet(style);
    }
}

bool MainWindow::setBackground(const QString &path, bool notify)
{
    QImage source;
    if (!path.isEmpty()) {
        QImageReader reader(path);
        reader.setAutoTransform(true);
        source = reader.read();
        if (source.isNull()) {
            if (notify) {
                QMessageBox::critical(appearance_.data(), appTitle,
                                      label(Text::bg_error) + u":\n"_s + reader.errorString());
            }
            return false;
        }
    }
    backdrop_.setImage(std::move(source));
    updateSurfaceStyle();
    renderBackground();
    if (logs_) {
        logs_->setBackdrop(backdrop_.image(), settings_.dim(), settings_.blur());
    }
    if (notify) {
        settings_.set(u"bg_image"_s, path);
        saveInputs();
    }
    return true;
}

void MainWindow::renderBackground()
{
    backdrop_.render(size(), settings_.blur());
    update();
}

void MainWindow::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    backdrop_.paint(painter, rect(), QColor(palette_.value(u"bg"_s, u"#FFFFFF"_s)), settings_.dim());
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (pasted_) {
        const int lines = 3 + std::clamp((height() - 700) / 24, 0, 10);
        pasted_->setFixedHeight(lines * pasted_->fontMetrics().lineSpacing() + 6);
        // Keep the status visible at the original 610-pixel minimum height.
        const int deficit = std::clamp(637 - height(), 0, 27);
        layout()->setContentsMargins(24, 18 - std::max(0, deficit - 14), 24, 14 - std::min(deficit, 14));
    }
    if (openFolder_) {
        updateDownloadControls();
    }
    if (backdrop_.hasImage()) {
        backgroundTimer_.start(80);
    }
}

void MainWindow::openLog()
{
    if (!logs_) {
        logs_ = new LogWindow(this, history_, palette_);
        logs_->setBackdrop(backdrop_.image(), settings_.dim(), settings_.blur());
    }
    raiseDialog(logs_);
}

void MainWindow::openAppearance()
{
    if (!appearance_) {
        appearance_ = new AppearanceWindow(this, settings_, [this] { applyTheme(true); }, [this] {
            saveInputs();
            updateSurfaceStyle();
            if (logs_) {
                logs_->setBackdrop(backdrop_.image(), settings_.dim(), settings_.blur());
            }
            backgroundTimer_.start(55);
            update();
        }, [this](const QString &path) {
            return setBackground(path, true);
        }, [this] {
            return backdrop_.hasImage();
        });
    }
    raiseDialog(appearance_);
}

void MainWindow::appendLog(LogLevel level, const QString &message)
{
    const LogEntry entry{level, message};
    history_.append(entry);
    if (logs_) {
        logs_->append(entry);
    }
}

void MainWindow::setStats(int ok, int errors)
{
    okBadge_->setCount(ok);
    errorsBadge_->setCount(errors);
}

void MainWindow::startDownload()
{
    if (worker_) {
        return;
    }
    const auto folder = output_->text().trimmed();
    if (folder.isEmpty()) {
        QMessageBox::warning(this, appTitle, label(Text::no_folder));
        return;
    }
    const auto ids = parseCollectionIds(collection_->text());
    if (!ids) {
        QMessageBox::warning(this, appTitle, label(Text::invalid_collection));
        return;
    }
    DownloadRequest request;
    request.config.outputDir = QDir::fromNativeSeparators(folder);
    request.config.proxy = proxy_->text().trimmed();
    request.config.mirror = mirror_->currentText();
    request.linksFile = file_->text().trimmed();
    request.pastedLinks = pasted_->toPlainText();
    request.collectionIds = *ids;
    request.createCollectionCopy = copyCollection_->isChecked();
    beginDownload(std::move(request));
}

void MainWindow::beginDownload(DownloadRequest request)
{
    request.successWord = label(Text::ok_word);
    request.errorWord = label(Text::err_word);
    request.progressDone = label(Text::progress_done);
    previousStatus_ = status_->text();
    previousProgress_ = progress_->value();
    previousOk_ = okBadge_->count();
    previousErrors_ = errorsBadge_->count();
    status_->setText(label(Text::downloading));
    setStats(request.resumeQueue.ok, 0);
    progress_->setValue(0);
    downloadState_ = DownloadState::Running;
    updateDownloadControls();

    worker_ = new DownloadWorker(std::move(request), this);
    connect(worker_, &DownloadWorker::logReceived, this, &MainWindow::appendLog, Qt::QueuedConnection);
    connect(worker_, &DownloadWorker::statsChanged, this, &MainWindow::setStats, Qt::QueuedConnection);
    connect(worker_, &DownloadWorker::progressChanged, this, [this](double percent, const QString &text) {
        progress_->setValue(int(std::lround(percent * 10)));
        if (downloadState_ != DownloadState::Stopping) {
            status_->setText(text);
        }
    }, Qt::QueuedConnection);
    connect(worker_, &QThread::finished, this, &MainWindow::finishDownload, Qt::QueuedConnection);
    worker_->start();
}

void MainWindow::stopDownload()
{
    if (worker_ && downloadState_ != DownloadState::Stopping) {
        downloadState_ = DownloadState::Stopping;
        worker_->stopAfterCurrent();
        updateDownloadControls();
        status_->setText(label(Text::stopping));
    }
}

void MainWindow::togglePause()
{
    if (worker_ && downloadState_ != DownloadState::Stopping) {
        downloadState_ = worker_->togglePause() ? DownloadState::Paused : DownloadState::Running;
        updateDownloadControls();
    } else if (downloadState_ == DownloadState::Idle && resumeQueue_.hasWork()) {
        DownloadRequest request;
        request.config.outputDir = resumeQueue_.outputDir;
        request.config.proxy = proxy_->text().trimmed();
        request.config.mirror = mirror_->currentText();
        request.resumeQueue = resumeQueue_;
        beginDownload(std::move(request));
    }
}

void MainWindow::updateDownloadControls()
{
    const bool idle = downloadState_ == DownloadState::Idle;
    const bool paused = downloadState_ == DownloadState::Paused;
    const bool active = downloadState_ == DownloadState::Running || paused;
    const bool resumable = idle && resumeQueue_.hasWork();
    start_->setEnabled(idle);
    stop_->setVisible(!resumable);
    stop_->setEnabled(active);
    pause_->setEnabled(active || resumable);
    if (downloadState_ != DownloadState::Stopping) {
        const auto action = resumable && resumeQueue_.retryErrorsOnly ? Text::retry_errors
            : paused || resumable ? Text::resume : Text::pause;
        pause_->setText(label(action));
    }
    auto folderLabel = openFolderLabel_;
    if (paused && width() < 850 && !folderLabel.contains(u'\n')) {
        const auto wrap = folderLabel.lastIndexOf(u' ');
        if (wrap >= 0) {
            folderLabel[wrap] = u'\n';
        }
    }
    openFolder_->setText(folderLabel);
}

void MainWindow::finishDownload()
{
    const auto result = worker_->summary();
    const bool stopped = downloadState_ == DownloadState::Stopping;
    worker_->deleteLater();
    worker_ = nullptr;
    if (!result.remaining.outputDir.isEmpty()) {
        resumeQueue_ = result.remaining;
        if (!saveDownloadQueue(resumeQueue_)) {
            appendLog(LogLevel::Warning, label(Text::queue_save_error));
        }
    }
    downloadState_ = DownloadState::Idle;
    if (closing_) {
        close();
        QCoreApplication::quit();
        return;
    }
    updateDownloadControls();
    if (result.emptyInput) {
        status_->setText(previousStatus_);
        progress_->setValue(previousProgress_);
        setStats(previousOk_, previousErrors_);
        QMessageBox::information(this, appTitle, label(Text::nothing));
        return;
    }
    setStats(result.ok, result.errors);
    const auto status = finishedStatus(result.ok, result.errors, russianUi(), result.skipped, stopped);
    status_->setText(status);
    appendLog(LogLevel::Info, u"=== %1 ==="_s.arg(status));
    if (result.completed && !stopped && result.ok && openFolder_->isChecked()) {
        const auto path = QFileInfo(result.folder).absoluteFilePath();
        if (!QDesktopServices::openUrl(QUrl::fromLocalFile(path))) {
            appendLog(LogLevel::Error, u"Could not open folder: %1"_s.arg(path));
        }
    }
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    saveInputs();
    if (worker_) {
        closing_ = true;
        worker_->shutDown();
        if (logs_) {
            logs_->hide();
        }
        if (appearance_) {
            appearance_->hide();
        }
        hide();
        event->ignore();
        return;
    }
    QWidget::closeEvent(event);
}

}

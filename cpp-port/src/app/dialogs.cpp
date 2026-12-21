#include "dialogs.h"
#include "messages.h"
#include "widgets.h"

#include <QColorDialog>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QLabel>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSlider>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QVBoxLayout>

#include <array>
#include <cmath>

namespace osu {
namespace {

using namespace Qt::StringLiterals;

QColor logColor(LogLevel level, const Palette &palette)
{
    const bool dark = isDark(palette.value(u"log_bg"_s));
    switch (level) {
    case LogLevel::Warning: return QColor(dark ? u"#FFC857"_s : u"#B45309"_s);
    case LogLevel::Error: return QColor(dark ? u"#FF7B7B"_s : u"#C62828"_s);
    case LogLevel::Success: return QColor(dark ? u"#7BDF8D"_s : u"#1B7A3F"_s);
    case LogLevel::Skip: return QColor(dark ? u"#9CC9FF"_s : u"#29568D"_s);
    default: return QColor(palette.value(u"log_fg"_s));
    }
}

}

LogWindow::LogWindow(QWidget *parent, const QList<LogEntry> &history, const Palette &palette)
    : QDialog(parent, Qt::Window), text_(new QPlainTextEdit), visibleHistory_(history)
{
    setAttribute(Qt::WA_DeleteOnClose);
    setProperty("surface", u"logWindow"_s);
    setWindowTitle(u"osu! — "_s + label(Text::log_title));
    resize(760, 520);
    setMinimumSize(520, 300);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto *bar = new QWidget;
    bar->setProperty("surface", u"soft"_s);
    auto *barLayout = new QHBoxLayout(bar);
    barLayout->setContentsMargins(14, 8, 10, 8);
    auto *title = new QLabel(u"●  "_s + label(Text::log_title));
    title->setProperty("role", u"heading"_s);
    title->setFont(uiFont(10, true));
    auto *clear = flatButton(label(Text::clear));
    clear->setObjectName(u"clearLog"_s);
    barLayout->addWidget(title, 1);
    barLayout->addWidget(clear);
    layout->addWidget(bar);

    auto *body = new QVBoxLayout;
    body->setContentsMargins(10, 10, 10, 10);
    auto *panel = new QWidget;
    panel->setProperty("surface", u"log"_s);
    auto *panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(0, 0, 0, 0);
    text_->setProperty("role", u"log"_s);
    text_->setObjectName(u"logHistory"_s);
    text_->setFont(monoFont());
    text_->setReadOnly(true);
    text_->setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    panelLayout->addWidget(text_);
    body->addWidget(panel);
    layout->addLayout(body, 1);
    connect(clear, &QPushButton::clicked, this, [this] {
        visibleHistory_.clear();
        text_->clear();
    });
    backdropTimer_.setSingleShot(true);
    connect(&backdropTimer_, &QTimer::timeout, this, [this] {
        backdrop_.render(size(), blur_);
        update();
    });
    applyPalette(palette);
}

void LogWindow::insert(const LogEntry &entry)
{
    auto cursor = QTextCursor(text_->document());
    cursor.movePosition(QTextCursor::End);
    QTextCharFormat format;
    format.setForeground(logColor(entry.level, palette_));
    cursor.insertText(entry.message + u'\n', format);
}

void LogWindow::append(const LogEntry &entry)
{
    visibleHistory_.append(entry);
    insert(entry);
    text_->verticalScrollBar()->setValue(text_->verticalScrollBar()->maximum());
}

void LogWindow::applyPalette(const Palette &palette)
{
    palette_ = palette;
    updateSurfaceStyle();
    applyTitleBar(this, palette);
    auto *scroll = text_->verticalScrollBar();
    const int previous = scroll->value();
    const bool atEnd = previous == scroll->maximum();
    text_->setUpdatesEnabled(false);
    text_->clear();
    for (const auto &entry : visibleHistory_) {
        insert(entry);
    }
    scroll->setValue(atEnd ? scroll->maximum() : previous);
    text_->setUpdatesEnabled(true);
}

void LogWindow::setBackdrop(const QImage &image, double dim, double blur)
{
    backdrop_.setImage(image);
    dim_ = dim;
    blur_ = blur;
    updateSurfaceStyle();
    backdropTimer_.start(55);
    update();
}

void LogWindow::updateSurfaceStyle()
{
    const auto style = themeStyleSheet(palette_, backdrop_.hasImage() ? std::optional(dim_) : std::nullopt);
    if (styleSheet() != style) {
        setStyleSheet(style);
    }
}

void LogWindow::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    backdrop_.paint(painter, rect(), QColor(palette_.value(u"bg"_s, u"#FFFFFF"_s)), dim_);
}

void LogWindow::resizeEvent(QResizeEvent *event)
{
    QDialog::resizeEvent(event);
    if (backdrop_.hasImage()) {
        backdropTimer_.start(80);
    }
}

AppearanceWindow::AppearanceWindow(QWidget *parent, Settings &settings, std::function<void()> themeChanged,
                                   std::function<void()> backgroundChanged,
                                   std::function<bool(const QString &)> setBackground,
                                   std::function<bool()> hasBackground)
    : QDialog(parent, Qt::Window), settings_(settings), hasBackground_(std::move(hasBackground))
{
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowTitle(label(Text::settings_title));
    resize(460, 640);
    setMinimumSize(420, 520);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    auto *scroll = new QScrollArea;
    scroll->setProperty("role", u"appearance"_s);
    scroll->setWidgetResizable(true);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    auto *content = new QWidget;
    content->setProperty("surface", u"base"_s);
    auto *contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(16, 16, 16, 10);
    contentLayout->setSpacing(10);
    scroll->setWidget(content);
    layout->addWidget(scroll, 1);

    const auto themeCard = makeCard(label(Text::theme_section));
    auto *radios = new QHBoxLayout;
    radios->setSpacing(16);
    for (const auto &[mode, text] : std::array{
             std::pair{u"light"_s, Text::theme_light},
             std::pair{u"dark"_s, Text::theme_dark},
             std::pair{u"custom"_s, Text::theme_custom}}) {
        auto *radio = new QRadioButton(label(text));
        radio->setObjectName(mode + u"Theme"_s);
        radios_.insert(mode, radio);
        radios->addWidget(radio);
        connect(radio, &QRadioButton::clicked, this, [this, mode, themeChanged] {
            settings_.setTheme(mode);
            themeChanged();
        });
    }
    radios->addStretch();
    themeCard.body->addLayout(radios);
    contentLayout->addWidget(themeCard.frame);

    const auto colorsCard = makeCard(label(Text::colors_section));
    auto *colors = new QGridLayout;
    colors->setHorizontalSpacing(8);
    colors->setVerticalSpacing(6);
    colors->setColumnStretch(0, 1);
    int row = 0;
    for (const auto &[key, text] : std::array{
             std::pair{u"accent"_s, Text::color_accent},
             std::pair{u"accent_dark"_s, Text::color_accent_dark},
             std::pair{u"accent_soft"_s, Text::color_accent_soft},
             std::pair{u"bg"_s, Text::color_bg},
             std::pair{u"card"_s, Text::color_card},
             std::pair{u"input"_s, Text::color_input},
             std::pair{u"border"_s, Text::color_border},
             std::pair{u"text"_s, Text::color_text},
             std::pair{u"muted"_s, Text::color_muted},
             std::pair{u"log_bg"_s, Text::color_log_bg},
             std::pair{u"slider_track"_s, Text::color_slider_track},
             std::pair{u"slider_thumb"_s, Text::color_slider_thumb}}) {
        auto *caption = new QLabel(label(text));
        caption->setWordWrap(true);
        auto *swatch = new QPushButton;
        swatch->setAutoDefault(false);
        swatch->setFont(monoFont());
        swatch->setCursor(Qt::PointingHandCursor);
        swatch->setFixedWidth(96);
        swatches_.insert(key, swatch);
        colors->addWidget(caption, row, 0);
        colors->addWidget(swatch, row++, 1);
        connect(swatch, &QPushButton::clicked, this, [this, key, themeChanged] {
            const auto color = QColorDialog::getColor(QColor(settings_.palette().value(key)), this, key);
            if (color.isValid()) {
                settings_.setColor(key, color);
                themeChanged();
            }
        });
    }
    colorsCard.body->addLayout(colors);
    colorsCard.body->addSpacing(6);
    auto *reset = flatButton(label(Text::reset));
    colorsCard.body->addWidget(reset, 0, Qt::AlignLeft);
    connect(reset, &QPushButton::clicked, this, [this, themeChanged] {
        settings_.resetColors();
        themeChanged();
    });
    contentLayout->addWidget(colorsCard.frame);

    const auto background = makeCard(label(Text::bg_section));
    path_ = new QLabel;
    path_->setProperty("role", u"muted"_s);
    path_->setFont(uiFont(9));
    path_->setWordWrap(true);
    background.body->addWidget(path_);
    background.body->addSpacing(4);
    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(8);
    auto *choose = flatButton(label(Text::bg_choose), true);
    auto *clear = flatButton(label(Text::bg_clear));
    buttons->addWidget(choose);
    buttons->addWidget(clear);
    buttons->addStretch();
    background.body->addLayout(buttons);
    connect(choose, &QPushButton::clicked, this, [this, setBackground] {
        const auto path = QFileDialog::getOpenFileName(this, label(Text::select_bg), {},
                                                       u"Images (*.png *.jpg *.jpeg *.webp *.bmp);;All files (*)"_s);
        if (!path.isEmpty() && setBackground(path)) {
            updateBackgroundLabel();
        }
    });
    connect(clear, &QPushButton::clicked, this, [this, setBackground] {
        setBackground({});
        updateBackgroundLabel();
    });

    auto addSlider = [&](Text title, const QString &key, int maximum, int initial, double step) {
        auto *rowLayout = new QHBoxLayout;
        auto *caption = new QLabel(label(title));
        caption->setFont(uiFont(9));
        auto *valueLabel = new QLabel;
        valueLabel->setFont(uiFont(9));
        valueLabel->setAlignment(Qt::AlignCenter);
        auto *slider = new QSlider(Qt::Horizontal);
        slider->setObjectName(key);
        slider->setRange(0, maximum);
        slider->setValue(initial);
        valueLabel->setText(QString::number(slider->value() * step, 'f', step < 1 ? 2 : 0));
        auto *control = new QVBoxLayout;
        control->setSpacing(0);
        control->addWidget(valueLabel);
        control->addWidget(slider);
        rowLayout->addWidget(caption, 0, Qt::AlignBottom);
        rowLayout->addLayout(control, 1);
        background.body->addSpacing(6);
        background.body->addLayout(rowLayout);
        connect(slider, &QSlider::valueChanged, this, [=, this](int value) {
            valueLabel->setText(QString::number(value * step, 'f', step < 1 ? 2 : 0));
            settings_.set(key, value * step);
            backgroundChanged();
        });
    };
    addSlider(Text::bg_dim, u"bg_dim"_s, 17, int(std::lround(settings_.dim() / .05)), .05);
    addSlider(Text::bg_blur, u"bg_blur"_s, 30, int(std::lround(settings_.blur())), 1.0);
    contentLayout->addWidget(background.frame);
    contentLayout->addStretch();

    auto *bottom = new QHBoxLayout;
    bottom->setContentsMargins(16, 8, 16, 8);
    auto *close = flatButton(label(Text::close));
    bottom->addStretch();
    bottom->addWidget(close);
    layout->addLayout(bottom);
    connect(close, &QPushButton::clicked, this, &QDialog::close);
    updateBackgroundLabel();
    applyPalette(settings_.palette());
}

void AppearanceWindow::applyPalette(const Palette &palette)
{
    setStyleSheet(themeStyleSheet(palette));
    applyTitleBar(this, palette);
    radios_.value(settings_.theme())->setChecked(true);
    for (auto it = swatches_.constBegin(); it != swatches_.constEnd(); ++it) {
        const auto value = palette.value(it.key());
        const auto foreground = isDark(value) ? u"#FFFFFF"_s : u"#222222"_s;
        it.value()->setText(value.toUpper());
        it.value()->setStyleSheet(u"background: %1; color: %2; border: 1px solid %3; padding: 2px;"_s
                                     .arg(value, foreground, palette.value(u"border"_s)));
    }
}

void AppearanceWindow::updateBackgroundLabel()
{
    path_->setText(hasBackground_() ? QFileInfo(settings_.string(u"bg_image"_s)).fileName() : label(Text::bg_none));
}

}

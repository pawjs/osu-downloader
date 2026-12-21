#include "widgets.h"

#include <QAbstractItemView>
#include <QFont>
#include <QFrame>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QStylePainter>
#include <QVBoxLayout>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <dwmapi.h>
#endif

#include <algorithm>

namespace osu {

using namespace Qt::StringLiterals;

QFont uiFont(int points, bool bold)
{
    return QFont(u"Segoe UI"_s, points, bold ? QFont::Bold : QFont::Normal);
}

QFont monoFont()
{
    return QFont(u"Consolas"_s, 9);
}

QString themeStyleSheet(const Palette &palette, std::optional<double> backdropDim)
{
    QString style = QString::fromLatin1(R"(
        QWidget { color: @text@; }
        QDialog, QWidget[surface="base"] { background: @bg@; }
        QDialog[surface="logWindow"] { background: transparent; }
        QWidget[surface="header"] { background: @header_surface@; }
        QFrame[card="true"] { background: @card_surface@; border: 1px solid @card_border@; }
        QWidget[surface="controls"] { background: @controls_surface@; }
        QWidget[surface="soft"] { background: @soft_surface@; }
        QWidget[surface="log"] { background: @log_surface@; }
        QLabel[role="heading"] { color: @accent_dark@; }
        QLabel[role="accent"] { color: @accent@; }
        QLabel[role="muted"] { color: @muted_label@; }
        QWidget[role="accentBar"] { background: @separator@; }
        QLineEdit, QPlainTextEdit[role="links"], QComboBox#mirror {
            background: @input@; color: @text@; border: 1px solid @border@;
            selection-background-color: @accent@; selection-color: white;
        }
        QLineEdit { padding: 1px 3px; }
        QLineEdit[role="destination"] { padding: 6px 3px; }
        QLineEdit:focus, QPlainTextEdit[role="links"]:focus, QComboBox#mirror:focus { border-color: @accent@; }
        QComboBox#mirror { padding: 4px 19px 4px 4px; border-radius: 0; }
        QComboBox#mirror::drop-down {
            subcontrol-origin: border; subcontrol-position: center right; width: 18px;
            border: none; background: transparent;
        }
        QFrame#mirrorPopup { background: @card@; border: none; }
        QAbstractItemView#mirrorOptions {
            background: @card@; color: @text@; selection-background-color: @accent@;
            selection-color: white; border: 1px solid @border@; outline: 0;
        }
        QPushButton[flatKind="primary"], QPushButton[flatKind="secondary"] {
            border: none; padding: 6px 17px; border-radius: 0;
        }
        QPushButton[flatKind="primary"] { background: @accent@; color: white; }
        QPushButton[flatKind="primary"]:hover, QPushButton[flatKind="primary"]:pressed {
            background: @accent_dark@;
        }
        QPushButton[flatKind="secondary"] { background: @accent_soft@; color: @accent_dark@; }
        QPushButton[flatKind="secondary"]:hover, QPushButton[flatKind="secondary"]:pressed {
            background: @accent_soft_hover@;
        }
        QPushButton[flatKind="primary"]:disabled, QPushButton[flatKind="secondary"]:disabled {
            background: @disabled_bg@; color: @disabled_fg@;
        }
        QCheckBox::indicator {
            width: 13px; height: 13px; border: 1px solid @border@; background: @input@;
        }
        QCheckBox::indicator:checked { background: @accent@; border-color: @accent_dark@; }
        QRadioButton::indicator {
            width: 12px; height: 12px; border-radius: 6px; border: 1px solid @border@; background: @input@;
        }
        QRadioButton::indicator:checked { background: @accent@; border-color: @accent_dark@; }
        QProgressBar { background: @disabled_bg@; border: 1px solid @border@; }
        QProgressBar::chunk { background: @accent@; }
        QPlainTextEdit[role="log"] {
            border: none; background: transparent; color: @log_fg@; padding: 6px 8px;
        }
        QScrollArea[role="appearance"] { border: none; background: @bg@; }
        QSlider::groove:horizontal { height: 10px; background: @slider_track@; }
        QSlider::handle:horizontal {
            background: @slider_thumb@; border: 1px solid @border@; width: 18px; margin: -2px 0;
        }
    )");
    for (auto it = palette.constBegin(); it != palette.constEnd(); ++it) {
        style.replace(u'@' + it.key() + u'@', it.value());
    }
    const double dim = backdropDim.value_or(0.0);
    const auto surface = [&](const QString &key, double alpha) {
        QColor color(palette.value(key));
        if (!backdropDim) {
            return color.name();
        }
        color.setAlphaF(alpha);
        return u"rgba(%1, %2, %3, %4)"_s.arg(color.red()).arg(color.green()).arg(color.blue()).arg(color.alpha());
    };
    style.replace(u"@header_surface@"_s, surface(u"bg"_s, 0.58 + 0.21 * dim));
    style.replace(u"@card_surface@"_s, surface(u"card"_s, 0.66 + 0.18 * dim));
    style.replace(u"@card_border@"_s, surface(u"border"_s, 0.65 + 0.22 * dim));
    style.replace(u"@controls_surface@"_s, backdropDim ? surface(u"bg"_s, 0.69 + 0.16 * dim) : u"transparent"_s);
    style.replace(u"@soft_surface@"_s, surface(u"accent_soft"_s, 0.79 + 0.13 * dim));
    style.replace(u"@log_surface@"_s, surface(u"log_bg"_s, 0.80 + 0.16 * dim));
    style.replace(u"@muted_label@"_s, palette.value(backdropDim ? u"text"_s : u"muted"_s));
    style.replace(u"@separator@"_s, surface(u"accent"_s, 0.74 + 0.14 * dim));
    return style;
}

void applyTitleBar(QWidget *window, const Palette &palette)
{
#ifdef Q_OS_WIN
    const HWND handle = reinterpret_cast<HWND>(window->winId());
    const BOOL dark = isDark(palette.value(u"bg"_s));
    if (FAILED(DwmSetWindowAttribute(handle, 20, &dark, sizeof(dark)))) {
        DwmSetWindowAttribute(handle, 19, &dark, sizeof(dark));
    }
    SetWindowPos(handle, nullptr, 0, 0, 0, 0,
                 SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
#else
    Q_UNUSED(window);
    Q_UNUSED(palette);
#endif
}

QPushButton *flatButton(const QString &text, bool primary)
{
    auto *button = new QPushButton(text);
    button->setProperty("flatKind", primary ? u"primary"_s : u"secondary"_s);
    button->setFont(uiFont(10, true));
    button->setMinimumHeight(36);
    button->setCursor(Qt::PointingHandCursor);
    button->setAutoDefault(false);
    return button;
}

MirrorComboBox::MirrorComboBox()
{
    setObjectName(u"mirror"_s);
    setFrame(false);
    setGraphicsEffect(nullptr);
    auto *options = view();
    options->setObjectName(u"mirrorOptions"_s);
    options->setFrameShape(QFrame::NoFrame);
    options->setGraphicsEffect(nullptr);
    auto *popup = options->window();
    popup->setObjectName(u"mirrorPopup"_s);
    popup->setWindowFlags(popup->windowFlags() | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
    popup->setGraphicsEffect(nullptr);
}

void MirrorComboBox::paintEvent(QPaintEvent *)
{
    QStylePainter painter(this);
    QStyleOptionComboBox option;
    initStyleOption(&option);
    const auto arrow = style()->subControlRect(QStyle::CC_ComboBox, &option, QStyle::SC_ComboBoxArrow, this);
    option.subControls &= ~QStyle::SC_ComboBoxArrow;
    painter.drawComplexControl(QStyle::CC_ComboBox, option);
    painter.drawControl(QStyle::CE_ComboBoxLabel, option);

    const QPointF center = arrow.center();
    const QPointF chevron[]{center + QPointF(-3.5, -1.5), center + QPointF(0, 2), center + QPointF(3.5, -1.5)};
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(option.palette.color(QPalette::ButtonText), 1.25, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawPolyline(chevron, 3);
}

HeaderLinkButton::HeaderLinkButton(const QString &name, const QString &asset)
    : QPushButton(name), source_(asset)
{
    setAccessibleName(name);
    setToolTip(name);
    setCursor(Qt::PointingHandCursor);
    setFixedSize(30, 36);
    setAutoDefault(false);

    hover_.setDuration(150);
    hover_.setEasingCurve(QEasingCurve::OutCubic);
    hover_.setStartValue(0.0);
    hover_.setEndValue(0.0);
    pulse_.setDuration(190);
    pulse_.setStartValue(0.0);
    pulse_.setKeyValueAt(0.28, 1.0);
    pulse_.setEndValue(0.0);
    connect(&hover_, &QVariantAnimation::valueChanged, this, [this] { update(); });
    connect(&pulse_, &QVariantAnimation::valueChanged, this, [this] { update(); });
    connect(this, &QPushButton::pressed, this, [this] {
        pulse_.stop();
        pulse_.start();
    });
}

void HeaderLinkButton::applyPalette(const Palette &palette)
{
    accent_ = QColor(palette.value(u"accent_dark"_s));
    halo_ = QColor(palette.value(u"accent_soft_hover"_s));
    icon_ = source_.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    if (!icon_.isNull()) {
        QPainter painter(&icon_);
        painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
        painter.fillRect(icon_.rect(), accent_);
    }
    update();
}

void HeaderLinkButton::animateHover(qreal target)
{
    const auto current = hover_.currentValue();
    hover_.stop();
    hover_.setStartValue(current);
    hover_.setEndValue(target);
    hover_.start();
}

void HeaderLinkButton::enterEvent(QEnterEvent *event)
{
    QPushButton::enterEvent(event);
    animateHover(1.0);
}

void HeaderLinkButton::leaveEvent(QEvent *event)
{
    QPushButton::leaveEvent(event);
    animateHover(0.0);
}

void HeaderLinkButton::paintEvent(QPaintEvent *event)
{
    if (icon_.isNull()) {
        QPushButton::paintEvent(event);
        return;
    }
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    const qreal hover = hover_.currentValue().toReal();
    const qreal pulse = pulse_.currentValue().toReal();
    QColor background = halo_;
    background.setAlphaF(0.65 * hover + 0.25 * pulse);
    painter.setPen(Qt::NoPen);
    painter.setBrush(background);
    painter.drawRoundedRect(QRectF(rect()).adjusted(1, 3, -1, -3), 5, 5);

    if (hasFocus()) {
        painter.setPen(QPen(accent_, 1, Qt::DotLine));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(QRectF(rect()).adjusted(2, 4, -2, -4), 4, 4);
    }
    const qreal side = 20 + hover - 2.5 * pulse;
    painter.setOpacity(1.0 - 0.2 * pulse);
    painter.drawImage(QRectF((width() - side) / 2, (height() - side) / 2 + pulse, side, side), icon_);
}

Card makeCard(const QString &title)
{
    auto *frame = new QFrame;
    frame->setProperty("card", true);
    auto *body = new QVBoxLayout(frame);
    body->setContentsMargins(14, 12, 14, 12);
    body->setSpacing(0);
    auto *heading = new QLabel(title);
    heading->setProperty("role", u"heading"_s);
    heading->setFont(uiFont(10, true));
    heading->setFixedHeight(23);
    body->addWidget(heading);
    body->addSpacing(4);
    return {frame, body};
}

StatusBadge::StatusBadge(bool success)
    : success_(success)
{
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

void StatusBadge::setCount(int count)
{
    if (count_ != count) {
        count_ = count;
        updateGeometry();
        update();
    }
}

void StatusBadge::applyPalette(const Palette &palette)
{
    foreground_ = QColor(palette.value(success_ ? u"text"_s : u"muted"_s));
    update();
}

QSize StatusBadge::sizeHint() const
{
    return {std::max(62, 40 + 9 * int(QString::number(count_).size())), 30};
}

void StatusBadge::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setPen(foreground_);
    painter.setFont(uiFont(12));
    painter.drawText(rect().adjusted(8, 0, 0, 0), Qt::AlignLeft | Qt::AlignVCenter,
                     success_ ? u"✓"_s : u"✕"_s);
    painter.setFont(uiFont(10, true));
    painter.drawText(rect().adjusted(0, 0, -13, 0), Qt::AlignRight | Qt::AlignVCenter,
                     QString::number(count_));
}

}

#pragma once

#include "settings.h"

#include <QComboBox>
#include <QImage>
#include <QPushButton>
#include <QVariantAnimation>

#include <optional>

class QFrame;
class QVBoxLayout;

namespace osu {

QFont uiFont(int points = 10, bool bold = false);
QFont monoFont();
QString themeStyleSheet(const Palette &palette, std::optional<double> backdropDim = std::nullopt);
void applyTitleBar(QWidget *window, const Palette &palette);
QPushButton *flatButton(const QString &text, bool primary = false);

class MirrorComboBox final : public QComboBox {
public:
    MirrorComboBox();

private:
    void paintEvent(QPaintEvent *event) override;
};

class HeaderLinkButton final : public QPushButton {
public:
    HeaderLinkButton(const QString &name, const QString &asset);
    void applyPalette(const Palette &palette);

private:
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void animateHover(qreal target);

    QImage source_;
    QImage icon_;
    QColor accent_;
    QColor halo_;
    QVariantAnimation hover_;
    QVariantAnimation pulse_;
};

struct Card {
    QFrame *frame;
    QVBoxLayout *body;
};
Card makeCard(const QString &title);

class StatusBadge final : public QWidget {
public:
    explicit StatusBadge(bool success);
    void setCount(int count);
    int count() const { return count_; }
    void applyPalette(const Palette &palette);
    QSize sizeHint() const override;

private:
    void paintEvent(QPaintEvent *event) override;
    bool success_;
    int count_ = 0;
    QColor foreground_;
};

}

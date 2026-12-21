#include "backdrop.h"

#include <QGraphicsBlurEffect>
#include <QGraphicsPixmapItem>
#include <QGraphicsScene>
#include <QPainter>

#include <algorithm>
#include <cmath>
#include <utility>

namespace osu {
namespace {

QRectF coverCrop(const QSize &source, const QSize &target)
{
    const double scale = std::max(double(target.width()) / source.width(),
                                  double(target.height()) / source.height());
    const QSizeF crop = QSizeF(target) / scale;
    return QRectF(QPointF((source.width() - crop.width()) / 2, (source.height() - crop.height()) / 2), crop);
}

QImage extendEdges(const QImage &image, int padding)
{
    const int width = image.width();
    const int height = image.height();
    QImage padded(width + 2 * padding, height + 2 * padding, image.format());
    if (padded.isNull()) {
        return {};
    }
    for (int y = 0; y < padded.height(); ++y) {
        const auto *source = reinterpret_cast<const QRgb *>(image.constScanLine(std::clamp(y - padding, 0, height - 1)));
        auto *target = reinterpret_cast<QRgb *>(padded.scanLine(y));
        std::fill_n(target, padding, source[0]);
        std::copy_n(source, width, target + padding);
        std::fill_n(target + padding + width, padding, source[width - 1]);
    }
    return padded;
}

}

void Backdrop::setImage(QImage image)
{
    if (source_.cacheKey() != image.cacheKey()) {
        source_ = std::move(image);
        rendered_ = {};
    }
}

void Backdrop::render(const QSize &size, double blur)
{
    if (!hasImage() || size.isEmpty() || (rendered_.size() == size && renderedBlur_ == blur)) {
        return;
    }
    QImage image(size, QImage::Format_ARGB32_Premultiplied);
    if (image.isNull()) {
        return;
    }
    image.fill(Qt::transparent);
    const QRect area(QPoint(), size);
    {
        QPainter painter(&image);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.drawImage(area, source_, coverCrop(source_.size(), size));
    }
    if (blur > 0) {
        // Extend the edge pixels before blurring so the effect never samples transparent margins.
        const int padding = int(std::ceil(4 * blur));
        const auto padded = extendEdges(image, padding);
        if (!padded.isNull()) {
            QGraphicsScene scene;
            auto *item = scene.addPixmap(QPixmap::fromImage(padded));
            auto *effect = new QGraphicsBlurEffect;
            effect->setBlurRadius(2 * blur);
            effect->setBlurHints(QGraphicsBlurEffect::QualityHint);
            item->setGraphicsEffect(effect);
            image.fill(Qt::transparent);
            QPainter painter(&image);
            scene.render(&painter, QRectF(area), QRectF(QPointF(padding, padding), QSizeF(size)));
        }
    }
    rendered_ = std::move(image);
    renderedBlur_ = blur;
}

void Backdrop::paint(QPainter &painter, const QRect &area, const QColor &base, double dim) const
{
    painter.fillRect(area, base);
    if (!hasImage() || area.isEmpty()) {
        return;
    }
    if (rendered_.size() == area.size()) {
        painter.drawImage(area.topLeft(), rendered_);
    } else {
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.drawImage(area, source_, coverCrop(source_.size(), area.size()));
    }
    QColor shade = base;
    shade.setAlphaF(dim);
    painter.fillRect(area, shade);
}

}

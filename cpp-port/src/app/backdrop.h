#pragma once

#include <QImage>

class QColor;
class QPainter;

namespace osu {

class Backdrop {
public:
    void setImage(QImage image);
    const QImage &image() const { return source_; }
    bool hasImage() const { return !source_.isNull(); }
    void render(const QSize &size, double blur);
    void paint(QPainter &painter, const QRect &area, const QColor &base, double dim) const;

private:
    QImage source_;
    QImage rendered_;
    double renderedBlur_ = 0;
};

}

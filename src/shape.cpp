// SPDX-License-Identifier: GPL-3.0-or-later
// The tools are those of Flameshot (GPL-3.0-or-later), by Alejandro Sirgo Rica & Contributors.
// The head of the arrow, the pointer of the counter and the idea behind pixelate come from there.
#include "shape.h"

#include <QFontMetricsF>
#include <QGuiApplication>
#include <QPainter>
#include <algorithm>
#include <cmath>
#include <random>

static constexpr int TextFlags = Qt::AlignLeft | Qt::AlignTop | Qt::TextExpandTabs;

static qreal length(QPointF p)
{
    return std::hypot(p.x(), p.y());
}

QRectF Shape::box() const
{
    return points.isEmpty() ? QRectF() : QRectF(points.first(), points.last()).normalized();
}

bool Shape::isEmpty() const
{
    if (points.isEmpty())
        return true;
    if (kind == Text)
        return text.trimmed().isEmpty();
    if (kind == Counter || kind == Pencil)
        return false;
    if (kind == Pixelate || kind == Invert)
        return box().width() < 2 || box().height() < 2;
    return length(points.last() - points.first()) < 2;
}

QFont Shape::font() const
{
    QFont font = QGuiApplication::font();
    font.setPixelSize(qMax(1, qRound(size)));
    font.setWeight(bold ? QFont::Bold : QFont::Medium);
    font.setItalic(italic);
    font.setHintingPreference(QFont::PreferNoHinting); // the same width at any scale
    return font;
}

QRectF Shape::bounds() const
{
    if (points.isEmpty())
        return {};
    switch (kind) {
    case Text: {
        const QRectF rect = QFontMetricsF(font()).boundingRect(QRectF(0, 0, 1e5, 1e5), TextFlags, text);
        return rect.translated(points.first()).adjusted(-size / 4, -2, size / 4, 2); // the slant of italics
    }
    case Counter: {
        const qreal r = size + 3;
        return QRectF(points.first() - QPointF(r, r), QSizeF(2 * r, 2 * r)).united(QRectF(points.last(), QSizeF(1, 1)).adjusted(-1, -1, 1, 1));
    }
    case Pixelate:
    case Invert:
        return box().adjusted(-2, -2, 2, 2);
    case Arrow: {
        const qreal pad = 6 + size * 2.5;
        return box().adjusted(-pad, -pad, pad, pad);
    }
    default: {
        const qreal pad = size / 2 + 2;
        return points.boundingRect().adjusted(-pad, -pad, pad, pad);
    }
    }
}

QPainterPath Shape::stroke() const
{
    QPainterPath path;
    if (points.isEmpty())
        return path;
    if (kind == Box) {
        const qreal radius = qMin(2 + size, qMin(box().width(), box().height()) / 2);
        path.addRoundedRect(box(), radius, radius);
    } else if (kind == Oval) {
        path.addEllipse(box());
    } else if (kind == Pencil && points.size() > 2) {
        path.moveTo(points.first());
        for (int i = 1; i < points.size() - 1; ++i) // through the middles, so that the corners are round
            path.quadTo(points[i], (points[i] + points[i + 1]) / 2);
        path.lineTo(points.last());
    } else {
        path.moveTo(points.first());
        path.lineTo(points.last() == points.first() ? points.first() + QPointF(0.01, 0) : points.last());
    }
    return path;
}

bool Shape::contains(QPointF point) const
{
    if (!bounds().adjusted(-5, -5, 5, 5).contains(point))
        return false;
    if (kind == Text || kind == Pixelate || kind == Invert)
        return true;
    if (kind == Counter && length(point - points.first()) <= size + 3)
        return true;
    if ((kind == Box || kind == Oval) && filled)
        return stroke().contains(point);
    QPainterPathStroker stroker;
    stroker.setWidth(qMax(size, 12.0));
    return stroker.createStroke(stroke()).contains(point);
}

void Shape::paint(QPainter &painter, const Below &below, int number) const
{
    if (points.isEmpty())
        return;
    painter.save();
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    const QPen pen(color, size, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    switch (kind) {
    case Pencil:
    case Line:
        painter.strokePath(stroke(), pen);
        break;
    case Box:
    case Oval:
        if (filled)
            painter.fillPath(stroke(), color);
        painter.strokePath(stroke(), pen);
        break;
    case Arrow:
        paintArrow(painter);
        break;
    case Text:
        painter.setFont(font());
        painter.setPen(color);
        painter.drawText(QRectF(points.first(), QSizeF(1e5, 1e5)), TextFlags, text);
        break;
    case Counter:
        paintCounter(painter, number);
        break;
    case Marker:
        paintMarker(painter, below);
        break;
    case Pixelate:
    case Invert:
        paintPixels(painter, below);
        break;
    }
    painter.restore();
}

void Shape::paintArrow(QPainter &painter) const
{
    const QPointF tail = points.first(), tip = points.last();
    const qreal whole = length(tip - tail);
    if (whole <= 0)
        return;
    const QPointF along = (tip - tail) / whole, across(-along.y(), along.x());
    const qreal head = qMin(12 + size * 3.2, whole), half = head * 0.42;
    const QPointF base = tip - along * head, notch = tip - along * head * 0.78;
    painter.setPen(QPen(color, size, Qt::SolidLine, Qt::RoundCap));
    if (whole > head)
        painter.drawLine(tail, notch);
    QPainterPath path(tip);
    path.lineTo(base + across * half);
    path.quadTo(notch, notch);
    path.lineTo(base - across * half);
    path.closeSubpath();
    painter.setPen(QPen(color, qMin(size * 0.6, 4.0), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(color);
    painter.drawPath(path);
}

void Shape::paintCounter(QPainter &painter, int number) const
{
    const QPointF middle = points.first(), end = points.last();
    const bool dark = qGray(color.rgb()) < 150;
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    const qreal away = length(end - middle);
    if (away > size + 2) { // what it points to
        const QPointF along = (end - middle) / away, across(-along.y(), along.x());
        painter.drawPolygon(QPolygonF{middle + across * size * 0.8, end, middle - across * size * 0.8});
    }
    painter.setBrush(dark ? Qt::white : QColor(0x1c, 0x1c, 0x1f));
    painter.drawEllipse(middle, size + 2, size + 2);
    painter.setBrush(color);
    painter.drawEllipse(middle, size, size);
    const QString digits = QString::number(number);
    QFont font = QGuiApplication::font();
    font.setBold(true);
    font.setPixelSize(qMax(1, qRound(size * (digits.size() > 2 ? 0.8 : digits.size() > 1 ? 1.0 : 1.2))));
    painter.setFont(font);
    painter.setPen(dark ? Qt::white : QColor(0x1c, 0x1c, 0x1f));
    painter.drawText(QRectF(middle - QPointF(size, size), QSizeF(2 * size, 2 * size)), Qt::AlignCenter, digits);
}

// Ink over paper darkens it. On a dark background that can't be seen, so there it's light instead.
void Shape::paintMarker(QPainter &painter, const Below &below) const
{
    if (below.image.isNull())
        return;
    QImage ink = below.image.convertToFormat(QImage::Format_RGB32);
    ink.setDevicePixelRatio(1);
    const QImage tiny = ink.scaled(8, 8, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    int gray = 0;
    for (int i = 0; i < 64; ++i)
        gray += qGray(tiny.pixel(i % 8, i / 8));
    const bool dark = gray / 64 < 110;
    QPainter wash(&ink);
    wash.setCompositionMode(dark ? QPainter::CompositionMode_Screen : QPainter::CompositionMode_Multiply);
    wash.setOpacity(dark ? 0.42 : 0.6);
    wash.fillRect(ink.rect(), color);
    wash.end();

    QBrush brush(ink);
    brush.setTransform(QTransform::fromTranslate(below.origin.x() / below.ratio, below.origin.y() / below.ratio).scale(1 / below.ratio, 1 / below.ratio));
    painter.strokePath(stroke(), QPen(brush, size, Qt::SolidLine, Qt::FlatCap));
}

// Real pixelation can be undone (https://github.com/bishopfox/unredacter), so as in Flameshot
// the colors come only from the pixels around the area. What is inside of it is never read.
static QImage hide(const Below &below, const QRect &area, int cell)
{
    const QRect all(below.origin, below.image.size());
    const auto pixel = [&](int x, int y) { return QColor(below.image.pixel(QPoint(x, y) - below.origin)); };
    const bool sides[4] = {area.left() - 1 >= all.left(), area.right() + 1 <= all.right(), area.top() - 1 >= all.top(), area.bottom() + 1 <= all.bottom()};
    QImage cells(qMax(1, qCeil(area.width() / qreal(cell))), qMax(1, qCeil(area.height() / qreal(cell))), QImage::Format_RGB32);
    std::mt19937 random(42); // the same each time, so that it doesn't flicker
    std::normal_distribution<qreal> near(0, 2.5 * cell), shade(0, 0.05);
    const auto alongX = [&](qreal at) { return std::clamp(qRound(at + near(random)), qMax(area.left(), all.left()), qMin(area.right(), all.right())); };
    const auto alongY = [&](qreal at) { return std::clamp(qRound(at + near(random)), qMax(area.top(), all.top()), qMin(area.bottom(), all.bottom())); };
    for (int y = 0; y < cells.height(); ++y) {
        for (int x = 0; x < cells.width(); ++x) {
            const qreal cx = area.left() + (x + 0.5) * cell, cy = area.top() + (y + 0.5) * cell;
            const qreal far[4] = {cx - area.left(), area.right() + 1 - cx, cy - area.top(), area.bottom() + 1 - cy};
            qreal sum[3] = {0, 0, 0}, total = 0;
            for (int i = 0; i < 4; ++i) {
                if (!sides[i])
                    continue;
                const QColor c = i == 0 ? pixel(area.left() - 1, alongY(cy)) : i == 1 ? pixel(area.right() + 1, alongY(cy))
                    : i == 2 ? pixel(alongX(cx), area.top() - 1) : pixel(alongX(cx), area.bottom() + 1);
                const qreal weight = 1 / qMax(1.0, far[i]);
                sum[0] += c.redF() * weight;
                sum[1] += c.greenF() * weight;
                sum[2] += c.blueF() * weight;
                total += weight;
            }
            const qreal noise = shade(random);
            const auto mix = [&](int i) { return qRound(255 * std::clamp((total > 0 ? sum[i] / total : 0.5) + noise, 0.0, 1.0)); };
            cells.setPixel(x, y, qRgb(mix(0), mix(1), mix(2)));
        }
    }
    return cells;
}

void Shape::paintPixels(QPainter &painter, const Below &below) const
{
    if (below.image.isNull())
        return;
    const QRectF wanted(box().topLeft() * below.ratio, box().size() * below.ratio);
    const QRect area = wanted.toRect() & QRect(below.origin, below.image.size());
    if (area.isEmpty())
        return;
    const QRectF target(QPointF(area.topLeft()) / below.ratio, QSizeF(area.size()) / below.ratio);
    painter.setRenderHint(QPainter::Antialiasing, false);
    if (kind == Invert) {
        QImage image = below.image.copy(area.translated(-below.origin));
        image.setDevicePixelRatio(1);
        image.invertPixels();
        painter.drawImage(target, image);
        return;
    }
    const int cell = qMax(4, qRound(size * below.ratio));
    const QImage cells = hide(below, area, cell);
    painter.setClipRect(target);
    painter.drawImage(QRectF(target.topLeft(), QSizeF(cells.size()) * cell / below.ratio), cells);
}

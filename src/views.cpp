// SPDX-License-Identifier: GPL-3.0-or-later
#include "views.h"

#include <QPainter>
#include <QPainterPath>
#include <QQuickWindow>
#include <QSGImageNode>
#include <algorithm>
#include <cmath>

void Picture::setImage(const QImage &image)
{
    m_image = image;
    m_fresh = true;
    update();
    Q_EMIT imageChanged();
}

QSGNode *Picture::updatePaintNode(QSGNode *old, UpdatePaintNodeData *)
{
    auto *node = static_cast<QSGImageNode *>(old);
    if (m_image.isNull() || width() <= 0 || height() <= 0) {
        delete node;
        return nullptr;
    }
    if (!node) {
        node = window()->createImageNode();
        node->setOwnsTexture(true);
        m_fresh = true;
    }
    if (m_fresh)
        node->setTexture(window()->createTextureFromImage(m_image, m_image.hasAlphaChannel() ? QQuickWindow::CreateTextureOptions() : QQuickWindow::TextureIsOpaque));
    m_fresh = false;
    node->setRect(boundingRect());
    const bool exact = std::abs(width() * window()->effectiveDevicePixelRatio() - m_image.width()) < 1;
    node->setFiltering(exact ? QSGTexture::Nearest : QSGTexture::Linear);
    return node;
}

Loupe::Loupe()
{
    connect(this, &Loupe::changed, this, [this] { update(); });
}

void Loupe::paint(QPainter *painter)
{
    if (!m_board)
        return;
    constexpr int across = 15; // odd: one pixel is in the middle
    const qreal cell = width() / across;
    const QPoint middle(std::floor(m_point.x() * m_board->ratio()), std::floor(m_point.y() * m_board->ratio()));
    const QImage part = m_board->image().copy(QRect(middle - QPoint(across / 2, across / 2), QSize(across, across)));
    painter->setRenderHint(QPainter::Antialiasing);
    QPainterPath circle;
    circle.addEllipse(boundingRect());
    painter->fillPath(circle, Qt::black);
    QBrush brush(part);
    brush.setTransform(QTransform::fromScale(cell, cell));
    painter->fillPath(circle, brush);
    painter->setClipPath(circle);
    painter->setPen(QPen(QColor(128, 128, 128, 60), 0.6));
    for (int i = 1; i < across; ++i) {
        painter->drawLine(QPointF(i * cell, 0), QPointF(i * cell, height()));
        painter->drawLine(QPointF(0, i * cell), QPointF(width(), i * cell));
    }
    const QRectF center(across / 2 * cell, across / 2 * cell, cell, cell);
    painter->setPen(QPen(QColor(0, 0, 0, 160), 3));
    painter->drawRect(center);
    painter->setPen(QPen(Qt::white, 1.4));
    painter->drawRect(center);
}

Frost::Frost()
{
    connect(this, &Frost::changed, this, [this] { update(); });
}

// Small and soft: enlarged again, it's the picture behind thick glass.
static QImage blurred(const QImage &image)
{
    static QList<std::pair<qint64, QImage>> known; // one for each screen
    for (const auto &[key, result] : std::as_const(known))
        if (key == image.cacheKey())
            return result;
    QImage small = image.scaled(QSize(qMax(2, image.width() / 12), qMax(2, image.height() / 12)), Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                       .convertToFormat(QImage::Format_RGB32);
    const int w = small.width(), h = small.height();
    QImage other(small.size(), small.format());
    const auto pass = [](const QImage &from, QImage &to, int length, int lines, bool across) {
        constexpr int reach = 2;
        for (int line = 0; line < lines; ++line) {
            for (int i = 0; i < length; ++i) {
                int r = 0, g = 0, b = 0;
                for (int k = -reach; k <= reach; ++k) {
                    const int at = std::clamp(i + k, 0, length - 1);
                    const QRgb c = across ? reinterpret_cast<const QRgb *>(from.constScanLine(line))[at] : reinterpret_cast<const QRgb *>(from.constScanLine(at))[line];
                    r += qRed(c);
                    g += qGreen(c);
                    b += qBlue(c);
                }
                constexpr int n = 2 * reach + 1;
                (across ? reinterpret_cast<QRgb *>(to.scanLine(line))[i] : reinterpret_cast<QRgb *>(to.scanLine(i))[line]) = qRgb(r / n, g / n, b / n);
            }
        }
    };
    for (int i = 0; i < 2; ++i) {
        pass(small, other, w, h, true);
        pass(other, small, h, w, false);
    }
    known.append({image.cacheKey(), small});
    if (known.size() > 8)
        known.removeFirst();
    return small;
}

const QImage &Frost::shadow()
{
    const QSize size = boundingRect().size().toSize();
    if (m_shadow.size() == size)
        return m_shadow;
    m_shadow = QImage(size, QImage::Format_ARGB32_Premultiplied);
    m_shadow.fill(Qt::transparent);
    const QRectF box = boundingRect().adjusted(m_spread, m_spread, -m_spread, -m_spread).translated(0, 6);
    for (int y = 0; y < size.height(); ++y) {
        auto *line = reinterpret_cast<QRgb *>(m_shadow.scanLine(y));
        for (int x = 0; x < size.width(); ++x) {
            const qreal dx = std::abs(x + 0.5 - box.center().x()) - box.width() / 2 + m_radius, dy = std::abs(y + 0.5 - box.center().y()) - box.height() / 2 + m_radius;
            const qreal away = std::hypot(qMax(dx, 0.0), qMax(dy, 0.0)) + qMin(qMax(dx, dy), 0.0) - m_radius;
            const qreal part = std::clamp(1 - away / (m_spread - 6), 0.0, 1.0);
            line[x] = qRgba(0, 0, 0, qRound(105 * part * part));
        }
    }
    return m_shadow;
}

void Frost::paint(QPainter *painter)
{
    const QRectF box = boundingRect().adjusted(m_spread, m_spread, -m_spread, -m_spread);
    if (box.isEmpty())
        return;
    painter->setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    painter->drawImage(QPointF(), shadow());
    QPainterPath shape;
    const qreal radius = qMin(m_radius, qMin(box.width(), box.height()) / 2);
    shape.addRoundedRect(box, radius, radius);
    if (!m_image.isNull() && !m_part.isEmpty()) {
        const QImage soft = blurred(m_image);
        QBrush brush(soft);
        const qreal sx = box.width() / (m_part.width() * soft.width()), sy = box.height() / (m_part.height() * soft.height());
        brush.setTransform(QTransform::fromTranslate(box.x(), box.y()).scale(sx, sy).translate(-m_part.x() * soft.width(), -m_part.y() * soft.height()));
        painter->fillPath(shape, brush);
        painter->fillPath(shape, QColor::fromRgbF(0, 0, 0, m_shade));
    } else {
        QColor solid = m_tint;
        solid.setAlpha(255);
        painter->fillPath(shape, solid);
    }
    painter->fillPath(shape, m_tint);
    QLinearGradient light(box.topLeft(), box.bottomLeft()); // the edge catches more of it above
    light.setColorAt(0, m_edge);
    QColor low = m_edge;
    low.setAlphaF(low.alphaF() * 0.45);
    light.setColorAt(1, low);
    QPainterPath line;
    line.addRoundedRect(box.adjusted(0.5, 0.5, -0.5, -0.5), radius - 0.5, radius - 0.5);
    painter->strokePath(line, QPen(QBrush(light), 1));
}

// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "board.h"

#include <QImage>
#include <QQuickItem>

// An image, pixel by pixel.
class Picture : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QImage image READ image WRITE setImage NOTIFY imageChanged)

public:
    Picture() { setFlag(ItemHasContents); }
    QImage image() const { return m_image; }
    void setImage(const QImage &image);

Q_SIGNALS:
    void imageChanged();

protected:
    QSGNode *updatePaintNode(QSGNode *node, UpdatePaintNodeData *) override;

private:
    QImage m_image;
    bool m_fresh = false;
};

// The pixels around a point, enlarged in a circle.
class Loupe : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(Board *board MEMBER m_board NOTIFY changed)
    Q_PROPERTY(QPointF point MEMBER m_point NOTIFY changed)

public:
    Loupe();
    void paint(QPainter *painter) override;

Q_SIGNALS:
    void changed();

private:
    QPointer<Board> m_board;
    QPointF m_point;
};

// Blurs a part of the picture, with round corners and a shadow around. It's done here and not
// with shaders since Qt Quick may be drawing without a GPU, which is a choice in the settings of Plasma.
class Frost : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QImage image MEMBER m_image NOTIFY changed)
    Q_PROPERTY(QRectF part MEMBER m_part NOTIFY changed) // what is behind, from 0 to 1
    Q_PROPERTY(qreal radius MEMBER m_radius NOTIFY changed)
    Q_PROPERTY(qreal shade MEMBER m_shade NOTIFY changed) // how dark the picture is there
    Q_PROPERTY(QColor tint MEMBER m_tint NOTIFY changed)
    Q_PROPERTY(QColor edge MEMBER m_edge NOTIFY changed)
    Q_PROPERTY(int spread MEMBER m_spread CONSTANT) // of the shadow, outside of the glass

public:
    Frost();
    void paint(QPainter *painter) override;

Q_SIGNALS:
    void changed();

private:
    const QImage &shadow();
    QImage m_image, m_shadow;
    QRectF m_part;
    QColor m_tint, m_edge;
    qreal m_radius = 0, m_shade = 0;
    int m_spread = 28;
};

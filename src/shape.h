// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QColor>
#include <QImage>
#include <QPainterPath>
#include <QPolygonF>
#include <QString>

// The pixels under a shape: a part of the screenshot with what was drawn before.
struct Below {
    QImage image;
    QPoint origin; // of the image in the screenshot, in pixels
    qreal ratio = 1; // pixels for each point
};

// One thing drawn on the screenshot. Everything is in points of the screen.
struct Shape {
    Q_GADGET
public:
    enum Kind { Pencil, Line, Arrow, Box, Oval, Marker, Text, Counter, Pixelate, Invert };
    Q_ENUM(Kind)

    Kind kind = Pencil;
    QPolygonF points;
    QColor color = Qt::red;
    qreal size = 4;
    QString text;
    bool filled = false;
    bool bold = false;
    bool italic = false;

    bool isEmpty() const; // too small to be seen
    bool readsBelow() const { return kind == Marker || kind == Pixelate || kind == Invert; }
    QRectF box() const; // between its first and last points
    QRectF bounds() const; // everything it paints
    bool contains(QPointF point) const;
    QFont font() const;
    void paint(QPainter &painter, const Below &below, int number) const;

private:
    QPainterPath stroke() const;
    void paintArrow(QPainter &painter) const;
    void paintCounter(QPainter &painter, int number) const;
    void paintMarker(QPainter &painter, const Below &below) const;
    void paintPixels(QPainter &painter, const Below &below) const;
};

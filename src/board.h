// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "shape.h"

#include <QAbstractListModel>
#include <QQuickPaintedItem>
#include <QtQmlIntegration/qqmlintegration.h>

// The enum of the tools, for QML.
namespace ToolNamespace
{
Q_NAMESPACE
QML_FOREIGN_NAMESPACE(Shape)
QML_NAMED_ELEMENT(Tool)
}

// The screenshot of one screen and what is drawn on it.
class Board : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("There is one for each screen")
    Q_PROPERTY(QImage image READ image CONSTANT)
    Q_PROPERTY(qreal ratio READ ratio CONSTANT)
    Q_PROPERTY(QRect geometry READ geometry CONSTANT)
    Q_PROPERTY(QList<QRectF> windows READ windows CONSTANT)
    Q_PROPERTY(int count READ count NOTIFY edited)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY edited)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY edited)
    Q_PROPERTY(int selected READ selected WRITE select NOTIFY selectedChanged)
    Q_PROPERTY(QVariantMap style READ style NOTIFY styleChanged) // of what is selected

public:
    Board(const QImage &image, qreal ratio, const QRect &geometry = {}, const QList<QRectF> &windows = {}, QObject *parent = nullptr);

    QImage image() const { return m_image; }
    qreal ratio() const { return m_ratio; }
    QRect geometry() const { return m_geometry; } // of the screen
    QList<QRectF> windows() const { return m_windows; } // the ones that are seen, from the top
    int count() const { return m_shapes.size(); }
    const Shape &at(int index) const { return m_shapes[index]; }
    bool canUndo() const { return !m_undo.isEmpty(); }
    bool canRedo() const { return !m_redo.isEmpty(); }
    int selected() const { return m_selected; }
    Q_INVOKABLE void select(int index);
    QVariantMap style() const;
    int rowCount(const QModelIndex &parent = {}) const override { return parent.isValid() ? 0 : m_shapes.size(); }
    QVariant data(const QModelIndex &, int) const override { return {}; }
    QHash<int, QByteArray> roleNames() const override { return {}; }

    Q_INVOKABLE void begin(int kind, QPointF point, const QVariantMap &style);
    Q_INVOKABLE void drag(QPointF point, bool straight);
    Q_INVOKABLE bool end(); // false if there was nothing to keep
    Q_INVOKABLE void put(int index, const QString &text, QPointF point, const QVariantMap &style); // index -1 for a new one
    Q_INVOKABLE void restyle(const QVariantMap &style);
    Q_INVOKABLE void move(QPointF by);
    Q_INVOKABLE void settle() { m_mark.clear(); } // the next change is another step to undo
    Q_INVOKABLE void remove();
    Q_INVOKABLE void undo() { travel(m_undo, m_redo); }
    Q_INVOKABLE void redo() { travel(m_redo, m_undo); }
    Q_INVOKABLE int hit(QPointF point) const;
    Q_INVOKABLE QRectF area(int index) const; // in whole pixels of the screen
    Q_INVOKABLE QColor colorAt(QPointF point) const;
    Q_INVOKABLE QImage render(QRectF area) const;

    Below below(int index) const;
    int number(int index) const; // of a counter

Q_SIGNALS:
    void edited();
    void changed(int index); // and everything over it that reads what is below
    void selectedChanged();
    void styleChanged();

private:
    using Shapes = QList<Shape>;
    void keep(const QString &mark = {});
    void travel(QList<Shapes> &from, QList<Shapes> &to);
    QRect pixels(const QRectF &rect) const;
    void compose(QImage &image, QPoint origin, int count) const;
    static void apply(Shape &shape, const QVariantMap &style);

    QImage m_image;
    qreal m_ratio;
    QRect m_geometry;
    QList<QRectF> m_windows;
    Shapes m_shapes;
    QList<Shapes> m_undo, m_redo, m_lost;
    QString m_mark;
    int m_selected = -1;
};

// Draws one shape of the board. Each one is its own layer, so moving it is free.
class Ink : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(Board *board READ board WRITE setBoard NOTIFY boardChanged)
    Q_PROPERTY(int index READ index WRITE setIndex NOTIFY indexChanged)

public:
    Board *board() const { return m_board; }
    void setBoard(Board *board);
    int index() const { return m_index; }
    void setIndex(int index);
    void paint(QPainter *painter) override;

Q_SIGNALS:
    void boardChanged();
    void indexChanged();

private:
    void refresh();
    QPointer<Board> m_board;
    int m_index = -1;
};

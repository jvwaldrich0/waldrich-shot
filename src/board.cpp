// SPDX-License-Identifier: GPL-3.0-or-later
#include "board.h"

#include <QPainter>
#include <cmath>

Board::Board(const QImage &image, qreal ratio, const QRect &geometry, const QList<QRectF> &windows, QObject *parent)
    : QAbstractListModel(parent)
    , m_image(image.convertToFormat(QImage::Format_RGB32))
    , m_ratio(ratio)
    , m_geometry(geometry)
    , m_windows(windows)
{
    m_image.setDevicePixelRatio(1);
}

void Board::apply(Shape &shape, const QVariantMap &style)
{
    const auto read = [&](const char *name, auto &value) {
        const QVariant given = style.value(QLatin1String(name));
        if (given.isValid())
            value = given.value<std::decay_t<decltype(value)>>();
    };
    read("color", shape.color);
    read("size", shape.size);
    read("filled", shape.filled);
    read("bold", shape.bold);
    read("italic", shape.italic);
}

QVariantMap Board::style() const
{
    if (m_selected < 0)
        return {};
    const Shape &s = m_shapes[m_selected];
    return {{QStringLiteral("kind"), int(s.kind)}, {QStringLiteral("color"), s.color}, {QStringLiteral("size"), s.size}, {QStringLiteral("filled"), s.filled},
        {QStringLiteral("bold"), s.bold}, {QStringLiteral("italic"), s.italic}, {QStringLiteral("text"), s.text}, {QStringLiteral("point"), s.points.value(0)}};
}

void Board::select(int index)
{
    index = index >= 0 && index < m_shapes.size() ? index : -1;
    m_mark.clear();
    if (index == m_selected)
        return;
    m_selected = index;
    Q_EMIT selectedChanged();
    Q_EMIT styleChanged();
}

// Before each change. Those with the same mark, one after the other, are undone together.
void Board::keep(const QString &mark)
{
    if (!mark.isEmpty() && mark == m_mark)
        return;
    m_mark = mark;
    m_undo.append(m_shapes);
    m_redo.clear();
}

void Board::travel(QList<Shapes> &from, QList<Shapes> &to)
{
    if (from.isEmpty())
        return;
    select(-1);
    beginResetModel();
    to.append(m_shapes);
    m_shapes = from.takeLast();
    endResetModel();
    Q_EMIT edited();
}

void Board::begin(int kind, QPointF point, const QVariantMap &style)
{
    select(-1);
    const auto redo = m_redo;
    keep();
    m_lost = redo;
    Shape shape;
    shape.kind = Shape::Kind(kind);
    shape.points = {point, point};
    apply(shape, style);
    beginInsertRows({}, m_shapes.size(), m_shapes.size());
    m_shapes.append(shape);
    endInsertRows();
    Q_EMIT edited();
}

void Board::drag(QPointF point, bool straight)
{
    if (m_shapes.isEmpty())
        return;
    Shape &shape = m_shapes.last();
    const QPointF from = shape.points.first(), by = point - from;
    if (straight && (shape.kind == Shape::Box || shape.kind == Shape::Oval || shape.kind == Shape::Pixelate || shape.kind == Shape::Invert)) {
        const qreal side = qMax(std::abs(by.x()), std::abs(by.y()));
        point = from + QPointF(std::copysign(side, by.x()), std::copysign(side, by.y()));
    } else if (straight) { // horizontal, vertical or diagonal
        const qreal step = M_PI / 4, angle = std::round(std::atan2(by.y(), by.x()) / step) * step;
        const qreal far = by.x() * std::cos(angle) + by.y() * std::sin(angle);
        point = from + QPointF(std::cos(angle), std::sin(angle)) * far;
    }
    if (shape.kind == Shape::Pencil && !straight) {
        if (QLineF(shape.points.last(), point).length() < 1.5)
            return;
        shape.points.append(point);
    } else {
        shape.points = {from, point};
    }
    Q_EMIT changed(m_shapes.size() - 1);
}

bool Board::end()
{
    if (m_shapes.isEmpty() || !m_shapes.last().isEmpty())
        return !m_shapes.isEmpty();
    beginRemoveRows({}, m_shapes.size() - 1, m_shapes.size() - 1);
    m_shapes.removeLast();
    endRemoveRows();
    m_undo.removeLast();
    m_redo = m_lost; // nothing happened
    Q_EMIT edited();
    return false;
}

void Board::put(int index, const QString &text, QPointF point, const QVariantMap &style)
{
    if (index >= 0 && index < m_shapes.size()) {
        if (text.trimmed().isEmpty()) {
            select(index);
            remove();
        } else if (m_shapes[index].text != text) {
            keep();
            m_shapes[index].text = text;
            Q_EMIT edited();
            Q_EMIT changed(index);
        }
        return;
    }
    if (text.trimmed().isEmpty())
        return;
    begin(Shape::Text, point, style);
    m_shapes.last().text = text;
    Q_EMIT changed(m_shapes.size() - 1);
}

void Board::restyle(const QVariantMap &style)
{
    if (m_selected < 0)
        return;
    keep(QStringLiteral("style ") + style.keys().join(QLatin1Char(' ')));
    apply(m_shapes[m_selected], style);
    Q_EMIT edited();
    Q_EMIT changed(m_selected);
    Q_EMIT styleChanged();
}

void Board::move(QPointF by)
{
    if (m_selected < 0 || by.isNull())
        return;
    keep(QStringLiteral("move"));
    m_shapes[m_selected].points.translate(by);
    Q_EMIT edited();
    Q_EMIT changed(m_selected);
}

void Board::remove()
{
    const int index = m_selected;
    if (index < 0)
        return;
    select(-1);
    keep();
    beginRemoveRows({}, index, index);
    m_shapes.removeAt(index);
    endRemoveRows();
    Q_EMIT edited();
    for (int i = index; i < m_shapes.size(); ++i) // the counters that follow have another number
        if (m_shapes[i].kind == Shape::Counter)
            Q_EMIT changed(i);
    if (index < m_shapes.size())
        Q_EMIT changed(index);
}

int Board::hit(QPointF point) const
{
    for (int i = m_shapes.size() - 1; i >= 0; --i)
        if (m_shapes[i].contains(point))
            return i;
    return -1;
}

int Board::number(int index) const
{
    return std::count_if(m_shapes.begin(), m_shapes.begin() + index + 1, [](const Shape &s) { return s.kind == Shape::Counter; });
}

QRect Board::pixels(const QRectF &rect) const
{
    const QPoint from(std::floor(rect.left() * m_ratio + 1e-3), std::floor(rect.top() * m_ratio + 1e-3));
    const QPoint to(std::ceil(rect.right() * m_ratio - 1e-3), std::ceil(rect.bottom() * m_ratio - 1e-3));
    return QRect(from, to - QPoint(1, 1)) & m_image.rect();
}

QRectF Board::area(int index) const
{
    if (index < 0 || index >= m_shapes.size())
        return {};
    const QRect area = pixels(m_shapes[index].bounds());
    return QRectF(QPointF(area.topLeft()) / m_ratio, QSizeF(area.size()) / m_ratio);
}

QColor Board::colorAt(QPointF point) const
{
    const QPoint at(point.x() * m_ratio, point.y() * m_ratio);
    return m_image.rect().contains(at) ? QColor(m_image.pixel(at)) : QColor();
}

void Board::compose(QImage &image, QPoint origin, int count) const
{
    for (int i = 0; i < count; ++i) {
        const Shape &shape = m_shapes[i];
        const QRect touched = pixels(shape.bounds()) & QRect(origin, image.size());
        if (touched.isEmpty())
            continue;
        Below below;
        if (shape.readsBelow())
            below = {image.copy(touched.translated(-origin)), touched.topLeft(), m_ratio};
        QPainter painter(&image);
        painter.translate(-origin);
        painter.scale(m_ratio, m_ratio);
        shape.paint(painter, below, number(i));
    }
}

Below Board::below(int index) const
{
    QRect area = pixels(m_shapes[index].bounds());
    if (area.isEmpty())
        return {};
    const QRect wanted = area;
    // what is below may itself read a bit further away
    for (int i = index - 1; i >= 0; --i)
        if (const QRect other = pixels(m_shapes[i].bounds()); m_shapes[i].readsBelow() && other.intersects(area))
            area |= other;
    QImage image = m_image.copy(area);
    compose(image, area.topLeft(), index);
    return {image.copy(wanted.translated(-area.topLeft())), wanted.topLeft(), m_ratio};
}

QImage Board::render(QRectF area) const
{
    const QRect rect = QRectF(area.topLeft() * m_ratio, area.size() * m_ratio).toRect() & m_image.rect();
    if (m_shapes.isEmpty())
        return m_image.copy(rect);
    QImage image = m_image.copy();
    compose(image, {}, m_shapes.size());
    return image.copy(rect);
}

void Ink::setBoard(Board *board)
{
    if (board == m_board)
        return;
    if (m_board)
        m_board->disconnect(this);
    m_board = board;
    if (board) {
        connect(board, &Board::changed, this, [this](int index) {
            if (index == m_index || (m_index > index && m_index < m_board->count() && m_board->at(m_index).readsBelow()))
                refresh();
        });
    }
    refresh();
    Q_EMIT boardChanged();
}

void Ink::setIndex(int index)
{
    if (index == m_index)
        return;
    m_index = index;
    refresh();
    Q_EMIT indexChanged();
}

void Ink::refresh()
{
    if (!m_board || m_index < 0 || m_index >= m_board->count())
        return;
    const QRectF area = m_board->area(m_index);
    setPosition(area.topLeft());
    setSize(area.size());
    update();
}

void Ink::paint(QPainter *painter)
{
    if (!m_board || m_index < 0 || m_index >= m_board->count())
        return;
    const Shape &shape = m_board->at(m_index);
    painter->translate(-position());
    shape.paint(*painter, shape.readsBelow() ? m_board->below(m_index) : Below(), m_board->number(m_index));
}

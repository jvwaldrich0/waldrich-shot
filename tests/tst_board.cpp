// SPDX-License-Identifier: GPL-3.0-or-later
#include "board.h"

#include <QPainter>
#include <QTest>

using namespace Qt::StringLiterals;

class TestBoard : public QObject
{
    Q_OBJECT

    static QImage paper(QColor color = Qt::white)
    {
        QImage image(400, 300, QImage::Format_RGB32);
        image.fill(color);
        return image;
    }
    static QVariantMap style(QColor color, qreal size, bool filled = false) { return {{u"color"_s, color}, {u"size"_s, size}, {u"filled"_s, filled}}; }
    static void draw(Board &board, Shape::Kind kind, QPointF from, QPointF to, const QVariantMap &style)
    {
        board.begin(kind, from, style);
        board.drag(to, false);
        board.end();
    }

private Q_SLOTS:
    void rendersInPixels()
    {
        Board board(paper(), 1.25); // 320 × 240 points
        draw(board, Shape::Box, {40, 40}, {120, 80}, style(Qt::red, 2, true));
        const QImage image = board.render({40, 40, 80, 40});
        QCOMPARE(image.size(), QSize(100, 50));
        QCOMPARE(image.pixelColor(50, 25), QColor(Qt::red));
        QCOMPARE(board.render({0, 0, 320, 240}).pixelColor(10, 10), QColor(Qt::white));
    }

    // What the screen shows, each shape in its own layer, is what is saved.
    void layersMatchTheResult()
    {
        QImage back = paper(QColor(230, 220, 200));
        QPainter p(&back);
        for (int i = 0; i < 40; ++i)
            p.fillRect(i * 11, i * 7, 6, 5, QColor::fromHsv(i * 9, 200, 200));
        p.end();
        Board board(back, 1.25);
        draw(board, Shape::Arrow, {20, 20}, {200, 150}, style(Qt::red, 4));
        draw(board, Shape::Marker, {10, 60}, {250, 60}, style(Qt::yellow, 30));
        draw(board, Shape::Pixelate, {60, 30}, {160, 120}, style(Qt::red, 8));
        draw(board, Shape::Invert, {100, 50}, {260, 200}, style(Qt::red, 1));
        draw(board, Shape::Counter, {150, 100}, {220, 110}, style(Qt::blue, 16));
        QImage layers = back.copy();
        QPainter painter(&layers);
        painter.scale(1.25, 1.25);
        for (int i = 0; i < board.count(); ++i)
            board.at(i).paint(painter, board.at(i).readsBelow() ? board.below(i) : Below(), board.number(i));
        painter.end();
        const QImage result = board.render({0, 0, 320, 240});
        int worst = 0;
        for (int y = 0; y < 300; ++y)
            for (int x = 0; x < 400; ++x)
                worst = qMax(worst, qAbs(qGray(layers.pixel(x, y)) - qGray(result.pixel(x, y))));
        QVERIFY2(worst <= 3, qPrintable(QString::number(worst)));
    }

    void pixelateNeverReadsWhatItHides()
    {
        const auto hidden = [](QColor secret) {
            QImage image = paper();
            QPainter p(&image);
            p.fillRect(101, 101, 78, 38, secret);
            p.end();
            Board board(image, 1);
            draw(board, Shape::Pixelate, {100, 100}, {180, 140}, style(Qt::red, 6));
            return board.render({0, 0, 400, 300});
        };
        QCOMPARE(hidden(Qt::black), hidden(Qt::green));
        QVERIFY(hidden(Qt::black).pixelColor(140, 120).lightness() > 180);
    }
    void pixelateAtTheEdges()
    {
        QImage image = paper();
        image.setPixelColor(0, 0, Qt::black);
        Board board(image, 1);
        draw(board, Shape::Pixelate, {-20, -20}, {500, 500}, style(Qt::red, 6)); // nothing around to copy from
        QVERIFY(qAbs(board.render({0, 0, 400, 300}).pixelColor(3, 3).lightness() - 128) < 60);
    }

    void undoAndRedo()
    {
        Board board(paper(), 1);
        draw(board, Shape::Line, {10, 10}, {90, 90}, style(Qt::red, 4));
        draw(board, Shape::Line, {10, 90}, {90, 10}, style(Qt::red, 4));
        board.select(1);
        board.move({5, 0});
        board.move({5, 0}); // the same drag
        board.settle();
        QCOMPARE(board.at(1).points.first(), QPointF(20, 90));
        board.undo();
        QCOMPARE(board.at(1).points.first(), QPointF(10, 90));
        board.undo();
        QCOMPARE(board.count(), 1);
        board.redo();
        board.redo();
        QCOMPARE(board.at(1).points.first(), QPointF(20, 90));
        QVERIFY(!board.canRedo());
        board.undo();
        draw(board, Shape::Line, {1, 1}, {50, 1}, style(Qt::red, 4));
        QVERIFY(!board.canRedo());
    }
    void aClickLeavesNothing()
    {
        Board board(paper(), 1);
        for (int kind : {Shape::Line, Shape::Arrow, Shape::Box, Shape::Oval, Shape::Marker, Shape::Pixelate, Shape::Invert}) {
            board.begin(kind, {10, 10}, {});
            QVERIFY(!board.end());
        }
        QCOMPARE(board.count(), 0);
        QVERIFY(!board.canUndo());
        board.put(-1, u"  \n"_s, {10, 10}, {});
        QCOMPARE(board.count(), 0);
    }
    void aClickKeepsTheRedo()
    {
        Board board(paper(), 1);
        draw(board, Shape::Line, {10, 10}, {90, 90}, style(Qt::red, 4));
        board.undo();
        board.begin(Shape::Line, {10, 10}, {});
        board.end();
        QVERIFY(board.canRedo());
    }

    void straight()
    {
        Board board(paper(), 1);
        board.begin(Shape::Arrow, {100, 100}, {});
        board.drag({180, 108}, true);
        QCOMPARE(board.at(0).points.last().toPoint(), QPoint(180, 100));
        board.end();
        board.begin(Shape::Box, {100, 100}, {});
        board.drag({60, 120}, true);
        QCOMPARE(board.at(1).points.last(), QPointF(60, 140));
    }

    void countersFollowTheOrder()
    {
        Board board(paper(), 1);
        for (int i = 0; i < 3; ++i)
            draw(board, Shape::Counter, {50.0 * (i + 1), 50}, {50.0 * (i + 1), 50}, style(Qt::red, 16));
        QCOMPARE(board.number(2), 3);
        board.select(0);
        board.remove();
        QCOMPARE(board.number(1), 2);
    }

    void hits()
    {
        Board board(paper(), 1);
        draw(board, Shape::Box, {50, 50}, {150, 150}, style(Qt::red, 4));
        QCOMPARE(board.hit({100, 100}), -1); // it's hollow
        QCOMPARE(board.hit({52, 100}), 0);
        board.select(0);
        board.restyle(style(Qt::blue, 4, true));
        QCOMPARE(board.hit({100, 100}), 0);
        board.put(-1, u"Hello"_s, {200, 200}, style(Qt::red, 24));
        QCOMPARE(board.hit({215, 215}), 1);
        board.put(1, u""_s, {}, {}); // emptied while editing
        QCOMPARE(board.count(), 1);
    }

    void markerIsSeenOnBothBackgrounds()
    {
        for (const QColor back : {QColor(Qt::white), QColor(30, 30, 34)}) {
            Board board(paper(back), 1);
            draw(board, Shape::Marker, {50, 100}, {250, 100}, style(QColor(0xff, 0xcc, 0), 30));
            const QColor seen = board.render({0, 0, 400, 300}).pixelColor(150, 100);
            QVERIFY(qAbs(seen.blue() - back.blue()) + qAbs(seen.red() - back.red()) > 60);
        }
    }
};

QTEST_MAIN(TestBoard)
#include "tst_board.moc"

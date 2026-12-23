// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QImage>
#include <QList>
#include <QRect>

class QScreen;

// Pictures of the screens. On X11 they are read directly; on Wayland KWin gives them, or else the portal.
namespace Grab
{
struct Shot {
    QScreen *screen;
    QImage image; // in the pixels of the screen
    qreal ratio;
};
QList<Shot> all(QString *error);
QImage join(const QList<Shot> &shots); // side by side, as the screens are
QList<QRectF> windows(QScreen *screen); // in points of the screen, from the top. Only X11 tells
QScreen *underMouse();
}

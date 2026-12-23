// SPDX-License-Identifier: GPL-3.0-or-later
#include "grab.h"
#include "portal.h"

#include <KWindowInfo>
#include <KWindowSystem>
#include <KX11Extras>
#include <QCursor>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusPendingReply>
#include <QDBusUnixFileDescriptor>
#include <QFile>
#include <QGuiApplication>
#include <QPainter>
#include <QPixmap>
#include <QScreen>
#include <QUrl>
#include <fcntl.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

// Where the screen starts, in pixels.
static QPoint origin(const QScreen *screen)
{
    const QPoint at = screen->geometry().topLeft();
    return KWindowSystem::isPlatformX11() ? at : (QPointF(at) * screen->devicePixelRatio()).toPoint(); // X11 keeps it in pixels
}

static QImage fromKWin(QScreen *screen)
{
    int ends[2];
    if (pipe2(ends, O_CLOEXEC) != 0)
        return {};
    QFile pipe;
    if (!pipe.open(ends[0], QIODevice::ReadOnly, QFileDevice::AutoCloseHandle)) {
        close(ends[0]);
        close(ends[1]);
        return {};
    }
    QDBusMessage call = QDBusMessage::createMethodCall(u"org.kde.KWin"_s, u"/org/kde/KWin/ScreenShot2"_s, u"org.kde.KWin.ScreenShot2"_s, u"CaptureScreen"_s);
    call << screen->name() << QVariantMap{{u"native-resolution"_s, true}} << QVariant::fromValue(QDBusUnixFileDescriptor(ends[1]));
    QDBusPendingReply<QVariantMap> reply = QDBusConnection::sessionBus().asyncCall(call, 5000);
    close(ends[1]);
    call = {}; // it has its own copy of the end that writes
    reply.waitForFinished();
    if (reply.isError())
        return {};
    const QVariantMap about = reply.value();
    const int width = about.value(u"width"_s).toInt(), height = about.value(u"height"_s).toInt(), stride = about.value(u"stride"_s).toInt();
    if (width <= 0 || height <= 0 || stride < width * 4)
        return {};
    QByteArray bytes;
    const qsizetype size = qsizetype(stride) * height;
    while (bytes.size() < size) {
        const QByteArray more = pipe.read(size - bytes.size());
        if (more.isEmpty())
            return {};
        bytes += more;
    }
    return QImage(reinterpret_cast<const uchar *>(bytes.constData()), width, height, stride, QImage::Format(about.value(u"format"_s).toUInt())).copy();
}

static QImage fromPortal(QString *error)
{
    const QVariantMap result = Portal::call(u"Screenshot"_s, u"Screenshot"_s, {QString()}, {{u"interactive"_s, false}}, error);
    const QString path = QUrl(result.value(u"uri"_s).toString()).toLocalFile();
    if (path.isEmpty())
        return {};
    const QImage image(path);
    QFile::remove(path);
    return image;
}

QList<Grab::Shot> Grab::all(QString *error)
{
    QList<Shot> shots;
    const auto screens = QGuiApplication::screens();
    if (KWindowSystem::isPlatformX11()) {
        for (QScreen *screen : screens)
            shots.append({screen, screen->grabWindow(0).toImage(), screen->devicePixelRatio()});
    } else {
        for (QScreen *screen : screens) {
            const QImage image = fromKWin(screen);
            if (image.isNull()) {
                shots.clear();
                break;
            }
            shots.append({screen, image, image.width() / qreal(screen->geometry().width())});
        }
        if (shots.isEmpty()) {
            const QImage whole = fromPortal(error);
            const QRect desktop = QGuiApplication::primaryScreen()->virtualGeometry();
            const qreal ratio = whole.isNull() ? 1 : whole.width() / qreal(desktop.width());
            if (!whole.isNull()) {
                for (QScreen *screen : screens) {
                    const QRect part = screen->geometry().translated(-desktop.topLeft());
                    shots.append({screen, whole.copy(QRectF(QPointF(part.topLeft()) * ratio, QSizeF(part.size()) * ratio).toRect()), ratio});
                }
            }
        }
    }
    shots.removeIf([](const Shot &shot) { return shot.image.isNull(); });
    if (shots.isEmpty() && error && error->isEmpty())
        *error = QCoreApplication::translate("Grab", "The system didn't give a picture of the screen.");
    return shots;
}

QImage Grab::join(const QList<Shot> &shots)
{
    if (shots.size() == 1)
        return shots.first().image;
    QRect all;
    for (const Shot &shot : shots)
        all |= QRect(origin(shot.screen), shot.image.size());
    QImage image(all.size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    for (const Shot &shot : shots) {
        QImage part = shot.image;
        part.setDevicePixelRatio(1);
        painter.drawImage(origin(shot.screen) - all.topLeft(), part);
    }
    return image;
}

QList<QRectF> Grab::windows(QScreen *screen)
{
    if (!KWindowSystem::isPlatformX11())
        return {};
    QList<QRectF> rects;
    const qreal ratio = screen->devicePixelRatio();
    const QRectF whole(QPointF(), screen->geometry().size());
    const auto stack = KX11Extras::stackingOrder();
    for (auto id = stack.crbegin(); id != stack.crend(); ++id) {
        const KWindowInfo info(*id, NET::WMFrameExtents | NET::WMGeometry | NET::WMState | NET::WMDesktop | NET::WMWindowType | NET::XAWMState);
        if (!info.valid() || info.isMinimized() || !info.isOnCurrentDesktop() || info.windowType(NET::DesktopMask) == NET::Desktop)
            continue;
        const QRectF frame = info.frameGeometry();
        const QRectF rect = QRectF((frame.topLeft() - origin(screen)) / ratio, frame.size() / ratio) & whole;
        if (rect.width() > 8 && rect.height() > 8)
            rects.append(rect);
    }
    return rects;
}

QScreen *Grab::underMouse()
{
    QScreen *screen = QGuiApplication::screenAt(QCursor::pos());
    return screen ? screen : QGuiApplication::primaryScreen();
}

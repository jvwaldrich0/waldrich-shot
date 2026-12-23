// SPDX-License-Identifier: GPL-3.0-or-later
#include "session.h"
#include "config.h"
#include "portal.h"

#include <KWindowSystem>
#include <QBuffer>
#include <QClipboard>
#include <QCursor>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusUnixFileDescriptor>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QMimeData>
#include <QProcess>
#include <QScreen>
#include <QStandardPaths>
#include <QTimer>
#include <ctime>
#include <fcntl.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

Session *Session::self()
{
    static Session *session = new Session(qApp);
    return session;
}

Session *Session::create(QQmlEngine *, QJSEngine *)
{
    QJSEngine::setObjectOwnership(self(), QJSEngine::CppOwnership);
    return self();
}

Session::Session(QObject *parent)
    : QObject(parent)
{
    connect(QGuiApplication::clipboard(), &QClipboard::dataChanged, this, [this] {
        if (m_copied && !QGuiApplication::clipboard()->ownsClipboard()) {
            m_copied = false;
            settle();
        }
    });
}

bool Session::start(const Options &options, QString *error)
{
    m_options = options;
    const auto shots = Grab::all(error);
    for (const auto &shot : shots) {
        auto *board = new Board(shot.image, shot.ratio, shot.screen->geometry(), Grab::windows(shot.screen), this);
        board->setObjectName(shot.screen->name());
        QJSEngine::setObjectOwnership(board, QJSEngine::CppOwnership);
        m_boards.append(board);
        if (shot.screen == Grab::underMouse())
            m_current = board;
    }
    if (!m_current && !m_boards.isEmpty())
        m_current = m_boards.first();
    Q_EMIT boardsChanged();
    return !m_boards.isEmpty();
}

void Session::setCurrent(Board *board)
{
    if (board == m_current)
        return;
    m_current = board;
    Q_EMIT currentChanged();
}

bool Session::x11() const
{
    return KWindowSystem::isPlatformX11();
}

QPointF Session::mouse() const // in the current screen
{
    const QPoint at = QCursor::pos();
    return m_current && m_current->geometry().contains(at) ? at - m_current->geometry().topLeft() : QPointF(-1, -1);
}

QRectF Session::startArea() const
{
    if (!m_options.lastArea || !m_current)
        return {};
    const QStringList parts = Config::get("lastArea").toString().split(u' ');
    if (parts.size() != 5 || parts[0] != m_current->objectName())
        return {};
    return QRectF(parts[1].toDouble(), parts[2].toDouble(), parts[3].toDouble(), parts[4].toDouble()) & QRectF(QPointF(), m_current->geometry().size());
}

void Session::rememberArea(const Board *board, QRectF area)
{
    if (board)
        Config::self()->write(u"lastArea"_s, u"%1 %2 %3 %4 %5"_s.arg(board->objectName()).arg(area.x()).arg(area.y()).arg(area.width()).arg(area.height()));
}

void Session::accept(const QImage &image, QRectF at)
{
    if (!m_options.direct()) {
        copy(image);
        return;
    }
    if (m_options.raw) {
        QFile out;
        if (out.open(stdout, QIODevice::WriteOnly))
            image.save(&out, "PNG");
    }
    if (m_options.pin)
        pin(image, at);
    if (!m_options.path.isEmpty()) {
        const QString file = store(image, m_options.path);
        if (!file.isEmpty())
            notify(tr("Screenshot saved"), file, file);
    }
    if (m_options.clipboard)
        copy(image);
}

void Session::copy(const QImage &image)
{
    QImage plain = image;
    plain.setDevicePixelRatio(1);
    auto *data = new QMimeData;
    QByteArray png;
    QBuffer buffer(&png);
    buffer.open(QIODevice::WriteOnly);
    plain.save(&buffer, "PNG");
    data->setData(u"image/png"_s, png); // ready, so pasting doesn't wait
    data->setImageData(plain);
    m_copied = true;
    QGuiApplication::clipboard()->setMimeData(data);
    if (Config::get("saveOnCopy").toBool() && m_options.path.isEmpty())
        save(image);
    else
        notify(tr("Screenshot copied"), tr("%1 × %2 pixels").arg(plain.width()).arg(plain.height()));
}

void Session::copyText(const QString &text)
{
    m_copied = true;
    QGuiApplication::clipboard()->setText(text);
}

void Session::copyFile(const QUrl &file)
{
    const QImage image(file.toLocalFile());
    if (!image.isNull())
        copy(image);
}

bool Session::isFolder(const QString &path) const
{
    return QFileInfo(path).isDir();
}

QString Session::fileName() const
{
    const std::time_t now = std::time(nullptr);
    char text[512];
    const QByteArray pattern = Config::get("pattern").toString().toUtf8();
    const size_t size = pattern.isEmpty() ? 0 : std::strftime(text, sizeof text, pattern.constData(), std::localtime(&now));
    QString name = QString::fromUtf8(text, size).trimmed();
    name.replace(u'/', u'⁄'); // looks the same, and can be in the name of a file
    while (name.startsWith(u'.'))
        name.removeFirst();
    return name.isEmpty() ? u"screenshot"_s : name;
}

QString Session::nextFile(const QString &folder) const
{
    const QString base = QDir(folder).filePath(fileName()), type = u'.' + Config::get("format").toString();
    QString path = base + type;
    for (int i = 2; QFileInfo::exists(path); ++i)
        path = u"%1_%2%3"_s.arg(base).arg(i).arg(type);
    return path;
}

// The dialogs of the desktop, by the portal: those of Qt need widgets to be the ones of Plasma.
QUrl Session::askFile()
{
    const QString folder = Config::get("folder").toString();
    QDir().mkpath(folder);
    const QFileInfo proposal(nextFile(folder));
    QString error;
    hold(1);
    const QVariantMap answer = Portal::call(u"FileChooser"_s, u"SaveFile"_s, {QString(), tr("Save as…")},
        {{u"current_name"_s, proposal.fileName()}, {u"current_folder"_s, QFile::encodeName(folder) + '\0'}}, &error, 60);
    hold(-1);
    return error.isEmpty() ? QUrl(answer.value(u"uris"_s).toStringList().value(0)) : QUrl::fromLocalFile(proposal.filePath());
}

QString Session::askFolder()
{
    hold(1);
    const QVariantMap answer = Portal::call(u"FileChooser"_s, u"OpenFile"_s, {QString(), tr("Choose the folder")},
        {{u"directory"_s, true}, {u"current_folder"_s, QFile::encodeName(Config::get("folder").toString()) + '\0'}}, nullptr, 60);
    hold(-1);
    return QUrl(answer.value(u"uris"_s).toStringList().value(0)).toLocalFile();
}

QString Session::store(const QImage &image, const QString &path)
{
    QString file = path;
    if (QFileInfo(path).isDir() || path.endsWith(u'/')) {
        QDir().mkpath(path);
        file = nextFile(path);
    } else if (QFileInfo(path).suffix().isEmpty()) {
        file += u'.' + Config::get("format").toString();
    }
    file = QFileInfo(file).absoluteFilePath();
    QDir().mkpath(QFileInfo(file).absolutePath());
    QImage plain = image;
    plain.setDevicePixelRatio(1);
    const bool png = file.endsWith(u".png"_s, Qt::CaseInsensitive);
    if (!plain.save(file, nullptr, png ? -1 : Config::get("quality").toInt())) {
        notify(tr("The screenshot wasn't saved"), tr("It isn't possible to write %1").arg(file));
        return {};
    }
    return file;
}

bool Session::save(const QImage &image)
{
    const QString file = store(image, m_options.path.isEmpty() ? Config::get("folder").toString() + u'/' : m_options.path);
    if (!file.isEmpty())
        notify(tr("Screenshot saved"), file, file);
    return !file.isEmpty();
}

bool Session::saveTo(const QImage &image, const QUrl &url)
{
    const QString file = store(image, url.toLocalFile());
    if (!file.isEmpty())
        notify(tr("Screenshot saved"), file, file);
    return !file.isEmpty();
}

void Session::notify(const QString &title, const QString &text, const QString &file)
{
    if (!Config::get("notify").toBool())
        return;
    QVariantMap hints{{u"desktop-entry"_s, QStringLiteral(APP_ID)}};
    if (!file.isEmpty())
        hints.insert(u"x-kde-urls"_s, QStringList{QUrl::fromLocalFile(file).toString()}); // Plasma shows it, and lets it be dragged
    QDBusMessage message = QDBusMessage::createMethodCall(u"org.freedesktop.Notifications"_s, u"/org/freedesktop/Notifications"_s, u"org.freedesktop.Notifications"_s, u"Notify"_s);
    message << QGuiApplication::applicationDisplayName() << 0u << QStringLiteral(APP_ID) << title << text.toHtmlEscaped() << QStringList() << hints << 5000;
    QDBusConnection::sessionBus().send(message);
}

void Session::openUri(const QString &path, bool ask)
{
    const int fd = open(QFile::encodeName(path).constData(), O_RDONLY | O_CLOEXEC);
    if (fd < 0)
        return;
    const QDBusUnixFileDescriptor descriptor(fd);
    close(fd);
    QString error;
    hold(1);
    Portal::call(u"OpenURI"_s, u"OpenFile"_s, {QString(), QVariant::fromValue(descriptor)}, {{u"ask"_s, ask}}, &error);
    if (!error.isEmpty())
        QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    hold(-1);
}

void Session::openWith(const QImage &image)
{
    // A copy in the cache, since it has to be there while the other program uses it
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + u"/open"_s;
    QDir dir(folder);
    dir.mkpath(folder);
    const auto old = dir.entryInfoList(QDir::Files);
    for (const QFileInfo &file : old)
        if (file.lastModified().daysTo(QDateTime::currentDateTime()) > 2)
            QFile::remove(file.filePath());
    const QString file = store(image, folder + u'/' + fileName() + u".png"_s);
    if (!file.isEmpty())
        openUri(file, true);
}

void Session::openFile(const QUrl &file, bool ask)
{
    if (ask)
        openUri(file.toLocalFile(), true);
    else
        QDesktopServices::openUrl(file);
}

void Session::showInFolder(const QUrl &file)
{
    QDBusMessage message = QDBusMessage::createMethodCall(u"org.freedesktop.FileManager1"_s, u"/org/freedesktop/FileManager1"_s, u"org.freedesktop.FileManager1"_s, u"ShowItems"_s);
    message << QStringList{file.toString()} << QString();
    QDBusConnection::sessionBus().send(message);
}

void Session::trash(const QUrl &file)
{
    QFile::moveToTrash(file.toLocalFile());
}

void Session::openShortcuts()
{
    QProcess::startDetached(u"systemsettings"_s, {u"kcm_keys"_s});
}

void Session::launch(const QStringList &arguments, int delay)
{
    QProcess::startDetached(QCoreApplication::applicationFilePath(), arguments + QStringList{u"-d"_s, QString::number(delay + 350)}); // for the window to fade away
}

void Session::hold(int by)
{
    m_holds += by;
    settle();
}

void Session::finish()
{
    const auto boards = std::exchange(m_boards, {});
    m_current = nullptr;
    Q_EMIT boardsChanged();
    for (Board *board : boards)
        board->deleteLater();
    settle();
}

void Session::settle()
{
    QTimer::singleShot(150, this, [this] { // what was just asked for may still open a window
        if (m_holds <= 0 && m_boards.isEmpty() && !m_copied)
            QCoreApplication::quit();
    });
}

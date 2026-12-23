// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "board.h"
#include "grab.h"

#include <QQmlEngine>
#include <QUrl>

// What was asked for on the command line.
struct Options {
    QString path; // a file or a folder
    int delay = 0;
    bool clipboard = false;
    bool raw = false; // the PNG to the standard output
    bool pin = false;
    bool accept = false; // as soon as an area is chosen
    bool lastArea = false;
    bool direct() const { return !path.isEmpty() || clipboard || raw || pin; }
};

// Takes the pictures and does what is wanted with them. The program ends when nothing needs it:
// no window is open and what it copied is no longer the clipboard.
class Session : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QList<Board *> boards READ boards NOTIFY boardsChanged)
    Q_PROPERTY(Board *current READ current WRITE setCurrent NOTIFY currentChanged) // where the area is
    Q_PROPERTY(bool acceptAtOnce READ acceptAtOnce CONSTANT)
    Q_PROPERTY(QRectF startArea READ startArea CONSTANT)
    Q_PROPERTY(QPointF mouse READ mouse CONSTANT)
    Q_PROPERTY(bool x11 READ x11 CONSTANT)

public:
    static Session *self();
    static Session *create(QQmlEngine *, QJSEngine *);

    bool start(const Options &options, QString *error); // takes the pictures
    QList<Board *> boards() const { return m_boards; }
    Board *current() const { return m_current; }
    void setCurrent(Board *board);
    bool acceptAtOnce() const { return m_options.accept; }
    QRectF startArea() const;
    QPointF mouse() const;
    bool x11() const;
    void setOptions(const Options &options) { m_options = options; }

    Q_INVOKABLE void accept(const QImage &image, QRectF at); // what the command line asked for, or copy
    Q_INVOKABLE void copy(const QImage &image);
    Q_INVOKABLE void copyText(const QString &text);
    Q_INVOKABLE bool save(const QImage &image); // where the settings say
    Q_INVOKABLE bool saveTo(const QImage &image, const QUrl &file);
    Q_INVOKABLE void openWith(const QImage &image);
    Q_INVOKABLE void openFile(const QUrl &file, bool ask = false);
    Q_INVOKABLE void showInFolder(const QUrl &file);
    Q_INVOKABLE void copyFile(const QUrl &file);
    Q_INVOKABLE void trash(const QUrl &file);
    Q_INVOKABLE void pin(const QImage &image, QRectF at) { Q_EMIT pinned(image, at); }
    Q_INVOKABLE void finish(); // closes the pictures
    Q_INVOKABLE void hold(int by); // windows that keep the program open
    Q_INVOKABLE void launch(const QStringList &arguments, int delay); // another capture, after this window is gone
    Q_INVOKABLE void openShortcuts();
    Q_INVOKABLE bool isFolder(const QString &path) const;
    Q_INVOKABLE QString fileName() const; // without the extension
    Q_INVOKABLE QUrl askFile(); // both wait for the answer, which may be nothing
    Q_INVOKABLE QString askFolder();
    Q_INVOKABLE void rememberArea(const Board *board, QRectF area);

Q_SIGNALS:
    void boardsChanged();
    void currentChanged();
    void pinned(const QImage &image, QRectF at);

private:
    explicit Session(QObject *parent);
    void settle();
    QString store(const QImage &image, const QString &path); // the file that was written
    QString nextFile(const QString &folder) const;
    void notify(const QString &title, const QString &text, const QString &file = {});
    void openUri(const QString &path, bool ask);

    Options m_options;
    QList<Board *> m_boards;
    QPointer<Board> m_current;
    int m_holds = 0;
    bool m_copied = false;
};

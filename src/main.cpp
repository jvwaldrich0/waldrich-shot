// SPDX-License-Identifier: GPL-3.0-or-later
#include "config.h"
#include "session.h"

#include <QCommandLineParser>
#include <QDBusConnection>
#include <QFile>
#include <QGuiApplication>
#include <QIcon>
#include <QLocale>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QRegularExpression>
#include <QScreen>
#include <QThread>
#include <QTranslator>
#include <clocale>
#include <cstdio>

using namespace Qt::StringLiterals;

// The same names as in the applications menu, for languages the rest isn't translated to.
static QString applicationName()
{
    QFile file(u":/names.txt"_s);
    if (!file.open(QIODevice::ReadOnly))
        return u"Screenshot"_s;
    QHash<QString, QString> names;
    while (!file.atEnd()) {
        const QString line = QString::fromUtf8(file.readLine()).trimmed();
        names.insert(line.section(u'=', 0, 0), line.section(u'=', 1));
    }
    for (QString language : QLocale().uiLanguages(QLocale::TagSeparator::Underscore)) {
        if (language == u"C"_s || language.startsWith(u"en"_s))
            break;
        for (; !language.isEmpty(); language = language.section(u'_', 0, -2))
            if (names.contains(language))
                return names.value(language);
    }
    return u"Screenshot"_s;
}

static int fail(const QString &text)
{
    std::fprintf(stderr, "waldrich-shot: %s\n", qPrintable(text));
    return 1;
}

int main(int argc, char *argv[])
{
    if (qEnvironmentVariableIsEmpty("QSG_RENDER_LOOP"))
        qputenv("QSG_RENDER_LOOP", "basic"); // the shapes are painted from what the window's thread changes
    QGuiApplication app(argc, argv);
    std::setlocale(LC_NUMERIC, "C");
    app.setApplicationName(u"waldrich-shot"_s);
    app.setApplicationVersion(QStringLiteral(APP_VERSION));
    app.setDesktopFileName(QStringLiteral(APP_ID));
    app.setApplicationDisplayName(applicationName());
    app.setWindowIcon(QIcon::fromTheme(QStringLiteral(APP_ID), QIcon(u":/icon.svg"_s)));
    app.setQuitOnLastWindowClosed(false);

    QTranslator translator;
    if (translator.load(QLocale(), u"waldrich-shot"_s, u"_"_s, u":/i18n"_s))
        app.installTranslator(&translator);

    // The commands and options are those of Flameshot, so its shortcuts and scripts go on working.
    QCommandLineParser parser;
    parser.setApplicationDescription(u"Take, mark and share screenshots.\n\nCommands:\n"
                                     "  gui      choose an area and draw on it\n"
                                     "  screen   one screen\n"
                                     "  full     all the screens\n"
                                     "  config   the settings\n"
                                     "Without a command, the window to choose one opens."_s);
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addPositionalArgument(u"command"_s, u"gui, screen, full or config"_s, u"[command]"_s);
    const QCommandLineOption path({u"p"_s, u"path"_s}, u"Save to this file or folder"_s, u"path"_s);
    const QCommandLineOption clipboard({u"c"_s, u"clipboard"_s}, u"Copy to the clipboard"_s);
    const QCommandLineOption delay({u"d"_s, u"delay"_s}, u"Wait first"_s, u"milliseconds"_s, u"0"_s);
    const QCommandLineOption raw({u"r"_s, u"raw"_s}, u"Write the PNG to the standard output"_s);
    const QCommandLineOption accept({u"s"_s, u"accept-on-select"_s}, u"gui: finish as soon as the area is chosen"_s);
    const QCommandLineOption last(u"last-region"_s, u"gui: start with the last area"_s);
    const QCommandLineOption pin(u"pin"_s, u"gui: pin it to the screen"_s);
    const QCommandLineOption number({u"n"_s, u"number"_s}, u"screen: which one, from 0. Without it, where the mouse is"_s, u"number"_s);
    const QCommandLineOption region(u"region"_s, u"screen, full: only this part, in pixels"_s, u"WxH+X+Y"_s);
    parser.addOptions({path, clipboard, delay, raw, accept, last, pin, number, region});
    parser.process(app);

    const QString command = parser.positionalArguments().value(0);
    if (!command.isEmpty() && !QStringList{u"gui"_s, u"screen"_s, u"full"_s, u"config"_s, u"launcher"_s}.contains(command))
        return fail(u"unknown command: "_s + command);
    bool number_ok = true;
    Options options;
    options.path = parser.value(path);
    options.clipboard = parser.isSet(clipboard);
    options.raw = parser.isSet(raw);
    options.accept = parser.isSet(accept);
    options.lastArea = parser.isSet(last);
    options.pin = parser.isSet(pin);
    options.delay = parser.value(delay).toInt(&number_ok);
    if (!number_ok || options.delay < 0)
        return fail(u"the delay has to be a number of milliseconds"_s);
    Session *session = Session::self();
    QString error;

    if (command == u"screen"_s || command == u"full"_s) {
        QThread::msleep(options.delay);
        const auto shots = Grab::all(&error);
        if (shots.isEmpty())
            return fail(error);
        QImage image;
        if (command == u"full"_s) {
            image = Grab::join(shots);
        } else {
            QScreen *wanted = Grab::underMouse();
            if (parser.isSet(number)) {
                const int index = parser.value(number).toInt(&number_ok);
                if (!number_ok || index < 0 || index >= app.screens().size())
                    return fail(u"there is no such screen. The last one is %1"_s.arg(app.screens().size() - 1));
                wanted = app.screens().at(index);
            }
            for (const auto &shot : shots)
                if (shot.screen == wanted || image.isNull())
                    image = shot.image;
        }
        if (parser.isSet(region)) {
            static const QRegularExpression form(u"^(\\d+)x(\\d+)\\+(\\d+)\\+(\\d+)$"_s);
            const auto match = form.match(parser.value(region));
            const QRect rect = QRect(match.captured(3).toInt(), match.captured(4).toInt(), match.captured(1).toInt(), match.captured(2).toInt()) & image.rect();
            if (!match.hasMatch() || rect.isEmpty())
                return fail(u"the region has to be WxH+X+Y, inside of the screen"_s);
            image = image.copy(rect);
        }
        options.pin = false;
        session->setOptions(options);
        if (options.direct())
            session->accept(image, {});
        else if (!session->save(image))
            return 1;
        session->finish();
        return app.exec();
    }

    const bool capture = command == u"gui"_s;
    QDBusConnection bus = QDBusConnection::sessionBus();
    const QString only = QStringLiteral(APP_ID) + u".Capture"_s;
    if (capture) {
        if (bus.isConnected() && !bus.registerService(only))
            return fail(u"a screenshot is already being taken"_s);
        QThread::msleep(options.delay);
        if (!session->start(options, &error))
            return fail(error);
        QObject::connect(session, &Session::boardsChanged, session, [bus, only]() mutable { bus.unregisterService(only); });
    }

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(u"config"_s, Config::self());
    engine.setInitialProperties(capture ? QVariantMap() : QVariantMap{{u"settings"_s, command == u"config"_s}});
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("WaldrichShot", capture ? "Capture" : "Home");
    return app.exec();
}

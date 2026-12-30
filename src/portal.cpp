// SPDX-License-Identifier: GPL-3.0-or-later
#include "portal.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QTimer>
#include <chrono>
#include <QUuid>

using namespace Qt::StringLiterals;

QVariantMap Portal::call(const QString &interface, const QString &method, const QVariantList &arguments, QVariantMap options, QString *error, int minutes)
{
    Portal portal;
    QDBusConnection bus = QDBusConnection::sessionBus();
    const QString service = u"org.freedesktop.portal.Desktop"_s, token = u"waldrich"_s + QUuid::createUuid().toString(QUuid::Id128);
    const QString path = u"/org/freedesktop/portal/desktop/request/"_s + bus.baseService().mid(1).replace(u'.', u'_') + u'/' + token;
    bus.connect(service, path, u"org.freedesktop.portal.Request"_s, u"Response"_s, &portal, SLOT(answered(uint, QVariantMap)));
    options.insert(u"handle_token"_s, token);
    QDBusMessage message = QDBusMessage::createMethodCall(service, u"/org/freedesktop/portal/desktop"_s, u"org.freedesktop.portal."_s + interface, method);
    message.setArguments(arguments + QVariantList{options});
    const QDBusMessage reply = bus.call(message, QDBus::Block, 5000);
    if (reply.type() == QDBusMessage::ErrorMessage) {
        if (error)
            *error = reply.errorMessage();
        return {};
    }
    QTimer::singleShot(std::chrono::minutes(minutes), &portal.m_loop, &QEventLoop::quit); // it may ask something
    portal.m_loop.exec();
    return portal.m_results;
}

void Portal::answered(uint status, const QVariantMap &results)
{
    if (status == 0)
        m_results = results;
    m_loop.quit();
}

// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QEventLoop>
#include <QObject>
#include <QVariantMap>

// Asks something of xdg-desktop-portal and waits for the answer.
class Portal : public QObject
{
    Q_OBJECT
public:
    static QVariantMap call(const QString &interface, const QString &method, const QVariantList &arguments, QVariantMap options, QString *error, int minutes = 2);

private Q_SLOTS:
    void answered(uint status, const QVariantMap &results);

private:
    QEventLoop m_loop;
    QVariantMap m_results;
};

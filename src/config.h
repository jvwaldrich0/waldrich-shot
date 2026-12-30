// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QQmlPropertyMap>

// What is kept in ~/.config/waldrich-shot/waldrich-shot.ini. Each value has its default.
class Config : public QQmlPropertyMap
{
    Q_OBJECT
public:
    static Config *self();
    static QVariant get(const char *key) { return self()->value(QLatin1String(key)); }
    void write(const QString &key, const QVariant &value);

private:
    Config();
};

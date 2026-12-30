// SPDX-License-Identifier: GPL-3.0-or-later
#include "config.h"

#include <QCoreApplication>
#include <QSettings>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

static QSettings &file()
{
    static QSettings settings(QSettings::IniFormat, QSettings::UserScope, u"waldrich-shot"_s, u"waldrich-shot"_s);
    return settings;
}

Config *Config::self()
{
    static Config *config = new Config;
    return config;
}

Config::Config()
    : QQmlPropertyMap(this, QCoreApplication::instance())
{
    const QVariantHash defaults{
        {u"folder"_s, QStandardPaths::writableLocation(QStandardPaths::PicturesLocation) + u"/Screenshots"_s},
        {u"pattern"_s, u"%F_%H-%M-%S"_s},
        {u"format"_s, u"png"_s},
        {u"quality"_s, 90},
        {u"saveOnCopy"_s, false},
        {u"notify"_s, true},
        {u"dim"_s, 0.5},
        {u"delay"_s, 0},
        {u"hint"_s, true},
        {u"color"_s, u"#ff3b30"_s},
        {u"filled"_s, false},
        {u"bold"_s, false},
        {u"italic"_s, false},
        {u"strokeSize"_s, 4.0},
        {u"markerSize"_s, 22.0},
        {u"textSize"_s, 24.0},
        {u"counterSize"_s, 16.0},
        {u"pixelSize"_s, 10.0},
        {u"lastArea"_s, u""_s},
    };
    for (auto it = defaults.begin(); it != defaults.end(); ++it) {
        QVariant value = file().value(it.key(), it.value());
        if (!value.convert(it.value().metaType()))
            value = it.value();
        insert(it.key(), value);
    }
    connect(this, &QQmlPropertyMap::valueChanged, this, [](const QString &key, const QVariant &value) { file().setValue(key, value); });
}

void Config::write(const QString &key, const QVariant &value)
{
    insert(key, value);
    file().setValue(key, value);
}

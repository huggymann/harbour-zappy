// SPDX-License-Identifier: GPL-3.0-only
#include "settings.h"

#include <QDir>
#include <QStandardPaths>

QString Settings::filePath()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir().mkpath(dir);
    return dir + QStringLiteral("/settings.ini");
}

Settings::Settings(QObject *parent)
    : QObject(parent)
    , m_settings(filePath(), QSettings::IniFormat)
{
}

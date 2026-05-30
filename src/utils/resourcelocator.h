// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#pragma once

#include <QStringList>
#include <QVariantMap>

namespace ResourceLocator {

enum class EnvironmentType
{
    Unknown,
    Development,
    Installed,
    Portable,
    AppImage,
    MacOSBundle,
    WindowsInstalled
};

EnvironmentType detectEnvironment();
QString environmentName(EnvironmentType type);

void overrideDataRoot(const QString& path);
void clearOverride();
bool hasOverride();

void setStrictMode(bool enabled);
bool isStrictMode();

QStringList dataRoots(EnvironmentType override = EnvironmentType::Unknown);

QStringList shareRoots(EnvironmentType override = EnvironmentType::Unknown);

QString findFile(const QString& relativePath, bool fallbackToQrc = false);
QString findDirectory(const QString& relativePath);

QString resolvePath(const QString& pathOrQrc);

QStringList translationsPaths(EnvironmentType override = EnvironmentType::Unknown);

QString configExamplePath();

QString desktopEntryPath();
QString dbusServicePath();
QString dbusInterfacePath();
QString metainfoPath();
QString manPagePath();
QString shellCompletionPath(const QString& shell);

QString hicolorIconDir();
QString iconPath(const QString& iconName, const QString& theme = QString());

QString whiteIconPath(const QString& iconName);
QString blackIconPath(const QString& iconName);
QString whiteIconDir();
QString blackIconDir();

QString appIconSvg();
QString appIconPng();
QString trayIconPath();
QString keyboardIconPath();

QString styleSheetPath(const QString& name = QString());
QString styleOverridePath();

struct ResourceValidation
{
    bool ok;
    EnvironmentType environment;
    QStringList dataRoots;
    QVariantMap resources;
    QStringList errors;
};

ResourceValidation validateResources();
ResourceValidation validateResourcesForEnvironment(EnvironmentType type);

} // namespace ResourceLocator

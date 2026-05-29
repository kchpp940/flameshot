// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#include "pathinfo.h"

#include <QApplication>
#include <QDir>
#include <QFileInfo>

const QString PathInfo::whiteIconPath()
{
    return QStringLiteral(":/img/material/white/");
}

const QString PathInfo::blackIconPath()
{
    return QStringLiteral(":/img/material/black/");
}

QStringList PathInfo::translationsPaths()
{
    QStringList paths;
    QString binaryPath =
      QFileInfo(qApp->applicationDirPath()).absoluteFilePath();

#if defined(Q_OS_LINUX) || defined(Q_OS_UNIX)
#if defined(Q_OS_MACOS)
    QString resourcePath = QDir::toNativeSeparators(
      binaryPath + "/../Resources/translations");
    paths << resourcePath;
#else
    paths << QStringLiteral(APP_PREFIX) + "/share/flameshot/translations"
          << QDir::toNativeSeparators(binaryPath + "/translations")
          << QStringLiteral("/usr/share/flameshot/translations")
          << QStringLiteral("/usr/local/share/flameshot/translations");
#endif
#elif defined(Q_OS_WIN)
    QString trPath = QDir::toNativeSeparators(binaryPath + "/translations");
    paths << trPath;
#endif
    return paths;
}

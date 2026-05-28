// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#pragma once

#include "savepathintent.h"
#include <QObject>

class FileNameHandler : public QObject
{
    Q_OBJECT
public:
    explicit FileNameHandler(QObject* parent = nullptr);

    QString parsedPattern();
    QString parseFilename(const QString& name);

    using SaveIntent = ::SavePathIntent;

    static QString resolveSavePath(const QString& input = QString(),
                                   SaveIntent intent = SaveIntent::INTENT_DEFAULT_CONFIG);

    static QString absoluteSaveDir(const QString& path = QString());

    QString properScreenshotPath(QString path,
                                 const QString& format = QString());

    static const int MAX_CHARACTERS = 70;

private:
    QString autoNumerateDuplicate(const QString& path);
};

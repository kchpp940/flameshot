// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#include "filenamehandler.h"
#include "utils/abstractlogger.h"
#include "utils/confighandler.h"
#include "utils/strfparse.h"

#include <QDir>
#include <QStandardPaths>
#include <exception>
#include <locale>

FileNameHandler::FileNameHandler(QObject* parent)
  : QObject(parent)
{
    auto err = AbstractLogger::error(AbstractLogger::Stderr);
    try {
        std::locale::global(std::locale());
    } catch (std::exception&) {
        err << "Locales on your system are not properly configured. Falling "
               "back to defaults";

        std::locale::global(std::locale("en_US.UTF-8"));
    }
}

QString FileNameHandler::parsedPattern()
{
    return parseFilename(ConfigHandler().filenamePattern());
}

QString FileNameHandler::parseFilename(const QString& name)
{
    QString res = name;
    if (name.isEmpty()) {
        res = ConfigHandler().filenamePatternDefault();
    }

    // remove trailing characters '%' in the pattern
    while (res.endsWith('%')) {
        res.chop(1);
    }

    res =
      QString::fromStdString(strfparse::format_time_string(name.toStdString()));

    // add the parsed pattern in a correct format for the filesystem
    res = res.replace(QLatin1String("/"), QStringLiteral("\u2044"))
            .replace(QLatin1String(":"), QLatin1String("-"));
    return res;
}

QString FileNameHandler::resolveSavePath(const QString& input, SaveIntent intent)
{
    QString effective = input;
    QString defaultDir = ConfigHandler().savePath();
    if (defaultDir.isEmpty() || !QDir(defaultDir).exists() ||
        !QFileInfo(defaultDir).isWritable()) {
        defaultDir =
          QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    }

    switch (intent) {
        case SaveIntent::INTENT_DEFAULT_CONFIG:
            return FileNameHandler().properScreenshotPath(defaultDir);

        case SaveIntent::INTENT_DIRECTORY: {
            QString dir = effective;
            if (dir.isEmpty() || !QDir(dir).exists() ||
                !QFileInfo(dir).isWritable()) {
                dir = defaultDir;
            }
            return FileNameHandler().properScreenshotPath(
              QDir(dir).absolutePath());
        }

        case SaveIntent::INTENT_FILENAME: {
            QFileInfo info(effective);
            QString dir = info.dir().path();
            if (dir.isEmpty() || !QDir(dir).exists() ||
                !QFileInfo(dir).isWritable()) {
                dir = defaultDir;
            }
            return FileNameHandler().properScreenshotPath(
              dir + "/" + info.fileName());
        }

        case SaveIntent::INTENT_TEMPLATE: {
            QFileInfo info(effective);
            QString dir = info.dir().path();
            if (dir.isEmpty() || !QDir(dir).exists() ||
                !QFileInfo(dir).isWritable()) {
                dir = defaultDir;
            }
            return FileNameHandler().properScreenshotPath(
              dir + "/" + info.completeBaseName());
        }
    }
    return FileNameHandler().properScreenshotPath(defaultDir);
}

QString FileNameHandler::absoluteSaveDir(const QString& path)
{
    QString saveDir = path;
    if (saveDir.isEmpty()) {
        saveDir = ConfigHandler().savePath();
    }
    if (saveDir.isEmpty() || !QDir(saveDir).exists() ||
        !QFileInfo(saveDir).isWritable()) {
        saveDir =
          QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    }
    return QDir(saveDir).absolutePath();
}

QString FileNameHandler::properScreenshotPath(QString path,
                                              const QString& format)
{
    QFileInfo info(path);
    QString suffix = info.suffix();

    if (info.isDir()) {
        path = QDir(QDir(path).absolutePath() + "/" + parsedPattern()).path();
    } else {
        path = QDir(info.dir().absolutePath() + "/" + info.completeBaseName())
                 .path();
    }

    if (!format.isEmpty()) {
        path += "." + format;
    } else if (!suffix.isEmpty()) {
        path += "." + suffix;
    } else {
        QString defaultFormat = ConfigHandler().saveAsFileExtension();
        path += "." + (defaultFormat.isEmpty() ? "png" : defaultFormat);
    }

    if (!QFileInfo::exists(path)) {
        return path;
    } else {
        return autoNumerateDuplicate(path);
    }
}

QString FileNameHandler::autoNumerateDuplicate(const QString& path)
{
    QFileInfo checkFile(path);
    QString directory = checkFile.dir().absolutePath(),
            filename = checkFile.completeBaseName(),
            suffix = checkFile.suffix();
    if (!suffix.isEmpty()) {
        suffix = QStringLiteral(".") + suffix;
    }
    if (checkFile.exists()) {
        filename += QLatin1String("_");
        int i = 1;
        while (true) {
            checkFile.setFile(directory + "/" + filename + QString::number(i) +
                              suffix);
            if (!checkFile.exists()) {
                filename += QString::number(i);
                break;
            }
            ++i;
        }
    }
    return checkFile.filePath();
}

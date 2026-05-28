// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#pragma once

#include "filenamehandler.h"

#include <QString>
#include <QWidget>

class QPixmap;

using SaveIntent = FileNameHandler::SaveIntent;

QString saveToFilesystem(const QPixmap& capture,
                         const QString& path = QString(),
                         SaveIntent intent = SaveIntent::INTENT_DEFAULT_CONFIG,
                         const QString& messagePrefix = "");
QString ShowSaveFileDialog(const QString& title, const QString& directory);
void saveToClipboardMime(const QPixmap& capture, const QString& imageType);
void saveToClipboard(const QPixmap& capture);
bool saveToClipboardGnomeWorkaround(const QPixmap& pixmap, QWidget* keepAlive);
QString saveToFilesystemGUI(const QPixmap& capture);

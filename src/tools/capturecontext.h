// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#pragma once

#include "core/capturerequest.h"

#include <QPainter>
#include <QPixmap>
#include <QPoint>
#include <QRect>

class ToolState;

struct CaptureContext
{
    QColor color() const;
    int toolSize() const;

    QPixmap screenshot;
    QPixmap origScreenshot;
    QRect selection;
    QString savePath;
    QPoint widgetOffset;
    QPoint mousePos;
    int circleCount;
    bool fullscreen;
    CaptureRequest request = CaptureRequest::GRAPHICAL_MODE;

    ToolState* toolState = nullptr;

    QPixmap selectedScreenshotArea() const;
};

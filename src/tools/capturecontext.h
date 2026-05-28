// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#pragma once

#include "core/capturerequest.h"

#include <QPainter>
#include <QPixmap>
#include <QPoint>
#include <QRect>

struct ToolState
{
    // Selected tool color (single source of truth)
    QColor color;
    // Size of the active tool (single source of truth)
    int toolSize;
    // Current tool type (CaptureTool::Type, stored as int to avoid circular include)
    int toolType;

    bool operator==(const ToolState& other) const {
        return color == other.color && toolSize == other.toolSize && toolType == other.toolType;
    }
    bool operator!=(const ToolState& other) const {
        return !(*this == other);
    }
};

struct CaptureContext
{
    // screenshot with modifications
    QPixmap screenshot;
    // unmodified screenshot
    QPixmap origScreenshot;
    // Selection area
    QRect selection;
    // Unified current tool state (single source of truth)
    ToolState toolState;
    // Path where the content has to be saved
    QString savePath;
    // Offset of the capture widget based on the system's screen (top-left)
    QPoint widgetOffset;
    // Mouse position inside the widget
    QPoint mousePos;
    // Current circle count
    int circleCount;
    // Mode of the capture widget
    bool fullscreen;
    CaptureRequest request = CaptureRequest::GRAPHICAL_MODE;

    QPixmap selectedScreenshotArea() const;
};

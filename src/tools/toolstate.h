// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#pragma once

#include "capturetool.h"

#include <QColor>
#include <QMetaType>
#include <QString>

struct ToolState
{
    QColor color;
    CaptureTool::Type activeToolType = CaptureTool::NONE;
    int drawThickness = 3;
    int fontSize = 8;
    int pixelateSize = 2;
    int rectangleSize = 1;
    int markerSize = 5;
    int circleCounterSize = 1;

    int toolSize(CaptureTool::Type toolType) const;
    void setToolSize(CaptureTool::Type toolType, int size);

    bool operator==(const ToolState& other) const;
    bool operator!=(const ToolState& other) const;
};

Q_DECLARE_METATYPE(ToolState)

struct ToolPreset
{
    QString name;
    ToolState state;

    bool isValid() const;
    bool operator==(const ToolPreset& other) const;
    bool operator!=(const ToolPreset& other) const;
};

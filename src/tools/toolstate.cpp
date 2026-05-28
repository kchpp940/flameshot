// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#include "toolstate.h"

int ToolState::toolSize(CaptureTool::Type toolType) const
{
    if (toolType == CaptureTool::TYPE_TEXT) {
        return fontSize;
    } else if (toolType == CaptureTool::TYPE_RECTANGLE) {
        return rectangleSize;
    } else if (toolType == CaptureTool::TYPE_MARKER) {
        return markerSize;
    } else if (toolType == CaptureTool::TYPE_PIXELATE) {
        return pixelateSize;
    } else if (toolType == CaptureTool::TYPE_CIRCLECOUNT) {
        return circleCounterSize;
    } else {
        return drawThickness;
    }
}

void ToolState::setToolSize(CaptureTool::Type toolType, int size)
{
    if (toolType == CaptureTool::TYPE_TEXT) {
        fontSize = size;
    } else if (toolType == CaptureTool::TYPE_RECTANGLE) {
        rectangleSize = size;
    } else if (toolType == CaptureTool::TYPE_MARKER) {
        markerSize = size;
    } else if (toolType == CaptureTool::TYPE_PIXELATE) {
        pixelateSize = size;
    } else if (toolType == CaptureTool::TYPE_CIRCLECOUNT) {
        circleCounterSize = size;
    } else {
        drawThickness = size;
    }
}

bool ToolState::operator==(const ToolState& other) const
{
    return color == other.color && activeToolType == other.activeToolType &&
           drawThickness == other.drawThickness && fontSize == other.fontSize &&
           pixelateSize == other.pixelateSize &&
           rectangleSize == other.rectangleSize &&
           markerSize == other.markerSize &&
           circleCounterSize == other.circleCounterSize;
}

bool ToolState::operator!=(const ToolState& other) const
{
    return !(*this == other);
}

bool ToolPreset::isValid() const
{
    return !name.isEmpty() && state.color.isValid();
}

bool ToolPreset::operator==(const ToolPreset& other) const
{
    return name == other.name && state == other.state;
}

bool ToolPreset::operator!=(const ToolPreset& other) const
{
    return !(*this == other);
}

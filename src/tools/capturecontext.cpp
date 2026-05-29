// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#include "capturecontext.h"
#include "tools/toolstate.h"

QColor CaptureContext::color() const
{
    if (toolState) {
        return toolState->color();
    }
    return QColor();
}

int CaptureContext::toolSize() const
{
    if (toolState) {
        return toolState->toolSize();
    }
    return 0;
}

QPixmap CaptureContext::selectedScreenshotArea() const
{
    if (selection.isNull()) {
        return screenshot;
    } else {
        return screenshot.copy(selection);
    }
}

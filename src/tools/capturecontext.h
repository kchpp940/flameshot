// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#pragma once

#include "core/capturerequest.h"
#include "utils/capturegeometry.h"

#include <QPainter>
#include <QPixmap>
#include <QPoint>
#include <QRect>

struct CaptureContext
{
    QPixmap screenshot;
    QPixmap origScreenshot;

    CaptureGeometry geometry;

    QRect selection;
    QColor color;
    QString savePath;
    QPoint mousePos;
    int toolSize;
    int circleCount;
    bool fullscreen;
    CaptureRequest request = CaptureRequest::GRAPHICAL_MODE;

    QPixmap selectedScreenshotArea() const;

    qreal devicePixelRatio() const
    {
        return geometry.isValid() ? geometry.devicePixelRatio
                                  : screenshot.devicePixelRatio();
    }

    QPoint toGlobalLogical(const QPoint& localLogical) const;
    QPoint toLocalLogical(const QPoint& globalLogical) const;
    QPoint toPhysical(const QPoint& localLogical) const;
    QPoint toLocalLogicalFromPhysical(const QPoint& physical) const;

    QRect toGlobalLogical(const QRect& localLogical) const;
    QRect toLocalLogical(const QRect& globalLogical) const;
    QRect toPhysical(const QRect& localLogical) const;
    QRect toLocalLogicalFromPhysical(const QRect& physical) const;
};

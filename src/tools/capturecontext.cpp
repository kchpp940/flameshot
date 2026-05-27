#include "capturecontext.h"

QPixmap CaptureContext::selectedScreenshotArea() const
{
    if (selection.isNull()) {
        return screenshot;
    }

    QRect sel = selection;

    if (geometry.isValid()) {
        sel = sel.intersected(geometry.pixmapLogicalRect);
    }

    return screenshot.copy(sel);
}

QPoint CaptureContext::toGlobalLogical(const QPoint& localLogical) const
{
    if (geometry.isValid()) {
        return localLogical + geometry.screenLogicalRect.topLeft();
    }
    return localLogical;
}

QPoint CaptureContext::toLocalLogical(const QPoint& globalLogical) const
{
    if (geometry.isValid()) {
        return globalLogical - geometry.screenLogicalRect.topLeft();
    }
    return globalLogical;
}

QPoint CaptureContext::toPhysical(const QPoint& localLogical) const
{
    const qreal dpr = devicePixelRatio();
    return QPoint(qRound(localLogical.x() * dpr),
                  qRound(localLogical.y() * dpr));
}

QPoint CaptureContext::toLocalLogicalFromPhysical(const QPoint& physical) const
{
    const qreal dpr = devicePixelRatio();
    return QPoint(qRound(physical.x() / dpr),
                  qRound(physical.y() / dpr));
}

QRect CaptureContext::toGlobalLogical(const QRect& localLogical) const
{
    return QRect(toGlobalLogical(localLogical.topLeft()),
                 toGlobalLogical(localLogical.bottomRight()));
}

QRect CaptureContext::toLocalLogical(const QRect& globalLogical) const
{
    return QRect(toLocalLogical(globalLogical.topLeft()),
                 toLocalLogical(globalLogical.bottomRight()));
}

QRect CaptureContext::toPhysical(const QRect& localLogical) const
{
    return QRect(toPhysical(localLogical.topLeft()),
                 toPhysical(localLogical.bottomRight()));
}

QRect CaptureContext::toLocalLogicalFromPhysical(const QRect& physical) const
{
    return QRect(toLocalLogicalFromPhysical(physical.topLeft()),
                 toLocalLogicalFromPhysical(physical.bottomRight()));
}

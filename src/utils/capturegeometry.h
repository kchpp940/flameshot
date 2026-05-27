#pragma once

#include <QPixmap>
#include <QRect>
#include <QScreen>

struct CaptureGeometry
{
    QScreen* screen = nullptr;
    qreal devicePixelRatio = 1.0;
    QRect screenLogicalRect;
    QRect pixmapLogicalRect;

    bool isValid() const
    {
        return screen != nullptr &&
               !screenLogicalRect.isEmpty() &&
               !pixmapLogicalRect.isEmpty();
    }

    bool isConsistent() const
    {
        if (!isValid()) {
            return false;
        }
        return pixmapLogicalRect.size() == screenLogicalRect.size();
    }

    QString inconsistencyReport() const
    {
        if (!isValid()) {
            return QStringLiteral("CaptureGeometry is invalid (null screen or empty rects)");
        }
        if (isConsistent()) {
            return QString();
        }
        return QStringLiteral(
                 "CaptureGeometry inconsistency: screen logical %1x%2 vs pixmap logical %3x%4")
          .arg(screenLogicalRect.width())
          .arg(screenLogicalRect.height())
          .arg(pixmapLogicalRect.width())
          .arg(pixmapLogicalRect.height());
    }

    QSize widgetSize() const
    {
        return pixmapLogicalRect.size();
    }

    QRect normalizedScreenRect() const
    {
        QRect r = screenLogicalRect;
        r.moveTo(0, 0);
        return r;
    }

    static CaptureGeometry fromScreen(QScreen* s)
    {
        CaptureGeometry geo;
        if (!s) {
            return geo;
        }
        geo.screen = s;
        geo.devicePixelRatio = s->devicePixelRatio();
        geo.screenLogicalRect = s->geometry();
        geo.pixmapLogicalRect = QRect(QPoint(0, 0), s->size());
        return geo;
    }

    static CaptureGeometry fromPixmap(QScreen* s, const QPixmap& pixmap)
    {
        CaptureGeometry geo;
        if (!s) {
            return geo;
        }
        geo.screen = s;
        geo.devicePixelRatio = pixmap.devicePixelRatio();
        geo.screenLogicalRect = s->geometry();
        int logicalW = qRound(pixmap.width() / pixmap.devicePixelRatio());
        int logicalH = qRound(pixmap.height() / pixmap.devicePixelRatio());
        geo.pixmapLogicalRect = QRect(0, 0, logicalW, logicalH);
        return geo;
    }
};

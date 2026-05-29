// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 Flameshot Contributors

#pragma once

#include <QLine>
#include <QList>
#include <QPoint>
#include <QRect>
#include <QColor>
#include <QVector>

class SnapGuideManager
{
public:
    enum GuideType
    {
        NO_GUIDE = 0,
        SCREEN_EDGE = 1 << 0,
        OBJECT_EDGE = 1 << 1,
        CENTER_LINE = 1 << 2,
        SPACING_GUIDE = 1 << 3,
        ALL_GUIDES = SCREEN_EDGE | OBJECT_EDGE | CENTER_LINE | SPACING_GUIDE
    };
    Q_DECLARE_FLAGS(GuideTypes, GuideType)

    enum Priority
    {
        PRIORITY_SCREEN_EDGE = 0,
        PRIORITY_OBJECT_EDGE = 1,
        PRIORITY_CENTER_LINE = 2,
        PRIORITY_SPACING_GUIDE = 3,
        PRIORITY_COUNT = 4
    };

    enum DragMode
    {
        DRAG_MOVE = 0,
        DRAG_LEFT = 1 << 0,
        DRAG_RIGHT = 1 << 1,
        DRAG_TOP = 1 << 2,
        DRAG_BOTTOM = 1 << 3,
        DRAG_TOP_LEFT = DRAG_TOP | DRAG_LEFT,
        DRAG_TOP_RIGHT = DRAG_TOP | DRAG_RIGHT,
        DRAG_BOTTOM_LEFT = DRAG_BOTTOM | DRAG_LEFT,
        DRAG_BOTTOM_RIGHT = DRAG_BOTTOM | DRAG_RIGHT
    };
    Q_DECLARE_FLAGS(DragModes, DragMode)

    struct SnapResult
    {
        QPoint snappedPoint;
        QRect snappedRect;
        QList<QLine> activeGuides;
        bool snapped = false;
    };

    struct GuideValue
    {
        int position;
        GuideType type;
        GuideValue(int p = 0, GuideType t = NO_GUIDE)
          : position(p)
          , type(t)
        {}
    };

    explicit SnapGuideManager();

    void setSnapThreshold(int threshold);
    int snapThreshold() const { return m_snapThreshold; }

    void setEnabledGuides(GuideTypes types);
    GuideTypes enabledGuides() const { return m_enabledGuides; }

    void setScreenRect(const QRect& screenRect);
    void setObjectRects(const QList<QRect>& objectRects);
    void setSpacing(int spacing);

    SnapResult snapMove(const QPoint& targetPoint,
                        const QRect& activeRect,
                        const QRect& excludeRect = QRect(),
                        GuideTypes guideTypes = ALL_GUIDES) const;

    SnapResult snapResize(const QRect& originalRect,
                          const QRect& targetRect,
                          DragModes dragMode,
                          const QRect& excludeRect = QRect(),
                          GuideTypes guideTypes = ALL_GUIDES) const;

    void clear();

private:
    void collectVerticalGuides(QVector<GuideValue>& guides,
                               const QRect& activeRect,
                               const QRect& excludeRect,
                               GuideTypes guideTypes) const;
    void collectHorizontalGuides(QVector<GuideValue>& guides,
                                 const QRect& activeRect,
                                 const QRect& excludeRect,
                                 GuideTypes guideTypes) const;

    bool trySnapEdge(int& edgePos,
                     const QVector<GuideValue>& guides,
                     QList<QLine>& activeGuides,
                     const QRect& activeRect,
                     bool isVertical) const;

    static int priorityForType(GuideType type);

    int m_snapThreshold;
    GuideTypes m_enabledGuides;
    QRect m_screenRect;
    QList<QRect> m_objectRects;
    int m_spacing;
};

Q_DECLARE_OPERATORS_FOR_FLAGS(SnapGuideManager::GuideTypes)
Q_DECLARE_OPERATORS_FOR_FLAGS(SnapGuideManager::DragModes)

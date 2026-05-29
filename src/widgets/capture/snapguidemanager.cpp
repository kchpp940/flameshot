// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 Flameshot Contributors

#include "snapguidemanager.h"

#include <QLine>
#include <algorithm>

SnapGuideManager::SnapGuideManager()
  : m_snapThreshold(8)
  , m_enabledGuides(ALL_GUIDES)
  , m_spacing(20)
{}

void SnapGuideManager::setSnapThreshold(int threshold)
{
    m_snapThreshold = qMax(1, threshold);
}

void SnapGuideManager::setEnabledGuides(GuideTypes types)
{
    m_enabledGuides = types;
}

void SnapGuideManager::setScreenRect(const QRect& screenRect)
{
    m_screenRect = screenRect;
}

void SnapGuideManager::setObjectRects(const QList<QRect>& objectRects)
{
    m_objectRects = objectRects;
}

void SnapGuideManager::setSpacing(int spacing)
{
    m_spacing = qMax(1, spacing);
}

void SnapGuideManager::clear()
{
    m_objectRects.clear();
    m_screenRect = QRect();
}

int SnapGuideManager::priorityForType(GuideType type)
{
    switch (type) {
        case SCREEN_EDGE:
            return PRIORITY_SCREEN_EDGE;
        case OBJECT_EDGE:
            return PRIORITY_OBJECT_EDGE;
        case CENTER_LINE:
            return PRIORITY_CENTER_LINE;
        case SPACING_GUIDE:
            return PRIORITY_SPACING_GUIDE;
        default:
            return PRIORITY_COUNT;
    }
}

void SnapGuideManager::collectVerticalGuides(QVector<GuideValue>& guides,
                                             const QRect& activeRect,
                                             const QRect& excludeRect,
                                             GuideTypes guideTypes) const
{
    GuideTypes effectiveTypes = guideTypes & m_enabledGuides;

    if (effectiveTypes.testFlag(SCREEN_EDGE) && m_screenRect.isValid()) {
        guides.append(GuideValue(m_screenRect.left(), SCREEN_EDGE));
        guides.append(GuideValue(m_screenRect.right(), SCREEN_EDGE));
    }

    if (effectiveTypes.testFlag(CENTER_LINE) && m_screenRect.isValid()) {
        guides.append(GuideValue(m_screenRect.center().x(), CENTER_LINE));
    }

    for (const QRect& objRect : m_objectRects) {
        if (objRect == activeRect || objRect == excludeRect ||
            (excludeRect.isValid() && excludeRect.intersects(objRect))) {
            continue;
        }

        if (effectiveTypes.testFlag(OBJECT_EDGE)) {
            guides.append(GuideValue(objRect.left(), OBJECT_EDGE));
            guides.append(GuideValue(objRect.right(), OBJECT_EDGE));
        }

        if (effectiveTypes.testFlag(CENTER_LINE)) {
            guides.append(GuideValue(objRect.center().x(), CENTER_LINE));
        }

        if (effectiveTypes.testFlag(SPACING_GUIDE)) {
            guides.append(GuideValue(
              objRect.left() - m_spacing - activeRect.width(), SPACING_GUIDE));
            guides.append(GuideValue(objRect.right() + m_spacing, SPACING_GUIDE));
        }
    }
}

void SnapGuideManager::collectHorizontalGuides(QVector<GuideValue>& guides,
                                               const QRect& activeRect,
                                               const QRect& excludeRect,
                                               GuideTypes guideTypes) const
{
    GuideTypes effectiveTypes = guideTypes & m_enabledGuides;

    if (effectiveTypes.testFlag(SCREEN_EDGE) && m_screenRect.isValid()) {
        guides.append(GuideValue(m_screenRect.top(), SCREEN_EDGE));
        guides.append(GuideValue(m_screenRect.bottom(), SCREEN_EDGE));
    }

    if (effectiveTypes.testFlag(CENTER_LINE) && m_screenRect.isValid()) {
        guides.append(GuideValue(m_screenRect.center().y(), CENTER_LINE));
    }

    for (const QRect& objRect : m_objectRects) {
        if (objRect == activeRect || objRect == excludeRect ||
            (excludeRect.isValid() && excludeRect.intersects(objRect))) {
            continue;
        }

        if (effectiveTypes.testFlag(OBJECT_EDGE)) {
            guides.append(GuideValue(objRect.top(), OBJECT_EDGE));
            guides.append(GuideValue(objRect.bottom(), OBJECT_EDGE));
        }

        if (effectiveTypes.testFlag(CENTER_LINE)) {
            guides.append(GuideValue(objRect.center().y(), CENTER_LINE));
        }

        if (effectiveTypes.testFlag(SPACING_GUIDE)) {
            guides.append(GuideValue(
              objRect.top() - m_spacing - activeRect.height(), SPACING_GUIDE));
            guides.append(GuideValue(objRect.bottom() + m_spacing, SPACING_GUIDE));
        }
    }
}

bool SnapGuideManager::trySnapEdge(int& edgePos,
                                   const QVector<GuideValue>& guides,
                                   QList<QLine>& activeGuides,
                                   const QRect& activeRect,
                                   bool isVertical) const
{
    bool snapped = false;
    int bestPriority = PRIORITY_COUNT;
    int bestDiff = m_snapThreshold;
    int bestGuidePos = 0;

    for (const GuideValue& guide : guides) {
        int priority = priorityForType(guide.type);
        int diff = qAbs(edgePos - guide.position);

        if (diff < m_snapThreshold) {
            if (priority < bestPriority ||
                (priority == bestPriority && diff < bestDiff)) {
                bestPriority = priority;
                bestDiff = diff;
                bestGuidePos = guide.position;
                snapped = true;
            }
        }
    }

    if (snapped) {
        edgePos = bestGuidePos;

        int minX, maxX, minY, maxY;
        if (m_screenRect.isValid()) {
            minX = m_screenRect.left();
            maxX = m_screenRect.right();
            minY = m_screenRect.top();
            maxY = m_screenRect.bottom();
        } else {
            minX = activeRect.left();
            maxX = activeRect.right();
            minY = activeRect.top();
            maxY = activeRect.bottom();
        }

        if (isVertical) {
            activeGuides.append(QLine(bestGuidePos, minY, bestGuidePos, maxY));
        } else {
            activeGuides.append(QLine(minX, bestGuidePos, maxX, bestGuidePos));
        }
    }

    return snapped;
}

SnapGuideManager::SnapResult SnapGuideManager::snapMove(
  const QPoint& targetPoint,
  const QRect& activeRect,
  const QRect& excludeRect,
  GuideTypes guideTypes) const
{
    SnapResult result;
    result.snappedRect = activeRect;
    result.snappedRect.moveTo(targetPoint);
    result.snappedPoint = targetPoint;
    result.snapped = false;

    if (m_enabledGuides == NO_GUIDE) {
        return result;
    }

    QRect targetRect = activeRect;
    targetRect.moveTo(targetPoint);

    QVector<GuideValue> verticalGuides, horizontalGuides;
    collectVerticalGuides(verticalGuides, targetRect, excludeRect, guideTypes);
    collectHorizontalGuides(horizontalGuides, targetRect, excludeRect, guideTypes);

    int left = targetRect.left();
    int right = targetRect.right();
    int top = targetRect.top();
    int bottom = targetRect.bottom();

    bool xSnapped = trySnapEdge(left, verticalGuides, result.activeGuides, targetRect, true);
    bool ySnapped = trySnapEdge(top, horizontalGuides, result.activeGuides, targetRect, false);

    if (xSnapped || ySnapped) {
        if (xSnapped) {
            int width = right - left;
            left = left;
            right = left + width;
        }
        if (ySnapped) {
            int height = bottom - top;
            top = top;
            bottom = top + height;
        }

        result.snappedRect = QRect(QPoint(left, top), QPoint(right, bottom));
        result.snappedPoint = result.snappedRect.topLeft();
        result.snapped = true;
    }

    return result;
}

SnapGuideManager::SnapResult SnapGuideManager::snapResize(
  const QRect& originalRect,
  const QRect& targetRect,
  DragModes dragMode,
  const QRect& excludeRect,
  GuideTypes guideTypes) const
{
    SnapResult result;
    result.snappedRect = targetRect;
    result.snappedPoint = targetRect.topLeft();
    result.snapped = false;

    if (m_enabledGuides == NO_GUIDE) {
        return result;
    }

    QVector<GuideValue> verticalGuides, horizontalGuides;
    collectVerticalGuides(verticalGuides, targetRect, excludeRect, guideTypes);
    collectHorizontalGuides(horizontalGuides, targetRect, excludeRect, guideTypes);

    int left = targetRect.left();
    int right = targetRect.right();
    int top = targetRect.top();
    int bottom = targetRect.bottom();

    bool leftSnapped = false;
    bool rightSnapped = false;
    bool topSnapped = false;
    bool bottomSnapped = false;

    if (dragMode.testFlag(DRAG_LEFT)) {
        leftSnapped = trySnapEdge(left, verticalGuides, result.activeGuides, targetRect, true);
    }
    if (dragMode.testFlag(DRAG_RIGHT)) {
        rightSnapped = trySnapEdge(right, verticalGuides, result.activeGuides, targetRect, true);
    }
    if (dragMode.testFlag(DRAG_TOP)) {
        topSnapped = trySnapEdge(top, horizontalGuides, result.activeGuides, targetRect, false);
    }
    if (dragMode.testFlag(DRAG_BOTTOM)) {
        bottomSnapped = trySnapEdge(bottom, horizontalGuides, result.activeGuides, targetRect, false);
    }

    if (leftSnapped || rightSnapped || topSnapped || bottomSnapped) {
        if (!dragMode.testFlag(DRAG_LEFT)) {
            left = originalRect.left();
        }
        if (!dragMode.testFlag(DRAG_RIGHT)) {
            right = originalRect.right();
        }
        if (!dragMode.testFlag(DRAG_TOP)) {
            top = originalRect.top();
        }
        if (!dragMode.testFlag(DRAG_BOTTOM)) {
            bottom = originalRect.bottom();
        }

        result.snappedRect = QRect(QPoint(left, top), QPoint(right, bottom)).normalized();
        result.snappedPoint = result.snappedRect.topLeft();
        result.snapped = true;
    }

    return result;
}

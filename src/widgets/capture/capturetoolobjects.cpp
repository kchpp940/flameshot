// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2021 Yurii Puchkov & Contributors

#include "capturetoolobjects.h"

#include <algorithm>

#define SEARCH_RADIUS_NEAR 3
#define SEARCH_RADIUS_FAR 5
#define SEARCH_RADIUS_TEXT_HANDICAP 5

CaptureToolObjects::CaptureToolObjects(QObject* parent)
  : QObject(parent)
{}

void CaptureToolObjects::append(const QPointer<CaptureTool>& captureTool)
{
    if (!captureTool.isNull()) {
        m_captureToolObjects.append(captureTool->copy(captureTool->parent()));
        LayerMetadata meta;
        meta.zOrder = m_captureToolObjects.size() - 1;
        m_layerMetadata.append(meta);
        m_imageCache.clear();
    }
}

void CaptureToolObjects::insert(int index,
                                const QPointer<CaptureTool>& captureTool)
{
    if (!captureTool.isNull() && index >= 0 &&
        index <= m_captureToolObjects.size()) {
        m_captureToolObjects.insert(index,
                                    captureTool->copy(captureTool->parent()));
        LayerMetadata meta;
        m_layerMetadata.insert(index, meta);
        for (int i = index; i < m_layerMetadata.size(); ++i) {
            m_layerMetadata[i].zOrder = i;
        }
        m_imageCache.clear();
    }
}

void CaptureToolObjects::moveLayer(int fromIndex, int toIndex)
{
    if (fromIndex < 0 || fromIndex >= m_captureToolObjects.size() ||
        toIndex < 0 || toIndex >= m_captureToolObjects.size() ||
        fromIndex == toIndex) {
        return;
    }

    QPointer<CaptureTool> tool = m_captureToolObjects.takeAt(fromIndex);
    LayerMetadata meta = m_layerMetadata.takeAt(fromIndex);

    m_captureToolObjects.insert(toIndex, tool);
    m_layerMetadata.insert(toIndex, meta);

    for (int i = 0; i < m_layerMetadata.size(); ++i) {
        m_layerMetadata[i].zOrder = i;
    }
    m_imageCache.clear();
}

QPointer<CaptureTool> CaptureToolObjects::at(int index)
{
    if (index >= 0 && index < m_captureToolObjects.size()) {
        return m_captureToolObjects[index];
    }
    return nullptr;
}

void CaptureToolObjects::clear()
{
    m_captureToolObjects.clear();
    m_layerMetadata.clear();
}

QList<QPointer<CaptureTool>> CaptureToolObjects::captureToolObjects()
{
    return m_captureToolObjects;
}

int CaptureToolObjects::size()
{
    return m_captureToolObjects.size();
}

void CaptureToolObjects::removeAt(int index)
{
    if (index >= 0 && index < m_captureToolObjects.size()) {
        int removedGroupId = m_layerMetadata[index].groupId;
        m_captureToolObjects.removeAt(index);
        m_layerMetadata.removeAt(index);
        for (int i = index; i < m_layerMetadata.size(); ++i) {
            m_layerMetadata[i].zOrder = i;
        }
        if (removedGroupId != -1) {
            bool groupStillExists = false;
            for (const auto& meta : m_layerMetadata) {
                if (meta.groupId == removedGroupId) {
                    groupStillExists = true;
                    break;
                }
            }
            if (!groupStillExists) {
                // Group was automatically dissolved when last member removed
            }
        }
        m_imageCache.clear();
    }
}

int CaptureToolObjects::find(const QPoint& pos, QSize captureSize)
{
    if (m_captureToolObjects.empty()) {
        return -1;
    }
    QPixmap pixmap(captureSize);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    int radius = SEARCH_RADIUS_NEAR;
    int index = findWithRadius(painter, pixmap, pos, radius);
    if (-1 == index) {
        radius = SEARCH_RADIUS_FAR;
        pixmap.fill(Qt::transparent);
        index = findWithRadius(painter, pixmap, pos, radius);
    }
    return index;
}

int CaptureToolObjects::findWithRadius(QPainter& painter,
                                       QPixmap& pixmap,
                                       const QPoint& pos,
                                       int radius)
{
    int index = m_captureToolObjects.size() - 1;
    bool useCache = true;
    m_imageCache.clear();
    if (m_imageCache.size() != m_captureToolObjects.size() && index >= 0) {
        m_imageCache.clear();
        useCache = false;
    }
    for (; index >= 0; --index) {
        if (m_layerMetadata[index].hidden) {
            continue;
        }
        int groupId = m_layerMetadata[index].groupId;
        if (groupId != -1 && isGroupHidden(groupId)) {
            continue;
        }
        int currentRadius = radius;
        QImage image;
        auto toolItem = m_captureToolObjects.at(index);
        if (useCache) {
            image = m_imageCache.at(index);
        } else {
            toolItem->drawSearchArea(painter, pixmap);
            image = pixmap.toImage();
            m_imageCache.insert(0, image);
        }

        if (toolItem->type() == CaptureTool::TYPE_TEXT) {
            if (currentRadius > SEARCH_RADIUS_NEAR) {
                continue;
            }
            currentRadius += SEARCH_RADIUS_TEXT_HANDICAP;
        }

        for (int x = pos.x() - currentRadius; x <= pos.x() + currentRadius;
             ++x) {
            for (int y = pos.y() - currentRadius; y <= pos.y() + currentRadius;
                 ++y) {
                QRgb rgb = image.pixel(x, y);
                if (rgb != 0) {
                    return index;
                }
            }
        }
    }
    return -1;
}

CaptureToolObjects& CaptureToolObjects::operator=(
  const CaptureToolObjects& other)
{
    while (this->m_captureToolObjects.size() >
           other.m_captureToolObjects.size()) {
        this->m_captureToolObjects.removeLast();
        this->m_layerMetadata.removeLast();
    }

    int count = 0;
    for (const auto& item : other.m_captureToolObjects) {
        QPointer<CaptureTool> itemCopy = item->copy(item->parent());
        if (count < this->m_captureToolObjects.size()) {
            this->m_captureToolObjects[count] = itemCopy;
            this->m_layerMetadata[count] = other.m_layerMetadata[count];
        } else {
            this->m_captureToolObjects.append(itemCopy);
            this->m_layerMetadata.append(other.m_layerMetadata[count]);
        }
        count++;
    }
    return *this;
}

LayerMetadata& CaptureToolObjects::metadata(int index)
{
    static LayerMetadata dummy;
    if (index >= 0 && index < m_layerMetadata.size()) {
        return m_layerMetadata[index];
    }
    return dummy;
}

const LayerMetadata& CaptureToolObjects::metadata(int index) const
{
    static LayerMetadata dummy;
    if (index >= 0 && index < m_layerMetadata.size()) {
        return m_layerMetadata[index];
    }
    return dummy;
}

void CaptureToolObjects::setMetadata(int index, const LayerMetadata& meta)
{
    if (index >= 0 && index < m_layerMetadata.size()) {
        m_layerMetadata[index] = meta;
        m_imageCache.clear();
    }
}

int CaptureToolObjects::getNextGroupId() const
{
    int maxId = 0;
    for (const auto& meta : m_layerMetadata) {
        if (meta.groupId > maxId) {
            maxId = meta.groupId;
        }
    }
    return maxId + 1;
}

int CaptureToolObjects::createGroup(const QList<int>& indices)
{
    if (indices.size() < 2) {
        return -1;
    }

    int groupId = getNextGroupId();
    for (int index : indices) {
        if (index >= 0 && index < m_layerMetadata.size()) {
            m_layerMetadata[index].groupId = groupId;
        }
    }
    m_imageCache.clear();
    return groupId;
}

void CaptureToolObjects::ungroup(int groupId)
{
    if (groupId < 0) {
        return;
    }
    for (auto& meta : m_layerMetadata) {
        if (meta.groupId == groupId) {
            meta.groupId = -1;
        }
    }
    m_imageCache.clear();
}

QList<int> CaptureToolObjects::groupIds() const
{
    QList<int> ids;
    for (const auto& meta : m_layerMetadata) {
        if (meta.groupId != -1 && !ids.contains(meta.groupId)) {
            ids.append(meta.groupId);
        }
    }
    return ids;
}

QList<int> CaptureToolObjects::layersInGroup(int groupId) const
{
    QList<int> indices;
    if (groupId < 0) {
        return indices;
    }
    for (int i = 0; i < m_layerMetadata.size(); ++i) {
        if (m_layerMetadata[i].groupId == groupId) {
            indices.append(i);
        }
    }
    return indices;
}

int CaptureToolObjects::groupIdForLayer(int index) const
{
    if (index >= 0 && index < m_layerMetadata.size()) {
        return m_layerMetadata[index].groupId;
    }
    return -1;
}

bool CaptureToolObjects::isLayerLocked(int index) const
{
    if (index >= 0 && index < m_layerMetadata.size()) {
        return m_layerMetadata[index].locked;
    }
    return false;
}

bool CaptureToolObjects::isLayerHidden(int index) const
{
    if (index >= 0 && index < m_layerMetadata.size()) {
        return m_layerMetadata[index].hidden;
    }
    return false;
}

void CaptureToolObjects::setLayerLocked(int index, bool locked)
{
    if (index >= 0 && index < m_layerMetadata.size()) {
        m_layerMetadata[index].locked = locked;
        m_imageCache.clear();
    }
}

void CaptureToolObjects::setLayerHidden(int index, bool hidden)
{
    if (index >= 0 && index < m_layerMetadata.size()) {
        m_layerMetadata[index].hidden = hidden;
        m_imageCache.clear();
    }
}

void CaptureToolObjects::moveGroup(int groupId, const QPoint& offset)
{
    if (groupId < 0) {
        return;
    }
    for (int i = 0; i < m_captureToolObjects.size(); ++i) {
        if (m_layerMetadata[i].groupId == groupId &&
            !m_layerMetadata[i].locked) {
            auto tool = m_captureToolObjects[i];
            if (!tool.isNull()) {
                const QPoint* pos = tool->pos();
                if (pos) {
                    tool->move(*pos + offset);
                }
            }
        }
    }
    m_imageCache.clear();
}

QRect CaptureToolObjects::groupBoundingRect(int groupId) const
{
    QRect rect;
    if (groupId < 0) {
        return rect;
    }
    for (int i = 0; i < m_captureToolObjects.size(); ++i) {
        if (m_layerMetadata[i].groupId == groupId &&
            !m_layerMetadata[i].hidden) {
            auto tool = m_captureToolObjects[i];
            if (!tool.isNull()) {
                QRect toolRect = tool->boundingRect();
                if (rect.isNull()) {
                    rect = toolRect;
                } else {
                    rect = rect.united(toolRect);
                }
            }
        }
    }
    return rect;
}

QList<int> CaptureToolObjects::allLayersInGroups(
  const QList<int>& indices) const
{
    QList<int> result;
    QList<int> groupIdsToExpand;

    for (int idx : indices) {
        if (idx >= 0 && idx < m_layerMetadata.size()) {
            int gid = m_layerMetadata[idx].groupId;
            if (gid != -1 && !groupIdsToExpand.contains(gid)) {
                groupIdsToExpand.append(gid);
            } else if (gid == -1 && !result.contains(idx)) {
                result.append(idx);
            }
        }
    }

    for (int gid : groupIdsToExpand) {
        for (int idx : layersInGroup(gid)) {
            if (!result.contains(idx)) {
                result.append(idx);
            }
        }
    }

    std::sort(result.begin(), result.end());
    return result;
}

bool CaptureToolObjects::isGroupLocked(int groupId) const
{
    if (groupId < 0) {
        return false;
    }
    for (const auto& meta : m_layerMetadata) {
        if (meta.groupId == groupId && meta.locked) {
            return true;
        }
    }
    return false;
}

bool CaptureToolObjects::isGroupHidden(int groupId) const
{
    if (groupId < 0) {
        return false;
    }
    for (const auto& meta : m_layerMetadata) {
        if (meta.groupId == groupId && meta.hidden) {
            return true;
        }
    }
    return false;
}

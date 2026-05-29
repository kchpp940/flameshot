// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 Flameshot Contributors

#include "layermodel.h"

#include <QPainter>
#include <QPixmap>

#define SEARCH_RADIUS_NEAR 3
#define SEARCH_RADIUS_FAR 5
#define SEARCH_RADIUS_TEXT_HANDICAP 5

LayerModel::LayerModel(QObject* parent)
  : QObject(parent)
  , m_selectedIndex(-1)
{}

LayerModel::~LayerModel()
{
    clear();
}

int LayerModel::count() const
{
    return m_layers.count();
}

bool LayerModel::isEmpty() const
{
    return m_layers.isEmpty();
}

CaptureTool* LayerModel::toolAt(int index) const
{
    if (index >= 0 && index < m_layers.count()) {
        return m_layers[index].tool;
    }
    return nullptr;
}

LayerModel::LayerItem LayerModel::itemAt(int index) const
{
    if (index >= 0 && index < m_layers.count()) {
        return m_layers[index];
    }
    return LayerItem();
}

int LayerModel::indexOf(CaptureTool* tool) const
{
    for (int i = 0; i < m_layers.count(); ++i) {
        if (m_layers[i].tool == tool) {
            return i;
        }
    }
    return -1;
}

int LayerModel::findToolAtPos(const QPoint& pos, const QSize& captureSize) const
{
    if (m_layers.empty()) {
        return -1;
    }
    QPixmap pixmap(captureSize);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);

    int radius = SEARCH_RADIUS_NEAR;

    for (int attempt = 0; attempt < 2; ++attempt) {
        if (attempt == 1) {
            radius = SEARCH_RADIUS_FAR;
            pixmap.fill(Qt::transparent);
        }

        for (int i = m_layers.size() - 1; i >= 0; --i) {
            if (m_layers[i].isHidden) {
                continue;
            }

            int currentRadius = radius;
            CaptureTool* toolItem = m_layers[i].tool;
            if (!toolItem) {
                continue;
            }

            if (toolItem->type() == CaptureTool::TYPE_TEXT) {
                if (currentRadius > SEARCH_RADIUS_NEAR) {
                    continue;
                }
                currentRadius += SEARCH_RADIUS_TEXT_HANDICAP;
            }

            toolItem->drawSearchArea(painter, pixmap);
            QImage image = pixmap.toImage();

            for (int x = pos.x() - currentRadius; x <= pos.x() + currentRadius;
                 ++x) {
                for (int y = pos.y() - currentRadius;
                     y <= pos.y() + currentRadius;
                     ++y) {
                    if (x >= 0 && x < image.width() && y >= 0 &&
                        y < image.height()) {
                        QRgb rgb = image.pixel(x, y);
                        if (rgb != 0) {
                            return i;
                        }
                    }
                }
            }
        }
    }
    return -1;
}

void LayerModel::addTool(CaptureTool* tool)
{
    if (!tool) {
        return;
    }
    LayerItem item(tool);
    m_layers.append(item);
    emit layerAdded(m_layers.count() - 1);
}

void LayerModel::insertTool(int index, CaptureTool* tool)
{
    if (!tool || index < 0 || index > m_layers.count()) {
        return;
    }
    LayerItem item(tool);
    m_layers.insert(index, item);

    if (m_selectedIndex >= index) {
        m_selectedIndex++;
    }

    emit layerAdded(index);
}

void LayerModel::removeTool(int index)
{
    if (index < 0 || index >= m_layers.count()) {
        return;
    }

    m_layers.removeAt(index);

    if (m_selectedIndex == index) {
        m_selectedIndex = -1;
        emit selectionChanged(index, -1);
    } else if (m_selectedIndex > index) {
        m_selectedIndex--;
    }

    emit layerRemoved(index);
}

void LayerModel::clear()
{
    m_layers.clear();
    m_selectedIndex = -1;
    emit modelReset();
}

bool LayerModel::isSelected(int index) const
{
    return index >= 0 && index < m_layers.count() && m_selectedIndex == index;
}

void LayerModel::setSelected(int index, bool selected)
{
    if (index < -1 || index >= m_layers.count()) {
        return;
    }

    int oldIndex = m_selectedIndex;

    if (selected) {
        m_selectedIndex = index;
    } else if (m_selectedIndex == index) {
        m_selectedIndex = -1;
    }

    if (oldIndex != m_selectedIndex) {
        emit selectionChanged(oldIndex, m_selectedIndex);
    }
}

int LayerModel::selectedIndex() const
{
    return m_selectedIndex;
}

void LayerModel::clearSelection()
{
    if (m_selectedIndex != -1) {
        int oldIndex = m_selectedIndex;
        m_selectedIndex = -1;
        emit selectionChanged(oldIndex, -1);
    }
}

bool LayerModel::isLocked(int index) const
{
    if (index < 0 || index >= m_layers.count()) {
        return false;
    }
    return m_layers[index].isLocked;
}

void LayerModel::setLocked(int index, bool locked)
{
    if (index < 0 || index >= m_layers.count()) {
        return;
    }
    if (m_layers[index].isLocked != locked) {
        m_layers[index].isLocked = locked;
        emit layerStateChanged(index);
    }
}

void LayerModel::toggleLocked(int index)
{
    setLocked(index, !isLocked(index));
}

bool LayerModel::isHidden(int index) const
{
    if (index < 0 || index >= m_layers.count()) {
        return false;
    }
    return m_layers[index].isHidden;
}

void LayerModel::setHidden(int index, bool hidden)
{
    if (index < 0 || index >= m_layers.count()) {
        return;
    }
    if (m_layers[index].isHidden != hidden) {
        m_layers[index].isHidden = hidden;
        emit layerStateChanged(index);
    }
}

void LayerModel::toggleHidden(int index)
{
    setHidden(index, !isHidden(index));
}

void LayerModel::moveLayerUp(int index)
{
    if (index <= 0 || index >= m_layers.count()) {
        return;
    }

    m_layers.swapItemsAt(index - 1, index);

    if (m_selectedIndex == index) {
        m_selectedIndex = index - 1;
    } else if (m_selectedIndex == index - 1) {
        m_selectedIndex = index;
    }

    emit layerMoved(index, index - 1);
}

void LayerModel::moveLayerDown(int index)
{
    if (index < 0 || index >= m_layers.count() - 1) {
        return;
    }

    m_layers.swapItemsAt(index, index + 1);

    if (m_selectedIndex == index) {
        m_selectedIndex = index + 1;
    } else if (m_selectedIndex == index + 1) {
        m_selectedIndex = index;
    }

    emit layerMoved(index, index + 1);
}

void LayerModel::moveLayerToTop(int index)
{
    if (index < 0 || index >= m_layers.count() - 1) {
        return;
    }

    LayerItem item = m_layers.takeAt(index);
    m_layers.append(item);

    if (m_selectedIndex == index) {
        m_selectedIndex = m_layers.count() - 1;
    } else if (m_selectedIndex > index) {
        m_selectedIndex--;
    }

    emit layerMoved(index, m_layers.count() - 1);
}

void LayerModel::moveLayerToBottom(int index)
{
    if (index <= 0 || index >= m_layers.count()) {
        return;
    }

    LayerItem item = m_layers.takeAt(index);
    m_layers.prepend(item);

    if (m_selectedIndex == index) {
        m_selectedIndex = 0;
    } else if (m_selectedIndex < index) {
        m_selectedIndex++;
    }

    emit layerMoved(index, 0);
}

LayerModelSnapshot LayerModel::takeSnapshot() const
{
    LayerModelSnapshot snapshot;
    for (const auto& item : m_layers) {
        snapshot.appendItem(item.tool, item.isLocked, item.isHidden);
    }
    return snapshot;
}

void LayerModel::restoreSnapshot(const LayerModelSnapshot& snapshot)
{
    m_layers.clear();
    m_selectedIndex = -1;

    for (int i = 0; i < snapshot.count(); ++i) {
        LayerItem item;
        item.tool = snapshot.toolAt(i) ? snapshot.toolAt(i)->copy(this) : nullptr;
        item.isLocked = snapshot.isLocked(i);
        item.isHidden = snapshot.isHidden(i);
        m_layers.append(item);
    }

    emit modelReset();
}

QList<CaptureTool*> LayerModel::visibleTools() const
{
    QList<CaptureTool*> result;
    for (const auto& item : m_layers) {
        if (!item.isHidden) {
            result.append(item.tool);
        }
    }
    return result;
}

QList<CaptureTool*> LayerModel::allTools() const
{
    QList<CaptureTool*> result;
    for (const auto& item : m_layers) {
        result.append(item.tool);
    }
    return result;
}

CaptureTool* LayerModel::selectedTool() const
{
    return toolAt(m_selectedIndex);
}

int LayerModel::hitTestAndSelect(const QPoint& pos, const QSize& captureSize)
{
    int index = findToolAtPos(pos, captureSize);
    if (index >= 0) {
        setSelected(index, true);
    } else {
        clearSelection();
    }
    return index;
}

bool LayerModel::removeSelectedLayer()
{
    if (m_selectedIndex < 0 || m_selectedIndex >= m_layers.count()) {
        return false;
    }

    CaptureTool* tool = m_layers[m_selectedIndex].tool;
    if (!tool) {
        return false;
    }

    if (tool->type() == CaptureTool::TYPE_CIRCLECOUNT) {
        int removedCircleCount = tool->count();
        for (auto& item : m_layers) {
            if (item.tool && item.tool->type() == CaptureTool::TYPE_CIRCLECOUNT &&
                item.tool->count() > removedCircleCount) {
                item.tool->setCount(item.tool->count() - 1);
            }
        }
    }

    removeTool(m_selectedIndex);
    return true;
}

bool LayerModel::moveSelectedLayerUp()
{
    if (m_selectedIndex <= 0 || m_selectedIndex >= m_layers.count()) {
        return false;
    }
    moveLayerUp(m_selectedIndex);
    return true;
}

bool LayerModel::moveSelectedLayerDown()
{
    if (m_selectedIndex < 0 || m_selectedIndex >= m_layers.count() - 1) {
        return false;
    }
    moveLayerDown(m_selectedIndex);
    return true;
}

bool LayerModel::moveSelectedLayerToTop()
{
    if (m_selectedIndex < 0 || m_selectedIndex >= m_layers.count() - 1) {
        return false;
    }
    moveLayerToTop(m_selectedIndex);
    return true;
}

bool LayerModel::moveSelectedLayerToBottom()
{
    if (m_selectedIndex <= 0 || m_selectedIndex >= m_layers.count()) {
        return false;
    }
    moveLayerToBottom(m_selectedIndex);
    return true;
}

void LayerModel::processAllLayers(QPainter& painter, const QPixmap& pixmap) const
{
    painter.setRenderHint(QPainter::Antialiasing);
    for (const auto& item : m_layers) {
        if (!item.isHidden && item.tool) {
            item.tool->process(painter, pixmap);
        }
    }
}

QList<CaptureTool*> LayerModel::circleCountTools() const
{
    QList<CaptureTool*> result;
    for (const auto& item : m_layers) {
        if (item.tool && item.tool->type() == CaptureTool::TYPE_CIRCLECOUNT) {
            result.append(item.tool);
        }
    }
    return result;
}

QList<QRect> LayerModel::allToolBoundingRects() const
{
    QList<QRect> result;
    for (const auto& item : m_layers) {
        if (item.tool) {
            result.append(item.tool->boundingRect());
        }
    }
    return result;
}


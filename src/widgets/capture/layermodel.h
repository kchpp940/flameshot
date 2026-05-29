// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 Flameshot Contributors

#pragma once

#include "tools/capturetool.h"

#include <QList>
#include <QObject>
#include <QPointer>

class LayerModelSnapshot
{
public:
    struct SnapshotItem
    {
        CaptureTool* tool;
        bool isLocked;
        bool isHidden;

        SnapshotItem()
          : tool(nullptr)
          , isLocked(false)
          , isHidden(false)
        {}
    };

    LayerModelSnapshot() = default;
    ~LayerModelSnapshot() = default;

    LayerModelSnapshot(const LayerModelSnapshot& other)
    {
        m_items.reserve(other.m_items.size());
        for (const auto& item : other.m_items) {
            SnapshotItem si;
            si.tool = item.tool ? item.tool->copy() : nullptr;
            si.isLocked = item.isLocked;
            si.isHidden = item.isHidden;
            m_items.append(si);
        }
    }

    LayerModelSnapshot& operator=(const LayerModelSnapshot& other)
    {
        if (this != &other) {
            qDeleteAll(ownedTools());
            m_items.clear();
            m_items.reserve(other.m_items.size());
            for (const auto& item : other.m_items) {
                SnapshotItem si;
                si.tool = item.tool ? item.tool->copy() : nullptr;
                si.isLocked = item.isLocked;
                si.isHidden = item.isHidden;
                m_items.append(si);
            }
        }
        return *this;
    }

    LayerModelSnapshot(LayerModelSnapshot&& other) noexcept
      : m_items(std::move(other.m_items))
    {
        other.m_items.clear();
    }

    LayerModelSnapshot& operator=(LayerModelSnapshot&& other) noexcept
    {
        if (this != &other) {
            qDeleteAll(ownedTools());
            m_items = std::move(other.m_items);
            other.m_items.clear();
        }
        return *this;
    }

    int count() const { return m_items.size(); }
    bool isEmpty() const { return m_items.isEmpty(); }

    CaptureTool* toolAt(int index) const
    {
        if (index >= 0 && index < m_items.size()) {
            return m_items[index].tool;
        }
        return nullptr;
    }

    bool isLocked(int index) const
    {
        if (index >= 0 && index < m_items.size()) {
            return m_items[index].isLocked;
        }
        return false;
    }

    bool isHidden(int index) const
    {
        if (index >= 0 && index < m_items.size()) {
            return m_items[index].isHidden;
        }
        return false;
    }

    void appendItem(CaptureTool* tool, bool locked, bool hidden)
    {
        SnapshotItem si;
        si.tool = tool;
        si.isLocked = locked;
        si.isHidden = hidden;
        m_items.append(si);
    }

    void clear()
    {
        qDeleteAll(ownedTools());
        m_items.clear();
    }

private:
    QList<QObject*> ownedTools() const
    {
        QList<QObject*> result;
        for (const auto& item : m_items) {
            if (item.tool) {
                result.append(item.tool);
            }
        }
        return result;
    }

    QList<SnapshotItem> m_items;
};

class LayerModel : public QObject
{
    Q_OBJECT

public:
    struct LayerItem
    {
        QPointer<CaptureTool> tool;
        bool isLocked;
        bool isHidden;

        LayerItem()
          : isLocked(false)
          , isHidden(false)
        {}
        explicit LayerItem(CaptureTool* t)
          : tool(t)
          , isLocked(false)
          , isHidden(false)
        {}
    };

    explicit LayerModel(QObject* parent = nullptr);
    ~LayerModel() override;

    int count() const;
    bool isEmpty() const;

    CaptureTool* toolAt(int index) const;
    LayerItem itemAt(int index) const;

    CaptureTool* selectedTool() const;

    int indexOf(CaptureTool* tool) const;
    int findToolAtPos(const QPoint& pos, const QSize& captureSize) const;
    int hitTestAndSelect(const QPoint& pos, const QSize& captureSize);

    void addTool(CaptureTool* tool);
    void insertTool(int index, CaptureTool* tool);
    void removeTool(int index);
    void clear();

    bool removeSelectedLayer();

    bool isSelected(int index) const;
    void setSelected(int index, bool selected);
    int selectedIndex() const;
    void clearSelection();

    bool isLocked(int index) const;
    void setLocked(int index, bool locked);
    void toggleLocked(int index);

    bool isHidden(int index) const;
    void setHidden(int index, bool hidden);
    void toggleHidden(int index);

    void moveLayerUp(int index);
    void moveLayerDown(int index);
    void moveLayerToTop(int index);
    void moveLayerToBottom(int index);

    bool moveSelectedLayerUp();
    bool moveSelectedLayerDown();
    bool moveSelectedLayerToTop();
    bool moveSelectedLayerToBottom();

    void processAllLayers(QPainter& painter, const QPixmap& pixmap) const;

    QList<CaptureTool*> circleCountTools() const;
    QList<QRect> allToolBoundingRects() const;

    LayerModelSnapshot takeSnapshot() const;
    void restoreSnapshot(const LayerModelSnapshot& snapshot);

    QList<CaptureTool*> visibleTools() const;
    QList<CaptureTool*> allTools() const;

signals:
    void layerAdded(int index);
    void layerRemoved(int index);
    void layerMoved(int fromIndex, int toIndex);
    void layersReordered();
    void selectionChanged(int oldIndex, int newIndex);
    void layerStateChanged(int index);
    void modelReset();

private:
    QList<LayerItem> m_layers;
    int m_selectedIndex;
};

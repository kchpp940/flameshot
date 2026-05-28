// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2021 Yurii Puchkov & Contributors

#pragma once

#include "tools/capturetool.h"

#include <QList>
#include <QPointer>

struct LayerMetadata
{
    int groupId = -1;
    bool locked = false;
    bool hidden = false;
    int zOrder = 0;
};

class CaptureToolObjects : public QObject
{
public:
    explicit CaptureToolObjects(QObject* parent = nullptr);
    QList<QPointer<CaptureTool>> captureToolObjects();
    void append(const QPointer<CaptureTool>& captureTool);
    void insert(int index, const QPointer<CaptureTool>& captureTool);
    void removeAt(int index);
    void clear();
    int size();
    int find(const QPoint& pos, QSize captureSize);
    QPointer<CaptureTool> at(int index);
    CaptureToolObjects& operator=(const CaptureToolObjects& other);

    void moveLayer(int fromIndex, int toIndex);

    LayerMetadata& metadata(int index);
    const LayerMetadata& metadata(int index) const;
    void setMetadata(int index, const LayerMetadata& meta);

    int createGroup(const QList<int>& indices);
    void ungroup(int groupId);
    QList<int> groupIds() const;
    QList<int> layersInGroup(int groupId) const;
    int groupIdForLayer(int index) const;
    bool isLayerLocked(int index) const;
    bool isLayerHidden(int index) const;
    void setLayerLocked(int index, bool locked);
    void setLayerHidden(int index, bool hidden);

    void moveGroup(int groupId, const QPoint& offset);
    QRect groupBoundingRect(int groupId) const;

    QList<int> allLayersInGroups(const QList<int>& indices) const;
    bool isGroupLocked(int groupId) const;
    bool isGroupHidden(int groupId) const;

private:
    int findWithRadius(QPainter& painter,
                       QPixmap& pixmap,
                       const QPoint& pos,
                       int radius = 0);

    int getNextGroupId() const;

    QList<QPointer<CaptureTool>> m_captureToolObjects;
    QList<LayerMetadata> m_layerMetadata;
    QVector<QImage> m_imageCache;
};

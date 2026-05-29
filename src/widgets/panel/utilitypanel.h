// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#pragma once

#include "tools/capturetool.h"
#include "widgets/capture/layermodel.h"

#include <QPointer>
#include <QWidget>

class QVBoxLayout;
class QPropertyAnimation;
class QScrollArea;
class QPushButton;
class QListWidget;
class QPushButton;

class UtilityPanel : public QWidget
{
    Q_OBJECT
public:
    explicit UtilityPanel(LayerModel* layerModel, QWidget* parent = nullptr);

    [[nodiscard]] QWidget* toolWidget() const;
    void setToolWidget(QWidget* weight);
    void clearToolWidget();
    void pushWidget(QWidget* widget);
    void refreshLayers();
    void setActiveLayer(int index);
    int activeLayerIndex();
    bool isVisible() const;

signals:
    void layerChanged(int layer);
    void moveUpClicked(int currentRow);
    void moveDownClicked(int currentRow);
    void deleteLayerClicked(int index);

public slots:
    void toggle();
    void hide();
    void show();
    void slotButtonDelete(bool clicked);
    void onCurrentRowChanged(int currentRow);
    void onLayerAdded(int index);
    void onLayerRemoved(int index);
    void onLayerMoved(int fromIndex, int toIndex);
    void onSelectionChanged(int oldIndex, int newIndex);
    void onLayerStateChanged(int index);
    void onModelReset();

private slots:
    void slotUpClicked(bool clicked);
    void slotDownClicked(bool clicked);

private:
    void initInternalPanel();
    void updateButtonStates();

    LayerModel* m_layerModel;
    QPointer<QWidget> m_toolWidget;
    QScrollArea* m_internalPanel;
    QVBoxLayout* m_upLayout;
    QVBoxLayout* m_bottomLayout;
    QVBoxLayout* m_layout;
    QPropertyAnimation* m_showAnimation;
    QPropertyAnimation* m_hideAnimation;
    QVBoxLayout* m_layersLayout;
    QListWidget* m_captureTools;
    QPushButton* m_buttonDelete;
    QPushButton* m_buttonMoveUp;
    QPushButton* m_buttonMoveDown;
};

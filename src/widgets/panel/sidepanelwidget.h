// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#pragma once

#include "QtColorWidgets/color_wheel.hpp"
#include "tools/toolstate.h"
#include <QSpinBox>
#include <QWidget>

class QVBoxLayout;
class QPushButton;
class QLabel;
class QLineEdit;
class ColorGrabWidget;
class QColorPickingEventFilter;
class QSlider;
class QCheckBox;

constexpr int maxToolSize = 50;
constexpr int minSliderWidth = 100;

class SidePanelWidget : public QWidget
{
    Q_OBJECT

    friend class QColorPickingEventFilter;

public:
    explicit SidePanelWidget(QPixmap* p,
                             ToolState* toolState,
                             QWidget* parent = nullptr);

signals:
    void togglePanel();
    void showPanel();
    void hidePanel();
    void displayGridChanged(bool display);
    void gridSizeChanged(int size);

public slots:
    void startColorGrab();

private slots:
    void onColorGrabFinished();
    void onColorGrabAborted();
    void onTemporaryColorUpdated(const QColor& color);
    void onToolStateColorChanged(const QColor& color);
    void onToolStateToolSizeChanged(int size);
    void onColorWheelColorChanged(const QColor& color);
    void onToolSizeSpinValueChanged(int size);
    void onToolSizeSliderValueChanged(int size);
    void onColorHexEditingFinished();

private:
    void finalizeGrab();
    void updateColorNoWheel(const QColor& color);
    void updateToolSizeWidgets(int size);

    bool eventFilter(QObject* obj, QEvent* event) override;
    void hideEvent(QHideEvent* event) override;

    QVBoxLayout* m_layout;
    QPushButton* m_colorGrabButton;
    ColorGrabWidget* m_colorGrabber{};
    color_widgets::ColorWheel* m_colorWheel;
    QLabel* m_colorLabel;
    QLineEdit* m_colorHex;
    QPixmap* m_pixmap;
    QColor m_revertColor;
    QSpinBox* m_toolSizeSpin;
    QSlider* m_toolSizeSlider;
    QCheckBox* m_gridCheck{ nullptr };
    QSpinBox* m_gridSizeSpin{ nullptr };

    ToolState* m_toolState;
    bool m_updatingFromToolState;
};

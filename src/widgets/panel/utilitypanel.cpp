// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#include "utilitypanel.h"

#include <QHBoxLayout>
#include <QListWidget>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QScrollArea>
#include <QTimer>

UtilityPanel::UtilityPanel(LayerModel* layerModel, QWidget* parent)
  : QWidget(parent)
  , m_layerModel(layerModel)
  , m_internalPanel(nullptr)
  , m_upLayout(nullptr)
  , m_bottomLayout(nullptr)
  , m_layout(nullptr)
  , m_showAnimation(nullptr)
  , m_hideAnimation(nullptr)
  , m_layersLayout(nullptr)
  , m_captureTools(nullptr)
  , m_buttonDelete(nullptr)
  , m_buttonMoveUp(nullptr)
  , m_buttonMoveDown(nullptr)
{
    initInternalPanel();
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setCursor(Qt::ArrowCursor);

    m_showAnimation = new QPropertyAnimation(m_internalPanel, "geometry", this);
    m_showAnimation->setEasingCurve(QEasingCurve::InOutQuad);
    m_showAnimation->setDuration(300);

    m_hideAnimation = new QPropertyAnimation(m_internalPanel, "geometry", this);
    m_hideAnimation->setEasingCurve(QEasingCurve::InOutQuad);
    m_hideAnimation->setDuration(300);

    connect(m_hideAnimation,
            &QPropertyAnimation::finished,
            m_internalPanel,
            &QWidget::hide);

#if (defined(Q_OS_WIN) || defined(Q_OS_MACOS))
    move(0, 0);
#endif
    hide();

    if (m_layerModel) {
        connect(m_layerModel,
                &LayerModel::layerAdded,
                this,
                &UtilityPanel::onLayerAdded);
        connect(m_layerModel,
                &LayerModel::layerRemoved,
                this,
                &UtilityPanel::onLayerRemoved);
        connect(m_layerModel,
                &LayerModel::layerMoved,
                this,
                &UtilityPanel::onLayerMoved);
        connect(m_layerModel,
                &LayerModel::selectionChanged,
                this,
                &UtilityPanel::onSelectionChanged);
        connect(m_layerModel,
                &LayerModel::layerStateChanged,
                this,
                &UtilityPanel::onLayerStateChanged);
        connect(m_layerModel,
                &LayerModel::modelReset,
                this,
                &UtilityPanel::onModelReset);
    }

    refreshLayers();
}

QWidget* UtilityPanel::toolWidget() const
{
    return m_toolWidget;
}

void UtilityPanel::setToolWidget(QWidget* widget)
{
    if (m_toolWidget != nullptr) {
        m_toolWidget->hide();
        m_toolWidget->setParent(this);
        m_toolWidget->deleteLater();
    }
    if (widget != nullptr) {
        m_toolWidget = widget;
        m_toolWidget->setSizePolicy(QSizePolicy::Ignored,
                                    QSizePolicy::Preferred);
        m_upLayout->addWidget(widget);
    }
}

void UtilityPanel::clearToolWidget()
{
    if (m_toolWidget != nullptr) {
        m_toolWidget->deleteLater();
    }
}

void UtilityPanel::pushWidget(QWidget* widget)
{
    m_layout->insertWidget(m_layout->count() - 1, widget);
}

void UtilityPanel::show()
{
    if (!m_internalPanel->isHidden()) {
        return;
    }
    setAttribute(Qt::WA_TransparentForMouseEvents, false);
    m_showAnimation->setStartValue(QRect(-width(), 0, 0, height()));
    m_showAnimation->setEndValue(QRect(0, 0, width(), height()));
    m_internalPanel->show();
    m_showAnimation->start();
#if (defined(Q_OS_WIN) || defined(Q_OS_MACOS))
    move(0, 0);
#endif
    QWidget::show();
}

void UtilityPanel::hide()
{
    if (m_internalPanel->isHidden()) {
        return;
    }
    setAttribute(Qt::WA_TransparentForMouseEvents);
    m_hideAnimation->setStartValue(QRect(0, 0, width(), height()));
    m_hideAnimation->setEndValue(QRect(-width(), 0, 0, height()));
    m_hideAnimation->start();
    m_internalPanel->hide();
    QWidget::hide();
}

void UtilityPanel::toggle()
{
    if (m_internalPanel->isHidden()) {
        show();
    } else {
        hide();
    }
}

void UtilityPanel::initInternalPanel()
{
    m_internalPanel = new QScrollArea(this);
    m_internalPanel->setAttribute(Qt::WA_NoMousePropagation);
    auto* widget = new QWidget();
    m_internalPanel->setWidget(widget);
    m_internalPanel->setWidgetResizable(true);

    m_layout = new QVBoxLayout();
    m_upLayout = new QVBoxLayout();
    m_bottomLayout = new QVBoxLayout();
    m_layersLayout = new QVBoxLayout();
    m_layout->addLayout(m_upLayout);
    m_layout->addLayout(m_bottomLayout);
    m_bottomLayout->addLayout(m_layersLayout);
    widget->setLayout(m_layout);

    QColor bgColor = palette().window().color();
    bgColor.setAlphaF(0.0);
    m_internalPanel->setStyleSheet(
      QStringLiteral("QScrollArea {background-color: %1}").arg(bgColor.name()));
    m_internalPanel->hide();

    m_captureTools = new QListWidget(this);
    connect(m_captureTools,
            &QListWidget::currentRowChanged,
            this,
            &UtilityPanel::onCurrentRowChanged);

    auto* layersButtons = new QHBoxLayout();
    m_layersLayout->addLayout(layersButtons);

    m_layersLayout->addWidget(m_captureTools);

    bool isDark = ColorUtils::colorIsDark(bgColor);
    QString coloredIconPath =
      isDark ? PathInfo::whiteIconPath() : PathInfo::blackIconPath();

    m_buttonDelete = new QPushButton(this);
    m_buttonDelete->setIcon(QIcon(coloredIconPath + "delete.svg"));
    m_buttonDelete->setMinimumWidth(m_buttonDelete->height());
    m_buttonDelete->setDisabled(true);

    m_buttonMoveUp = new QPushButton(this);
    m_buttonMoveUp->setIcon(QIcon(coloredIconPath + "move_up.svg"));
    m_buttonMoveUp->setMinimumWidth(m_buttonMoveUp->height());
    m_buttonMoveUp->setDisabled(true);

    m_buttonMoveDown = new QPushButton(this);
    m_buttonMoveDown->setIcon(QIcon(coloredIconPath + "move_down.svg"));
    m_buttonMoveDown->setMinimumWidth(m_buttonMoveDown->height());
    m_buttonMoveDown->setDisabled(true);

    layersButtons->addWidget(m_buttonDelete);
    layersButtons->addWidget(m_buttonMoveUp);
    layersButtons->addWidget(m_buttonMoveDown);
    layersButtons->addStretch();

    connect(m_buttonDelete,
            &QPushButton::clicked,
            this,
            &UtilityPanel::slotButtonDelete);

    connect(m_buttonMoveUp,
            &QPushButton::clicked,
            this,
            &UtilityPanel::slotUpClicked);

    connect(m_buttonMoveDown,
            &QPushButton::clicked,
            this,
            &UtilityPanel::slotDownClicked);

    auto* closeButton = new QPushButton(this);
    closeButton->setText(tr("Close"));
    connect(closeButton, &QPushButton::clicked, this, &UtilityPanel::toggle);
    m_bottomLayout->addWidget(closeButton);
}

void UtilityPanel::refreshLayers()
{
    if (!m_layerModel) {
        return;
    }

    bool wasBlocked = m_captureTools->blockSignals(true);
    int currentSelection = m_captureTools->currentRow();
    m_captureTools->clear();
    m_captureTools->addItem(tr("<Empty>"));

    for (int i = 0; i < m_layerModel->count(); ++i) {
        CaptureTool* tool = m_layerModel->toolAt(i);
        if (tool) {
            auto* item = new QListWidgetItem(
              tool->icon(QColor(Qt::white), false), tool->info());
            if (m_layerModel->isHidden(i)) {
                item->setForeground(Qt::gray);
            }
            m_captureTools->addItem(item);
        }
    }

    if (m_layerModel->selectedIndex() >= 0) {
        m_captureTools->setCurrentRow(m_layerModel->selectedIndex() + 1);
    } else if (currentSelection >= 0 &&
               currentSelection < m_captureTools->count()) {
        m_captureTools->setCurrentRow(currentSelection);
    }

    m_captureTools->blockSignals(wasBlocked);
    updateButtonStates();
}

void UtilityPanel::setActiveLayer(int index)
{
    if (!m_layerModel) {
        return;
    }
    if (index >= 0) {
        m_layerModel->setSelected(index, true);
    } else {
        m_layerModel->clearSelection();
    }
}

int UtilityPanel::activeLayerIndex()
{
    if (!m_layerModel) {
        return -1;
    }
    return m_layerModel->selectedIndex();
}

void UtilityPanel::onCurrentRowChanged(int currentRow)
{
    int layerIndex = currentRow >= 0 ? currentRow - 1 : -1;
    if (m_layerModel) {
        if (layerIndex >= 0) {
            m_layerModel->setSelected(layerIndex, true);
        } else {
            m_layerModel->clearSelection();
        }
    }
    updateButtonStates();
    emit layerChanged(layerIndex);
}

void UtilityPanel::updateButtonStates()
{
    int currentRow = m_captureTools->currentRow();
    m_buttonDelete->setDisabled(currentRow <= 0);
    m_buttonMoveDown->setDisabled(currentRow == 0 ||
                                  currentRow + 1 == m_captureTools->count());
    m_buttonMoveUp->setDisabled(currentRow <= 1);
}

void UtilityPanel::slotUpClicked(bool clicked)
{
    Q_UNUSED(clicked);
    if (!m_layerModel) {
        return;
    }
    int toolRow = activeLayerIndex();
    if (toolRow >= 0) {
        emit moveUpClicked(toolRow);
    }
}

void UtilityPanel::slotDownClicked(bool clicked)
{
    Q_UNUSED(clicked);
    if (!m_layerModel) {
        return;
    }
    int toolRow = activeLayerIndex();
    if (toolRow >= 0) {
        emit moveDownClicked(toolRow);
    }
}

void UtilityPanel::slotButtonDelete(bool clicked)
{
    Q_UNUSED(clicked)
    int currentRow = m_captureTools->currentRow();
    if (currentRow > 0 && m_layerModel) {
        int layerIndex = currentRow - 1;
        emit deleteLayerClicked(layerIndex);
    }
}

void UtilityPanel::onLayerAdded(int index)
{
    refreshLayers();
}

void UtilityPanel::onLayerRemoved(int index)
{
    refreshLayers();
}

void UtilityPanel::onLayerMoved(int fromIndex, int toIndex)
{
    refreshLayers();
}

void UtilityPanel::onSelectionChanged(int oldIndex, int newIndex)
{
    bool wasBlocked = m_captureTools->blockSignals(true);
    m_captureTools->setCurrentRow(newIndex >= 0 ? newIndex + 1 : 0);
    m_captureTools->blockSignals(wasBlocked);
    updateButtonStates();
}

void UtilityPanel::onLayerStateChanged(int index)
{
    refreshLayers();
}

void UtilityPanel::onModelReset()
{
    refreshLayers();
}

bool UtilityPanel::isVisible() const
{
    return !m_internalPanel->isHidden();
}

// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#include "sidepanelwidget.h"
#include "utils/colorutils.h"
#include "utils/pathinfo.h"
#include "widgets/panel/colorgrabwidget.h"
#include "widgets/panel/utilitypanel.h"

#include <QApplication>
#include <QCheckBox>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QShortcut>
#include <QSlider>
#include <QVBoxLayout>
#if defined(Q_OS_MACOS)
#include <QScreen>
#endif

SidePanelWidget::SidePanelWidget(QPixmap* p,
                                 ToolState* toolState,
                                 QWidget* parent)
  : QWidget(parent)
  , m_layout(new QVBoxLayout(this))
  , m_pixmap(p)
  , m_toolState(toolState)
  , m_updatingFromToolState(false)
{

    if (parent != nullptr) {
        parent->installEventFilter(this);
    }

    auto* colorLayout = new QGridLayout();

    auto* toolSizeHBox = new QHBoxLayout();
    auto* activeToolSizeText = new QLabel(tr("Active tool size: "));

    m_toolSizeSpin = new QSpinBox(this);
    m_toolSizeSpin->setRange(1, maxToolSize);
    m_toolSizeSpin->setSingleStep(1);
    m_toolSizeSpin->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

    toolSizeHBox->addWidget(activeToolSizeText);
    toolSizeHBox->addWidget(m_toolSizeSpin);

    m_toolSizeSlider = new QSlider(Qt::Horizontal);
    m_toolSizeSlider->setRange(1, maxToolSize);
    m_toolSizeSlider->setMinimumWidth(minSliderWidth);

    colorLayout->addLayout(toolSizeHBox, 0, 0);
    colorLayout->addWidget(m_toolSizeSlider, 1, 0);

    auto* colorHBox = new QHBoxLayout();
    auto* colorText = new QLabel(tr("Active Color: "));

    m_colorLabel = new QLabel();
    m_colorLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    colorHBox->addWidget(colorText);
    colorHBox->addWidget(m_colorLabel);
    colorLayout->addLayout(colorHBox, 2, 0);

    m_layout->addLayout(colorLayout);

    m_colorWheel = new color_widgets::ColorWheel(this);
    m_colorHex = new QLineEdit(this);
    m_colorHex->setAlignment(Qt::AlignCenter);

    QColor background = this->palette().window().color();
    bool isDark = ColorUtils::colorIsDark(background);
    QString modifier =
      isDark ? PathInfo::whiteIconPath() : PathInfo::blackIconPath();
    QIcon grabIcon(modifier + "colorize.svg");
    m_colorGrabButton = new QPushButton(grabIcon, tr("Grab Color"));

    m_layout->addWidget(m_colorGrabButton);
    m_layout->addWidget(m_colorWheel);
    m_layout->addWidget(m_colorHex);

    QHBoxLayout* gridHBoxLayout = new QHBoxLayout();
    m_gridCheck = new QCheckBox(tr("Display grid"), this);
    m_gridSizeSpin = new QSpinBox(this);
    m_gridSizeSpin->setRange(5, 50);
    m_gridSizeSpin->setSingleStep(5);
    m_gridSizeSpin->setValue(10);
    m_gridSizeSpin->setDisabled(true);
    m_gridSizeSpin->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    gridHBoxLayout->addWidget(m_gridCheck);
    gridHBoxLayout->addWidget(m_gridSizeSpin);
    m_layout->addLayout(gridHBoxLayout);

    connect(m_toolSizeSpin,
            static_cast<void (QSpinBox::*)(int)>(&QSpinBox::valueChanged),
            this,
            &SidePanelWidget::onToolSizeSpinValueChanged);
    connect(m_toolSizeSlider,
            &QSlider::valueChanged,
            this,
            &SidePanelWidget::onToolSizeSliderValueChanged);
    connect(m_colorHex,
            &QLineEdit::editingFinished,
            this,
            &SidePanelWidget::onColorHexEditingFinished);
    connect(m_colorGrabButton,
            &QPushButton::pressed,
            this,
            &SidePanelWidget::startColorGrab);
    connect(m_colorWheel,
            &color_widgets::ColorWheel::colorSelected,
            this,
            &SidePanelWidget::onColorWheelColorChanged);
    connect(m_gridCheck, &QCheckBox::clicked, this, [=, this](bool b) {
        this->m_gridSizeSpin->setEnabled(b);
        emit this->displayGridChanged(b);
    });
    connect(m_gridSizeSpin,
            qOverload<int>(&QSpinBox::valueChanged),
            this,
            &SidePanelWidget::gridSizeChanged);

    connect(m_toolState,
            &ToolState::colorChanged,
            this,
            &SidePanelWidget::onToolStateColorChanged);
    connect(m_toolState,
            &ToolState::toolSizeChanged,
            this,
            &SidePanelWidget::onToolStateToolSizeChanged);

    onToolStateColorChanged(m_toolState->color());
    onToolStateToolSizeChanged(m_toolState->toolSize());
}

void SidePanelWidget::onToolStateColorChanged(const QColor& color)
{
    m_updatingFromToolState = true;
    updateColorNoWheel(color);
    m_colorWheel->setColor(color);
    m_updatingFromToolState = false;
}

void SidePanelWidget::onToolStateToolSizeChanged(int size)
{
    m_updatingFromToolState = true;
    updateToolSizeWidgets(size);
    m_updatingFromToolState = false;
}

void SidePanelWidget::onColorWheelColorChanged(const QColor& color)
{
    if (!m_updatingFromToolState) {
        m_toolState->setColor(color);
    }
}

void SidePanelWidget::onToolSizeSpinValueChanged(int size)
{
    if (!m_updatingFromToolState) {
        m_toolState->setToolSize(size);
    }
}

void SidePanelWidget::onToolSizeSliderValueChanged(int size)
{
    if (!m_updatingFromToolState) {
        m_toolState->setToolSize(size);
    }
}

void SidePanelWidget::onColorHexEditingFinished()
{
#if QT_VERSION < QT_VERSION_CHECK(6, 4, 0)
    if (!QColor::isValidColor(m_colorHex->text())) {
#else
    if (!QColor::isValidColorName(m_colorHex->text())) {
#endif
        m_colorHex->setText(m_toolState->color().name(QColor::HexRgb));
    } else if (!m_updatingFromToolState) {
        m_toolState->setColor(QColor(m_colorHex->text()));
    }
}

void SidePanelWidget::updateToolSizeWidgets(int size)
{
    int boundedSize = qBound(1, size, maxToolSize);
    m_toolSizeSlider->setValue(boundedSize);
    m_toolSizeSpin->setValue(boundedSize);
}

void SidePanelWidget::startColorGrab()
{
    m_revertColor = m_toolState->color();
    m_colorGrabber = new ColorGrabWidget(m_pixmap);
    connect(m_colorGrabber,
            &ColorGrabWidget::colorUpdated,
            this,
            &SidePanelWidget::onTemporaryColorUpdated);
    connect(m_colorGrabber,
            &ColorGrabWidget::colorGrabbed,
            this,
            &SidePanelWidget::onColorGrabFinished);
    connect(m_colorGrabber,
            &ColorGrabWidget::grabAborted,
            this,
            &SidePanelWidget::onColorGrabAborted);

    emit hidePanel();
    m_colorGrabber->startGrabbing();
}

void SidePanelWidget::onColorGrabFinished()
{
    finalizeGrab();
    m_toolState->setColor(m_colorGrabber->color());
}

void SidePanelWidget::onColorGrabAborted()
{
    finalizeGrab();
    m_toolState->setColor(m_revertColor);
}

void SidePanelWidget::onTemporaryColorUpdated(const QColor& color)
{
    updateColorNoWheel(color);
}

void SidePanelWidget::finalizeGrab()
{
    emit showPanel();
}

void SidePanelWidget::updateColorNoWheel(const QColor& c)
{
    m_colorLabel->setStyleSheet(
      QStringLiteral("QLabel { background-color : %1; }").arg(c.name()));
    m_colorHex->setText(c.name(QColor::HexRgb));
}

bool SidePanelWidget::eventFilter(QObject* obj, QEvent* event)
{
    if (event->type() == QEvent::ShortcutOverride) {
        auto* e = static_cast<QKeyEvent*>(event);
        if (e->key() == Qt::Key_Escape && m_colorHex->hasFocus()) {
            m_colorHex->clearFocus();
            e->accept();
            return true;
        }
    } else if (event->type() == QEvent::MouseButtonPress) {
        m_colorHex->clearFocus();
    }
    return QWidget::eventFilter(obj, event);
}

void SidePanelWidget::hideEvent(QHideEvent* event)
{
    QWidget::hideEvent(event);
    m_colorHex->clearFocus();
}

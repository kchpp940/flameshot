// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#include "sidepanelwidget.h"
#include "utils/colorutils.h"
#include "utils/pathinfo.h"
#include "widgets/panel/colorgrabwidget.h"
#include "widgets/panel/utilitypanel.h"

#include <QApplication>
#include <QCheckBox>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QShortcut>
#include <QSlider>
#include <QVBoxLayout>
#if defined(Q_OS_MACOS)
#include <QScreen>
#endif

SidePanelWidget::SidePanelWidget(QPixmap* p, QWidget* parent)
  : QWidget(parent)
  , m_layout(new QVBoxLayout(this))
  , m_pixmap(p)
{

    if (parent != nullptr) {
        parent->installEventFilter(this);
    }

    initPresetUI();

    auto* colorLayout = new QGridLayout();

    // Create Active Tool Size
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
    m_toolSizeSlider->setValue(m_toolSize);
    m_toolSizeSlider->setMinimumWidth(minSliderWidth);

    colorLayout->addLayout(toolSizeHBox, 0, 0);
    colorLayout->addWidget(m_toolSizeSlider, 1, 0);

    // Create Active Color
    auto* colorHBox = new QHBoxLayout();
    auto* colorText = new QLabel(tr("Active Color: "));

    m_colorLabel = new QLabel();
    m_colorLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    colorHBox->addWidget(colorText);
    colorHBox->addWidget(m_colorLabel);
    colorLayout->addLayout(colorHBox, 2, 0);

    m_layout->addLayout(colorLayout);

    m_colorWheel = new color_widgets::ColorWheel(this);
    m_colorWheel->setColor(m_color);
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

    // tool size sigslots
    connect(m_toolSizeSpin,
            static_cast<void (QSpinBox::*)(int)>(&QSpinBox::valueChanged),
            this,
            &SidePanelWidget::toolSizeChanged);
    connect(m_toolSizeSlider,
            &QSlider::valueChanged,
            this,
            &SidePanelWidget::toolSizeChanged);
    connect(this,
            &SidePanelWidget::toolSizeChanged,
            this,
            &SidePanelWidget::onToolSizeChanged);
    // color hex editor sigslots
    connect(m_colorHex, &QLineEdit::editingFinished, this, [=, this]() {
#if QT_VERSION < QT_VERSION_CHECK(6, 4, 0)
        if (!QColor::isValidColor(m_colorHex->text())) {
#else
        if (!QColor::isValidColorName(m_colorHex->text())) {
#endif
            m_colorHex->setText(m_color.name(QColor::HexRgb));
        } else {
            emit colorChanged(m_colorHex->text());
        }
    });
    // color grab button sigslots
    connect(m_colorGrabButton,
            &QPushButton::pressed,
            this,
            &SidePanelWidget::startColorGrab);
    // color wheel sigslots
    //   re-emit ColorWheel::colorSelected as SidePanelWidget::colorChanged
    connect(m_colorWheel,
            &color_widgets::ColorWheel::colorSelected,
            this,
            &SidePanelWidget::colorChanged);
    // Grid feature
    connect(m_gridCheck, &QCheckBox::clicked, this, [=, this](bool b) {
        this->m_gridSizeSpin->setEnabled(b);
        emit this->displayGridChanged(b);
    });
    connect(m_gridSizeSpin,
            qOverload<int>(&QSpinBox::valueChanged),
            this,
            &SidePanelWidget::gridSizeChanged);
}

void SidePanelWidget::onColorChanged(const QColor& color)
{
    m_color = color;
    updateColorNoWheel(color);
    m_colorWheel->setColor(color);
}

void SidePanelWidget::onToolSizeChanged(int t)
{
    m_toolSize = qBound(0, t, maxToolSize);
    m_toolSizeSlider->setValue(m_toolSize);
    m_toolSizeSpin->setValue(m_toolSize);
}

void SidePanelWidget::startColorGrab()
{
    m_revertColor = m_color;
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
    m_color = m_colorGrabber->color();
    emit colorChanged(m_color);
}

void SidePanelWidget::onColorGrabAborted()
{
    finalizeGrab();
    // Restore color that was selected before we started grabbing
    onColorChanged(m_revertColor);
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
        // Override Escape shortcut from CaptureWidget
        auto* e = static_cast<QKeyEvent*>(event);
        if (e->key() == Qt::Key_Escape && m_colorHex->hasFocus()) {
            m_colorHex->clearFocus();
            e->accept();
            return true;
        }
    } else if (event->type() == QEvent::MouseButtonPress) {
        // Clicks outside of the Color Hex editor
        m_colorHex->clearFocus();
    }
    return QWidget::eventFilter(obj, event);
}

void SidePanelWidget::hideEvent(QHideEvent* event)
{
    QWidget::hideEvent(event);
    m_colorHex->clearFocus();
}

void SidePanelWidget::initPresetUI()
{
    auto* presetLabel = new QLabel(tr("Tool Presets: "), this);
    m_layout->addWidget(presetLabel);

    auto* presetHBox = new QHBoxLayout();

    m_presetCombo = new QComboBox(this);
    m_presetCombo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    m_savePresetButton = new QPushButton(tr("Save"), this);
    m_savePresetButton->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

    m_deletePresetButton = new QPushButton(tr("Delete"), this);
    m_deletePresetButton->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

    presetHBox->addWidget(m_presetCombo);
    presetHBox->addWidget(m_savePresetButton);
    presetHBox->addWidget(m_deletePresetButton);

    m_layout->addLayout(presetHBox);

    m_presetCombo->addItem(tr("Select Preset..."));

    connect(m_presetCombo,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this,
            &SidePanelWidget::onPresetComboChanged);
    connect(m_savePresetButton,
            &QPushButton::clicked,
            this,
            &SidePanelWidget::onSavePresetClicked);
    connect(m_deletePresetButton,
            &QPushButton::clicked,
            this,
            &SidePanelWidget::onDeletePresetClicked);
}

void SidePanelWidget::setPresetNames(const QStringList& names)
{
    m_presetCombo->blockSignals(true);
    QString current = m_presetCombo->currentText();
    m_presetCombo->clear();
    m_presetCombo->addItem(tr("Select Preset..."));

    for (const QString& name : names) {
        m_presetCombo->addItem(name);
    }

    if (!current.isEmpty() && names.contains(current)) {
        m_presetCombo->setCurrentText(current);
    } else {
        m_presetCombo->setCurrentIndex(0);
    }
    m_presetCombo->blockSignals(false);
}

void SidePanelWidget::onPresetComboChanged(int index)
{
    if (index <= 0) {
        return;
    }
    QString name = m_presetCombo->itemText(index);
    emit presetSelected(name);
}

void SidePanelWidget::onSavePresetClicked()
{
    bool ok;
    QString name = QInputDialog::getText(this,
                                         tr("Save Preset"),
                                         tr("Enter preset name:"),
                                         QLineEdit::Normal,
                                         QString(),
                                         &ok);

    if (!ok || name.isEmpty()) {
        return;
    }

    bool exists = false;
    for (int i = 1; i < m_presetCombo->count(); ++i) {
        if (m_presetCombo->itemText(i) == name) {
            exists = true;
            break;
        }
    }
    if (exists) {
        QMessageBox::StandardButton reply = QMessageBox::question(
          this,
          tr("Overwrite Preset"),
          tr("A preset named \"%1\" already exists. Overwrite?").arg(name),
          QMessageBox::Yes | QMessageBox::No);

        if (reply != QMessageBox::Yes) {
            return;
        }
    }

    emit savePresetRequested(name);
}

void SidePanelWidget::onDeletePresetClicked()
{
    QString current = m_presetCombo->currentText();
    if (current.isEmpty() || current == tr("Select Preset...")) {
        QMessageBox::information(this,
                                 tr("Delete Preset"),
                                 tr("Please select a preset to delete."));
        return;
    }

    QMessageBox::StandardButton reply = QMessageBox::question(
      this,
      tr("Delete Preset"),
      tr("Are you sure you want to delete preset \"%1\"?").arg(current),
      QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        emit deletePresetRequested(current);
    }
}

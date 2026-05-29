// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#include "toolstate.h"
#include "utils/confighandler.h"

ToolState::ToolState(QObject* parent)
  : QObject(parent)
  , m_toolSize(5)
  , m_pixelateLevel(5)
  , m_activeToolType(CaptureTool::NONE)
{
    resetToDefault();
}

void ToolState::resetToDefault()
{
    ConfigHandler config;
    m_color = config.drawColor();
    m_toolSize = config.drawThickness();
    QString fontFamily = config.fontFamily();
    if (!fontFamily.isEmpty()) {
        m_font.setFamily(fontFamily);
    }
}

void ToolState::setColor(const QColor& color)
{
    if (m_color != color) {
        m_color = color;
        emit colorChanged(color);
    }
}

void ToolState::setToolSize(int size)
{
    if (m_toolSize != size) {
        m_toolSize = size;
        emit toolSizeChanged(size);
    }
}

void ToolState::setFont(const QFont& font)
{
    if (m_font != font) {
        m_font = font;
        emit fontChanged(font);
    }
}

void ToolState::setPixelateLevel(int level)
{
    if (m_pixelateLevel != level) {
        m_pixelateLevel = level;
        emit pixelateLevelChanged(level);
    }
}

void ToolState::setActiveToolType(CaptureTool::Type type)
{
    if (m_activeToolType != type) {
        CaptureTool::Type prevType = m_activeToolType;
        m_activeToolType = type;
        emit activeToolTypeChanged(type);

        if (prevType != CaptureTool::NONE && type != CaptureTool::NONE) {
            ConfigHandler().setToolSize(prevType, m_toolSize);
        }

        loadToolTemplate(type);
    }
}

void ToolState::loadToolTemplate(CaptureTool::Type type)
{
    if (type == CaptureTool::NONE) {
        return;
    }

    ConfigHandler config;
    int newToolSize = config.toolSize(type);
    setToolSize(newToolSize);

    if (type == CaptureTool::TYPE_TEXT) {
        QString fontFamily = config.fontFamily();
        if (!fontFamily.isEmpty() && m_font.family() != fontFamily) {
            QFont f = m_font;
            f.setFamily(fontFamily);
            setFont(f);
        }
    }

    if (type == CaptureTool::TYPE_PIXELATE) {
        setPixelateLevel(config.drawPixelateSize());
    }
}

void ToolState::saveCurrentToolSize()
{
    if (m_activeToolType != CaptureTool::NONE) {
        ConfigHandler().setToolSize(m_activeToolType, m_toolSize);
    }
}

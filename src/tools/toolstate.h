// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#pragma once

#include "capturetool.h"

#include <QColor>
#include <QFont>
#include <QObject>

class ToolState : public QObject
{
    Q_OBJECT

public:
    explicit ToolState(QObject* parent = nullptr);

    void resetToDefault();

    QColor color() const { return m_color; }
    int toolSize() const { return m_toolSize; }
    const QFont& font() const { return m_font; }
    int pixelateLevel() const { return m_pixelateLevel; }
    CaptureTool::Type activeToolType() const { return m_activeToolType; }

    void setColor(const QColor& color);
    void setToolSize(int size);
    void setFont(const QFont& font);
    void setPixelateLevel(int level);
    void setActiveToolType(CaptureTool::Type type);

    void loadToolTemplate(CaptureTool::Type type);
    void saveCurrentToolSize();

signals:
    void colorChanged(const QColor& color);
    void toolSizeChanged(int size);
    void fontChanged(const QFont& font);
    void pixelateLevelChanged(int level);
    void activeToolTypeChanged(CaptureTool::Type type);

private:
    QColor m_color;
    int m_toolSize;
    QFont m_font;
    int m_pixelateLevel;
    CaptureTool::Type m_activeToolType;
};

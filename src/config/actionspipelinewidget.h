// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 Flameshot Contributors

#pragma once

#include "core/actionpipeline.h"

#include <QWidget>
#include <QVector>

class QVBoxLayout;
class QListWidget;
class QListWidgetItem;
class QPushButton;
class QCheckBox;
class QLabel;
class QComboBox;

class ActionItemWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ActionItemWidget(const Action& action, QWidget* parent = nullptr);

    Action action() const;
    void setAction(const Action& action);

    bool isEnabled() const;
    void setEnabled(bool enabled);

    Action::StopCondition stopCondition() const;
    FailurePolicy failurePolicy() const;

signals:
    void changed();

private:
    Action m_action;
    QCheckBox* m_checkbox;
    QLabel* m_nameLabel;
    QLabel* m_descriptionLabel;
    QPushButton* m_upButton;
    QPushButton* m_downButton;
    QComboBox* m_stopCombo;
    QComboBox* m_failureCombo;
    QLabel* m_requiresLabel;
};

class ActionsPipelineWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ActionsPipelineWidget(QWidget* parent = nullptr);

    void loadActions();
    void saveActions();

public slots:
    void resetToDefaults();

private:
    void initUI();
    void updateList();
    void moveAction(int index, int direction);

    QVBoxLayout* m_layout;
    QListWidget* m_listWidget;
    QPushButton* m_resetButton;
    ActionPlan m_plan;
};

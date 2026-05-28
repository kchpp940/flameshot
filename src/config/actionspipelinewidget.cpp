// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 Flameshot Contributors

#include "actionspipelinewidget.h"
#include "utils/confighandler.h"

#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPushButton>
#include <QVBoxLayout>
#include <QGroupBox>

ActionItemWidget::ActionItemWidget(const Action& action, QWidget* parent)
  : QWidget(parent)
  , m_action(action)
{
    QHBoxLayout* mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(8, 4, 8, 4);
    mainLayout->setSpacing(8);

    m_checkbox = new QCheckBox(this);
    m_checkbox->setChecked(action.enabled());
    connect(m_checkbox, &QCheckBox::toggled, this, &ActionItemWidget::changed);
    mainLayout->addWidget(m_checkbox);

    QVBoxLayout* textLayout = new QVBoxLayout();
    textLayout->setSpacing(1);

    m_nameLabel = new QLabel(action.displayName(), this);
    QFont font = m_nameLabel->font();
    font.setBold(true);
    m_nameLabel->setFont(font);
    textLayout->addWidget(m_nameLabel);

    m_descriptionLabel = new QLabel(action.description(), this);
    m_descriptionLabel->setWordWrap(true);
    m_descriptionLabel->setStyleSheet("color: palette(shadow); font-size: small;");
    textLayout->addWidget(m_descriptionLabel);

    QStringList reqNames;
    if (action.requirements() & ContextRequirement::SavedPath) {
        reqNames << Action::requirementDisplayName(ContextRequirement::SavedPath);
    }
    if (action.requirements() & ContextRequirement::UploadUrl) {
        reqNames << Action::requirementDisplayName(ContextRequirement::UploadUrl);
    }
    m_requiresLabel = new QLabel(this);
    if (!reqNames.isEmpty()) {
        m_requiresLabel->setText(tr("Requires: %1").arg(reqNames.join(", ")));
        m_requiresLabel->setStyleSheet("color: palette(mid); font-size: small;");
    }
    textLayout->addWidget(m_requiresLabel);

    mainLayout->addLayout(textLayout, 1);

    QVBoxLayout* comboLayout = new QVBoxLayout();
    comboLayout->setSpacing(2);

    QLabel* stopLabel = new QLabel(tr("Stop after:"), this);
    stopLabel->setStyleSheet("font-size: small;");
    comboLayout->addWidget(stopLabel);

    m_stopCombo = new QComboBox(this);
    m_stopCombo->addItem(tr("Never"), static_cast<int>(Action::StopCondition::Never));
    m_stopCombo->addItem(tr("On success"), static_cast<int>(Action::StopCondition::OnSuccess));
    m_stopCombo->addItem(tr("On failure"), static_cast<int>(Action::StopCondition::OnFailure));
    m_stopCombo->addItem(tr("Always"), static_cast<int>(Action::StopCondition::Always));
    m_stopCombo->setCurrentIndex(m_stopCombo->findData(static_cast<int>(action.stopAfter())));
    connect(m_stopCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &ActionItemWidget::changed);
    comboLayout->addWidget(m_stopCombo);

    QLabel* failLabel = new QLabel(tr("On failure:"), this);
    failLabel->setStyleSheet("font-size: small;");
    comboLayout->addWidget(failLabel);

    m_failureCombo = new QComboBox(this);
    m_failureCombo->addItem(Action::failurePolicyDisplayName(FailurePolicy::Continue),
                            static_cast<int>(FailurePolicy::Continue));
    m_failureCombo->addItem(Action::failurePolicyDisplayName(FailurePolicy::StopPipeline),
                            static_cast<int>(FailurePolicy::StopPipeline));
    m_failureCombo->addItem(Action::failurePolicyDisplayName(FailurePolicy::SkipDependents),
                            static_cast<int>(FailurePolicy::SkipDependents));
    m_failureCombo->setCurrentIndex(
        m_failureCombo->findData(static_cast<int>(action.failurePolicy())));
    connect(m_failureCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &ActionItemWidget::changed);
    comboLayout->addWidget(m_failureCombo);

    mainLayout->addLayout(comboLayout);

    QVBoxLayout* arrowLayout = new QVBoxLayout();
    arrowLayout->setSpacing(2);

    m_upButton = new QPushButton("↑", this);
    m_upButton->setFixedSize(24, 24);
    m_upButton->setToolTip(tr("Move up"));
    connect(m_upButton, &QPushButton::clicked, this, &ActionItemWidget::changed);
    arrowLayout->addWidget(m_upButton);

    m_downButton = new QPushButton("↓", this);
    m_downButton->setFixedSize(24, 24);
    m_downButton->setToolTip(tr("Move down"));
    connect(m_downButton, &QPushButton::clicked, this, &ActionItemWidget::changed);
    arrowLayout->addWidget(m_downButton);

    mainLayout->addLayout(arrowLayout);
}

Action ActionItemWidget::action() const
{
    Action a = m_action;
    a.setEnabled(m_checkbox->isChecked());
    a.setStopAfter(stopCondition());
    a.setFailurePolicy(failurePolicy());
    return a;
}

void ActionItemWidget::setAction(const Action& action)
{
    m_action = action;
    m_checkbox->setChecked(action.enabled());
    m_nameLabel->setText(action.displayName());
    m_descriptionLabel->setText(action.description());
    m_stopCombo->setCurrentIndex(m_stopCombo->findData(static_cast<int>(action.stopAfter())));
    m_failureCombo->setCurrentIndex(
        m_failureCombo->findData(static_cast<int>(action.failurePolicy())));

    QStringList reqNames;
    if (action.requirements() & ContextRequirement::SavedPath) {
        reqNames << Action::requirementDisplayName(ContextRequirement::SavedPath);
    }
    if (action.requirements() & ContextRequirement::UploadUrl) {
        reqNames << Action::requirementDisplayName(ContextRequirement::UploadUrl);
    }
    if (!reqNames.isEmpty()) {
        m_requiresLabel->setText(tr("Requires: %1").arg(reqNames.join(", ")));
        m_requiresLabel->show();
    } else {
        m_requiresLabel->hide();
    }
}

bool ActionItemWidget::isEnabled() const
{
    return m_checkbox->isChecked();
}

void ActionItemWidget::setEnabled(bool enabled)
{
    m_checkbox->setChecked(enabled);
}

Action::StopCondition ActionItemWidget::stopCondition() const
{
    return static_cast<Action::StopCondition>(m_stopCombo->currentData().toInt());
}

FailurePolicy ActionItemWidget::failurePolicy() const
{
    return static_cast<FailurePolicy>(m_failureCombo->currentData().toInt());
}

ActionsPipelineWidget::ActionsPipelineWidget(QWidget* parent)
  : QWidget(parent)
{
    initUI();
    loadActions();
}

void ActionsPipelineWidget::initUI()
{
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(10);

    QLabel* titleLabel = new QLabel(tr("Post-capture Actions Pipeline"), this);
    QFont titleFont = titleLabel->font();
    titleFont.setBold(true);
    titleFont.setPointSize(titleFont.pointSize() + 2);
    titleLabel->setFont(titleFont);
    m_layout->addWidget(titleLabel);

    QLabel* descriptionLabel = new QLabel(
        tr("Configure the order, enable/disable, and failure policies for actions executed "
           "after capturing a screenshot. \"On failure\" controls what happens when an action "
           "fails: Continue runs the next action, Stop pipeline halts everything, "
           "Skip dependents marks this action's output as unavailable so later actions "
           "that depend on it are automatically skipped."),
        this);
    descriptionLabel->setWordWrap(true);
    descriptionLabel->setStyleSheet("color: palette(shadow);");
    m_layout->addWidget(descriptionLabel);

    QGroupBox* listGroup = new QGroupBox(tr("Action Order"), this);
    QVBoxLayout* groupLayout = new QVBoxLayout(listGroup);

    m_listWidget = new QListWidget(this);
    m_listWidget->setAlternatingRowColors(true);
    m_listWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    groupLayout->addWidget(m_listWidget);

    m_layout->addWidget(listGroup);

    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();

    m_resetButton = new QPushButton(tr("Reset to Defaults"), this);
    connect(m_resetButton, &QPushButton::clicked, this, &ActionsPipelineWidget::resetToDefaults);
    buttonLayout->addWidget(m_resetButton);

    m_layout->addLayout(buttonLayout);
}

void ActionsPipelineWidget::loadActions()
{
    m_plan = ActionPlan::fromConfig();
    updateList();
}

void ActionsPipelineWidget::saveActions()
{
    QVector<Action> actions;
    for (int i = 0; i < m_listWidget->count(); ++i) {
        QListWidgetItem* item = m_listWidget->item(i);
        auto* actionWidget = qobject_cast<ActionItemWidget*>(m_listWidget->itemWidget(item));
        if (actionWidget) {
            actions.append(actionWidget->action());
        }
    }
    m_plan.setActions(actions);
    ActionExecutor::savePlanToConfig(m_plan);
}

void ActionsPipelineWidget::resetToDefaults()
{
    m_plan = ActionPlan::fromDefault();
    saveActions();
    updateList();
}

void ActionsPipelineWidget::updateList()
{
    m_listWidget->clear();

    for (int i = 0; i < m_plan.count(); ++i) {
        const Action& action = m_plan[i];
        auto* item = new QListWidgetItem(m_listWidget);
        auto* actionWidget = new ActionItemWidget(action, m_listWidget);

        actionWidget->setEnabled(action.enabled());

        if (i == 0) {
            actionWidget->findChild<QPushButton*>()->setEnabled(false);
        }
        if (i == m_plan.count() - 1) {
            QList<QPushButton*> buttons = actionWidget->findChildren<QPushButton*>();
            if (buttons.size() >= 2) {
                buttons[1]->setEnabled(false);
            }
        }

        const int row = i;
        connect(actionWidget, &ActionItemWidget::changed, this, [this]() {
            saveActions();
        });

        item->setSizeHint(actionWidget->sizeHint());
        m_listWidget->setItemWidget(item, actionWidget);
    }
}

void ActionsPipelineWidget::moveAction(int index, int direction)
{
    int newIndex = index + direction;
    if (newIndex < 0 || newIndex >= m_plan.count()) {
        return;
    }

    QVector<Action> actions = m_plan.actions();
    actions.swapItemsAt(index, newIndex);
    m_plan.setActions(actions);
    saveActions();
    updateList();
    m_listWidget->setCurrentRow(newIndex);
}

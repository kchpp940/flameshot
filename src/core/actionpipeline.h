// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 Flameshot Contributors

#pragma once

#include <QObject>
#include <QPixmap>
#include <QString>
#include <QVector>
#include <QVariant>
#include <QUrl>
#include <QRect>
#include <QSet>

class CaptureRequest;

enum class CaptureAction
{
    NONE = 0,
    SAVE_TO_FILE = 1,
    COPY_TO_CLIPBOARD = 2,
    UPLOAD_IMAGE = 4,
    OPEN_EXTERNAL_APP = 8,
    SHOW_NOTIFICATION = 16,
    PIN_TO_SCREEN = 32,
    PRINT_RAW = 64,
    PRINT_GEOMETRY = 128,
};

Q_DECLARE_FLAGS(CaptureActions, CaptureAction)
Q_DECLARE_OPERATORS_FOR_FLAGS(CaptureActions)
Q_DECLARE_METATYPE(CaptureAction)

enum class ContextData
{
    SavedPath  = 1,
    UploadUrl  = 2,
};

Q_DECLARE_FLAGS(ContextDataSet, ContextData)
Q_DECLARE_OPERATORS_FOR_FLAGS(ContextDataSet)

enum class FailurePolicy
{
    Continue,
    StopPipeline,
    SkipDependents,
};

enum class ContextRequirement
{
    None       = 0,
    SavedPath  = 1,
    UploadUrl  = 2,
};

Q_DECLARE_FLAGS(ContextRequirements, ContextRequirement)
Q_DECLARE_OPERATORS_FOR_FLAGS(ContextRequirements)

class ActionContext
{
public:
    ActionContext();

    const QPixmap& pixmap() const { return m_pixmap; }
    const QRect& selection() const { return m_selection; }
    const QString& requestedSavePath() const { return m_requestedSavePath; }
    const QString& savedPath() const { return m_savedPath; }
    const QUrl& uploadUrl() const { return m_uploadUrl; }
    const QString& lastError() const { return m_lastError; }
    const QVector<QString>& errors() const { return m_errors; }

    void setPixmap(const QPixmap& pixmap) { m_pixmap = pixmap; }
    void setSelection(const QRect& selection) { m_selection = selection; }
    void setRequestedSavePath(const QString& path) { m_requestedSavePath = path; }
    void setSavedPath(const QString& path) { m_savedPath = path; m_unavailable.remove(ContextData::SavedPath); }
    void setUploadUrl(const QUrl& url) { m_uploadUrl = url; m_unavailable.remove(ContextData::UploadUrl); }
    void setLastError(const QString& error) { m_lastError = error; m_errors.append(error); }

    void markUnavailable(ContextData data) { m_unavailable.insert(data); }
    bool isAvailable(ContextData data) const { return !m_unavailable.contains(data); }
    bool hasSavedPath() const { return !m_savedPath.isEmpty() && isAvailable(ContextData::SavedPath); }
    bool hasUploadUrl() const { return m_uploadUrl.isValid() && !m_uploadUrl.isEmpty() && isAvailable(ContextData::UploadUrl); }
    bool hasError() const { return !m_lastError.isEmpty(); }

    QString resolveSavePath() const;
    QString resolveNotificationPath() const;

    void clearResults();

private:
    QPixmap m_pixmap;
    QRect m_selection;
    QString m_requestedSavePath;
    QString m_savedPath;
    QUrl m_uploadUrl;
    QString m_lastError;
    QVector<QString> m_errors;
    QSet<ContextData> m_unavailable;
};

class ActionResult
{
public:
    enum class Status
    {
        Pending,
        Success,
        Failed,
        Skipped,
        SkippedDependency,
        AsyncPending
    };

    ActionResult(Status status = Status::Pending,
                 const QString& message = QString(),
                 const QVariant& data = QVariant());

    Status status() const { return m_status; }
    const QString& message() const { return m_message; }
    const QVariant& data() const { return m_data; }

    void setStatus(Status status) { m_status = status; }
    void setMessage(const QString& message) { m_message = message; }
    void setData(const QVariant& data) { m_data = data; }

    bool isSuccess() const { return m_status == Status::Success; }
    bool isFailed() const { return m_status == Status::Failed; }
    bool isAsync() const { return m_status == Status::AsyncPending; }
    bool isSkipped() const { return m_status == Status::Skipped || m_status == Status::SkippedDependency; }

private:
    Status m_status;
    QString m_message;
    QVariant m_data;
};

class Action
{
public:
    enum class StopCondition
    {
        Never,
        OnSuccess,
        OnFailure,
        Always
    };

    Action(CaptureAction type = CaptureAction::NONE,
           bool enabled = true,
           StopCondition stopAfter = StopCondition::Never,
           FailurePolicy failurePolicy = FailurePolicy::Continue,
           ContextRequirements requirements = ContextRequirements(),
           const QVariant& data = QVariant());

    CaptureAction type() const { return m_type; }
    bool enabled() const { return m_enabled; }
    StopCondition stopAfter() const { return m_stopAfter; }
    FailurePolicy failurePolicy() const { return m_failurePolicy; }
    ContextRequirements requirements() const { return m_requirements; }
    const QVariant& data() const { return m_data; }
    const ActionResult& result() const { return m_result; }

    void setEnabled(bool enabled) { m_enabled = enabled; }
    void setStopAfter(StopCondition condition) { m_stopAfter = condition; }
    void setFailurePolicy(FailurePolicy policy) { m_failurePolicy = policy; }
    void setRequirements(ContextRequirements reqs) { m_requirements = reqs; }
    void setData(const QVariant& data) { m_data = data; }
    void setResult(const ActionResult& result) { m_result = result; }

    QString name() const;
    QString displayName() const;
    QString description() const;
    bool isAsync() const;

    static Action createDefault(CaptureAction type, bool enabled = true);

    static FailurePolicy defaultFailurePolicy(CaptureAction type);
    static ContextRequirements defaultRequirements(CaptureAction type);
    static StopCondition defaultStopCondition(CaptureAction type);
    static QString failurePolicyName(FailurePolicy policy);
    static FailurePolicy failurePolicyFromName(const QString& name);
    static QString failurePolicyDisplayName(FailurePolicy policy);
    static QString requirementDisplayName(ContextRequirement req);

    bool operator==(const Action& other) const;

private:
    CaptureAction m_type;
    bool m_enabled;
    StopCondition m_stopAfter;
    FailurePolicy m_failurePolicy;
    ContextRequirements m_requirements;
    QVariant m_data;
    ActionResult m_result;
};

class ActionPlan
{
public:
    ActionPlan();

    static ActionPlan fromCaptureRequest(const CaptureRequest& req);
    static ActionPlan fromConfig();
    static ActionPlan fromDefault();

    void addAction(const Action& action);
    void insertAction(int index, const Action& action);
    void removeAction(int index);
    void removeAction(CaptureAction type);
    void clear();

    int count() const { return m_actions.size(); }
    const Action& at(int index) const { return m_actions.at(index); }
    Action& operator[](int index) { return m_actions[index]; }
    const QVector<Action>& actions() const { return m_actions; }
    void setActions(const QVector<Action>& actions) { m_actions = actions; }

    bool hasAction(CaptureAction type) const;
    Action* findAction(CaptureAction type);
    const Action* findAction(CaptureAction type) const;

    void resetResults();

    QString toString() const;
    static ActionPlan fromString(const QString& str);

private:
    QVector<Action> m_actions;
};

class ActionExecutor : public QObject
{
    Q_OBJECT
public:
    explicit ActionExecutor(QObject* parent = nullptr);

    void setPlan(const ActionPlan& plan);
    const ActionPlan& plan() const { return m_plan; }

    void setContext(const ActionContext& context) { m_context = context; }
    const ActionContext& context() const { return m_context; }
    ActionContext& mutableContext() { return m_context; }

    void execute();
    void executeNext();
    void cancel();

    static void savePlanToConfig(const ActionPlan& plan);
    static ActionPlan loadPlanFromConfig();

signals:
    void actionStarted(CaptureAction action, int index);
    void actionFinished(CaptureAction action, int index, const ActionResult& result);
    void planFinished(const ActionPlan& plan, const ActionContext& context);
    void planCancelled();
    void captureTaken(const QPixmap& pixmap);

private slots:
    void onUploadFinished(const QUrl& url);
    void onUploadFailed(const QString& error);

private:
    ActionResult executeSaveToFile(ActionContext& ctx);
    ActionResult executeCopyToClipboard(const ActionContext& ctx);
    ActionResult executeUploadImage(ActionContext& ctx);
    ActionResult executeOpenExternalApp(const ActionContext& ctx);
    ActionResult executeShowNotification(const ActionContext& ctx);
    ActionResult executePinToScreen(const ActionContext& ctx);
    ActionResult executePrintRaw(const ActionContext& ctx);
    ActionResult executePrintGeometry(const ActionContext& ctx);

    bool shouldStopAfter(const Action& action) const;
    bool checkRequirements(const Action& action) const;
    void applyFailurePolicy(const Action& action);
    void finishPlan();

    ActionContext m_context;
    ActionPlan m_plan;
    int m_currentIndex;
    bool m_cancelled;
};

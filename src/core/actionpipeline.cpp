// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 Flameshot Contributors

#include "actionpipeline.h"
#include "core/capturerequest.h"
#include "core/flameshotdaemon.h"
#include "utils/abstractlogger.h"
#include "utils/confighandler.h"
#include "utils/screenshotsaver.h"
#include "utils/systemnotification.h"

#ifdef ENABLE_IMGUR
#include "tools/imgupload/imguploadermanager.h"
#include "tools/imgupload/storages/imguploaderbase.h"
#include "widgets/imguploaddialog.h"
#endif

#include <QBuffer>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QTextStream>
#include <QMetaObject>
#include <QPointer>
#include <QTemporaryFile>

// ============== ActionContext ==============

ActionContext::ActionContext()
{}

QString ActionContext::resolveSavePath() const
{
    if (!m_requestedSavePath.isEmpty()) {
        return m_requestedSavePath;
    }
    if (!m_savedPath.isEmpty() && isAvailable(ContextData::SavedPath)) {
        return m_savedPath;
    }
    return QString();
}

QString ActionContext::resolveNotificationPath() const
{
    if (!m_savedPath.isEmpty() && isAvailable(ContextData::SavedPath)) {
        return m_savedPath;
    }
    if (m_uploadUrl.isValid() && !m_uploadUrl.isEmpty() && isAvailable(ContextData::UploadUrl)) {
        return m_uploadUrl.toString();
    }
    return QString();
}

void ActionContext::clearResults()
{
    m_savedPath.clear();
    m_uploadUrl.clear();
    m_lastError.clear();
    m_errors.clear();
    m_unavailable.clear();
}

// ============== ActionResult ==============

ActionResult::ActionResult(Status status, const QString& message, const QVariant& data)
  : m_status(status)
  , m_message(message)
  , m_data(data)
{}

// ============== Action ==============

Action::Action(CaptureAction type, bool enabled, StopCondition stopAfter,
               FailurePolicy failurePolicy, ContextRequirements requirements,
               const QVariant& data)
  : m_type(type)
  , m_enabled(enabled)
  , m_stopAfter(stopAfter)
  , m_failurePolicy(failurePolicy)
  , m_requirements(requirements)
  , m_data(data)
{}

QString Action::name() const
{
    switch (m_type) {
        case CaptureAction::SAVE_TO_FILE:      return "save_to_file";
        case CaptureAction::COPY_TO_CLIPBOARD: return "copy_to_clipboard";
        case CaptureAction::UPLOAD_IMAGE:      return "upload_image";
        case CaptureAction::OPEN_EXTERNAL_APP: return "open_external_app";
        case CaptureAction::SHOW_NOTIFICATION: return "show_notification";
        case CaptureAction::PIN_TO_SCREEN:     return "pin_to_screen";
        case CaptureAction::PRINT_RAW:         return "print_raw";
        case CaptureAction::PRINT_GEOMETRY:    return "print_geometry";
        default:                               return "none";
    }
}

QString Action::displayName() const
{
    switch (m_type) {
        case CaptureAction::SAVE_TO_FILE:      return QObject::tr("Save to file");
        case CaptureAction::COPY_TO_CLIPBOARD: return QObject::tr("Copy to clipboard");
        case CaptureAction::UPLOAD_IMAGE:      return QObject::tr("Upload image");
        case CaptureAction::OPEN_EXTERNAL_APP: return QObject::tr("Open external app");
        case CaptureAction::SHOW_NOTIFICATION: return QObject::tr("Show notification");
        case CaptureAction::PIN_TO_SCREEN:     return QObject::tr("Pin to screen");
        case CaptureAction::PRINT_RAW:         return QObject::tr("Print raw data");
        case CaptureAction::PRINT_GEOMETRY:    return QObject::tr("Print geometry");
        default:                               return QObject::tr("None");
    }
}

QString Action::description() const
{
    switch (m_type) {
        case CaptureAction::SAVE_TO_FILE:
            return QObject::tr("Save the screenshot to local file");
        case CaptureAction::COPY_TO_CLIPBOARD:
            return QObject::tr("Copy the screenshot to clipboard");
        case CaptureAction::UPLOAD_IMAGE:
            return QObject::tr("Upload the screenshot to cloud storage");
        case CaptureAction::OPEN_EXTERNAL_APP:
            return QObject::tr("Open the screenshot with external application");
        case CaptureAction::SHOW_NOTIFICATION:
            return QObject::tr("Show desktop notification after capture");
        case CaptureAction::PIN_TO_SCREEN:
            return QObject::tr("Pin the screenshot to the screen");
        case CaptureAction::PRINT_RAW:
            return QObject::tr("Print raw image data to stdout");
        case CaptureAction::PRINT_GEOMETRY:
            return QObject::tr("Print capture geometry to stdout");
        default:
            return QString();
    }
}

bool Action::isAsync() const
{
    return m_type == CaptureAction::UPLOAD_IMAGE;
}

Action Action::createDefault(CaptureAction type, bool enabled)
{
    return Action(type,
                  enabled,
                  defaultStopCondition(type),
                  defaultFailurePolicy(type),
                  defaultRequirements(type));
}

Action::StopCondition Action::defaultStopCondition(CaptureAction /*type*/)
{
    return StopCondition::Never;
}

FailurePolicy Action::defaultFailurePolicy(CaptureAction type)
{
    switch (type) {
        case CaptureAction::SAVE_TO_FILE:
        case CaptureAction::UPLOAD_IMAGE:
            return FailurePolicy::SkipDependents;
        case CaptureAction::COPY_TO_CLIPBOARD:
        case CaptureAction::PIN_TO_SCREEN:
        case CaptureAction::PRINT_RAW:
        case CaptureAction::PRINT_GEOMETRY:
            return FailurePolicy::Continue;
        case CaptureAction::OPEN_EXTERNAL_APP:
            return FailurePolicy::StopPipeline;
        case CaptureAction::SHOW_NOTIFICATION:
            return FailurePolicy::Continue;
        default:
            return FailurePolicy::Continue;
    }
}

ContextRequirements Action::defaultRequirements(CaptureAction type)
{
    switch (type) {
        case CaptureAction::OPEN_EXTERNAL_APP:
            return ContextRequirement::SavedPath;
        case CaptureAction::SHOW_NOTIFICATION:
            return ContextRequirements();
        default:
            return ContextRequirements();
    }
}

QString Action::failurePolicyName(FailurePolicy policy)
{
    switch (policy) {
        case FailurePolicy::Continue:        return "continue";
        case FailurePolicy::StopPipeline:    return "stop_pipeline";
        case FailurePolicy::SkipDependents:  return "skip_dependents";
        default:                             return "continue";
    }
}

FailurePolicy Action::failurePolicyFromName(const QString& name)
{
    if (name == "stop_pipeline")    return FailurePolicy::StopPipeline;
    if (name == "skip_dependents")  return FailurePolicy::SkipDependents;
    return FailurePolicy::Continue;
}

QString Action::failurePolicyDisplayName(FailurePolicy policy)
{
    switch (policy) {
        case FailurePolicy::Continue:        return QObject::tr("Continue");
        case FailurePolicy::StopPipeline:    return QObject::tr("Stop pipeline");
        case FailurePolicy::SkipDependents:  return QObject::tr("Skip dependents");
        default:                             return QObject::tr("Continue");
    }
}

QString Action::requirementDisplayName(ContextRequirement req)
{
    switch (req) {
        case ContextRequirement::SavedPath:  return QObject::tr("Saved file path");
        case ContextRequirement::UploadUrl:  return QObject::tr("Upload URL");
        default:                             return QObject::tr("None");
    }
}

bool Action::operator==(const Action& other) const
{
    return m_type == other.m_type && m_enabled == other.m_enabled &&
           m_stopAfter == other.m_stopAfter && m_failurePolicy == other.m_failurePolicy &&
           m_requirements == other.m_requirements && m_data == other.m_data;
}

// ============== ActionPlan ==============

ActionPlan::ActionPlan()
{}

ActionPlan ActionPlan::fromCaptureRequest(const CaptureRequest& req)
{
    ActionPlan plan;
    using CR = CaptureRequest;
    int tasks = req.tasks();

    if (tasks & CR::PRINT_GEOMETRY) {
        plan.addAction(Action::createDefault(CaptureAction::PRINT_GEOMETRY, true));
    }
    if (tasks & CR::PRINT_RAW) {
        plan.addAction(Action::createDefault(CaptureAction::PRINT_RAW, true));
    }
    if (tasks & CR::SAVE) {
        Action saveAction = Action::createDefault(CaptureAction::SAVE_TO_FILE, true);
        if (!req.path().isEmpty()) {
            saveAction.setData(req.path());
        }
        plan.addAction(saveAction);
    }
    if (tasks & CR::COPY) {
        plan.addAction(Action::createDefault(CaptureAction::COPY_TO_CLIPBOARD, true));
    }
    if (tasks & CR::PIN) {
        plan.addAction(Action::createDefault(CaptureAction::PIN_TO_SCREEN, true));
    }
#ifdef ENABLE_IMGUR
    if (tasks & CR::UPLOAD) {
        plan.addAction(Action::createDefault(CaptureAction::UPLOAD_IMAGE, true));
    }
#endif

    return plan;
}

ActionPlan ActionPlan::fromConfig()
{
    ConfigHandler config;
    QString actionStr = config.value("postCaptureActions").toString();
    if (actionStr.isEmpty()) {
        return fromDefault();
    }
    return fromString(actionStr);
}

ActionPlan ActionPlan::fromDefault()
{
    ActionPlan plan;
    plan.addAction(Action::createDefault(CaptureAction::SAVE_TO_FILE, false));
    plan.addAction(Action::createDefault(CaptureAction::COPY_TO_CLIPBOARD, true));
    plan.addAction(Action::createDefault(CaptureAction::UPLOAD_IMAGE, false));
    plan.addAction(Action::createDefault(CaptureAction::OPEN_EXTERNAL_APP, false));
    plan.addAction(Action::createDefault(CaptureAction::SHOW_NOTIFICATION, true));
    return plan;
}

void ActionPlan::addAction(const Action& action)
{
    m_actions.append(action);
}

void ActionPlan::insertAction(int index, const Action& action)
{
    if (index >= 0 && index <= m_actions.size()) {
        m_actions.insert(index, action);
    }
}

void ActionPlan::removeAction(int index)
{
    if (index >= 0 && index < m_actions.size()) {
        m_actions.remove(index);
    }
}

void ActionPlan::removeAction(CaptureAction type)
{
    for (int i = m_actions.size() - 1; i >= 0; --i) {
        if (m_actions[i].type() == type) {
            m_actions.remove(i);
        }
    }
}

void ActionPlan::clear()
{
    m_actions.clear();
}

bool ActionPlan::hasAction(CaptureAction type) const
{
    for (const Action& action : m_actions) {
        if (action.type() == type && action.enabled()) {
            return true;
        }
    }
    return false;
}

Action* ActionPlan::findAction(CaptureAction type)
{
    for (Action& action : m_actions) {
        if (action.type() == type) {
            return &action;
        }
    }
    return nullptr;
}

const Action* ActionPlan::findAction(CaptureAction type) const
{
    for (const Action& action : m_actions) {
        if (action.type() == type) {
            return &action;
        }
    }
    return nullptr;
}

void ActionPlan::resetResults()
{
    for (Action& action : m_actions) {
        action.setResult(ActionResult());
    }
}

QString ActionPlan::toString() const
{
    QStringList parts;
    for (const Action& action : m_actions) {
        QStringList itemParts;
        itemParts << action.name();
        itemParts << (action.enabled() ? "1" : "0");
        itemParts << QString::number(static_cast<int>(action.stopAfter()));
        itemParts << Action::failurePolicyName(action.failurePolicy());

        ContextRequirements reqs = action.requirements();
        int reqsVal = 0;
        if (reqs & ContextRequirement::SavedPath) reqsVal |= 1;
        if (reqs & ContextRequirement::UploadUrl) reqsVal |= 2;
        itemParts << QString::number(reqsVal);

        if (!action.data().isNull()) {
            itemParts << action.data().toString();
        }
        parts.append(itemParts.join(","));
    }
    return parts.join(';');
}

ActionPlan ActionPlan::fromString(const QString& str)
{
    ActionPlan plan;
    if (str.isEmpty()) {
        return plan;
    }

    QStringList actionList = str.split(';', Qt::SkipEmptyParts);
    for (const QString& item : actionList) {
        QStringList parts = item.split(',');
        if (parts.isEmpty()) continue;

        QString name = parts[0];
        bool enabled = parts.size() > 1 ? parts[1] == "1" : true;

        CaptureAction type = CaptureAction::NONE;
        if (name == "save_to_file")           type = CaptureAction::SAVE_TO_FILE;
        else if (name == "copy_to_clipboard") type = CaptureAction::COPY_TO_CLIPBOARD;
        else if (name == "upload_image")      type = CaptureAction::UPLOAD_IMAGE;
        else if (name == "open_external_app") type = CaptureAction::OPEN_EXTERNAL_APP;
        else if (name == "show_notification") type = CaptureAction::SHOW_NOTIFICATION;
        else if (name == "pin_to_screen")     type = CaptureAction::PIN_TO_SCREEN;
        else if (name == "print_raw")         type = CaptureAction::PRINT_RAW;
        else if (name == "print_geometry")    type = CaptureAction::PRINT_GEOMETRY;

        if (type == CaptureAction::NONE) {
            continue;
        }

        Action action = Action::createDefault(type, enabled);

        if (parts.size() > 2) {
            int stopVal = parts[2].toInt();
            switch (stopVal) {
                case 0: action.setStopAfter(Action::StopCondition::Never); break;
                case 1: action.setStopAfter(Action::StopCondition::OnSuccess); break;
                case 2: action.setStopAfter(Action::StopCondition::OnFailure); break;
                case 3: action.setStopAfter(Action::StopCondition::Always); break;
            }
        }

        if (parts.size() > 3) {
            action.setFailurePolicy(Action::failurePolicyFromName(parts[3]));
        }

        if (parts.size() > 4) {
            int reqsVal = parts[4].toInt();
            ContextRequirements reqs;
            if (reqsVal & 1) reqs |= ContextRequirement::SavedPath;
            if (reqsVal & 2) reqs |= ContextRequirement::UploadUrl;
            action.setRequirements(reqs);
        }

        if (parts.size() > 5) {
            action.setData(parts[5]);
        }

        plan.addAction(action);
    }

    return plan;
}

// ============== ActionExecutor ==============

ActionExecutor::ActionExecutor(QObject* parent)
  : QObject(parent)
  , m_currentIndex(-1)
  , m_cancelled(false)
{}

void ActionExecutor::setPlan(const ActionPlan& plan)
{
    m_plan = plan;
    m_plan.resetResults();
    m_currentIndex = -1;
    m_cancelled = false;
    m_context.clearResults();
}

void ActionExecutor::execute()
{
    m_cancelled = false;
    m_currentIndex = -1;
    m_plan.resetResults();
    m_context.clearResults();
    executeNext();
}

void ActionExecutor::executeNext()
{
    if (m_cancelled) {
        emit planCancelled();
        return;
    }

    ++m_currentIndex;

    if (m_currentIndex >= m_plan.count()) {
        finishPlan();
        return;
    }

    Action& action = m_plan[m_currentIndex];

    if (!action.enabled()) {
        ActionResult skipped(ActionResult::Status::Skipped, QObject::tr("Action disabled"));
        action.setResult(skipped);
        emit actionFinished(action.type(), m_currentIndex, skipped);
        executeNext();
        return;
    }

    if (!checkRequirements(action)) {
        QStringList missing;
        if (action.requirements() & ContextRequirement::SavedPath && !m_context.hasSavedPath()) {
            missing << Action::requirementDisplayName(ContextRequirement::SavedPath);
        }
        if (action.requirements() & ContextRequirement::UploadUrl && !m_context.hasUploadUrl()) {
            missing << Action::requirementDisplayName(ContextRequirement::UploadUrl);
        }
        ActionResult skipped(ActionResult::Status::SkippedDependency,
                             QObject::tr("Skipped: missing dependency (%1)").arg(missing.join(", ")));
        action.setResult(skipped);
        emit actionFinished(action.type(), m_currentIndex, skipped);
        executeNext();
        return;
    }

    emit actionStarted(action.type(), m_currentIndex);

    ActionResult result;
    switch (action.type()) {
        case CaptureAction::SAVE_TO_FILE:
            result = executeSaveToFile(m_context);
            break;
        case CaptureAction::COPY_TO_CLIPBOARD:
            result = executeCopyToClipboard(m_context);
            break;
        case CaptureAction::UPLOAD_IMAGE:
            result = executeUploadImage(m_context);
            break;
        case CaptureAction::OPEN_EXTERNAL_APP:
            result = executeOpenExternalApp(m_context);
            break;
        case CaptureAction::SHOW_NOTIFICATION:
            result = executeShowNotification(m_context);
            break;
        case CaptureAction::PIN_TO_SCREEN:
            result = executePinToScreen(m_context);
            break;
        case CaptureAction::PRINT_RAW:
            result = executePrintRaw(m_context);
            break;
        case CaptureAction::PRINT_GEOMETRY:
            result = executePrintGeometry(m_context);
            break;
        default:
            result = ActionResult(ActionResult::Status::Skipped, QObject::tr("Unknown action"));
            break;
    }

    if (result.isFailed()) {
        m_context.setLastError(result.message());
        applyFailurePolicy(action);
    }

    if (result.isAsync()) {
        action.setResult(result);
        return;
    }

    action.setResult(result);
    emit actionFinished(action.type(), m_currentIndex, result);

    if (shouldStopAfter(action)) {
        finishPlan();
        return;
    }

    QMetaObject::invokeMethod(this, "executeNext", Qt::QueuedConnection);
}

void ActionExecutor::cancel()
{
    m_cancelled = true;
}

bool ActionExecutor::shouldStopAfter(const Action& action) const
{
    const ActionResult& result = action.result();
    switch (action.stopAfter()) {
        case Action::StopCondition::Never:
            return result.isFailed() && action.failurePolicy() == FailurePolicy::StopPipeline;
        case Action::StopCondition::Always:
            return true;
        case Action::StopCondition::OnSuccess:
            return result.isSuccess();
        case Action::StopCondition::OnFailure:
            return result.isFailed();
    }
    return false;
}

bool ActionExecutor::checkRequirements(const Action& action) const
{
    ContextRequirements reqs = action.requirements();
    if (reqs & ContextRequirement::SavedPath) {
        if (!m_context.hasSavedPath()) {
            return false;
        }
    }
    if (reqs & ContextRequirement::UploadUrl) {
        if (!m_context.hasUploadUrl()) {
            return false;
        }
    }
    return true;
}

void ActionExecutor::applyFailurePolicy(const Action& action)
{
    switch (action.failurePolicy()) {
        case FailurePolicy::Continue:
            break;
        case FailurePolicy::StopPipeline:
            m_cancelled = true;
            break;
        case FailurePolicy::SkipDependents:
            switch (action.type()) {
                case CaptureAction::SAVE_TO_FILE:
                    m_context.markUnavailable(ContextData::SavedPath);
                    break;
                case CaptureAction::UPLOAD_IMAGE:
                    m_context.markUnavailable(ContextData::UploadUrl);
                    break;
                default:
                    break;
            }
            break;
    }
}

void ActionExecutor::finishPlan()
{
    if (!m_plan.hasAction(CaptureAction::UPLOAD_IMAGE)) {
        emit captureTaken(m_context.pixmap());
    }
    emit planFinished(m_plan, m_context);
}

ActionResult ActionExecutor::executeSaveToFile(ActionContext& ctx)
{
    QString path = ctx.requestedSavePath();
    if (path.isEmpty() && m_currentIndex >= 0 && m_currentIndex < m_plan.count()) {
        path = m_plan[m_currentIndex].data().toString();
    }

    bool ok = false;
    QString savedPath;

    if (path.isEmpty()) {
        ok = saveToFilesystemGUI(ctx.pixmap());
        savedPath = ConfigHandler().savePath();
    } else {
        ok = saveToFilesystem(ctx.pixmap(), path);
        savedPath = path;
    }

    ActionResult result;
    if (ok) {
        result.setStatus(ActionResult::Status::Success);
        result.setMessage(QObject::tr("Screenshot saved successfully"));
        ctx.setSavedPath(savedPath);
    } else {
        result.setStatus(ActionResult::Status::Failed);
        result.setMessage(QObject::tr("Failed to save screenshot"));
    }
    return result;
}

ActionResult ActionExecutor::executeCopyToClipboard(const ActionContext& ctx)
{
    saveToClipboard(ctx.pixmap());
    ActionResult result(ActionResult::Status::Success,
                        QObject::tr("Screenshot copied to clipboard"));
    return result;
}

ActionResult ActionExecutor::executeUploadImage(ActionContext& ctx)
{
#ifdef ENABLE_IMGUR
    if (!ConfigHandler().uploadWithoutConfirmation()) {
        auto* dialog = new ImgUploadDialog();
        if (dialog->exec() == QDialog::Rejected) {
            delete dialog;
            ActionResult result(ActionResult::Status::Failed,
                                QObject::tr("Upload cancelled by user"));
            ctx.setLastError(result.message());
            return result;
        }
        delete dialog;
    }

    QPointer<ImgUploaderBase> widget = ImgUploaderManager().uploader(ctx.pixmap());
    if (!widget) {
        ActionResult result(ActionResult::Status::Failed,
                            QObject::tr("Failed to create uploader"));
        ctx.setLastError(result.message());
        return result;
    }

    widget->show();
    widget->activateWindow();

    connect(widget, &ImgUploaderBase::uploadOk,
            this, &ActionExecutor::onUploadFinished);
    connect(widget, &ImgUploaderBase::uploadFailed,
            this, &ActionExecutor::onUploadFailed);

    ActionResult result(ActionResult::Status::AsyncPending,
                        QObject::tr("Upload in progress..."));
    return result;
#else
    ActionResult result(ActionResult::Status::Failed,
                        QObject::tr("Image upload is not enabled"));
    ctx.setLastError(result.message());
    return result;
#endif
}

void ActionExecutor::onUploadFinished(const QUrl& url)
{
    m_context.setUploadUrl(url);

    ActionResult result(ActionResult::Status::Success,
                        QObject::tr("Upload successful"));

    if (m_currentIndex >= 0 && m_currentIndex < m_plan.count()) {
        m_plan[m_currentIndex].setResult(result);
        emit actionFinished(m_plan[m_currentIndex].type(), m_currentIndex, result);

#ifdef ENABLE_IMGUR
        if (ConfigHandler().copyURLAfterUpload()) {
            if (!m_plan.hasAction(CaptureAction::COPY_TO_CLIPBOARD)) {
                FlameshotDaemon::copyToClipboard(
                    url.toString(), QObject::tr("URL copied to clipboard."));
            }
        }
#endif

        if (!shouldStopAfter(m_plan[m_currentIndex])) {
            executeNext();
        } else {
            finishPlan();
        }
    }
}

void ActionExecutor::onUploadFailed(const QString& error)
{
    m_context.setLastError(error);

    ActionResult result(ActionResult::Status::Failed, error);

    if (m_currentIndex >= 0 && m_currentIndex < m_plan.count()) {
        m_plan[m_currentIndex].setResult(result);
        emit actionFinished(m_plan[m_currentIndex].type(), m_currentIndex, result);

        applyFailurePolicy(m_plan[m_currentIndex]);

        if (!shouldStopAfter(m_plan[m_currentIndex])) {
            executeNext();
        } else {
            finishPlan();
        }
    }
}

ActionResult ActionExecutor::executeOpenExternalApp(const ActionContext& ctx)
{
    QString path = ctx.savedPath();
    if (path.isEmpty()) {
        ActionResult result(ActionResult::Status::Failed,
                            QObject::tr("No saved file to open (save action must succeed first)"));
        return result;
    }

    QProcess::startDetached("xdg-open", QStringList() << path);
    ActionResult result(ActionResult::Status::Success,
                        QObject::tr("External application launched"));
    return result;
}

ActionResult ActionExecutor::executeShowNotification(const ActionContext& ctx)
{
    ActionResult result(ActionResult::Status::Success);
    if (ConfigHandler().showDesktopNotification()) {
        SystemNotification notification;
        QString notificationPath = ctx.resolveNotificationPath();
        notification.sendMessage(QObject::tr("Screenshot captured"),
                                 notificationPath);
        result.setMessage(QObject::tr("Notification shown"));
    } else {
        result.setStatus(ActionResult::Status::Skipped);
        result.setMessage(QObject::tr("Notifications disabled"));
    }
    return result;
}

ActionResult ActionExecutor::executePinToScreen(const ActionContext& ctx)
{
    QRect geometry = ctx.selection();
    FlameshotDaemon::createPin(ctx.pixmap(), geometry);
    ActionResult result(ActionResult::Status::Success,
                        QObject::tr("Screenshot pinned to screen"));
    return result;
}

ActionResult ActionExecutor::executePrintRaw(const ActionContext& ctx)
{
    QByteArray byteArray;
    QBuffer buffer(&byteArray);
    ctx.pixmap().save(&buffer, "PNG");
    if (QFile file; file.open(stdout, QIODevice::WriteOnly)) {
        file.write(byteArray);
        file.close();
    }
    ActionResult result(ActionResult::Status::Success,
                        QObject::tr("Raw data printed"));
    return result;
}

ActionResult ActionExecutor::executePrintGeometry(const ActionContext& ctx)
{
    QTextStream(stdout)
      << ctx.selection().width() << "x" << ctx.selection().height() << "+"
      << ctx.selection().x() << "+" << ctx.selection().y() << "\n";
    ActionResult result(ActionResult::Status::Success,
                        QObject::tr("Geometry printed"));
    return result;
}

void ActionExecutor::savePlanToConfig(const ActionPlan& plan)
{
    ConfigHandler().setValue("postCaptureActions", plan.toString());
}

ActionPlan ActionExecutor::loadPlanFromConfig()
{
    return ActionPlan::fromConfig();
}

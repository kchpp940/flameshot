// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#include "captureexportpipeline.h"
#include "utils/confighandler.h"
#include "core/flameshotdaemon.h"
#include "utils/abstractlogger.h"
#include "utils/filenamehandler.h"
#include "utils/screenshotsaver.h"
#include "utils/systemnotification.h"
#include "tools/launcher/applauncherwidget.h"

#include <QBuffer>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QTextStream>

#ifdef ENABLE_IMGUR
#include "tools/imgupload/imguploadermanager.h"
#include "tools/imgupload/storages/imguploaderbase.h"
#include "widgets/imguploaddialog.h"
#endif

CaptureExportPipeline::CaptureExportPipeline(QObject* parent)
  : QObject(parent)
{}

// ========== ActionContext helpers ==========

QString CaptureExportPipeline::ActionContext::savedPath() const
{
    if (hasResult(ActionType::SAVE)) {
        ActionResult r = result(ActionType::SAVE);
        if (r.ok && !r.data.toString().isEmpty()) {
            return r.data.toString();
        }
    }
    return QString();
}

QString CaptureExportPipeline::ActionContext::uploadUrl() const
{
    if (hasResult(ActionType::UPLOAD)) {
        ActionResult r = result(ActionType::UPLOAD);
        if (r.ok && !r.data.toString().isEmpty()) {
            return r.data.toString();
        }
    }
    return QString();
}

// ========== Dependencies ==========

QList<CaptureExportPipeline::ActionType>
CaptureExportPipeline::defaultDependencies(ActionType t)
{
    switch (t) {
        case ActionType::PRINT_GEOMETRY:
        case ActionType::PRINT_RAW:
        case ActionType::SAVE:
        case ActionType::COPY:
        case ActionType::PIN:
        case ActionType::UPLOAD:
            return {};
        case ActionType::NOTIFY:
            return { ActionType::SAVE, ActionType::UPLOAD, ActionType::COPY,
                     ActionType::PIN };
        case ActionType::OPEN_APP:
            return { ActionType::SAVE };
    }
    return {};
}

// ========== FailureStrategy ==========

CaptureExportPipeline::FailureStrategy
CaptureExportPipeline::defaultFailureStrategy(ActionType t)
{
    switch (t) {
        case ActionType::PRINT_GEOMETRY:
        case ActionType::PRINT_RAW:
        case ActionType::COPY:
        case ActionType::PIN:
            return FailureStrategy::Continue;
        case ActionType::SAVE:
            return FailureStrategy::SkipDependents;
        case ActionType::UPLOAD:
            return FailureStrategy::SkipDependents;
        case ActionType::NOTIFY:
        case ActionType::OPEN_APP:
            return FailureStrategy::Continue;
    }
    return FailureStrategy::Continue;
}

// ========== ActionPlan ==========

CaptureExportPipeline::ActionPlan
CaptureExportPipeline::buildPlan(const CaptureRequest& request)
{
    ActionPlan plan;
    int tasks = request.tasks();

    auto add = [&](ActionType t) {
        plan.append(
          ActionPlanItem(t, defaultFailureStrategy(t), defaultDependencies(t)));
    };

    if (tasks & CaptureRequest::PRINT_GEOMETRY) {
        add(ActionType::PRINT_GEOMETRY);
    }
    if (tasks & CaptureRequest::PRINT_RAW) {
        add(ActionType::PRINT_RAW);
    }
    if (tasks & CaptureRequest::SAVE) {
        add(ActionType::SAVE);
    }
    if (tasks & CaptureRequest::COPY) {
        add(ActionType::COPY);
    }
    if (tasks & CaptureRequest::PIN) {
        add(ActionType::PIN);
    }
    if (tasks & CaptureRequest::UPLOAD) {
        add(ActionType::UPLOAD);
    }
    if (ConfigHandler().showDesktopNotification() &&
        (tasks & (CaptureRequest::SAVE | CaptureRequest::UPLOAD |
                  CaptureRequest::COPY | CaptureRequest::PIN))) {
        add(ActionType::NOTIFY);
    }
    if (tasks & CaptureRequest::OPEN_APP) {
        add(ActionType::OPEN_APP);
    }

    return plan;
}

// ========== Execution ==========

void CaptureExportPipeline::execute(const QPixmap& capture,
                                    const QRect& selection,
                                    const CaptureRequest& request)
{
    m_ctx.capture = capture;
    m_ctx.selection = selection;
    m_ctx.request = request;
    m_ctx.results.clear();
    m_ctx.failedActions.clear();

    m_plan = buildPlan(request);
    m_index = -1;

    runNext();
}

bool CaptureExportPipeline::checkDependencies(
  const ActionPlanItem& item,
  ActionResult& skipReason) const
{
    if (item.dependencies.isEmpty()) {
        return true;
    }

    for (ActionType dep : item.dependencies) {
        if (m_ctx.hasFailed(dep)) {
            skipReason = ActionResult::makeSkipped(
              QStringLiteral("Dependency %1 failed")
                .arg(QString::number(int(dep))));
            return false;
        }
    }

    if (item.type == ActionType::NOTIFY) {
        bool anyHasResult = false;
        for (ActionType dep : item.dependencies) {
            if (m_ctx.hasResult(dep) && m_ctx.result(dep).ok) {
                anyHasResult = true;
                break;
            }
        }
        if (!anyHasResult) {
            skipReason = ActionResult::makeSkipped(
              QStringLiteral("No completed action to notify about"));
            return false;
        }
    }

    if (item.type == ActionType::OPEN_APP) {
        QString path = m_ctx.savedPath();
        if (path.isEmpty()) {
            skipReason = ActionResult::makeSkipped(
              QStringLiteral("No saved path available, will auto-create"));
            return false;
        }
    }

    return true;
}

void CaptureExportPipeline::runNext()
{
    ++m_index;
    if (m_index >= m_plan.size()) {
        finish();
        return;
    }

    const ActionPlanItem& item = m_plan.at(m_index);
    ActionType action = item.type;

    ActionResult skipReason;
    if (!checkDependencies(item, skipReason)) {
        if (action == ActionType::OPEN_APP &&
            skipReason.error ==
              QStringLiteral("No saved path available, will auto-create")) {
            doOpenApp(m_ctx);
            return;
        }

        m_ctx.setResult(action, skipReason);
        AbstractLogger::info() << "Action " << QString::number(int(action))
                               << " skipped: " << skipReason.error;
        runNext();
        return;
    }

    switch (action) {
        case ActionType::PRINT_GEOMETRY: {
            ActionResult r = doPrintGeometry(m_ctx);
            m_ctx.setResult(action, r);
            continueNext(r);
            break;
        }
        case ActionType::PRINT_RAW: {
            ActionResult r = doPrintRaw(m_ctx);
            m_ctx.setResult(action, r);
            continueNext(r);
            break;
        }
        case ActionType::SAVE: {
            ActionResult r = doSave(m_ctx);
            m_ctx.setResult(action, r);
            continueNext(r);
            break;
        }
        case ActionType::COPY: {
            ActionResult r = doCopy(m_ctx);
            m_ctx.setResult(action, r);
            continueNext(r);
            break;
        }
        case ActionType::PIN: {
            ActionResult r = doPin(m_ctx);
            m_ctx.setResult(action, r);
            continueNext(r);
            break;
        }
        case ActionType::UPLOAD: {
            doUpload(m_ctx);
            break;
        }
        case ActionType::NOTIFY: {
            ActionResult r = doNotify(m_ctx);
            m_ctx.setResult(action, r);
            continueNext(r);
            break;
        }
        case ActionType::OPEN_APP: {
            doOpenApp(m_ctx);
            break;
        }
        default:
            continueNext(ActionResult::makeOk());
            break;
    }
}

void CaptureExportPipeline::continueNext(const ActionResult& result)
{
    if (result.skipped) {
        runNext();
        return;
    }

    if (!result.ok) {
        AbstractLogger::error() << result.error;

        const ActionPlanItem& item = m_plan.at(m_index);
        switch (item.onFailure) {
            case FailureStrategy::Continue:
                runNext();
                break;
            case FailureStrategy::Stop:
                emit captureFailed();
                return;
            case FailureStrategy::SkipDependents: {
                ActionType failedAction = item.type;
                for (int i = m_index + 1; i < m_plan.size(); ++i) {
                    const ActionPlanItem& later = m_plan.at(i);
                    if (later.dependencies.contains(failedAction)) {
                        QString reason =
                          QStringLiteral("Dependency %1 failed")
                            .arg(QString::number(int(failedAction)));
                        ActionResult skipped =
                          ActionResult::makeSkipped(reason);
                        m_ctx.setResult(later.type, skipped);
                        AbstractLogger::info()
                          << "Action " << QString::number(int(later.type))
                          << " skipped due to failed dependency";
                    }
                }
                runNext();
                break;
            }
        }
    } else {
        runNext();
    }
}

void CaptureExportPipeline::finish()
{
    emit captureTaken(m_ctx.capture);
}

// ========== Sync actions ==========

CaptureExportPipeline::ActionResult
CaptureExportPipeline::doPrintGeometry(ActionContext& ctx)
{
    QTextStream(stdout)
      << ctx.selection.width() << "x" << ctx.selection.height() << "+"
      << ctx.selection.x() << "+" << ctx.selection.y() << "\n";
    return ActionResult::makeOk();
}

CaptureExportPipeline::ActionResult
CaptureExportPipeline::doPrintRaw(ActionContext& ctx)
{
    QByteArray byteArray;
    QBuffer buffer(&byteArray);
    ctx.capture.save(&buffer, "PNG");
    if (QFile file; file.open(stdout, QIODevice::WriteOnly)) {
        file.write(byteArray);
        file.close();
        return ActionResult::makeOk();
    }
    return ActionResult::makeFail(
      QObject::tr("Failed to write raw image to stdout"));
}

CaptureExportPipeline::ActionResult
CaptureExportPipeline::doSave(ActionContext& ctx)
{
    QString path = ctx.request.path();
    bool ok;
    QString savedPath;
    if (path.isEmpty()) {
        ok = saveToFilesystemGUI(ctx.capture);
        savedPath = ConfigHandler().savePath();
    } else {
        ok = saveToFilesystem(ctx.capture, path);
        savedPath = path;
    }
    if (ok) {
        return ActionResult::makeOk(savedPath);
    }
    return ActionResult::makeFail(QObject::tr("Failed to save capture"));
}

CaptureExportPipeline::ActionResult
CaptureExportPipeline::doCopy(ActionContext& ctx)
{
    FlameshotDaemon::copyToClipboard(ctx.capture);
    return ActionResult::makeOk();
}

CaptureExportPipeline::ActionResult
CaptureExportPipeline::doPin(ActionContext& ctx)
{
    FlameshotDaemon::createPin(ctx.capture, ctx.selection);
    AbstractLogger::info()
      << QObject::tr("Full screen screenshot pinned to screen");
    return ActionResult::makeOk();
}

// ========== Async action: UPLOAD ==========

void CaptureExportPipeline::doUpload(ActionContext& ctx)
{
#ifdef ENABLE_IMGUR
    if (!ConfigHandler().uploadWithoutConfirmation()) {
        auto* dialog = new ImgUploadDialog();
        if (dialog->exec() == QDialog::Rejected) {
            dialog->deleteLater();
            ActionResult r =
              ActionResult::makeFail(QObject::tr("Upload cancelled"));
            m_ctx.setResult(ActionType::UPLOAD, r);
            continueNext(r);
            return;
        }
        dialog->deleteLater();
    }

    ImgUploaderBase* widget = ImgUploaderManager().uploader(ctx.capture);
    widget->show();
    widget->activateWindow();

    int tasks = ctx.request.tasks();
    connect(widget, &ImgUploaderBase::uploadOk, this, [=, this](const QUrl& url) {
        m_ctx.setResult(ActionType::UPLOAD,
                        ActionResult::makeOk(url.toString()));

        if (ConfigHandler().copyURLAfterUpload()) {
            if (!(tasks & CaptureRequest::COPY)) {
                FlameshotDaemon::copyToClipboard(
                  url.toString(), QObject::tr("URL copied to clipboard."));
            }
            widget->showPostUploadDialog();
        }

        continueNext(ActionResult::makeOk(url.toString()));
    });
    connect(widget,
            &ImgUploaderBase::uploadFailed,
            this,
            [=, this](const QString& errorMsg) {
                ActionResult r = ActionResult::makeFail(errorMsg);
                m_ctx.setResult(ActionType::UPLOAD, r);
                continueNext(r);
            });
#else
    ActionResult r =
      ActionResult::makeFail(QObject::tr("Imgur support not enabled"));
    m_ctx.setResult(ActionType::UPLOAD, r);
    continueNext(r);
#endif
}

// ========== Sync action: NOTIFY ==========

CaptureExportPipeline::ActionResult
CaptureExportPipeline::doNotify(ActionContext& ctx)
{
    QString message;
    QString savePath = ctx.savedPath();
    QString uploadUrl = ctx.uploadUrl();
    QString error;

    if (!savePath.isEmpty()) {
        message = QObject::tr("Capture saved as %1").arg(savePath);
    }

    if (!uploadUrl.isEmpty()) {
        if (!message.isEmpty()) {
            message += "\n";
        }
        message += QObject::tr("Uploaded to %1").arg(uploadUrl);
    }

    if (ctx.hasResult(ActionType::UPLOAD) &&
        !ctx.result(ActionType::UPLOAD).ok &&
        !ctx.result(ActionType::UPLOAD).skipped) {
        error = ctx.result(ActionType::UPLOAD).error;
    }
    if (ctx.hasResult(ActionType::SAVE) &&
        !ctx.result(ActionType::SAVE).ok &&
        !ctx.result(ActionType::SAVE).skipped) {
        error = ctx.result(ActionType::SAVE).error;
    }

    if (message.isEmpty() && ctx.hasResult(ActionType::COPY) &&
        ctx.result(ActionType::COPY).ok) {
        message = QObject::tr("Capture copied to clipboard");
    }

    if (message.isEmpty() && ctx.hasResult(ActionType::PIN) &&
        ctx.result(ActionType::PIN).ok) {
        message = QObject::tr("Screenshot pinned to screen");
    }

    if (!error.isEmpty()) {
        message = QObject::tr("Error: %1").arg(error);
    }

    if (!message.isEmpty()) {
        SystemNotification().sendMessage(message, savePath);
        return ActionResult::makeOk(message);
    }

    return ActionResult::makeFail(QObject::tr("Nothing to notify"));
}

// ========== Async action: OPEN_APP ==========

QString CaptureExportPipeline::ensureTempFile(const QPixmap& capture)
{
    QString tempPath =
      FileNameHandler().properScreenshotPath(QDir::tempPath(), "png");
    if (capture.save(tempPath)) {
        return tempPath;
    }
    return QString();
}

void CaptureExportPipeline::doOpenApp(ActionContext& ctx)
{
    QString filePath = ctx.savedPath();

    if (filePath.isEmpty() || !QFileInfo::exists(filePath)) {
        filePath = ensureTempFile(ctx.capture);
        if (filePath.isEmpty()) {
            ActionResult r = ActionResult::makeFail(
              QObject::tr("Failed to save temp file for opening"));
            m_ctx.setResult(ActionType::OPEN_APP, r);
            continueNext(r);
            return;
        }
        m_ctx.setResult(ActionType::SAVE, ActionResult::makeOk(filePath));
    }

    auto* launcher = new AppLauncherWidget(ctx.capture);
    launcher->show();
    launcher->activateWindow();

    connect(launcher, &QObject::destroyed, this, [=, this]() {
        m_ctx.setResult(ActionType::OPEN_APP,
                        ActionResult::makeOk(filePath));
        continueNext(ActionResult::makeOk(filePath));
    });
}

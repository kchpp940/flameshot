// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#pragma once

#include "core/capturerequest.h"

#include <QList>
#include <QMap>
#include <QObject>
#include <QPixmap>
#include <QRect>
#include <QSet>
#include <QVariant>

class CaptureExportPipeline : public QObject
{
    Q_OBJECT

public:
    enum class ActionType
    {
        PRINT_GEOMETRY,
        PRINT_RAW,
        SAVE,
        COPY,
        PIN,
        UPLOAD,
        NOTIFY,
        OPEN_APP,
    };

    enum class FailureStrategy
    {
        Continue,
        Stop,
        SkipDependents,
    };

    struct ActionResult
    {
        bool ok = true;
        bool skipped = false;
        QVariant data;
        QString error;

        static ActionResult makeOk(QVariant d = {})
        {
            return { true, false, d, {} };
        }
        static ActionResult makeFail(QString err)
        {
            return { false, false, {}, std::move(err) };
        }
        static ActionResult makeSkipped(QString reason = {})
        {
            return { false, true, {}, std::move(reason) };
        }
    };

    struct ActionContext
    {
        QPixmap capture;
        QRect selection;
        CaptureRequest request = CaptureRequest(CaptureRequest::GRAPHICAL_MODE);
        QMap<ActionType, ActionResult> results;
        QSet<ActionType> failedActions;

        ActionResult result(ActionType t) const { return results.value(t); }
        void setResult(ActionType t, const ActionResult& r)
        {
            results[t] = r;
            if (!r.ok && !r.skipped) {
                failedActions.insert(t);
            }
        }
        bool hasResult(ActionType t) const { return results.contains(t); }
        bool hasFailed(ActionType t) const { return failedActions.contains(t); }
        bool dependencyOk(ActionType t) const
        {
            return !hasFailed(t) && hasResult(t) && result(t).ok;
        }
        QString savedPath() const;
        QString uploadUrl() const;
    };

    struct ActionPlanItem
    {
        ActionType type;
        FailureStrategy onFailure;
        QList<ActionType> dependencies;

        ActionPlanItem(ActionType t,
                       FailureStrategy s,
                       QList<ActionType> deps = {})
          : type(t)
          , onFailure(s)
          , dependencies(std::move(deps))
        {}
    };

    using ActionPlan = QList<ActionPlanItem>;

    explicit CaptureExportPipeline(QObject* parent = nullptr);

    void execute(const QPixmap& capture,
                 const QRect& selection,
                 const CaptureRequest& request);

    static ActionPlan buildPlan(const CaptureRequest& request);
    static FailureStrategy defaultFailureStrategy(ActionType t);
    static QList<ActionType> defaultDependencies(ActionType t);

signals:
    void captureTaken(const QPixmap& capture);
    void captureFailed();

private:
    void runNext();
    void continueNext(const ActionResult& result);
    void finish();
    bool checkDependencies(const ActionPlanItem& item,
                           ActionResult& skipReason) const;

    ActionResult doPrintGeometry(ActionContext& ctx);
    ActionResult doPrintRaw(ActionContext& ctx);
    ActionResult doSave(ActionContext& ctx);
    void doUpload(ActionContext& ctx);
    ActionResult doCopy(ActionContext& ctx);
    ActionResult doPin(ActionContext& ctx);
    ActionResult doNotify(ActionContext& ctx);
    void doOpenApp(ActionContext& ctx);

    QString ensureTempFile(const QPixmap& capture);

    ActionContext m_ctx;
    ActionPlan m_plan;
    int m_index = -1;
};

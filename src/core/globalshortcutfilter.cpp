// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#include "globalshortcutfilter.h"
#include "core/flameshot.h"
#include "utils/abstractlogger.h"
#include "utils/featureregistry.h"

#include <qt_windows.h>

GlobalShortcutFilter::GlobalShortcutFilter(QObject* parent)
  : QObject(parent)
{
    auto* reg = FeatureRegistry::instance();
    if (!reg->isAvailable(FeatureRegistry::GlobalShortcuts)) {
        AbstractLogger::warning()
          << reg->statusMessage(FeatureRegistry::GlobalShortcuts);
        return;
    }

    bool anyFailed = false;
    QStringList failures;

    if (!RegisterHotKey(NULL, 1, 0, VK_SNAPSHOT)) {
        QString err = tr("Failed to register Print Screen hotkey");
        AbstractLogger::warning() << err;
        failures << err;
        anyFailed = true;
    }

    if (reg->isAvailable(FeatureRegistry::ImgurUpload)) {
        if (!RegisterHotKey(NULL, 2, MOD_SHIFT, VK_SNAPSHOT)) {
            QString err = tr("Failed to register Shift+Print Screen hotkey");
            AbstractLogger::warning() << err;
            failures << err;
            anyFailed = true;
        }
    }

    if (anyFailed) {
        reg->setStatus(FeatureRegistry::GlobalShortcuts,
                       FeatureRegistry::Disabled,
                       tr("Hotkey registration failed: %1")
                         .arg(failures.join("; ")));
    } else {
        reg->clearStatus(FeatureRegistry::GlobalShortcuts);
    }
}

bool GlobalShortcutFilter::nativeEventFilter(const QByteArray& eventType,
                                             void* message,
                                             qintptr* result)
{
    Q_UNUSED(eventType)
    Q_UNUSED(result)

    MSG* msg = static_cast<MSG*>(message);
    if (msg->message == WM_HOTKEY) {
        const quint32 keycode = HIWORD(msg->lParam);
        const quint32 modifiers = LOWORD(msg->lParam);
        auto* reg = FeatureRegistry::instance();
        if (reg->isAvailable(FeatureRegistry::ImgurUpload) &&
            VK_SNAPSHOT == keycode && MOD_SHIFT == modifiers) {
            Flameshot::instance()->history();
            return true;
        }
        if (VK_SNAPSHOT == keycode && 0 == modifiers) {
            Flameshot::instance()->requestCapture(
              CaptureRequest(CaptureRequest::GRAPHICAL_MODE));
            return true;
        }
    }
    return false;
}

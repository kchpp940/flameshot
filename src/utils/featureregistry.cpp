#include "featureregistry.h"
#include "utils/desktopinfo.h"

#include <QGuiApplication>

#if !(defined(Q_OS_MACOS) || defined(Q_OS_WIN))
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#endif

#include <QSystemTrayIcon>

FeatureRegistry* FeatureRegistry::instance()
{
    static FeatureRegistry reg;
    return &reg;
}

FeatureRegistry::FeatureRegistry()
{
    initCompileTimeFlags();
    detectRuntimeCapabilities();
}

void FeatureRegistry::initCompileTimeFlags()
{
    using F = Feature;
    using S = Status;

    m_features[F::PlatformWayland] = {
        QStringLiteral("Wayland"),
        QStringLiteral("Wayland display server protocol"),
        S::PlatformNA,
        {}
    };

    m_features[F::PlatformX11] = {
        QStringLiteral("X11"),
        QStringLiteral("X11 display server protocol"),
        S::PlatformNA,
        {}
    };

    m_features[F::DBus] = {
        QStringLiteral("D-Bus"),
        QStringLiteral("D-Bus inter-process communication"),
#if !(defined(Q_OS_MACOS) || defined(Q_OS_WIN))
        S::Disabled,
        {}
#else
        S::CompiledOut,
        QObject::tr("D-Bus is not available on this platform")
#endif
    };

    m_features[F::Notifications] = {
        QStringLiteral("Notifications"),
        QStringLiteral("Desktop notification service"),
        S::Disabled,
        {}
    };

    m_features[F::SystemTray] = {
        QStringLiteral("System Tray"),
        QStringLiteral("System tray icon"),
        S::Disabled,
        {}
    };

    m_features[F::ImgurUpload] = {
        QStringLiteral("Imgur Upload"),
        QStringLiteral("Upload screenshots to Imgur"),
#ifdef ENABLE_IMGUR
        S::Available,
        {}
#else
        S::CompiledOut,
        QObject::tr("Imgur upload was disabled at compile time "
                     "(rebuild with -DENABLE_IMGUR=ON)")
#endif
    };

    m_features[F::GlobalShortcuts] = {
        QStringLiteral("Global Shortcuts"),
        QStringLiteral("System-wide keyboard shortcuts"),
#if defined(Q_OS_MACOS) || defined(Q_OS_WIN)
        S::Available,
        {}
#else
        S::CompiledOut,
        QObject::tr("Global shortcuts are not supported on Linux; "
                     "configure shortcuts through your desktop environment")
#endif
    };

    m_features[F::UpdateChecker] = {
        QStringLiteral("Update Checker"),
        QStringLiteral("Automatic check for application updates"),
#if !defined(DISABLE_UPDATE_CHECKER)
        S::Available,
        {}
#else
        S::CompiledOut,
        QObject::tr("Update checker was disabled at compile time")
#endif
    };
}

void FeatureRegistry::detectRuntimeCapabilities()
{
    using F = Feature;
    using S = Status;

#if !(defined(Q_OS_MACOS) || defined(Q_OS_WIN))
    DesktopInfo desktopInfo;
    bool isWayland = desktopInfo.waylandDetected();

    if (isWayland) {
        m_features[F::PlatformWayland].status = S::Available;
        m_features[F::PlatformWayland].statusMessage.clear();
        m_features[F::PlatformX11].status = S::PlatformNA;
        m_features[F::PlatformX11].statusMessage =
          QObject::tr("Running under Wayland; X11 features are unavailable");
    } else {
        m_features[F::PlatformX11].status = S::Available;
        m_features[F::PlatformX11].statusMessage.clear();
        m_features[F::PlatformWayland].status = S::PlatformNA;
        m_features[F::PlatformWayland].statusMessage =
          QObject::tr("Running under X11; Wayland features are unavailable");
    }

    auto bus = QDBusConnection::sessionBus();
    if (bus.isConnected()) {
        m_features[F::DBus].status = S::Available;
        m_features[F::DBus].statusMessage.clear();
    } else {
        m_features[F::DBus].status = S::Disabled;
        m_features[F::DBus].statusMessage =
          QObject::tr("Cannot connect to D-Bus session bus");
    }

    auto* connectionInterface = bus.interface();
    auto notifService =
      QStringLiteral("org.freedesktop.Notifications");
    if (connectionInterface &&
        connectionInterface->isServiceRegistered(notifService)) {
        m_features[F::Notifications].status = S::Available;
        m_features[F::Notifications].statusMessage.clear();
    } else {
        m_features[F::Notifications].status = S::Disabled;
        m_features[F::Notifications].statusMessage =
          QObject::tr(
            "No D-Bus notification service found "
            "(org.freedesktop.Notifications)");
    }
#else
    m_features[F::PlatformWayland].status = S::PlatformNA;
    m_features[F::PlatformWayland].statusMessage =
      QObject::tr("Not applicable on this platform");
    m_features[F::PlatformX11].status = S::PlatformNA;
    m_features[F::PlatformX11].statusMessage =
      QObject::tr("Not applicable on this platform");

    m_features[F::Notifications].status = S::Available;
    m_features[F::Notifications].statusMessage.clear();
#endif

    if (QSystemTrayIcon::isSystemTrayAvailable()) {
        m_features[F::SystemTray].status = S::Available;
        m_features[F::SystemTray].statusMessage.clear();
    } else {
        m_features[F::SystemTray].status = S::Disabled;
        m_features[F::SystemTray].statusMessage =
          QObject::tr("System tray is not available on this desktop");
    }
}

FeatureRegistry::Status FeatureRegistry::status(Feature feature) const
{
    auto it = m_features.constFind(feature);
    if (it != m_features.constEnd()) {
        return it->status;
    }
    return Status::CompiledOut;
}

bool FeatureRegistry::isAvailable(Feature feature) const
{
    return status(feature) == Status::Available;
}

QString FeatureRegistry::name(Feature feature) const
{
    auto it = m_features.constFind(feature);
    if (it != m_features.constEnd()) {
        return it->name;
    }
    return {};
}

QString FeatureRegistry::description(Feature feature) const
{
    auto it = m_features.constFind(feature);
    if (it != m_features.constEnd()) {
        return it->description;
    }
    return {};
}

QString FeatureRegistry::statusMessage(Feature feature) const
{
    auto it = m_features.constFind(feature);
    if (it != m_features.constEnd()) {
        return it->statusMessage;
    }
    return {};
}

void FeatureRegistry::refreshRuntimeDetection()
{
    detectRuntimeCapabilities();
}

QString FeatureRegistry::featureReport() const
{
    QString report;
    for (int i = 0; i < FeatureCount; ++i) {
        auto f = static_cast<Feature>(i);
        auto it = m_features.constFind(f);
        if (it == m_features.constEnd()) {
            continue;
        }
        const auto& info = it.value();
        QString statusText;
        switch (info.status) {
            case Status::Available:
                statusText = QStringLiteral("available");
                break;
            case Status::Disabled:
                statusText = QStringLiteral("disabled");
                break;
            case Status::CompiledOut:
                statusText = QStringLiteral("compiled-out");
                break;
            case Status::PlatformNA:
                statusText = QStringLiteral("n/a");
                break;
        }
        report += QStringLiteral("%1: %2").arg(info.name, statusText);
        if (!info.statusMessage.isEmpty() &&
            info.status != Status::Available) {
            report += QStringLiteral(" (%1)").arg(info.statusMessage);
        }
        report += QLatin1Char('\n');
    }
    return report;
}

void FeatureRegistry::setStatus(Feature feature,
                                Status status,
                                const QString& message)
{
    auto it = m_features.find(feature);
    if (it != m_features.end()) {
        if (it->status == Status::CompiledOut ||
            it->status == Status::PlatformNA) {
            return;
        }
        if (it->status != status) {
            it->status = status;
            it->statusMessage = message;
            emit featureStatusChanged(feature, status);
        } else if (it->statusMessage != message) {
            it->statusMessage = message;
            emit featureStatusChanged(feature, status);
        }
    }
}

void FeatureRegistry::clearStatus(Feature feature)
{
    auto it = m_features.find(feature);
    if (it != m_features.end()) {
        if (it->status == Status::CompiledOut ||
            it->status == Status::PlatformNA) {
            return;
        }
        if (it->status != Status::Available || !it->statusMessage.isEmpty()) {
            it->status = Status::Available;
            it->statusMessage.clear();
            emit featureStatusChanged(feature, Status::Available);
        }
    }
}

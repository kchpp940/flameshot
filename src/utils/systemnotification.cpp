#include "systemnotification.h"
#include "utils/abstractlogger.h"
#include "utils/confighandler.h"
#include "utils/featureregistry.h"

#include <QApplication>
#include <QUrl>
#if !(defined(Q_OS_MACOS) || defined(Q_OS_WIN))
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusMessage>
#else
#include "core/flameshotdaemon.h"
#endif

#ifndef FLAMESHOT_ICON
#define FLAMESHOT_ICON "flameshot"
#endif

SystemNotification::SystemNotification(QObject* parent)
  : QObject(parent)
  , m_interface(nullptr)
{
#if !(defined(Q_OS_MACOS) || defined(Q_OS_WIN))
    if (!ConfigHandler().showDesktopNotification()) {
        return;
    }

    auto* reg = FeatureRegistry::instance();
    if (!reg->isAvailable(FeatureRegistry::Notifications)) {
        reg->setStatus(FeatureRegistry::Notifications,
                       FeatureRegistry::Disabled,
                       reg->statusMessage(FeatureRegistry::Notifications));
        AbstractLogger::warning(AbstractLogger::Stderr |
                                AbstractLogger::LogFile)
          << reg->statusMessage(FeatureRegistry::Notifications);
        return;
    }

    auto bus = QDBusConnection::sessionBus();
    auto* connectionInterface = bus.interface();

    auto service = QStringLiteral("org.freedesktop.Notifications");
    auto path = QStringLiteral("/org/freedesktop/Notifications");
    auto interface = QStringLiteral("org.freedesktop.Notifications");

    if (connectionInterface->isServiceRegistered(service)) {
        m_interface = new QDBusInterface(service, path, interface, bus, this);
        if (!m_interface->isValid()) {
            QString msg = tr("D-Bus notification interface is invalid");
            reg->setStatus(FeatureRegistry::Notifications,
                           FeatureRegistry::Disabled,
                           msg);
            AbstractLogger::warning() << msg;
            delete m_interface;
            m_interface = nullptr;
        } else {
            reg->clearStatus(FeatureRegistry::Notifications);
        }
    }
#endif
}

void SystemNotification::sendMessage(const QString& text,
                                     const QString& savePath)
{
    sendMessage(text, tr("Flameshot Info"), savePath);
}

void SystemNotification::sendMessage(const QString& text,
                                     const QString& title,
                                     const QString& savePath,
                                     const int timeout)
{
    if (!ConfigHandler().showDesktopNotification()) {
        return;
    }

#if defined(Q_OS_MACOS) || defined(Q_OS_WIN)
    QMetaObject::invokeMethod(
      this,
      [&]() {
          // The call is queued to avoid recursive static initialization of
          // Flameshot and ConfigHandler.
          if (FlameshotDaemon::instance())
              FlameshotDaemon::instance()->sendTrayNotification(
                text, title, timeout);
      },
      Qt::QueuedConnection);
#else
    if (nullptr != m_interface && m_interface->isValid()) {
        QList<QVariant> args;
        QVariantMap hintsMap;
        if (!savePath.isEmpty()) {
            QUrl fullPath = QUrl::fromLocalFile(savePath);
            // allows the notification to be dragged and dropped
            hintsMap[QStringLiteral("x-kde-urls")] =
              QStringList({ fullPath.toString() });
        }

        args << (qAppName())                 // appname
             << static_cast<unsigned int>(0) // id
             << FLAMESHOT_ICON               // icon
             << title                        // summary
             << text                         // body
             << QStringList()                // actions
             << hintsMap                     // hints
             << timeout;                     // timeout
        QDBusMessage reply = m_interface->callWithArgumentList(
          QDBus::AutoDetect, QStringLiteral("Notify"), args);
        if (reply.type() == QDBusMessage::ErrorMessage) {
            auto* reg = FeatureRegistry::instance();
            QString msg = tr("D-Bus notification failed: %1")
                            .arg(reply.errorMessage());
            reg->setStatus(FeatureRegistry::Notifications,
                           FeatureRegistry::Disabled,
                           msg);
            AbstractLogger::warning() << msg;
        } else {
            auto* reg = FeatureRegistry::instance();
            reg->clearStatus(FeatureRegistry::Notifications);
        }
    }
#endif
}

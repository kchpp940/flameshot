// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#ifdef USE_KDSINGLEAPPLICATION
#include <kdsingleapplication.h>
#ifdef Q_OS_UNIX
#include "core/signaldaemon.h"
#include <csignal>
#endif
#endif

#include "cli/commandlineparser.h"
#include "config/cacheutils.h"
#include "config/styleoverride.h"
#include "core/capturerequest.h"
#include "core/flameshot.h"
#include "core/flameshotdaemon.h"
#include "utils/abstractlogger.h"
#include "utils/confighandler.h"
#include "utils/filenamehandler.h"
#include "utils/pathinfo.h"
#include "utils/resourcelocator.h"
#include "utils/valuehandler.h"

#if !(defined(Q_OS_MACOS) || defined(Q_OS_WIN))
#include "core/flameshotdbusadapter.h"
#include <QDBusConnection>
#include <QDBusMessage>
#endif

#include <QApplication>
#include <QDir>
#include <QProcessEnvironment>
#include <QLibraryInfo>
#include <QSharedMemory>
#include <QTimer>
#include <QTranslator>

// Required for saving button list QList<CaptureTool::Type>
Q_DECLARE_METATYPE(QList<int>)

#if defined(USE_KDSINGLEAPPLICATION) && defined(Q_OS_UNIX)
static int setup_unix_signal_handlers()
{
    struct sigaction sint, term;

    sint.sa_handler = SignalDaemon::intSignalHandler;
    sigemptyset(&sint.sa_mask);
    sint.sa_flags = 0;
    sint.sa_flags |= SA_RESTART;

    if (sigaction(SIGINT, &sint, 0))
        return 1;

    term.sa_handler = SignalDaemon::termSignalHandler;
    sigemptyset(&term.sa_mask);
    term.sa_flags = 0;
    term.sa_flags |= SA_RESTART;

    if (sigaction(SIGTERM, &term, 0))
        return 2;

    return 0;
}
#endif

int requestCaptureAndWait(const CaptureRequest& req)
{
    Flameshot* flameshot = Flameshot::instance();
    flameshot->requestCapture(req);
    QObject::connect(flameshot, &Flameshot::captureTaken, [&](const QPixmap&) {
#if defined(Q_OS_MACOS)
        // Only useful on MacOS because each instance hosts its own widgets
        if (!FlameshotDaemon::isThisInstanceHostingWidgets()) {
            qApp->exit(0);
        }
#else
        // if this instance is not daemon, make sure it exit after caputre finish
        if (FlameshotDaemon::instance() == nullptr && !Flameshot::instance()->haveExternalWidget()) {
            qApp->exit(E_OK);
        }
#endif
    });
    QObject::connect(flameshot, &Flameshot::captureFailed, []() {
        AbstractLogger::Target logTarget = static_cast<AbstractLogger::Target>(
          ConfigHandler().showAbortNotification()
            ? AbstractLogger::Target::Default
            : AbstractLogger::Target::Default &
                ~AbstractLogger::Target::Notification);
        AbstractLogger::info(logTarget) << "Screenshot aborted.";
        qApp->exit(E_ABORTED);
    });
    return qApp->exec();
}

QSharedMemory* guiMutexLock()
{
    QString key = "org.flameshot.Flameshot-" APP_VERSION;
    auto* shm = new QSharedMemory(key);
#ifdef Q_OS_UNIX
    // Destroy shared memory if the last instance crashed on Unix
    shm->attach();
    delete shm;
    shm = new QSharedMemory(key);
#endif
    if (!shm->create(1)) {
        delete shm;
        return nullptr;
    }
    return shm;
}

void configureTranslation(QTranslator& translator, QTranslator& qtTranslator)
{
    bool foundTranslation;
    // Configure translations
    for (const QString& path : ResourceLocator::translationsPaths()) {
        if (ConfigHandler().uiLanguage() == QStringLiteral("auto")) {
            // Load language, which was detected from the system
            foundTranslation =
              translator.load(QLocale(),
                              QStringLiteral("Internationalization"),
                              QStringLiteral("_"),
                              path);
        } else {
            // Load language from settings
            foundTranslation =
              translator.load(QStringLiteral("Internationalization_") +
                                ConfigHandler().uiLanguage(),
                              path);
        }
        if (foundTranslation) {
            break;
        }
    }
    if (!foundTranslation) {
        if (ConfigHandler().uiLanguage() == QStringLiteral("auto")) {
            QLocale l;
            qWarning() << QStringLiteral(
                            "No Flameshot translation found for %1")
                            .arg(l.uiLanguages().join(", "));
        } else {
            qWarning() << QStringLiteral(
                            "No Flameshot translation found for %1")
                            .arg(ConfigHandler().uiLanguage());
        }
    }

    if (ConfigHandler().uiLanguage() == QStringLiteral("auto")) {
        foundTranslation =
          qtTranslator.load(QLocale::system(),
                            "qt",
                            "_",
                            QLibraryInfo::path(QLibraryInfo::TranslationsPath));
    } else {
        foundTranslation = qtTranslator.load(
          QStringLiteral("qt_") + ConfigHandler().uiLanguage(),

          QLibraryInfo::path(QLibraryInfo::TranslationsPath));
    }
    if (!foundTranslation) {
        if (ConfigHandler().uiLanguage() == QStringLiteral("auto")) {
            qWarning() << QStringLiteral("No Qt translation found for %1")
                            .arg(QLocale::languageToString(
                              QLocale::system().language()));
        } else {
            qWarning() << QStringLiteral("No Qt translation found for %1")
                            .arg(ConfigHandler().uiLanguage());
        }
    }

    qApp->installTranslator(&translator);
    qApp->installTranslator(&qtTranslator);
}

void configureApp(bool gui, QTranslator& translator, QTranslator& qtTranslator)
{
    if (gui) {
#if defined(Q_OS_WIN) && QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
        QApplication::setStyle("Fusion"); // Supports dark scheme on Win 10/11
#else
        QApplication::setStyle(new StyleOverride);
#endif
    }

    auto app = QCoreApplication::instance();
    app->setAttribute(Qt::AA_DontCreateNativeWidgetSiblings, true);
    configureTranslation(translator, qtTranslator);
}

// TODO find a way so we don't have to do this
/// Recreate the application as a QApplication
void reinitializeAsQApplication(int& argc,
                                char* argv[],
                                QTranslator& translator,
                                QTranslator& qtTranslator)
{
    delete QCoreApplication::instance();
    new QApplication(argc, argv);
    configureApp(true, translator, qtTranslator);
}

int main(int argc, char* argv[])
{

    QTranslator translator, qtTranslator;

    // Required for saving button list QList<CaptureTool::Type>
    qRegisterMetaType<QList<int>>();

    QCoreApplication::setApplicationVersion(APP_VERSION);
    QCoreApplication::setApplicationName(QStringLiteral("flameshot"));
    QCoreApplication::setOrganizationName(QStringLiteral("flameshot"));

    // no arguments, just launch Flameshot
    if (argc == 1) {
        QApplication app(argc, argv);
        configureTranslation(translator, qtTranslator);

#ifdef USE_KDSINGLEAPPLICATION
#ifdef Q_OS_UNIX
        setup_unix_signal_handlers();
        auto signalDaemon = SignalDaemon();
#endif
        auto kdsa =
          KDSingleApplication(QStringLiteral("org.flameshot.Flameshot"));

        if (!kdsa.isPrimaryInstance() &&
            !ConfigHandler().allowMultipleGuiInstances()) {
            return 0; // Quit
        }
#endif

        configureApp(true, translator, qtTranslator);
        auto c = Flameshot::instance();
        FlameshotDaemon::start();

#if defined(USE_KDSINGLEAPPLICATION) &&                                        \
  (defined(Q_OS_MACOS) || defined(Q_OS_WIN))
        if (kdsa.isPrimaryInstance()) {
            QObject::connect(
              &kdsa,
              &KDSingleApplication::messageReceived,
              FlameshotDaemon::instance(),
              &FlameshotDaemon::messageReceivedFromSecondaryInstance);
        }
#endif

#if !(defined(Q_OS_MACOS) || defined(Q_OS_WIN))
        new FlameshotDBusAdapter(c);
        QDBusConnection dbus = QDBusConnection::sessionBus();
        if (!dbus.isConnected()) {
            AbstractLogger::error()
              << QObject::tr("Unable to connect via DBus");
        }
        dbus.registerObject(QStringLiteral("/"), c);
        dbus.registerService(QStringLiteral("org.flameshot.Flameshot"));
#endif
        return qApp->exec();
    }

    /*--------------|
     * CLI parsing  |
     * ------------*/
    new QCoreApplication(argc, argv);
    configureApp(false, translator, qtTranslator);

    CommandLineParser parser;
    // Add description
    parser.setDescription(
      QObject::tr("Powerful yet simple to use screenshot software."));
    parser.setGeneralErrorMessage(QObject::tr("See") + " flameshot --help.");
    // Arguments
    CommandArgument fullArgument(
      QStringLiteral("full"),
      QObject::tr("Capture screenshot of all monitors at the same time."));
    CommandArgument launcherArgument(QStringLiteral("launcher"),
                                     QObject::tr("Open the capture launcher."));
    CommandArgument guiArgument(
      QStringLiteral("gui"),
      QObject::tr("Start a manual capture in GUI mode."));
    CommandArgument configArgument(QStringLiteral("config"),
                                   QObject::tr("Configure") + " flameshot.");
    CommandArgument screenArgument(
      QStringLiteral("screen"),
      QObject::tr("Capture a screenshot of the specified monitor."));
    CommandArgument resourcesArgument(
      QStringLiteral("resources"),
      QObject::tr("Validate resource paths and report missing assets."));

    // Options
    CommandOption pathOption(
      { "p", "path" },
      QObject::tr("Existing directory or new file to save to"),
      QStringLiteral("path"));
    CommandOption clipboardOption(
      { "c", "clipboard" }, QObject::tr("Save the capture to the clipboard"));
    CommandOption pinOption("pin",
                            QObject::tr("Pin the capture to the screen"));
    CommandOption delayOption({ "d", "delay" },
                              QObject::tr("Delay time in milliseconds"),
                              QStringLiteral("milliseconds"));

    CommandOption useLastRegionOption(
      "last-region",
      QObject::tr("Repeat screenshot with previously selected region"));

    CommandOption regionOption("region",
                               QObject::tr("Screenshot region to select"),
                               QStringLiteral("WxH+X+Y or string"));
    CommandOption filenameOption({ "f", "filename" },
                                 QObject::tr("Set the filename pattern"),
                                 QStringLiteral("pattern"));
    CommandOption acceptOnSelectOption(
      { "s", "accept-on-select" },
      QObject::tr("Accept capture as soon as a selection is made"));
    CommandOption trayOption({ "t", "trayicon" },
                             QObject::tr("Enable or disable the trayicon"),
                             QStringLiteral("bool"));
    CommandOption autostartOption(
      { "a", "autostart" },
      QObject::tr("Enable or disable run at startup"),
      QStringLiteral("bool"));
    CommandOption notificationOption(
      { "n", "notifications" },
      QObject::tr("Enable or disable the notifications"),
      QStringLiteral("bool"));
    CommandOption checkOption(
      "check", QObject::tr("Check the configuration for errors"));
    CommandOption showHelpOption(
      { "s", "showhelp" },
      QObject::tr("Show the help message in the capture mode"),
      QStringLiteral("bool"));
    CommandOption mainColorOption({ "m", "maincolor" },
                                  QObject::tr("Define the main UI color"),
                                  QStringLiteral("color-code"));
    CommandOption contrastColorOption(
      { "k", "contrastcolor" },
      QObject::tr("Define the contrast UI color"),
      QStringLiteral("color-code"));
    CommandOption rawImageOption({ "r", "raw" },
                                 QObject::tr("Print raw PNG capture"));
    CommandOption selectionOption(
      { "g", "print-geometry" },
      QObject::tr("Print geometry of the selection in the format WxH+X+Y. Does "
                  "nothing if raw is specified"));
    CommandOption screenNumberOption(
      { "n", "number" },
      QObject::tr("Define the screen to capture (starting from 0)") + ",\n" +
        QObject::tr("default: screen containing the cursor"),
      QObject::tr("Screen number"),
      QStringLiteral("-1"));
    CommandOption editOption(
      { "e", "edit" },
      QObject::tr("Interactively select and edit the screenshot region"));
    CommandOption resourcesRootOption(
      "root",
      QObject::tr("Override data root directory for resource validation"),
      QStringLiteral("path"));
    CommandOption resourcesPrefixOption(
      "prefix",
      QObject::tr("Use install prefix for resource validation"),
      QStringLiteral("path"));
    CommandOption resourcesAppdirOption(
      "appdir",
      QObject::tr("Use AppDir for AppImage-style resource validation"),
      QStringLiteral("path"));
    CommandOption resourcesStrictOption(
      "strict",
      QObject::tr("Disable QRC fallback - require all files on filesystem"));
    CommandOption resourcesCreateDevFixtureOption(
      "create-dev-fixture",
      QObject::tr("Create development-style fixture directory at given path"),
      QStringLiteral("path"));
    CommandOption resourcesCreateInstallFixtureOption(
      "create-install-fixture",
      QObject::tr("Create install-prefix-style fixture directory at given path"),
      QStringLiteral("path"));
    CommandOption resourcesCreateAppdirFixtureOption(
      "create-appdir-fixture",
      QObject::tr("Create AppDir-style fixture directory at given path"),
      QStringLiteral("path"));
    CommandOption resourcesEnvOption(
      "env",
      QObject::tr("Test specific environment type (Development|Installed|Portable|AppImage)"),
      QStringLiteral("type"));

    // Add checkers
    auto colorChecker = [](const QString& colorCode) -> bool {
        QColor parsedColor(colorCode);
        return parsedColor.isValid() && parsedColor.alphaF() == 1.0;
    };
    QString colorErr =
      QObject::tr("Invalid color, "
                  "this flag supports the following formats:\n"
                  "- #RGB (each of R, G, and B is a single hex digit)\n"
                  "- #RRGGBB\n- #RRRGGGBBB\n"
                  "- #RRRRGGGGBBBB\n"
                  "- Named colors like 'blue' or 'red'\n"
                  "You may need to escape the '#' sign as in '\\#FFF'");

    const QString delayErr =
      QObject::tr("Invalid delay, it must be a number greater than 0");
    const QString numberErr =
      QObject::tr("Invalid screen number, it must be non negative");
    const QString regionErr = QObject::tr(
      "Invalid region, use 'WxH+X+Y' or 'all' or 'screen0/screen1/...'.");
    auto numericChecker = [](const QString& delayValue) -> bool {
        bool ok;
        int value = delayValue.toInt(&ok);
        return ok && value >= 0;
    };
    auto regionChecker = [](const QString& region) -> bool {
        Region valueHandler;
        return valueHandler.check(region);
    };

    const QString pathErr =
      QObject::tr("Invalid path, must be an existing directory or a new file "
                  "in an existing directory");
    auto pathChecker = [pathErr](const QString& pathValue) -> bool {
        QFileInfo fileInfo(pathValue);
        if (fileInfo.isDir() || fileInfo.dir().exists()) {
            return true;
        } else {
            AbstractLogger::error() << QObject::tr(pathErr.toLatin1().data());
            return false;
        }
    };

    const QString booleanErr =
      QObject::tr("Invalid value, it must be defined as 'true' or 'false'");
    auto booleanChecker = [](const QString& value) -> bool {
        return value == QLatin1String("true") ||
               value == QLatin1String("false");
    };

    contrastColorOption.addChecker(colorChecker, colorErr);
    mainColorOption.addChecker(colorChecker, colorErr);
    delayOption.addChecker(numericChecker, delayErr);
    regionOption.addChecker(regionChecker, regionErr);
    useLastRegionOption.addChecker(booleanChecker, booleanErr);
    pathOption.addChecker(pathChecker, pathErr);
    trayOption.addChecker(booleanChecker, booleanErr);
    autostartOption.addChecker(booleanChecker, booleanErr);
    notificationOption.addChecker(booleanChecker, booleanErr);
    showHelpOption.addChecker(booleanChecker, booleanErr);
    screenNumberOption.addChecker(numericChecker, numberErr);

    // Relationships
    parser.AddArgument(guiArgument);
    parser.AddArgument(screenArgument);
    parser.AddArgument(fullArgument);
    parser.AddArgument(launcherArgument);
    parser.AddArgument(configArgument);
    parser.AddArgument(resourcesArgument);
    auto helpOption = parser.addHelpOption();
    auto versionOption = parser.addVersionOption();
    parser.AddOptions({ pathOption,
                        clipboardOption,
                        delayOption,
                        regionOption,
                        useLastRegionOption,
                        rawImageOption,
                        selectionOption,
                        pinOption,
                        acceptOnSelectOption },
                      guiArgument);
    parser.AddOptions({ screenNumberOption,
                        editOption,
                        clipboardOption,
                        pathOption,
                        delayOption,
                        regionOption,
                        rawImageOption,
                        pinOption },
                      screenArgument);
    parser.AddOptions(
      { pathOption, clipboardOption, delayOption, rawImageOption },
      fullArgument);
    parser.AddOptions({ autostartOption,
                        notificationOption,
                        filenameOption,
                        trayOption,
                        showHelpOption,
                        mainColorOption,
                        contrastColorOption,
                        checkOption },
                      configArgument);
    parser.AddOptions({ resourcesRootOption,
                        resourcesPrefixOption,
                        resourcesAppdirOption,
                        resourcesStrictOption,
                        resourcesCreateDevFixtureOption,
                        resourcesCreateInstallFixtureOption,
                        resourcesCreateAppdirFixtureOption,
                        resourcesEnvOption },
                      resourcesArgument);
    // Parse
    if (!parser.parse(qApp->arguments())) {
        goto finish;
    }

    // PROCESS DATA
    //--------------
    Flameshot::setOrigin(Flameshot::CLI);
    if (parser.isSet(helpOption) || parser.isSet(versionOption)) {
    } else if (parser.isSet(launcherArgument)) { // LAUNCHER
        reinitializeAsQApplication(argc, argv, translator, qtTranslator);
        Flameshot* flameshot = Flameshot::instance();
        flameshot->launcher();
        qApp->exec();
    } else if (parser.isSet(guiArgument)) { // GUI
        reinitializeAsQApplication(argc, argv, translator, qtTranslator);

        // Prevent multiple instances of 'flameshot gui' from running if not
        // configured to do so.
        if (!ConfigHandler().allowMultipleGuiInstances()) {
            auto* mutex = guiMutexLock();
            if (!mutex) {
                return 1;
            }
            QObject::connect(
              qApp, &QCoreApplication::aboutToQuit, qApp, [mutex]() {
                  mutex->detach();
                  delete mutex;
              });
        }

        // Option values
        QString path = parser.value(pathOption);
        if (!path.isEmpty()) {
            path = QDir(path).absolutePath();
        }
        int delay = parser.value(delayOption).toInt();
        QString region = parser.value(regionOption);
        bool useLastRegion = parser.isSet(useLastRegionOption);
        bool clipboard = parser.isSet(clipboardOption);
        bool raw = parser.isSet(rawImageOption);
        bool printGeometry = parser.isSet(selectionOption);
        bool pin = parser.isSet(pinOption);
        bool acceptOnSelect = parser.isSet(acceptOnSelectOption);
        CaptureRequest req(CaptureRequest::GRAPHICAL_MODE, delay, path);
        if (!region.isEmpty()) {
            auto selectionRegion = Region().value(region).toRect();
            req.setInitialSelection(selectionRegion);
        } else if (useLastRegion) {
            req.setInitialSelection(getLastRegion());
        }
        if (clipboard) {
            req.addTask(CaptureRequest::COPY);
        }
        if (raw) {
            req.addTask(CaptureRequest::PRINT_RAW);
        }
        if (!path.isEmpty()) {
            req.addSaveTask(path);
        }
        if (printGeometry) {
            req.addTask(CaptureRequest::PRINT_GEOMETRY);
        }
        if (pin) {
            req.addTask(CaptureRequest::PIN);
        }
        if (acceptOnSelect) {
            req.addTask(CaptureRequest::ACCEPT_ON_SELECT);
            if (!clipboard && !raw && path.isEmpty() && !printGeometry &&
                !pin) {
                req.addSaveTask();
            }
        }
        int guiExitCode = requestCaptureAndWait(req);
        delete qApp;
        return guiExitCode;
    } else if (parser.isSet(fullArgument)) { // FULL
        reinitializeAsQApplication(argc, argv, translator, qtTranslator);

        // Option values
        QString path = parser.value(pathOption);
        if (!path.isEmpty()) {
            path = QDir(path).absolutePath();
        }
        int delay = parser.value(delayOption).toInt();
        bool clipboard = parser.isSet(clipboardOption);
        bool raw = parser.isSet(rawImageOption);

        CaptureRequest req(CaptureRequest::FULLSCREEN_MODE, delay);
        if (clipboard) {
            req.addTask(CaptureRequest::COPY);
        }
        if (!path.isEmpty()) {
            req.addSaveTask(path);
        }
        if (raw) {
            req.addTask(CaptureRequest::PRINT_RAW);
        }
        if (!clipboard && path.isEmpty() && !raw) {
            req.addSaveTask();
        }
        {
            int fullExitCode = requestCaptureAndWait(req);
            delete qApp;
            return fullExitCode;
        }
    } else if (parser.isSet(screenArgument)) { // SCREEN
        reinitializeAsQApplication(argc, argv, translator, qtTranslator);

        QString numberStr = parser.value(screenNumberOption);
        // Option values
        int screenNumber =
          numberStr.startsWith(QLatin1String("-")) ? -1 : numberStr.toInt();
        QString path = parser.value(pathOption);
        if (!path.isEmpty()) {
            path = QDir(path).absolutePath();
        }
        int delay = parser.value(delayOption).toInt();
        QString region = parser.value(regionOption);
        bool clipboard = parser.isSet(clipboardOption);
        bool raw = parser.isSet(rawImageOption);
        bool pin = parser.isSet(pinOption);
        bool edit = parser.isSet(editOption);

        CaptureRequest req(CaptureRequest::SCREEN_MODE, delay, screenNumber);
        if (edit) {
            req = CaptureRequest(CaptureRequest::GRAPHICAL_MODE, delay);
            if (screenNumber >= 0) {
                req.setSelectedMonitor(screenNumber);
            }
        }

        if (!region.isEmpty()) {
            if (region.startsWith("screen")) {
                AbstractLogger::error()
                  << "The 'screen' command does not support "
                     "'--region screen<N>'.\n"
                     "See flameshot --help.\n";
                exit(1);
            }
            req.setInitialSelection(Region().value(region).toRect());
        }
        if (clipboard) {
            req.addTask(CaptureRequest::COPY);
        }
        if (raw) {
            req.addTask(CaptureRequest::PRINT_RAW);
        }
        if (!path.isEmpty()) {
            req.addSaveTask(path);
        }
        if (pin) {
            req.addTask(CaptureRequest::PIN);
        }

        if (!edit && !clipboard && !raw && path.isEmpty() && !pin) {
            req.addSaveTask();
        }

        {
            int screenExitCode = requestCaptureAndWait(req);
            delete qApp;
            return screenExitCode;
        }
    } else if (parser.isSet(configArgument)) { // CONFIG
        bool autostart = parser.isSet(autostartOption);
        bool notification = parser.isSet(notificationOption);
        bool filename = parser.isSet(filenameOption);
        bool tray = parser.isSet(trayOption);
        bool mainColor = parser.isSet(mainColorOption);
        bool contrastColor = parser.isSet(contrastColorOption);
        bool check = parser.isSet(checkOption);
        bool someFlagSet = (autostart || notification || filename || tray ||
                            mainColor || contrastColor || check);
        if (check) {
            AbstractLogger err = AbstractLogger::error(AbstractLogger::Stderr);
            bool ok = ConfigHandler().checkForErrors(&err);
            if (ok) {
                AbstractLogger::info()
                  << QStringLiteral("No errors detected.\n");
                goto finish;
            } else {
                return 1;
            }
        }
        if (!someFlagSet) {
            // Open gui when no options are given
            reinitializeAsQApplication(argc, argv, translator, qtTranslator);
            QObject::connect(
              qApp, &QApplication::lastWindowClosed, qApp, &QApplication::quit);
            Flameshot::instance()->config();
            qApp->exec();
        } else {
            ConfigHandler config;

            if (autostart) {
                config.setStartupLaunch(parser.value(autostartOption) ==
                                        "true");
            }
            if (notification) {
                config.setShowDesktopNotification(
                  parser.value(notificationOption) == "true");
            }
            if (filename) {
                QString newFilename(parser.value(filenameOption));
                config.setFilenamePattern(newFilename);
                FileNameHandler fh;
                QTextStream(stdout)
                  << QStringLiteral("The new pattern is '%1'\n"
                                    "Parsed pattern example: %2\n")
                       .arg(newFilename, fh.parsedPattern());
            }
            if (tray) {
                config.setDisabledTrayIcon(parser.value(trayOption) == "false");
            }
            if (mainColor) {
                // TODO use value handler
                QString colorCode = parser.value(mainColorOption);
                QColor parsedColor(colorCode);
                config.setUiColor(parsedColor);
            }
            if (contrastColor) {
                QString colorCode = parser.value(contrastColorOption);
                QColor parsedColor(colorCode);
                config.setContrastUiColor(parsedColor);
            }
        }
    } else if (parser.isSet(resourcesArgument)) { // RESOURCES VALIDATION
        reinitializeAsQApplication(argc, argv, translator, qtTranslator);
        QTextStream out(stdout);

        // Helper function to get source data root
        auto getSourceDataRoot = [&]() -> QString {
            QString binDir = QFileInfo(qApp->applicationDirPath()).absoluteFilePath();
            QStringList possiblePaths = {
                "../../../../../../../data",   // 6 levels
                "../../../../../../data",      // 5 levels
                "../../../../../data",         // 4 levels
                "../../../../data",            // 3 levels
                "../../../data",               // 2 levels
                "../../data",                  // 1 level
                "../data"
            };
            for (const QString& relPath : possiblePaths) {
                QFileInfo fi(binDir + "/" + relPath);
                if (fi.exists() && fi.isDir()) {
                    return fi.absoluteFilePath();
                }
            }
            // Also try relative to CWD
            QFileInfo fiCwd("data");
            if (fiCwd.exists() && fiCwd.isDir()) {
                return fiCwd.absoluteFilePath();
            }
            QFileInfo fiCwd2("../data");
            if (fiCwd2.exists() && fiCwd2.isDir()) {
                return fiCwd2.absoluteFilePath();
            }
            // Try environment variable
            QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
            if (env.contains(QStringLiteral("FLAMESHOT_SOURCE_DATA"))) {
                return env.value(QStringLiteral("FLAMESHOT_SOURCE_DATA"));
            }
            return QString();
        };

        // Helper function to copy resource files to target directory
        auto copyResourceFiles = [&](const QString& targetRoot,
                                     const QString& flameshotSubdir) -> bool {
            QString sourceDataRoot = getSourceDataRoot();
            if (sourceDataRoot.isEmpty()) {
                out << "Warning: Could not find source data directory\n";
                return false;
            }
            out << QString("Copying from: %1\n").arg(sourceDataRoot);
            QDir srcDir(sourceDataRoot);
            QDir targetDir(targetRoot);

            // Create directory structure under flameshotSubdir
            QStringList dirsToCreate = {
                flameshotSubdir + "/translations",
                flameshotSubdir + "/img/app",
                flameshotSubdir + "/img/material/white",
                flameshotSubdir + "/img/material/black",
                flameshotSubdir + "/styles"
            };
            for (const QString& d : dirsToCreate) {
                targetDir.mkpath(d);
            }

            // Copy icon files
            QStringList icons = { "accept.svg", "close.svg", "copy.svg",
                                  "exit.svg", "pencil.svg", "pin.svg",
                                  "redo-variant.svg", "undo-variant.svg",
                                  "content-save.svg", "line.svg",
                                  "square.svg", "square-outline.svg",
                                  "circle-outline.svg", "arrow-bottom-left.svg",
                                  "marker.svg", "text.svg", "cursor-move.svg",
                                  "open_with.svg", "cloud-upload.svg",
                                  "invert.svg", "circlecount-outline.svg",
                                  "pixelate.svg", "plus.svg", "minus.svg" };
            for (const QString& icon : icons) {
                QString whiteSrc = srcDir.absoluteFilePath("img/material/white/" + icon);
                QString whiteDst = targetDir.absoluteFilePath(flameshotSubdir + "/img/material/white/" + icon);
                if (QFile::exists(whiteSrc)) {
                    QFile::copy(whiteSrc, whiteDst);
                }
                QString blackSrc = srcDir.absoluteFilePath("img/material/black/" + icon);
                QString blackDst = targetDir.absoluteFilePath(flameshotSubdir + "/img/material/black/" + icon);
                if (QFile::exists(blackSrc)) {
                    QFile::copy(blackSrc, blackDst);
                }
            }

            // Copy app icons
            QStringList appIcons = { "flameshot.svg", "flameshot.png",
                                     "flameshot.monochrome.svg",
                                     "flameshot.monochrome.png",
                                     "keyboard.svg" };
            for (const QString& icon : appIcons) {
                QString src = srcDir.absoluteFilePath("img/app/" + icon);
                QString dst = targetDir.absoluteFilePath(flameshotSubdir + "/img/app/" + icon);
                if (QFile::exists(src)) {
                    QFile::copy(src, dst);
                }
            }

            // Copy example ini from source root
            QString srcRoot = QDir(sourceDataRoot).absoluteFilePath("..");
            QString iniSrc = QDir(srcRoot).absoluteFilePath("flameshot.example.ini");
            QString iniDst = targetDir.absoluteFilePath(flameshotSubdir + "/flameshot.example.ini");
            if (QFile::exists(iniSrc)) {
                QFile::copy(iniSrc, iniDst);
            }

            // Create a dummy translation file
            QFile dummyTr(targetDir.absoluteFilePath(flameshotSubdir + "/translations/flameshot_en_US.qm"));
            if (dummyTr.open(QIODevice::WriteOnly)) {
                dummyTr.write("\x3c\xb8\x64\xa1\x00\x00\x00\x02\x00\x00\x00\x01\x00\x00\x00\x00", 16);
                dummyTr.close();
            }

            return true;
        };

        // Handle --create-dev-fixture
        if (parser.isSet(resourcesCreateDevFixtureOption)) {
            QString fixturePath = parser.value(resourcesCreateDevFixtureOption);
            out << "=== Creating Development Fixture ===\n\n";
            out << QString("Target: %1\n\n").arg(fixturePath);

            QDir dir(fixturePath);
            if (!dir.exists()) {
                dir.mkpath(".");
            }

            // Dev layout: <root>/flameshot/
            if (copyResourceFiles(fixturePath, "flameshot")) {
                out << "\nDev fixture created successfully!\n";
                out << QString("Run with: flameshot resources --root %1/flameshot --strict --env Development\n")
                           .arg(fixturePath);
            }
            delete qApp;
            return 0;
        }

        // Handle --create-install-fixture
        if (parser.isSet(resourcesCreateInstallFixtureOption)) {
            QString prefixPath = parser.value(resourcesCreateInstallFixtureOption);
            out << "=== Creating Install Prefix Fixture ===\n\n";
            out << QString("Prefix: %1\n\n").arg(prefixPath);

            QDir dir(prefixPath);
            if (!dir.exists()) {
                dir.mkpath(".");
            }

            // Install layout: <prefix>/share/flameshot/
            if (copyResourceFiles(prefixPath, "share/flameshot")) {
                // Also create desktop integration files in their standard locations
                dir.mkpath("share/applications");
                dir.mkpath("share/dbus-1/services");
                dir.mkpath("share/metainfo");
                dir.mkpath("share/icons/hicolor/scalable/apps");

                // Create dummy desktop file
                QFile desktopFile(dir.absoluteFilePath("share/applications/org.flameshot.Flameshot.desktop"));
                if (desktopFile.open(QIODevice::WriteOnly)) {
                    desktopFile.write("[Desktop Entry]\nType=Application\nName=Flameshot\nExec=flameshot\nIcon=flameshot\n");
                    desktopFile.close();
                }

                // Create dummy DBus service file
                QFile dbusFile(dir.absoluteFilePath("share/dbus-1/services/org.flameshot.Flameshot.service"));
                if (dbusFile.open(QIODevice::WriteOnly)) {
                    dbusFile.write("[D-BUS Service]\nName=org.flameshot.Flameshot\nExec=flameshot\n");
                    dbusFile.close();
                }

                // Create dummy metainfo file
                QFile metainfoFile(dir.absoluteFilePath("share/metainfo/org.flameshot.Flameshot.metainfo.xml"));
                if (metainfoFile.open(QIODevice::WriteOnly)) {
                    metainfoFile.write("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<component type=\"desktop-application\">\n  <id>org.flameshot.Flameshot</id>\n</component>\n");
                    metainfoFile.close();
                }

                out << "\nInstall prefix fixture created successfully!\n";
                out << QString("Run with: flameshot resources --prefix %1 --strict --env Installed\n")
                           .arg(prefixPath);
            }
            delete qApp;
            return 0;
        }

        // Handle --create-appdir-fixture
        if (parser.isSet(resourcesCreateAppdirFixtureOption)) {
            QString appdirPath = parser.value(resourcesCreateAppdirFixtureOption);
            out << "=== Creating AppDir Fixture ===\n\n";
            out << QString("AppDir: %1\n\n").arg(appdirPath);

            QDir dir(appdirPath);
            if (!dir.exists()) {
                dir.mkpath(".");
            }

            // AppImage layout: <AppDir>/usr/share/flameshot/
            if (copyResourceFiles(appdirPath, "usr/share/flameshot")) {
                // Also create desktop integration files in their AppDir locations
                dir.mkpath("usr/share/applications");
                dir.mkpath("usr/share/dbus-1/services");
                dir.mkpath("usr/share/metainfo");
                dir.mkpath("usr/share/icons/hicolor/scalable/apps");

                // Create dummy desktop file
                QFile desktopFile(dir.absoluteFilePath("usr/share/applications/org.flameshot.Flameshot.desktop"));
                if (desktopFile.open(QIODevice::WriteOnly)) {
                    desktopFile.write("[Desktop Entry]\nType=Application\nName=Flameshot\nExec=flameshot\nIcon=flameshot\n");
                    desktopFile.close();
                }

                // Create dummy DBus service file
                QFile dbusFile(dir.absoluteFilePath("usr/share/dbus-1/services/org.flameshot.Flameshot.service"));
                if (dbusFile.open(QIODevice::WriteOnly)) {
                    dbusFile.write("[D-BUS Service]\nName=org.flameshot.Flameshot\nExec=flameshot\n");
                    dbusFile.close();
                }

                // Create dummy metainfo file
                QFile metainfoFile(dir.absoluteFilePath("usr/share/metainfo/org.flameshot.Flameshot.metainfo.xml"));
                if (metainfoFile.open(QIODevice::WriteOnly)) {
                    metainfoFile.write("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<component type=\"desktop-application\">\n  <id>org.flameshot.Flameshot</id>\n</component>\n");
                    metainfoFile.close();
                }

                // Create AppRun stub
                QFile appRunFile(dir.absoluteFilePath("AppRun"));
                if (appRunFile.open(QIODevice::WriteOnly)) {
                    appRunFile.write("#!/bin/sh\nexec \"$APPDIR/usr/bin/flameshot\" \"$@\"\n");
                    appRunFile.close();
                    appRunFile.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner |
                                             QFileDevice::ExeOwner | QFileDevice::ReadUser |
                                             QFileDevice::ExeUser | QFileDevice::ReadGroup |
                                             QFileDevice::ExeGroup | QFileDevice::ReadOther |
                                             QFileDevice::ExeOther);
                }

                out << "\nAppDir fixture created successfully!\n";
                out << QString("Run with: flameshot resources --appdir %1 --strict --env AppImage\n")
                           .arg(appdirPath);
            }
            delete qApp;
            return 0;
        }

        out << "=== Flameshot Resource Validation ===\n\n";

        // Parse options
        bool strictMode = parser.isSet(resourcesStrictOption);
        QString overrideRoot = parser.value(resourcesRootOption);
        QString prefixPath = parser.value(resourcesPrefixOption);
        QString appdirPath = parser.value(resourcesAppdirOption);
        QString envType = parser.value(resourcesEnvOption);

        if (strictMode) {
            ResourceLocator::setStrictMode(true);
            out << "Strict mode enabled (QRC fallback disabled)\n\n";
        }

        // Apply overrides
        if (!overrideRoot.isEmpty()) {
            ResourceLocator::overrideDataRoot(QDir(overrideRoot).absolutePath());
            out << QString("Using override root: %1\n\n").arg(overrideRoot);
        } else if (!prefixPath.isEmpty()) {
            QString dataRoot = QDir(prefixPath).absoluteFilePath("share/flameshot");
            ResourceLocator::overrideDataRoot(dataRoot);
            out << QString("Using prefix: %1\n").arg(prefixPath);
            out << QString("Data root: %1\n\n").arg(dataRoot);
        } else if (!appdirPath.isEmpty()) {
            QString dataRoot = QDir(appdirPath).absoluteFilePath("usr/share/flameshot");
            ResourceLocator::overrideDataRoot(dataRoot);
            out << QString("Using AppDir: %1\n").arg(appdirPath);
            out << QString("Data root: %1\n\n").arg(dataRoot);
        }

        QList<ResourceLocator::EnvironmentType> testEnvs;
        if (!envType.isEmpty()) {
            if (envType.compare("Development", Qt::CaseInsensitive) == 0) {
                testEnvs << ResourceLocator::EnvironmentType::Development;
            } else if (envType.compare("Installed", Qt::CaseInsensitive) == 0) {
                testEnvs << ResourceLocator::EnvironmentType::Installed;
            } else if (envType.compare("Portable", Qt::CaseInsensitive) == 0) {
                testEnvs << ResourceLocator::EnvironmentType::Portable;
            } else if (envType.compare("AppImage", Qt::CaseInsensitive) == 0) {
                testEnvs << ResourceLocator::EnvironmentType::AppImage;
            } else {
                out << QString("Unknown environment type: %1\n").arg(envType);
                out << "Valid types: Development, Installed, Portable, AppImage\n";
                delete qApp;
                return 1;
            }
        } else if (!prefixPath.isEmpty()) {
            testEnvs << ResourceLocator::EnvironmentType::Installed;
        } else if (!appdirPath.isEmpty()) {
            testEnvs << ResourceLocator::EnvironmentType::AppImage;
        } else if (!overrideRoot.isEmpty()) {
            // Check if the root path looks like a dev layout (contains flameshot/ directly)
            QDir rootDir(overrideRoot);
            if (rootDir.dirName() == QStringLiteral("flameshot")) {
                testEnvs << ResourceLocator::EnvironmentType::Development;
            } else {
                testEnvs << ResourceLocator::EnvironmentType::Installed;
            }
        } else {
            testEnvs << ResourceLocator::EnvironmentType::Development
                     << ResourceLocator::EnvironmentType::Installed
                     << ResourceLocator::EnvironmentType::AppImage
                     << ResourceLocator::EnvironmentType::Portable;
        }

        bool overallOk = true;
        for (ResourceLocator::EnvironmentType env : testEnvs) {
            ResourceLocator::ResourceValidation validation =
              ResourceLocator::validateResourcesForEnvironment(env);

            out << QString("--- Environment: %1 ---\n")
                       .arg(ResourceLocator::environmentName(env));
            out << QString("Status: %1\n")
                       .arg(validation.ok ? "OK" : "FAILED");
            out << "Data roots searched:\n";
            for (const QString& root : validation.dataRoots) {
                out << QString("  - %1\n").arg(root);
            }
            out << "\nResources:\n";

            QMapIterator<QString, QVariant> it(validation.resources);
            while (it.hasNext()) {
                it.next();
                QString value;
                if (it.value().typeId() == QMetaType::QString) {
                    value = it.value().toString();
                } else if (it.value().typeId() == QMetaType::QStringList) {
                    value = it.value().toStringList().join(", ");
                }
                if (value.isEmpty()) {
                    value = "[NOT FOUND]";
                }
                out << QString("  %1: %2\n")
                           .arg(it.key(), -20)
                           .arg(value);
            }

            if (!validation.errors.isEmpty()) {
                out << "\nErrors:\n";
                for (const QString& err : validation.errors) {
                    out << QString("  ! %1\n").arg(err);
                }
                overallOk = false;
            }
            out << "\n";
        }

        if (overallOk) {
            out << "PASS: All required resources found\n";
        } else {
            out << "FAIL: Some resources are missing\n";
        }

        delete qApp;
        return overallOk ? 0 : 1;
    }
finish:
    delete qApp;
    return 0;
}

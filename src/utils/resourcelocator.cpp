// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#include "resourcelocator.h"

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QProcessEnvironment>
#include <QStandardPaths>
#if defined(Q_OS_MACOS)
#include <QOperatingSystemVersion>
#endif

namespace ResourceLocator {

static const QString FLAMESHOT_DATA_SUBDIR = QStringLiteral("flameshot");
static const QString QRC_PREFIX = QStringLiteral("qrc:");
static const QString COLON_PREFIX = QStringLiteral(":");

static QString g_overrideDataRoot;
static bool g_strictMode = false;

static QString binaryDirPath()
{
    return QFileInfo(qApp->applicationDirPath()).absoluteFilePath();
}

static bool hasAppImageEnvironment()
{
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    return env.contains(QStringLiteral("APPIMAGE")) ||
           env.contains(QStringLiteral("APPDIR"));
}

static bool isPortableBuild()
{
#ifdef USE_PORTABLE_CONFIG
    return true;
#else
    return false;
#endif
}

static bool isInSourceTree()
{
    QString binDir = binaryDirPath();
    QDir dir(binDir);

    // Standard build layout
    if (dir.exists(QStringLiteral("../CMakeLists.txt"))) {
        return true;
    }
    if (dir.exists(QStringLiteral("../../CMakeLists.txt"))) {
        return true;
    }

    // macOS bundle layout from build dir
    if (dir.exists(QStringLiteral("../../../../CMakeLists.txt"))) {
        return true;
    }
    if (dir.exists(QStringLiteral("../../../../../CMakeLists.txt"))) {
        return true;
    }

    return false;
}

static QString sourceDataRoot()
{
    QString binDir = binaryDirPath();
    QDir dir(binDir);

    // Standard build layout
    if (dir.exists(QStringLiteral("../data"))) {
        return QDir(binDir + "/../data").absolutePath();
    }
    if (dir.exists(QStringLiteral("../../data"))) {
        return QDir(binDir + "/../../data").absolutePath();
    }

    // macOS bundle layout from build dir
    if (dir.exists(QStringLiteral("../../../../data"))) {
        return QDir(binDir + "/../../../../data").absolutePath();
    }
    if (dir.exists(QStringLiteral("../../../../../data"))) {
        return QDir(binDir + "/../../../../../data").absolutePath();
    }

    return QString();
}

EnvironmentType detectEnvironment()
{
#if defined(Q_OS_MACOS)
    QString binDir = binaryDirPath();
    if (binDir.contains(QStringLiteral(".app/Contents/MacOS"))) {
        return EnvironmentType::MacOSBundle;
    }
#endif

#if defined(Q_OS_WIN)
    if (!isPortableBuild()) {
        return EnvironmentType::WindowsInstalled;
    }
#endif

    if (hasAppImageEnvironment()) {
        return EnvironmentType::AppImage;
    }

    if (isPortableBuild()) {
        return EnvironmentType::Portable;
    }

    if (isInSourceTree()) {
        return EnvironmentType::Development;
    }

    return EnvironmentType::Installed;
}

QString environmentName(EnvironmentType type)
{
    switch (type) {
        case EnvironmentType::Development:
            return QStringLiteral("Development");
        case EnvironmentType::Installed:
            return QStringLiteral("Installed");
        case EnvironmentType::Portable:
            return QStringLiteral("Portable");
        case EnvironmentType::AppImage:
            return QStringLiteral("AppImage");
        case EnvironmentType::MacOSBundle:
            return QStringLiteral("MacOSBundle");
        case EnvironmentType::WindowsInstalled:
            return QStringLiteral("WindowsInstalled");
        default:
            return QStringLiteral("Unknown");
    }
}

void overrideDataRoot(const QString& path)
{
    g_overrideDataRoot = path;
}

void clearOverride()
{
    g_overrideDataRoot.clear();
}

bool hasOverride()
{
    return !g_overrideDataRoot.isEmpty();
}

void setStrictMode(bool enabled)
{
    g_strictMode = enabled;
}

bool isStrictMode()
{
    return g_strictMode;
}

static QStringList computeDataRoots(EnvironmentType env)
{
    QStringList roots;
    QString binDir = binaryDirPath();

    switch (env) {
        case EnvironmentType::Development: {
            QString srcRoot = sourceDataRoot();
            if (!srcRoot.isEmpty()) {
                roots << srcRoot;
            }
            if (QDir(binDir + "/share/" + FLAMESHOT_DATA_SUBDIR).exists()) {
                roots << QDir(binDir + "/share/" + FLAMESHOT_DATA_SUBDIR)
                           .absolutePath();
            }
            break;
        }

        case EnvironmentType::AppImage: {
            QProcessEnvironment penv =
              QProcessEnvironment::systemEnvironment();
            if (penv.contains(QStringLiteral("APPDIR"))) {
                QString appDir =
                  penv.value(QStringLiteral("APPDIR"));
                roots << QDir(appDir + "/usr/share/" + FLAMESHOT_DATA_SUBDIR)
                           .absolutePath();
            }
            roots << QDir(binDir + "/../share/" + FLAMESHOT_DATA_SUBDIR)
                       .absolutePath();
            break;
        }

        case EnvironmentType::Portable:
            roots << QDir(binDir + "/share/" + FLAMESHOT_DATA_SUBDIR)
                       .absolutePath();
            roots << QDir(binDir + "/../share/" + FLAMESHOT_DATA_SUBDIR)
                       .absolutePath();
            break;

        case EnvironmentType::MacOSBundle:
            roots << QDir(binDir + "/../Resources/share/" +
                          FLAMESHOT_DATA_SUBDIR)
                       .absolutePath();
            roots << QDir(binDir + "/../Resources/" + FLAMESHOT_DATA_SUBDIR)
                       .absolutePath();
            break;

        case EnvironmentType::WindowsInstalled:
            roots << QDir(binDir + "/share/" + FLAMESHOT_DATA_SUBDIR)
                       .absolutePath();
            break;

        default:
        case EnvironmentType::Installed:
        case EnvironmentType::Unknown:
            roots << QDir(binDir + "/../share/" + FLAMESHOT_DATA_SUBDIR)
                       .absolutePath();
            break;
    }

#ifdef APP_DATA_ROOT
    QString compileTimeRoot = QStringLiteral(APP_DATA_ROOT);
    if (!compileTimeRoot.isEmpty() && !roots.contains(compileTimeRoot)) {
        roots << compileTimeRoot;
    }
#endif

#ifdef APP_PREFIX
    QString prefixRoot =
      QStringLiteral(APP_PREFIX) + "/share/" + FLAMESHOT_DATA_SUBDIR;
    if (!roots.contains(prefixRoot)) {
        roots << prefixRoot;
    }
#endif

#if defined(Q_OS_LINUX) && !defined(Q_OS_MACOS)
    QString usrRoot = QStringLiteral("/usr/share/") + FLAMESHOT_DATA_SUBDIR;
    if (!roots.contains(usrRoot)) {
        roots << usrRoot;
    }
    QString usrLocalRoot =
      QStringLiteral("/usr/local/share/") + FLAMESHOT_DATA_SUBDIR;
    if (!roots.contains(usrLocalRoot)) {
        roots << usrLocalRoot;
    }

    QStringList xdgDataDirs =
      QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation);
    for (const QString& xdgDir : xdgDataDirs) {
        QString candidate = xdgDir + QLatin1Char('/') + FLAMESHOT_DATA_SUBDIR;
        if (!roots.contains(candidate)) {
            roots << candidate;
        }
    }
#endif

    return roots;
}

static QStringList computeShareRoots(EnvironmentType env)
{
    QStringList roots;
    QString binDir = binaryDirPath();

    switch (env) {
        case EnvironmentType::Development: {
            QString srcRoot = sourceDataRoot();
            if (!srcRoot.isEmpty()) {
                roots << srcRoot;
            }
            if (QDir(binDir + "/share").exists()) {
                roots << QDir(binDir + "/share").absolutePath();
            }
            break;
        }

        case EnvironmentType::AppImage: {
            QProcessEnvironment penv =
              QProcessEnvironment::systemEnvironment();
            if (penv.contains(QStringLiteral("APPDIR"))) {
                QString appDir =
                  penv.value(QStringLiteral("APPDIR"));
                roots << QDir(appDir + "/usr/share").absolutePath();
            }
            roots << QDir(binDir + "/../share").absolutePath();
            break;
        }

        case EnvironmentType::Portable:
            roots << QDir(binDir + "/share").absolutePath();
            roots << QDir(binDir + "/../share").absolutePath();
            break;

        case EnvironmentType::MacOSBundle:
            roots << QDir(binDir + "/../Resources/share").absolutePath();
            roots << QDir(binDir + "/../Resources").absolutePath();
            break;

        case EnvironmentType::WindowsInstalled:
            roots << QDir(binDir + "/share").absolutePath();
            break;

        default:
        case EnvironmentType::Installed:
        case EnvironmentType::Unknown:
            roots << QDir(binDir + "/../share").absolutePath();
            break;
    }

#ifdef APP_PREFIX
    QString prefixShare = QStringLiteral(APP_PREFIX) + "/share";
    if (!roots.contains(prefixShare)) {
        roots << prefixShare;
    }
#endif

#if defined(Q_OS_LINUX) && !defined(Q_OS_MACOS)
    QString usrShare = QStringLiteral("/usr/share");
    if (!roots.contains(usrShare)) {
        roots << usrShare;
    }
    QString usrLocalShare = QStringLiteral("/usr/local/share");
    if (!roots.contains(usrLocalShare)) {
        roots << usrLocalShare;
    }

    QStringList xdgDataDirs =
      QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation);
    for (const QString& xdgDir : xdgDataDirs) {
        if (!roots.contains(xdgDir)) {
            roots << xdgDir;
        }
    }
#endif

    return roots;
}

QStringList dataRoots(EnvironmentType override)
{
    if (!g_overrideDataRoot.isEmpty()) {
        return QStringList() << g_overrideDataRoot;
    }

    static QStringList cachedRoots;
    if (override == EnvironmentType::Unknown && !cachedRoots.isEmpty()) {
        return cachedRoots;
    }

    EnvironmentType env = (override == EnvironmentType::Unknown)
                            ? detectEnvironment()
                            : override;
    QStringList roots = computeDataRoots(env);

    if (override == EnvironmentType::Unknown) {
        cachedRoots = roots;
    }
    return roots;
}

QStringList shareRoots(EnvironmentType override)
{
    if (!g_overrideDataRoot.isEmpty()) {
        return QStringList() << g_overrideDataRoot;
    }

    static QStringList cachedRoots;
    if (override == EnvironmentType::Unknown && !cachedRoots.isEmpty()) {
        return cachedRoots;
    }

    EnvironmentType env = (override == EnvironmentType::Unknown)
                            ? detectEnvironment()
                            : override;
    QStringList roots = computeShareRoots(env);

    if (override == EnvironmentType::Unknown) {
        cachedRoots = roots;
    }
    return roots;
}

QString findFile(const QString& relativePath, bool fallbackToQrc)
{
    for (const QString& root : dataRoots()) {
        QString candidate = root + QLatin1Char('/') + relativePath;
        if (QFileInfo::exists(candidate)) {
            return candidate;
        }
    }
    for (const QString& root : shareRoots()) {
        QString candidate = root + QLatin1Char('/') + relativePath;
        if (QFileInfo::exists(candidate)) {
            return candidate;
        }
    }

    if (fallbackToQrc && !g_strictMode) {
        QString qrcPath = QLatin1String(":") + relativePath;
        if (QFileInfo::exists(qrcPath)) {
            return qrcPath;
        }
        qrcPath = QLatin1String("qrc:/") + relativePath;
        if (QFileInfo::exists(qrcPath)) {
            return qrcPath;
        }
    }

    return {};
}

QString findDirectory(const QString& relativePath)
{
    for (const QString& root : dataRoots()) {
        QString candidate = root + QLatin1Char('/') + relativePath;
        if (QDir(candidate).exists()) {
            return candidate;
        }
    }
    for (const QString& root : shareRoots()) {
        QString candidate = root + QLatin1Char('/') + relativePath;
        if (QDir(candidate).exists()) {
            return candidate;
        }
    }
    return {};
}

QString resolvePath(const QString& pathOrQrc)
{
    if (pathOrQrc.startsWith(QRC_PREFIX) ||
        pathOrQrc.startsWith(COLON_PREFIX)) {
        return pathOrQrc;
    }

    QString resolved = findFile(pathOrQrc, true);
    if (!resolved.isEmpty()) {
        return resolved;
    }
    return pathOrQrc;
}

QStringList translationsPaths(EnvironmentType override)
{
    EnvironmentType env = (override == EnvironmentType::Unknown)
                            ? detectEnvironment()
                            : override;

    QStringList paths;
    for (const QString& root : dataRoots(override)) {
        QString trDir = root + QStringLiteral("/translations");
        if (QDir(trDir).exists()) {
            paths << trDir;
        }
    }
    for (const QString& root : shareRoots(override)) {
        QString trDir = root + QStringLiteral("/translations");
        if (QDir(trDir).exists()) {
            paths << trDir;
        }
    }

    paths << QDir(binaryDirPath() + "/translations").absolutePath();

    if (env == EnvironmentType::Development) {
        QString srcRoot = sourceDataRoot();
        if (!srcRoot.isEmpty()) {
            QString buildTrDir = QDir(srcRoot + "/../build/src/translations")
                                   .absolutePath();
            if (QDir(buildTrDir).exists()) {
                paths << buildTrDir;
            }
        }
    }

    paths.removeDuplicates();
    return paths;
}

QString configExamplePath()
{
    QString candidate = findFile(QStringLiteral("flameshot.example.ini"));
    if (!candidate.isEmpty()) {
        return candidate;
    }

    EnvironmentType env = detectEnvironment();
    if (env == EnvironmentType::Development) {
        QString srcRoot = sourceDataRoot();
        if (!srcRoot.isEmpty()) {
            QDir parentDir(srcRoot + "/..");
            QString iniPath =
              parentDir.absoluteFilePath(QStringLiteral("flameshot.example.ini"));
            if (QFileInfo::exists(iniPath)) {
                return iniPath;
            }
        }
    }

#ifdef APP_PREFIX
    return QStringLiteral(APP_PREFIX) +
           QStringLiteral("/share/flameshot/flameshot.example.ini");
#else
    return {};
#endif
}

QString desktopEntryPath()
{
    return findFile(
      QStringLiteral("applications/org.flameshot.Flameshot.desktop"));
}

QString dbusServicePath()
{
    return findFile(
      QStringLiteral("dbus-1/services/org.flameshot.Flameshot.service"));
}

QString dbusInterfacePath()
{
    return findFile(
      QStringLiteral("dbus-1/interfaces/org.flameshot.Flameshot.xml"));
}

QString metainfoPath()
{
    QString path = findFile(
      QStringLiteral("metainfo/org.flameshot.Flameshot.metainfo.xml"));
    if (!path.isEmpty()) {
        return path;
    }
    return findFile(QStringLiteral("appdata/org.flameshot.Flameshot.metainfo.xml"));
}

QString manPagePath()
{
    return findFile(QStringLiteral("man/man1/flameshot.1"));
}

QString shellCompletionPath(const QString& shell)
{
    if (shell == QStringLiteral("bash")) {
        QString path = findFile(
          QStringLiteral("bash-completion/completions/flameshot"));
        if (!path.isEmpty()) {
            return path;
        }
        return findFile(QStringLiteral("shell-completion/flameshot.bash"));
    } else if (shell == QStringLiteral("zsh")) {
        QString path = findFile(
          QStringLiteral("zsh/site-functions/_flameshot"));
        if (!path.isEmpty()) {
            return path;
        }
        return findFile(QStringLiteral("shell-completion/flameshot.zsh"));
    } else if (shell == QStringLiteral("fish")) {
        QString path = findFile(
          QStringLiteral("fish/vendor_completions.d/flameshot.fish"));
        if (!path.isEmpty()) {
            return path;
        }
        return findFile(QStringLiteral("shell-completion/flameshot.fish"));
    }
    return {};
}

QString hicolorIconDir()
{
    return findDirectory(QStringLiteral("icons/hicolor"));
}

QString iconPath(const QString& iconName, const QString& theme)
{
    if (theme.isEmpty()) {
        QString white = whiteIconPath(iconName);
        if (!white.isEmpty()) {
            return white;
        }
        QString black = blackIconPath(iconName);
        if (!black.isEmpty()) {
            return black;
        }
    } else if (theme == QStringLiteral("white")) {
        return whiteIconPath(iconName);
    } else if (theme == QStringLiteral("black")) {
        return blackIconPath(iconName);
    }

    QString hicolor = hicolorIconDir();
    if (!hicolor.isEmpty()) {
        QString candidate = hicolor + QLatin1Char('/') + iconName;
        if (QFileInfo::exists(candidate)) {
            return candidate;
        }
    }

    return findFile(QStringLiteral("img/app/") + iconName, true);
}

QString whiteIconPath(const QString& iconName)
{
    QString fromFs = findFile(QStringLiteral("img/material/white/") + iconName);
    if (!fromFs.isEmpty()) {
        return fromFs;
    }
    if (!g_strictMode) {
        QString qrcPath = QStringLiteral(":/img/material/white/") + iconName;
        if (QFileInfo::exists(qrcPath)) {
            return qrcPath;
        }
    }
    return {};
}

QString blackIconPath(const QString& iconName)
{
    QString fromFs = findFile(QStringLiteral("img/material/black/") + iconName);
    if (!fromFs.isEmpty()) {
        return fromFs;
    }
    if (!g_strictMode) {
        QString qrcPath = QStringLiteral(":/img/material/black/") + iconName;
        if (QFileInfo::exists(qrcPath)) {
            return qrcPath;
        }
    }
    return {};
}

QString whiteIconDir()
{
    QString fromFs = findDirectory(QStringLiteral("img/material/white"));
    if (!fromFs.isEmpty()) {
        return fromFs + QLatin1Char('/');
    }
    if (!g_strictMode) {
        return QStringLiteral(":/img/material/white/");
    }
    return {};
}

QString blackIconDir()
{
    QString fromFs = findDirectory(QStringLiteral("img/material/black"));
    if (!fromFs.isEmpty()) {
        return fromFs + QLatin1Char('/');
    }
    if (!g_strictMode) {
        return QStringLiteral(":/img/material/black/");
    }
    return {};
}

QString appIconSvg()
{
    QString fromFs = findFile(QStringLiteral("img/app/flameshot.svg"));
    if (!fromFs.isEmpty()) {
        return fromFs;
    }
    if (!g_strictMode) {
#ifdef USE_MONOCHROME_ICON
        return QStringLiteral(":/img/app/flameshot.monochrome.svg");
#else
        return QStringLiteral(":/img/app/flameshot.svg");
#endif
    }
    return {};
}

QString appIconPng()
{
    QString fromFs = findFile(QStringLiteral("img/app/flameshot.png"));
    if (!fromFs.isEmpty()) {
        return fromFs;
    }
    if (!g_strictMode) {
#ifdef USE_MONOCHROME_ICON
        return QStringLiteral(":/img/app/flameshot.monochrome.png");
#else
        return QStringLiteral(":/img/app/flameshot.png");
#endif
    }
    return {};
}

QString trayIconPath()
{
#ifdef USE_MONOCHROME_ICON
#if defined(Q_OS_MACOS)
    auto currentMacOsVersion = QOperatingSystemVersion::current();
    if (currentMacOsVersion >= QOperatingSystemVersion::MacOSBigSur) {
        QString fromFs = findFile(QStringLiteral("img/app/flameshot.mask.png"));
        if (!fromFs.isEmpty()) {
            return fromFs;
        }
        if (!g_strictMode) {
            return QStringLiteral(":/img/app/flameshot.mask.png");
        }
    } else {
        QString fromFs = findFile(QStringLiteral("img/app/flameshot.monochrome.png"));
        if (!fromFs.isEmpty()) {
            return fromFs;
        }
        if (!g_strictMode) {
            return QStringLiteral(":/img/app/flameshot.monochrome.png");
        }
    }
#else
    QString fromFs = findFile(QStringLiteral("img/app/flameshot.monochrome.png"));
    if (!fromFs.isEmpty()) {
        return fromFs;
    }
    if (!g_strictMode) {
        return QStringLiteral(":/img/app/flameshot.monochrome.png");
    }
#endif
#else
    QString fromFs = findFile(QStringLiteral("img/app/flameshot.png"));
    if (!fromFs.isEmpty()) {
        return fromFs;
    }
    if (!g_strictMode) {
        return QStringLiteral(":/img/app/flameshot.png");
    }
#endif
    return {};
}

QString keyboardIconPath()
{
    QString fromFs = findFile(QStringLiteral("img/app/keyboard.svg"));
    if (!fromFs.isEmpty()) {
        return fromFs;
    }
    if (!g_strictMode) {
        return QStringLiteral(":/img/app/keyboard.svg");
    }
    return {};
}

QString styleSheetPath(const QString& name)
{
    if (name.isEmpty()) {
        return findFile(QStringLiteral("styles/default.qss"));
    }
    return findFile(QStringLiteral("styles/") + name + QStringLiteral(".qss"));
}

QString styleOverridePath()
{
    return findFile(QStringLiteral("styles/override.json"));
}

ResourceValidation validateResources()
{
    ResourceValidation result;
    result.ok = true;
    result.environment = detectEnvironment();
    result.dataRoots = dataRoots();

    result.resources[QStringLiteral("configExample")] = configExamplePath();
    result.resources[QStringLiteral("translationsPaths")] = translationsPaths();
    result.resources[QStringLiteral("appIconSvg")] = appIconSvg();
    result.resources[QStringLiteral("appIconPng")] = appIconPng();
    result.resources[QStringLiteral("trayIcon")] = trayIconPath();
    result.resources[QStringLiteral("keyboardIcon")] = keyboardIconPath();
    result.resources[QStringLiteral("whiteIconDir")] = whiteIconDir();
    result.resources[QStringLiteral("blackIconDir")] = blackIconDir();
    result.resources[QStringLiteral("whiteIcon_accept")] =
      whiteIconPath(QStringLiteral("accept.svg"));
    result.resources[QStringLiteral("blackIcon_accept")] =
      blackIconPath(QStringLiteral("accept.svg"));

#if defined(Q_OS_LINUX) && !defined(Q_OS_MACOS)
    result.resources[QStringLiteral("desktopEntry")] = desktopEntryPath();
    result.resources[QStringLiteral("dbusService")] = dbusServicePath();
    result.resources[QStringLiteral("dbusInterface")] = dbusInterfacePath();
    result.resources[QStringLiteral("metainfo")] = metainfoPath();
    result.resources[QStringLiteral("manPage")] = manPagePath();
    result.resources[QStringLiteral("hicolorIconDir")] = hicolorIconDir();
    result.resources[QStringLiteral("bashCompletion")] =
      shellCompletionPath(QStringLiteral("bash"));
    result.resources[QStringLiteral("zshCompletion")] =
      shellCompletionPath(QStringLiteral("zsh"));
    result.resources[QStringLiteral("fishCompletion")] =
      shellCompletionPath(QStringLiteral("fish"));
#else
    result.resources[QStringLiteral("desktopEntry")] =
      QStringLiteral("[platform-specific]");
    result.resources[QStringLiteral("dbusService")] =
      QStringLiteral("[platform-specific]");
    result.resources[QStringLiteral("dbusInterface")] =
      QStringLiteral("[platform-specific]");
    result.resources[QStringLiteral("metainfo")] =
      QStringLiteral("[platform-specific]");
    result.resources[QStringLiteral("manPage")] =
      QStringLiteral("[platform-specific]");
    result.resources[QStringLiteral("hicolorIconDir")] =
      QStringLiteral("[platform-specific]");
    result.resources[QStringLiteral("bashCompletion")] =
      QStringLiteral("[platform-specific]");
    result.resources[QStringLiteral("zshCompletion")] =
      QStringLiteral("[platform-specific]");
    result.resources[QStringLiteral("fishCompletion")] =
      QStringLiteral("[platform-specific]");
#endif

    QMapIterator<QString, QVariant> it(result.resources);
    while (it.hasNext()) {
        it.next();
        const QVariant& value = it.value();
        bool isEmpty = false;
        if (value.type() == QVariant::String) {
            QString str = value.toString();
            if (str == QStringLiteral("[platform-specific]")) {
                isEmpty = false;
            } else {
                isEmpty = str.isEmpty();
            }
        } else if (value.type() == QVariant::StringList) {
            isEmpty = value.toStringList().isEmpty();
        }
        if (isEmpty) {
            result.errors << QStringLiteral("Missing resource: ") + it.key();
            result.ok = false;
        }
    }

    return result;
}

static QString findFileForEnv(const QString& relativePath,
                              EnvironmentType env,
                              bool fallbackToQrc = false)
{
    for (const QString& root : dataRoots(env)) {
        QString candidate = root + QLatin1Char('/') + relativePath;
        if (QFileInfo::exists(candidate)) {
            return candidate;
        }
    }
    for (const QString& root : shareRoots(env)) {
        QString candidate = root + QLatin1Char('/') + relativePath;
        if (QFileInfo::exists(candidate)) {
            return candidate;
        }
    }
    if (fallbackToQrc && !g_strictMode) {
        QString qrcPath = QLatin1String(":") + relativePath;
        if (QFileInfo::exists(qrcPath)) {
            return qrcPath;
        }
        qrcPath = QLatin1String("qrc:/") + relativePath;
        if (QFileInfo::exists(qrcPath)) {
            return qrcPath;
        }
    }
    return {};
}

static QString findDirectoryForEnv(const QString& relativePath,
                                   EnvironmentType env)
{
    for (const QString& root : dataRoots(env)) {
        QString candidate = root + QLatin1Char('/') + relativePath;
        if (QDir(candidate).exists()) {
            return candidate;
        }
    }
    for (const QString& root : shareRoots(env)) {
        QString candidate = root + QLatin1Char('/') + relativePath;
        if (QDir(candidate).exists()) {
            return candidate;
        }
    }
    return {};
}

static QString whiteIconPathForEnv(const QString& iconName,
                                   EnvironmentType env)
{
    QString fromFs =
      findFileForEnv(QStringLiteral("img/material/white/") + iconName, env);
    if (!fromFs.isEmpty()) {
        return fromFs;
    }
    if (!g_strictMode) {
        QString qrcPath = QStringLiteral(":/img/material/white/") + iconName;
        if (QFileInfo::exists(qrcPath)) {
            return qrcPath;
        }
    }
    return {};
}

static QString blackIconPathForEnv(const QString& iconName,
                                   EnvironmentType env)
{
    QString fromFs =
      findFileForEnv(QStringLiteral("img/material/black/") + iconName, env);
    if (!fromFs.isEmpty()) {
        return fromFs;
    }
    if (!g_strictMode) {
        QString qrcPath = QStringLiteral(":/img/material/black/") + iconName;
        if (QFileInfo::exists(qrcPath)) {
            return qrcPath;
        }
    }
    return {};
}

static QString whiteIconDirForEnv(EnvironmentType env)
{
    QString fromFs = findDirectoryForEnv(QStringLiteral("img/material/white"), env);
    if (!fromFs.isEmpty()) {
        return fromFs + QLatin1Char('/');
    }
    if (!g_strictMode) {
        return QStringLiteral(":/img/material/white/");
    }
    return {};
}

static QString blackIconDirForEnv(EnvironmentType env)
{
    QString fromFs = findDirectoryForEnv(QStringLiteral("img/material/black"), env);
    if (!fromFs.isEmpty()) {
        return fromFs + QLatin1Char('/');
    }
    if (!g_strictMode) {
        return QStringLiteral(":/img/material/black/");
    }
    return {};
}

static QString configExamplePathForEnv(EnvironmentType env)
{
    QString candidate =
      findFileForEnv(QStringLiteral("flameshot.example.ini"), env);
    if (!candidate.isEmpty()) {
        return candidate;
    }
    if (env == EnvironmentType::Development && !g_strictMode) {
        QString srcRoot = sourceDataRoot();
        if (!srcRoot.isEmpty()) {
            QDir parentDir(srcRoot + "/..");
            QString iniPath =
              parentDir.absoluteFilePath(QStringLiteral("flameshot.example.ini"));
            if (QFileInfo::exists(iniPath)) {
                return iniPath;
            }
        }
    }
    if (!g_strictMode) {
#ifdef APP_PREFIX
        return QStringLiteral(APP_PREFIX) +
               QStringLiteral("/share/flameshot/flameshot.example.ini");
#endif
    }
    return {};
}

ResourceValidation validateResourcesForEnvironment(EnvironmentType type)
{
    ResourceValidation result;
    result.ok = true;
    result.environment = type;
    result.dataRoots = dataRoots(type);

    result.resources[QStringLiteral("configExample")] =
      configExamplePathForEnv(type);
    result.resources[QStringLiteral("translationsPaths")] =
      translationsPaths(type);
    result.resources[QStringLiteral("whiteIconDir")] =
      whiteIconDirForEnv(type);
    result.resources[QStringLiteral("blackIconDir")] =
      blackIconDirForEnv(type);
    result.resources[QStringLiteral("whiteIcon_accept")] =
      whiteIconPathForEnv(QStringLiteral("accept.svg"), type);
    result.resources[QStringLiteral("blackIcon_accept")] =
      blackIconPathForEnv(QStringLiteral("accept.svg"), type);
    result.resources[QStringLiteral("styleSheet_default")] =
      findFileForEnv(QStringLiteral("styles/default.qss"), type);

    if (result.resources[QStringLiteral("styleSheet_default")].toString().isEmpty()) {
        result.resources[QStringLiteral("styleSheet_default")] =
          QStringLiteral("[optional]");
    }

    bool checkDesktopIntegration = false;
    QString shareRootForDesktop;

    if (hasOverride()) {
        QString override = g_overrideDataRoot;
        if (override.endsWith(QStringLiteral("/share/flameshot"))) {
            checkDesktopIntegration = true;
            shareRootForDesktop = override.left(
              override.length() - QStringLiteral("/flameshot").length());
        } else if (override.endsWith(QStringLiteral("/usr/share/flameshot"))) {
            checkDesktopIntegration = true;
            shareRootForDesktop = override.left(
              override.length() - QStringLiteral("/flameshot").length());
        }
    }

    if (!checkDesktopIntegration &&
        (type == EnvironmentType::AppImage ||
         type == EnvironmentType::Portable ||
         type == EnvironmentType::Installed)) {
#if defined(Q_OS_LINUX) && !defined(Q_OS_MACOS)
        checkDesktopIntegration = true;
#endif
    }

    if (checkDesktopIntegration) {
        QString desktopFile, dbusFile, metainfoFile, hicolorDir;

        if (!shareRootForDesktop.isEmpty()) {
            desktopFile = shareRootForDesktop +
                          QStringLiteral(
                            "/applications/org.flameshot.Flameshot.desktop");
            dbusFile = shareRootForDesktop +
                       QStringLiteral(
                         "/dbus-1/services/org.flameshot.Flameshot.service");
            metainfoFile = shareRootForDesktop +
                           QStringLiteral(
                             "/metainfo/org.flameshot.Flameshot.metainfo.xml");
            if (!QFileInfo::exists(metainfoFile)) {
                metainfoFile = shareRootForDesktop +
                               QStringLiteral(
                                 "/appdata/org.flameshot.Flameshot.metainfo.xml");
            }
            hicolorDir = shareRootForDesktop +
                         QStringLiteral("/icons/hicolor");

            if (!QFileInfo::exists(desktopFile)) {
                desktopFile.clear();
            }
            if (!QFileInfo::exists(dbusFile)) {
                dbusFile.clear();
            }
            if (!QFileInfo::exists(metainfoFile)) {
                metainfoFile.clear();
            }
            if (!QDir(hicolorDir).exists()) {
                hicolorDir.clear();
            }
        } else {
            desktopFile = findFileForEnv(
              QStringLiteral(
                "applications/org.flameshot.Flameshot.desktop"),
              type);
            dbusFile = findFileForEnv(
              QStringLiteral(
                "dbus-1/services/org.flameshot.Flameshot.service"),
              type);
            metainfoFile = findFileForEnv(
              QStringLiteral(
                "metainfo/org.flameshot.Flameshot.metainfo.xml"),
              type);
            if (metainfoFile.isEmpty()) {
                metainfoFile = findFileForEnv(
                  QStringLiteral(
                    "appdata/org.flameshot.Flameshot.metainfo.xml"),
                  type);
            }
            hicolorDir = findDirectoryForEnv(QStringLiteral("icons/hicolor"), type);
        }

        result.resources[QStringLiteral("desktopEntry")] = desktopFile;
        result.resources[QStringLiteral("dbusService")] = dbusFile;
        result.resources[QStringLiteral("metainfo")] = metainfoFile;
        result.resources[QStringLiteral("hicolorIconDir")] = hicolorDir;
    } else if (type == EnvironmentType::Development) {
        result.resources[QStringLiteral("desktopEntry")] =
          QStringLiteral("[dev-only]");
        result.resources[QStringLiteral("dbusService")] =
          QStringLiteral("[dev-only]");
        result.resources[QStringLiteral("metainfo")] =
          QStringLiteral("[dev-only]");
        result.resources[QStringLiteral("hicolorIconDir")] =
          QStringLiteral("[dev-only]");
    } else {
        result.resources[QStringLiteral("desktopEntry")] =
          QStringLiteral("[platform-specific]");
        result.resources[QStringLiteral("dbusService")] =
          QStringLiteral("[platform-specific]");
        result.resources[QStringLiteral("metainfo")] =
          QStringLiteral("[platform-specific]");
        result.resources[QStringLiteral("hicolorIconDir")] =
          QStringLiteral("[platform-specific]");
    }

    QMapIterator<QString, QVariant> it(result.resources);
    while (it.hasNext()) {
        it.next();
        const QVariant& value = it.value();
        bool isEmpty = false;
        if (value.typeId() == QMetaType::QString) {
            QString str = value.toString();
            if (str == QStringLiteral("[platform-specific]") ||
                str == QStringLiteral("[dev-only]") ||
                str == QStringLiteral("[optional]")) {
                isEmpty = false;
            } else {
                isEmpty = str.isEmpty();
            }
        } else if (value.typeId() == QMetaType::QStringList) {
            isEmpty = value.toStringList().isEmpty();
        }
        if (isEmpty) {
            result.errors << QStringLiteral("Missing resource: ") + it.key();
            result.ok = false;
        }
    }

    return result;
}

} // namespace ResourceLocator

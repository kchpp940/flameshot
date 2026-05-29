// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#include "configmanager.h"
#include "tools/capturetool.h"
#include "utils/abstractlogger.h"
#include "utils/valuehandler.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileSystemWatcher>
#include <QKeySequence>
#include <QMap>
#include <QSharedPointer>
#include <QStandardPaths>
#include <QVector>
#include <stdexcept>

#define CONFIG_GROUP_GENERAL "General"
#define CONFIG_GROUP_SHORTCUTS "Shortcuts"

// ========== 配置选项定义（从ConfigHandler移植） ==========

#define OPTION(KEY, TYPE)                                                      \
    {                                                                          \
        QStringLiteral(KEY), QSharedPointer<ValueHandler>(new TYPE)            \
    }

#define SHORTCUT(NAME, DEFAULT_VALUE)                                          \
    {                                                                          \
        QStringLiteral(NAME), QSharedPointer<KeySequence>(new KeySequence(     \
                                QKeySequence(QLatin1String(DEFAULT_VALUE))))   \
    }

static QMap<class QString, QSharedPointer<ValueHandler>>
        recognizedGeneralOptions = {
    OPTION("showHelp"                    ,Bool               ( true          )),
    OPTION("showSidePanelButton"         ,Bool               ( true          )),
    OPTION("showDesktopNotification"     ,Bool               ( true          )),
    OPTION("showAbortNotification"       ,Bool               ( true          )),
    OPTION("disabledTrayIcon"            ,Bool               ( false         )),
    OPTION("historyConfirmationToDelete" ,Bool               ( true          )),
#if !defined(DISABLE_UPDATE_CHECKER)
    OPTION("checkForUpdates"             ,Bool               ( true          )),
#endif
    OPTION("allowMultipleGuiInstances"   ,Bool               ( false         )),
    OPTION("showMagnifier"               ,Bool               ( false         )),
    OPTION("squareMagnifier"             ,Bool               ( false         )),
    OPTION("autoCloseIdleDaemon"         ,Bool               ( false         )),
    OPTION("startupLaunch"               ,Bool               ( false         )),
    OPTION("showStartupLaunchMessage"    ,Bool               ( true          )),
    OPTION("showQuitPrompt"              ,Bool               ( false         )),
    OPTION("copyURLAfterUpload"          ,Bool               ( true          )),
    OPTION("copyPathAfterSave"           ,Bool               ( false         )),
    OPTION("antialiasingPinZoom"         ,Bool               ( true          )),
    OPTION("useJpgForClipboard"          ,Bool               ( false         )),
#if defined(Q_OS_MACOS)
    OPTION("useNativeFullscreen"         ,Bool               ( false         )),
#endif
    OPTION("uploadWithoutConfirmation"   ,Bool               ( false         )),
    OPTION("saveAfterCopy"               ,Bool               ( false         )),
    OPTION("savePath"                    ,ExistingDir        (               )),
    OPTION("savePathFixed"               ,Bool               ( false         )),
    OPTION("saveAsFileExtension"         ,SaveFileExtension  (               )),
    OPTION("saveLastRegion"              ,Bool               ( false         )),
    OPTION("uploadHistoryMax"            ,LowerBoundedInt    ( 0, 25         )),
    OPTION("undoLimit"                   ,BoundedInt         ( 0, 999, 100   )),
    OPTION("uiLanguage"                  ,String             ( "auto"        )),
    OPTION("uiColor"                     ,Color              ( {116, 0, 150} )),
    OPTION("contrastUiColor"             ,Color              ( {39, 0, 50}   )),
    OPTION("contrastOpacity"             ,BoundedInt         ( 0, 255, 190   )),
    OPTION("buttons"                     ,ButtonList         ( {}            )),
    OPTION("filenamePattern"             ,FilenamePattern    ( {}            )),
    OPTION("drawThickness"               ,LowerBoundedInt    ( 1, 3          )),
    OPTION("drawFontSize"                ,LowerBoundedInt    ( 1, 8          )),
    OPTION("drawCircleCounterSize"       ,LowerBoundedInt    ( 1, 1          )),
    OPTION("drawPixelateSize"            ,LowerBoundedInt    ( 1, 2          )),
    OPTION("drawRectangleSize"           ,LowerBoundedInt    ( 1, 1          )),
    OPTION("drawMarkerSize"              ,LowerBoundedInt    ( 1, 5          )),
    OPTION("drawColor"                   ,Color              ( Qt::red       )),
    OPTION("userColors"                  ,UserColors         ( 3, 17         )),
    OPTION("ignoreUpdateToVersion"       ,String             ( ""            )),
    OPTION("keepOpenAppLauncher"         ,Bool               ( false         )),
    OPTION("fontFamily"                  ,String             ( ""            )),
    OPTION("predefinedColorPaletteLarge", Bool               ( PREDEFINED_COLOR_PALETTE_LARGE )),
    OPTION("copyOnDoubleClick"           ,Bool               ( false         )),
    OPTION("uploadClientSecret"          ,String             ( "313baf0c7b4d3ff" )),
    OPTION("showSelectionGeometry"       , BoundedInt        ( 0, 5, 4       )),
    OPTION("showSelectionGeometryHideTime", LowerBoundedInt  ( 0, 3000       )),
    OPTION("jpegQuality"                 , BoundedInt        ( 0,100,75      )),
    OPTION("reverseArrow"                ,Bool               ( false         )),
    OPTION("insecurePixelate"            ,Bool               ( false         )),
#if defined(Q_OS_WIN)
    OPTION("ignorePrntScrForcesSnipping" ,Bool               ( false         )),
#endif
#if !defined(Q_OS_MACOS)
    OPTION("captureActiveMonitor"         ,Bool               ( false         )),
#endif
#if defined(Q_OS_LINUX)
    OPTION("useX11LegacyScreenshot"      ,Bool               ( false         )),
#endif
};

static QMap<QString, QSharedPointer<KeySequence>> recognizedShortcuts = {
    SHORTCUT("TYPE_PENCIL"              ,   "P"                     ),
    SHORTCUT("TYPE_DRAWER"              ,   "D"                     ),
    SHORTCUT("TYPE_ARROW"               ,   "A"                     ),
    SHORTCUT("TYPE_SELECTION"           ,   "S"                     ),
    SHORTCUT("TYPE_RECTANGLE"           ,   "R"                     ),
    SHORTCUT("TYPE_CIRCLE"              ,   "C"                     ),
    SHORTCUT("TYPE_MARKER"              ,   "M"                     ),
    SHORTCUT("TYPE_MOVESELECTION"       ,   "Ctrl+M"                ),
    SHORTCUT("TYPE_UNDO"                ,   "Ctrl+Z"                ),
    SHORTCUT("TYPE_COPY"                ,   "Ctrl+C"                ),
    SHORTCUT("TYPE_SAVE"                ,   "Ctrl+S"                ),
    SHORTCUT("TYPE_ACCEPT"              ,   "Return"                ),
    SHORTCUT("TYPE_EXIT"                ,   "Ctrl+Q"                ),
    SHORTCUT("TYPE_CANCEL"              ,   "Ctrl+Backspace"        ),
#ifdef ENABLE_IMGUR
    SHORTCUT("TYPE_IMAGEUPLOADER"       ,                           ),
#endif
#if !defined(Q_OS_MACOS)
    SHORTCUT("TYPE_OPEN_APP"            ,   "Ctrl+O"                ),
#endif
    SHORTCUT("TYPE_PIXELATE"            ,   "B"                     ),
    SHORTCUT("TYPE_INVERT"              ,   "I"                     ),
    SHORTCUT("TYPE_REDO"                ,   "Ctrl+Shift+Z"          ),
    SHORTCUT("TYPE_TEXT"                ,   "T"                     ),
    SHORTCUT("TYPE_TOGGLE_PANEL"        ,   "Space"                 ),
    SHORTCUT("TYPE_GRAB_COLOR"          ,   "G"                     ),
    SHORTCUT("TYPE_RESIZE_LEFT"         ,   "Shift+Left"            ),
    SHORTCUT("TYPE_RESIZE_RIGHT"        ,   "Shift+Right"           ),
    SHORTCUT("TYPE_RESIZE_UP"           ,   "Shift+Up"              ),
    SHORTCUT("TYPE_RESIZE_DOWN"         ,   "Shift+Down"            ),
    SHORTCUT("TYPE_SYM_RESIZE_LEFT"     ,   "Ctrl+Shift+Left"       ),
    SHORTCUT("TYPE_SYM_RESIZE_RIGHT"    ,   "Ctrl+Shift+Right"      ),
    SHORTCUT("TYPE_SYM_RESIZE_UP"       ,   "Ctrl+Shift+Up"         ),
    SHORTCUT("TYPE_SYM_RESIZE_DOWN"     ,   "Ctrl+Shift+Down"       ),
    SHORTCUT("TYPE_SELECT_ALL"          ,   "Ctrl+A"                ),
    SHORTCUT("TYPE_MOVE_LEFT"           ,   "Left"                  ),
    SHORTCUT("TYPE_MOVE_RIGHT"          ,   "Right"                 ),
    SHORTCUT("TYPE_MOVE_UP"             ,   "Up"                    ),
    SHORTCUT("TYPE_MOVE_DOWN"           ,   "Down"                  ),
    SHORTCUT("TYPE_COMMIT_CURRENT_TOOL" ,   "Ctrl+Return"           ),
#if defined(Q_OS_WIN)
    SHORTCUT("TAKE_SCREENSHOT"          ,   "Meta+Shift+x"          ),
#endif
#if defined(Q_OS_MACOS)
    SHORTCUT("TYPE_DELETE_CURRENT_TOOL" ,   "Backspace"             ),
    SHORTCUT("TAKE_SCREENSHOT"          ,   "Ctrl+Shift+X"          ),
    SHORTCUT("SCREENSHOT_HISTORY"       ,   "Alt+Shift+X"           ),
#else
    SHORTCUT("TYPE_DELETE_CURRENT_TOOL" ,   "Delete"                ),
#endif
    SHORTCUT("TYPE_PIN"                 ,                           ),
    SHORTCUT("TYPE_SIZEINCREASE"        ,                           ),
    SHORTCUT("TYPE_SIZEDECREASE"        ,                           ),
    SHORTCUT("TYPE_CIRCLECOUNT"         ,                           ),
};

// ========== 静态成员初始化 ==========

bool ConfigManager::m_hasError = false;
bool ConfigManager::m_errorCheckPending = true;
bool ConfigManager::m_skipNextErrorCheck = false;
QSharedPointer<QFileSystemWatcher> ConfigManager::m_configWatcher;

// ========== ConfigManager 实现 ==========

ConfigManager::ConfigManager()
#ifndef USE_PORTABLE_CONFIG
  : m_settings(QSettings::IniFormat,
               QSettings::UserScope,
               qApp->organizationName(),
               qApp->applicationName())
#else
  : m_settings(qApp->applicationDirPath() + "/flameshot.ini",
               QSettings::IniFormat)
#endif
{
    static bool firstInitialization = true;
    if (firstInitialization) {
        m_configWatcher.reset(new QFileSystemWatcher());
        ensureFileWatched();
        QObject::connect(m_configWatcher.data(),
                         &QFileSystemWatcher::fileChanged,
                         [](const QString& fileName) {
                             emit ConfigManager::instance()->fileChanged();

                             if (QFile(fileName).exists()) {
                                 m_configWatcher->addPath(fileName);
                             }
                             if (m_skipNextErrorCheck) {
                                 m_skipNextErrorCheck = false;
                                 return;
                             }
                             ConfigManager::instance()->checkAndHandleError();
                             if (!QFile(fileName).exists()) {
                                 m_errorCheckPending = true;
                             }
                             ConfigManager::instance()->refreshAllDomains();
                         });
    }
    firstInitialization = false;
}

ConfigManager* ConfigManager::instance()
{
    static ConfigManager instance;
    return &instance;
}

// ========== 配置域访问方法 ==========

SavePathConfig ConfigManager::savePathConfig() const
{
    SavePathConfig config;
    config.savePath = value("savePath").toString();
    config.savePathFixed = value("savePathFixed").toBool();
    config.saveAsFileExtension = value("saveAsFileExtension").toString();
    config.saveLastRegion = value("saveLastRegion").toBool();

    if (m_runtimeOverlay.hasSavePath) {
        config.savePath = m_runtimeOverlay.savePath;
    }
    if (m_runtimeOverlay.hasUseLastRegion) {
        config.saveLastRegion = m_runtimeOverlay.useLastRegion;
    }
    return config;
}

void ConfigManager::setSavePathConfig(const SavePathConfig& config)
{
    SavePathConfig oldConfig = savePathConfig();
    if (oldConfig == config) {
        return;
    }

    setValue("savePath", config.savePath);
    setValue("savePathFixed", config.savePathFixed);
    setValue("saveAsFileExtension", config.saveAsFileExtension);
    setValue("saveLastRegion", config.saveLastRegion);

    checkDomainChangeAndEmit(oldConfig, config);
}

FilenameConfig ConfigManager::filenameConfig() const
{
    FilenameConfig config;
    config.filenamePattern = value("filenamePattern").toString();

    if (m_runtimeOverlay.hasFilenamePattern) {
        config.filenamePattern = m_runtimeOverlay.filenamePattern;
    }
    return config;
}

void ConfigManager::setFilenameConfig(const FilenameConfig& config)
{
    FilenameConfig oldConfig = filenameConfig();
    if (oldConfig == config) {
        return;
    }

    setValue("filenamePattern", config.filenamePattern);
    checkDomainChangeAndEmit(oldConfig, config);
}

UploadConfig ConfigManager::uploadConfig() const
{
    UploadConfig config;
    config.uploadClientSecret = value("uploadClientSecret").toString();
    config.copyURLAfterUpload = value("copyURLAfterUpload").toBool();
    config.uploadHistoryMax = value("uploadHistoryMax").toInt();
    config.uploadWithoutConfirmation = value("uploadWithoutConfirmation").toBool();
    config.historyConfirmationToDelete = value("historyConfirmationToDelete").toBool();
    return config;
}

void ConfigManager::setUploadConfig(const UploadConfig& config)
{
    UploadConfig oldConfig = uploadConfig();
    if (oldConfig == config) {
        return;
    }

    setValue("uploadClientSecret", config.uploadClientSecret);
    setValue("copyURLAfterUpload", config.copyURLAfterUpload);
    setValue("uploadHistoryMax", config.uploadHistoryMax);
    setValue("uploadWithoutConfirmation", config.uploadWithoutConfirmation);
    setValue("historyConfirmationToDelete", config.historyConfirmationToDelete);

    checkDomainChangeAndEmit(oldConfig, config);
}

TrayConfig ConfigManager::trayConfig() const
{
    TrayConfig config;
    config.disabledTrayIcon = value("disabledTrayIcon").toBool();
    config.showStartupLaunchMessage = value("showStartupLaunchMessage").toBool();
    config.showQuitPrompt = value("showQuitPrompt").toBool();

    if (m_runtimeOverlay.hasDisabledTrayIcon) {
        config.disabledTrayIcon = m_runtimeOverlay.disabledTrayIcon;
    }
    return config;
}

void ConfigManager::setTrayConfig(const TrayConfig& config)
{
    TrayConfig oldConfig = trayConfig();
    if (oldConfig == config) {
        return;
    }

    setValue("disabledTrayIcon", config.disabledTrayIcon);
    setValue("showStartupLaunchMessage", config.showStartupLaunchMessage);
    setValue("showQuitPrompt", config.showQuitPrompt);

    checkDomainChangeAndEmit(oldConfig, config);
}

PostCaptureActionConfig ConfigManager::postCaptureActionConfig() const
{
    PostCaptureActionConfig config;
    config.saveAfterCopy = value("saveAfterCopy").toBool();
    config.copyPathAfterSave = value("copyPathAfterSave").toBool();
    config.showDesktopNotification = value("showDesktopNotification").toBool();
    config.showAbortNotification = value("showAbortNotification").toBool();
    config.useJpgForClipboard = value("useJpgForClipboard").toBool();
    config.jpegQuality = value("jpegQuality").toInt();

    if (m_runtimeOverlay.hasShowDesktopNotification) {
        config.showDesktopNotification = m_runtimeOverlay.showDesktopNotification;
    }
    return config;
}

void ConfigManager::setPostCaptureActionConfig(const PostCaptureActionConfig& config)
{
    PostCaptureActionConfig oldConfig = postCaptureActionConfig();
    if (oldConfig == config) {
        return;
    }

    setValue("saveAfterCopy", config.saveAfterCopy);
    setValue("copyPathAfterSave", config.copyPathAfterSave);
    setValue("showDesktopNotification", config.showDesktopNotification);
    setValue("showAbortNotification", config.showAbortNotification);
    setValue("useJpgForClipboard", config.useJpgForClipboard);
    setValue("jpegQuality", config.jpegQuality);

    checkDomainChangeAndEmit(oldConfig, config);
}

EditorToolConfig ConfigManager::editorToolConfig() const
{
    EditorToolConfig config;
    config.drawThickness = value("drawThickness").toInt();
    config.drawFontSize = value("drawFontSize").toInt();
    config.drawCircleCounterSize = value("drawCircleCounterSize").toInt();
    config.drawPixelateSize = value("drawPixelateSize").toInt();
    config.drawRectangleSize = value("drawRectangleSize").toInt();
    config.drawMarkerSize = value("drawMarkerSize").toInt();
    config.drawColor = value("drawColor").value<QColor>();
    config.reverseArrow = value("reverseArrow").toBool();
    config.insecurePixelate = value("insecurePixelate").toBool();
    config.undoLimit = value("undoLimit").toInt();
    return config;
}

void ConfigManager::setEditorToolConfig(const EditorToolConfig& config)
{
    EditorToolConfig oldConfig = editorToolConfig();
    if (oldConfig == config) {
        return;
    }

    setValue("drawThickness", config.drawThickness);
    setValue("drawFontSize", config.drawFontSize);
    setValue("drawCircleCounterSize", config.drawCircleCounterSize);
    setValue("drawPixelateSize", config.drawPixelateSize);
    setValue("drawRectangleSize", config.drawRectangleSize);
    setValue("drawMarkerSize", config.drawMarkerSize);
    setValue("drawColor", config.drawColor);
    setValue("reverseArrow", config.reverseArrow);
    setValue("insecurePixelate", config.insecurePixelate);
    setValue("undoLimit", config.undoLimit);

    checkDomainChangeAndEmit(oldConfig, config);
}

// ========== 单值便捷访问方法 ==========

void ConfigManager::setSavePath(const QString& path)
{
    SavePathConfig config = savePathConfig();
    config.savePath = path;
    setSavePathConfig(config);
}

QString ConfigManager::savePath() const
{
    return savePathConfig().savePath;
}

void ConfigManager::setFilenamePattern(const QString& pattern)
{
    FilenameConfig config = filenameConfig();
    config.filenamePattern = pattern;
    setFilenameConfig(config);
}

QString ConfigManager::filenamePattern() const
{
    return filenameConfig().filenamePattern;
}

QString ConfigManager::filenamePatternDefault() const
{
    return QStringLiteral("%F_%H-%M");
}

void ConfigManager::setDisabledTrayIcon(bool disabled)
{
    TrayConfig config = trayConfig();
    config.disabledTrayIcon = disabled;
    setTrayConfig(config);
}

bool ConfigManager::disabledTrayIcon() const
{
    return trayConfig().disabledTrayIcon;
}

void ConfigManager::setToolSize(CaptureTool::Type toolType, int size)
{
    EditorToolConfig config = editorToolConfig();
    if (toolType == CaptureTool::TYPE_TEXT) {
        config.drawFontSize = size;
    } else if (toolType == CaptureTool::TYPE_RECTANGLE) {
        config.drawRectangleSize = size;
    } else if (toolType == CaptureTool::TYPE_MARKER) {
        config.drawMarkerSize = size;
    } else if (toolType == CaptureTool::TYPE_PIXELATE) {
        config.drawPixelateSize = size;
    } else if (toolType == CaptureTool::TYPE_CIRCLECOUNT) {
        config.drawCircleCounterSize = size;
    } else if (toolType != CaptureTool::NONE) {
        config.drawThickness = size;
    }
    setEditorToolConfig(config);
}

int ConfigManager::toolSize(CaptureTool::Type toolType) const
{
    EditorToolConfig config = editorToolConfig();
    if (toolType == CaptureTool::TYPE_TEXT) {
        return config.drawFontSize;
    } else if (toolType == CaptureTool::TYPE_RECTANGLE) {
        return config.drawRectangleSize;
    } else if (toolType == CaptureTool::TYPE_MARKER) {
        return config.drawMarkerSize;
    } else if (toolType == CaptureTool::TYPE_PIXELATE) {
        return config.drawPixelateSize;
    } else if (toolType == CaptureTool::TYPE_CIRCLECOUNT) {
        return config.drawCircleCounterSize;
    } else {
        return config.drawThickness;
    }
}

// ========== 便捷访问方法 - SavePathConfig 域 ==========

bool ConfigManager::savePathFixed() const
{
    return savePathConfig().savePathFixed;
}

void ConfigManager::setSavePathFixed(bool val)
{
    SavePathConfig config = savePathConfig();
    config.savePathFixed = val;
    setSavePathConfig(config);
}

QString ConfigManager::saveAsFileExtension() const
{
    return savePathConfig().saveAsFileExtension;
}

void ConfigManager::setSaveAsFileExtension(const QString& val)
{
    SavePathConfig config = savePathConfig();
    config.saveAsFileExtension = val;
    setSavePathConfig(config);
}

// ========== 便捷访问方法 - PostCaptureActionConfig 域 ==========

bool ConfigManager::showAbortNotification() const
{
    return postCaptureActionConfig().showAbortNotification;
}

void ConfigManager::setShowAbortNotification(bool val)
{
    PostCaptureActionConfig config = postCaptureActionConfig();
    config.showAbortNotification = val;
    setPostCaptureActionConfig(config);
}

bool ConfigManager::saveAfterCopy() const
{
    return postCaptureActionConfig().saveAfterCopy;
}

void ConfigManager::setSaveAfterCopy(bool val)
{
    PostCaptureActionConfig config = postCaptureActionConfig();
    config.saveAfterCopy = val;
    setPostCaptureActionConfig(config);
}

bool ConfigManager::copyPathAfterSave() const
{
    return postCaptureActionConfig().copyPathAfterSave;
}

void ConfigManager::setCopyPathAfterSave(bool val)
{
    PostCaptureActionConfig config = postCaptureActionConfig();
    config.copyPathAfterSave = val;
    setPostCaptureActionConfig(config);
}

bool ConfigManager::saveLastRegion() const
{
    return savePathConfig().saveLastRegion;
}

void ConfigManager::setSaveLastRegion(bool val)
{
    SavePathConfig config = savePathConfig();
    config.saveLastRegion = val;
    setSavePathConfig(config);
}

// ========== 便捷访问方法 - UploadConfig 域 ==========

QString ConfigManager::uploadClientSecret() const
{
    return uploadConfig().uploadClientSecret;
}

void ConfigManager::setUploadClientSecret(const QString& val)
{
    UploadConfig config = uploadConfig();
    config.uploadClientSecret = val;
    setUploadConfig(config);
}

bool ConfigManager::copyURLAfterUpload() const
{
    return uploadConfig().copyURLAfterUpload;
}

void ConfigManager::setCopyURLAfterUpload(bool val)
{
    UploadConfig config = uploadConfig();
    config.copyURLAfterUpload = val;
    setUploadConfig(config);
}

bool ConfigManager::uploadWithoutConfirmation() const
{
    return uploadConfig().uploadWithoutConfirmation;
}

void ConfigManager::setUploadWithoutConfirmation(bool val)
{
    UploadConfig config = uploadConfig();
    config.uploadWithoutConfirmation = val;
    setUploadConfig(config);
}

int ConfigManager::uploadHistoryMax() const
{
    return uploadConfig().uploadHistoryMax;
}

void ConfigManager::setUploadHistoryMax(int val)
{
    UploadConfig config = uploadConfig();
    config.uploadHistoryMax = val;
    setUploadConfig(config);
}

// ========== 便捷访问方法 - EditorToolConfig 域 ==========

QColor ConfigManager::drawColor() const
{
    return editorToolConfig().drawColor;
}

void ConfigManager::setDrawColor(const QColor& val)
{
    EditorToolConfig config = editorToolConfig();
    config.drawColor = val;
    setEditorToolConfig(config);
}

int ConfigManager::drawThickness() const
{
    return editorToolConfig().drawThickness;
}

void ConfigManager::setDrawThickness(int val)
{
    EditorToolConfig config = editorToolConfig();
    config.drawThickness = val;
    setEditorToolConfig(config);
}

int ConfigManager::drawFontSize() const
{
    return editorToolConfig().drawFontSize;
}

void ConfigManager::setDrawFontSize(int val)
{
    EditorToolConfig config = editorToolConfig();
    config.drawFontSize = val;
    setEditorToolConfig(config);
}

int ConfigManager::drawCircleCounterSize() const
{
    return editorToolConfig().drawCircleCounterSize;
}

void ConfigManager::setDrawCircleCounterSize(int val)
{
    EditorToolConfig config = editorToolConfig();
    config.drawCircleCounterSize = val;
    setEditorToolConfig(config);
}

int ConfigManager::drawPixelateSize() const
{
    return editorToolConfig().drawPixelateSize;
}

void ConfigManager::setDrawPixelateSize(int val)
{
    EditorToolConfig config = editorToolConfig();
    config.drawPixelateSize = val;
    setEditorToolConfig(config);
}

int ConfigManager::drawRectangleSize() const
{
    return editorToolConfig().drawRectangleSize;
}

void ConfigManager::setDrawRectangleSize(int val)
{
    EditorToolConfig config = editorToolConfig();
    config.drawRectangleSize = val;
    setEditorToolConfig(config);
}

int ConfigManager::drawMarkerSize() const
{
    return editorToolConfig().drawMarkerSize;
}

void ConfigManager::setDrawMarkerSize(int val)
{
    EditorToolConfig config = editorToolConfig();
    config.drawMarkerSize = val;
    setEditorToolConfig(config);
}

bool ConfigManager::insecurePixelate() const
{
    return editorToolConfig().insecurePixelate;
}

void ConfigManager::setInsecurePixelate(bool val)
{
    EditorToolConfig config = editorToolConfig();
    config.insecurePixelate = val;
    setEditorToolConfig(config);
}

int ConfigManager::undoLimit() const
{
    return editorToolConfig().undoLimit;
}

void ConfigManager::setUndoLimit(int val)
{
    EditorToolConfig config = editorToolConfig();
    config.undoLimit = val;
    setEditorToolConfig(config);
}

bool ConfigManager::reverseArrow() const
{
    return editorToolConfig().reverseArrow;
}

void ConfigManager::setReverseArrow(bool val)
{
    EditorToolConfig config = editorToolConfig();
    config.reverseArrow = val;
    setEditorToolConfig(config);
}

// ========== 便捷访问方法 - 其他通用配置 ==========

QVector<QColor> ConfigManager::userColors() const
{
    return value("userColors").value<QVector<QColor>>();
}

void ConfigManager::setUserColors(const QVector<QColor>& val)
{
    setValue("userColors", QVariant::fromValue(val));
}

QString ConfigManager::uiLanguage() const
{
    return value("uiLanguage").toString();
}

void ConfigManager::setUiLanguage(const QString& val)
{
    setValue("uiLanguage", val);
}

QColor ConfigManager::uiColor() const
{
    return value("uiColor").value<QColor>();
}

void ConfigManager::setUiColor(const QColor& val)
{
    setValue("uiColor", val);
}

QColor ConfigManager::contrastUiColor() const
{
    return value("contrastUiColor").value<QColor>();
}

void ConfigManager::setContrastUiColor(const QColor& val)
{
    setValue("contrastUiColor", val);
}

bool ConfigManager::predefinedColorPaletteLarge() const
{
    return value("predefinedColorPaletteLarge").toBool();
}

void ConfigManager::setPredefinedColorPaletteLarge(bool val)
{
    setValue("predefinedColorPaletteLarge", val);
}

QString ConfigManager::fontFamily() const
{
    return value("fontFamily").toString();
}

void ConfigManager::setFontFamily(const QString& val)
{
    setValue("fontFamily", val);
}

bool ConfigManager::showHelp() const
{
    return value("showHelp").toBool();
}

void ConfigManager::setShowHelp(bool val)
{
    setValue("showHelp", val);
}

bool ConfigManager::showSidePanelButton() const
{
    return value("showSidePanelButton").toBool();
}

void ConfigManager::setShowSidePanelButton(bool val)
{
    setValue("showSidePanelButton", val);
}

bool ConfigManager::showDesktopNotification() const
{
    return value("showDesktopNotification").toBool();
}

void ConfigManager::setShowDesktopNotification(bool val)
{
    PostCaptureActionConfig config = postCaptureActionConfig();
    config.showDesktopNotification = val;
    setPostCaptureActionConfig(config);
}

bool ConfigManager::keepOpenAppLauncher() const
{
    return value("keepOpenAppLauncher").toBool();
}

void ConfigManager::setKeepOpenAppLauncher(bool val)
{
    setValue("keepOpenAppLauncher", val);
}

#if !defined(DISABLE_UPDATE_CHECKER)
bool ConfigManager::checkForUpdates() const
{
    return value("checkForUpdates").toBool();
}

void ConfigManager::setCheckForUpdates(bool val)
{
    setValue("checkForUpdates", val);
}
#endif

bool ConfigManager::allowMultipleGuiInstances() const
{
    return value("allowMultipleGuiInstances").toBool();
}

void ConfigManager::setAllowMultipleGuiInstances(bool val)
{
    setValue("allowMultipleGuiInstances", val);
}

bool ConfigManager::autoCloseIdleDaemon() const
{
    return value("autoCloseIdleDaemon").toBool();
}

void ConfigManager::setAutoCloseIdleDaemon(bool val)
{
    setValue("autoCloseIdleDaemon", val);
}

bool ConfigManager::showStartupLaunchMessage() const
{
    return value("showStartupLaunchMessage").toBool();
}

void ConfigManager::setShowStartupLaunchMessage(bool val)
{
    TrayConfig config = trayConfig();
    config.showStartupLaunchMessage = val;
    setTrayConfig(config);
}

bool ConfigManager::showQuitPrompt() const
{
    return value("showQuitPrompt").toBool();
}

void ConfigManager::setShowQuitPrompt(bool val)
{
    setValue("showQuitPrompt", val);
}

int ConfigManager::contrastOpacity() const
{
    return value("contrastOpacity").toInt();
}

void ConfigManager::setContrastOpacity(int val)
{
    setValue("contrastOpacity", val);
}

bool ConfigManager::historyConfirmationToDelete() const
{
    return value("historyConfirmationToDelete").toBool();
}

void ConfigManager::setHistoryConfirmationToDelete(bool val)
{
    UploadConfig config = uploadConfig();
    config.historyConfirmationToDelete = val;
    setUploadConfig(config);
}

bool ConfigManager::antialiasingPinZoom() const
{
    return value("antialiasingPinZoom").toBool();
}

void ConfigManager::setAntialiasingPinZoom(bool val)
{
    setValue("antialiasingPinZoom", val);
}

bool ConfigManager::useJpgForClipboard() const
{
    return value("useJpgForClipboard").toBool();
}

void ConfigManager::setUseJpgForClipboard(bool val)
{
    PostCaptureActionConfig config = postCaptureActionConfig();
    config.useJpgForClipboard = val;
    setPostCaptureActionConfig(config);
}

#if defined(Q_OS_MACOS)
bool ConfigManager::useNativeFullscreen() const
{
    return value("useNativeFullscreen").toBool();
}

void ConfigManager::setUseNativeFullscreen(bool val)
{
    setValue("useNativeFullscreen", val);
}
#endif

QString ConfigManager::ignoreUpdateToVersion() const
{
    return value("ignoreUpdateToVersion").toString();
}

void ConfigManager::setIgnoreUpdateToVersion(const QString& val)
{
    setValue("ignoreUpdateToVersion", val);
}

QList<CaptureTool::Type> ConfigManager::buttons() const
{
    return value("buttons").value<QList<CaptureTool::Type>>();
}

void ConfigManager::setButtons(const QList<CaptureTool::Type>& val)
{
    setValue("buttons", QVariant::fromValue(val));
}

bool ConfigManager::showMagnifier() const
{
    return value("showMagnifier").toBool();
}

void ConfigManager::setShowMagnifier(bool val)
{
    setValue("showMagnifier", val);
}

bool ConfigManager::squareMagnifier() const
{
    return value("squareMagnifier").toBool();
}

void ConfigManager::setSquareMagnifier(bool val)
{
    setValue("squareMagnifier", val);
}

bool ConfigManager::copyOnDoubleClick() const
{
    return value("copyOnDoubleClick").toBool();
}

void ConfigManager::setCopyOnDoubleClick(bool val)
{
    setValue("copyOnDoubleClick", val);
}

int ConfigManager::showSelectionGeometry() const
{
    return value("showSelectionGeometry").toInt();
}

void ConfigManager::setShowSelectionGeometry(int val)
{
    setValue("showSelectionGeometry", val);
}

int ConfigManager::jpegQuality() const
{
    return value("jpegQuality").toInt();
}

void ConfigManager::setJpegQuality(int val)
{
    PostCaptureActionConfig config = postCaptureActionConfig();
    config.jpegQuality = val;
    setPostCaptureActionConfig(config);
}

int ConfigManager::showSelectionGeometryHideTime() const
{
    return value("showSelectionGeometryHideTime").toInt();
}

void ConfigManager::setShowSelectionGeometryHideTime(int val)
{
    setValue("showSelectionGeometryHideTime", val);
}

#if defined(Q_OS_WIN)
bool ConfigManager::ignorePrntScrForcesSnipping() const
{
    return value("ignorePrntScrForcesSnipping").toBool();
}

void ConfigManager::setIgnorePrntScrForcesSnipping(bool val)
{
    setValue("ignorePrntScrForcesSnipping", val);
}
#endif

#if !defined(Q_OS_MACOS)
bool ConfigManager::captureActiveMonitor() const
{
    return value("captureActiveMonitor").toBool();
}

void ConfigManager::setCaptureActiveMonitor(bool val)
{
    setValue("captureActiveMonitor", val);
}
#endif

#if defined(Q_OS_LINUX)
bool ConfigManager::useX11LegacyScreenshot() const
{
    return value("useX11LegacyScreenshot").toBool();
}

void ConfigManager::setUseX11LegacyScreenshot(bool val)
{
    setValue("useX11LegacyScreenshot", val);
}
#endif

// ========== 特殊方法 ==========

bool ConfigManager::startupLaunch()
{
    QSettings settings(QSettings::NativeFormat,
                       QSettings::UserScope,
                       qApp->organizationName(),
                       qApp->applicationName());
    settings.beginGroup(QStringLiteral("General"));
    bool launch =
      settings.value(QStringLiteral("startupLaunch"), false).toBool();
    settings.endGroup();
    return launch;
}

void ConfigManager::setStartupLaunch(const bool value)
{
#if defined(Q_OS_LINUX)
    QDir().mkpath(QStandardPaths::writableLocation(
      QStandardPaths::ConfigLocation) +
                  QStringLiteral("/autostart/"));
    QFile linkFile(QStringLiteral(
      "/usr/share/applications/org.flameshot.Flameshot.desktop"));
    if (!linkFile.exists()) {
        linkFile.setFileName(
          QStringLiteral("/usr/local/share/applications/flameshot.desktop"));
    }
    if (!linkFile.exists()) {
        linkFile.setFileName(QStandardPaths::writableLocation(
                               QStandardPaths::ApplicationsLocation) +
                             QStringLiteral("/flameshot.desktop"));
    }
    if (!linkFile.exists()) {
        linkFile.setFileName(QStandardPaths::writableLocation(
                               QStandardPaths::ApplicationsLocation) +
                             QStringLiteral("/org.flameshot.Flameshot.desktop"));
    }
    QString linkPath = QStandardPaths::writableLocation(
                         QStandardPaths::ConfigLocation) +
                       QStringLiteral("/autostart/flameshot.desktop");
    if (value) {
        if (!linkFile.link(linkPath)) {
            if (QFile(linkPath).exists()) {
                QFile(linkPath).remove();
                linkFile.link(linkPath);
            } else {
                // if link does not work, we copy the file
                linkFile.copy(linkPath);
                QFile f(linkPath);
                f.setPermissions(f.permissions() | QFileDevice::WriteUser |
                                 QFileDevice::ReadOwner);
            }
        }
    } else {
        QFile autostartFile(linkPath);
        if (autostartFile.exists()) {
            autostartFile.remove();
        }
    }
#elif defined(Q_OS_MACOS)
    QString launchAgentPlist =
      QStandardPaths::writableLocation(QStandardPaths::HomeLocation) +
      QStringLiteral(
        "/Library/LaunchAgents/org.flameshot.Flameshot.plist");
    if (value) {
        QFile plistFile(launchAgentPlist);
        if (!plistFile.exists()) {
            plistFile.open(QIODevice::WriteOnly | QIODevice::Text);
            QTextStream out(&plistFile);
            out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
            out << "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" "
                   "\"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n";
            out << "<plist version=\"1.0\">\n";
            out << "<dict>\n";
            out << "    <key>Label</key>\n";
            out << "    <string>org.flameshot.Flameshot</string>\n";
            out << "    <key>ProgramArguments</key>\n";
            out << "    <array>\n";
            out << "        <string>/usr/local/bin/flameshot</string>\n";
            out << "    </array>\n";
            out << "    <key>RunAtLoad</key>\n";
            out << "    <true/>\n";
            out << "</dict>\n";
            out << "</plist>\n";
            plistFile.close();
        }
    } else {
        QFile plistFile(launchAgentPlist);
        if (plistFile.exists()) {
            plistFile.remove();
        }
    }
#elif defined(Q_OS_WIN)
    QSettings settings(
      "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run",
      QSettings::NativeFormat);
    QString applicationPath =
      QDir::toNativeSeparators(QCoreApplication::applicationFilePath());
    if (value) {
        settings.setValue("Flameshot", applicationPath);
    } else {
        settings.remove("Flameshot");
    }
#endif
    setValue("startupLaunch", value);
}

void ConfigManager::setAllTheButtons()
{
    QList<CaptureTool::Type> allButtons;
    for (int i = CaptureTool::TYPE_SELECTION;
         i <= CaptureTool::TYPE_CANCEL;
         ++i) {
        CaptureTool::Type t = static_cast<CaptureTool::Type>(i);
        if (t != CaptureTool::TYPE_COPY && t != CaptureTool::TYPE_SAVE &&
            t != CaptureTool::TYPE_EXIT && t != CaptureTool::TYPE_IMAGEUPLOADER &&
            t != CaptureTool::TYPE_ACCEPT && t != CaptureTool::TYPE_CANCEL &&
            t != CaptureTool::TYPE_REDO && t != CaptureTool::TYPE_UNDO &&
            t != CaptureTool::TYPE_PIN && t != CaptureTool::TYPE_TEXT) {
            allButtons.append(t);
        }
    }
    setButtons(allButtons);
}

// ========== 快捷键访问 ==========

bool ConfigManager::setShortcut(const QString& actionName, const QString& shortcut)
{
    qDebug() << actionName;
    static QVector<QKeySequence> reservedShortcuts = {
#if defined(Q_OS_MACOS)
        Qt::CTRL | Qt::Key_Backspace,
        Qt::Key_Escape,
#else
        Qt::Key_Backspace,
        Qt::Key_Escape,
#endif
    };

    if (hasError()) {
        return false;
    }

    bool errorFlag = false;

    m_settings.beginGroup(CONFIG_GROUP_SHORTCUTS);
    if (shortcut.isEmpty()) {
        setValue(actionName, "");
    } else if (reservedShortcuts.contains(QKeySequence(shortcut))) {
        errorFlag = true;
    } else {
        errorFlag = false;
        QString newShortcut = KeySequence().value(shortcut).toString();
        for (auto& otherAction : m_settings.allKeys()) {
            if (actionName == otherAction) {
                continue;
            }
            QString existingShortcut =
              KeySequence().value(m_settings.value(otherAction)).toString();
            if (newShortcut == existingShortcut) {
                errorFlag = true;
                goto done;
            }
        }
        m_settings.setValue(actionName, KeySequence().value(shortcut));
    }
done:
    m_settings.endGroup();

    if (!errorFlag) {
        emit shortcutChanged(actionName, shortcut);
    }
    return !errorFlag;
}

QString ConfigManager::shortcut(const QString& actionName) const
{
    QString setting = QStringLiteral(CONFIG_GROUP_SHORTCUTS "/") + actionName;
    QString shortcut = value(setting).toString();
    if (!m_settings.contains(setting)) {
        m_settings.beginGroup(CONFIG_GROUP_SHORTCUTS);
        for (auto& otherAction : m_settings.allKeys()) {
            if (m_settings.value(otherAction) == shortcut) {
                m_settings.endGroup();
                return {};
            }
        }
        m_settings.endGroup();
    }
    return shortcut;
}

// ========== 通用访问方法 ==========

void ConfigManager::setValue(const QString& key, const QVariant& value)
{
    assertKeyRecognized(key);
    if (!hasError()) {
        m_skipNextErrorCheck = true;
        auto val = valueHandler(key)->representation(value);
        m_settings.setValue(key, val);
    }
}

QVariant ConfigManager::value(const QString& key) const
{
    assertKeyRecognized(key);

    auto val = m_settings.value(key);

    auto handler = valueHandler(key);

    if (val.isValid() && !handler->check(val)) {
        setErrorState(true);
    }
    if (m_hasError) {
        return handler->fallback();
    }

    return handler->value(val);
}

void ConfigManager::remove(const QString& key)
{
    m_settings.remove(key);
}

void ConfigManager::resetValue(const QString& key)
{
    m_settings.setValue(key, valueHandler(key)->fallback());
}

void ConfigManager::setDefaultSettings()
{
    for (const auto& key : m_settings.allKeys()) {
        if (isShortcut(key)) {
            continue;
        }
        m_settings.remove(key);
    }
    m_settings.sync();
    refreshAllDomains();
}

QString ConfigManager::configFilePath() const
{
    return m_settings.fileName();
}

// ========== 信息方法 ==========

QSet<QString>& ConfigManager::recognizedGeneralOptions()
{
    auto keys = ::recognizedGeneralOptions.keys();
    static QSet<QString> options = QSet<QString>(keys.begin(), keys.end());
    return options;
}

QSet<QString>& ConfigManager::recognizedShortcutNames()
{
    auto keys = recognizedShortcuts.keys();
    static QSet<QString> names = QSet<QString>(keys.begin(), keys.end());
    return names;
}

QSet<QString> ConfigManager::keysFromGroup(const QString& group) const
{
    QSet<QString> keys;
    for (const QString& key : m_settings.allKeys()) {
        if (group == CONFIG_GROUP_GENERAL && !key.contains('/')) {
            keys.insert(key);
        } else if (key.startsWith(group + "/")) {
            keys.insert(baseName(key));
        }
    }
    return keys;
}

// ========== 错误处理 ==========

bool ConfigManager::checkForErrors(AbstractLogger* log) const
{
    return checkUnrecognizedSettings(log) && checkShortcutConflicts(log) &&
           checkSemantics(log);
}

bool ConfigManager::checkUnrecognizedSettings(AbstractLogger* log,
                                              QList<QString>* offenders) const
{
    QSet<QString> generalKeys = keysFromGroup(CONFIG_GROUP_GENERAL),
                  shortcutKeys = keysFromGroup(CONFIG_GROUP_SHORTCUTS),
                  recognizedGeneralKeys = recognizedGeneralOptions(),
                  recognizedShortcutKeys = recognizedShortcutNames();

    generalKeys.subtract(recognizedGeneralKeys);
    shortcutKeys.subtract(recognizedShortcutKeys);

    bool ok = generalKeys.isEmpty() && shortcutKeys.isEmpty();
    if (log != nullptr || offenders != nullptr) {
        for (const QString& key : generalKeys) {
            if (log) {
                *log << QObject::tr("Unrecognized setting: '%1'\n").arg(key);
            }
            if (offenders) {
                offenders->append(key);
            }
        }
        for (const QString& key : shortcutKeys) {
            if (log) {
                *log << QObject::tr("Unrecognized shortcut name: '%1'.\n").arg(key);
            }
            if (offenders) {
                offenders->append(QStringLiteral(CONFIG_GROUP_SHORTCUTS "/") + key);
            }
        }
    }
    return ok;
}

bool ConfigManager::checkShortcutConflicts(AbstractLogger* log) const
{
    bool ok = true;
    m_settings.beginGroup(CONFIG_GROUP_SHORTCUTS);
    QStringList shortcuts = m_settings.allKeys();
    QStringList reportedInLog;
    for (auto key1 = shortcuts.begin(); key1 != shortcuts.end(); ++key1) {
        for (auto key2 = key1 + 1; key2 != shortcuts.end(); ++key2) {
            QString value1 = m_settings.value(*key1).toString(),
                    value2 = m_settings.value(*key2).toString();
            if (!(value1.isEmpty() || !m_settings.contains(*key1) ||
                  !m_settings.contains(*key2) || value1 != value2)) {
                ok = false;
                if (log == nullptr) {
                    break;
                } else if (!reportedInLog.contains(*key1) &&
                           !reportedInLog.contains(*key2)) {
                    reportedInLog.append(*key1);
                    reportedInLog.append(*key2);
                    *log << QObject::tr("Shortcut conflict: '%1' and '%2' "
                               "have the same shortcut: %3\n")
                              .arg(*key1, *key2, value1);
                }
            }
        }
    }
    m_settings.endGroup();
    return ok;
}

bool ConfigManager::checkSemantics(AbstractLogger* log,
                                   QList<QString>* offenders) const
{
    QStringList allKeys = m_settings.allKeys();
    bool ok = true;
    for (const QString& key : allKeys) {
        if (!recognizedGeneralOptions().contains(key) &&
            (!isShortcut(key) ||
             !recognizedShortcutNames().contains(baseName(key)))) {
            continue;
        }
        QVariant val = m_settings.value(key);
        auto valueHandler = this->valueHandler(key);
        if (val.isValid() && !valueHandler->check(val)) {
            ok = false;
            if (log == nullptr && offenders == nullptr) {
                break;
            }
            if (log != nullptr) {
                *log << QObject::tr("Bad value in '%1'. Expected: %2\n")
                          .arg(key, valueHandler->expected());
            }
            if (offenders != nullptr) {
                offenders->append(key);
            }
        }
    }
    return ok;
}

void ConfigManager::checkAndHandleError() const
{
    if (!QFile(m_settings.fileName()).exists()) {
        setErrorState(false);
    } else {
        setErrorState(!checkForErrors());
    }

    ensureFileWatched();
}

void ConfigManager::setErrorState(bool error) const
{
    bool hadError = m_hasError;
    m_hasError = error;
    if (!hadError && m_hasError) {
        QString msg = errorMessage();
        AbstractLogger::error() << msg;
        emit instance()->error();
    } else if (hadError && !m_hasError) {
        auto msg =
          QObject::tr("You have successfully resolved the configuration error.");
        AbstractLogger::info() << msg;
        emit instance()->errorResolved();
    }
}

bool ConfigManager::hasError() const
{
    if (m_errorCheckPending) {
        checkAndHandleError();
        m_errorCheckPending = false;
    }
    return m_hasError;
}

QString ConfigManager::errorMessage() const
{
    return QObject::tr(
      "The configuration contains an error. Open configuration to resolve.");
}

// ========== 私有辅助方法 ==========

void ConfigManager::ensureFileWatched() const
{
    QFile file(m_settings.fileName());
    if (!file.exists()) {
        if (file.open(QFileDevice::WriteOnly)) {
            file.close();
        }
    }
    if (m_configWatcher != nullptr && m_configWatcher->files().isEmpty() &&
        qApp != nullptr
    ) {
        m_configWatcher->addPath(m_settings.fileName());
    }
}

QSharedPointer<ValueHandler> ConfigManager::valueHandler(
  const QString& key) const
{
    QSharedPointer<ValueHandler> handler;
    if (isShortcut(key)) {
        handler = recognizedShortcuts.value(
          baseName(key), QSharedPointer<KeySequence>(new KeySequence()));
    } else {
        handler = ::recognizedGeneralOptions.value(key);
    }
    return handler;
}

void ConfigManager::assertKeyRecognized(const QString& key) const
{
    bool recognized = isShortcut(key)
                        ? recognizedShortcutNames().contains(baseName(key))
                        : ::recognizedGeneralOptions.contains(key);
    if (!recognized) {
#if defined(QT_DEBUG)
        throw std::logic_error(
          QObject::tr("Bad config key '%1' in ConfigManager. Please report "
             "this as a bug.")
            .arg(key)
            .toStdString());
#else
        setErrorState(true);
#endif
    }
}

bool ConfigManager::isShortcut(const QString& key) const
{
    return m_settings.group() == QStringLiteral(CONFIG_GROUP_SHORTCUTS) ||
           key.startsWith(QStringLiteral(CONFIG_GROUP_SHORTCUTS "/"));
}

QString ConfigManager::baseName(const QString& key) const
{
    return QFileInfo(key).baseName();
}

void ConfigManager::cleanUnusedKeys(const QString& group, const QSet<QString>& keys) const
{
    Q_UNUSED(group);
    Q_UNUSED(keys);
}

// ========== 域变更检测与信号发射 ==========

void ConfigManager::checkDomainChangeAndEmit(const SavePathConfig& oldConfig,
                                             const SavePathConfig& newConfig)
{
    if (oldConfig != newConfig) {
        emit savePathConfigChanged(newConfig);
    }
}

void ConfigManager::checkDomainChangeAndEmit(const FilenameConfig& oldConfig,
                                             const FilenameConfig& newConfig)
{
    if (oldConfig != newConfig) {
        emit filenameConfigChanged(newConfig);
    }
}

void ConfigManager::checkDomainChangeAndEmit(const UploadConfig& oldConfig,
                                             const UploadConfig& newConfig)
{
    if (oldConfig != newConfig) {
        emit uploadConfigChanged(newConfig);
    }
}

void ConfigManager::checkDomainChangeAndEmit(const TrayConfig& oldConfig,
                                             const TrayConfig& newConfig)
{
    if (oldConfig != newConfig) {
        emit trayConfigChanged(newConfig);
    }
}

void ConfigManager::checkDomainChangeAndEmit(const PostCaptureActionConfig& oldConfig,
                                             const PostCaptureActionConfig& newConfig)
{
    if (oldConfig != newConfig) {
        emit postCaptureActionConfigChanged(newConfig);
    }
}

void ConfigManager::checkDomainChangeAndEmit(const EditorToolConfig& oldConfig,
                                             const EditorToolConfig& newConfig)
{
    if (oldConfig != newConfig) {
        emit editorToolConfigChanged(newConfig);
    }
}

// ========== RuntimeConfigOverlay 支持 ==========

RuntimeConfigOverlay ConfigManager::runtimeOverlay() const
{
    return m_runtimeOverlay;
}

void ConfigManager::setRuntimeOverlay(const RuntimeConfigOverlay& overlay)
{
    RuntimeConfigOverlay oldOverlay = m_runtimeOverlay;
    m_runtimeOverlay = overlay;

    // 触发受影响域的变更信号
    if (oldOverlay.hasSavePath != overlay.hasSavePath ||
        oldOverlay.savePath != overlay.savePath ||
        oldOverlay.hasUseLastRegion != overlay.hasUseLastRegion ||
        oldOverlay.useLastRegion != overlay.useLastRegion) {
        emit savePathConfigChanged(savePathConfig());
    }
    if (oldOverlay.hasFilenamePattern != overlay.hasFilenamePattern ||
        oldOverlay.filenamePattern != overlay.filenamePattern) {
        emit filenameConfigChanged(filenameConfig());
    }
    if (oldOverlay.hasDisabledTrayIcon != overlay.hasDisabledTrayIcon ||
        oldOverlay.disabledTrayIcon != overlay.disabledTrayIcon) {
        emit trayConfigChanged(trayConfig());
    }
    if (oldOverlay.hasShowDesktopNotification != overlay.hasShowDesktopNotification ||
        oldOverlay.showDesktopNotification != overlay.showDesktopNotification) {
        emit postCaptureActionConfigChanged(postCaptureActionConfig());
    }
}

void ConfigManager::clearRuntimeOverlay()
{
    RuntimeConfigOverlay oldOverlay = m_runtimeOverlay;
    m_runtimeOverlay = RuntimeConfigOverlay();

    // 触发受影响域的变更信号
    if (oldOverlay.hasSavePath || oldOverlay.hasUseLastRegion) {
        emit savePathConfigChanged(savePathConfig());
    }
    if (oldOverlay.hasFilenamePattern) {
        emit filenameConfigChanged(filenameConfig());
    }
    if (oldOverlay.hasDisabledTrayIcon) {
        emit trayConfigChanged(trayConfig());
    }
    if (oldOverlay.hasShowDesktopNotification) {
        emit postCaptureActionConfigChanged(postCaptureActionConfig());
    }
}

// ========== 域刷新方法 ==========

void ConfigManager::refreshAllDomains()
{
    refreshSavePathConfig();
    refreshFilenameConfig();
    refreshUploadConfig();
    refreshTrayConfig();
    refreshPostCaptureActionConfig();
    refreshEditorToolConfig();
    refreshShortcutConfig();
}

void ConfigManager::refreshSavePathConfig()
{
    emit savePathConfigChanged(savePathConfig());
}

void ConfigManager::refreshFilenameConfig()
{
    emit filenameConfigChanged(filenameConfig());
}

void ConfigManager::refreshUploadConfig()
{
    emit uploadConfigChanged(uploadConfig());
}

void ConfigManager::refreshTrayConfig()
{
    emit trayConfigChanged(trayConfig());
}

void ConfigManager::refreshPostCaptureActionConfig()
{
    emit postCaptureActionConfigChanged(postCaptureActionConfig());
}

void ConfigManager::refreshEditorToolConfig()
{
    emit editorToolConfigChanged(editorToolConfig());
}

void ConfigManager::refreshShortcutConfig()
{
    emit shortcutChanged(QString(), QString());
}

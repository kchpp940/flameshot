// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#pragma once

#include "configdomains.h"
#include "widgets/capture/capturetoolbutton.h"

#include <QObject>
#include <QSettings>
#include <QVariant>

class QFileSystemWatcher;
class ValueHandler;
template<class T> class QSharedPointer;
class AbstractLogger;

/**
 * @brief ConfigManager - 统一配置访问层
 *
 * 提供类型安全的配置访问接口，将配置按功能域进行组织。
 * 所有配置读写都应通过此类进行，避免直接操作零散的配置key。
 *
 * 配置域：
 * - SavePathConfig: 保存路径相关
 * - FilenameConfig: 文件名模板相关
 * - UploadConfig: 上传设置相关
 * - TrayConfig: 托盘图标相关
 * - PostCaptureActionConfig: 截图后动作相关
 * - EditorToolConfig: 编辑器默认工具参数相关
 * - ShortcutConfig: 快捷键相关（通过独立方法访问）
 */
class ConfigManager : public QObject
{
    Q_OBJECT

public:
    static ConfigManager* instance();

    // ========== 配置域访问方法 ==========

    SavePathConfig savePathConfig() const;
    void setSavePathConfig(const SavePathConfig& config);

    FilenameConfig filenameConfig() const;
    void setFilenameConfig(const FilenameConfig& config);

    UploadConfig uploadConfig() const;
    void setUploadConfig(const UploadConfig& config);

    TrayConfig trayConfig() const;
    void setTrayConfig(const TrayConfig& config);

    PostCaptureActionConfig postCaptureActionConfig() const;
    void setPostCaptureActionConfig(const PostCaptureActionConfig& config);

    EditorToolConfig editorToolConfig() const;
    void setEditorToolConfig(const EditorToolConfig& config);

    // ========== RuntimeConfigOverlay 支持 ==========

    RuntimeConfigOverlay runtimeOverlay() const;
    void setRuntimeOverlay(const RuntimeConfigOverlay& overlay);
    void clearRuntimeOverlay();

    // ========== 域刷新方法（导入、重置、外部文件变化后调用） ==========

    void refreshAllDomains();
    void refreshSavePathConfig();
    void refreshFilenameConfig();
    void refreshUploadConfig();
    void refreshTrayConfig();
    void refreshPostCaptureActionConfig();
    void refreshEditorToolConfig();
    void refreshShortcutConfig();

    // ========== 单值便捷访问方法（向后兼容） ==========

    void setSavePath(const QString& path);
    QString savePath() const;

    void setFilenamePattern(const QString& pattern);
    QString filenamePattern() const;
    QString filenamePatternDefault() const;

    void setDisabledTrayIcon(bool disabled);
    bool disabledTrayIcon() const;

    void setToolSize(CaptureTool::Type toolType, int size);
    int toolSize(CaptureTool::Type toolType) const;

    QVector<QColor> userColors() const;
    void setUserColors(const QVector<QColor>& val);

    bool savePathFixed() const;
    void setSavePathFixed(bool val);

    QString uiLanguage() const;
    void setUiLanguage(const QString& val);

    QColor uiColor() const;
    void setUiColor(const QColor& val);

    QColor contrastUiColor() const;
    void setContrastUiColor(const QColor& val);

    QColor drawColor() const;
    void setDrawColor(const QColor& val);

    bool predefinedColorPaletteLarge() const;
    void setPredefinedColorPaletteLarge(bool val);

    QString fontFamily() const;
    void setFontFamily(const QString& val);

    bool showHelp() const;
    void setShowHelp(bool val);

    bool showSidePanelButton() const;
    void setShowSidePanelButton(bool val);

    bool showDesktopNotification() const;
    void setShowDesktopNotification(bool val);

    bool showAbortNotification() const;
    void setShowAbortNotification(bool val);

    int drawThickness() const;
    void setDrawThickness(int val);

    int drawFontSize() const;
    void setDrawFontSize(int val);

    int drawCircleCounterSize() const;
    void setDrawCircleCounterSize(int val);

    int drawPixelateSize() const;
    void setDrawPixelateSize(int val);

    int drawRectangleSize() const;
    void setDrawRectangleSize(int val);

    int drawMarkerSize() const;
    void setDrawMarkerSize(int val);

    bool keepOpenAppLauncher() const;
    void setKeepOpenAppLauncher(bool val);

#if !defined(DISABLE_UPDATE_CHECKER)
    bool checkForUpdates() const;
    void setCheckForUpdates(bool val);
#endif

    bool allowMultipleGuiInstances() const;
    void setAllowMultipleGuiInstances(bool val);

    bool autoCloseIdleDaemon() const;
    void setAutoCloseIdleDaemon(bool val);

    bool showStartupLaunchMessage() const;
    void setShowStartupLaunchMessage(bool val);

    bool showQuitPrompt() const;
    void setShowQuitPrompt(bool val);

    int contrastOpacity() const;
    void setContrastOpacity(int val);

    bool copyURLAfterUpload() const;
    void setCopyURLAfterUpload(bool val);

    bool historyConfirmationToDelete() const;
    void setHistoryConfirmationToDelete(bool val);

    int uploadHistoryMax() const;
    void setUploadHistoryMax(int val);

    bool saveAfterCopy() const;
    void setSaveAfterCopy(bool val);

    bool copyPathAfterSave() const;
    void setCopyPathAfterSave(bool val);

    QString saveAsFileExtension() const;
    void setSaveAsFileExtension(const QString& val);

    bool antialiasingPinZoom() const;
    void setAntialiasingPinZoom(bool val);

    bool useJpgForClipboard() const;
    void setUseJpgForClipboard(bool val);

#if defined(Q_OS_MACOS)
    bool useNativeFullscreen() const;
    void setUseNativeFullscreen(bool val);
#endif

    bool uploadWithoutConfirmation() const;
    void setUploadWithoutConfirmation(bool val);

    QString ignoreUpdateToVersion() const;
    void setIgnoreUpdateToVersion(const QString& val);

    int undoLimit() const;
    void setUndoLimit(int val);

    QList<CaptureTool::Type> buttons() const;
    void setButtons(const QList<CaptureTool::Type>& val);

    bool showMagnifier() const;
    void setShowMagnifier(bool val);

    bool squareMagnifier() const;
    void setSquareMagnifier(bool val);

    bool copyOnDoubleClick() const;
    void setCopyOnDoubleClick(bool val);

    QString uploadClientSecret() const;
    void setUploadClientSecret(const QString& val);

    bool saveLastRegion() const;
    void setSaveLastRegion(bool val);

    int showSelectionGeometry() const;
    void setShowSelectionGeometry(int val);

    int jpegQuality() const;
    void setJpegQuality(int val);

    bool reverseArrow() const;
    void setReverseArrow(bool val);

    bool insecurePixelate() const;
    void setInsecurePixelate(bool val);

    int showSelectionGeometryHideTime() const;
    void setShowSelectionGeometryHideTime(int val);

#if defined(Q_OS_WIN)
    bool ignorePrntScrForcesSnipping() const;
    void setIgnorePrntScrForcesSnipping(bool val);
#endif

#if !defined(Q_OS_MACOS)
    bool captureActiveMonitor() const;
    void setCaptureActiveMonitor(bool val);
#endif

#if defined(Q_OS_LINUX)
    bool useX11LegacyScreenshot() const;
    void setUseX11LegacyScreenshot(bool val);
#endif

    // SPECIAL CASES
    bool startupLaunch();
    void setStartupLaunch(const bool);
    void setAllTheButtons();

    // ========== 快捷键访问 ==========

    bool setShortcut(const QString& actionName, const QString& shortcut);
    QString shortcut(const QString& actionName) const;

    // ========== 通用访问方法 ==========

    void setValue(const QString& key, const QVariant& value);
    QVariant value(const QString& key) const;
    void remove(const QString& key);
    void resetValue(const QString& key);

    void setDefaultSettings();
    QString configFilePath() const;

    // ========== 信息方法 ==========

    static QSet<QString>& recognizedGeneralOptions();
    static QSet<QString>& recognizedShortcutNames();
    QSet<QString> keysFromGroup(const QString& group) const;

    // ========== 错误处理 ==========

    bool checkForErrors(AbstractLogger* log = nullptr) const;
    bool checkUnrecognizedSettings(AbstractLogger* log = nullptr,
                                   QList<QString>* offenders = nullptr) const;
    bool checkShortcutConflicts(AbstractLogger* log = nullptr) const;
    bool checkSemantics(AbstractLogger* log = nullptr,
                        QList<QString>* offenders = nullptr) const;
    void checkAndHandleError() const;
    void setErrorState(bool error) const;
    bool hasError() const;
    QString errorMessage() const;

signals:
    void savePathConfigChanged(const SavePathConfig& config);
    void filenameConfigChanged(const FilenameConfig& config);
    void uploadConfigChanged(const UploadConfig& config);
    void trayConfigChanged(const TrayConfig& config);
    void postCaptureActionConfigChanged(const PostCaptureActionConfig& config);
    void editorToolConfigChanged(const EditorToolConfig& config);
    void shortcutChanged(const QString& actionName, const QString& shortcut);

    void error() const;
    void errorResolved() const;
    void fileChanged() const;

private:
    explicit ConfigManager();
    ~ConfigManager() = default;

    mutable QSettings m_settings;
    RuntimeConfigOverlay m_runtimeOverlay;

    static bool m_hasError;
    static bool m_errorCheckPending;
    static bool m_skipNextErrorCheck;
    static QSharedPointer<QFileSystemWatcher> m_configWatcher;

    void ensureFileWatched() const;
    QSharedPointer<ValueHandler> valueHandler(const QString& key) const;
    void assertKeyRecognized(const QString& key) const;
    bool isShortcut(const QString& key) const;
    QString baseName(const QString& key) const;
    void cleanUnusedKeys(const QString& group, const QSet<QString>& keys) const;

    void checkDomainChangeAndEmit(const SavePathConfig& oldConfig,
                                  const SavePathConfig& newConfig);
    void checkDomainChangeAndEmit(const FilenameConfig& oldConfig,
                                  const FilenameConfig& newConfig);
    void checkDomainChangeAndEmit(const UploadConfig& oldConfig,
                                  const UploadConfig& newConfig);
    void checkDomainChangeAndEmit(const TrayConfig& oldConfig,
                                  const TrayConfig& newConfig);
    void checkDomainChangeAndEmit(const PostCaptureActionConfig& oldConfig,
                                  const PostCaptureActionConfig& newConfig);
    void checkDomainChangeAndEmit(const EditorToolConfig& oldConfig,
                                  const EditorToolConfig& newConfig);
};

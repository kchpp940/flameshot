// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#pragma once

#include "configmanager.h"
#include "widgets/capture/capturetoolbutton.h"

#include <QStringList>
#include <QVariant>
#include <QVector>

class AbstractLogger;

/**
 * @brief ConfigHandler - 向后兼容的外观类
 *
 * 所有功能已委托给 ConfigManager。
 * 新代码应直接使用 ConfigManager。
 * 此类保留用于保持与现有代码的兼容性。
 *
 * @deprecated 请使用 ConfigManager 替代
 */
class ConfigHandler : public QObject
{
    Q_OBJECT

public:
    explicit ConfigHandler();

    static ConfigHandler* getInstance();

    // ========== 便捷访问方法（委托给 ConfigManager）==========

    QVector<QColor> userColors() { return m_manager->value("userColors").value<QVector<QColor>>(); }
    void setUserColors(const QVector<QColor>& val) { m_manager->setValue("userColors", QVariant::fromValue(val)); }

    QString savePath() { return m_manager->savePath(); }
    void setSavePath(const QString& val) { m_manager->setSavePath(val); }

    bool savePathFixed() { return m_manager->savePathFixed(); }
    void setSavePathFixed(bool val) {
        SavePathConfig c = m_manager->savePathConfig();
        c.savePathFixed = val;
        m_manager->setSavePathConfig(c);
    }

    QString uiLanguage() { return m_manager->value("uiLanguage").toString(); }
    void setUiLanguage(const QString& val) { m_manager->setValue("uiLanguage", val); }

    QColor uiColor() { return m_manager->value("uiColor").value<QColor>(); }
    void setUiColor(const QColor& val) { m_manager->setValue("uiColor", val); }

    QColor contrastUiColor() { return m_manager->value("contrastUiColor").value<QColor>(); }
    void setContrastUiColor(const QColor& val) { m_manager->setValue("contrastUiColor", val); }

    QColor drawColor() { return m_manager->drawColor(); }
    void setDrawColor(const QColor& val) { m_manager->setDrawColor(val); }

    bool predefinedColorPaletteLarge() { return m_manager->value("predefinedColorPaletteLarge").toBool(); }
    void setPredefinedColorPaletteLarge(bool val) { m_manager->setValue("predefinedColorPaletteLarge", val); }

    QString fontFamily() { return m_manager->value("fontFamily").toString(); }
    void setFontFamily(const QString& val) { m_manager->setValue("fontFamily", val); }

    bool showHelp() { return m_manager->value("showHelp").toBool(); }
    void setShowHelp(bool val) { m_manager->setValue("showHelp", val); }

    bool showSidePanelButton() { return m_manager->value("showSidePanelButton").toBool(); }
    void setShowSidePanelButton(bool val) { m_manager->setValue("showSidePanelButton", val); }

    bool showDesktopNotification() { return m_manager->showDesktopNotification(); }
    void setShowDesktopNotification(bool val) { m_manager->setShowDesktopNotification(val); }

    bool showAbortNotification() { return m_manager->showAbortNotification(); }
    void setShowAbortNotification(bool val) { m_manager->setShowAbortNotification(val); }

    QString filenamePattern() { return m_manager->filenamePattern(); }
    void setFilenamePattern(const QString& val) { m_manager->setFilenamePattern(val); }

    bool disabledTrayIcon() { return m_manager->disabledTrayIcon(); }
    void setDisabledTrayIcon(bool val) { m_manager->setDisabledTrayIcon(val); }

    int drawThickness() { return m_manager->drawThickness(); }
    void setDrawThickness(int val) { m_manager->setDrawThickness(val); }

    int drawFontSize() { return m_manager->drawFontSize(); }
    void setDrawFontSize(int val) { m_manager->setDrawFontSize(val); }

    int drawCircleCounterSize() { return m_manager->drawCircleCounterSize(); }
    void setDrawCircleCounterSize(int val) { m_manager->setDrawCircleCounterSize(val); }

    int drawPixelateSize() { return m_manager->drawPixelateSize(); }
    void setDrawPixelateSize(int val) { m_manager->setDrawPixelateSize(val); }

    int drawRectangleSize() { return m_manager->drawRectangleSize(); }
    void setDrawRectangleSize(int val) { m_manager->setDrawRectangleSize(val); }

    int drawMarkerSize() { return m_manager->drawMarkerSize(); }
    void setDrawMarkerSize(int val) { m_manager->setDrawMarkerSize(val); }

    bool keepOpenAppLauncher() { return m_manager->value("keepOpenAppLauncher").toBool(); }
    void setKeepOpenAppLauncher(bool val) { m_manager->setValue("keepOpenAppLauncher", val); }

#if !defined(DISABLE_UPDATE_CHECKER)
    bool checkForUpdates() { return m_manager->value("checkForUpdates").toBool(); }
    void setCheckForUpdates(bool val) { m_manager->setValue("checkForUpdates", val); }
#endif

    bool allowMultipleGuiInstances() { return m_manager->value("allowMultipleGuiInstances").toBool(); }
    void setAllowMultipleGuiInstances(bool val) { m_manager->setValue("allowMultipleGuiInstances", val); }

    bool autoCloseIdleDaemon() { return m_manager->value("autoCloseIdleDaemon").toBool(); }
    void setAutoCloseIdleDaemon(bool val) { m_manager->setValue("autoCloseIdleDaemon", val); }

    bool showStartupLaunchMessage() { return m_manager->showStartupLaunchMessage(); }
    void setShowStartupLaunchMessage(bool val) { m_manager->setShowStartupLaunchMessage(val); }

    bool showQuitPrompt() { return m_manager->showQuitPrompt(); }
    void setShowQuitPrompt(bool val) { m_manager->setShowQuitPrompt(val); }

    int contrastOpacity() { return m_manager->value("contrastOpacity").toInt(); }
    void setContrastOpacity(int val) { m_manager->setValue("contrastOpacity", val); }

    bool copyURLAfterUpload() { return m_manager->copyURLAfterUpload(); }
    void setCopyURLAfterUpload(bool val) { m_manager->setCopyURLAfterUpload(val); }

    bool historyConfirmationToDelete() { return m_manager->historyConfirmationToDelete(); }
    void setHistoryConfirmationToDelete(bool val) { m_manager->setHistoryConfirmationToDelete(val); }

    int uploadHistoryMax() { return m_manager->uploadHistoryMax(); }
    void setUploadHistoryMax(int val) { m_manager->setUploadHistoryMax(val); }

    bool saveAfterCopy() { return m_manager->saveAfterCopy(); }
    void setSaveAfterCopy(bool val) { m_manager->setSaveAfterCopy(val); }

    bool copyPathAfterSave() { return m_manager->copyPathAfterSave(); }
    void setCopyPathAfterSave(bool val) { m_manager->setCopyPathAfterSave(val); }

    QString saveAsFileExtension() { return m_manager->saveAsFileExtension(); }
    void setSaveAsFileExtension(const QString& val) { m_manager->setSaveAsFileExtension(val); }

    bool antialiasingPinZoom() { return m_manager->value("antialiasingPinZoom").toBool(); }
    void setAntialiasingPinZoom(bool val) { m_manager->setValue("antialiasingPinZoom", val); }

    bool useJpgForClipboard() { return m_manager->useJpgForClipboard(); }
    void setUseJpgForClipboard(bool val) { m_manager->setUseJpgForClipboard(val); }

#if defined(Q_OS_MACOS)
    bool useNativeFullscreen() { return m_manager->value("useNativeFullscreen").toBool(); }
    void setUseNativeFullscreen(bool val) { m_manager->setValue("useNativeFullscreen", val); }
#endif

    bool uploadWithoutConfirmation() { return m_manager->value("uploadWithoutConfirmation").toBool(); }
    void setUploadWithoutConfirmation(bool val) { m_manager->setValue("uploadWithoutConfirmation", val); }

    QString ignoreUpdateToVersion() { return m_manager->value("ignoreUpdateToVersion").toString(); }
    void setIgnoreUpdateToVersion(const QString& val) { m_manager->setValue("ignoreUpdateToVersion", val); }

    int undoLimit() { return m_manager->value("undoLimit").toInt(); }
    void setUndoLimit(int val) { m_manager->setValue("undoLimit", val); }

    QList<CaptureTool::Type> buttons() { return m_manager->value("buttons").value<QList<CaptureTool::Type>>(); }
    void setButtons(const QList<CaptureTool::Type>& val) { m_manager->setValue("buttons", QVariant::fromValue(val)); }

    bool showMagnifier() { return m_manager->value("showMagnifier").toBool(); }
    void setShowMagnifier(bool val) { m_manager->setValue("showMagnifier", val); }

    bool squareMagnifier() { return m_manager->value("squareMagnifier").toBool(); }
    void setSquareMagnifier(bool val) { m_manager->setValue("squareMagnifier", val); }

    bool copyOnDoubleClick() { return m_manager->value("copyOnDoubleClick").toBool(); }
    void setCopyOnDoubleClick(bool val) { m_manager->setValue("copyOnDoubleClick", val); }

    QString uploadClientSecret() { return m_manager->uploadClientSecret(); }
    void setUploadClientSecret(const QString& val) { m_manager->setUploadClientSecret(val); }

    bool saveLastRegion() { return m_manager->saveLastRegion(); }
    void setSaveLastRegion(bool val) { m_manager->setSaveLastRegion(val); }

    int showSelectionGeometry() { return m_manager->value("showSelectionGeometry").toInt(); }
    void setShowSelectionGeometry(int val) { m_manager->setValue("showSelectionGeometry", val); }

    int jpegQuality() { return m_manager->jpegQuality(); }
    void setJpegQuality(int val) { m_manager->setJpegQuality(val); }

    bool reverseArrow() { return m_manager->reverseArrow(); }
    void setReverseArrow(bool val) { m_manager->setReverseArrow(val); }

    bool insecurePixelate() { return m_manager->insecurePixelate(); }
    void setInsecurePixelate(bool val) { m_manager->setInsecurePixelate(val); }

    int showSelectionGeometryHideTime() { return m_manager->value("showSelectionGeometryHideTime").toInt(); }
    void setShowSelectionGeometryHideTime(int val) { m_manager->setValue("showSelectionGeometryHideTime", val); }

#if defined(Q_OS_WIN)
    bool ignorePrntScrForcesSnipping() { return m_manager->value("ignorePrntScrForcesSnipping").toBool(); }
    void setIgnorePrntScrForcesSnipping(bool val) { m_manager->setValue("ignorePrntScrForcesSnipping", val); }
#endif

#if !defined(Q_OS_MACOS)
    bool captureActiveMonitor() { return m_manager->value("captureActiveMonitor").toBool(); }
    void setCaptureActiveMonitor(bool val) { m_manager->setValue("captureActiveMonitor", val); }
#endif

#if defined(Q_OS_LINUX)
    bool useX11LegacyScreenshot() { return m_manager->value("useX11LegacyScreenshot").toBool(); }
    void setUseX11LegacyScreenshot(bool val) { m_manager->setValue("useX11LegacyScreenshot", val); }
#endif

    // SPECIAL CASES
    bool startupLaunch();
    void setStartupLaunch(const bool);
    void setAllTheButtons();
    void setToolSize(CaptureTool::Type toolType, int size) { m_manager->setToolSize(toolType, size); }
    int toolSize(CaptureTool::Type toolType) { return m_manager->toolSize(toolType); }

    // DEFAULTS
    QString filenamePatternDefault() { return m_manager->filenamePatternDefault(); }
    void setDefaultSettings() { m_manager->setDefaultSettings(); }
    QString configFilePath() const { return m_manager->configFilePath(); }

    // GENERIC GETTERS AND SETTERS
    bool setShortcut(const QString& actionName, const QString& shortcut) { return m_manager->setShortcut(actionName, shortcut); }
    QString shortcut(const QString& actionName) { return m_manager->shortcut(actionName); }
    void setValue(const QString& key, const QVariant& value) { m_manager->setValue(key, value); }
    QVariant value(const QString& key) const { return m_manager->value(key); }
    void remove(const QString& key) { m_manager->remove(key); }
    void resetValue(const QString& key) { m_manager->resetValue(key); }

    // INFO
    static QSet<QString>& recognizedGeneralOptions() { return ConfigManager::recognizedGeneralOptions(); }
    static QSet<QString>& recognizedShortcutNames() { return ConfigManager::recognizedShortcutNames(); }
    QSet<QString> keysFromGroup(const QString& group) const { return m_manager->keysFromGroup(group); }

    // ERROR HANDLING
    bool checkForErrors(AbstractLogger* log = nullptr) const { return m_manager->checkForErrors(log); }
    bool checkUnrecognizedSettings(AbstractLogger* log = nullptr,
                                   QList<QString>* offenders = nullptr) const { return m_manager->checkUnrecognizedSettings(log, offenders); }
    bool checkShortcutConflicts(AbstractLogger* log = nullptr) const { return m_manager->checkShortcutConflicts(log); }
    bool checkSemantics(AbstractLogger* log = nullptr,
                        QList<QString>* offenders = nullptr) const { return m_manager->checkSemantics(log, offenders); }
    void checkAndHandleError() const { m_manager->checkAndHandleError(); }
    void setErrorState(bool error) const { m_manager->setErrorState(error); }
    bool hasError() const { return m_manager->hasError(); }
    QString errorMessage() const { return m_manager->errorMessage(); }

signals:
    void error() const;
    void errorResolved() const;
    void fileChanged() const;

private:
    ConfigManager* m_manager;
};

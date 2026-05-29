// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#pragma once

#include <QColor>
#include <QString>
#include <QRect>
#include <QMetaType>

/**
 * @brief SavePathConfig - 保存路径配置域
 * 包含截图保存路径相关的所有配置项
 */
struct SavePathConfig
{
    QString savePath;              // 截图保存目录
    bool savePathFixed;            // 是否使用固定保存路径
    QString saveAsFileExtension;   // 保存文件扩展名
    bool saveLastRegion;           // 是否保存上次选择的区域

    bool operator==(const SavePathConfig& other) const {
        return savePath == other.savePath &&
               savePathFixed == other.savePathFixed &&
               saveAsFileExtension == other.saveAsFileExtension &&
               saveLastRegion == other.saveLastRegion;
    }
};

/**
 * @brief FilenameConfig - 文件名模板配置域
 * 包含截图文件名生成相关的所有配置项
 */
struct FilenameConfig
{
    QString filenamePattern;       // 文件名模板（支持strftime格式）

    bool operator==(const FilenameConfig& other) const {
        return filenamePattern == other.filenamePattern;
    }
};

/**
 * @brief UploadConfig - 上传设置配置域
 * 包含截图上传相关的所有配置项
 */
struct UploadConfig
{
    QString uploadClientSecret;    // 上传客户端密钥（Imgur）
    bool copyURLAfterUpload;       // 上传后自动复制URL
    int uploadHistoryMax;          // 上传历史最大记录数
    bool uploadWithoutConfirmation; // 无需确认直接上传
    bool historyConfirmationToDelete; // 删除历史记录前确认

    bool operator==(const UploadConfig& other) const {
        return uploadClientSecret == other.uploadClientSecret &&
               copyURLAfterUpload == other.copyURLAfterUpload &&
               uploadHistoryMax == other.uploadHistoryMax &&
               uploadWithoutConfirmation == other.uploadWithoutConfirmation &&
               historyConfirmationToDelete == other.historyConfirmationToDelete;
    }
};

/**
 * @brief ShortcutConfig - 快捷键配置域
 * 包含全局快捷键相关的所有配置项（代理访问）
 */
struct ShortcutConfig
{
    // 快捷键通过ConfigManager的方法访问，不存储在结构体中
    // 这里作为标记类型存在
};

/**
 * @brief TrayConfig - 托盘开关配置域
 * 包含系统托盘图标相关的所有配置项
 */
struct TrayConfig
{
    bool disabledTrayIcon;         // 是否禁用托盘图标
    bool showStartupLaunchMessage; // 是否显示启动欢迎消息
    bool showQuitPrompt;           // 退出前是否显示确认提示

    bool operator==(const TrayConfig& other) const {
        return disabledTrayIcon == other.disabledTrayIcon &&
               showStartupLaunchMessage == other.showStartupLaunchMessage &&
               showQuitPrompt == other.showQuitPrompt;
    }
};

/**
 * @brief PostCaptureActionConfig - 截图后动作配置域
 * 包含截图完成后自动执行的动作相关配置
 */
struct PostCaptureActionConfig
{
    bool saveAfterCopy;            // 复制后自动保存
    bool copyPathAfterSave;        // 保存后自动复制文件路径
    bool showDesktopNotification;  // 显示桌面通知
    bool showAbortNotification;    // 显示截图中止通知
    bool useJpgForClipboard;       // 剪贴板使用JPG格式
    int jpegQuality;               // JPEG质量 (0-100)

    bool operator==(const PostCaptureActionConfig& other) const {
        return saveAfterCopy == other.saveAfterCopy &&
               copyPathAfterSave == other.copyPathAfterSave &&
               showDesktopNotification == other.showDesktopNotification &&
               showAbortNotification == other.showAbortNotification &&
               useJpgForClipboard == other.useJpgForClipboard &&
               jpegQuality == other.jpegQuality;
    }
};

/**
 * @brief EditorToolConfig - 编辑器默认工具参数配置域
 * 包含截图编辑器默认工具参数相关的所有配置项
 */
struct EditorToolConfig
{
    int drawThickness;             // 绘制线条粗细
    int drawFontSize;              // 文字字号
    int drawCircleCounterSize;     // 圆圈计数器大小
    int drawPixelateSize;          // 像素化块大小
    int drawRectangleSize;         // 矩形线条粗细
    int drawMarkerSize;            // 标记笔粗细
    QColor drawColor;              // 默认绘制颜色
    bool reverseArrow;             // 反向绘制箭头
    bool insecurePixelate;         // 不安全的像素化（更美观但可还原）
    int undoLimit;                 // 撤销操作次数限制

    bool operator==(const EditorToolConfig& other) const {
        return drawThickness == other.drawThickness &&
               drawFontSize == other.drawFontSize &&
               drawCircleCounterSize == other.drawCircleCounterSize &&
               drawPixelateSize == other.drawPixelateSize &&
               drawRectangleSize == other.drawRectangleSize &&
               drawMarkerSize == other.drawMarkerSize &&
               drawColor == other.drawColor &&
               reverseArrow == other.reverseArrow &&
               insecurePixelate == other.insecurePixelate &&
               undoLimit == other.undoLimit;
    }
};

/**
 * @brief RuntimeConfigOverlay - 运行时配置覆盖
 * 用于 CLI 参数等临时场景，不写入持久化配置
 */
struct RuntimeConfigOverlay
{
    bool hasSavePath = false;
    QString savePath;

    bool hasFilenamePattern = false;
    QString filenamePattern;

    bool hasDisabledTrayIcon = false;
    bool disabledTrayIcon = false;

    bool hasShowHelp = false;
    bool showHelp = false;

    bool hasUiColor = false;
    QColor uiColor;

    bool hasContrastUiColor = false;
    QColor contrastUiColor;

    bool hasShowDesktopNotification = false;
    bool showDesktopNotification = false;

    bool hasUseLastRegion = false;
    bool useLastRegion = false;

    bool hasAcceptOnSelect = false;
    bool acceptOnSelect = false;

    bool hasRegion = false;
    QString region;

    bool hasPinWindowGeometry = false;
    QRect pinWindowGeometry;
};

Q_DECLARE_METATYPE(SavePathConfig)
Q_DECLARE_METATYPE(FilenameConfig)
Q_DECLARE_METATYPE(UploadConfig)
Q_DECLARE_METATYPE(TrayConfig)
Q_DECLARE_METATYPE(PostCaptureActionConfig)
Q_DECLARE_METATYPE(EditorToolConfig)
Q_DECLARE_METATYPE(RuntimeConfigOverlay)

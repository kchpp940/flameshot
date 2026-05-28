// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Yurii Puchkov & Contributors

#pragma once

#include "tools/imgupload/uploadresult.h"

#include <QObject>

#define IMG_UPLOADER_STORAGE_DEFAULT "imgur"

class QPixmap;
class QWidget;
class ImgUploaderBase;

class ImgUploaderManager : public QObject
{
    Q_OBJECT
public:
    explicit ImgUploaderManager(QObject* parent = nullptr);

    ImgUploaderBase* startUpload(const QPixmap& capture,
                                 QWidget* parent = nullptr);
    ImgUploaderBase* uploader(const QString& imgUploaderPlugin);

    const QString& url();
    const QString& uploaderPlugin();

signals:
    void uploadResultUpdated(const UploadResult& result);
    void uploadSessionFinished(const UploadResult& result);

private:
    void init();
    void wireUploader(ImgUploaderBase* uploader);
    void finishSession(const UploadResult& result);

private:
    ImgUploaderBase* m_uploader;
    QString m_urlString;
    QString m_imgUploaderPlugin;
    bool m_sessionActive;
    QPixmap m_capture;
};

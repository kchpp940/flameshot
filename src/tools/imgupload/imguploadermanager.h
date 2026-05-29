// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Yurii Puchkov & Contributors

#pragma once

#include "tools/imgupload/storages/imguploaderbase.h"
#include "tools/imgupload/storages/imgur/imguruploader.h"
#include "utils/uploadstore.h"

#include <QNetworkAccessManager>
#include <QObject>

#define IMG_UPLOADER_STORAGE_DEFAULT "imgur"

class QPixmap;
class QWidget;

class ImgUploaderManager : public QObject
{
    Q_OBJECT
public:
    static ImgUploaderManager* instance();

    explicit ImgUploaderManager(QObject* parent = nullptr);

    ImgUploaderBase* uploader(const QPixmap& capture,
                              QWidget* parent = nullptr);
    ImgUploaderBase* uploader(const QString& imgUploaderPlugin);

    const QString& url();
    const QString& uploaderPlugin();

    UploadStore* store();

    void deleteRecordRemote(const QString& recordId);
    void deleteRecordLocal(const QString& recordId);
    int cleanupInvalidRecords();
    void reuploadRecord(const QString& recordId);

signals:
    void uploadRecordAdded(const UploadRecord& record);
    void uploadRecordUpdated(const UploadRecord& record);
    void uploadRecordDeleted(const QString& recordId);
    void historyChanged();

private slots:
    void onImgurUploadResult(const ImgurUploadResult& result);
    void onRemoteDeleteReply(QNetworkReply* reply);

private:
    void init();
    void processUploadResult(const QString& serviceType,
                             const QString& url,
                             const QString& deleteToken,
                             const QString& fileName);
    void performRemoteDelete(const QString& deleteUrl, const QString& recordId);

private:
    ImgUploaderBase* m_imgUploaderBase;
    QString m_urlString;
    QString m_imgUploaderPlugin;
    QPixmap m_currentCapture;
    QNetworkAccessManager* m_networkAM;
    QString m_pendingDeleteRecordId;

    static ImgUploaderManager* m_instance;
};

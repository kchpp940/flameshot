// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Yurii Puchkov & Contributors
//

#include "imguploadermanager.h"
// TODO - remove this hard-code and create plugin manager in the future, you may
// include other storage headers here
#include "core/flameshotdaemon.h"
#include "tools/imgupload/storages/imgur/imguruploader.h"
#include "utils/confighandler.h"
#include "utils/history.h"
#include "utils/systemnotification.h"
#include "utils/uploadstore.h"

#include <QFile>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPixmap>
#include <QWidget>

namespace {
void removeLocalFile(const QString& path)
{
    QFile file(path);
    if (file.exists()) {
        file.remove();
    }
}
}

ImgUploaderManager* ImgUploaderManager::m_instance = nullptr;

ImgUploaderManager* ImgUploaderManager::instance()
{
    if (!m_instance) {
        m_instance = new ImgUploaderManager();
    }
    return m_instance;
}

ImgUploaderManager::ImgUploaderManager(QObject* parent)
  : QObject(parent)
  , m_imgUploaderBase(nullptr)
  , m_networkAM(nullptr)
{
    // TODO - implement ImgUploader for other Storages and selection among them
    m_imgUploaderPlugin = IMG_UPLOADER_STORAGE_DEFAULT;
    init();

    if (!m_instance) {
        m_instance = this;
    }
}

void ImgUploaderManager::init()
{
    m_urlString = "https://imgur.com/";
    m_imgUploaderPlugin = "imgur";
}

ImgUploaderBase* ImgUploaderManager::uploader(const QPixmap& capture,
                                              QWidget* parent)
{
    m_currentCapture = capture;

    auto* imgurUploader = new ImgurUploader(capture, parent);
    m_imgUploaderBase = imgurUploader;

    if (m_imgUploaderBase) {
        connect(imgurUploader,
                &ImgurUploader::uploadResultReady,
                this,
                &ImgUploaderManager::onImgurUploadResult);

        connect(this,
                &ImgUploaderManager::uploadRecordAdded,
                imgurUploader,
                &ImgUploaderBase::setCurrentRecord);

        if (!capture.isNull()) {
            m_imgUploaderBase->upload();
        }
    }
    return m_imgUploaderBase;
}

void ImgUploaderManager::onImgurUploadResult(const ImgurUploadResult& result)
{
    if (!result.success) {
        return;
    }
    processUploadResult("imgur", result.url, result.deleteHash, result.fileName);
}

void ImgUploaderManager::processUploadResult(const QString& serviceType,
                                            const QString& url,
                                            const QString& deleteToken,
                                            const QString& fileName)
{
    // 1. 持久化到 UploadStore
    UploadRecord record;
    record.url = url;
    record.deleteUrl = QStringLiteral("https://imgur.com/delete/%1")
                         .arg(deleteToken);
    record.fileName = fileName;
    record.serviceType = serviceType;
    record.thumbnailPath = History().path() + fileName;
    UploadStore::instance()->addRecord(record);

    UploadRecord savedRecord =
      UploadStore::instance()->record(record.id);

    // 2. 自动复制到剪贴板（如果配置启用）
    if (ConfigHandler().copyURLAfterUpload() && !savedRecord.url.isEmpty()) {
        FlameshotDaemon::copyToClipboard(
          savedRecord.url, tr("URL copied to clipboard."));
    }

    // 3. 发射信号，通知 UI 更新
    emit uploadRecordAdded(savedRecord);
    emit historyChanged();

    // 4. 如果当前有 uploader，设置记录以便 UI 使用
    if (m_imgUploaderBase) {
        m_imgUploaderBase->setCurrentRecord(savedRecord);
    }

    // 5. 系统通知
    SystemNotification().sendMessage(
      tr("Upload successful: %1").arg(savedRecord.url));
}

UploadStore* ImgUploaderManager::store()
{
    return UploadStore::instance();
}

void ImgUploaderManager::deleteRecordRemote(const QString& recordId)
{
    UploadRecord record = UploadStore::instance()->record(recordId);
    if (record.id.isEmpty()) {
        return;
    }

    if (record.deleteUrl.isEmpty()) {
        UploadStore::instance()->markAsDeleted(recordId);
        UploadRecord updatedRecord =
          UploadStore::instance()->record(recordId);

        emit uploadRecordUpdated(updatedRecord);
        emit historyChanged();
        return;
    }

    performRemoteDelete(record.deleteUrl, recordId);
}

void ImgUploaderManager::performRemoteDelete(const QString& deleteUrl,
                                             const QString& recordId)
{
    if (!m_networkAM) {
        m_networkAM = new QNetworkAccessManager(this);
        connect(m_networkAM,
                &QNetworkAccessManager::finished,
                this,
                &ImgUploaderManager::onRemoteDeleteReply);
    }

    m_pendingDeleteRecordId = recordId;

    QNetworkRequest request{ QUrl(deleteUrl) };
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("Flameshot"));
    m_networkAM->deleteResource(request);
}

void ImgUploaderManager::onRemoteDeleteReply(QNetworkReply* reply)
{
    QString recordId = m_pendingDeleteRecordId;
    m_pendingDeleteRecordId.clear();

    if (reply->error() == QNetworkReply::NoError) {
        UploadStore::instance()->markAsDeleted(recordId);

        UploadRecord updatedRecord =
          UploadStore::instance()->record(recordId);

        SystemNotification().sendMessage(
          tr("Image deleted from server successfully."));

        emit uploadRecordUpdated(updatedRecord);
        emit historyChanged();
    } else {
        SystemNotification().sendMessage(
          tr("Failed to delete image from server: %1")
            .arg(reply->errorString()));
    }

    reply->deleteLater();
}

void ImgUploaderManager::deleteRecordLocal(const QString& recordId)
{
    UploadRecord record = UploadStore::instance()->record(recordId);
    if (record.id.isEmpty()) {
        return;
    }

    // 清理本地缩略图
    if (!record.thumbnailPath.isEmpty()) {
        removeLocalFile(record.thumbnailPath);
    }

    UploadStore::instance()->removeRecord(recordId);

    emit uploadRecordDeleted(recordId);
    emit historyChanged();
}

int ImgUploaderManager::cleanupInvalidRecords()
{
    int deletedCount = UploadStore::instance()->cleanupDeleted();
    int expiredCount = UploadStore::instance()->cleanupExpired();

    int total = deletedCount + expiredCount;
    if (total > 0) {
        emit historyChanged();
    }

    return total;
}

void ImgUploaderManager::reuploadRecord(const QString& recordId)
{
    UploadRecord record = UploadStore::instance()->record(recordId);
    if (record.id.isEmpty()) {
        return;
    }

    emit historyChanged();
}

ImgUploaderBase* ImgUploaderManager::uploader(const QString& imgUploaderPlugin)
{
    m_imgUploaderPlugin = imgUploaderPlugin;
    init();
    return uploader(QPixmap());
}

const QString& ImgUploaderManager::uploaderPlugin()
{
    return m_imgUploaderPlugin;
}

const QString& ImgUploaderManager::url()
{
    return m_urlString;
}

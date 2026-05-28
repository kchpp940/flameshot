// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Yurii Puchkov & Contributors

#include "imguploadermanager.h"
#include "tools/imgupload/storages/imguploaderbase.h"
#include "tools/imgupload/storages/imgur/imguruploader.h"
#include "tools/imgupload/uploadresult.h"

#include <QPixmap>
#include <QWidget>

ImgUploaderManager::ImgUploaderManager(QObject* parent)
  : QObject(parent)
  , m_uploader(nullptr)
  , m_sessionActive(false)
{
    qRegisterMetaType<UploadResult>("UploadResult");
    m_imgUploaderPlugin = IMG_UPLOADER_STORAGE_DEFAULT;
    init();
}

void ImgUploaderManager::init()
{
    m_urlString = "https://imgur.com/";
    m_imgUploaderPlugin = "imgur";
}

void ImgUploaderManager::wireUploader(ImgUploaderBase* uploader)
{
    connect(uploader,
            &ImgUploaderBase::uploadDone,
            this,
            [this](const UploadResult& result) {
                emit uploadResultUpdated(result);
                if (result.status == UploadResult::Success) {
                    finishSession(result);
                }
            });

    connect(uploader,
            &ImgUploaderBase::retryRequested,
            this,
            [uploader]() {
                uploader->upload();
            });

    connect(uploader,
            &ImgUploaderBase::uploadAbandoned,
            this,
            [this]() {
                UploadResult result;
                result.status = UploadResult::Canceled;
                result.pixmap = m_capture;
                finishSession(result);
            });

    connect(uploader, &QObject::destroyed, this, [this]() {
        if (m_sessionActive) {
            UploadResult result;
            result.status = UploadResult::Canceled;
            result.pixmap = m_capture;
            finishSession(result);
        }
        m_uploader = nullptr;
    });
}

void ImgUploaderManager::finishSession(const UploadResult& result)
{
    if (!m_sessionActive) {
        return;
    }
    m_sessionActive = false;
    emit uploadSessionFinished(result);
}

ImgUploaderBase* ImgUploaderManager::startUpload(const QPixmap& capture,
                                                  QWidget* parent)
{
    m_capture = capture;
    m_sessionActive = true;
    m_uploader = new ImgurUploader(capture, parent);
    wireUploader(m_uploader);

    if (!capture.isNull()) {
        m_uploader->upload();
    }
    return m_uploader;
}

ImgUploaderBase* ImgUploaderManager::uploader(const QString& imgUploaderPlugin)
{
    m_imgUploaderPlugin = imgUploaderPlugin;
    init();
    m_sessionActive = false;
    m_uploader = new ImgurUploader(QPixmap(), nullptr);
    return m_uploader;
}

const QString& ImgUploaderManager::uploaderPlugin()
{
    return m_imgUploaderPlugin;
}

const QString& ImgUploaderManager::url()
{
    return m_urlString;
}

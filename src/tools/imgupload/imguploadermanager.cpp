// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Yurii Puchkov & Contributors
//

#include "imguploadermanager.h"
#include "tools/imgupload/storages/imgur/imguruploader.h"
#include "utils/abstractlogger.h"
#include "utils/featureregistry.h"

#include <QPixmap>
#include <QWidget>

ImgUploaderManager::ImgUploaderManager(QObject* parent)
  : QObject(parent)
  , m_imgUploaderBase(nullptr)
{
    m_imgUploaderPlugin = IMG_UPLOADER_STORAGE_DEFAULT;
    init();
}

void ImgUploaderManager::init()
{
    m_urlString = "https://imgur.com/";
    m_imgUploaderPlugin = "imgur";
}

ImgUploaderBase* ImgUploaderManager::uploader(const QPixmap& capture,
                                              QWidget* parent)
{
    auto* reg = FeatureRegistry::instance();
    if (!reg->isAvailable(FeatureRegistry::ImgurUpload)) {
        AbstractLogger::error()
          << reg->statusMessage(FeatureRegistry::ImgurUpload);
        return nullptr;
    }

    m_imgUploaderBase = (ImgUploaderBase*)(new ImgurUploader(capture, parent));
    if (m_imgUploaderBase && !capture.isNull()) {
        m_imgUploaderBase->upload();
    }
    return m_imgUploaderBase;
}

ImgUploaderBase* ImgUploaderManager::uploader(const QString& imgUploaderPlugin)
{
    auto* reg = FeatureRegistry::instance();
    if (!reg->isAvailable(FeatureRegistry::ImgurUpload)) {
        AbstractLogger::error()
          << reg->statusMessage(FeatureRegistry::ImgurUpload);
        return nullptr;
    }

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

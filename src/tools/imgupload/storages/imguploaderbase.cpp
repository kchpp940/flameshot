// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#include "imguploaderbase.h"
#include "core/flameshotdaemon.h"
#include "utils/confighandler.h"
#include "utils/globalvalues.h"
#include "utils/history.h"
#include "utils/screenshotsaver.h"
#include "widgets/imagelabel.h"
#include "widgets/loadspinner.h"
#include "widgets/notificationwidget.h"
#include "widgets/uploadhistory.h"

#include <QApplication>
#include <QClipboard>
#include <QCursor>
#include <QDesktopServices>
#include <QDrag>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMimeData>
#include <QNetworkAccessManager>
#include <QPushButton>
#include <QRect>
#include <QScreen>
#include <QShortcut>
#include <QTimer>
#include <QUrlQuery>
#include <QVBoxLayout>

ImgUploaderBase::ImgUploaderBase(const QPixmap& capture, QWidget* parent)
  : QWidget(parent)
  , m_pixmap(capture)
  , m_showingFailedDialog(false)
  , m_vLayout(nullptr)
  , m_hLayout(nullptr)
  , m_infoLabel(nullptr)
  , m_spinner(nullptr)
  , m_openUrlButton(nullptr)
  , m_openDeleteUrlButton(nullptr)
  , m_copyUrlButton(nullptr)
  , m_toClipboardButton(nullptr)
  , m_saveToFilesystemButton(nullptr)
  , m_retryButton(nullptr)
  , m_notification(nullptr)
{
    setWindowTitle(tr("Upload image"));
    setWindowIcon(QIcon(GlobalValues::iconPath()));

    QRect position = frameGeometry();
    QScreen* screen = QGuiApplication::screenAt(QCursor::pos());
    position.moveCenter(screen->availableGeometry().center());
    move(position.topLeft());

    m_spinner = new LoadSpinner(this);
    m_spinner->setColor(ConfigHandler().uiColor());
    m_spinner->start();

    m_infoLabel = new QLabel(tr("Uploading Image"));
    m_infoLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_infoLabel->setCursor(QCursor(Qt::IBeamCursor));

    m_vLayout = new QVBoxLayout();
    setLayout(m_vLayout);
    m_vLayout->addWidget(m_spinner, 0, Qt::AlignHCenter);
    m_vLayout->addWidget(m_infoLabel);

    setAttribute(Qt::WA_DeleteOnClose);
}

LoadSpinner* ImgUploaderBase::spinner()
{
    return m_spinner;
}

const QUrl& ImgUploaderBase::imageURL()
{
    return m_imageURL;
}

void ImgUploaderBase::setImageURL(const QUrl& imageURL)
{
    m_imageURL = imageURL;
}

const QPixmap& ImgUploaderBase::pixmap()
{
    return m_pixmap;
}

void ImgUploaderBase::setPixmap(const QPixmap& pixmap)
{
    m_pixmap = pixmap;
}

NotificationWidget* ImgUploaderBase::notification()
{
    return m_notification;
}

void ImgUploaderBase::setInfoLabelText(const QString& text)
{
    if (m_infoLabel) {
        m_infoLabel->setText(text);
    }
}

void ImgUploaderBase::startDrag()
{
    auto* mimeData = new QMimeData;
    mimeData->setUrls(QList<QUrl>{ m_imageURL });
    mimeData->setImageData(m_pixmap);

    auto* dragHandler = new QDrag(this);
    dragHandler->setMimeData(mimeData);
    dragHandler->setPixmap(m_pixmap.scaled(
      256, 256, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation));
    dragHandler->exec();
}

void ImgUploaderBase::showUploadResult(const UploadResult& result)
{
    if (result.status == UploadResult::Success) {
        m_showingFailedDialog = false;
        if (m_spinner) {
            m_spinner->deleteLater();
            m_spinner = nullptr;
        }
        if (m_infoLabel) {
            m_infoLabel->deleteLater();
            m_infoLabel = nullptr;
        }

        m_notification = new NotificationWidget();
        m_vLayout->addWidget(m_notification);

        auto* imageLabel = new ImageLabel();
        imageLabel->setScreenshot(m_pixmap);
        imageLabel->setSizePolicy(QSizePolicy::Expanding,
                                  QSizePolicy::Expanding);
        connect(imageLabel,
                &ImageLabel::dragInitiated,
                this,
                &ImgUploaderBase::startDrag);
        m_vLayout->addWidget(imageLabel);

        m_hLayout = new QHBoxLayout();
        m_vLayout->addLayout(m_hLayout);

        m_copyUrlButton = new QPushButton(tr("Copy URL"));
        m_openUrlButton = new QPushButton(tr("Open URL"));
        m_openDeleteUrlButton = new QPushButton(tr("Delete image"));
        m_toClipboardButton = new QPushButton(tr("Image to Clipboard."));
        m_saveToFilesystemButton = new QPushButton(tr("Save image"));
        m_hLayout->addWidget(m_copyUrlButton);
        m_hLayout->addWidget(m_openUrlButton);
        m_hLayout->addWidget(m_openDeleteUrlButton);
        m_hLayout->addWidget(m_toClipboardButton);
        m_hLayout->addWidget(m_saveToFilesystemButton);

        connect(m_copyUrlButton,
                &QPushButton::clicked,
                this,
                &ImgUploaderBase::copyURL);
        connect(m_openUrlButton,
                &QPushButton::clicked,
                this,
                &ImgUploaderBase::openURL);
        connect(m_openDeleteUrlButton,
                &QPushButton::clicked,
                this,
                &ImgUploaderBase::deleteCurrentImage);
        connect(m_toClipboardButton,
                &QPushButton::clicked,
                this,
                &ImgUploaderBase::copyImage);
        connect(m_saveToFilesystemButton,
                &QPushButton::clicked,
                this,
                &ImgUploaderBase::saveScreenshotToFilesystem);
    } else if (result.status == UploadResult::Failed) {
        m_showingFailedDialog = true;
        if (m_spinner) {
            m_spinner->deleteLater();
            m_spinner = nullptr;
        }
        if (m_infoLabel) {
            m_infoLabel->deleteLater();
            m_infoLabel = nullptr;
        }

        m_notification = new NotificationWidget();
        m_vLayout->addWidget(m_notification);

        auto* errorLabel = new QLabel(result.errorMessage);
        errorLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        errorLabel->setWordWrap(true);
        m_vLayout->addWidget(errorLabel);

        auto* imageLabel = new ImageLabel();
        imageLabel->setScreenshot(m_pixmap);
        imageLabel->setSizePolicy(QSizePolicy::Expanding,
                                  QSizePolicy::Expanding);
        connect(imageLabel,
                &ImageLabel::dragInitiated,
                this,
                &ImgUploaderBase::startDrag);
        m_vLayout->addWidget(imageLabel);

        m_hLayout = new QHBoxLayout();
        m_vLayout->addLayout(m_hLayout);

        m_retryButton = new QPushButton(tr("Retry Upload"));
        m_saveToFilesystemButton = new QPushButton(tr("Save image"));
        m_hLayout->addWidget(m_retryButton);
        m_hLayout->addWidget(m_saveToFilesystemButton);

        connect(m_retryButton,
                &QPushButton::clicked,
                this,
                &ImgUploaderBase::onRetryClicked);
        connect(m_saveToFilesystemButton,
                &QPushButton::clicked,
                this,
                &ImgUploaderBase::saveScreenshotToFilesystem);
    }
}

void ImgUploaderBase::closeEvent(QCloseEvent* event)
{
    if (m_showingFailedDialog) {
        m_showingFailedDialog = false;
        emit uploadAbandoned();
    }
    QWidget::closeEvent(event);
}

void ImgUploaderBase::resetToUploadingState()
{
    m_showingFailedDialog = false;
    if (m_notification) {
        m_notification->deleteLater();
        m_notification = nullptr;
    }

    clearHistoryLayout(m_vLayout);

    m_spinner = new LoadSpinner(this);
    m_spinner->setColor(ConfigHandler().uiColor());
    m_spinner->start();

    m_infoLabel = new QLabel(tr("Uploading Image"));
    m_infoLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_infoLabel->setCursor(QCursor(Qt::IBeamCursor));

    m_vLayout->addWidget(m_spinner, 0, Qt::AlignHCenter);
    m_vLayout->addWidget(m_infoLabel);
}

void ImgUploaderBase::onRetryClicked()
{
    resetToUploadingState();
    emit retryRequested();
}

void ImgUploaderBase::openURL()
{
    bool successful = QDesktopServices::openUrl(m_imageURL);
    if (!successful) {
        m_notification->showMessage(tr("Unable to open the URL."));
    }
}

void ImgUploaderBase::copyURL()
{
    FlameshotDaemon::copyToClipboard(m_imageURL.toString());
    m_notification->showMessage(tr("URL copied to clipboard."));
}

void ImgUploaderBase::copyImage()
{
    FlameshotDaemon::copyToClipboard(m_pixmap);
    m_notification->showMessage(tr("Screenshot copied to clipboard."));
}

void ImgUploaderBase::deleteCurrentImage()
{
    History history;
    HistoryFileName unpackFileName = history.unpackFileName(m_currentImageName);
    deleteImage(unpackFileName.file, unpackFileName.token);
}

void ImgUploaderBase::saveScreenshotToFilesystem()
{
    if (!saveToFilesystemGUI(m_pixmap)) {
        m_notification->showMessage(
          tr("Unable to save the screenshot to disk."));
        return;
    }
    m_notification->showMessage(tr("Screenshot saved."));
}

#include "uploadlineitem.h"
#include "./ui_uploadlineitem.h"
#include "core/flameshotdaemon.h"
#include "tools/imgupload/imguploadermanager.h"
#include "utils/confighandler.h"
#include "utils/history.h"
#include "utils/systemnotification.h"
#include "widgets/notificationwidget.h"

#include <QDateTime>
#include <QDesktopServices>
#include <QFileInfo>
#include <QMessageBox>
#include <QUrl>
#include <QWidget>

void removeCacheFile(QString const& fullFileName)
{
    QFile file(fullFileName);
    if (file.exists()) {
        file.remove();
    }
}

UploadLineItem::UploadLineItem(QWidget* parent,
                               const UploadRecord& record,
                               QPixmap const& preview)
  : QWidget(parent)
  , ui(new Ui::UploadLineItem)
  , m_record(record)
  , m_fullFileName(record.thumbnailPath)
  , m_url(record.url)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);
    ui->imagePreview->setPixmap(preview);

    QString timestamp = record.uploadTime.toString("yyyy-MM-dd\nhh:mm:ss");
    ui->uploadTimestamp->setText(timestamp);
    ui->urlLabel->setText(record.url);

    QString serviceName = record.serviceType;
    if (serviceName.isEmpty()) {
        serviceName = "Unknown";
    }
    serviceName[0] = serviceName[0].toUpper();
    ui->serviceLabel->setText(serviceName);

    initCommon();
    updateStatusDisplay();
}

UploadLineItem::UploadLineItem(QWidget* parent,
                               QPixmap const& preview,
                               QString const& timestamp,
                               QString const& url,
                               QString const& fullFileName,
                               HistoryFileName const& unpackFileName)
  : QWidget(parent)
  , ui(new Ui::UploadLineItem)
  , m_fullFileName(fullFileName)
  , m_url(url)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);
    ui->imagePreview->setPixmap(preview);
    ui->uploadTimestamp->setText(timestamp);
    ui->urlLabel->setText(url);

    m_record.url = url;
    m_record.fileName = unpackFileName.file;
    m_record.serviceType = unpackFileName.type;
    m_record.deleteUrl = QStringLiteral("https://imgur.com/delete/%1")
                           .arg(unpackFileName.token);
    m_record.thumbnailPath = fullFileName;

    QString serviceName = unpackFileName.type;
    if (serviceName.isEmpty()) {
        serviceName = "Unknown";
    }
    serviceName[0] = serviceName[0].toUpper();
    ui->serviceLabel->setText(serviceName);

    initCommon();
}

void UploadLineItem::initCommon()
{
    connect(ui->copyUrl, &QPushButton::clicked, this, [=, this]() {
        FlameshotDaemon::copyToClipboard(m_url, tr("URL copied to clipboard."));
    });

    connect(ui->copyDeleteUrl, &QPushButton::clicked, this, &UploadLineItem::copyDeleteUrl);

    connect(ui->openBrowser, &QPushButton::clicked, this, [=, this]() {
        QDesktopServices::openUrl(QUrl(m_url));
    });

    connect(ui->reupload, &QPushButton::clicked, this, &UploadLineItem::reupload);

    connect(ui->deleteRemote, &QPushButton::clicked, this, &UploadLineItem::onDeleteRemote);

    connect(ui->deleteLocal, &QPushButton::clicked, this, &UploadLineItem::onDeleteLocal);
}

void UploadLineItem::copyDeleteUrl()
{
    if (!m_record.deleteUrl.isEmpty()) {
        FlameshotDaemon::copyToClipboard(
          m_record.deleteUrl, tr("Delete link copied to clipboard."));
    } else {
        SystemNotification().sendMessage(
          tr("No delete link available for this record."));
    }
}

void UploadLineItem::onDeleteRemote()
{
    if (m_record.id.isEmpty()) {
        History history;
        HistoryFileName unpack = history.unpackFileName(m_record.fileName);
        ImgUploaderBase* imgUploaderBase =
          ImgUploaderManager::instance()->uploader(m_record.serviceType);
        imgUploaderBase->deleteImage(unpack.file, unpack.token);
        removeCacheFile(m_fullFileName);
        emit requestedDeletion();
        return;
    }

    if (ConfigHandler().historyConfirmationToDelete() &&
        QMessageBox::No ==
          QMessageBox::question(
            this,
            tr("Confirm Remote Delete"),
            tr("This will delete the image from the remote server. "
               "Are you sure?"),
            QMessageBox::Yes | QMessageBox::No)) {
        return;
    }

    ImgUploaderManager::instance()->deleteRecordRemote(m_record.id);
}

void UploadLineItem::onDeleteLocal()
{
    if (m_record.id.isEmpty()) {
        removeCacheFile(m_fullFileName);
        emit requestedDeletion();
        return;
    }

    ImgUploaderManager::instance()->deleteRecordLocal(m_record.id);
    emit requestedDeletion();
}

void UploadLineItem::reupload()
{
    if (!m_record.id.isEmpty()) {
        ImgUploaderManager::instance()->reuploadRecord(m_record.id);
    }
}

void UploadLineItem::updateStatusDisplay()
{
    QString statusText;
    QString statusColor;

    switch (m_record.status) {
        case UploadRecordStatus::Active:
            statusText = "● Active";
            statusColor = "#2ecc71";
            break;
        case UploadRecordStatus::Deleted:
            statusText = "● Deleted";
            statusColor = "#e74c3c";
            break;
        case UploadRecordStatus::Expired:
            statusText = "● Expired";
            statusColor = "#e67e22";
            break;
    }

    ui->statusLabel->setText(statusText);
    ui->statusLabel->setStyleSheet(
      QString("color: %1; font-weight: bold;").arg(statusColor));

    bool isActive = m_record.status == UploadRecordStatus::Active;
    ui->copyUrl->setEnabled(isActive);
    ui->copyDeleteUrl->setEnabled(isActive && !m_record.deleteUrl.isEmpty());
    ui->openBrowser->setEnabled(isActive);
    ui->deleteRemote->setEnabled(isActive);
}

UploadLineItem::~UploadLineItem()
{
    delete ui;
}

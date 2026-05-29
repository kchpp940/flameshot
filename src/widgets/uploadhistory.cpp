#include "uploadhistory.h"
#include "./ui_uploadhistory.h"
#include "tools/imgupload/imguploadermanager.h"
#include "utils/history.h"
#include "utils/uploadstore.h"
#include "widgets/uploadlineitem.h"

#include <QDateTime>
#include <QFileInfo>
#include <QInputDialog>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>

void scaleThumbnail(QPixmap& pixmap)
{
    if (pixmap.height() / HISTORYPIXMAP_MAX_PREVIEW_HEIGHT >=
        pixmap.width() / HISTORYPIXMAP_MAX_PREVIEW_WIDTH) {
        pixmap = pixmap.scaledToHeight(HISTORYPIXMAP_MAX_PREVIEW_HEIGHT,
                                       Qt::SmoothTransformation);
    } else {
        pixmap = pixmap.scaledToWidth(HISTORYPIXMAP_MAX_PREVIEW_WIDTH,
                                      Qt::SmoothTransformation);
    }
}

void clearHistoryLayout(QLayout* layout)
{
    while (layout->count() != 0) {
        delete layout->takeAt(0);
    }
}

UploadHistory::UploadHistory(QWidget* parent)
  : QWidget(parent)
  , ui(new Ui::UploadHistory)
  , m_serviceFilter("")
  , m_timeFilterIndex(0)
  , m_statusFilter(static_cast<UploadRecordStatus>(-1))
{
    ui->setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);

    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

    connect(ui->serviceFilter,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this,
            &UploadHistory::onServiceFilterChanged);
    connect(ui->timeFilter,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this,
            &UploadHistory::onTimeFilterChanged);
    connect(ui->statusFilter,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this,
            &UploadHistory::onStatusFilterChanged);
    connect(ui->cleanupInvalidBtn,
            &QPushButton::clicked,
            this,
            &UploadHistory::onCleanupInvalid);
    connect(ui->refreshBtn,
            &QPushButton::clicked,
            this,
            &UploadHistory::onRefresh);

    connect(ImgUploaderManager::instance(),
            &ImgUploaderManager::historyChanged,
            this,
            &UploadHistory::reload);
}

void UploadHistory::loadHistory()
{
    UploadStore::instance();
    applyFilters();
}

void UploadHistory::reload()
{
    applyFilters();
}

void UploadHistory::onServiceFilterChanged(int index)
{
    if (index == 0) {
        m_serviceFilter = "";
    } else {
        m_serviceFilter = ui->serviceFilter->itemText(index).toLower();
    }
    applyFilters();
}

void UploadHistory::onTimeFilterChanged(int index)
{
    m_timeFilterIndex = index;
    applyFilters();
}

void UploadHistory::onStatusFilterChanged(int index)
{
    switch (index) {
        case 0:
            m_statusFilter = static_cast<UploadRecordStatus>(-1);
            break;
        case 1:
            m_statusFilter = UploadRecordStatus::Active;
            break;
        case 2:
            m_statusFilter = UploadRecordStatus::Deleted;
            break;
        case 3:
            m_statusFilter = UploadRecordStatus::Expired;
            break;
    }
    applyFilters();
}

void UploadHistory::onCleanupInvalid()
{
    int cleaned = ImgUploaderManager::instance()->cleanupInvalidRecords();

    if (cleaned > 0) {
        QMessageBox::information(
          this,
          tr("Cleanup Complete"),
          tr("Removed %1 invalid record(s) from history.")
            .arg(cleaned));
    } else {
        QMessageBox::information(
          this, tr("Cleanup Complete"), tr("No invalid records found."));
    }

    applyFilters();
}

void UploadHistory::onRefresh()
{
    applyFilters();
}

void UploadHistory::applyFilters()
{
    clearHistoryLayout(ui->historyContainer);

    QList<UploadRecord> records = UploadStore::instance()->records();
    records = filterRecords(records);

    if (records.isEmpty()) {
        setEmptyMessage();
        updateStats();
        return;
    }

    for (const auto& record : records) {
        addLine(record);
    }

    updateStats();
}

QList<UploadRecord> UploadHistory::filterRecords(
  const QList<UploadRecord>& records)
{
    QList<UploadRecord> result;
    QDateTime now = QDateTime::currentDateTime();

    QDateTime timeStart;
    switch (m_timeFilterIndex) {
        case 0:
            break;
        case 1:
            timeStart = QDateTime(QDate::currentDate(), QTime(0, 0));
            break;
        case 2:
            timeStart = now.addDays(-7);
            break;
        case 3:
            timeStart = now.addDays(-30);
            break;
    }

    for (const auto& r : records) {
        if (!m_serviceFilter.isEmpty() &&
            r.serviceType != m_serviceFilter) {
            continue;
        }

        if (m_statusFilter != static_cast<UploadRecordStatus>(-1) &&
            r.status != m_statusFilter) {
            continue;
        }

        if (timeStart.isValid() && r.uploadTime < timeStart) {
            continue;
        }

        result.append(r);
    }

    return result;
}

void UploadHistory::updateStats()
{
    int total = UploadStore::instance()->count();
    int active =
      UploadStore::instance()->recordsByStatus(UploadRecordStatus::Active)
        .size();
    int deleted =
      UploadStore::instance()->recordsByStatus(UploadRecordStatus::Deleted)
        .size();
    int expired =
      UploadStore::instance()->recordsByStatus(UploadRecordStatus::Expired)
        .size();

    ui->statsLabel->setText(tr("%1 total  |  %2 active  |  %3 deleted  |  "
                               "%4 expired")
                              .arg(total)
                              .arg(active)
                              .arg(deleted)
                              .arg(expired));
}

void UploadHistory::setEmptyMessage()
{
    auto* buttonEmpty = new QPushButton;
    buttonEmpty->setText(tr("Screenshots history is empty"));
    buttonEmpty->setMinimumSize(1, HISTORYPIXMAP_MAX_PREVIEW_HEIGHT);
    connect(
      buttonEmpty, &QPushButton::clicked, this, [=, this]() { this->close(); });
    ui->historyContainer->addWidget(buttonEmpty);
}

void UploadHistory::addLine(const UploadRecord& record)
{
    QString fullFileName = record.thumbnailPath;

    QPixmap pixmap;
    if (!fullFileName.isEmpty()) {
        pixmap.load(fullFileName, "png");
    }
    if (pixmap.isNull()) {
        pixmap = QPixmap(HISTORYPIXMAP_MAX_PREVIEW_WIDTH,
                         HISTORYPIXMAP_MAX_PREVIEW_HEIGHT);
        pixmap.fill(Qt::gray);
    }
    scaleThumbnail(pixmap);

    auto* line = new UploadLineItem(this, record, pixmap);

    connect(line, &UploadLineItem::requestedDeletion, this, [=, this]() {
        applyFilters();
    });

    ui->historyContainer->addWidget(line);
}

void UploadHistory::addLine(const QString& path, const QString& fileName)
{
    QString fullFileName = path + fileName;

    History history;
    HistoryFileName unpackFileName = history.unpackFileName(fileName);

    QString url = ImgUploaderManager::instance()->url() + unpackFileName.file;

    QPixmap pixmap;
    pixmap.load(fullFileName, "png");
    scaleThumbnail(pixmap);

    auto fileInfo = QFileInfo(fullFileName);
    QString lastModified =
      fileInfo.lastModified().toString("yyyy-MM-dd\nhh:mm:ss");

    auto* line = new UploadLineItem(
      this, pixmap, lastModified, url, fullFileName, unpackFileName);

    connect(line, &UploadLineItem::requestedDeletion, this, [=, this]() {
        applyFilters();
    });

    ui->historyContainer->addWidget(line);
}

UploadHistory::~UploadHistory()
{
    delete ui;
}

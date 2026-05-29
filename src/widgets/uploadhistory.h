#pragma once

#include "utils/uploadstore.h"

#include <QDateTime>
#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui {
class UploadHistory;
}
QT_END_NAMESPACE

void clearHistoryLayout(QLayout* layout);
void scaleThumbnail(QPixmap& input);

class UploadHistory : public QWidget
{
    Q_OBJECT
public:
    explicit UploadHistory(QWidget* parent = nullptr);
    ~UploadHistory();

    void loadHistory();

public slots:
    void reload();

private slots:
    void onServiceFilterChanged(int index);
    void onTimeFilterChanged(int index);
    void onStatusFilterChanged(int index);
    void onCleanupInvalid();
    void onRefresh();

private:
    void setEmptyMessage();
    void addLine(const UploadRecord& record);
    void addLine(QString const&, QString const&);
    void applyFilters();
    QList<UploadRecord> filterRecords(const QList<UploadRecord>& records);
    void updateStats();

    Ui::UploadHistory* ui;

    QString m_serviceFilter;
    int m_timeFilterIndex;
    UploadRecordStatus m_statusFilter;
};

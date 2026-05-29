#pragma once

#include "utils/uploadstore.h"

#include <QWidget>

struct HistoryFileName;

QT_BEGIN_NAMESPACE
namespace Ui {
class UploadLineItem;
}
QT_END_NAMESPACE

void removeCacheFile(QString const& fullFileName);

class UploadLineItem : public QWidget
{
    Q_OBJECT
public:
    UploadLineItem(QWidget* parent,
                   const UploadRecord& record,
                   QPixmap const& preview);

    UploadLineItem(QWidget* parent,
                   QPixmap const& preview,
                   QString const& timestamp,
                   QString const& url,
                   QString const& fullFileName,
                   HistoryFileName const& unpackFileName);
    ~UploadLineItem();

signals:
    void requestedDeletion();

private slots:
    void copyDeleteUrl();
    void onDeleteRemote();
    void onDeleteLocal();
    void reupload();
    void updateStatusDisplay();

private:
    void initCommon();
    Ui::UploadLineItem* ui;
    UploadRecord m_record;
    QString m_fullFileName;
    QString m_url;
};

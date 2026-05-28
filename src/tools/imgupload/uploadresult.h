#pragma once

#include <QPixmap>
#include <QUrl>

struct UploadResult
{
    enum Status
    {
        InProgress,
        Success,
        Failed,
        Canceled
    };

    Status status = InProgress;
    QUrl url;
    QString errorMessage;
    QPixmap pixmap;
    QString storageType;
    QString deleteToken;
    QString fileName;
};

Q_DECLARE_METATYPE(UploadResult)

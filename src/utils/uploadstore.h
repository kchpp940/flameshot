// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 Flameshot Contributors

#pragma once

#include <QDateTime>
#include <QList>
#include <QString>

enum class UploadRecordStatus
{
    Active,
    Deleted,
    Expired
};

struct UploadRecord
{
    QString id;
    QString url;
    QString deleteUrl;
    QString thumbnailPath;
    QString fileName;
    QString serviceType;
    QDateTime uploadTime;
    UploadRecordStatus status = UploadRecordStatus::Active;

    static QString statusToString(UploadRecordStatus s);
    static UploadRecordStatus statusFromString(const QString& s);
    bool isValid() const;
};

class UploadStore
{
public:
    static UploadStore* instance();

    void addRecord(const UploadRecord& record);
    bool removeRecord(const QString& id);
    bool updateRecord(const UploadRecord& record);
    UploadRecord record(const QString& id) const;
    QList<UploadRecord> records() const;
    QList<UploadRecord> recordsByService(const QString& serviceType) const;
    QList<UploadRecord> recordsByDateRange(const QDateTime& from,
                                           const QDateTime& to) const;
    QList<UploadRecord> recordsByStatus(UploadRecordStatus status) const;
    int cleanupExpired();
    int cleanupDeleted();
    void markAsDeleted(const QString& id);
    void markAsExpired(const QString& id);
    int count() const;
    const QString& storePath() const;
    void sync();

private:
    UploadStore();
    void load();
    void save();

    QString m_storePath;
    QList<UploadRecord> m_records;

    static UploadStore* m_instance;
};

// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 Flameshot Contributors

#include "uploadstore.h"
#include "utils/confighandler.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcessEnvironment>
#include <QStandardPaths>
#include <QUuid>

UploadStore* UploadStore::m_instance = nullptr;

QString UploadRecord::statusToString(UploadRecordStatus s)
{
    switch (s) {
        case UploadRecordStatus::Active:
            return "active";
        case UploadRecordStatus::Deleted:
            return "deleted";
        case UploadRecordStatus::Expired:
            return "expired";
    }
    return "active";
}

UploadRecordStatus UploadRecord::statusFromString(const QString& s)
{
    if (s == "deleted") {
        return UploadRecordStatus::Deleted;
    } else if (s == "expired") {
        return UploadRecordStatus::Expired;
    }
    return UploadRecordStatus::Active;
}

bool UploadRecord::isValid() const
{
    return !id.isEmpty() && !url.isEmpty() && status == UploadRecordStatus::Active;
}

UploadStore* UploadStore::instance()
{
    if (!m_instance) {
        m_instance = new UploadStore();
    }
    return m_instance;
}

UploadStore::UploadStore()
{
#ifdef Q_OS_WIN
    m_storePath = QDir::homePath() + "/AppData/Roaming/flameshot/history/";
#else
    QString cachepath = QProcessEnvironment::systemEnvironment().value(
      "XDG_CACHE_HOME", QDir::homePath() + "/.cache");
    m_storePath = cachepath + "/flameshot/history/";
#endif
    QDir dir = QDir(m_storePath);
    if (!dir.exists()) {
        dir.mkpath(".");
    }
    load();
}

const QString& UploadStore::storePath() const
{
    return m_storePath;
}

void UploadStore::addRecord(const UploadRecord& record)
{
    UploadRecord r = record;
    if (r.id.isEmpty()) {
        r.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    }
    if (!r.uploadTime.isValid()) {
        r.uploadTime = QDateTime::currentDateTime();
    }
    m_records.prepend(r);

    int max = ConfigHandler().uploadHistoryMax();
    while (m_records.size() > max) {
        QString thumbPath = m_records.last().thumbnailPath;
        if (!thumbPath.isEmpty()) {
            QFile::remove(thumbPath);
        }
        m_records.removeLast();
    }
    save();
}

bool UploadStore::removeRecord(const QString& id)
{
    for (int i = 0; i < m_records.size(); ++i) {
        if (m_records[i].id == id) {
            QString thumbPath = m_records[i].thumbnailPath;
            if (!thumbPath.isEmpty()) {
                QFile::remove(thumbPath);
            }
            m_records.removeAt(i);
            save();
            return true;
        }
    }
    return false;
}

bool UploadStore::updateRecord(const UploadRecord& record)
{
    for (int i = 0; i < m_records.size(); ++i) {
        if (m_records[i].id == record.id) {
            m_records[i] = record;
            save();
            return true;
        }
    }
    return false;
}

UploadRecord UploadStore::record(const QString& id) const
{
    for (const auto& r : m_records) {
        if (r.id == id) {
            return r;
        }
    }
    return UploadRecord();
}

QList<UploadRecord> UploadStore::records() const
{
    return m_records;
}

QList<UploadRecord> UploadStore::recordsByService(
  const QString& serviceType) const
{
    QList<UploadRecord> result;
    for (const auto& r : m_records) {
        if (r.serviceType == serviceType) {
            result.append(r);
        }
    }
    return result;
}

QList<UploadRecord> UploadStore::recordsByDateRange(
  const QDateTime& from,
  const QDateTime& to) const
{
    QList<UploadRecord> result;
    for (const auto& r : m_records) {
        if (r.uploadTime >= from && r.uploadTime <= to) {
            result.append(r);
        }
    }
    return result;
}

QList<UploadRecord> UploadStore::recordsByStatus(
  UploadRecordStatus status) const
{
    QList<UploadRecord> result;
    for (const auto& r : m_records) {
        if (r.status == status) {
            result.append(r);
        }
    }
    return result;
}

int UploadStore::cleanupExpired()
{
    int count = 0;
    for (auto it = m_records.begin(); it != m_records.end();) {
        if (it->status == UploadRecordStatus::Expired) {
            QString thumbPath = it->thumbnailPath;
            if (!thumbPath.isEmpty()) {
                QFile::remove(thumbPath);
            }
            it = m_records.erase(it);
            count++;
        } else {
            ++it;
        }
    }
    if (count > 0) {
        save();
    }
    return count;
}

int UploadStore::cleanupDeleted()
{
    int count = 0;
    for (auto it = m_records.begin(); it != m_records.end();) {
        if (it->status == UploadRecordStatus::Deleted) {
            QString thumbPath = it->thumbnailPath;
            if (!thumbPath.isEmpty()) {
                QFile::remove(thumbPath);
            }
            it = m_records.erase(it);
            count++;
        } else {
            ++it;
        }
    }
    if (count > 0) {
        save();
    }
    return count;
}

void UploadStore::markAsDeleted(const QString& id)
{
    for (auto& r : m_records) {
        if (r.id == id) {
            r.status = UploadRecordStatus::Deleted;
            save();
            return;
        }
    }
}

void UploadStore::markAsExpired(const QString& id)
{
    for (auto& r : m_records) {
        if (r.id == id) {
            r.status = UploadRecordStatus::Expired;
            save();
            return;
        }
    }
}

int UploadStore::count() const
{
    return m_records.size();
}

void UploadStore::sync()
{
    save();
}

void UploadStore::load()
{
    QString jsonPath = m_storePath + "upload_records.json";
    QFile file(jsonPath);
    if (!file.open(QIODevice::ReadOnly)) {
        return;
    }
    QByteArray data = file.readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isArray()) {
        return;
    }
    QJsonArray arr = doc.array();
    m_records.clear();
    for (const auto& val : arr) {
        if (!val.isObject()) {
            continue;
        }
        QJsonObject obj = val.toObject();
        UploadRecord r;
        r.id = obj["id"].toString();
        r.url = obj["url"].toString();
        r.deleteUrl = obj["deleteUrl"].toString();
        r.thumbnailPath = obj["thumbnailPath"].toString();
        r.fileName = obj["fileName"].toString();
        r.serviceType = obj["serviceType"].toString();
        r.uploadTime =
          QDateTime::fromString(obj["uploadTime"].toString(), Qt::ISODate);
        r.status = UploadRecord::statusFromString(obj["status"].toString());
        if (r.id.isEmpty() || !r.uploadTime.isValid()) {
            continue;
        }
        m_records.append(r);
    }
    std::sort(m_records.begin(), m_records.end(), [](const UploadRecord& a, const UploadRecord& b) {
        return a.uploadTime > b.uploadTime;
    });
}

void UploadStore::save()
{
    QString jsonPath = m_storePath + "upload_records.json";
    QJsonArray arr;
    for (const auto& r : m_records) {
        QJsonObject obj;
        obj["id"] = r.id;
        obj["url"] = r.url;
        obj["deleteUrl"] = r.deleteUrl;
        obj["thumbnailPath"] = r.thumbnailPath;
        obj["fileName"] = r.fileName;
        obj["serviceType"] = r.serviceType;
        obj["uploadTime"] = r.uploadTime.toString(Qt::ISODate);
        obj["status"] = UploadRecord::statusToString(r.status);
        arr.append(obj);
    }
    QJsonDocument doc(arr);
    QFile file(jsonPath);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(doc.toJson(QJsonDocument::Indented));
    }
}

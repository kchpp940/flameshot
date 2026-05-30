#pragma once

#include <QMap>
#include <QObject>
#include <QString>

class FeatureRegistry : public QObject
{
    Q_OBJECT
public:
    enum Feature
    {
        PlatformWayland,
        PlatformX11,
        DBus,
        Notifications,
        SystemTray,
        ImgurUpload,
        GlobalShortcuts,
        UpdateChecker,
        FeatureCount
    };
    Q_ENUM(Feature)

    enum Status
    {
        Available,
        Disabled,
        CompiledOut,
        PlatformNA
    };
    Q_ENUM(Status)

    static FeatureRegistry* instance();

    Status status(Feature feature) const;
    bool isAvailable(Feature feature) const;
    QString name(Feature feature) const;
    QString description(Feature feature) const;
    QString statusMessage(Feature feature) const;

    void refreshRuntimeDetection();
    QString featureReport() const;

    void setStatus(Feature feature, Status status, const QString& message);
    void clearStatus(Feature feature);

signals:
    void featureStatusChanged(Feature feature, Status status);

private:
    FeatureRegistry();

    void initCompileTimeFlags();
    void detectRuntimeCapabilities();

    struct FeatureInfo
    {
        QString name;
        QString description;
        Status status;
        QString statusMessage;
    };

    QMap<Feature, FeatureInfo> m_features;
};

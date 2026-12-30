#pragma once

#include <QSet>
#include <QString>
#include <QStringList>
#include <QObject>
#include <QDBusServiceWatcher>
#include <QDBusConnection>


class MprisWatcher final : public QObject {
    Q_OBJECT;
public:
    explicit MprisWatcher(QObject *parent = nullptr);
    ~MprisWatcher() = default;

    // Register any whitelisted already running players
    void registerRunningPlayers();
    // Reset the mpris watcher
    void reset();

    // Set allowed mpris services
    void setAllowedServices(const QStringList &mpris_services);

signals:
    void mediaFileChanged(const QString &file_name);
    void mprisServicesCleared();

private:
    QSet<QString> allowed_services_;

    QDBusServiceWatcher *dbus_watcher_;
    QDBusConnection session_bus_ = QDBusConnection::sessionBus();

    QString current_file_url_;
    QSet<QString> active_services_;

    bool ensureDBusConnection();

    void readRunningPlayersMetadata(const QString &service_name);
    void processMetadataAndNotify(const QVariantMap &metadata_vmap);

    bool isAllowedService(const QString &service);

private slots:
    void onServiceRegistered(const QString &service_name);
    void onServiceUnregistered(const QString &service_name);

    void onPropertiesChanged(const QString &interface_name,
                             const QVariantMap &changed_properties,
                             const QStringList &invalidated_properties);
};


#include "base/dbus/mpris_watcher.hpp"
#include "base/dbus/dbus_config.hpp"
#include "base/dbus/dbus_keys.hpp"

#include "utils/log.hpp"
#include "utils/file.hpp"

#include <QDBusArgument>
#include <QDBusConnectionInterface>
#include <QDBusVariant>


MprisWatcher::MprisWatcher(QObject *parent) : QObject(parent) {
    this->dbus_watcher_ = new QDBusServiceWatcher(
        DBusConfig::MPRIS::Service,
        this->session_bus_,
        QDBusServiceWatcher::WatchForRegistration | QDBusServiceWatcher::WatchForUnregistration,
        this
    );

    connect(this->dbus_watcher_, &QDBusServiceWatcher::serviceRegistered, this, &MprisWatcher::onServiceRegistered);
    connect(this->dbus_watcher_, &QDBusServiceWatcher::serviceUnregistered, this, &MprisWatcher::onServiceUnregistered);
}

void MprisWatcher::registerRunningPlayers() {
    if (!this->ensureDBusConnection()) {
        return;
    }

    auto *interface = this->session_bus_.interface();
    if (!interface) {
        Log::warning(
            CONTEXT_CLASS,
            QStringLiteral("Failed to get D-Bus interface")
        );
        return;
    }

    const auto registered_services = interface->registeredServiceNames();

    if (!registered_services.isValid()) {
        Log::warning(
            CONTEXT_CLASS,
            QStringLiteral("Failed to get registered services: %1").arg(
                registered_services.error().message()
            )
        );
        return;
    }

    const auto services = registered_services.value();
    for (const auto &service : services) {
        if (this->isAllowedService(service)) {
            // Register the player for PropertiesChanged signal
            this->onServiceRegistered(service);
            // Get the running's player metadata since PropertiesChanged signal
            // might not be emitted for already running players on startup
            this->readRunningPlayersMetadata(service);
        }
    }
}

void MprisWatcher::reset() {
    for (const auto &service : std::as_const(this->active_services_)) {
        const bool disconnected = this->session_bus_.disconnect(
            service,
            DBusConfig::MPRIS::ObjectPath,
            DBusConfig::MPRIS::Properties::Interface,
            DBusConfig::MPRIS::Properties::Signal::PropertiesChanged,
            this,
            SLOT(onPropertiesChanged(QString,QVariantMap,QStringList))
        );

        if (!disconnected) {
            Log::warning(
                CONTEXT_CLASS,
                QStringLiteral("Failed to disconnect: %1").arg(service)
            );
        }
    }

    this->current_file_url_.clear();
    this->active_services_.clear();

    emit mprisServicesCleared();
}

void MprisWatcher::setAllowedServices(const QStringList &allowed_services) {
    this->allowed_services_ = QSet<QString>(
        allowed_services.begin(),
        allowed_services.end()
    );
}

void MprisWatcher::processMetadataAndNotify(const QVariantMap &metadata_vmap) {
    if (metadata_vmap.isEmpty()) {
        Log::warning(
            CONTEXT_CLASS,
            QStringLiteral("Metadata is empty")
        );
        return;
    }

    if (!metadata_vmap.contains(DBusKeys::MPRIS::Url)) {
        Log::warning(
            CONTEXT_CLASS,
            QStringLiteral("Metadata does not contain: %1").arg(DBusKeys::MPRIS::Url)
        );
        return;
    }

    const QString file_url = metadata_vmap.value(DBusKeys::MPRIS::Url).toString().trimmed();
    if (file_url == this->current_file_url_ || file_url.isEmpty()) {
        return;
    }

    const auto file_name = FileUtils::fileNameFromUrl(file_url);
    if (!file_name) {
        Log::warning(CONTEXT_CLASS, file_name.error());
        return;
    }

    this->current_file_url_ = file_url;

    emit mediaFileChanged(file_name.value());
}

bool MprisWatcher::isAllowedService(const QString &service) {
    for (const auto &allowed : std::as_const(this->allowed_services_)) {
        if (service == allowed || service.startsWith(allowed)) {
            return true;
        }
    }
    return false;
}

bool MprisWatcher::ensureDBusConnection() {
    if (this->session_bus_.isConnected()) {
        return true;
    }

    this->session_bus_ = QDBusConnection::sessionBus();

    if (!this->session_bus_.isConnected()) {
        Log::warning(
            CONTEXT_CLASS,
            QStringLiteral("Failed to connect to the session DBus")
        );
        return false;
    }

    this->dbus_watcher_->setConnection(this->session_bus_);

    this->active_services_.clear();
    this->current_file_url_.clear();

    return true;
}

void MprisWatcher::readRunningPlayersMetadata(const QString &service_name) {
    if (!this->ensureDBusConnection()) {
        return;
    }

    QDBusMessage metadata_method = QDBusMessage::createMethodCall(
        service_name,
        DBusConfig::MPRIS::ObjectPath,
        DBusConfig::MPRIS::Properties::Interface,
        DBusConfig::MPRIS::Properties::Method::Get
    );
    metadata_method.setArguments({
        DBusConfig::MPRIS::Player::Interface,
        DBusKeys::MPRIS::Metadata
    });

    const auto reply = this->session_bus_.call(metadata_method);

    if (reply.type() == QDBusMessage::ErrorMessage) {
        Log::warning(
            CONTEXT_CLASS,
            QStringLiteral("Metadata method call failed for %1: [%2] -> %3").arg(
                service_name,
                reply.errorName(),
                reply.errorMessage()
            )
        );
        return;
    }

    if (reply.arguments().isEmpty()) {
        Log::warning(
            CONTEXT_CLASS,
            QStringLiteral("No metadata returned by: %1").arg(service_name)
        );
        return;
    }

    const QVariant metadata_variant = reply.arguments().at(0).value<QDBusVariant>().variant();

    QVariantMap metadata;
    metadata_variant.value<QDBusArgument>() >> metadata;

    this->processMetadataAndNotify(metadata);
}

void MprisWatcher::onServiceRegistered(const QString &service_name) {
    if (!this->ensureDBusConnection()) {
        return;
    }

    // Only allow whitelisted mpris services
    if (!this->isAllowedService(service_name)) {
        return;
    }

    Log::info(
        CONTEXT_CLASS,
        QStringLiteral("MPRIS service registered: %1").arg(service_name)
    );

    // Don't allow duplicate connections for the same service
    if (this->active_services_.contains(service_name)) {
        return;
    }

    const bool connected = this->session_bus_.connect(
        service_name,
        DBusConfig::MPRIS::ObjectPath,
        DBusConfig::MPRIS::Properties::Interface,
        DBusConfig::MPRIS::Properties::Signal::PropertiesChanged,
        this,
        SLOT(onPropertiesChanged(QString,QVariantMap,QStringList))
    );

    if (!connected) {
        Log::warning(
            CONTEXT_CLASS,
            QStringLiteral("Failed to connect to: %1").arg(service_name)
        );
        return;
    }

    this->active_services_.insert(service_name);
}

void MprisWatcher::onServiceUnregistered(const QString &service_name) {
    // Only allow whitelisted mpris services
    if (!this->isAllowedService(service_name)) {
        return;
    }

    Log::info(
        CONTEXT_CLASS,
        QStringLiteral("MPRIS service unregistered: %1").arg(service_name)
    );

    // Ignore services we're not connected to
    if (!this->active_services_.contains(service_name)) {
        return;
    }

    const bool disconnected = this->session_bus_.disconnect(
        service_name,
        DBusConfig::MPRIS::ObjectPath,
        DBusConfig::MPRIS::Properties::Interface,
        DBusConfig::MPRIS::Properties::Signal::PropertiesChanged,
        this,
        SLOT(onPropertiesChanged(QString,QVariantMap,QStringList))
    );

    if (!disconnected) {
        Log::warning(
            CONTEXT_CLASS,
            QStringLiteral("Failed to disconnect: %1").arg(service_name)
        );
        return;
    }

    this->active_services_.remove(service_name);

    if (this->active_services_.isEmpty()) {
        this->current_file_url_.clear();
        emit mprisServicesCleared();
    }
}

void MprisWatcher::onPropertiesChanged(const QString &interface_name,
                                       const QVariantMap &changed_properties,
                                       const QStringList &invalidated_properties) {

    if (interface_name != DBusConfig::MPRIS::Player::Interface) {
        Log::warning(
            CONTEXT_CLASS,
            QStringLiteral("Interface is not %1: %2").arg(DBusConfig::MPRIS::Player::Interface, interface_name)
        );
        return;
    }

    if (!changed_properties.contains(DBusKeys::MPRIS::Metadata)) {
        return;
    }

    QVariantMap metadata;
    changed_properties.value(DBusKeys::MPRIS::Metadata).value<QDBusArgument>() >> metadata;

    this->processMetadataAndNotify(metadata);
}


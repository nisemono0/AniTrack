#include "base/dbus/notification.hpp"

#include "base/dbus/dbus_config.hpp"
#include "base/dbus/dbus_keys.hpp"

#include "utils/log.hpp"

#include <QApplication>
#include <QVariant>
#include <QVariantMap>
#include <QImage>


Notification::Notification(QObject *parent) : QObject(parent) {}

void Notification::show(const QString &summary,
                        const QString &body,
                        Notification::Urgency urgency,
                        const QPixmap &pixmap) {
    const QDBusMessage message = this->createNotificationMessage(
        summary,
        body,
        urgency,
        this->notification_id_,
        pixmap
    );

    this->sendNotification(message);
}

bool Notification::ensureDBusConnection() {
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

    return true;
}

QDBusArgument Notification::createImageDataArgument(const QPixmap &pixmap) const {
    const QImage image = pixmap.toImage().convertToFormat(QImage::Format_RGBA8888);

    const std::int32_t width = image.width();
    const std::int32_t height = image.height();
    const std::int32_t rowstride = image.bytesPerLine();
    const bool has_alpha = true;
    const std::int32_t bits_per_sample = 8;
    const std::int32_t channels = 4;
    const QByteArray data(
        reinterpret_cast<const char*>(image.constBits()),
        image.sizeInBytes()
    );

    QDBusArgument argument;
    argument.beginStructure();
    argument << width
             << height
             << rowstride
             << has_alpha
             << bits_per_sample
             << channels
             << data;
    argument.endStructure();

    return argument;
}

QDBusMessage Notification::createNotificationMessage(const QString &summary,
                                                     const QString &body,
                                                     Notification::Urgency urgency,
                                                     std::uint32_t replace_id,
                                                     const QPixmap &pixmap) const {
    QDBusMessage notification_message = QDBusMessage::createMethodCall(
        DBusConfig::Notification::Service,
        DBusConfig::Notification::ObjectPath,
        DBusConfig::Notification::Notifications::Interface,
        DBusConfig::Notification::Notifications::Method::Notify
    );

    QVariantMap hints;

    hints.insert(
        DBusKeys::Notification::Urgency,
        QVariant::fromValue(
            static_cast<std::uint8_t>(urgency)
        )
    );

    if (!pixmap.isNull()) {
        hints.insert(
            DBusKeys::Notification::ImageData,
            QVariant::fromValue(
                this->createImageDataArgument(pixmap)
            )
        );
    }

    notification_message.setArguments({
        QApplication::applicationName(), // app_name
        replace_id,                      // replaces_id
        QStringLiteral(""),              // app_icon
        summary,                         // summary
        body,                            // body
        QStringList{},                   // actions
        hints,                           // hints
        -1                               // expire_timeout
    });

    return notification_message;
}

void Notification::sendNotification(const QDBusMessage &message) {
    if (!this->ensureDBusConnection()) {
        return;
    }

    QDBusMessage reply = this->session_bus_.call(message);

    if (reply.type() == QDBusMessage::ErrorMessage) {
        Log::warning(
            CONTEXT_CLASS,
            QStringLiteral("Send notification failed: [%1] -> %2").arg(
                reply.errorName(),
                reply.errorMessage()
            )
        );
        return;
    }

    const QList<QVariant> reply_arguments = reply.arguments();

    if (reply_arguments.isEmpty()) {
        Log::warning(
            CONTEXT_CLASS,
            QStringLiteral("Send notification failed: empty DBus reply")
        );
        return;
    }

    this->notification_id_ = reply_arguments.constFirst().value<std::uint32_t>();
}


#pragma once

#include <QObject>
#include <QPixmap>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusArgument>

#include <cstdint>


class Notification final : public QObject {
    Q_OBJECT;
public:
    enum class Urgency : std::uint8_t {
        LOW = 0,
        NORMAL = 1,
        CRITICAL = 2
    };

    explicit Notification(QObject *parent = nullptr);
    ~Notification() = default;

    void show(const QString &summary,
              const QString &body,
              Notification::Urgency urgency,
              const QPixmap &pixmap = {});

private:
    QDBusConnection session_bus_ = QDBusConnection::sessionBus();

    std::uint32_t low_notification_id_ = 0;
    std::uint32_t normal_notification_id_ = 0;
    std::uint32_t critical_notification_id_ = 0;

    bool ensureDBusConnection();

    QDBusArgument createImageDataArgument(const QPixmap &pixmap) const;
    QDBusMessage createNotificationMessage(const QString &summary,
                                           const QString &body,
                                           Notification::Urgency urgency,
                                           std::uint32_t replace_id,
                                           const QPixmap &pixmap = {}) const;

    void sendNotification(const QDBusMessage &message, Notification::Urgency urgency);

};


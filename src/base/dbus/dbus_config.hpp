#pragma once

#include <QSet>
#include <QString>


// https://specifications.freedesktop.org/mpris/latest/
namespace DBusConfig::MPRIS {
inline const QSet<QString> AllowedServices{
    QStringLiteral("org.mpris.MediaPlayer2.mpv"),
    QStringLiteral("org.mpris.MediaPlayer2.vlc"),
    QStringLiteral("org.mpris.MediaPlayer2.haruna")
};

inline const QString Service    = QStringLiteral("org.mpris.MediaPlayer2*");
inline const QString ObjectPath = QStringLiteral("/org/mpris/MediaPlayer2");

namespace Properties {
inline const QString Interface = QStringLiteral("org.freedesktop.DBus.Properties");

namespace Method {
inline const QString Get = QStringLiteral("Get");
}

namespace Signal {
inline const QString PropertiesChanged = QStringLiteral("PropertiesChanged");
}
} // namespace Properties

namespace Player {
inline const QString Interface = QStringLiteral("org.mpris.MediaPlayer2.Player");
}
} // namespace DBusConfig::MPRIS

// https://specifications.freedesktop.org/notification/latest/
namespace DBusConfig::Notification {
inline const QString Service    = QStringLiteral("org.freedesktop.Notifications");
inline const QString ObjectPath = QStringLiteral("/org/freedesktop/Notifications");

namespace Notifications {
inline const QString Interface = QStringLiteral("org.freedesktop.Notifications");

namespace Method {
inline const QString Notify = QStringLiteral("Notify");
}
} // namespace Notifications
} // namespace DBusConfig::Notification


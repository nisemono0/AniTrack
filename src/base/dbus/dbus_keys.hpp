#pragma once

#include <QString>


// https://specifications.freedesktop.org/mpris/latest/
namespace DBusKeys::MPRIS {
inline const QString Metadata = QStringLiteral("Metadata");
inline const QString Url      = QStringLiteral("xesam:url");
} // namespace DBusKeys::MPRIS

// https://specifications.freedesktop.org/notification/latest/
namespace DBusKeys::Notification {
inline const QString Urgency   = QStringLiteral("urgency");
inline const QString ImageData = QStringLiteral("image-data");
} // namespace DBusKeys::Notification


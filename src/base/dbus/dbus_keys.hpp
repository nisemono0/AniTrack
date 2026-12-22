#pragma once

#include <QString>


// https://specifications.freedesktop.org/mpris/latest/
namespace DBusKeys::MPRIS {
inline const QString Metadata = QStringLiteral("Metadata");
inline const QString Url      = QStringLiteral("xesam:url");
} // namespace DBusKeys::MPRIS


#pragma once

#include <QString>

namespace AppConfig {
inline const QString Name            = QStringLiteral(APP_NAME);
inline const QString OrgName         = QStringLiteral(APP_ORG_NAME);
inline const QString Version         = QStringLiteral(APP_VERSION);
inline const QString Description     = QStringLiteral("Application to track watched anime.");
inline const QString Style           = QStringLiteral("Fusion");
inline const QString InstanceName    = QStringLiteral("AniTrack.Single.Instance");
inline constexpr int InstanceTimeout = 200;

inline constexpr int CursorFlashTime = 0;
}; // namespace AppConfig


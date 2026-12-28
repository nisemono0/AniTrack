#pragma once

#include <QString>


namespace AnilistConfig {
inline const QString ClientId = QStringLiteral("45743");
inline const QString AuthUrl  = QStringLiteral("https://anilist.co/api/v2/oauth/authorize");
inline const QString ApiUrl   = QStringLiteral("https://graphql.anilist.co");

namespace HttpStatusCode {
inline constexpr int TooManyRequests = 429;
}

namespace HttpHeader {
inline const QString XRateLimitReset = QStringLiteral("X-RateLimit-Reset");
}

} // namespace AnilistConfig


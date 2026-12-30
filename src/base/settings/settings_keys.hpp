#pragma once

#include <QString>
#include <QStringList>


// Settings keys
namespace Settings::Keys {
namespace Anilist::User {
inline const QString AuthToken = QStringLiteral("AnilistUser/AuthToken");
inline const QString Name      = QStringLiteral("AnilistUser/Name");
inline const QString Id        = QStringLiteral("AnilistUser/Id");
inline const QString AvatarUrl = QStringLiteral("AnilistUser/AvatarUrl");
} // namespace Anilist::User

namespace Anilist::UserSettings {
inline const QString ScoreFormat   = QStringLiteral("AnilistUserSettings/ScoreFormat");
inline const QString TitleLanguage = QStringLiteral("AnilistUserSettings/TitleLanguage");
} // namespace Anilist::UserSettings

namespace Anilist::UserStats {
inline const QString AnimeCount        = QStringLiteral("AnilistUserStats/AnimeCount");
inline const QString EpisodesWatched   = QStringLiteral("AnilistUserStats/EpisodesWatched");
inline const QString MeanScore         = QStringLiteral("AnilistUserStats/MeanScore");
inline const QString MinutesWatched    = QStringLiteral("AnilistUserStats/MinutesWatched");
inline const QString StandardDeviation = QStringLiteral("AnilistUserStats/StandardDeviation");
} // namespace Anilist::UserStats

namespace Sync {
inline const QString UpdateUserInfoOnStart  = QStringLiteral("Sync/UpdateUserInfoOnStart");
inline const QString UpdateAnimeInfoOnStart = QStringLiteral("Sync/UpdateAnimeInfoOnStart");
inline const QString SyncAnimeOnStart       = QStringLiteral("Sync/SyncAnimeOnStart");
} // namespace Sync

namespace Recognition {
inline const QString EnableAnimeRecognition           = QStringLiteral("Recognition/EnableAnimeRecognition");
inline const QString EnableRecognitionPopup           = QStringLiteral("Recognition/EnableRecognitionPopup");
inline const QString AllowedMPRISServices             = QStringLiteral("Recognition/AllowedMPRISServices");
inline const QString MaxCacheMatches                  = QStringLiteral("Recognition/MaxCacheMatches");
inline const QString MinMatchScore                    = QStringLiteral("Recognition/MinMatchScore");
inline const QString RecognitionPopupDelay            = QStringLiteral("Recognition/RecognitionPopupDelay");
inline const QString RecognitionSuccessGotoNowPlaying = QStringLiteral("Recognition/RecognitionSuccessGotoNowPlaying");
inline const QString RecognitionSuccessMessage        = QStringLiteral("Recognition/RecognitionSuccessMessage");
inline const QString RecognitionSuccessNotification   = QStringLiteral("Recognition/RecognitionSuccessNotification");
inline const QString RecognitionFailGotoNowPlaying    = QStringLiteral("Recognition/RecognitionFailGotoNowPlaying");
inline const QString RecognitionFailMessage           = QStringLiteral("Recognition/RecognitionFailMessage");
inline const QString RecognitionFailNotification      = QStringLiteral("Recognition/RecognitionFailNotification");
inline const QString EnablePopupTimer                 = QStringLiteral("Recognition/EnablePopupTimer");
inline const QString EnableAutomaticPopupAccept       = QStringLiteral("Recognition/EnableAutomaticPopupAccept");
} // namespace Recognition

namespace Ui {
inline const QString StartMinimized            = QStringLiteral("Window/StartMinimized");
inline const QString SaveLoadWindowState       = QStringLiteral("Window/SaveLoadWindowState");
inline const QString SaveLoadAnimeHeaderState  = QStringLiteral("Window/SaveLoadAnimeHeaderState");
inline const QString SaveLoadSearchHeaderState = QStringLiteral("Window/SaveLoadSearchHeaderState");
} // namespace Ui

namespace Window {
inline const QString State = QStringLiteral("Window/WindowState");

namespace AnimeList {
inline const QString HeaderState = QStringLiteral("Window/AnimeList/HeaderState");
}
namespace AnimeSearch {
inline const QString HeaderState = QStringLiteral("Window/AnimeSearch/HeaderState");
}
} // namespace Window
} // namespace Settings::Keys


// Settings defaults
namespace Settings::Defaults {
namespace Sync {
inline constexpr bool UpdateUserInfoOnStart  = false;
inline constexpr bool UpdateAnimeInfoOnStart = false;
inline constexpr bool SyncAnimeOnStart       = false;
} // namespace Sync

namespace Recognition {
inline const QStringList AllowedMPRISServices{
    QStringLiteral("org.mpris.MediaPlayer2.mpv"),
    QStringLiteral("org.mpris.MediaPlayer2.vlc"),
    QStringLiteral("org.mpris.MediaPlayer2.haruna")
};
inline constexpr bool EnableAnimeRecognition           = true;
inline constexpr bool EnableRecognitionPopup           = true;
inline constexpr bool EnablePopupTimer                 = true;
inline constexpr int MaxCacheMatches                   = 10;
inline constexpr double MinMatchScore                  = 0.6;
inline constexpr int RecognitionPopupDelay             = 120;
inline constexpr bool EnableAutomaticPopupAccept       = false;
inline constexpr bool RecognitionSuccessGotoNowPlaying = true;
inline constexpr bool RecognitionSuccessMessage        = false;
inline constexpr bool RecognitionSuccessNotification   = true;
inline constexpr bool RecognitionFailGotoNowPlaying    = true;
inline constexpr bool RecognitionFailMessage           = true;
inline constexpr bool RecognitionFailNotification      = false;
} // namespace Recognition

namespace Ui {
inline constexpr bool StartMinimized            = false;
inline constexpr bool SaveLoadWindowState       = false;
inline constexpr bool SaveLoadAnimeHeaderState  = false;
inline constexpr bool SaveLoadSearchHeaderState = false;
} // namespace Ui
} // namespace Settings::Defaults


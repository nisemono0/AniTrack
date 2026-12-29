#pragma once

#include "base/database/database.hpp"

#include "base/dbus/mpris_watcher.hpp"

#include "base/cache/recognition_cache.hpp"

#include "base/recognition/anime_redirection.hpp"
#include "base/recognition/anime_file_parser.hpp"
#include "base/recognition/recognized_anime.hpp"

#include <QObject>
#include <QString>


class RecognitionManager final : public QObject {
    Q_OBJECT;
public:
    explicit RecognitionManager(
        Database *database,
        QObject *parent = nullptr
    );
    ~RecognitionManager() = default;

    void registerRunningPlayers();

public slots:
    void onSyncFinished();

    void onAnimeAddFinished(const QList<AnilistAnime> &anime_list);
    void onRecognizedAnimeSelected(const AnilistAnime &selected_anime);

signals:
    void requestShowNoMatchPage(const QString &message);
    void requestShowIdlePage();
    void requestShowSelectAnimePage(const QList<AnilistAnime> &recognized_anime,
                                    const QString &title,
                                    int episode,
                                    const QString &release_group);
    void requestShowNowPlayingPage(const RecognizedAnime &recognized_anime, const QString &title);
    void requestShowSearchPage(const QString &title, int episode);

private:
    Database *database_;

    AnimeFileParser::AnimeFileInfo recognized_file_info_;

    bool recognition_enabled_ = true;
    double min_score_ = 0.6;
    int max_matches_ = 10;

    MprisWatcher *mpris_watcher_;
    RecognitionCache *recognition_cache_;
    AnimeRedirection *anime_redirection_;

    void resetRecognition();

    void initCache();
    void initWatcher();

    void failRecognition(const QString &message);

    void handleSingleMatch(const int media_id);
    void handlePartialMatches(const QList<int> &media_ids);

private slots:
    void onMediaFileChanged(const QString &filename);
    void onMprisServicesCleared();

    void applySettings();

};


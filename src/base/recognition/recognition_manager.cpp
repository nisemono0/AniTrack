#include "base/recognition/recognition_manager.hpp"

#include "base/settings/app_settings.hpp"

#include "utils/log.hpp"
#include "utils/settings.hpp"

#include "base/recognition/title_normalizer.hpp"


RecognitionManager::RecognitionManager(
    Database *database,
    QObject *parent
) : QObject(parent),
    database_(database) {

    this->initCache();
    this->initWatcher();

    this->anime_redirection_ = new AnimeRedirection(this);

    this->applySettings();
    connect(App::instance()->settings(), &AppSettings::settingsChanged, this, &RecognitionManager::applySettings);
}

void RecognitionManager::registerRunningPlayers() {
    this->mpris_watcher_->registerRunningPlayers();
}

void RecognitionManager::onSyncFinished() {
    const auto media_list = this->database_->selectAllMedia();
    if (!media_list) {
        Log::warning(
            CONTEXT_CLASS,
            QStringLiteral("Failed to recreate recognition cache: %1").arg(
                media_list.error()
            )
        );
        return;
    }

    this->recognition_cache_->recreateCache(media_list.value());
}

void RecognitionManager::onAnimeAddFinished(const QList<AnilistAnime> &anime_list) {
    for (const auto &anime : anime_list) {
        this->recognition_cache_->addMedia(anime.media);
    }
    this->mpris_watcher_->reset();
    this->mpris_watcher_->registerRunningPlayers();
}

void RecognitionManager::onRecognizedAnimeSelected(const AnilistAnime &selected_anime) {
    // cache the selected anime then handle its id as a single match
    this->recognition_cache_->add(this->recognized_title_, selected_anime.media.id);

    this->handleSingleMatch(selected_anime.media.id);
}

void RecognitionManager::resetRecognition() {
    this->recognized_title_.clear();
    this->recognized_release_group_.clear();
    this->recognized_episode_ = AnimeFileParser::InvalidEpisode;
}

void RecognitionManager::initCache() {
    const auto media_list = this->database_->selectAllMedia();
    if (!media_list) {
        Log::warning(
            CONTEXT_CLASS,
            QStringLiteral("Failed to initialize recognition cache: %1").arg(
                media_list.error()
            )
        );
        this->recognition_cache_ = new RecognitionCache(this);
        return;
    }

    this->recognition_cache_ = new RecognitionCache(media_list.value(), this);
}

void RecognitionManager::initWatcher() {
    this->mpris_watcher_ = new MprisWatcher(this);

    connect(this->mpris_watcher_, &MprisWatcher::mediaFileChanged, this, &RecognitionManager::onMediaFileChanged);
    connect(this->mpris_watcher_, &MprisWatcher::mprisServicesCleared, this, &RecognitionManager::onMprisServicesCleared);
}

void RecognitionManager::failRecognition(const QString &message) {
    this->resetRecognition();
    Log::warning(CONTEXT_CLASS, message);
    emit requestShowNoMatchPage(message);
}

void RecognitionManager::handleSingleMatch(const int media_id) {
    const auto redirection = this->anime_redirection_->redirect(media_id, this->recognized_episode_);

    // select the recognized anime using redirected media id
    const auto local_anime = this->database_->selectAnimeByMediaIds({redirection.media_id});
    if (!local_anime) {
        this->failRecognition(
            QStringLiteral("Failed to select single match: %1").arg(local_anime.error())
        );
        return;
    }

    // redirected anime not in db; show the search page
    if (local_anime->isEmpty()) {
        emit requestShowSearchPage(this->recognized_title_, this->recognized_episode_);
        return;
    }

    // db media_id is unique so this should always return a single
    // anime for 1 id query
    const auto &anime = local_anime->constFirst();

    if (redirection.episode > anime.media.episodes && anime.media.episodes != 0) {
        emit requestShowSearchPage(this->recognized_title_, this->recognized_episode_);
        return;
    }

    RecognizedAnime recognized;
    recognized.anime = anime;
    recognized.release_group = this->recognized_release_group_;
    recognized.episode = redirection.episode;

    // recognized item in database, show it as now playing
    emit requestShowNowPlayingPage(recognized, this->recognized_title_);
}

void RecognitionManager::handlePartialMatches(const QList<int> &media_ids) {
    // if only 1 partial match exists, handle it as a single match
    if (media_ids.size() == 1) {
        this->handleSingleMatch(media_ids.constFirst());
        return;
    }

    // select partial matches
    const auto local_anime = this->database_->selectAnimeByMediaIds(media_ids);
    if (!local_anime) {
        this->failRecognition(
            QStringLiteral("Failed to select partial matches: %1").arg(local_anime.error())
        );
        return;
    }

    // no local anime with recognized ids; show the search page
    if (local_anime->isEmpty()) {
        emit requestShowSearchPage(this->recognized_title_, this->recognized_episode_);
        return;
    }

    // show the select anime page on loaded local_anime
    emit requestShowSelectAnimePage(
        local_anime.value(),
        this->recognized_title_,
        this->recognized_episode_,
        this->recognized_release_group_
    );
}

void RecognitionManager::onMediaFileChanged(const QString &filename) {
    Log::info(
        CONTEXT_CLASS,
        QStringLiteral("Now playing: %1").arg(filename)
    );

    this->resetRecognition();

    if (!this->recognition_enabled_) {
        emit requestShowNoMatchPage(
            QStringLiteral("Recognition disabled")
        );
        return;
    }

    const auto file_info = AnimeFileParser::parse(filename);
    if (file_info.title.isEmpty() || file_info.episode == AnimeFileParser::InvalidEpisode) {
        this->failRecognition(
            QStringLiteral("Failed to retrieve filename title: %1").arg(filename)
        );
        return;
    }

    this->recognized_title_ = file_info.title;
    this->recognized_episode_ = file_info.episode;
    this->recognized_release_group_ = file_info.release_group;

    const auto matches = this->recognition_cache_->findMatches(
        file_info.title,
        this->min_score_,
        this->max_matches_
    );

    // no recognition matches, show search page
    if (matches.isEmpty()) {
        emit requestShowSearchPage(file_info.title, file_info.episode);
        return;
    }

    // matches are sorted based on score, so first one has the
    // the best score or is an exact match
    const auto &first_match = matches.constFirst();
    if (first_match.score == RecognitionCache::ExactMatch) {
        this->handleSingleMatch(first_match.media_id);
        return;
    }

    // partial matches
    QList<int> media_ids;
    for (const auto &match : matches) {
        media_ids.append(match.media_id);
    }
    this->handlePartialMatches(media_ids);
}

void RecognitionManager::onMprisServicesCleared() {
    this->resetRecognition();
    emit requestShowIdlePage();
}

void RecognitionManager::applySettings() {
    this->recognition_enabled_ = Settings::get(Settings::Recognition::EnableAnimeRecognition, true);
    this->min_score_ = Settings::get(Settings::Recognition::MinMatchScore, 0.6);
    this->max_matches_ = Settings::get(Settings::Recognition::MaxCacheMatches, 10);

    if (!this->recognition_enabled_) {
        this->resetRecognition();
        emit requestShowIdlePage();
    }
}


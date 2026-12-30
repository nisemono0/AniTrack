#include "base/recognition/recognition_manager.hpp"
#include "base/recognition/title_normalizer.hpp"

#include "base/settings/settings_keys.hpp"

#include "utils/log.hpp"
#include "utils/settings.hpp"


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
    this->recognition_cache_->add(this->recognized_file_info_.title, selected_anime.media.id);

    this->handleSingleMatch(selected_anime.media.id);
}

void RecognitionManager::resetRecognition() {
    this->recognized_file_info_ = {};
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
    const auto redirection = this->anime_redirection_->redirect(media_id, this->recognized_file_info_.episode);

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
        emit requestShowSearchPage(this->recognized_file_info_.title, this->recognized_file_info_.episode);
        return;
    }

    // db media_id is unique so this should always return a single
    // anime for 1 id query
    const auto &anime = local_anime->constFirst();

    if (redirection.episode > anime.media.episodes && anime.media.episodes != 0) {
        emit requestShowSearchPage(this->recognized_file_info_.title, this->recognized_file_info_.episode);
        return;
    }

    RecognizedAnime recognized;
    recognized.anime = anime;
    recognized.release_group = this->recognized_file_info_.release_group;
    recognized.episode = redirection.episode;

    // recognized item in database, show it as now playing
    emit requestShowNowPlayingPage(recognized, this->recognized_file_info_.title);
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
        emit requestShowSearchPage(this->recognized_file_info_.title, this->recognized_file_info_.episode);
        return;
    }

    // show the select anime page on loaded local_anime
    emit requestShowSelectAnimePage(
        local_anime.value(),
        this->recognized_file_info_.title,
        this->recognized_file_info_.episode,
        this->recognized_file_info_.release_group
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
    if (!file_info) {
        this->failRecognition(file_info.error());
        return;
    }

    this->recognized_file_info_ = file_info.value();

    const auto matches = this->recognition_cache_->findMatches(
        this->recognized_file_info_.title,
        this->min_score_,
        this->max_matches_
    );

    // no recognition matches, show search page
    if (matches.isEmpty()) {
        emit requestShowSearchPage(
            this->recognized_file_info_.title,
            this->recognized_file_info_.episode
        );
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
    this->recognition_enabled_ = Settings::get(
        Settings::Keys::Recognition::EnableAnimeRecognition,
        Settings::Defaults::Recognition::EnableAnimeRecognition
    );
    this->min_score_ = Settings::get(
        Settings::Keys::Recognition::MinMatchScore,
        Settings::Defaults::Recognition::MinMatchScore
    );
    this->max_matches_ = Settings::get(
        Settings::Keys::Recognition::MaxCacheMatches,
        Settings::Defaults::Recognition::MaxCacheMatches
    );

    this->mpris_watcher_->setAllowedServices(
        Settings::get(
            Settings::Keys::Recognition::AllowedMPRISServices,
            Settings::Defaults::Recognition::AllowedMPRISServices
        )
    );

    if (!this->recognition_enabled_) {
        this->resetRecognition();
        emit requestShowIdlePage();
    } else {
        this->mpris_watcher_->reset();
        this->mpris_watcher_->registerRunningPlayers();
    }
}


#include "base/sync/sync_manager.hpp"


SyncManager::SyncManager(
    AnilistApi *anilist_api,
    Database *database,
    QObject *parent
) : QObject(parent),
    database_(database),
    anilist_api_(anilist_api) {

    // Handle api errors
    connect(this->anilist_api_, &AnilistApi::fetchListFailed, this, &SyncManager::handleApiFailure);
    connect(this->anilist_api_, &AnilistApi::addAnimeFailed, this, &SyncManager::handleApiFailure);
    connect(this->anilist_api_, &AnilistApi::updateAnimeFailed, this, &SyncManager::handleApiFailure);
    connect(this->anilist_api_, &AnilistApi::deleteAnimeFailed, this, &SyncManager::handleApiFailure);
}

void SyncManager::requestSync() {
    if (this->sync_in_progress_) {
        return;
    }

    this->resetSync();
    this->sync_in_progress_ = true;

    emit listFetchStarted(
        QStringLiteral("Sync"),
        QStringLiteral("Fetching anime list...")
    );

    connect(this->anilist_api_, &AnilistApi::fetchListFinished, this, &SyncManager::onSyncFetchListFinished, Qt::SingleShotConnection);

    this->anilist_api_->fetchList();
}

void SyncManager::requestMediaSync() {
    if (this->sync_in_progress_) {
        return;
    }

    this->resetSync();
    this->sync_in_progress_ = true;

    emit listFetchStarted(
        QStringLiteral("Media sync"),
        QStringLiteral("Fetching anime info...")
    );

    connect(this->anilist_api_, &AnilistApi::fetchListFinished, this, &SyncManager::onMediaSyncFetchListFinished, Qt::SingleShotConnection);

    this->anilist_api_->fetchList();
}

void SyncManager::resetSync() {
    // Disconnect any remaining singleshot api signals
    disconnect(this->anilist_api_, &AnilistApi::fetchListFinished, this, &SyncManager::onSyncFetchListFinished);
    disconnect(this->anilist_api_, &AnilistApi::fetchListFinished, this, &SyncManager::onMediaSyncFetchListFinished);

    disconnect(this->anilist_api_, &AnilistApi::addAnimeFinished, this, &SyncManager::onAddAnimeFinished);
    disconnect(this->anilist_api_, &AnilistApi::updateAnimeFinished, this, &SyncManager::onUpdateAnimeFinished);
    disconnect(this->anilist_api_, &AnilistApi::deleteAnimeFinished, this, &SyncManager::onDeleteAnimeFinished);

    this->current_anime_ = 0;
    this->pending_anime_.clear();

    this->sync_in_progress_ = false;
}

void SyncManager::finishSync() {
    this->resetSync();
    emit listFetchFinished();
    emit syncProgressFinished();
    emit syncFinished();
}

void SyncManager::failSync(const QString &message) {
    this->resetSync();
    emit listFetchFinished();
    emit syncProgressFinished();
    emit syncFailed(
        QStringLiteral("Sync"),
        message
    );
}

void SyncManager::startPendingSync() {
    if (!this->sync_in_progress_) {
        return;
    }

    const auto pending_anime = this->database_->selectAllPendingEntries();
    if (!pending_anime) {
        this->failSync(QStringLiteral("Failed to load local pending anime"));
        return;
    }

    if (pending_anime->isEmpty()) {
        this->finishSync();
        return;
    }

    this->current_anime_ = 0;
    this->pending_anime_ = std::move(pending_anime.value());

    emit syncProgressStarted(
        QStringLiteral("Sync"),
        QStringLiteral("Syncing..."),
        this->current_anime_,
        this->pending_anime_.size()
    );

    this->processNextEntry();
}

void SyncManager::processNextEntry() {
    if (this->current_anime_ >= this->pending_anime_.size()) {
        this->finishSync();
        return;
    }

    const AnilistAnime anime = this->pending_anime_.at(this->current_anime_);

    emit syncProgressUpdated(this->current_anime_);
    this->current_anime_ += 1;

    switch (anime.entry.state().pending_operation) {
        // Nothing to do
        case AnilistEntry::PendingOperation::NONE: {
            this->processNextEntry();
            break;
        }
        // Add on anilist
        case AnilistEntry::PendingOperation::ADD: {
            connect(this->anilist_api_, &AnilistApi::addAnimeFinished, this, &SyncManager::onAddAnimeFinished, Qt::SingleShotConnection);
            this->anilist_api_->addAnime(anime);
            break;
        }
        // Update on anilist
        case AnilistEntry::PendingOperation::UPDATE: {
            connect(this->anilist_api_, &AnilistApi::updateAnimeFinished, this, &SyncManager::onUpdateAnimeFinished, Qt::SingleShotConnection);
            this->anilist_api_->updateAnime(anime);
            break;
        }
        // Remove from anilist
        case AnilistEntry::PendingOperation::REMOVE: {
            connect(this->anilist_api_, &AnilistApi::deleteAnimeFinished, this, &SyncManager::onDeleteAnimeFinished, Qt::SingleShotConnection);
            this->anilist_api_->deleteAnime(anime);
            break;
        }
        default:
            break;
    }
}

void SyncManager::resolveLocalToRemote(const QList<AnilistAnime> &local_anime,
                                       const QList<AnilistAnime> &remote_anime,
                                       QList<AnilistAnime> &upserts,
                                       QList<int> &deletions) {

    // anilist media_id -> index in anime
    QHash<int, int> idx_by_media_id;
    idx_by_media_id.reserve(remote_anime.size());
    for (int i = 0; i < remote_anime.size(); i++) {
        idx_by_media_id.insert(
            remote_anime.at(i).media.id,
            i
        );
    }

    // Resolve local -> remote
    for (const auto &local : local_anime) {
        const auto entry_idx = idx_by_media_id.constFind(
            local.media.id
        );

        // Local anime has no matching anilist entry
        if (entry_idx == idx_by_media_id.constEnd()) {
            this->resolveMissingAnime(local, upserts, deletions);
            continue;
        }

        // Local anime has an existing anilist entry
        const auto &remote = remote_anime.at(entry_idx.value());
        this->resolveExistingAnime(local, remote, upserts);
    }
}

void SyncManager::resolveRemoteToLocal(const QList<AnilistAnime> &local_anime,
                                       const QList<AnilistAnime> &remote_anime,
                                       QList<AnilistAnime> &upserts) {

    // local media_id -> index in local anime
    QHash<int, int> idx_by_media_id;
    idx_by_media_id.reserve(local_anime.size());
    for (int i = 0; i < local_anime.size(); i++) {
        idx_by_media_id.insert(
            local_anime.at(i).media.id,
            i
        );
    }

    // Resolve remote -> local
    for (const auto &remote : remote_anime) {
        const auto entry_idx = idx_by_media_id.constFind(
            remote.media.id
        );

        // Remote anime has no matching local one
        if (entry_idx == idx_by_media_id.constEnd()) {
            upserts.append(remote);
        }
    }
}

void SyncManager::resolveMissingAnime(const AnilistAnime &local, QList<AnilistAnime> &upserts, QList<int> &deletions) {
    switch (local.entry.state().pending_operation) {
        case AnilistEntry::PendingOperation::NONE: {
            // Local has no pending changes and remote is deleted
            deletions.append(local.entry.localId());
            break;
        }
        case AnilistEntry::PendingOperation::ADD: {
            // Anime is local only, do nothing
            break;
        }
        case AnilistEntry::PendingOperation::UPDATE: {
            // Anilist anime was deleted while local has pending changes
            AnilistAnime updated_anime = local;
            updated_anime.entry.setId(AnilistEntry::InvalidId);
            auto updated_state = updated_anime.entry.state();
            updated_state.pending_operation = AnilistEntry::PendingOperation::ADD;
            updated_anime.entry.addState(updated_state);
            upserts.append(std::move(updated_anime));
            break;
        }
        case AnilistEntry::PendingOperation::REMOVE: {
            // Anilist anime already gone
            deletions.append(local.entry.localId());
            break;
        }
        default:
            break;
    }
}

void SyncManager::resolveExistingAnime(const AnilistAnime &local, const AnilistAnime &remote, QList<AnilistAnime> &upserts) {
    switch (local.entry.state().pending_operation) {
        case AnilistEntry::PendingOperation::NONE: {
            // Update local if anilist anime is newer
            if (local.entry.state().updated_at < remote.entry.state().updated_at) {
                AnilistAnime updated_anime = remote;
                updated_anime.entry.setLocalId(local.entry.localId());
                upserts.append(std::move(updated_anime));
            }
            break;
        }
        // New local anime but anilist anime already exists
        case AnilistEntry::PendingOperation::ADD: {
            AnilistAnime added_anime;

            // Local newer than anilist, local becomes update
            if (local.entry.state().updated_at > remote.entry.state().updated_at) {
                added_anime = local;
                added_anime.entry.setId(remote.entry.id());
                auto state = added_anime.entry.state();
                state.pending_operation = AnilistEntry::PendingOperation::UPDATE;
                added_anime.entry.addState(state);
            } else {
                // Anilist newer or the same, remote wins
                added_anime = remote;
                added_anime.entry.setLocalId(local.entry.localId());
                auto state = added_anime.entry.state();
                state.pending_operation = AnilistEntry::PendingOperation::NONE;
                added_anime.entry.addState(state);
            }

            upserts.append(std::move(added_anime));
            break;
        }
        // Anilist entry exists and local has pending changes
        case AnilistEntry::PendingOperation::UPDATE: {
            AnilistAnime updated_anime;

            // Similar to ADD, either update local from remote or remote from local
            if (local.entry.state().updated_at > remote.entry.state().updated_at) {
                updated_anime = local;
                updated_anime.entry.setId(remote.entry.id());
            } else {
                // Remote defaults to PendingOperation::NONE
                updated_anime = remote;
                updated_anime.entry.setLocalId(local.entry.localId());
                auto state = updated_anime.entry.state();
                state.pending_operation = AnilistEntry::PendingOperation::NONE;
                updated_anime.entry.addState(state);
            }

            upserts.append(std::move(updated_anime));
            break;
        }
        // Anilist entry exists, do nothing
        case AnilistEntry::PendingOperation::REMOVE: {
            break;
        }
        default:
            break;
    }
}

void SyncManager::handleApiFailure(const QString &message) {
    this->failSync(message);
}

void SyncManager::onSyncFetchListFinished(const QList<AnilistAnime> &anime_list) {
    const auto local_anime = this->database_->selectAllEntries();
    if (!local_anime) {
        this->failSync(QStringLiteral("Failed to load local anime"));
        return;
    }

    // Always upsert medias, since they could've been updated
    if (!this->database_->upsertMedias(anime_list)) {
        this->failSync(QStringLiteral("Failed to update Anilist medias"));
        return;
    }

    QList<AnilistAnime> upserts;
    QList<int> deletions;

    this->resolveLocalToRemote(local_anime.value(), anime_list, upserts, deletions);
    this->resolveRemoteToLocal(local_anime.value(), anime_list, upserts);

    // Apply the above resolves in the database
    if (!this->database_->upsertEntries(upserts)) {
        this->failSync(QStringLiteral("Failed to resolve Anilist<->Local updates"));
        return;
    }

    if (!this->database_->deleteEntries(deletions)) {
        this->failSync(QStringLiteral("Failed to resolve Anilist<->Local deletions"));
        return;
    }

    emit listFetchFinished();

    this->startPendingSync();
}

void SyncManager::onMediaSyncFetchListFinished(const QList<AnilistAnime> &anime_list) {
    if (!this->database_->upsertMedias(anime_list)) {
        this->failSync(QStringLiteral("Failed to update Anilist medias"));
        return;
    }
    this->finishSync();
}

void SyncManager::onAddAnimeFinished(const AnilistAnime &anime) {
    if (!this->database_->upsertEntry(anime)) {
        this->failSync(QStringLiteral("Failed to add anime"));
        return;
    }
    this->processNextEntry();
}

void SyncManager::onUpdateAnimeFinished(const AnilistAnime &anime) {
    if (!this->database_->upsertEntry(anime)) {
        this->failSync(QStringLiteral("Failed to update anime"));
        return;
    }
    this->processNextEntry();
}

void SyncManager::onDeleteAnimeFinished(int local_id) {
    if (!this->database_->deleteEntry(local_id)) {
        this->failSync(QStringLiteral("Failed to remove anime"));
        return;
    }
    this->processNextEntry();
}


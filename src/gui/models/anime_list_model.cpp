#include "gui/models/anime_list_model.hpp"

#include "utils/anilist.hpp"

#include <QBrush>


AnimeListModel::AnimeListModel(QObject *parent) : QAbstractItemModel(parent) {
    this->last_updated_timer_ = new QTimer(this);

    connect(this->last_updated_timer_, &QTimer::timeout, this, [this] {
        this->updateCurrentEpoch();

        emit dataChanged(
            this->index(0, static_cast<int>(Columns::LastUpdated)),
            this->index(this->rowCount() - 1, static_cast<int>(Columns::LastUpdated)),
            {Qt::DisplayRole}
        );
    });

    this->last_updated_timer_->start(std::chrono::minutes(1));
}

QModelIndex AnimeListModel::index(int row, int column, const QModelIndex &parent) const {
    if (parent.isValid()) {
        return QModelIndex();
    }

    if (row < 0 || row >= this->anime_list_.size()) {
        return QModelIndex();
    }

    if (column < 0 || column >= static_cast<int>(Columns::ColumnCount)) {
        return QModelIndex();
    }

    return createIndex(row, column);
}

QModelIndex AnimeListModel::parent(const QModelIndex &index) const {
    return QModelIndex();
}

int AnimeListModel::rowCount(const QModelIndex &parent) const {
    if (parent.isValid()) {
        return 0;
    }
    return this->anime_list_.size();
}

int AnimeListModel::columnCount(const QModelIndex &parent) const {
    if (parent.isValid()) {
        return 0;
    }
    return static_cast<int>(Columns::ColumnCount);
}

QVariant AnimeListModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid()) {
        return QVariant();
    }

    if (index.row() < 0 || index.row() >= this->anime_list_.size()) {
        return QVariant();
    }

    const AnilistAnime &anime = this->anime_list_.at(index.row());
    const Columns column = static_cast<Columns>(index.column());

    switch (role) {
        // User roles
        case UserRoles::Anime:
            return QVariant::fromValue(anime);
        case UserRoles::MediaId:
            return anime.media.id;
        case UserRoles::PendingOperation:
            return QVariant::fromValue(anime.entry.state().pending_operation);
        case UserRoles::EntryProgress:
            return anime.entry.state().progress;
        case UserRoles::EntryScore:
            return anime.entry.state().score;
        case UserRoles::MediaEpisodes:
            return anime.media.episodes;
        case UserRoles::IsAdult:
            return anime.media.is_adult;
        case UserRoles::IsPrivate:
            return anime.entry.isPrivate();
        case UserRoles::MediaTitle:
            return QVariant::fromValue(anime.media.title);
        case UserRoles::MediaSynonyms:
            return anime.media.synonyms;
        case UserRoles::EntryStatus:
            return QVariant::fromValue(anime.entry.state().status);
        // Tooltip data
        case UserRoles::ToolTipCoverUrl:
            return anime.media.cover_url;
        case UserRoles::ToolTipTitle:
            return AnilistUtils::animeTitleToPrettyString(anime.media.title, this->title_language_);
        case UserRoles::ToolTipFormat:
            return AnilistUtils::mediaFormatToPrettyString(anime.media.format);
        case UserRoles::ToolTipEpisodes:
            return AnilistUtils::mediaEpisodesToPrettyString(anime.media.episodes);
        case UserRoles::ToolTipNextAiring:
            return AnilistUtils::mediaNextAiringEpisodeToPrettyString(anime.media.next_airing_episode);
        case UserRoles::ToolTipStatus:
            return AnilistUtils::mediaStatusToPrettyString(anime.media.status);
        case UserRoles::ToolTipSeason:
            return AnilistUtils::mediaSeasonToPrettyString(anime.media.season, anime.media.season_year);
        case UserRoles::ToolTipGenres:
            return anime.media.genres.join(QStringLiteral(", "));
        case UserRoles::ToolTipEntryScore:
            return AnilistUtils::mediaScoreToPrettyString(anime.media.weighted_score);
        // Role used to sort the columns
        case UserRoles::Sort: {
            switch (column) {
                case Columns::PendingIcon:
                    return static_cast<int>(anime.entry.state().pending_operation);
                case Columns::Title:
                    return AnilistUtils::animeTitleToPrettyString(anime.media.title, this->title_language_);
                case Columns::Progress:
                    return anime.entry.state().progress;
                case Columns::EntryScore:
                    return anime.entry.state().score;
                case Columns::MediaScore:
                    return anime.media.weighted_score;
                case Columns::Format:
                    return static_cast<int>(anime.media.format);
                case Columns::Season:
                    return anime.media.season_year * 5 + static_cast<int>(anime.media.season);
                case Columns::EntryStatus:
                    return static_cast<int>(anime.entry.state().status);
                case Columns::MediaStatus:
                    return static_cast<int>(anime.media.status);
                case Columns::NextAiring:
                    return anime.media.next_airing_episode.airing_at;
                case Columns::LastUpdated:
                    return anime.entry.state().updated_at;
                case Columns::StartedAt:
                    return anime.entry.state().started_at;
                case Columns::CompletedAt:
                    return anime.entry.state().completed_at;
                case Columns::IsAdult:
                    return anime.media.is_adult;
                case Columns::IsPrivate:
                    return anime.entry.isPrivate();
                case Columns::RewatchCount:
                    return anime.entry.state().repeat;
                default:
                    return QVariant();
            }
            break;
        }
        // Display role
        case Qt::DisplayRole: {
            switch (column) {
                case Columns::PendingIcon:
                    return QVariant(); // Delegate column
                case Columns::Title:
                    return AnilistUtils::animeTitleToPrettyString(anime.media.title, this->title_language_);
                case Columns::Progress:
                    return QVariant(); // Delegate column
                case Columns::EntryScore:
                    return AnilistUtils::entryScoreToPrettyString(anime.entry.state().score, this->score_format_);
                case Columns::MediaScore:
                    return AnilistUtils::mediaScoreToPrettyString(anime.media.weighted_score);
                case Columns::Format:
                    return AnilistUtils::mediaFormatToPrettyString(anime.media.format);
                case Columns::Season:
                    return AnilistUtils::mediaSeasonToPrettyString(anime.media.season, anime.media.season_year);
                case Columns::EntryStatus:
                    return AnilistUtils::entryStatusToPrettyString(anime.entry.state().status);
                case Columns::MediaStatus:
                    return AnilistUtils::mediaStatusToPrettyString(anime.media.status);
                case Columns::NextAiring:
                    return AnilistUtils::mediaNextAiringEpisodeToPrettyString(anime.media.next_airing_episode);
                case Columns::LastUpdated:
                    return AnilistUtils::epochToPrettyString(
                        anime.entry.state().updated_at,
                        this->current_epoch_
                    );
                case Columns::StartedAt:
                    return AnilistUtils::dateToPrettyString(anime.entry.state().started_at);
                case Columns::CompletedAt:
                    return AnilistUtils::dateToPrettyString(anime.entry.state().completed_at);
                case Columns::IsAdult:
                    return QVariant(); // Delegate column
                case Columns::IsPrivate:
                    return QVariant(); // Delegate column
                case Columns::RewatchCount:
                    return AnilistUtils::rewatchToPrettyString(anime.entry.state().repeat);
                default:
                    return QVariant();
            }
            break;
        }
        // Color
        case Qt::ForegroundRole: {
            switch (column) {
                case Columns::EntryScore: {
                    if (anime.entry.state().score <= 0) {
                        return QBrush(Qt::gray);
                    }
                    break;
                }
                case Columns::MediaScore: {
                    if (anime.media.weighted_score <= 0) {
                        return QBrush(Qt::gray);
                    }
                    break;
                }
                case Columns::Format: {
                    if (anime.media.format == AnilistMedia::Format::INVALID) {
                        return QBrush(Qt::gray);
                    }
                    break;
                }
                case Columns::Season: {
                    if (anime.media.season == AnilistMedia::Season::INVALID) {
                        return QBrush(Qt::gray);
                    }
                    break;
                }
                case Columns::MediaStatus: {
                    if (anime.media.status == AnilistMedia::Status::NOT_YET_RELEASED) {
                        return QBrush(Qt::gray);
                    }
                    break;
                }
                case Columns::NextAiring: {
                    if (anime.media.next_airing_episode.airing_at == AnilistMedia::InvalidNextEp &&
                        anime.media.next_airing_episode.episode == AnilistMedia::InvalidNextEp) {
                        return QBrush(Qt::gray);
                    }
                    break;
                }
                case Columns::LastUpdated: {
                    if (anime.entry.state().updated_at <= 0) {
                        return QBrush(Qt::gray);
                    }
                    break;
                }
                case Columns::StartedAt: {
                    if (!anime.entry.state().started_at.isValid()) {
                        return QBrush(Qt::gray);
                    }
                    break;
                }
                case Columns::CompletedAt: {
                    if (!anime.entry.state().completed_at.isValid()) {
                        return QBrush(Qt::gray);
                    }
                    break;
                }
                case Columns::RewatchCount: {
                    if (anime.entry.state().repeat <= 0) {
                        return QBrush(Qt::gray);
                    }
                    break;
                }
                default:
                    return QVariant();
            }
            break;
        }
        // Text alignment
        case Qt::TextAlignmentRole: {
            switch (column) {
                case Columns::Title:
                    return QVariant::fromValue(Qt::AlignLeft | Qt::AlignVCenter);
                case Columns::Season:
                    return QVariant::fromValue(Qt::AlignRight | Qt::AlignVCenter);
                case Columns::NextAiring: {
                    if (anime.media.next_airing_episode.airing_at == AnilistMedia::InvalidNextEp &&
                        anime.media.next_airing_episode.episode == AnilistMedia::InvalidNextEp) {
                        return Qt::AlignCenter;
                    }
                    return QVariant::fromValue(Qt::AlignLeft | Qt::AlignVCenter);
                }
                default:
                    return Qt::AlignCenter;
            }
            break;
        }
    }

    return QVariant();
}

QVariant AnimeListModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (orientation != Qt::Horizontal) {
        return QVariant();
    }

    const Columns column = static_cast<Columns>(section);

    switch (role) {
        // Header titles used for context menu
        case HeaderRoles::ContextMenuTitle: {
            switch (column) {
                // Return custom context menu title for pendig icon
                case Columns::PendingIcon:
                    return QStringLiteral("Pending operation");
                // Use the displayed header title for the rest
                default:
                    return this->headerData(section, orientation, Qt::DisplayRole);
                    break;
            }
        }
        // Header title
        case Qt::DisplayRole: {
            switch (column) {
                case Columns::PendingIcon:
                    return QVariant();
                case Columns::Title:
                    return QStringLiteral("Anime title");
                case Columns::Progress:
                    return QStringLiteral("Progress");
                case Columns::EntryScore:
                    return QStringLiteral("Score");
                case Columns::MediaScore:
                    return QStringLiteral("Rating");
                case Columns::Format:
                    return QStringLiteral("Format");
                case Columns::Season:
                    return QStringLiteral("Season");
                case Columns::EntryStatus:
                    return QStringLiteral("Status");
                case Columns::MediaStatus:
                    return QStringLiteral("Anime status");
                case Columns::NextAiring:
                    return QStringLiteral("Airing next");
                case Columns::LastUpdated:
                    return QStringLiteral("Last updated");
                case Columns::StartedAt:
                    return QStringLiteral("Started");
                case Columns::CompletedAt:
                    return QStringLiteral("Completed");
                case Columns::IsAdult:
                    return QStringLiteral("Adult");
                case Columns::IsPrivate:
                    return QStringLiteral("Private");
                case Columns::RewatchCount:
                    return QStringLiteral("Rewatches");
                default:
                    return QVariant();
            }
        }
        // Text alignment
        case Qt::TextAlignmentRole: {
            switch (column) {
                case Columns::Title:
                case Columns::NextAiring:
                    return QVariant::fromValue(Qt::AlignLeft | Qt::AlignVCenter);
                case Columns::Season:
                    return QVariant::fromValue(Qt::AlignRight | Qt::AlignVCenter);
                default:
                    return Qt::AlignCenter;
            }
        }
    }

    return QVariant();
}

Qt::ItemFlags AnimeListModel::flags(const QModelIndex &index) const {
    if (!index.isValid()) {
        return QAbstractItemModel::flags(index);
    }

    switch (static_cast<Columns>(index.column())) {
        case Columns::Progress:
            return QAbstractItemModel::flags(index) | Qt::ItemIsEditable;
        case Columns::EntryScore:
            return QAbstractItemModel::flags(index) | Qt::ItemIsEditable;
        case Columns::EntryStatus:
            return QAbstractItemModel::flags(index) | Qt::ItemIsEditable;
        case Columns::StartedAt:
            return QAbstractItemModel::flags(index) | Qt::ItemIsEditable;
        case Columns::CompletedAt:
            return QAbstractItemModel::flags(index) | Qt::ItemIsEditable;
        default:
            return QAbstractItemModel::flags(index);
    }
}

void AnimeListModel::updateUserPreferences(const AnilistAccount::User &user) {
    this->score_format_ = user.score_format;
    this->title_language_ = user.title_language;

    emit dataChanged(
        this->index(0, 0),
        this->index(this->rowCount() - 1, this->columnCount() - 1),
        {Qt::DisplayRole}
    );

}

void AnimeListModel::setAnime(const QList<AnilistAnime> &anime_list) {
    this->updateCurrentEpoch();

    beginResetModel();

    this->anime_list_ = anime_list;

    this->rebuildLocalIdHash();
    this->rebuildStatusCount();

    endResetModel();
}

void AnimeListModel::updateAnime(const QList<AnilistAnime> &anime_list) {
    this->updateCurrentEpoch();

    for (const auto &anime : anime_list) {
        const auto it = this->local_id_to_anime_.constFind(anime.entry.localId());
        if (it == this->local_id_to_anime_.constEnd()) {
            continue;
        }

        const int entry_idx = it.value();

        const auto old_status = this->anime_list_.at(entry_idx).entry.state().status;
        const auto new_status = anime.entry.state().status;

        this->updateStatusCount(old_status, new_status);

        this->anime_list_[entry_idx] = anime;

        emit dataChanged(
            this->index(entry_idx, 0),
            this->index(entry_idx, this->columnCount() - 1)
        );
    }
}

void AnimeListModel::addAnime(const QList<AnilistAnime> &anime_list) {
    this->updateCurrentEpoch();

    const int first_row = this->anime_list_.size();
    const int last_row = first_row + anime_list.size() - 1;

    beginInsertRows(QModelIndex(), first_row, last_row);

    for (const auto &anime : anime_list) {
        const int anime_idx = this->anime_list_.size();

        this->anime_list_.append(anime);

        this->local_id_to_anime_.insert(anime.entry.localId(), anime_idx);
        this->entry_status_to_count_[anime.entry.state().status]++;
    }

    endInsertRows();
}

AnimeListModel::AnimeListStatusCount AnimeListModel::statusCount() const {
    return {
        .watching = this->entry_status_to_count_.value(AnilistEntry::Status::CURRENT) +
                    this->entry_status_to_count_.value(AnilistEntry::Status::REPEATING),
        .completed = this->entry_status_to_count_.value(AnilistEntry::Status::COMPLETED),
        .paused = this->entry_status_to_count_.value(AnilistEntry::Status::PAUSED),
        .dropped = this->entry_status_to_count_.value(AnilistEntry::Status::DROPPED),
        .planning = this->entry_status_to_count_.value(AnilistEntry::Status::PLANNING),
        .all = this->rowCount()
    };
}

void AnimeListModel::rebuildLocalIdHash() {
    this->local_id_to_anime_.clear();
    this->local_id_to_anime_.reserve(this->anime_list_.size());

    for (int i = 0; i < this->anime_list_.size(); i++) {
        this->local_id_to_anime_.insert(
            this->anime_list_.at(i).entry.localId(),
            i
        );
    }
}

void AnimeListModel::rebuildStatusCount() {
    this->entry_status_to_count_.clear();

    for (const auto &anime : std::as_const(this->anime_list_)) {
        this->entry_status_to_count_[anime.entry.state().status]++;
    }
}

void AnimeListModel::updateStatusCount(AnilistEntry::Status old_status, AnilistEntry::Status new_status) {
    if (old_status == new_status) {
        return;
    }

    this->entry_status_to_count_[old_status]--;
    this->entry_status_to_count_[new_status]++;
}

void AnimeListModel::updateCurrentEpoch() {
    this->current_epoch_ = DateUtils::currentEpochTime();
}


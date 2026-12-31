#pragma once

#include "base/anilist/anilist_account.hpp"
#include "base/anilist/anilist_anime.hpp"

#include "utils/date.hpp"

#include <QAbstractItemModel>
#include <QModelIndex>
#include <QHash>
#include <QTimer>
#include <QMetaType>


class AnimeListModel final : public QAbstractItemModel {
    Q_OBJECT;
public:
    enum class Columns {
        PendingIcon = 0,
        Title,
        Progress,
        EntryScore,
        MediaScore,
        Format,
        Season,
        EntryStatus,
        MediaStatus,
        NextAiring,
        LastUpdated,
        StartedAt,
        CompletedAt,
        IsAdult,
        IsPrivate,
        RewatchCount,
        // Total columns
        ColumnCount
    };
    Q_ENUM(Columns);

    enum UserRoles {
        Anime = Qt::UserRole + 1,
        MediaId,
        // For tooltip
        ToolTipCoverUrl,
        ToolTipTitle,
        ToolTipFormat,
        ToolTipEpisodes,
        ToolTipNextAiring,
        ToolTipStatus,
        ToolTipSeason,
        ToolTipGenres,
        ToolTipEntryScore,
        // For delegate
        PendingOperation,
        EntryProgress,
        EntryScore,
        MediaEpisodes,
        IsAdult,
        IsPrivate,
        // For proxy
        MediaTitle,
        MediaSynonyms,
        EntryStatus,
        Sort,
    };
    Q_ENUM(UserRoles);

    enum HeaderRoles {
        ContextMenuTitle = Qt::UserRole + 1
    };
    Q_ENUM(HeaderRoles);

    struct AnimeListStatusCount {
        int watching = 0;
        int completed = 0;
        int paused = 0;
        int dropped = 0;
        int planning = 0;
        int all = 0;
    };

    explicit AnimeListModel(QObject *parent = nullptr);
    ~AnimeListModel() = default;

    QModelIndex index(int row, int column, const QModelIndex &parent = QModelIndex()) const override;
    QModelIndex parent(const QModelIndex &index) const override;
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;

    void updateUserPreferences(const AnilistAccount::User &user);

    void setAnime(const QList<AnilistAnime> &anime_list);
    void updateAnime(const QList<AnilistAnime> &anime_list);
    void addAnime(const QList<AnilistAnime> &anime_list);

    AnimeListStatusCount statusCount() const;

private:
    AnilistAccount::ScoreFormat score_format_;
    AnilistAccount::TitleLanguage title_language_;

    qint64 current_epoch_ = DateUtils::currentEpochTime();
    QTimer *last_updated_timer_;

    QList<AnilistAnime> anime_list_;
    QHash<int, int> local_id_to_anime_;

    QHash<AnilistEntry::Status, int> entry_status_to_count_;

    void rebuildLocalIdHash();

    void rebuildStatusCount();
    void updateStatusCount(AnilistEntry::Status old_status, AnilistEntry::Status new_status);

    void updateCurrentEpoch();
};

Q_DECLARE_METATYPE(AnimeListModel::AnimeListStatusCount);


#include "gui/models/anime_list_proxy.hpp"
#include "gui/models/anime_list_model.hpp"

#include <algorithm>


AnimeListProxy::AnimeListProxy(QObject *parent) : QSortFilterProxyModel(parent) {
    this->setDynamicSortFilter(true);

    this->setSortRole(AnimeListModel::UserRoles::Sort);
}

void AnimeListProxy::setFilterText(const QString &text) {
    beginFilterChange();

    this->filter_text_ = text;

    if (text.isEmpty()) {
        this->filter_tab_ = this->selected_tab_;
    } else {
        this->filter_tab_ = AnimeListTabBar::Tab::All;
    }

    endFilterChange(QSortFilterProxyModel::Direction::Rows);
}

void AnimeListProxy::setFilterTab(AnimeListTabBar::Tab tab) {
    this->selected_tab_ = tab;

    if (this->filter_tab_ == tab) {
        return;
    }

    beginFilterChange();

    this->filter_tab_ = tab;

    endFilterChange(QSortFilterProxyModel::Direction::Rows);
}

void AnimeListProxy::setPendingFilter(bool filter_pending) {
    if (this->filter_pending_ == filter_pending) {
        return;
    }

    beginFilterChange();

    this->filter_pending_ = filter_pending;

    endFilterChange(QSortFilterProxyModel::Direction::Rows);
}

bool AnimeListProxy::filterAcceptsRow(int source_row, const QModelIndex &source_parent) const {
    const QModelIndex index = this->sourceModel()->index(
        source_row,
        static_cast<int>(AnimeListModel::Columns::Title),
        source_parent
    );

    if (!index.isValid()) {
        return false;
    }

    if (this->filter_pending_) {
        const AnilistEntry::PendingOperation pending = index.data(
            AnimeListModel::UserRoles::PendingOperation
        ).value<AnilistEntry::PendingOperation>();

        if (pending == AnilistEntry::PendingOperation::NONE) {
            return false;
        }
    }

    const AnilistEntry::Status status = index.data(AnimeListModel::UserRoles::EntryStatus).value<AnilistEntry::Status>();

    switch (this->filter_tab_) {
        case AnimeListTabBar::Tab::Watching: {
            if (status != AnilistEntry::Status::CURRENT &&
                status != AnilistEntry::Status::REPEATING) {
                return false;
            }
            break;
        }
        case AnimeListTabBar::Tab::Completed: {
            if (status != AnilistEntry::Status::COMPLETED) {
                return false;
            }
            break;
        }
        case AnimeListTabBar::Tab::Paused: {
            if (status != AnilistEntry::Status::PAUSED) {
                return false;
            }
            break;
        }
        case AnimeListTabBar::Tab::Dropped: {
            if (status != AnilistEntry::Status::DROPPED) {
                return false;
            }
            break;
        }
        case AnimeListTabBar::Tab::Planning: {
            if (status != AnilistEntry::Status::PLANNING) {
                return false;
            }
            break;
        }
        case AnimeListTabBar::Tab::All:
            break;
    }

    const AnilistMedia::Title title = index.data(AnimeListModel::UserRoles::MediaTitle).value<AnilistMedia::Title>();
    const bool title_match =  title.romaji.contains(this->filter_text_, Qt::CaseInsensitive) ||
                              title.english.contains(this->filter_text_, Qt::CaseInsensitive) ||
                              title.native.contains(this->filter_text_, Qt::CaseInsensitive);

    const bool synonym_match = std::ranges::any_of(
        index.data(AnimeListModel::UserRoles::MediaSynonyms).toStringList(),
        [this] (const QString &synonym) {
            return synonym.contains(this->filter_text_, Qt::CaseInsensitive);
        }
    );

    return title_match || synonym_match;
}


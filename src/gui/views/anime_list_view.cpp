#include "gui/views/anime_list_view.hpp"

#include "gui/dialogs/set_episode_dialog.hpp"
#include "gui/dialogs//set_score_dialog.hpp"

#include "app/app_resources.hpp"

#include "base/settings/settings_keys.hpp"

#include "utils/settings.hpp"
#include "utils/web.hpp"
#include "utils/dialog.hpp"
#include "utils/anilist.hpp"

#include <QScrollBar>
#include <QMenu>
#include <QClipboard>

namespace {
// Used to initialize the default header view
struct HeaderSettings {
    AnimeListModel::Columns column;
    QHeaderView::ResizeMode resize_mode;
    int padding;
    int resize;
    bool hidden;
};
// Used to initialize the info/edit actions
struct InfoEditAction {
    QString name;
    AnimeInfoEditDialog::Page page;
    QString icon;
};
// Used to initialize the copy actions
enum class CopyType {
    AnilistUrl,
    TitleRomaji,
    TitleNative,
    TitleEnglish
};
struct CopyActions {
    QString name;
    CopyType type;
    QString icon;
};
// Used to initialize the undo/redo actions
enum class UndoRedoType {
    Undo,
    Redo
};
struct UndoRedoAction{
    QString name;
    UndoRedoType type;
    QString icon;
};
// Used to initialize the episode actions
enum class EpisodeActionType {
    IncreaseEpisode,
    DecreaseEpisode,
    SetEpisode
};
struct EpisodeAction {
    QString name;
    EpisodeActionType type;
    QString icon;
};
// Used to initialize the date context menu
enum class DateActionType {
    Clear,
    SetFromMediaStart,
    SetFromMediaEnd,
    SetFromLastUpdated
};
struct DateMenuAction {
    QString name;
    DateActionType type;
    QString icon;
};
// Used to initialize the status context menu
struct StatusMenuAction {
    QString name;
    AnilistEntry::Status status;
    QString icon;
};
} // namespace


AnimeListView::AnimeListView(QWidget *parent) : QTreeView(parent) {
    this->initView();

    this->applySettings();

    this->setupModel();
    this->setupDelegates();
    this->setupHeader();

    connect(this, &QTreeView::doubleClicked, this, &AnimeListView::onDoubleClicked);
    connect(this, &QTreeView::customContextMenuRequested, this, &AnimeListView::onCustomContextMenuRequested);
    connect(App::instance()->settings(), &AppSettings::settingsChanged, this, &AnimeListView::applySettings);
}

AnimeListView::~AnimeListView() {
    if (this->save_load_window_state_) {
        Settings::set(
            Settings::Keys::Window::AnimeList::HeaderState,
            this->anime_list_header_->saveState()
        );
    }
}

void AnimeListView::updateUserPreferences(const AnilistAccount::User &user) {
    this->anime_list_model_->updateUserPreferences(user);
    this->score_format_ = user.score_format;
    this->title_language_ = user.title_language;
}

void AnimeListView::setAnime(const QList<AnilistAnime> &anime_list) {
    this->anime_list_model_->setAnime(anime_list);

    this->last_tooltip_media_id_ = AnilistMedia::InvalidId;

    emit animeListStatusCountChanged(this->anime_list_model_->statusCount());
}

void AnimeListView::updateAnime(const QList<AnilistAnime> &anime_list) {
    this->anime_list_model_->updateAnime(anime_list);

    emit animeListStatusCountChanged(this->anime_list_model_->statusCount());
}

void AnimeListView::addAnime(const QList<AnilistAnime> &anime_list) {
    this->anime_list_model_->addAnime(anime_list);

    emit animeListStatusCountChanged(this->anime_list_model_->statusCount());
}

void AnimeListView::stopEditing() {
    this->progress_delegate_->stopEditing();
    this->score_delegate_->stopEditing();
    this->status_delegate_->stopEditing();
    this->started_delegate_->stopEditing();
    this->completed_delegate_->stopEditing();
}

void AnimeListView::setFilterTab(AnimeListTabBar::Tab tab) {
    this->stopEditing();
    this->anime_list_proxy_->setFilterTab(tab);
}

void AnimeListView::setFilterText(const QString &text) {
    this->anime_list_proxy_->setFilterText(text);
}

void AnimeListView::setPendingFilter(bool filter_pending) {
    this->anime_list_proxy_->setPendingFilter(filter_pending);
}

void AnimeListView::wheelEvent(QWheelEvent *event) {
    if (event->modifiers().testFlag(Qt::ShiftModifier)) {
        QScrollBar *h_scroll = this->horizontalScrollBar();
        const int delta = event->angleDelta().y();
        h_scroll->setValue(
            h_scroll->value() - delta
        );
        event->accept();
        return;
    }
    QTreeView::wheelEvent(event);
}

void AnimeListView::keyPressEvent(QKeyEvent *event) {
    QTreeView::keyPressEvent(event);

    switch (event->key()) {
        case Qt::Key_Minus: {
            const auto selected_anime = this->selectedAnime();
            if (selected_anime.isEmpty()) {
                event->ignore();
            } else {
                emit requestDecreaseAnimeProgress(selected_anime);
                event->accept();
            }
            break;
        }
        case Qt::Key_Equal:
        case Qt::Key_Plus: {
            const auto selected_anime = this->selectedAnime();
            if (selected_anime.isEmpty()) {
                event->ignore();
            } else {
                emit requestIncreaseAnimeProgress(selected_anime);
                event->accept();
            }
            break;
        }
        case Qt::Key_Enter:
        case Qt::Key_Return: {
            const auto selected_anime = this->selectedAnime();
            if (selected_anime.isEmpty()) {
                event->ignore();
            } else {
                if (event->modifiers().testFlag(Qt::ControlModifier)) {
                    emit requestShowAnimeInfoEditDialog(selected_anime.constFirst(), AnimeInfoEditDialog::Page::Edit);
                } else {
                    emit requestShowAnimeInfoEditDialog(selected_anime.constFirst(), AnimeInfoEditDialog::Page::Info);
                }
                event->accept();
            }
            break;
        }
        case Qt::Key_I: {
            if (event->modifiers().testFlag(Qt::ControlModifier)) {
                const auto selected_anime = this->selectedAnime();
                if (!selected_anime.isEmpty()) {
                    emit requestShowAnimeInfoEditDialog(selected_anime.constFirst(), AnimeInfoEditDialog::Page::Info);
                }
                event->accept();
            } else {
                event->ignore();
            }
            break;
        }
        case Qt::Key_E: {
            if (event->modifiers().testFlag(Qt::ControlModifier)) {
                const auto selected_anime = this->selectedAnime();
                if (!selected_anime.isEmpty()) {
                    emit requestShowAnimeInfoEditDialog(selected_anime.constFirst(), AnimeInfoEditDialog::Page::Edit);
                }
                event->accept();
            } else {
                event->ignore();
            }
            break;
        }
        default:
            // this should propagate the key event back to a parent
            // widget (main window) where it will be processed
            event->ignore();
    }
}

bool AnimeListView::viewportEvent(QEvent *event) {
    switch (event->type()) {
        case QEvent::ToolTip: {
            auto *tooltip_event = static_cast<QHelpEvent*>(event);

            const QModelIndex index = this->indexAt(tooltip_event->pos());
            if (!index.isValid()) {
                this->last_tooltip_media_id_ = AnilistMedia::InvalidId;
                this->anime_tooltip_->hide();
                return true;
            }

            const int index_media_id = index.data(AnimeListModel::UserRoles::MediaId).toInt();
            if (this->last_tooltip_media_id_ != index_media_id) {
                this->last_tooltip_media_id_ = index_media_id;
                this->anime_tooltip_->updateAnimeInfo(
                    index.data(AnimeListModel::UserRoles::ToolTipCoverUrl).toString(),
                    index.data(AnimeListModel::UserRoles::ToolTipTitle).toString(),
                    index.data(AnimeListModel::UserRoles::ToolTipFormat).toString(),
                    index.data(AnimeListModel::UserRoles::ToolTipEpisodes).toString(),
                    index.data(AnimeListModel::UserRoles::ToolTipNextAiring).toString(),
                    index.data(AnimeListModel::UserRoles::ToolTipStatus).toString(),
                    index.data(AnimeListModel::UserRoles::ToolTipSeason).toString(),
                    index.data(AnimeListModel::UserRoles::ToolTipGenres).toString(),
                    index.data(AnimeListModel::UserRoles::ToolTipEntryScore).toString()
                );
            }

            this->anime_tooltip_->showAtPosition(tooltip_event->globalPos());

            return true;
        }
        case QEvent::MouseMove: {
            auto *mouse_event = static_cast<QMouseEvent*>(event);
            this->anime_tooltip_->updatePosition(mouse_event->globalPosition().toPoint());
            return QTreeView::viewportEvent(event);
        }
        default: {
            this->anime_tooltip_->hide();
            return QTreeView::viewportEvent(event);
        }
    }
}

void AnimeListView::initView() {
    this->anime_list_model_ = new AnimeListModel(this);
    this->anime_list_proxy_ = new AnimeListProxy(this);
    this->anime_list_header_ = new AnimeListHeader(this);

    this->pending_delegate_ = new AnimeListPendingDelegate(this);
    this->progress_delegate_ = new AnimeListProgressDelegate(this);
    this->adult_delegate_ = new AnimeListAdultDelegate(this);
    this->private_delegate_ = new AnimeListPrivateDelegate(this);
    this->score_delegate_ = new AnimeListScoreDelegate(this);
    this->status_delegate_ = new AnimeListStatusDelegate(this);
    this->started_delegate_ = new AnimeListStartedDateDelegate(this);
    this->completed_delegate_ = new AnimeListCompletedDateDelegate(this);

    this->anime_tooltip_ = new AnimeTooltip(this);

    this->setHeader(this->anime_list_header_);
    this->setContextMenuPolicy(Qt::CustomContextMenu);

    this->setSortingEnabled(true);
    this->anime_list_header_->setSortIndicatorShown(false);

    this->viewport()->setMouseTracking(true);
}

void AnimeListView::setupModel() {
    this->anime_list_proxy_->setSourceModel(this->anime_list_model_);
    this->setModel(this->anime_list_proxy_);

    this->sortByColumn(
        static_cast<int>(AnimeListModel::Columns::Title),
        Qt::AscendingOrder
    );

    this->anime_list_proxy_->setFilterTab(AnimeListTabBar::Tab::Watching);
}

void AnimeListView::setupDelegates() {
    this->setItemDelegateForColumn(
        static_cast<int>(AnimeListModel::Columns::PendingIcon),
        this->pending_delegate_
    );
    this->setItemDelegateForColumn(
        static_cast<int>(AnimeListModel::Columns::Progress),
        this->progress_delegate_
    );
    this->setItemDelegateForColumn(
        static_cast<int>(AnimeListModel::Columns::IsAdult),
        this->adult_delegate_
    );
    this->setItemDelegateForColumn(
        static_cast<int>(AnimeListModel::Columns::IsPrivate),
        this->private_delegate_
    );
    this->setItemDelegateForColumn(
        static_cast<int>(AnimeListModel::Columns::EntryScore),
        this->score_delegate_
    );
    this->setItemDelegateForColumn(
        static_cast<int>(AnimeListModel::Columns::EntryStatus),
        this->status_delegate_
    );
    this->setItemDelegateForColumn(
        static_cast<int>(AnimeListModel::Columns::StartedAt),
        this->started_delegate_
    );
    this->setItemDelegateForColumn(
        static_cast<int>(AnimeListModel::Columns::CompletedAt),
        this->completed_delegate_
    );

    connect(this->progress_delegate_, &AnimeListProgressDelegate::requestDecreaseAnimeProgress, this, [this] (const AnilistAnime &anime) {
        this->showStatusBarMessage(QStringLiteral("Decrease progress"));
        emit requestDecreaseAnimeProgress({anime});
    });
    connect(this->progress_delegate_, &AnimeListProgressDelegate::requestIncreaseAnimeProgress, this, [this] (const AnilistAnime &anime) {
        this->showStatusBarMessage(QStringLiteral("Increase progress"));
        emit requestIncreaseAnimeProgress({anime});
    });
    connect(this->score_delegate_, &AnimeListScoreDelegate::requestSetAnimeScore, this, [this] (const AnilistAnime &anime, int score) {
        this->showStatusBarMessage(
            QStringLiteral("Set score: %1").arg(score)
        );
        emit requestSetAnimeScore({anime}, score);
    });
    connect(
        this->status_delegate_, &AnimeListStatusDelegate::requestSetAnimeStatus,
        this, [this] (const AnilistAnime &anime, AnilistEntry::Status status) {
            emit requestSetAnimeStatus({anime}, status);
            this->showStatusBarMessage(
                QStringLiteral("Set status: %1").arg(
                    AnilistUtils::entryStatusToPrettyString(status)
                )
            );
        }
    );
    connect(
        this->started_delegate_, &AnimeListStartedDateDelegate::requestSetAnimeStartedDate,
        this, [this] (const AnilistAnime &anime, const QDate &date) {
            emit requestSetAnimeStartedDate({anime}, date);
            this->showStatusBarMessage(
                QStringLiteral("Set started at date: %1").arg(AnilistUtils::dateToPrettyString(date))
            );
        }
    );
    connect(
        this->completed_delegate_, &AnimeListCompletedDateDelegate::requestSetAnimeCompletedDate,
        this, [this] (const AnilistAnime &anime, const QDate &date) {
            emit requestSetAnimeCompletedDate({anime}, date);
            this->showStatusBarMessage(
                QStringLiteral("Set completed at date: %1").arg(AnilistUtils::dateToPrettyString(date))
            );
        }
    );
}

void AnimeListView::setupHeader() {
    static const QList<HeaderSettings> header_settings{
        // column, resize mode, padding, resize, hidden
        { AnimeListModel::Columns::PendingIcon,  QHeaderView::Fixed,       0,  15,  false },
        { AnimeListModel::Columns::Title,        QHeaderView::Interactive, 15, 350, false },
        { AnimeListModel::Columns::Progress,     QHeaderView::Interactive, 15, 115, false },
        { AnimeListModel::Columns::EntryScore,   QHeaderView::Interactive, 15, 40,  false },
        { AnimeListModel::Columns::MediaScore,   QHeaderView::Interactive, 15, 50,  true  },
        { AnimeListModel::Columns::Format,       QHeaderView::Interactive, 15, 75,  false },
        { AnimeListModel::Columns::Season,       QHeaderView::Interactive, 15, 90,  false },
        { AnimeListModel::Columns::EntryStatus,  QHeaderView::Interactive, 15, 75,  false },
        { AnimeListModel::Columns::MediaStatus,  QHeaderView::Interactive, 15, 90,  false },
        { AnimeListModel::Columns::NextAiring,   QHeaderView::Interactive, 15, 150, true  },
        { AnimeListModel::Columns::LastUpdated,  QHeaderView::Interactive, 15, 90,  false },
        { AnimeListModel::Columns::StartedAt,    QHeaderView::Interactive, 15, 90,  true  },
        { AnimeListModel::Columns::CompletedAt,  QHeaderView::Interactive, 15, 90,  true  },
        { AnimeListModel::Columns::IsAdult,      QHeaderView::Interactive, 15, 50,  true  },
        { AnimeListModel::Columns::IsPrivate,    QHeaderView::Interactive, 15, 50,  true  },
        { AnimeListModel::Columns::RewatchCount, QHeaderView::Interactive, 15, 80,  true  }
    };

    for (const auto &setting : header_settings) {
        this->anime_list_header_->setSectionResizeMode(static_cast<int>(setting.column), setting.resize_mode);
        this->anime_list_header_->setSectionPadding(static_cast<int>(setting.column), setting.padding);
        this->anime_list_header_->resizeSection(static_cast<int>(setting.column), setting.resize);
        this->anime_list_header_->setSectionHidden(static_cast<int>(setting.column), setting.hidden);
    }

    // Save the above state as default;
    this->anime_list_header_->saveCurrentState();

    // load the saved header state if option is set
    if (this->save_load_window_state_) {
        const QByteArray saved_header_state = Settings::get(
            Settings::Keys::Window::AnimeList::HeaderState,
            QByteArray()
        );

        if (!saved_header_state.isEmpty()) {
            this->anime_list_header_->restoreState(saved_header_state);
        }
    }
}

QList<AnilistAnime> AnimeListView::selectedAnime() {
    QList<AnilistAnime> selected_anime;

    const QModelIndexList selected_rows = this->selectionModel()->selectedRows();
    for (const auto &row : selected_rows) {
        selected_anime.append(
            row.data(AnimeListModel::UserRoles::Anime).value<AnilistAnime>()
        );
    }

    return selected_anime;
}

void AnimeListView::showStatusBarMessage(const QString &message) {
    // Default 3s message timeout
    emit requestShowStatusBarMessage(message, 3000);
}

void AnimeListView::addInfoEditActions(QMenu &menu, const AnilistAnime &selected_anime) {
    static const QList<InfoEditAction> anime_info_edit_actions{
        { QStringLiteral("Information"), AnimeInfoEditDialog::Page::Info, AppResources::Icons::Info },
        { QStringLiteral("Edit"),        AnimeInfoEditDialog::Page::Edit, AppResources::Icons::Edit },
    };

    for (const auto &action : anime_info_edit_actions) {
        QAction *menu_action = menu.addAction(
            QIcon(action.icon),
            action.name
        );
        connect(menu_action, &QAction::triggered, this, [this, selected_anime, page = action.page] {
            emit requestShowAnimeInfoEditDialog(selected_anime, page);
            QString page_name;
            switch (page) {
                case AnimeInfoEditDialog::Page::Info: {
                    page_name = QStringLiteral("info");
                    break;
                }
                case AnimeInfoEditDialog::Page::Edit: {
                    page_name = QStringLiteral("edit");
                    break;
                }
                default:
                    break;
            }
            this->showStatusBarMessage(
                QStringLiteral("Open %1 page").arg(page_name)
            );
        });
    }
}

void AnimeListView::addStateHistoryActions(QMenu &menu, const AnilistAnime &selected_anime) {
    QMenu *history_menu = menu.addMenu(
        QIcon(AppResources::Icons::History),
        QStringLiteral("History")
    );

    const auto &state_history = selected_anime.entry.stateHistory();
    if (state_history.size() == 1) {
        history_menu->setEnabled(false);
        return;
    }

    const int current_state_index = selected_anime.entry.currentStateIndex();

    for (int i = 0; i < state_history.size(); i++) {
        QAction *menu_action = history_menu->addAction(
            QIcon(AppResources::Icons::History),
            QStringLiteral("%1: %2").arg(i).arg(state_history.at(i).name)
        );

        if (i == current_state_index) {
            menu_action->setEnabled(false);
        }

        connect(menu_action, &QAction::triggered, this, [this, selected_anime, i] {
            emit requestRestoreAnimeState(selected_anime, i);
            this->showStatusBarMessage(QStringLiteral("Set state history"));
        });
    }
}

void AnimeListView::addCopyActions(QMenu &menu, const AnilistAnime &selected_anime) {
    static const QList<CopyActions> copy_actions{
        { QStringLiteral("AniList URL"),   CopyType::AnilistUrl,   AppResources::Icons::Copy },
        { QStringLiteral("Romaji title"),  CopyType::TitleRomaji,  AppResources::Icons::Copy },
        { QStringLiteral("Native title"),  CopyType::TitleNative,  AppResources::Icons::Copy },
        { QStringLiteral("English title"), CopyType::TitleEnglish, AppResources::Icons::Copy },
    };

    auto *copy_menu = menu.addMenu(
        QIcon(AppResources::Icons::Copy),
        QStringLiteral("Copy")
    );
    for (const auto &action : copy_actions) {
        QAction *menu_action = copy_menu->addAction(
            QIcon(action.icon),
            action.name
        );

        if (action.type == CopyType::AnilistUrl) {
            copy_menu->addSeparator();
        }

        connect(menu_action, &QAction::triggered, this, [this, selected_anime, type = action.type] {
            switch (type) {
                case CopyType::AnilistUrl: {
                    QApplication::clipboard()->setText(selected_anime.media.site_url);
                    this->showStatusBarMessage(
                        QStringLiteral("Copy: %1").arg(selected_anime.media.site_url)
                    );
                    break;
                }
                case CopyType::TitleRomaji: {
                    QApplication::clipboard()->setText(selected_anime.media.title.romaji);
                    this->showStatusBarMessage(
                        QStringLiteral("Copy: %1").arg(selected_anime.media.title.romaji)
                    );
                    break;
                }
                case CopyType::TitleNative: {
                    QApplication::clipboard()->setText(selected_anime.media.title.native);
                    this->showStatusBarMessage(
                        QStringLiteral("Copy: %1").arg(selected_anime.media.title.native)
                    );
                    break;
                }
                case CopyType::TitleEnglish: {
                    QApplication::clipboard()->setText(selected_anime.media.title.english);
                    this->showStatusBarMessage(
                        QStringLiteral("Copy: %1").arg(selected_anime.media.title.english)
                    );
                    break;
                }
                default:
                    break;
            }
        });
    }
}

void AnimeListView::addLinkActions(QMenu &menu, const QList<AnilistAnime> &selected_anime) {
    QAction *open_url_action = menu.addAction(
        QIcon(AppResources::Icons::ExternalLink),
        QStringLiteral("Goto AniList page")
    );

    connect(open_url_action, &QAction::triggered, this, [this, selected_anime] {
        for (const auto &anime : selected_anime) {
            if (!WebUtils::openUrl(anime.media.site_url)) {
                DialogUtils::warning(
                    QStringLiteral("Goto AniList page"),
                    QStringLiteral("Failed to open: %1").arg(anime.media.site_url),
                    this
                );
            }
            this->showStatusBarMessage(
                QStringLiteral("Goto: %1").arg(anime.media.site_url)
            );
        }
    });
}

void AnimeListView::addUndoRedoActions(QMenu &menu, const QList<AnilistAnime> &selected_anime) {
    static const QList<UndoRedoAction> undo_redo_actions{
        { QStringLiteral("Undo"), UndoRedoType::Undo, AppResources::Icons::Undo },
        { QStringLiteral("Redo"), UndoRedoType::Redo, AppResources::Icons::Redo },
    };

    for (const auto &action : undo_redo_actions) {
        QAction *menu_action = menu.addAction(
            QIcon(action.icon),
            action.name
        );
        if (action.type == UndoRedoType::Undo &&
            selected_anime.size() == 1 &&
            !selected_anime.constFirst().entry.canUndoState()) {
            menu_action->setEnabled(false);
        }
        if (action.type == UndoRedoType::Redo &&
            selected_anime.size() == 1 &&
            !selected_anime.constFirst().entry.canRedoState()) {
            menu_action->setEnabled(false);
        }

        connect(menu_action, &QAction::triggered, this, [this, selected_anime, type = action.type] {
            switch (type) {
                case UndoRedoType::Undo: {
                    emit requestUndoAnimeState(selected_anime);
                    this->showStatusBarMessage(QStringLiteral("Undo history state"));
                    break;
                }
                case UndoRedoType::Redo: {
                    emit requestRedoAnimeState(selected_anime);
                    this->showStatusBarMessage(QStringLiteral("Redo history state"));
                    break;
                }
                default:
                    break;
            }
        });
    }
}

void AnimeListView::addDeleteActions(QMenu &menu, const QList<AnilistAnime> &selected_anime) {
    QAction *remove = menu.addAction(
        QIcon(AppResources::Icons::Trash),
        QStringLiteral("Mark for removal")
    );
    connect(remove, &QAction::triggered, this, [this, selected_anime] {
        emit requestMarkAnimeForRemoval(selected_anime);
        this->showStatusBarMessage(QStringLiteral("Mark for removal"));
    });
}

void AnimeListView::addEpisodeActions(QMenu &menu, const QList<AnilistAnime> &selected_anime) {
    static const QList<EpisodeAction> episode_actions{
        { QStringLiteral("Increase episode"), EpisodeActionType::IncreaseEpisode, AppResources::Icons::Plus },
        { QStringLiteral("Decrease episode"), EpisodeActionType::DecreaseEpisode, AppResources::Icons::Minus },
        { QStringLiteral("Set episode"),      EpisodeActionType::SetEpisode,      AppResources::Icons::Numbers }
    };

    for (const auto &action : episode_actions) {
        QAction *menu_action = menu.addAction(
            QIcon(action.icon),
            action.name
        );
        if (action.type == EpisodeActionType::SetEpisode) {
            connect(menu_action, &QAction::triggered, this, [this, selected_anime] {
                auto *episode_dialog = new SetEpisodeDialog(selected_anime, this->title_language_, this);
                connect(episode_dialog, &SetEpisodeDialog::episodeAccepted, this, [this, selected_anime] (int episode) {
                    emit requestSetAnimeProgress(selected_anime, episode);
                    this->showStatusBarMessage(
                        QStringLiteral("Set progress: %1").arg(episode)
                    );
                });
                episode_dialog->open();
                this->showStatusBarMessage(QStringLiteral("Open set progress dialog"));
            });
        } else {
            connect(menu_action, &QAction::triggered, this, [this, selected_anime, type = action.type] {
                switch (type) {
                    case EpisodeActionType::IncreaseEpisode: {
                        emit requestIncreaseAnimeProgress(selected_anime);
                        this->showStatusBarMessage(QStringLiteral("Increase progress"));
                        break;
                    }
                    case EpisodeActionType::DecreaseEpisode: {
                        emit requestDecreaseAnimeProgress(selected_anime);
                        this->showStatusBarMessage(QStringLiteral("Decrease progress"));
                        break;
                    }
                    default:
                        break;
                }
            });
        }
    }
}

void AnimeListView::addDateActions(QMenu &menu, const QList<AnilistAnime> &selected_anime) {
    QMenu *started_menu = menu.addMenu(
        QIcon(AppResources::Icons::Calendar),
        QStringLiteral("Set started date")
    );

    static const QList<DateMenuAction> date_started_actions{
        { QStringLiteral("Clear"),                 DateActionType::Clear,             AppResources::Icons::Calendar },
        { QStringLiteral("Set to started airing"), DateActionType::SetFromMediaStart, AppResources::Icons::Calendar }
    };

    for (const auto &action : date_started_actions) {
        QAction *menu_action = started_menu->addAction(
            QIcon(action.icon),
            action.name
        );
        connect(menu_action, &QAction::triggered, this, [this, selected_anime, type = action.type] {
            switch (type) {
                case DateActionType::Clear: {
                    emit requestClearAnimeStartedDate(selected_anime);
                    this->showStatusBarMessage(QStringLiteral("Clear started at date"));
                    break;
                }
                case DateActionType::SetFromMediaStart: {
                    emit requestSetAnimeStartedDateFromMediaStartDate(selected_anime);
                    this->showStatusBarMessage(QStringLiteral("Set started at date to anime start date"));
                    break;
                }
                default:
                    break;
            }
        });
    }


    QMenu *completed_menu = menu.addMenu(
        QIcon(AppResources::Icons::Calendar),
        QStringLiteral("Set completed date")
    );

    static const QList<DateMenuAction> date_completed_actions{
        { QStringLiteral("Clear"),                   DateActionType::Clear,              AppResources::Icons::Calendar },
        { QStringLiteral("Set to last updated"),     DateActionType::SetFromLastUpdated, AppResources::Icons::Calendar },
        { QStringLiteral("Set to completed airing"), DateActionType::SetFromMediaEnd,    AppResources::Icons::Calendar }
    };

    for (const auto &action : date_completed_actions) {
        QAction *menu_action = completed_menu->addAction(
            QIcon(action.icon),
            action.name
        );
        connect(menu_action, &QAction::triggered, this, [this, selected_anime, type = action.type] {
            switch (type) {
                case DateActionType::Clear: {
                    emit requestClearAnimeCompletedDate(selected_anime);
                    this->showStatusBarMessage(QStringLiteral("Clear completed at date"));
                    break;
                }
                case DateActionType::SetFromLastUpdated: {
                    emit requestSetAnimeCompletedDateFromLastUpdated(selected_anime);
                    this->showStatusBarMessage(QStringLiteral("Set completed at date to anime last updated date"));
                    break;
                }
                case DateActionType::SetFromMediaEnd: {
                    emit requestSetAnimeCompletedDateFromMediaEndDate(selected_anime);
                    this->showStatusBarMessage(QStringLiteral("Set completed at date to anime end date"));
                    break;
                }
                default:
                    break;
            }
        });
    }
}

void AnimeListView::addScoreActions(QMenu &menu, const QList<AnilistAnime> &selected_anime) {
    QAction *score = menu.addAction(
        QIcon(AppResources::Icons::Numbers),
        QStringLiteral("Set score")
    );
    connect(score, &QAction::triggered, this, [this, selected_anime] {
        auto *score_dialog = new SetScoreDialog(selected_anime, this->title_language_, this->score_format_, this);
        connect(score_dialog, &SetScoreDialog::scoreAccepted, this, [this, selected_anime] (int score) {
            emit requestSetAnimeScore(selected_anime, score);
            this->showStatusBarMessage(
                QStringLiteral("Set score: %1").arg(score)
            );
        });
        score_dialog->open();
        this->showStatusBarMessage(QStringLiteral("Open set score dialog"));
    });
}

void AnimeListView::addStatusActions(QMenu &menu, const QList<AnilistAnime> &selected_anime) {
    QMenu *status_menu = menu.addMenu(
        QIcon(AppResources::Icons::Edit),
        QStringLiteral("Set status")
    );

    static const QList<StatusMenuAction> status_actions{
        { QStringLiteral("Watching"),   AnilistEntry::Status::CURRENT,   AppResources::Icons::CirclePlay },
        { QStringLiteral("Planning"),   AnilistEntry::Status::PLANNING,  AppResources::Icons::CircleClock },
        { QStringLiteral("Completed"),  AnilistEntry::Status::COMPLETED, AppResources::Icons::CircleCheck },
        { QStringLiteral("Dropped"),    AnilistEntry::Status::DROPPED,   AppResources::Icons::CircleX },
        { QStringLiteral("Paused"),     AnilistEntry::Status::PAUSED,    AppResources::Icons::CirclePause },
        { QStringLiteral("Rewatching"), AnilistEntry::Status::REPEATING, AppResources::Icons::CircleReplay },
    };

    for (const auto &action : status_actions) {
        QAction *menu_action = status_menu->addAction(
            QIcon(action.icon),
            action.name
        );

        connect(menu_action, &QAction::triggered, this, [this, selected_anime, status = action.status] {
            emit requestSetAnimeStatus(selected_anime, status);
            this->showStatusBarMessage(
                QStringLiteral("Set status: %1").arg(
                    AnilistUtils::entryStatusToPrettyString(status)
                )
            );
        });
    }
}

void AnimeListView::onDoubleClicked(const QModelIndex &index) {
    if (!index.isValid()) {
        return;
    }

    switch (static_cast<AnimeListModel::Columns>(index.column())) {
        case AnimeListModel::Columns::PendingIcon:
        case AnimeListModel::Columns::Title: {
            emit requestShowAnimeInfoEditDialog(
                index.data(AnimeListModel::UserRoles::Anime).value<AnilistAnime>(),
                AnimeInfoEditDialog::Page::Info
            );
            this->showStatusBarMessage(QStringLiteral("Open info page"));
            break;
        }
        default:
            break;
    }
}

void AnimeListView::onCustomContextMenuRequested(const QPoint &pos) {
    const QModelIndex index = this->indexAt(pos);

    if (!index.isValid()) {
        return;
    }

    if (!this->selectionModel()->isSelected(index)) {
        this->selectionModel()->select(
            index,
            QItemSelectionModel::Select | QItemSelectionModel::Rows
        );
    }

    QList<AnilistAnime> selected_anime = this->selectedAnime();

    QMenu menu(this);

    if (selected_anime.size() == 1) {
        this->addInfoEditActions(menu, selected_anime.constFirst());
        menu.addSeparator();

        this->addStateHistoryActions(menu, selected_anime.constFirst());
        menu.addSeparator();

        this->addCopyActions(menu, selected_anime.constFirst());
        menu.addSeparator();
    }

    this->addLinkActions(menu, selected_anime);
    menu.addSeparator();
    this->addUndoRedoActions(menu, selected_anime);
    menu.addSeparator();
    this->addDeleteActions(menu, selected_anime);
    menu.addSeparator();
    this->addEpisodeActions(menu, selected_anime);
    menu.addSeparator();
    this->addDateActions(menu, selected_anime);
    menu.addSeparator();
    this->addScoreActions(menu, selected_anime);
    menu.addSeparator();
    this->addStatusActions(menu, selected_anime);

    menu.exec(this->viewport()->mapToGlobal(pos));
}

void AnimeListView::applySettings() {
    this->save_load_window_state_ = Settings::get(
        Settings::Keys::Ui::SaveLoadWindowState,
        Settings::Defaults::Ui::SaveLoadWindowState
    );
}


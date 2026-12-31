#include "gui/pages/recognition_now_playing_page.hpp"

#include "base/settings/settings_keys.hpp"

#include "utils/anilist.hpp"
#include "utils/links.hpp"
#include "utils/cache.hpp"
#include "utils/log.hpp"
#include "utils/settings.hpp"
#include "utils/notif.hpp"

#include <QPointer>


RecognitionNowPlayingPage::RecognitionNowPlayingPage(QWidget *parent) :
    QWidget(parent),
    ui_(new Ui::RecognitionNowPlayingWidget) {

    this->initPage();
    this->setupPage();

    this->applySettings();
    connect(App::instance()->settings(), &AppSettings::settingsChanged, this, &RecognitionNowPlayingPage::applySettings);
}

RecognitionNowPlayingPage::~RecognitionNowPlayingPage() {
    delete this->ui_;
}

void RecognitionNowPlayingPage::updateUserPreferences(const AnilistAccount::User &user) {
    this->title_language_ = user.title_language;

    if (this->anime_recognized_) {
        this->updateNowPlayingInfo();
    }
}

void RecognitionNowPlayingPage::handleAnimeLoadAddUpdateFinished(const QList<AnilistAnime> &anime_list) {
    if (!this->anime_recognized_) {
        return;
    }

    for (const auto &anime : anime_list) {
        if (anime.media.id != this->anime_.media.id) {
            continue;
        }

        this->anime_ = anime;

        this->updateNowPlayingInfo();
    }
}

void RecognitionNowPlayingPage::setAnimeRecognized(bool anime_recognized) {
    this->anime_recognized_ = anime_recognized;
}

void RecognitionNowPlayingPage::setNowPlayingAnime(const RecognizedAnime &recognized_anime, const QString &title) {
    this->playing_title_ = AnilistUtils::animeTitleToPrettyString(recognized_anime.anime.media.title, this->title_language_);
    this->recognized_title_ = title;
    this->playing_episode_ = recognized_anime.episode;
    this->release_group_ = recognized_anime.release_group;

    const bool is_same_media_id = this->anime_.media.id == recognized_anime.anime.media.id;
    const bool is_same_progress = this->anime_.entry.state().progress == recognized_anime.anime.entry.state().progress;
    if (!(is_same_media_id && is_same_progress)) {
        this->anime_ = recognized_anime.anime;
    }

    this->updateCoverImage();
    this->updateNowPlayingInfo();
}

void RecognitionNowPlayingPage::startPopupTimer() {
    if (this->is_popup_enabled_) {
        this->popup_timer_->start();

        if (this->is_popup_timer_enabled_) {
            this->display_timer_->start();
        }
    }
}

void RecognitionNowPlayingPage::stopPopupTimer() {
    this->popup_timer_->stop();
    this->display_timer_->stop();
}

void RecognitionNowPlayingPage::initPage() {
    this->ui_->setupUi(this);

    this->popup_timer_ = new QTimer(this);
    this->popup_timer_->setSingleShot(true);

    this->display_timer_ = new QTimer(this);
    this->display_timer_->setInterval(std::chrono::seconds(1));
    this->display_timer_->setSingleShot(false);
}

void RecognitionNowPlayingPage::setupPage() {
    connect(this->ui_->pushButtonManualSearch, &QPushButton::clicked, this, [this] {
        emit requestShowSearchPage(
            this->recognized_title_,
            this->playing_episode_
        );
    });

    connect(this->ui_->pushButtonEdit, &QPushButton::clicked, this, [this] {
        emit requestShowAnimeInfoEditDialog(this->anime_, AnimeInfoEditDialog::Page::Edit);
    });

    connect(this->popup_timer_, &QTimer::timeout, this, &RecognitionNowPlayingPage::onPopupTimerTimeout);

    connect(this->display_timer_, &QTimer::timeout, this, [this] {
        emit requestShowStatusBarMessage(
            QStringLiteral("Time until popup: %1s").arg(
                std::chrono::ceil<std::chrono::seconds>(
                    this->popup_timer_->remainingTimeAsDuration()
                ).count()
            ),
            1000
        );
    });
}

void RecognitionNowPlayingPage::clearLayout(QLayout *layout) {
    if (!layout) {
        return;
    }

    QLayoutItem *item;
    while ((item = layout->takeAt(0)) != nullptr) {
        if (QLayout *item_layout = item->layout()) {
            this->clearLayout(item_layout);
        } else if (QWidget *item_widget = item->widget()) {
            delete item_widget;
        }

        delete item;
    }
}

void RecognitionNowPlayingPage::updateExternalLinks() {
    this->clearLayout(this->ui_->verticalLayoutExternalLinksInfo);
    this->clearLayout(this->ui_->verticalLayoutExternalLinksSocial);
    this->clearLayout(this->ui_->verticalLayoutExternalLinksStreaming);

    for (const auto &external_link : std::as_const(this->anime_.media.external_links)) {
        if (external_link.type == AnilistMedia::ExternalLinkType::INVALID) {
            continue;
        }

        auto *h_layout = new QHBoxLayout();

        QPointer<QLabel> site_icon = new QLabel();
        site_icon->setFixedSize(
            RecognitionNowPlayingPage::ExternalLinkIconSize,
            RecognitionNowPlayingPage::ExternalLinkIconSize
        );

        if (external_link.icon.isEmpty() || external_link.icon.isNull()) {
            Log::info(
                CONTEXT_CLASS,
                QStringLiteral("External link has no icon for %1").arg(external_link.url)
            );
        }

        auto *request = Cache::requestPixmap(external_link.icon);
        connect(request, &ImageRequest::finished, this, [site_icon] (const QPixmap &pixmap) {
            if (!site_icon) {
                return;
            }

            site_icon->setPixmap(
                pixmap.scaled(
                    site_icon->size(),
                    Qt::KeepAspectRatio,
                    Qt::SmoothTransformation
                )
            );
        });
        connect(request, &ImageRequest::failed, this, [this, site_icon] {
            if (!site_icon) {
                return;
            }

            site_icon->setPixmap(
                this->no_external_link_icon_.scaled(
                    site_icon->size(),
                    Qt::KeepAspectRatio,
                    Qt::SmoothTransformation
                )
            );
        });

        QPointer<QLabel> site_name = new QLabel();
        site_name->setDisabled(external_link.is_disabled);
        site_name->setOpenExternalLinks(!external_link.is_disabled);
        site_name->setWordWrap(true);

        switch (external_link.language) {
            case AnilistMedia::ExternalLinkLanguage::Other: {
                site_name->setText(
                    LinksUtils::createTextLink(external_link.url, external_link.site)
                );
                break;
            }
            case AnilistMedia::ExternalLinkLanguage::Japanese: {
                site_name->setText(
                    QStringLiteral("%1 <small>(JP)</small>").arg(
                        LinksUtils::createTextLink(external_link.url, external_link.site)
                    )
                );
                break;
            }
            case AnilistMedia::ExternalLinkLanguage::English: {
                site_name->setText(
                    QStringLiteral("%1 <small>(EN)</small>").arg(
                        LinksUtils::createTextLink(external_link.url, external_link.site)
                    )
                );
                break;
            }
            default:
                break;
        }

        h_layout->addWidget(site_icon);
        h_layout->addWidget(site_name);

        switch (external_link.type) {
            case AnilistMedia::ExternalLinkType::INFO: {
                this->ui_->verticalLayoutExternalLinksInfo->addLayout(h_layout);
                break;
            }
            case AnilistMedia::ExternalLinkType::STREAMING: {
                this->ui_->verticalLayoutExternalLinksStreaming->addLayout(h_layout);
                break;
            }
            case AnilistMedia::ExternalLinkType::SOCIAL: {
                this->ui_->verticalLayoutExternalLinksSocial->addLayout(h_layout);
                break;
            }
            default:
                break;
        }
    }
}

void RecognitionNowPlayingPage::updateCoverImage() {
    auto *request = Cache::requestPixmap(this->anime_.media.cover_url);
    connect(request, &ImageRequest::finished, this, [this] (const QPixmap &pixmap) {
        this->ui_->labelCoverImage->setPixmap(
            pixmap.scaled(
                this->ui_->labelCoverImage->maximumSize(),
                Qt::KeepAspectRatio,
                Qt::SmoothTransformation
            )
        );

        if (this->is_notification_enabled_) {
            Notif::normal(
                QStringLiteral("Now playing"),
                QStringLiteral(
                    "<big><b>%1</b></big>\n"
                    "<small>Episode %2 by <i>%3</i></small>"
                ).arg(this->playing_title_)
                 .arg(this->playing_episode_)
                 .arg(this->release_group_),
                pixmap
            );
        }
    });
    connect(request, &ImageRequest::failed, this, [this] {
        Log::warning(
            CONTEXT_CLASS,
            QStringLiteral("Cache request failed, using default image")
        );

        this->ui_->labelCoverImage->setPixmap(
            this->no_image_.scaled(
                this->ui_->labelCoverImage->maximumSize(),
                Qt::KeepAspectRatio,
                Qt::SmoothTransformation
            )
        );

        if (this->is_notification_enabled_) {
            Notif::normal(
                QStringLiteral("Now playing"),
                QStringLiteral(
                    "<big><b>%1</b></big>\n"
                    "<small>Episode %2 by <i>%3</i></small>"
                ).arg(this->playing_title_)
                 .arg(this->playing_episode_)
                 .arg(this->release_group_),
                this->no_image_
            );
        }
    });
}

void RecognitionNowPlayingPage::updateNowPlayingInfo() {
    const auto &media = this->anime_.media;
    const auto &entry = this->anime_.entry;


    this->ui_->labelProgressTitle->setVisible(true);
    this->ui_->labelProgress->setVisible(true);
    if (media.episodes <= 0) {
        this->ui_->labelProgress->setText(
            QStringLiteral("%1/?").arg(entry.state().progress)
        );
    } else {
        this->ui_->labelProgress->setText(
            QStringLiteral("%1/%2").arg(entry.state().progress).arg(media.episodes)
        );
    }

    // Now playing episode
    this->ui_->labelNowPlaying->setText(
        QStringLiteral("Episode %1 by %2").arg(this->playing_episode_)
                                          .arg(this->release_group_)
    );

    // External links
    this->updateExternalLinks();

    // Top title
    this->ui_->labelTitleHeader->setText(
        LinksUtils::createTextLink(media.site_url, this->playing_title_)
    );

    // Titles
    this->ui_->labelTitleRomaji->setText(media.title.romaji);
    this->ui_->labelTitleEnglish->setText(media.title.english);
    this->ui_->labelTitleNative->setText(media.title.native);

    this->ui_->labelFormat->setText(
        AnilistUtils::mediaFormatToPrettyString(media.format)
    );
    this->ui_->labelEpisodes->setText(
        AnilistUtils::mediaEpisodesToPrettyString(media.episodes)
    );
    this->ui_->labelAiringNext->setText(
        AnilistUtils::mediaNextAiringEpisodeToPrettyString(media.next_airing_episode)
    );
    this->ui_->labelStatus->setText(
        AnilistUtils::mediaStatusToPrettyString(media.status)
    );
    this->ui_->labelSeason->setText(
        AnilistUtils::mediaSeasonToPrettyString(media.season, media.season_year)
    );
    this->ui_->labelGenres->setText(media.genres.join(QStringLiteral(", ")));

    QStringList studios_text;
    for (const auto &studio : media.studios) {
        studios_text.append(
            LinksUtils::createTextLink(studio.site_url, studio.name)
        );
    }
    this->ui_->labelStudios->setText(studios_text.join(QStringLiteral(", ")));

    QStringList producers_text;
    for (const auto &producer : media.producers) {
        producers_text.append(
            LinksUtils::createTextLink(producer.site_url, producer.name)
        );
    }
    this->ui_->labelProducers->setText(producers_text.join(QStringLiteral(", ")));

    this->ui_->labelStarted->setText(AnilistUtils::dateToPrettyString(media.start_date));
    this->ui_->labelEnded->setText(AnilistUtils::dateToPrettyString(media.end_date));
    this->ui_->labelOrigin->setText(media.country_of_origin);
    this->ui_->labelRating->setText(AnilistUtils::mediaScoreToPrettyString(media.weighted_score));
    // Synopsis
    this->ui_->textEditSynopsis->setHtml(media.description);
}

void RecognitionNowPlayingPage::openPopupDialog(const QString &header_text,
                                                const QString &body_text,
                                                NowPlayingPopupDialog::PopupType popup_type) {
    // create a new dialog if it doesnt exist and
    // connect to its accepted signal once
    if (!this->popup_dialog_) {
        this->popup_dialog_ = new NowPlayingPopupDialog(
            header_text,
            body_text,
            this->anime_.media.cover_url,
            popup_type,
            this
        );

        connect(this->popup_dialog_, &NowPlayingPopupDialog::popupAccepted, this, &RecognitionNowPlayingPage::onPopupAccepted);

        this->popup_dialog_->open();
        return;
    }

    // set text and display existing one
    this->popup_dialog_->setHeaderText(header_text);
    this->popup_dialog_->setBodyText(body_text);
    this->popup_dialog_->setCoverUrl(this->anime_.media.cover_url);
    this->popup_dialog_->setPopupType(popup_type);
    this->popup_dialog_->open();
}

void RecognitionNowPlayingPage::onPopupTimerTimeout() {
    this->display_timer_->stop();


    const bool is_last_episode = this->anime_.media.episodes > 0 &&
                                 this->playing_episode_ >= this->anime_.media.episodes;
    const bool is_same_progress = this->anime_.media.episodes > 0 &&
                                  this->playing_episode_ == this->anime_.entry.state().progress;
    // update anime
    // ask to set it as completed if current episode >= total episodes
    // and anime has a known number of episodes media.episodes > 0
    // don't show the popup if current episode == entry progress
    if (is_last_episode && !is_same_progress) {
        if (this->is_popup_auto_accept_enabled_) {
            this->onPopupAccepted(NowPlayingPopupDialog::PopupType::Complete);
        } else {
            this->openPopupDialog(
                this->playing_title_,
                QStringLiteral("Set as completed"),
                NowPlayingPopupDialog::PopupType::Complete
            );
        }
    } else if (this->playing_episode_ > this->anime_.entry.state().progress) {
        // ask to set progress to currently playing episode
        if (this->is_popup_auto_accept_enabled_) {
            this->onPopupAccepted(NowPlayingPopupDialog::PopupType::Update);
        } else {
            this->openPopupDialog(
                this->playing_title_,
                QStringLiteral("Set as watching and update progress: %1").arg(this->playing_episode_),
                NowPlayingPopupDialog::PopupType::Update
            );
        }
    }
}

void RecognitionNowPlayingPage::onPopupAccepted(NowPlayingPopupDialog::PopupType popup_type) {
    switch (popup_type) {
        case NowPlayingPopupDialog::PopupType::Update: {
            emit requestSetNowPlayingAnimeProgress(this->anime_, this->playing_episode_);
            emit requestShowStatusBarMessage(
                QStringLiteral("Set playing anime as watching and update progress: %1").arg(this->playing_episode_),
                3000
            );
            break;
        }
        case NowPlayingPopupDialog::PopupType::Complete: {
            if (this->anime_.media.episodes <= 0) {
                return;
            }

            emit requestSetNowPlayingAnimeProgress(this->anime_, this->anime_.media.episodes);
            emit requestShowStatusBarMessage(
                QStringLiteral("Set playing anime as completed"),
                3000
            );
            break;
        }
    }
}

void RecognitionNowPlayingPage::applySettings() {
    this->is_popup_enabled_ = Settings::get(
        Settings::Keys::Recognition::EnableRecognitionPopup,
        Settings::Defaults::Recognition::EnableRecognitionPopup
    );
    this->is_notification_enabled_ = Settings::get(
        Settings::Keys::Recognition::RecognitionSuccessNotification,
        Settings::Defaults::Recognition::RecognitionSuccessNotification
    );
    this->is_popup_timer_enabled_ = Settings::get(
        Settings::Keys::Recognition::EnablePopupTimer,
        Settings::Defaults::Recognition::EnablePopupTimer
    );
    this->is_popup_auto_accept_enabled_ = Settings::get(
        Settings::Keys::Recognition::EnableAutomaticPopupAccept,
        Settings::Defaults::Recognition::EnableAutomaticPopupAccept
    );

    if (!this->is_popup_enabled_) {
        this->popup_timer_->stop();
        this->display_timer_->stop();
    } else if (!this->is_popup_timer_enabled_) {
        this->display_timer_->stop();
    }

    this->popup_timer_->setInterval(
        std::chrono::seconds(
            Settings::get(
                Settings::Keys::Recognition::RecognitionPopupDelay,
                Settings::Defaults::Recognition::RecognitionPopupDelay
            )
        )
    );
}


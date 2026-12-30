#include "gui/pages/recognition_select_anime_page.hpp"

#include "gui/widgets/label.hpp"

#include "base/settings/settings_keys.hpp"

#include "utils/anilist.hpp"
#include "utils/settings.hpp"
#include "utils/notif.hpp"


RecognitionSelectAnimePage::RecognitionSelectAnimePage(QWidget *parent) :
    QWidget(parent),
    ui_(new Ui::RecognitionSelectAnimeWidget) {

    this->initPage();
    this->setupPage();

    this->applySettings();
    connect(App::instance()->settings(), &AppSettings::settingsChanged, this, &RecognitionSelectAnimePage::applySettings);
}

RecognitionSelectAnimePage::~RecognitionSelectAnimePage() {
    delete this->ui_;
}

void RecognitionSelectAnimePage::updateUserPreferences(const AnilistAccount::User &user) {
    this->title_language_ = user.title_language;
    this->updateSelection();
}

void RecognitionSelectAnimePage::setAnimeSelection(const QList<AnilistAnime> &recognized_anime) {
    this->recognized_anime_ = recognized_anime;
    this->updateSelection();
}

void RecognitionSelectAnimePage::setPlayingAnime(const QString &title, int episode, const QString &release_group) {
    this->playing_title_ = title;

    this->ui_->lineEditSearchText->clear();
    this->ui_->lineEditSearchText->setPlaceholderText(title);

    this->ui_->labelPlaying->setText(
        QStringLiteral("%1 [Episode %2 by %3]").arg(title)
                                               .arg(episode)
                                               .arg(release_group)
    );

    if (this->is_notification_enabled_) {
        Notif::normal(
            QStringLiteral("Select playing anime"),
            this->playing_title_
        );
    }
}

void RecognitionSelectAnimePage::clearSelection() {
    QLayoutItem *item;

    while ((item = this->ui_->verticalLayoutAnimeList->takeAt(0)) != nullptr) {
        delete item->widget();
        delete item;
    }
}

void RecognitionSelectAnimePage::updateSelection() {
    this->clearSelection();

    for (int i = 0; i < this->recognized_anime_.size(); i++) {
        const auto &recognized = this->recognized_anime_.at(i);
        Label *label = new Label(
            // hack to make the label look like a hyperlink
            QStringLiteral("• <a href=%1>%2</a>").arg(
                recognized.media.site_url,
                AnilistUtils::animeTitleToPrettyString(recognized.media.title, this->title_language_)
            )
        );

        label->setOpenExternalLinks(false);

        connect(label, &Label::clicked, this, [this, i] {
            emit recognizedAnimeSelected(
                this->recognized_anime_.at(i)
            );
        });

        this->ui_->verticalLayoutAnimeList->addWidget(label);
    }
}

void RecognitionSelectAnimePage::initPage() {
    this->ui_->setupUi(this);
    this->ui_->verticalLayoutAnimeList->setAlignment(Qt::AlignTop);
}

void RecognitionSelectAnimePage::setupPage() {
    connect(this->ui_->lineEditSearchText, &QLineEdit::returnPressed, this, &RecognitionSelectAnimePage::searchAnime);
    connect(this->ui_->pushButtonSearch, &QPushButton::clicked, this, &RecognitionSelectAnimePage::searchAnime);
}

void RecognitionSelectAnimePage::searchAnime() {
    const QString search_text = this->ui_->lineEditSearchText->text();

    if (search_text.isEmpty()) {
        emit requestQuietAnimeSearch(this->playing_title_);
        return;
    }

    emit requestQuietAnimeSearch(search_text);
    this->ui_->lineEditSearchText->clear();
}

void RecognitionSelectAnimePage::applySettings() {
    this->is_notification_enabled_ = Settings::get(
        Settings::Keys::Recognition::RecognitionFailNotification,
        Settings::Defaults::Recognition::RecognitionFailNotification
    );
}


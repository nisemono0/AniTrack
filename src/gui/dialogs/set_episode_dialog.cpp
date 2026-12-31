#include "gui/dialogs/set_episode_dialog.hpp"

#include "app/app_resources.hpp"

#include "utils/anilist.hpp"

#include <QPushButton>


SetEpisodeDialog::SetEpisodeDialog(
    const QList<AnilistAnime> &anime_list,
    AnilistAccount::TitleLanguage title_language,
    QWidget *parent
) : QDialog(parent),
    ui_(new Ui::SetEpisodeDialog) {

    this->initDialog();
    this->setupDialog();

    this->populateDialog(anime_list, title_language);
}

SetEpisodeDialog::~SetEpisodeDialog() {
    delete this->ui_;
}

void SetEpisodeDialog::initDialog() {
    this->ui_->setupUi(this);
    this->setAttribute(Qt::WA_DeleteOnClose);

    this->ui_->buttonBox->button(QDialogButtonBox::Ok)->setIcon(
        QIcon(AppResources::Icons::Check)
    );

    this->ui_->buttonBox->button(QDialogButtonBox::Cancel)->setIcon(
        QIcon(AppResources::Icons::X)
    );
}

void SetEpisodeDialog::setupDialog() {
    connect(this, &QDialog::accepted, this, [this] {
        emit episodeAccepted(this->ui_->spinBoxEpisodeNumber->value());
    });
}

void SetEpisodeDialog::populateDialog(const QList<AnilistAnime> &anime_list, AnilistAccount::TitleLanguage title_language) {
    if (anime_list.size() == 1) {
        const int entry_progress = anime_list.constFirst().entry.state().progress;
        const int episodes_number = anime_list.constFirst().media.episodes;
        if (episodes_number > 0) {
            this->ui_->spinBoxEpisodeNumber->setMaximum(episodes_number);
            this->ui_->spinBoxEpisodeNumber->setValue(entry_progress);
        } else {
            this->ui_->spinBoxEpisodeNumber->setMaximum(INT_MAX);
        }
    }

    for (const auto &anime : anime_list) {
        this->ui_->plainTextEditAnime->appendPlainText(
            QStringLiteral("• %1").arg(
                AnilistUtils::animeTitleToPrettyString(anime.media.title, title_language)
            )
        );
    }
    this->ui_->plainTextEditAnime->moveCursor(QTextCursor::Start);
}


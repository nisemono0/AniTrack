#include "gui/dialogs/set_score_dialog.hpp"

#include "app/app_resources.hpp"

#include "utils/anilist.hpp"

#include <QPushButton>


SetScoreDialog::SetScoreDialog(
    const QList<AnilistAnime> &anime_list,
    AnilistAccount::TitleLanguage title_language,
    AnilistAccount::ScoreFormat score_format,
    QWidget *parent
) : QDialog(parent),
    ui_(new Ui::SetScoreDialog) {

    this->initDialog();
    this->setupDialog();

    connect(this->ui_->spinBoxScore, &QSpinBox::valueChanged, this, [this, score_format] (int value) {
        this->ui_->labelPrettyScore->setText(
            AnilistUtils::entryScoreToPrettyString(value, score_format)
        );
    });

    this->populateDialog(anime_list, title_language);
}

SetScoreDialog::~SetScoreDialog() {
    delete this->ui_;
}

void SetScoreDialog::initDialog() {
    this->ui_->setupUi(this);
    this->setAttribute(Qt::WA_DeleteOnClose);

    this->ui_->buttonBox->button(QDialogButtonBox::Ok)->setIcon(
        QIcon(AppResources::Icons::Check)
    );

    this->ui_->buttonBox->button(QDialogButtonBox::Cancel)->setIcon(
        QIcon(AppResources::Icons::X)
    );
}

void SetScoreDialog::setupDialog() {
    connect(this, &QDialog::accepted, this, [this] {
        emit scoreAccepted(this->ui_->spinBoxScore->value());
    });
}

void SetScoreDialog::populateDialog(const QList<AnilistAnime> &anime_list, AnilistAccount::TitleLanguage title_language) {
    if (anime_list.size() == 1) {
        this->ui_->spinBoxScore->setValue(anime_list.constFirst().entry.state().score);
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


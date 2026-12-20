#include "gui/dialogs/about_dialog.hpp"

#include <QPushButton>
#include <QClipboard>


AboutDialog::AboutDialog(QWidget *parent) :
    QDialog(parent),
    ui_(new Ui::AboutDialog) {

    this->ui_->setupUi(this);

    for (auto &button : this->ui_->buttonBox->buttons()) {
        button->setFocusPolicy(Qt::NoFocus);
    }

    this->setupDialog();

    connect(this->ui_->pushButtonCopyToClipboard, &QPushButton::clicked, this, [this] {
        auto *clipboard = QApplication::clipboard();
        const QString info = QStringLiteral(
            "%1\n"
            "Qt: %2\n"
            "tabler-icons: %3\n"
            "anitomy: %4\n"
            "anime-relations: %5\n"
            "utf8proc: %6"
        ).arg(
            this->ui_->labelAppNameVersion->text(),
            this->ui_->labelQt->text(),
            this->ui_->labelTablerIcons->text(),
            this->ui_->labelAnitomy->text(),
            this->ui_->labelAnimeRelations->text(),
            this->ui_->labelUtf8proc->text()
        );

        clipboard->setText(info);
    });
}

AboutDialog::~AboutDialog() {
    delete this->ui_;
}

void AboutDialog::showOrFocus() {
    if (this->isVisible()) {
        this->raise();
        this->activateWindow();
        return;
    }
    this->show();
}

void AboutDialog::setupDialog() {
    this->ui_->labelAppNameVersion->setText(
        QStringLiteral("%1 v%2").arg(
            QApplication::applicationName(),
            QApplication::applicationVersion()
        )
    );

    this->ui_->labelQt->setText(qVersion());
    this->ui_->labelTablerIcons->setText(TABLER_ICONS_VERSION);
    this->ui_->labelAnitomy->setText(ANITOMY_VERSION);
    this->ui_->labelAnimeRelations->setText(ANIME_RELATIONS_VERSION);
    this->ui_->labelUtf8proc->setText(UTF8PROC_VERSION);

}


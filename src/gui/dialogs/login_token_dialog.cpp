#include "gui/dialogs/login_token_dialog.hpp"

#include "app/app_resources.hpp"

#include <QPushButton>


LoginTokenDialog::LoginTokenDialog(QWidget *parent) :
    QDialog(parent),
    ui_(new Ui::LoginTokenDialog) {

    this->initDialog();
    this->setupDialog();
}

LoginTokenDialog::~LoginTokenDialog() {
    delete this->ui_;
}

void LoginTokenDialog::openOrFocus() {
    if (this->isVisible()) {
        this->raise();
        this->activateWindow();
        return;
    }

    this->open();
}

void LoginTokenDialog::initDialog() {
    this->ui_->setupUi(this);

    this->ui_->buttonBox->button(QDialogButtonBox::Ok)->setIcon(
        QIcon(AppResources::Icons::Check)
    );

    this->ui_->buttonBox->button(QDialogButtonBox::Cancel)->setIcon(
        QIcon(AppResources::Icons::X)
    );
}

void LoginTokenDialog::setupDialog() {
    connect(this, &QDialog::accepted, this, [this] {
        const QString auth_token = this->ui_->lineEditAccessToken->text();
        emit authTokenAccepted(auth_token);
        this->ui_->lineEditAccessToken->clear();
    });

    connect(this, &QDialog::rejected, this, [this] {
        this->ui_->lineEditAccessToken->clear();
    });
}


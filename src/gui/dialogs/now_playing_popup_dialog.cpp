#include "gui/dialogs/now_playing_popup_dialog.hpp"

#include "app/app_resources.hpp"

#include "utils/log.hpp"
#include "utils/cache.hpp"

#include <QPushButton>


NowPlayingPopupDialog::NowPlayingPopupDialog(
    const QString &header_text,
    const QString &body_text,
    const QString &cover_url,
    PopupType popup_type,
    QWidget *parent
) : QDialog(parent),
    ui_(new Ui::NowPlayingPopupDialog) {

    this->initDialog();
    this->setupDialog();

    this->setHeaderText(header_text);
    this->setBodyText(body_text);
    this->setCoverUrl(cover_url);
    this->setPopupType(popup_type);
}

NowPlayingPopupDialog::~NowPlayingPopupDialog() {
    delete this->ui_;
}

void NowPlayingPopupDialog::setHeaderText(const QString &header_text) {
    this->ui_->labelPlaying->setText(header_text);
}

void NowPlayingPopupDialog::setBodyText(const QString &body_text) {
    this->ui_->labelMessage->setText(body_text);
}

void NowPlayingPopupDialog::setCoverUrl(const QString &cover_url) {
    this->ui_->labelCoverImage->clear();

    auto *image_request = Cache::requestPixmap(cover_url);
    connect(image_request, &ImageRequest::finished, this, [this] (const QPixmap &pixmap) {
        this->cover_pixmap_ = pixmap;
        this->updateCoverImage();
    });
    connect(image_request, &ImageRequest::failed, this, [this] {
        Log::warning(
            CONTEXT_CLASS,
            QStringLiteral("Cache request failed, using default image")
        );

        this->cover_pixmap_ = QPixmap(AppResources::Images::NoImage);
        this->updateCoverImage();
    });
}

void NowPlayingPopupDialog::setPopupType(PopupType popup_type) {
    this->popup_type_ = popup_type;
}

void NowPlayingPopupDialog::resizeEvent(QResizeEvent *event) {
    QDialog::resizeEvent(event);
    this->updateCoverImage();
}

void NowPlayingPopupDialog::initDialog() {
    this->ui_->setupUi(this);

    this->setAttribute(Qt::WA_DeleteOnClose);

    this->ui_->buttonBox->button(QDialogButtonBox::Yes)->setIcon(
        QIcon(AppResources::Icons::Check)
    );

    this->ui_->buttonBox->button(QDialogButtonBox::No)->setIcon(
        QIcon(AppResources::Icons::X)
    );
}

void NowPlayingPopupDialog::setupDialog() {
    connect(this, &QDialog::rejected, this, &NowPlayingPopupDialog::popupRejected);
    connect(this, &QDialog::accepted, this, [this] {
        emit popupAccepted(this->popup_type_);
    });
}

void NowPlayingPopupDialog::updateCoverImage() {
    if (this->cover_pixmap_.isNull()) {
        return;
    }

    this->ui_->labelCoverImage->setPixmap(
        this->cover_pixmap_.scaled(
            this->cover_pixmap_.width(),
            this->ui_->verticalLayoutCoverImage->contentsRect().height(),
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation
        )
    );
}


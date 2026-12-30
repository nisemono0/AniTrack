#include "gui/pages/recognition_no_match_page.hpp"

#include "base/settings/settings_keys.hpp"

#include "utils/settings.hpp"
#include "utils/notif.hpp"


RecognitionNoMatchPage::RecognitionNoMatchPage(QWidget *parent) :
    QWidget(parent),
    ui_(new Ui::RecognitionNoMatchWidget) {

    this->initPage();

    this->applySettings();
    connect(App::instance()->settings(), &AppSettings::settingsChanged, this, &RecognitionNoMatchPage::applySettings);
}

RecognitionNoMatchPage::~RecognitionNoMatchPage() {
    delete this->ui_;
}

void RecognitionNoMatchPage::setDisplayedMessage(const QString &message) {
    this->ui_->labelNoMatchMessage->setText(message);

    if (this->is_notification_enabled_) {
        Notif::critical(
            QStringLiteral("No matches found"),
            message
        );
    }
}

void RecognitionNoMatchPage::initPage() {
    this->ui_->setupUi(this);
}

void RecognitionNoMatchPage::applySettings() {
    this->is_notification_enabled_ = Settings::get(
        Settings::Keys::Recognition::RecognitionFailNotification,
        Settings::Defaults::Recognition::RecognitionFailNotification
    );
}


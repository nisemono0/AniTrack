#include "gui/dialogs/settings_dialog.hpp"

#include "base/settings/settings_keys.hpp"

#include "utils/settings.hpp"

#include <QPushButton>


SettingsDialog::SettingsDialog(QWidget *parent) :
    QDialog(parent),
    ui_(new Ui::SettingsDialog) {

    this->initDialog();
    this->setupDialog();
    this->updateDialog();

    connect(this, &QDialog::accepted, this, &SettingsDialog::onDialogAccepted);

    auto *restore_button = this->ui_->buttonBox->button(QDialogButtonBox::RestoreDefaults);
    connect(restore_button, &QPushButton::clicked, this, &SettingsDialog::onResetClicked);
}

SettingsDialog::~SettingsDialog() {
    delete this->ui_;
}

void SettingsDialog::showOrFocus() {
    if (this->isVisible()) {
        this->raise();
        this->activateWindow();
        return;
    }

    this->updateDialog();
    this->show();
}

void SettingsDialog::initDialog() {
    this->ui_->setupUi(this);
}

void SettingsDialog::setupDialog() {
    connect(this->ui_->checkBoxEnableRecognition, &QCheckBox::checkStateChanged, this, [this] (Qt::CheckState state) {
        const bool recognition_enabled = state == Qt::Checked;
        const bool recognition_popup_enabled = this->ui_->checkBoxEnableRecognitionPopup->checkState() == Qt::Checked;

        this->ui_->checkBoxEnableRecognitionPopup->setEnabled(recognition_enabled);
        this->ui_->spinBoxMaxMatches->setEnabled(recognition_enabled);
        this->ui_->doubleSpinBoxMatchScore->setEnabled(recognition_enabled);

        this->ui_->spinBoxPopupTimerDelay->setEnabled(recognition_enabled && recognition_popup_enabled);

        this->ui_->checkBoxRecognitionSuccessGotoNowPlaying->setEnabled(recognition_enabled);
        this->ui_->checkBoxRecognitionSuccessMessage->setEnabled(recognition_enabled);
        this->ui_->checkBoxRecognitionSuccessNotification->setEnabled(recognition_enabled);

        this->ui_->checkBoxRecognitionFailGotoNowPlaying->setEnabled(recognition_enabled);
        this->ui_->checkBoxRecognitionFailMessage->setEnabled(recognition_enabled);
        this->ui_->checkBoxRecognitionFailNotification->setEnabled(recognition_enabled);

        this->ui_->checkBoxDisplayPopupTimeLeft->setEnabled(recognition_enabled && recognition_popup_enabled);
        this->ui_->checkBoxAutomaticPopupAccept->setEnabled(recognition_enabled && recognition_popup_enabled);
    });

    connect(this->ui_->checkBoxEnableRecognitionPopup, &QCheckBox::checkStateChanged, this, [this] (Qt::CheckState state) {
        const bool recognition_enabled = this->ui_->checkBoxEnableRecognition->checkState() == Qt::Checked;
        const bool recognition_popup_enabled = (state == Qt::Checked) && recognition_enabled;

        this->ui_->spinBoxPopupTimerDelay->setEnabled(recognition_popup_enabled);
        this->ui_->checkBoxDisplayPopupTimeLeft->setEnabled(recognition_popup_enabled);
        this->ui_->checkBoxAutomaticPopupAccept->setEnabled(recognition_popup_enabled);
    });
}

void SettingsDialog::updateDialog() {
    this->updateSyncSettings();
    this->updateRecognitionSettings();
    this->updateUiSettings();
}

void SettingsDialog::updateSyncSettings() {
    this->ui_->checkBoxUpdateUserInfo->setChecked(
        Settings::get(
            Settings::Keys::Sync::UpdateUserInfoOnStart,
            Settings::Defaults::Sync::UpdateUserInfoOnStart
        )
    );
    this->ui_->checkBoxUpdateAnimeInfo->setChecked(
        Settings::get(
            Settings::Keys::Sync::UpdateAnimeInfoOnStart,
            Settings::Defaults::Sync::UpdateAnimeInfoOnStart
        )
    );
    this->ui_->checkBoxSyncAnime->setChecked(
        Settings::get(
            Settings::Keys::Sync::SyncAnimeOnStart,
            Settings::Defaults::Sync::SyncAnimeOnStart
        )
    );
}

void SettingsDialog::updateRecognitionSettings() {
    this->ui_->checkBoxEnableRecognition->setChecked(
        Settings::get(
            Settings::Keys::Recognition::EnableAnimeRecognition,
            Settings::Defaults::Recognition::EnableAnimeRecognition
        )
    );
    this->ui_->checkBoxEnableRecognitionPopup->setChecked(
        Settings::get(
            Settings::Keys::Recognition::EnableRecognitionPopup,
            Settings::Defaults::Recognition::EnableRecognitionPopup
        )
    );
    this->ui_->spinBoxMaxMatches->setValue(
        Settings::get(
            Settings::Keys::Recognition::MaxCacheMatches,
            Settings::Defaults::Recognition::MaxCacheMatches
        )
    );
    this->ui_->doubleSpinBoxMatchScore->setValue(
        Settings::get(
            Settings::Keys::Recognition::MinMatchScore,
            Settings::Defaults::Recognition::MinMatchScore
        )
    );
    this->ui_->spinBoxPopupTimerDelay->setValue(
        Settings::get(
            Settings::Keys::Recognition::RecognitionPopupDelay,
            Settings::Defaults::Recognition::RecognitionPopupDelay
        )
    );
    this->ui_->checkBoxRecognitionSuccessGotoNowPlaying->setChecked(
        Settings::get(
            Settings::Keys::Recognition::RecognitionSuccessGotoNowPlaying,
            Settings::Defaults::Recognition::RecognitionSuccessGotoNowPlaying
        )
    );
    this->ui_->checkBoxRecognitionSuccessMessage->setChecked(
        Settings::get(
            Settings::Keys::Recognition::RecognitionSuccessMessage,
            Settings::Defaults::Recognition::RecognitionSuccessMessage
        )
    );
    this->ui_->checkBoxRecognitionSuccessNotification->setChecked(
        Settings::get(
            Settings::Keys::Recognition::RecognitionSuccessNotification,
            Settings::Defaults::Recognition::RecognitionSuccessNotification
        )
    );
    this->ui_->checkBoxRecognitionFailGotoNowPlaying->setChecked(
        Settings::get(
            Settings::Keys::Recognition::RecognitionFailGotoNowPlaying,
            Settings::Defaults::Recognition::RecognitionFailGotoNowPlaying
        )
    );
    this->ui_->checkBoxRecognitionFailMessage->setChecked(
        Settings::get(
            Settings::Keys::Recognition::RecognitionFailMessage,
            Settings::Defaults::Recognition::RecognitionFailMessage
        )
    );
    this->ui_->checkBoxRecognitionFailNotification->setChecked(
        Settings::get(
            Settings::Keys::Recognition::RecognitionFailNotification,
            Settings::Defaults::Recognition::RecognitionFailNotification
        )
    );
    this->ui_->checkBoxDisplayPopupTimeLeft->setChecked(
        Settings::get(
            Settings::Keys::Recognition::EnablePopupTimer,
            Settings::Defaults::Recognition::EnablePopupTimer
        )
    );
    this->ui_->checkBoxAutomaticPopupAccept->setChecked(
        Settings::get(
            Settings::Keys::Recognition::EnableAutomaticPopupAccept,
            Settings::Defaults::Recognition::EnableAutomaticPopupAccept
        )
    );
}

void SettingsDialog::updateUiSettings() {
    this->ui_->checkBoxStartMinimized->setChecked(
        Settings::get(
            Settings::Keys::Ui::StartMinimized,
            Settings::Defaults::Ui::StartMinimized
        )
    );
    this->ui_->checkBoxSaveWindowState->setChecked(
        Settings::get(
            Settings::Keys::Ui::SaveLoadWindowState,
            Settings::Defaults::Ui::SaveLoadWindowState
        )
    );
    this->ui_->checkBoxSaveAnimeHeaderState->setChecked(
        Settings::get(
            Settings::Keys::Ui::SaveLoadAnimeHeaderState,
            Settings::Defaults::Ui::SaveLoadAnimeHeaderState
        )
    );
    this->ui_->checkBoxSaveSearchHeaderState->setChecked(
        Settings::get(
            Settings::Keys::Ui::SaveLoadSearchHeaderState,
            Settings::Defaults::Ui::SaveLoadSearchHeaderState
        )
    );
}

void SettingsDialog::onDialogAccepted() {
    // Save sync settings
    Settings::set(
        Settings::Keys::Sync::UpdateUserInfoOnStart,
        this->ui_->checkBoxUpdateUserInfo->isChecked()
    );
    Settings::set(
        Settings::Keys::Sync::UpdateAnimeInfoOnStart,
        this->ui_->checkBoxUpdateAnimeInfo->isChecked()
    );
    Settings::set(
        Settings::Keys::Sync::SyncAnimeOnStart,
        this->ui_->checkBoxSyncAnime->isChecked()
    );

    // Save recognition settings
    Settings::set(
        Settings::Keys::Recognition::EnableAnimeRecognition,
        this->ui_->checkBoxEnableRecognition->isChecked()
    );
    Settings::set(
        Settings::Keys::Recognition::EnableRecognitionPopup,
        this->ui_->checkBoxEnableRecognitionPopup->isChecked()
    );
    Settings::set(
        Settings::Keys::Recognition::MaxCacheMatches,
        this->ui_->spinBoxMaxMatches->value()
    );
    Settings::set(
        Settings::Keys::Recognition::MinMatchScore,
        this->ui_->doubleSpinBoxMatchScore->value()
    );
    Settings::set(
        Settings::Keys::Recognition::RecognitionPopupDelay,
        this->ui_->spinBoxPopupTimerDelay->value()
    );
    Settings::set(
        Settings::Keys::Recognition::RecognitionSuccessGotoNowPlaying,
        this->ui_->checkBoxRecognitionSuccessGotoNowPlaying->isChecked()
    );
    Settings::set(
        Settings::Keys::Recognition::RecognitionSuccessMessage,
        this->ui_->checkBoxRecognitionSuccessMessage->isChecked()
    );
    Settings::set(
        Settings::Keys::Recognition::RecognitionSuccessNotification,
        this->ui_->checkBoxRecognitionSuccessNotification->isChecked()
    );
    Settings::set(
        Settings::Keys::Recognition::RecognitionFailGotoNowPlaying,
        this->ui_->checkBoxRecognitionFailGotoNowPlaying->isChecked()
    );
    Settings::set(
        Settings::Keys::Recognition::RecognitionFailMessage,
        this->ui_->checkBoxRecognitionFailMessage->isChecked()
    );
    Settings::set(
        Settings::Keys::Recognition::RecognitionFailNotification,
        this->ui_->checkBoxRecognitionFailNotification->isChecked()
    );
    Settings::set(
        Settings::Keys::Recognition::EnablePopupTimer,
        this->ui_->checkBoxDisplayPopupTimeLeft->isChecked()
    );
    Settings::set(
        Settings::Keys::Recognition::EnableAutomaticPopupAccept,
        this->ui_->checkBoxAutomaticPopupAccept->isChecked()
    );

    // Ui settings
    Settings::set(
        Settings::Keys::Ui::StartMinimized,
        this->ui_->checkBoxStartMinimized->isChecked()
    );
    Settings::set(
        Settings::Keys::Ui::SaveLoadWindowState,
        this->ui_->checkBoxSaveWindowState->isChecked()
    );
    Settings::set(
        Settings::Keys::Ui::SaveLoadAnimeHeaderState,
        this->ui_->checkBoxSaveAnimeHeaderState->isChecked()
    );
    Settings::set(
        Settings::Keys::Ui::SaveLoadSearchHeaderState,
        this->ui_->checkBoxSaveSearchHeaderState->isChecked()
    );

    // Sync new settings to disk and signal the changes
    Settings::syncToDisk();
    Settings::signalChanges();
}

void SettingsDialog::onResetClicked() {
    // Reset sync settings
    this->ui_->checkBoxUpdateUserInfo->setChecked(false);
    this->ui_->checkBoxUpdateAnimeInfo->setChecked(false);
    this->ui_->checkBoxSyncAnime->setChecked(false);

    // Reset recognition settings
    this->ui_->checkBoxEnableRecognition->setChecked(true);
    this->ui_->checkBoxEnableRecognitionPopup->setChecked(true);
    this->ui_->spinBoxMaxMatches->setValue(10);
    this->ui_->doubleSpinBoxMatchScore->setValue(0.6);
    this->ui_->spinBoxPopupTimerDelay->setValue(120);
    this->ui_->checkBoxRecognitionSuccessGotoNowPlaying->setChecked(true);
    this->ui_->checkBoxRecognitionSuccessMessage->setChecked(false);
    this->ui_->checkBoxRecognitionSuccessNotification->setChecked(true);
    this->ui_->checkBoxRecognitionFailGotoNowPlaying->setChecked(true);
    this->ui_->checkBoxRecognitionFailMessage->setChecked(true);
    this->ui_->checkBoxRecognitionFailNotification->setChecked(false);
    this->ui_->checkBoxDisplayPopupTimeLeft->setChecked(true);
    this->ui_->checkBoxAutomaticPopupAccept->setChecked(false);

    // Reset ui settings
    this->ui_->checkBoxStartMinimized->setChecked(false);
    this->ui_->checkBoxSaveWindowState->setChecked(false);
    this->ui_->checkBoxSaveAnimeHeaderState->setChecked(false);
    this->ui_->checkBoxSaveSearchHeaderState->setChecked(false);
}


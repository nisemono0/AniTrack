#include "gui/dialogs/settings_dialog.hpp"

#include "app/app_resources.hpp"

#include "base/settings/settings_keys.hpp"

#include "utils/settings.hpp"

#include <QPushButton>
#include <QStringList>


SettingsDialog::SettingsDialog(QWidget *parent) :
    QDialog(parent),
    ui_(new Ui::SettingsDialog) {

    this->initDialog();
    this->setupDialog();
    this->updateDialog();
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

    this->ui_->buttonBox->button(QDialogButtonBox::RestoreDefaults)->setIcon(
        QIcon(AppResources::Icons::Restore)
    );

    this->ui_->buttonBox->button(QDialogButtonBox::Save)->setIcon(
        QIcon(AppResources::Icons::Save)
    );

    this->ui_->buttonBox->button(QDialogButtonBox::Close)->setIcon(
        QIcon(AppResources::Icons::X)
    );
}

void SettingsDialog::setupDialog() {
    connect(this, &QDialog::accepted, this, &SettingsDialog::onDialogAccepted);

    auto *restore_button = this->ui_->buttonBox->button(QDialogButtonBox::RestoreDefaults);
    connect(restore_button, &QPushButton::clicked, this, &SettingsDialog::onResetClicked);

    connect(this->ui_->checkBoxEnableRecognition, &QCheckBox::checkStateChanged, this, [this] (Qt::CheckState state) {
        const bool recognition_enabled = state == Qt::Checked;
        const bool recognition_popup_enabled = this->ui_->checkBoxEnableRecognitionPopup->checkState() == Qt::Checked;

        this->ui_->checkBoxEnableRecognitionPopup->setEnabled(recognition_enabled);

        this->ui_->lineEditMPRISServiceName->setEnabled(recognition_enabled);
        this->ui_->pushButtonAddMPRISService->setEnabled(recognition_enabled);

        this->ui_->comboBoxAllowedMPRISService->setEnabled(recognition_enabled);
        this->ui_->pushButtonRemoveMPRISService->setEnabled(recognition_enabled);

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

    connect(this->ui_->pushButtonAddMPRISService, &QPushButton::clicked, this, [this] {
        const QString mpris_service = this->ui_->lineEditMPRISServiceName->text();
        const bool item_exists = this->ui_->comboBoxAllowedMPRISService->findText(mpris_service) != -1;

        if (!mpris_service.isEmpty() && !item_exists) {
            this->ui_->comboBoxAllowedMPRISService->addItem(mpris_service);
        }
    });

    connect(this->ui_->pushButtonRemoveMPRISService, &QPushButton::clicked, this, [this] {
        const int item_index = this->ui_->comboBoxAllowedMPRISService->currentIndex();

        if (item_index >= 0) {
            this->ui_->comboBoxAllowedMPRISService->removeItem(item_index);
        }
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
    this->ui_->lineEditMPRISServiceName->clear();

    this->ui_->comboBoxAllowedMPRISService->clear();
    const QStringList allowed_services = Settings::get(
        Settings::Keys::Recognition::AllowedMPRISServices,
        Settings::Defaults::Recognition::AllowedMPRISServices
    );
    for (const auto &service : allowed_services) {
        this->ui_->comboBoxAllowedMPRISService->addItem(service);
    }
    this->ui_->comboBoxAllowedMPRISService->setCurrentIndex(-1);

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
    QStringList allowed_services;
    for (int i = 0; i < this->ui_->comboBoxAllowedMPRISService->count(); i++) {
        allowed_services.append(
            this->ui_->comboBoxAllowedMPRISService->itemText(i)
        );
    }
    Settings::set(
        Settings::Keys::Recognition::AllowedMPRISServices,
        allowed_services
    );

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
    this->ui_->checkBoxUpdateUserInfo->setChecked(Settings::Defaults::Sync::UpdateUserInfoOnStart);
    this->ui_->checkBoxUpdateAnimeInfo->setChecked(Settings::Defaults::Sync::UpdateAnimeInfoOnStart);
    this->ui_->checkBoxSyncAnime->setChecked(Settings::Defaults::Sync::SyncAnimeOnStart);

    // Reset recognition settings
    this->ui_->lineEditMPRISServiceName->clear();

    this->ui_->comboBoxAllowedMPRISService->clear();
    for (const auto &service : Settings::Defaults::Recognition::AllowedMPRISServices) {
        this->ui_->comboBoxAllowedMPRISService->addItem(service);
    }
    this->ui_->comboBoxAllowedMPRISService->setCurrentIndex(-1);

    this->ui_->checkBoxEnableRecognition->setChecked(Settings::Defaults::Recognition::EnableAnimeRecognition);
    this->ui_->checkBoxEnableRecognitionPopup->setChecked(Settings::Defaults::Recognition::EnableRecognitionPopup);
    this->ui_->spinBoxMaxMatches->setValue(Settings::Defaults::Recognition::MaxCacheMatches);
    this->ui_->doubleSpinBoxMatchScore->setValue(Settings::Defaults::Recognition::MinMatchScore);
    this->ui_->spinBoxPopupTimerDelay->setValue(Settings::Defaults::Recognition::RecognitionPopupDelay);
    this->ui_->checkBoxRecognitionSuccessGotoNowPlaying->setChecked(Settings::Defaults::Recognition::RecognitionSuccessGotoNowPlaying);
    this->ui_->checkBoxRecognitionSuccessMessage->setChecked(Settings::Defaults::Recognition::RecognitionSuccessMessage);
    this->ui_->checkBoxRecognitionSuccessNotification->setChecked(Settings::Defaults::Recognition::RecognitionSuccessNotification);
    this->ui_->checkBoxRecognitionFailGotoNowPlaying->setChecked(Settings::Defaults::Recognition::RecognitionFailGotoNowPlaying);
    this->ui_->checkBoxRecognitionFailMessage->setChecked(Settings::Defaults::Recognition::RecognitionFailMessage);
    this->ui_->checkBoxRecognitionFailNotification->setChecked(Settings::Defaults::Recognition::RecognitionFailNotification);
    this->ui_->checkBoxDisplayPopupTimeLeft->setChecked(Settings::Defaults::Recognition::EnablePopupTimer);
    this->ui_->checkBoxAutomaticPopupAccept->setChecked(Settings::Defaults::Recognition::EnableAutomaticPopupAccept);

    // Reset ui settings
    this->ui_->checkBoxStartMinimized->setChecked(Settings::Defaults::Ui::StartMinimized);
    this->ui_->checkBoxSaveWindowState->setChecked(Settings::Defaults::Ui::SaveLoadWindowState);
    this->ui_->checkBoxSaveAnimeHeaderState->setChecked(Settings::Defaults::Ui::SaveLoadAnimeHeaderState);
    this->ui_->checkBoxSaveSearchHeaderState->setChecked(Settings::Defaults::Ui::SaveLoadSearchHeaderState);
}


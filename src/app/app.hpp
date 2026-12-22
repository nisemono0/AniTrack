#pragma once

#include "base/logger/logger.hpp"
#include "base/settings/app_settings.hpp"
#include "base/network/network.hpp"
#include "base/cache/image_cache.hpp"
#include "base/database/database.hpp"
#include "base/database/database_controller.hpp"
#include "base/sync/sync_manager.hpp"
#include "base/anilist/anilist_account.hpp"
#include "base/anilist/anilist_api.hpp"
#include "base/search/search_manager.hpp"
#include "base/account/account_manager.hpp"
#include "base/recognition/recognition_manager.hpp"
#include "base/dbus/notification.hpp"

#include "app/app_controller.hpp"

#include <QPalette>
#include <QApplication>
#include <QLocalServer>


class App final : public QApplication {
    Q_OBJECT;
public:
    explicit App(int &argc, char **argv);
    ~App() = default;

    static App* instance();

    Logger* logger() const;
    AppSettings* settings() const;
    ImageCache* imageCache() const;
    Notification* notification() const;
    AppController* controller() const;

    bool isDialogOptionSet() const;

    bool isAlreadyRunning() const;
    bool isInitFailed() const;

signals:
    void newInstanceStarted();

private:
    QLocalServer *local_server_ = nullptr;

    Logger *logger_ = nullptr;
    AppSettings *app_settings_ = nullptr;
    Network *network_ = nullptr;
    ImageCache *image_cache_ = nullptr;
    Database *database_ = nullptr;
    DatabaseController *database_controller_ = nullptr;
    AnilistAccount *anilist_account_ = nullptr;
    AnilistApi *anilist_api_ = nullptr;
    SyncManager *sync_manager_ = nullptr;
    SearchManager *search_manager_ = nullptr;
    AccountManager *account_manager_ = nullptr;
    RecognitionManager* recognition_manager_ = nullptr;
    Notification *notification_ = nullptr;
    AppController *app_controller_ = nullptr;

    bool is_dialog_option_set_ = false;

    bool already_running_ = false;
    bool init_failed_ = false;

    void processCommandLineOptions();

    void setupAppInfo();
    void setupAppConfig();
    void setupSingleInstance();

    QPalette darkPalette() const;

private slots:
    void onNewInstanceConnection();

};


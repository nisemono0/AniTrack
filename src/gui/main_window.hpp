#pragma once

#include "gui/ui_main_window.h"

#include "app/app_controller.hpp"

#include "gui/dialogs/logger_dialog.hpp"
#include "gui/dialogs/login_token_dialog.hpp"
#include "gui/dialogs/about_dialog.hpp"
#include "gui/dialogs/anime_info_edit_dialog.hpp"
#include "gui/dialogs/settings_dialog.hpp"

#include "gui/widgets/infinite_progress_dialog.hpp"
#include "gui/widgets/progress_dialog.hpp"

#include <QWidget>
#include <QMainWindow>
#include <QHideEvent>
#include <QKeyEvent>
#include <QShowEvent>
#include <QPointer>


namespace Ui {
class MainWindow;
};

class MainWindow final : public QMainWindow {
    Q_OBJECT;
public:
    explicit MainWindow(
        AppController *app_controller,
        QWidget *parent = nullptr
    );
    ~MainWindow();

public slots:
    // Show and focus mainwindow
    void showAndFocus();
    // Toggle window visibility
    void toggleWindowVisibility();

signals:
    void windowVisibilityChanged(bool visible);

    // Tray menu
    void trayAccountSetupTriggered();
    void trayUserUpdateTriggered();

    void traySyncTriggered();
    void traySyncAnimeInfoTriggered();

    void traySettingsTriggered();

    void trayLogsTriggered();
    void trayAboutTriggered();

    void exitTriggered();

    void requestApplyRecognitionSettings();

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void showEvent(QShowEvent *event) override;

private:
    // Ui
    Ui::MainWindow *ui_;
    // Controller
    AppController *app_controller_;
    // Dialogs
    LoggerDialog *logger_dialog_;
    LoginTokenDialog *login_token_dialog_;
    AboutDialog *about_dialog_;
    AnimeInfoEditDialog *anime_info_edit_dialog_;
    SettingsDialog *settings_dialog_;
    // Widgets
    QPointer<InfiniteProgressDialog> infinite_progress_dialog_;
    QPointer<ProgressDialog> progress_dialog_;

    // Settings
    bool save_load_window_state_ = false;
    bool recognition_success_goto_now_playing_ = true;
    bool recognition_success_message_dialog_ = false;
    bool recognition_fail_goto_now_playing_ = true;
    bool recognition_fail_message_dialog_ = false;

    // Setup
    void initUi();

    void setupFileMenu();
    void setupAnilistMenu();
    void setupToolsMenu();
    void setupViewMenu();

    void setupQuickActionsToolBar();
    void setupNavigationListWidget();
    void setupStatusBar();

    void setupPlayingPage();
    void setupAnimeListPage();
    void setupSearchPage();
    void setupStatisticsPage();

    void setupLoggerDialog();
    void setupLoginTokenDialog();
    void setupAnimeInfoEditDialog();

    void setupProgressDialogs();

    void setupMainWindow();

    void setupTray();

    void setupSettings();

private slots:
    // Show/Close the infinite progress dialog
    void showInfiniteProgressDialog(const QString &title, const QString &message);
    void closeInfiniteProgressDialog();

    // Show/Update/Close the progress dialog
    void showProgressDialog(const QString &title, const QString &message, int minimum, int maximum);
    void updateProgressDialog(int progress);
    void closeProgressDialog();

    // Show info/warning/error dialogs
    void showInfo(const QString &context, const QString &message);
    void showWarning(const QString &context, const QString &message);
    void showError(const QString &context, const QString &message);

    // Open external url
    void openUrl(const QUrl &url);

    // Display the stacked page
    void showPage(ListWidgetNavigation::Page page);

    // Apply settings
    void applySettings();
};


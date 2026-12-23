#pragma once

#include "gui/pages/ui_recognition_search_widget.h"

#include <QWidget>


namespace Ui {
class RecognitionSearchWidget;
}

class RecognitionSearchPage final : public QWidget {
    Q_OBJECT;
public:
    explicit RecognitionSearchPage(QWidget *parent = nullptr);
    ~RecognitionSearchPage();

    void setPlayingAnime(const QString &title, int episode);

signals:
    void requestQuietAnimeSearch(const QString &title);

private:
    Ui::RecognitionSearchWidget *ui_;

    bool is_notification_enabled_ = false;

    QString playing_title_;

    void initPage();
    void setupPage();

private slots:
    void searchAnime();
    void applySettings();

};

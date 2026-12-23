#pragma once

#include "gui/pages/ui_recognition_no_match_widget.h"

#include <QWidget>


namespace Ui {
class RecognitionNoMatchWidget;
}

class RecognitionNoMatchPage final : public QWidget {
    Q_OBJECT;
public:
    explicit RecognitionNoMatchPage(QWidget *parent = nullptr);
    ~RecognitionNoMatchPage();

    void setDisplayedMessage(const QString &message);

private:
    Ui::RecognitionNoMatchWidget *ui_;

    bool is_notification_enabled_ = false;

    void initPage();

private slots:
    void applySettings();
};


#pragma once

#include "gui/dialogs/ui_now_playing_popup_dialog.h"

#include <QDialog>
#include <QWidget>
#include <QPixmap>
#include <QResizeEvent>


namespace Ui {
class NowPlayingPopupDialog;
}

class NowPlayingPopupDialog final : public QDialog {
    Q_OBJECT;
public:
    enum class PopupType {
        Update,
        Complete
    };
    explicit NowPlayingPopupDialog(
        const QString &header_text,
        const QString &body_text,
        const QString &cover_url,
        PopupType popup_type,
        QWidget *parent = nullptr
    );
    ~NowPlayingPopupDialog();

    void setHeaderText(const QString &header_text);
    void setBodyText(const QString &body_text);
    void setCoverUrl(const QString &cover_url);
    void setPopupType(PopupType popup_type);

signals:
    void popupAccepted(NowPlayingPopupDialog::PopupType popup_type);
    void popupRejected();

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    Ui::NowPlayingPopupDialog *ui_;

    QPixmap cover_pixmap_;

    PopupType popup_type_;

    void initDialog();
    void setupDialog();

    void updateCoverImage();
};


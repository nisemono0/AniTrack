#include "utils/notif.hpp"

#include "app/app.hpp"


void Notif::low(const QString &summary, const QString &body, const QPixmap &pixmap) {
    App::instance()->notification()->show(summary, body, Notification::Urgency::LOW, pixmap);
}

void Notif::normal(const QString &summary, const QString &body, const QPixmap &pixmap) {
    App::instance()->notification()->show(summary, body, Notification::Urgency::NORMAL, pixmap);
}

void Notif::critical(const QString &summary, const QString &body, const QPixmap &pixmap) {
    App::instance()->notification()->show(summary, body, Notification::Urgency::CRITICAL, pixmap);
}


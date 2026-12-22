#pragma once

#include <QString>
#include <QPixmap>


// Wrappers around App::instance()->notification()
namespace Notif {
void low(const QString &summary, const QString &body, const QPixmap &pixmap = {});
void normal(const QString &summary, const QString &body, const QPixmap &pixmap = {});
void critical(const QString &summary, const QString &body, const QPixmap &pixmap = {});
} // namespace Notif


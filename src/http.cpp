// SPDX-License-Identifier: GPL-3.0-only
#include "http.h"

#include <QCoreApplication>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTimer>

namespace Http {

QNetworkAccessManager *manager()
{
    static QNetworkAccessManager *nam = nullptr;
    if (!nam)
        nam = new QNetworkAccessManager(QCoreApplication::instance());
    return nam;
}

QString userAgent()
{
    return QStringLiteral("Zappy/%1 (Sailfish OS)").arg(QCoreApplication::applicationVersion());
}

QNetworkRequest request(const QUrl &url)
{
    QNetworkRequest r(url);
    r.setRawHeader("User-Agent", userAgent().toUtf8());
    r.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);
    return r;
}

void setTimeout(QNetworkReply *reply, int msec)
{
    auto *timer = new QTimer(reply);
    timer->setSingleShot(true);
    timer->setInterval(msec);
    QObject::connect(timer, &QTimer::timeout, reply, &QNetworkReply::abort);
    QObject::connect(reply, &QNetworkReply::downloadProgress, timer,
                     static_cast<void (QTimer::*)()>(&QTimer::start));
    QObject::connect(reply, &QNetworkReply::uploadProgress, timer,
                     static_cast<void (QTimer::*)()>(&QTimer::start));
    QObject::connect(reply, &QNetworkReply::finished, timer, &QTimer::stop);
    timer->start();
}

} // namespace Http

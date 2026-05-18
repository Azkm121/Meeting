#ifndef APIHTTPCLIENT_H
#define APIHTTPCLIENT_H

#include <QByteArray>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QObject>
#include <QUrl>
#include <QUrlQuery>
#include "apitypes.h"

class UserSession;

class ApiHttpClient : public QObject
{
    Q_OBJECT

public:
    explicit ApiHttpClient(QObject *parent = 0);

    void setBaseUrl(const QUrl &baseUrl);
    void setSession(UserSession *session);

    QNetworkReply *get(const QString &path,
                       const QUrlQuery &query = QUrlQuery());
    QNetworkReply *post(const QString &path,
                        const QJsonObject &body = QJsonObject());
    QNetworkReply *put(const QString &path,
                       const QJsonObject &body = QJsonObject());
    QNetworkReply *uploadFile(const QString &path,
                              const QString &fieldName,
                              const QString &filePath);

    static bool parseResponse(QNetworkReply *reply,
                              QJsonObject *data,
                              ApiError *error);

private:
    QNetworkRequest makeRequest(const QString &path,
                                const QUrlQuery &query = QUrlQuery()) const;

private:
    QUrl m_baseUrl;
    QNetworkAccessManager m_manager;
    UserSession *m_session;
};

#endif

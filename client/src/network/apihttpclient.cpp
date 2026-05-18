#include "apihttpclient.h"

#include <QFile>
#include <QFileInfo>
#include <QHttpMultiPart>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrlQuery>
#include "usersession.h"

ApiHttpClient::ApiHttpClient(QObject *parent)
    : QObject(parent),
      m_baseUrl(QStringLiteral("http://127.0.0.1:8080/api/v1")),
      m_session(0)
{
}

void ApiHttpClient::setBaseUrl(const QUrl &baseUrl)
{
    m_baseUrl = baseUrl;
}

void ApiHttpClient::setSession(UserSession *session)
{
    m_session = session;
}

QNetworkReply *ApiHttpClient::get(const QString &path, const QUrlQuery &query)
{
    return m_manager.get(makeRequest(path, query));
}

QNetworkReply *ApiHttpClient::post(const QString &path, const QJsonObject &body)
{
    QNetworkRequest request = makeRequest(path);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    return m_manager.post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
}

QNetworkReply *ApiHttpClient::put(const QString &path, const QJsonObject &body)
{
    QNetworkRequest request = makeRequest(path);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    return m_manager.put(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
}

QNetworkReply *ApiHttpClient::uploadFile(const QString &path,
                                         const QString &fieldName,
                                         const QString &filePath)
{
    QFile *file = new QFile(filePath);
    if (!file->open(QIODevice::ReadOnly)) {
        delete file;
        QNetworkRequest request = makeRequest(path);
        return m_manager.post(request, QByteArray());
    }

    QHttpMultiPart *multiPart = new QHttpMultiPart(QHttpMultiPart::FormDataType);
    QHttpPart filePart;
    QFileInfo fileInfo(filePath);
    filePart.setHeader(QNetworkRequest::ContentDispositionHeader,
                       QStringLiteral("form-data; name=\"%1\"; filename=\"%2\"")
                           .arg(fieldName, fileInfo.fileName()));
    filePart.setBodyDevice(file);
    file->setParent(multiPart);
    multiPart->append(filePart);

    QNetworkReply *reply = m_manager.post(makeRequest(path), multiPart);
    multiPart->setParent(reply);
    return reply;
}

bool ApiHttpClient::parseResponse(QNetworkReply *reply,
                                  QJsonObject *data,
                                  ApiError *error)
{
    if (error) {
        *error = ApiError();
    }

    if (!reply) {
        if (error) {
            *error = ApiError(50001, QStringLiteral("无效网络响应"));
        }
        return false;
    }

    if (reply->error() != QNetworkReply::NoError) {
        if (error) {
            *error = ApiError(50001, reply->errorString());
        }
        return false;
    }

    const QByteArray bytes = reply->readAll();
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(bytes, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        if (error) {
            *error = ApiError(50001, QStringLiteral("响应 JSON 解析失败"));
        }
        return false;
    }

    const QJsonObject root = document.object();
    const int code = root.value("code").toInt(0);
    const QString message = root.value("message").toString(QStringLiteral("ok"));
    if (error) {
        *error = ApiError(code, message);
    }
    if (data) {
        const QJsonValue dataValue = root.value("data");
        if (dataValue.isObject()) {
            *data = dataValue.toObject();
        } else if (dataValue.isArray()) {
            QJsonObject wrapper;
            wrapper.insert("items", dataValue.toArray());
            *data = wrapper;
        } else {
            QJsonObject wrapper;
            wrapper.insert("value", dataValue);
            *data = wrapper;
        }
    }
    return code == 0;
}

QNetworkRequest ApiHttpClient::makeRequest(const QString &path, const QUrlQuery &query) const
{
    QUrl url = m_baseUrl;
    QString basePath = url.path();
    if (basePath.endsWith('/')) {
        basePath.chop(1);
    }
    url.setPath(basePath + path);
    url.setQuery(query);

    QNetworkRequest request(url);
    request.setRawHeader("Accept", "application/json");
    if (m_session && m_session->isLoggedIn()) {
        request.setRawHeader("Authorization",
                             QStringLiteral("Bearer %1")
                                 .arg(m_session->accessToken())
                                 .toUtf8());
    }
    return request;
}

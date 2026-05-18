#include "voteservice.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QNetworkReply>
#include "apihttpclient.h"

VoteService::VoteService(ApiHttpClient *client, QObject *parent)
    : QObject(parent),
      m_client(client)
{
}

void VoteService::listVotes(qint64 meetingId)
{
    QNetworkReply *reply = m_client->get(QStringLiteral("/meetings/%1/votes").arg(meetingId));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit rawJsonLoaded(error, data);
        reply->deleteLater();
    });
}

void VoteService::createVote(qint64 meetingId,
                             const QString &title,
                             const QStringList &options,
                             bool multiple,
                             bool anonymous)
{
    QJsonArray array;
    for (int i = 0; i < options.size(); ++i) {
        array.append(options.at(i));
    }

    QJsonObject body;
    body.insert("title", title);
    body.insert("options", array);
    body.insert("multiple", multiple);
    body.insert("anonymous", anonymous);

    QNetworkReply *reply = m_client->post(QStringLiteral("/meetings/%1/votes").arg(meetingId), body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit rawJsonLoaded(error, data);
        reply->deleteLater();
    });
}

void VoteService::submitVote(qint64 voteId, const QList<qint64> &optionIds)
{
    QJsonArray array;
    for (int i = 0; i < optionIds.size(); ++i) {
        array.append(static_cast<double>(optionIds.at(i)));
    }

    QJsonObject body;
    body.insert("option_ids", array);

    QNetworkReply *reply = m_client->post(QStringLiteral("/votes/%1/submit").arg(voteId), body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit operationFinished(error);
        reply->deleteLater();
    });
}

void VoteService::closeVote(qint64 voteId)
{
    QNetworkReply *reply = m_client->post(QStringLiteral("/votes/%1/close").arg(voteId));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit operationFinished(error);
        reply->deleteLater();
    });
}

void VoteService::getVoteResult(qint64 voteId)
{
    QNetworkReply *reply = m_client->get(QStringLiteral("/votes/%1/result").arg(voteId));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit rawJsonLoaded(error, data);
        reply->deleteLater();
    });
}

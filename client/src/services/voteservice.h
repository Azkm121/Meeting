#ifndef VOTESERVICE_H
#define VOTESERVICE_H

#include <QObject>
#include <QStringList>
#include "apitypes.h"

class ApiHttpClient;

class VoteService : public QObject
{
    Q_OBJECT

public:
    explicit VoteService(ApiHttpClient *client, QObject *parent = 0);

    void listVotes(qint64 meetingId);
    void createVote(qint64 meetingId,
                    const QString &title,
                    const QStringList &options,
                    bool multiple,
                    bool anonymous);
    void submitVote(qint64 voteId, const QList<qint64> &optionIds);
    void closeVote(qint64 voteId);
    void getVoteResult(qint64 voteId);

signals:
    void rawJsonLoaded(const ApiError &error, const QJsonObject &data);
    void operationFinished(const ApiError &error);

private:
    ApiHttpClient *m_client;
};

#endif

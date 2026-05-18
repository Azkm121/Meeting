#include "fileservice.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QNetworkReply>
#include "apihttpclient.h"

FileService::FileService(ApiHttpClient *client, QObject *parent)
    : QObject(parent),
      m_client(client)
{
}

void FileService::listFiles(qint64 meetingId)
{
    QNetworkReply *reply = m_client->get(QStringLiteral("/meetings/%1/files").arg(meetingId));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        QList<MeetingFile> files;
        const QJsonArray items = data.value("items").toArray();
        for (int i = 0; i < items.size(); ++i) {
            files.append(MeetingFile::fromJson(items.at(i).toObject()));
        }
        emit filesLoaded(error, files);
        reply->deleteLater();
    });
}

void FileService::uploadFile(qint64 meetingId, const QString &filePath)
{
    QNetworkReply *reply = m_client->uploadFile(QStringLiteral("/meetings/%1/files").arg(meetingId),
                                                "file",
                                                filePath);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit fileUploaded(error, MeetingFile::fromJson(data));
        reply->deleteLater();
    });
}

QNetworkReply *FileService::downloadFile(qint64 fileId)
{
    return m_client->get(QStringLiteral("/files/%1/download").arg(fileId));
}

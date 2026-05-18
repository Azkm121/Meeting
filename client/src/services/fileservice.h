#ifndef FILESERVICE_H
#define FILESERVICE_H

#include <QObject>
#include "apitypes.h"

class ApiHttpClient;
class QNetworkReply;

class FileService : public QObject
{
    Q_OBJECT

public:
    explicit FileService(ApiHttpClient *client, QObject *parent = 0);

    void listFiles(qint64 meetingId);
    void uploadFile(qint64 meetingId, const QString &filePath);
    QNetworkReply *downloadFile(qint64 fileId);

signals:
    void filesLoaded(const ApiError &error, const QList<MeetingFile> &files);
    void fileUploaded(const ApiError &error, const MeetingFile &file);

private:
    ApiHttpClient *m_client;
};

#endif

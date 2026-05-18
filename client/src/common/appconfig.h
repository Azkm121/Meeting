#ifndef APPCONFIG_H
#define APPCONFIG_H

#include <QObject>
#include <QUrl>

class AppConfig : public QObject
{
    Q_OBJECT

public:
    explicit AppConfig(QObject *parent = 0);

    QUrl baseUrl() const;
    void setBaseUrl(const QUrl &url);

private:
    QUrl m_baseUrl;
};

#endif

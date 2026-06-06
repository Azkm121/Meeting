#include "appconfig.h"

AppConfig::AppConfig(QObject *parent)
    : QObject(parent),
      m_baseUrl(QStringLiteral("http://172.29.66.186:8080/api/v1"))
{
}

QUrl AppConfig::baseUrl() const
{
    return m_baseUrl;
}

void AppConfig::setBaseUrl(const QUrl &url)
{
    m_baseUrl = url;
}

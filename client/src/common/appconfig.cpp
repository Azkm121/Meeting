#include "appconfig.h"

AppConfig::AppConfig(QObject *parent)
    : QObject(parent),
      m_baseUrl(QStringLiteral("http://127.0.0.1:8080/api/v1"))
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

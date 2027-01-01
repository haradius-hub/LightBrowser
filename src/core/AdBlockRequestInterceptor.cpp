// SPDX-License-Identifier: GPL-3.0-or-later
#include "AdBlockRequestInterceptor.h"

#include <QWebEngineUrlRequestInfo>

AdBlockRequestInterceptor::AdBlockRequestInterceptor(QObject *parent)
    : QWebEngineUrlRequestInterceptor(parent)
{
}

bool AdBlockRequestInterceptor::loadFilterList(const QString &filePath, QString *error)
{
    return filters_.load(filePath, error);
}

bool AdBlockRequestInterceptor::shouldBlock(const QUrl &url) const
{
    return enabled_ && filters_.isBlocked(url);
}

void AdBlockRequestInterceptor::interceptRequest(QWebEngineUrlRequestInfo &info)
{
    if (shouldBlock(info.requestUrl()))
        info.block(true);
}

// SPDX-License-Identifier: GPL-3.0-or-later
#include "AdBlockRequestInterceptor.h"
#include <QWebEngineUrlRequestInfo>
#include <QReadLocker>
#include <QWriteLocker>
#include <utility>

AdBlockRequestInterceptor::AdBlockRequestInterceptor(QObject *parent)
    : QWebEngineUrlRequestInterceptor(parent)
{
}

bool AdBlockRequestInterceptor::loadFilterLists(const QStringList &filePaths,
                                                 QString *error)
{
    QList<AdBlockFilterList> candidates;
    for (const QString &filePath : filePaths) {
        AdBlockFilterList candidate;
        QString localError;
        if (!candidate.load(filePath, &localError)) {
            if (error)
                *error = QStringLiteral("%1: %2").arg(filePath, localError);
            return false;
        }
        candidates.append(std::move(candidate));
    }
    {\n        QWriteLocker locker(&lock_);\n        filters_ = std::move(candidates);\n    }
    if (error)
        error->clear();
    return true;
}

bool AdBlockRequestInterceptor::shouldBlock(const QUrl &url) const
{
    if (!enabled_)
        return false;
    for (const AdBlockFilterList &filters : filters_) {
        if (filters.isBlocked(url))
            return true;
    }
    return false;
}

void AdBlockRequestInterceptor::interceptRequest(QWebEngineUrlRequestInfo &info)
{
    if (shouldBlock(info.requestUrl()))
        info.block(true);
}

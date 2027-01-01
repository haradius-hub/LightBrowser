// SPDX-License-Identifier: GPL-3.0-or-later
#include "AdBlockRequestInterceptor.h"

#include <QReadLocker>
#include <QWebEngineUrlRequestInfo>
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

    {
        QWriteLocker locker(&lock_);
        filters_ = std::move(candidates);
    }
    if (error)
        error->clear();
    return true;
}

bool AdBlockRequestInterceptor::shouldBlock(const QUrl &url) const
{
    QReadLocker locker(&lock_);
    if (!enabled_)
        return false;
    for (const AdBlockFilterList &filters : filters_) {
        if (filters.isBlocked(url))
            return true;
    }
    return false;
}

void AdBlockRequestInterceptor::setEnabled(bool enabled)
{
    QWriteLocker locker(&lock_);
    enabled_ = enabled;
}

bool AdBlockRequestInterceptor::isEnabled() const
{
    QReadLocker locker(&lock_);
    return enabled_;
}

bool AdBlockRequestInterceptor::hasRules() const
{
    QReadLocker locker(&lock_);
    return !filters_.isEmpty();
}

void AdBlockRequestInterceptor::interceptRequest(QWebEngineUrlRequestInfo &info)
{
    if (shouldBlock(info.requestUrl()))
        info.block(true);
}

// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "AdBlockFilterList.h"
#include <QList>
#include <QReadWriteLock>
#include <QStringList>
#include <QWebEngineUrlRequestInterceptor>

class AdBlockRequestInterceptor final : public QWebEngineUrlRequestInterceptor
{
    Q_OBJECT
public:
    explicit AdBlockRequestInterceptor(QObject *parent = nullptr);
    bool loadFilterLists(const QStringList &filePaths, QString *error = nullptr);
    void setEnabled(bool enabled);
    bool isEnabled() const;
    bool hasRules() const;
    bool shouldBlock(const QUrl &url) const;
protected:
    void interceptRequest(QWebEngineUrlRequestInfo &info) override;
private:
    QList<AdBlockFilterList> filters_;
    mutable QReadWriteLock lock_;
    bool enabled_ = false;
};

// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "AdBlockFilterList.h"
#include <QList>
#include <QStringList>
#include <QWebEngineUrlRequestInterceptor>

class AdBlockRequestInterceptor final : public QWebEngineUrlRequestInterceptor
{
    Q_OBJECT
public:
    explicit AdBlockRequestInterceptor(QObject *parent = nullptr);
    bool loadFilterLists(const QStringList &filePaths, QString *error = nullptr);
    void setEnabled(bool enabled) { enabled_ = enabled; }
    bool isEnabled() const { return enabled_; }
    bool hasRules() const { return !filters_.isEmpty(); }
    bool shouldBlock(const QUrl &url) const;
protected:
    void interceptRequest(QWebEngineUrlRequestInfo &info) override;
private:
    QList<AdBlockFilterList> filters_;
    bool enabled_ = false;
};

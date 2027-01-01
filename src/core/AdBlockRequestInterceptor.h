// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "AdBlockFilterList.h"

#include <QWebEngineUrlRequestInterceptor>

class AdBlockRequestInterceptor final : public QWebEngineUrlRequestInterceptor
{
    Q_OBJECT

public:
    explicit AdBlockRequestInterceptor(QObject *parent = nullptr);

    bool loadFilterList(const QString &filePath, QString *error = nullptr);
    void setEnabled(bool enabled) { enabled_ = enabled; }
    bool isEnabled() const { return enabled_; }
    bool shouldBlock(const QUrl &url) const;

protected:
    void interceptRequest(QWebEngineUrlRequestInfo &info) override;

private:
    AdBlockFilterList filters_;
    bool enabled_ = false;
};

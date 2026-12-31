// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "../../core/AbstractWebView.h"
#include <QWebEngineView>

class QtWebEngineView final : public AbstractWebView
{
    Q_OBJECT

public:
    explicit QtWebEngineView(QObject *parent = nullptr);
    ~QtWebEngineView() override;

    QWidget *widget() const override;
    void load(const QUrl &url) override;
    void goBack() override;
    void goForward() override;
    void reload() override;
    bool canGoBack() const override;
    bool canGoForward() const override;
    QUrl url() const override;
    QString title() const override;

private:
    QWebEngineView *view_;
};

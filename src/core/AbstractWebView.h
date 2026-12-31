// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QUrl>

class QWidget;

class AbstractWebView : public QObject
{
    Q_OBJECT

public:
    explicit AbstractWebView(QObject *parent = nullptr) : QObject(parent) {}
    ~AbstractWebView() override = default;

    virtual QWidget *widget() const = 0;
    virtual void load(const QUrl &url) = 0;
    virtual void goBack() = 0;
    virtual void goForward() = 0;
    virtual void reload() = 0;
    virtual bool canGoBack() const = 0;
    virtual bool canGoForward() const = 0;
    virtual QUrl url() const = 0;
    virtual QString title() const = 0;

signals:
    void titleChanged(const QString &title);
    void urlChanged(const QUrl &url);
    void loadingChanged(bool loading);
};

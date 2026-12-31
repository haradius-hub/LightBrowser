// SPDX-License-Identifier: GPL-3.0-or-later
#include "QtWebEngineView.h"

#include <QWebEngineHistory>

QtWebEngineView::QtWebEngineView(QObject *parent)
    : AbstractWebView(parent), view_(new QWebEngineView)
{
    connect(view_, &QWebEngineView::titleChanged, this, &AbstractWebView::titleChanged);
    connect(view_, &QWebEngineView::urlChanged, this, &AbstractWebView::urlChanged);
    connect(view_, &QWebEngineView::loadStarted, this, [this] {
        emit loadingChanged(true);
    });
    connect(view_, &QWebEngineView::loadFinished, this, [this](bool) {
        emit loadingChanged(false);
    });
}

QtWebEngineView::~QtWebEngineView()
{
    delete view_;
}

QWidget *QtWebEngineView::widget() const { return view_; }
void QtWebEngineView::load(const QUrl &url) { view_->load(url); }
void QtWebEngineView::goBack() { view_->back(); }
void QtWebEngineView::goForward() { view_->forward(); }
void QtWebEngineView::reload() { view_->reload(); }
bool QtWebEngineView::canGoBack() const { return view_->history()->canGoBack(); }
bool QtWebEngineView::canGoForward() const { return view_->history()->canGoForward(); }
QUrl QtWebEngineView::url() const { return view_->url(); }
QString QtWebEngineView::title() const { return view_->title(); }

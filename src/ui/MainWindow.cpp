// SPDX-License-Identifier: GPL-3.0-or-later
#include "MainWindow.h"
#include "ExtensionManagerDialog.h"

#include "../core/RenderFactory.h"

#include <QDebug>
#include <QDir>
#include <QStandardPaths>

#include <QAction>
#include <QKeySequence>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QStackedWidget>
#include <QTabBar>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      tabs_(new QTabBar(this)),
      pages_(new QStackedWidget(this)),
      address_(new QLineEdit(this)),
      backButton_(new QToolButton(this)),
      forwardButton_(new QToolButton(this))
{
    setWindowTitle("LightBrowser");
    resize(1200, 800);

    const QString appDataPath =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString configPath =
        QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    if (appDataPath.isEmpty() || configPath.isEmpty()
        || !QDir().mkpath(configPath)) {
        qWarning() << "LightBrowser: extension storage paths are unavailable";
    } else {
        extensionService_ = std::make_unique<ExtensionManagerService>(
            QDir(appDataPath).filePath(QStringLiteral("extensions")),
            QDir(configPath).filePath(QStringLiteral("settings.ini")));
        if (!extensionService_->initialize())
            qWarning() << "LightBrowser: extension service initialization failed";
        for (const QString &error : extensionService_->errors())
            qWarning() << "LightBrowser extension:" << error;
    }

    tabs_->setDocumentMode(true);
    tabs_->setTabsClosable(true);
    // Reordering is deliberately disabled until tab and page ordering are
    // synchronized by a dedicated tab model.
    tabs_->setMovable(false);

    auto *extensionsMenu = menuBar()->addMenu(tr("Extensions"));
    auto *manageExtensionsAction = extensionsMenu->addAction(tr("Manage extensions..."));
    connect(manageExtensionsAction, &QAction::triggered, this, [this] {
        if (!extensionService_) {
            QMessageBox::warning(this, tr("Extension manager"),
                                 tr("Extension storage is not available."));
            return;
        }
        ExtensionManagerDialog dialog(*extensionService_, this);
        dialog.exec();
    });

    auto *toolbar = addToolBar("Navigation");
    toolbar->setMovable(false);
    backButton_->setText("Back");
    forwardButton_->setText("Forward");
    auto *reloadButton = new QToolButton(toolbar);
    reloadButton->setText("Reload");
    toolbar->addWidget(backButton_);
    toolbar->addWidget(forwardButton_);
    toolbar->addWidget(reloadButton);
    toolbar->addWidget(address_);

    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(tabs_);
    layout->addWidget(pages_);
    setCentralWidget(central);

    connect(tabs_, &QTabBar::currentChanged, this, [this](int index) {
        if (index >= 0)
            pages_->setCurrentIndex(index);
        updateNavigationState();
        if (index >= 0 && static_cast<size_t>(index) < views_.size())
            address_->setText(views_[static_cast<size_t>(index)]->url().toString());
    });
    connect(tabs_, &QTabBar::tabCloseRequested, this, &MainWindow::closeTab);
    connect(address_, &QLineEdit::returnPressed, this, &MainWindow::navigate);
    connect(backButton_, &QToolButton::clicked, this, [this] {
        const int index = currentIndex();
        if (index >= 0) views_[static_cast<size_t>(index)]->goBack();
    });
    connect(forwardButton_, &QToolButton::clicked, this, [this] {
        const int index = currentIndex();
        if (index >= 0) views_[static_cast<size_t>(index)]->goForward();
    });
    connect(reloadButton, &QToolButton::clicked, this, [this] {
        const int index = currentIndex();
        if (index >= 0) views_[static_cast<size_t>(index)]->reload();
    });

    auto *newTabAction = new QAction("New tab", this);
    newTabAction->setShortcut(QKeySequence::AddTab);
    addAction(newTabAction);
    connect(newTabAction, &QAction::triggered, this, [this] { addTab(); });

    auto *closeTabAction = new QAction("Close tab", this);
    closeTabAction->setShortcut(QKeySequence::Close);
    addAction(closeTabAction);
    connect(closeTabAction, &QAction::triggered, this, &MainWindow::closeCurrentTab);

    addTab();
}

int MainWindow::currentIndex() const
{
    return tabs_->currentIndex();
}

void MainWindow::addTab(const QUrl &url)
{
    auto view = RenderFactory::create(RenderBackend::QtWebEngine);
    QWidget *page = view->widget();
    pages_->addWidget(page);
    views_.push_back(std::move(view));
    const int index = static_cast<int>(views_.size()) - 1;
    tabs_->addTab("New tab");

    AbstractWebView *raw = views_.back().get();
    connect(raw, &AbstractWebView::titleChanged, this, [this, raw](const QString &title) {
        for (size_t i = 0; i < views_.size(); ++i) {
            if (views_[i].get() == raw) {
                tabs_->setTabText(static_cast<int>(i), title.isEmpty() ? "New tab" : title);
                break;
            }
        }
    });
    connect(raw, &AbstractWebView::urlChanged, this, [this, raw](const QUrl &changedUrl) {
        const int active = currentIndex();
        if (active >= 0 && static_cast<size_t>(active) < views_.size()
            && views_[static_cast<size_t>(active)].get() == raw)
            address_->setText(changedUrl.toString());
        updateNavigationState();
    });
    connect(raw, &AbstractWebView::loadingChanged, this, [this](bool) {
        updateNavigationState();
    });

    tabs_->setCurrentIndex(index);
    pages_->setCurrentWidget(page);
    raw->load(url);
    updateNavigationState();
}

void MainWindow::closeTab(int index)
{
    if (index < 0 || static_cast<size_t>(index) >= views_.size())
        return;

    QWidget *page = views_[static_cast<size_t>(index)]->widget();
    pages_->removeWidget(page);
    views_.erase(views_.begin() + index);
    tabs_->removeTab(index);

    if (views_.empty())
        addTab();
    updateNavigationState();
}

void MainWindow::closeCurrentTab()
{
    const int index = currentIndex();
    if (index >= 0)
        closeTab(index);
}

void MainWindow::navigate()
{
    const int index = currentIndex();
    if (index < 0 || static_cast<size_t>(index) >= views_.size())
        return;

    const QUrl target = QUrl::fromUserInput(address_->text().trimmed());
    if (target.isValid() && !target.isEmpty())
        views_[static_cast<size_t>(index)]->load(target);
}

void MainWindow::updateNavigationState()
{
    const int index = currentIndex();
    const bool valid = index >= 0 && static_cast<size_t>(index) < views_.size();
    backButton_->setEnabled(valid && views_[static_cast<size_t>(index)]->canGoBack());
    forwardButton_->setEnabled(valid && views_[static_cast<size_t>(index)]->canGoForward());
}

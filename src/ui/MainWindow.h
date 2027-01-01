// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "../core/AbstractWebView.h"
#include "../core/ExtensionManagerService.h"

#include <QMainWindow>
#include <memory>
#include <vector>

class QLineEdit;
class QStackedWidget;
class QTabBar;
class QToolButton;

class MainWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    void addTab(const QUrl &url = QUrl("https://www.example.org"));
    void closeTab(int index);
    void closeCurrentTab();
    void navigate();
    void updateNavigationState();
    int currentIndex() const;

    QTabBar *tabs_;
    QStackedWidget *pages_;
    QLineEdit *address_;
    QToolButton *backButton_;
    QToolButton *forwardButton_;
    std::vector<std::unique_ptr<AbstractWebView>> views_;
    std::unique_ptr<ExtensionManagerService> extensionService_;
};

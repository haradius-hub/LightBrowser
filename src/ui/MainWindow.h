// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "../core/AbstractWebView.h"
#include "../core/ExtensionManagerService.h"

#include <QMainWindow>
#include <QTranslator>
#include <QHash>
#include <memory>
#include <vector>

class QAction;
class QActionGroup;
class QLineEdit;
class QMenu;
class QToolBar;
class QStackedWidget;
class QTabBar;
class QToolButton;
class AdBlockRequestInterceptor;

class MainWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    void addTab(const QUrl &url = QUrl("https://www.example.org"));
    void closeTab(int index);
    void closeCurrentTab();
    void navigate();
    void updateNavigationState();
    int currentIndex() const;
    void setLanguage(const QString &locale);
    bool setLanguagePackage(const QString &packageId);
    void refreshLanguageMenu();
    void retranslateUi();
    bool refreshAdBlockRules();

    QTabBar *tabs_;
    QStackedWidget *pages_;
    QLineEdit *address_;
    QToolButton *backButton_;
    QToolButton *forwardButton_;
    std::vector<std::unique_ptr<AbstractWebView>> views_;
    std::unique_ptr<ExtensionManagerService> extensionService_;
    AdBlockRequestInterceptor *adBlockInterceptor_ = nullptr;
    QTranslator translator_;
    std::unique_ptr<QTranslator> externalTranslator_;
    QActionGroup *languageGroup_ = nullptr;
    QHash<QString, QAction *> languagePackageActions_;
    QMenu *extensionsMenu_ = nullptr;
    QMenu *languageMenu_ = nullptr;
    QMenu *privacyMenu_ = nullptr;
    QAction *adBlockAction_ = nullptr;
    QToolBar *navigationToolbar_ = nullptr;
    QAction *manageExtensionsAction_ = nullptr;
    QAction *englishAction_ = nullptr;
    QAction *czechAction_ = nullptr;
    QAction *newTabAction_ = nullptr;
    QAction *closeTabAction_ = nullptr;
    QAction *reloadAction_ = nullptr;
};

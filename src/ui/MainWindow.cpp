// SPDX-License-Identifier: GPL-3.0-or-later
#include "MainWindow.h"
#include "ExtensionManagerDialog.h"

#include "../core/RenderFactory.h"
#include "../core/AdBlockRequestInterceptor.h"
#include "../core/ExtensionManifestValidator.h"

#include <QDebug>
#include <QActionGroup>
#include <QCoreApplication>
#include <QDir>
#include <QStandardPaths>
#include <QWebEngineProfile>
#include <QJsonArray>
#include <QJsonObject>
#include <QFileInfo>
#include <QSettings>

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

    QWebEngineProfile *profile = QWebEngineProfile::defaultProfile();
    adBlockInterceptor_ = new AdBlockRequestInterceptor(profile);
    profile->setUrlRequestInterceptor(adBlockInterceptor_);

    tabs_->setDocumentMode(true);
    tabs_->setTabsClosable(true);
    // Reordering is deliberately disabled until tab and page ordering are
    // synchronized by a dedicated tab model.
    tabs_->setMovable(false);

    extensionsMenu_ = menuBar()->addMenu(QString());
    manageExtensionsAction_ = extensionsMenu_->addAction(QString());
    connect(manageExtensionsAction_, &QAction::triggered, this, [this] {
        if (!extensionService_) {
            QMessageBox::warning(this, tr("Extension manager"),
                                 tr("Extension storage is not available."));
            return;
        }
        ExtensionManagerDialog dialog(*extensionService_, this);
        dialog.exec();
        refreshLanguageMenu();
        refreshAdBlockRules();
        const QString selectedPackage = QSettings().value(
            QStringLiteral("ui/languagePackage")).toString();
        if (!selectedPackage.isEmpty()) {
            bool stillEnabled = false;
            for (const ManagedExtensionPackage &entry :
                 extensionService_->registry().languages().packages()) {
                if (entry.package.id == selectedPackage && entry.enabled) {
                    stillEnabled = true;
                    break;
                }
            }
            if (!stillEnabled)
                setLanguage(QStringLiteral("en"));
        }
    });

    privacyMenu_ = menuBar()->addMenu(QString());
    adBlockAction_ = privacyMenu_->addAction(QString());
    adBlockAction_->setCheckable(true);
    connect(adBlockAction_, &QAction::toggled, this, [this](bool enabled) {
        const bool effective = enabled && adBlockInterceptor_
            && adBlockInterceptor_->hasRules();
        if (adBlockInterceptor_)
            adBlockInterceptor_->setEnabled(effective);
        QSettings().setValue(QStringLiteral("privacy/adblockEnabled"), enabled);
        if (adBlockAction_ && effective != enabled) {
            adBlockAction_->blockSignals(true);
            adBlockAction_->setChecked(effective);
            adBlockAction_->blockSignals(false);
        }
    });
    refreshAdBlockRules();

    navigationToolbar_ = addToolBar(QString());
    navigationToolbar_->setMovable(false);
    navigationToolbar_->addWidget(backButton_);
    navigationToolbar_->addWidget(forwardButton_);
    navigationToolbar_->addWidget(address_);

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
    reloadAction_ = new QAction(this);
    connect(reloadAction_, &QAction::triggered, this, [this] {
        const int index = currentIndex();
        if (index >= 0) views_[static_cast<size_t>(index)]->reload();
    });
    navigationToolbar_->addAction(reloadAction_);

    newTabAction_ = new QAction(this);
    newTabAction_->setShortcut(QKeySequence::AddTab);
    addAction(newTabAction_);
    connect(newTabAction_, &QAction::triggered, this, [this] { addTab(); });

    closeTabAction_ = new QAction(this);
    closeTabAction_->setShortcut(QKeySequence::Close);
    addAction(closeTabAction_);
    connect(closeTabAction_, &QAction::triggered, this, &MainWindow::closeCurrentTab);

    languageMenu_ = menuBar()->addMenu(QString());
    refreshLanguageMenu();
    const QSettings languageSettings;
    const QString savedPackage = languageSettings.value(
        QStringLiteral("ui/languagePackage")).toString();
    if (!savedPackage.isEmpty()) {
        if (!setLanguagePackage(savedPackage))
            setLanguage(QStringLiteral("en"));
    } else if (languageSettings.value(QStringLiteral("ui/language"),
                                      QStringLiteral("en")).toString()
               == QStringLiteral("cs-CZ")) {
        setLanguage(QStringLiteral("cs-CZ"));
    }

    retranslateUi();
    addTab();
}

MainWindow::~MainWindow()
{
    if (externalTranslator_)
        QCoreApplication::removeTranslator(externalTranslator_.get());
    QCoreApplication::removeTranslator(&translator_);
}

void MainWindow::setLanguage(const QString &locale)
{
    if (externalTranslator_)
        QCoreApplication::removeTranslator(externalTranslator_.get());
    QCoreApplication::removeTranslator(&translator_);

    if (locale == QStringLiteral("cs-CZ")) {
        if (translator_.isEmpty()
            && !translator_.load(QStringLiteral(":/i18n/lightbrowser_cs_CZ.qm"))) {
            QMessageBox::warning(this, tr("Language"), tr("The Czech translation could not be loaded."));
            return;
        }
        QCoreApplication::installTranslator(&translator_);
    }

    QSettings settings;
    settings.setValue(QStringLiteral("ui/language"), locale);
    settings.remove(QStringLiteral("ui/languagePackage"));
    refreshLanguageMenu();
    retranslateUi();
}

bool MainWindow::setLanguagePackage(const QString &packageId)
{
    if (!extensionService_)
        return false;

    const ManagedExtensionPackage *selected = nullptr;
    for (const ManagedExtensionPackage &entry :
         extensionService_->registry().languages().packages()) {
        if (entry.package.id == packageId && entry.enabled) {
            selected = &entry;
            break;
        }
    }
    if (!selected)
        return false;

    auto candidate = std::make_unique<QTranslator>();
    if (!candidate->load(selected->package.catalogue)) {
        QMessageBox::warning(this, tr("Language"),
                             tr("The selected language catalogue could not be loaded."));
        return false;
    }

    if (externalTranslator_)
        QCoreApplication::removeTranslator(externalTranslator_.get());
    QCoreApplication::removeTranslator(&translator_);
    externalTranslator_ = std::move(candidate);
    QCoreApplication::installTranslator(externalTranslator_.get());

    QSettings settings;
    settings.setValue(QStringLiteral("ui/language"), selected->package.locale);
    settings.setValue(QStringLiteral("ui/languagePackage"), packageId);
    refreshLanguageMenu();
    retranslateUi();
    return true;
}

void MainWindow::refreshLanguageMenu()
{
    if (!languageMenu_)
        return;

    if (languageGroup_)
        delete languageGroup_;
    languageMenu_->clear();
    languagePackageActions_.clear();
    languageGroup_ = new QActionGroup(languageMenu_);
    languageGroup_->setExclusive(true);

    englishAction_ = languageMenu_->addAction(QString());
    englishAction_->setCheckable(true);
    languageGroup_->addAction(englishAction_);
    connect(englishAction_, &QAction::triggered, this, [this] {
        setLanguage(QStringLiteral("en"));
    });

    czechAction_ = languageMenu_->addAction(QString());
    czechAction_->setCheckable(true);
    languageGroup_->addAction(czechAction_);
    connect(czechAction_, &QAction::triggered, this, [this] {
        setLanguage(QStringLiteral("cs-CZ"));
    });

    if (extensionService_) {
        const auto &packages = extensionService_->registry().languages().packages();
        bool hasEnabledPackages = false;
        for (const ManagedExtensionPackage &entry : packages)
            hasEnabledPackages = hasEnabledPackages || entry.enabled;
        if (hasEnabledPackages)
            languageMenu_->addSeparator();

        for (const ManagedExtensionPackage &entry : packages) {
            if (!entry.enabled)
                continue;
            QAction *action = languageMenu_->addAction(
                QStringLiteral("%1 (%2)").arg(entry.package.name, entry.package.locale));
            action->setCheckable(true);
            languageGroup_->addAction(action);
            languagePackageActions_.insert(entry.package.id, action);
            const QString packageId = entry.package.id;
            connect(action, &QAction::triggered, this, [this, packageId] {
                setLanguagePackage(packageId);
            });
        }
    }

    const QSettings settings;
    const QString selectedPackage =
        settings.value(QStringLiteral("ui/languagePackage")).toString();
    const QString locale =
        settings.value(QStringLiteral("ui/language"), QStringLiteral("en")).toString();
    if (!selectedPackage.isEmpty() && languagePackageActions_.contains(selectedPackage))
        languagePackageActions_.value(selectedPackage)->setChecked(true);
    else if (locale == QStringLiteral("cs-CZ"))
        czechAction_->setChecked(true);
    else
        englishAction_->setChecked(true);
}

void MainWindow::retranslateUi()
{
    setWindowTitle(tr("LightBrowser"));
    if (extensionsMenu_)
        extensionsMenu_->setTitle(tr("Extensions"));
    if (manageExtensionsAction_)
        manageExtensionsAction_->setText(tr("Manage extensions..."));
    if (navigationToolbar_)
        navigationToolbar_->setWindowTitle(tr("Navigation"));
    backButton_->setText(tr("Back"));
    forwardButton_->setText(tr("Forward"));
    if (reloadAction_)
        reloadAction_->setText(tr("Reload"));
    if (newTabAction_)
        newTabAction_->setText(tr("New tab"));
    if (closeTabAction_)
        closeTabAction_->setText(tr("Close tab"));
    if (languageMenu_)
        languageMenu_->setTitle(tr("Language"));
    if (privacyMenu_)
        privacyMenu_->setTitle(tr("Privacy"));
    if (adBlockAction_) {
        adBlockAction_->setText(tr("Block ads"));
        adBlockAction_->setToolTip(
            adBlockInterceptor_ && adBlockInterceptor_->isEnabled()
                ? tr("Ad blocking is enabled.")
                : tr("Enable an AdBlock data package to use this feature."));
    }
    if (englishAction_) {
        englishAction_->setText(tr("English"));
        const QSettings settings;
        englishAction_->setChecked(
            settings.value(QStringLiteral("ui/languagePackage")).toString().isEmpty()
            && settings.value(QStringLiteral("ui/language"), QStringLiteral("en")).toString()
                   != QStringLiteral("cs-CZ"));
    }
    for (int i = 0; i < tabs_->count(); ++i) {
        if (tabs_->tabText(i) == QStringLiteral("New tab")
            || tabs_->tabText(i) == QStringLiteral("Nová karta"))
            tabs_->setTabText(i, tr("New tab"));
    }
    if (czechAction_) {
        czechAction_->setText(tr("Czech"));
        const QSettings settings;
        czechAction_->setChecked(
            settings.value(QStringLiteral("ui/languagePackage")).toString().isEmpty()
            && settings.value(QStringLiteral("ui/language"), QStringLiteral("en")).toString()
                          == QStringLiteral("cs-CZ"));
    }
    if (languageMenu_) {
        const QString selectedPackage = QSettings().value(
            QStringLiteral("ui/languagePackage")).toString();
        for (auto it = languagePackageActions_.cbegin();
             it != languagePackageActions_.cend(); ++it)
            it.value()->setChecked(it.key() == selectedPackage);
    }
}

bool MainWindow::refreshAdBlockRules()
{
    if (!adBlockInterceptor_ || !extensionService_)
        return false;

    QStringList filterFiles;
    const auto &packages = extensionService_->registry().passivePackages().packages();
    for (const ManagedExtensionPackage &entry : packages) {
        if (!entry.enabled)
            continue;
        if (entry.package.id != QStringLiteral("adblock")
            && !entry.package.id.startsWith(QStringLiteral("adblock-")))
            continue;
        QJsonObject manifest;
        QString validationError;
        if (!ExtensionManifestValidator::validatePackage(
                entry.package.path, QStringLiteral("passive"),
                &validationError, &manifest)) {
            qWarning() << "LightBrowser: skipping invalid AdBlock data package"
                       << entry.package.id << validationError;
            continue;
        }
        const QJsonArray resources = manifest.value(QStringLiteral("resources")).toArray();
        for (const QJsonValue &resource : resources) {
            if (!resource.isString())
                continue;
            const QString relativePath = resource.toString();
            if (!relativePath.endsWith(QStringLiteral(".txt"), Qt::CaseInsensitive))
                continue;
            const QFileInfo fileInfo(QDir(entry.package.path).filePath(relativePath));
            if (fileInfo.isSymLink() || !fileInfo.isFile()
                || fileInfo.canonicalFilePath().isEmpty())
                continue;
            filterFiles.append(fileInfo.canonicalFilePath());
        }
    }

    QString error;
    if (!adBlockInterceptor_->loadFilterLists(filterFiles, &error)) {
        qWarning() << "LightBrowser: could not load AdBlock rules:" << error;
        adBlockInterceptor_->setEnabled(false);
        if (adBlockAction_) {
            adBlockAction_->blockSignals(true);
            adBlockAction_->setChecked(false);
            adBlockAction_->blockSignals(false);
        }
        return false;
    }

    const bool requested = QSettings().value(
        QStringLiteral("privacy/adblockEnabled"), false).toBool();
    const bool effective = requested && adBlockInterceptor_->hasRules();
    adBlockInterceptor_->setEnabled(effective);
    if (adBlockAction_) {
        adBlockAction_->blockSignals(true);
        adBlockAction_->setChecked(effective);
        adBlockAction_->blockSignals(false);
        adBlockAction_->setToolTip(
            effective ? tr("Ad blocking is enabled.")
                      : tr("Enable an AdBlock data package to use this feature."));
    }
    return effective;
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
    tabs_->addTab(tr("New tab"));

    AbstractWebView *raw = views_.back().get();
    connect(raw, &AbstractWebView::titleChanged, this, [this, raw](const QString &title) {
        for (size_t i = 0; i < views_.size(); ++i) {
            if (views_[i].get() == raw) {
                tabs_->setTabText(static_cast<int>(i), title.isEmpty() ? tr("New tab") : title);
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

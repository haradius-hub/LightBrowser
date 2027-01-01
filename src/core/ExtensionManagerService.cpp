// SPDX-License-Identifier: GPL-3.0-or-later
#include "ExtensionManagerService.h"

#include "ExtensionLoader.h"

#include <QDir>
#include <QFileInfo>
#include <QPair>
#include <QSettings>

#include <utility>

ExtensionManagerService::ExtensionManagerService(QString extensionsRoot,
                                                 QString settingsFile)
    : extensionsRoot_(std::move(extensionsRoot)),
      settingsFile_(std::move(settingsFile))
{
}

bool ExtensionManagerService::initialize()
{
    if (initialized_)
        return true;

    QFileInfo rootInfo(extensionsRoot_);
    if (rootInfo.isSymLink()) {
        errors_.append(QStringLiteral("Extensions directory must not be a symbolic link"));
        return false;
    }
    if (!rootInfo.exists() && !QDir().mkpath(extensionsRoot_)) {
        errors_.append(QStringLiteral("Could not create extensions directory: %1")
                           .arg(extensionsRoot_));
        return false;
    }

    rootInfo.setFile(extensionsRoot_);
    if (!rootInfo.isDir() || rootInfo.canonicalFilePath().isEmpty()) {
        errors_.append(QStringLiteral("Extensions path is not a valid directory"));
        return false;
    }

    if (settingsFile_.isEmpty())
        settings_ = std::make_unique<QSettings>();
    else
        settings_ = std::make_unique<QSettings>(settingsFile_, QSettings::IniFormat);

    const ExtensionDiscoveryResult discovery =
        ExtensionLoader::discoverPackages(rootInfo.canonicalFilePath());
    const ExtensionManagerDispatchResult dispatch = registry_.dispatch(discovery);
    errors_ = dispatch.errors;

    const auto restore = [this](ExtensionPackageManager &manager) {
        QString error;
        if (!manager.loadEnabledState(*settings_, &error))
            errors_.append(error);
    };
    restore(registry_.languages());
    restore(registry_.passivePackages());
    restore(registry_.themes());
    restore(registry_.activeExtensions());

    if (settings_->status() != QSettings::NoError)
        errors_.append(QStringLiteral("Could not read extension settings"));

    initialized_ = true;
    return true;
}

ExtensionPackageManager *ExtensionManagerService::managerForCategory(
    const QString &category)
{
    if (category == QStringLiteral("language"))
        return &registry_.languages();
    if (category == QStringLiteral("passive"))
        return &registry_.passivePackages();
    if (category == QStringLiteral("theme"))
        return &registry_.themes();
    if (category == QStringLiteral("active"))
        return &registry_.activeExtensions();
    return nullptr;
}

bool ExtensionManagerService::setEnabled(const QString &category,
                                         const QString &id, bool enabled,
                                         QString *error)
{
    if (!initialized_ || !settings_) {
        if (error)
            *error = QStringLiteral("Extension service is not initialized");
        return false;
    }

    ExtensionPackageManager *manager = managerForCategory(category);
    if (!manager) {
        if (error)
            *error = QStringLiteral("Unknown extension category: %1").arg(category);
        return false;
    }

    QList<QPair<QString, bool>> previousStates;
    for (const ManagedExtensionPackage &entry : manager->packages())
        previousStates.append(qMakePair(entry.package.id, entry.enabled));

    if (!manager->setEnabled(id, enabled, error))
        return false;
    if (manager->saveEnabledState(*settings_, error))
        return true;

    // Keep the live UI state consistent if the settings backend rejects a write.
    for (const auto &previous : previousStates)
        manager->setEnabled(previous.first, previous.second);
    return false;
}

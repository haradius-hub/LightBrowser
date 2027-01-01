// SPDX-License-Identifier: GPL-3.0-or-later
#include "ExtensionManagerService.h"

#include "ExtensionLoader.h"
#include "ExtensionManifestValidator.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFileInfo>
#include <QPair>
#include <QSettings>
#include <QTemporaryDir>

#include <utility>


namespace
{
constexpr qint64 MaxPackageBytes = 100 * 1024 * 1024;
constexpr int MaxPackageFiles = 10000;

bool copyPackageContents(const QString &sourcePath, const QString &destinationPath,
                         qint64 &totalBytes, int &entryCount, QString *error,
                         int depth = 0)
{
    if (depth > 32) {
        if (error)
            *error = QStringLiteral("Package directory nesting exceeds 32 levels");
        return false;
    }

    const QFileInfoList entries = QDir(sourcePath).entryInfoList(
        QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System,
        QDir::Name);
    for (const QFileInfo &entry : entries) {
        if (++entryCount > MaxPackageFiles) {
            if (error)
                *error = QStringLiteral("Package exceeds the import entry-count limit");
            return false;
        }
        if (entry.isSymLink()) {
            if (error)
                *error = QStringLiteral("Package contains a symbolic link: %1")
                             .arg(entry.fileName());
            return false;
        }

        const QString destination =
            QDir(destinationPath).filePath(entry.fileName());
        if (entry.isDir()) {
            if (!QDir().mkpath(destination)) {
                if (error)
                    *error = QStringLiteral("Could not create package directory: %1")
                                 .arg(entry.fileName());
                return false;
            }
            if (!copyPackageContents(entry.filePath(), destination,
                                     totalBytes, entryCount, error, depth + 1))
                return false;
            continue;
        }

        if (!entry.isFile()) {
            if (error)
                *error = QStringLiteral("Package contains an unsupported filesystem entry: %1")
                             .arg(entry.fileName());
            return false;
        }
        if (entry.size() < 0 || totalBytes > MaxPackageBytes - entry.size()) {
            if (error)
                *error = QStringLiteral("Package exceeds the 100 MiB import size limit");
            return false;
        }
        totalBytes += entry.size();
        if (!QFile::copy(entry.filePath(), destination)) {
            if (error)
                *error = QStringLiteral("Could not copy package file: %1")
                             .arg(entry.fileName());
            return false;
        }
    }
    return true;
}
} // namespace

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
    // Use the canonical root for every subsequent install/remove operation.
    extensionsRoot_ = rootInfo.canonicalFilePath();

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

bool ExtensionManagerService::installPackage(const QString &sourceDirectory,
                                              QString *error)
{
    const auto failInstall = [error](const QString &message) {
        if (error)
            *error = message;
        return false;
    };
    if (!initialized_)
        return failInstall(QStringLiteral("Extension service is not initialized"));

    const QFileInfo sourceInfo(sourceDirectory);
    const QString sourcePath = sourceInfo.canonicalFilePath();
    if (sourceInfo.isSymLink() || !sourceInfo.isDir() || sourcePath.isEmpty())
        return failInstall(QStringLiteral("Selected package directory is invalid"));

    const QString manifestPath = QDir(sourcePath).filePath(QStringLiteral("manifest.json"));
    const QString languageMetadataPath = QDir(sourcePath).filePath(QStringLiteral("metadata.json"));
    const QFileInfo manifestInfo(manifestPath);
    const QFileInfo languageMetadataInfo(languageMetadataPath);
    const bool hasManifest = manifestInfo.exists();
    const bool hasLanguageMetadata = languageMetadataInfo.exists();
    if (hasManifest == hasLanguageMetadata)
        return failInstall(QStringLiteral("Package must contain exactly one supported metadata file"));

    QString category;
    ExtensionPackageInfo sourcePackage;
    QJsonObject validatedManifest;
    QString validationError;
    if (hasLanguageMetadata) {
        category = QStringLiteral("language");
        if (!ExtensionLoader::validateLanguagePackage(sourcePath, &sourcePackage,
                                                       &validationError))
            return failInstall(validationError);
    } else {
        QFile sourceManifest(manifestPath);
        if (manifestInfo.isSymLink() || !sourceManifest.open(QIODevice::ReadOnly))
            return failInstall(QStringLiteral("Cannot open package manifest.json"));
        if (sourceManifest.size() > 64 * 1024)
            return failInstall(QStringLiteral("manifest.json exceeds 64 KiB"));
        const QJsonDocument sourceDocument = QJsonDocument::fromJson(sourceManifest.readAll());
        if (!sourceDocument.isObject())
            return failInstall(QStringLiteral("Package manifest is not a valid JSON object"));

        const QJsonObject manifest = sourceDocument.object();
        category = manifest.value(QStringLiteral("type")).toString();
        if (category == QStringLiteral("language"))
            return failInstall(QStringLiteral("Language packages must use passive metadata.json"));
        if (!ExtensionManifestValidator::validatePackage(
                sourcePath, category, &validationError, &validatedManifest))
            return failInstall(validationError);
        sourcePackage.id = validatedManifest.value(QStringLiteral("id")).toString();
        sourcePackage.name = validatedManifest.value(QStringLiteral("name")).toString();
        sourcePackage.version = validatedManifest.value(QStringLiteral("version")).toString();
        sourcePackage.type = category;
        const QJsonArray permissions =
            validatedManifest.value(QStringLiteral("permissions")).toArray();
        for (const QJsonValue &permission : permissions)
            sourcePackage.permissions.append(permission.toString());
    }

    ExtensionPackageManager *manager = managerForCategory(category);
    if (!manager)
        return failInstall(QStringLiteral("Package declares an unsupported category"));
    const QString id = sourcePackage.id;
    if (manager->contains(id))
        return failInstall(QStringLiteral("Package is already installed: %1").arg(id));

    const QString categoryPath = QDir(extensionsRoot_).filePath(category);
    const QFileInfo categoryInfo(categoryPath);
    if (categoryInfo.isSymLink())
        return failInstall(QStringLiteral("Package category directory must not be a symbolic link"));
    if (!categoryInfo.exists() && !QDir().mkpath(categoryPath))
        return failInstall(QStringLiteral("Could not create package category directory"));
    if (!QFileInfo(categoryPath).isDir())
        return failInstall(QStringLiteral("Package category path is not a directory"));

    QTemporaryDir staging(QDir(categoryPath).filePath(
        QStringLiteral(".lightbrowser-install-XXXXXX")));
    if (!staging.isValid())
        return failInstall(QStringLiteral("Could not create a temporary installation directory"));

    qint64 totalBytes = 0;
    int entryCount = 0;
    if (!copyPackageContents(sourcePath, staging.path(), totalBytes, entryCount,
                             &validationError))
        return failInstall(validationError);

    ExtensionPackageInfo stagedPackage;
    if (category == QStringLiteral("language")) {
        if (!ExtensionLoader::validateLanguagePackage(staging.path(), &stagedPackage,
                                                       &validationError))
            return failInstall(QStringLiteral("Imported language package failed re-validation: %1")
                                   .arg(validationError));
    } else {
        QJsonObject stagedManifest;
        if (!ExtensionManifestValidator::validatePackage(
                staging.path(), category, &validationError, &stagedManifest))
            return failInstall(QStringLiteral("Imported package failed re-validation: %1")
                                   .arg(validationError));
        stagedPackage.id = stagedManifest.value(QStringLiteral("id")).toString();
        stagedPackage.name = stagedManifest.value(QStringLiteral("name")).toString();
        stagedPackage.version = stagedManifest.value(QStringLiteral("version")).toString();
        stagedPackage.type = category;
        for (const QJsonValue &permission :
             stagedManifest.value(QStringLiteral("permissions")).toArray())
            stagedPackage.permissions.append(permission.toString());
    }

    if (category == QStringLiteral("language"))
        stagedPackage.id = id; // Language package identity is its containing directory name.
    if (stagedPackage.id != id || stagedPackage.type != category)
        return failInstall(QStringLiteral("Package identity changed during import"));

    const QString destinationPath = QDir(categoryPath).filePath(id);
    const QFileInfo destinationInfo(destinationPath);
    if (destinationInfo.exists() || destinationInfo.isSymLink())
        return failInstall(QStringLiteral("An installation directory already exists for package: %1")
                               .arg(id));

    // A package ID may have stale preferences from an older installation.
    // Always persist the safe disabled default before making the package visible.
    settings_->beginGroup(QStringLiteral("extensions/%1").arg(category));
    settings_->setValue(id, false);
    settings_->endGroup();
    settings_->sync();
    if (settings_->status() != QSettings::NoError)
        return failInstall(QStringLiteral("Could not persist the disabled-by-default installation state"));

    const QString stagingName = QFileInfo(staging.path()).fileName();
    if (!QDir(categoryPath).rename(stagingName, id))
        return failInstall(QStringLiteral("Could not atomically place the validated package"));

    stagedPackage.path = QFileInfo(destinationPath).canonicalFilePath();
    if (category == QStringLiteral("language")) {
        const QString catalogueName = QFileInfo(stagedPackage.catalogue).fileName();
        stagedPackage.catalogue = QDir(stagedPackage.path).filePath(catalogueName);
    }

    if (!manager->addPackage(stagedPackage, &validationError)) {
        QDir(destinationPath).removeRecursively();
        return failInstall(validationError);
    }

    if (error)
        error->clear();
    return true;
}

bool ExtensionManagerService::uninstallPackage(const QString &category,
                                                const QString &id,
                                                QString *error)
{
    const auto failUninstall = [error](const QString &message) {
        if (error)
            *error = message;
        return false;
    };
    if (!initialized_ || !settings_)
        return failUninstall(QStringLiteral("Extension service is not initialized"));

    ExtensionPackageManager *manager = managerForCategory(category);
    if (!manager)
        return failUninstall(QStringLiteral("Unknown extension category: %1").arg(category));

    const ManagedExtensionPackage *selected = nullptr;
    for (const ManagedExtensionPackage &entry : manager->packages()) {
        if (entry.package.id == id) {
            selected = &entry;
            break;
        }
    }
    if (!selected)
        return failUninstall(QStringLiteral("Unknown package id: %1").arg(id));
    if (selected->enabled || selected->executionEnabled)
        return failUninstall(QStringLiteral("Disable the package before uninstalling it"));

    const QString categoryPath = QDir(extensionsRoot_).filePath(category);
    const QFileInfo categoryInfo(categoryPath);
    if (categoryInfo.isSymLink() || !categoryInfo.isDir()
        || categoryInfo.canonicalFilePath().isEmpty())
        return failUninstall(QStringLiteral("Package category directory is invalid"));

    const QString packagePath = QDir(categoryPath).filePath(id);
    const QFileInfo packageInfo(packagePath);
    if (packageInfo.isSymLink() || !packageInfo.isDir()
        || packageInfo.canonicalFilePath().isEmpty())
        return failUninstall(QStringLiteral("Package directory is missing or unsafe"));

    const QString canonicalCategory = QDir::cleanPath(categoryInfo.canonicalFilePath());
    const QString canonicalPackage = QDir::cleanPath(packageInfo.canonicalFilePath());
    const QString expectedPackage = QDir::cleanPath(QDir(canonicalCategory).filePath(id));
    if (canonicalPackage != expectedPackage
        || QFileInfo(canonicalPackage).fileName() != id
        || QFileInfo(canonicalPackage).dir().canonicalPath() != canonicalCategory)
        return failUninstall(QStringLiteral("Package path is outside its expected category directory"));

    // Remove the persisted preference first so a removed package cannot leave
    // behind a stale activation request that would affect a later reinstall.
    settings_->beginGroup(QStringLiteral("extensions/%1").arg(category));
    settings_->remove(id);
    settings_->endGroup();
    settings_->sync();
    if (settings_->status() != QSettings::NoError) {
        settings_->beginGroup(QStringLiteral("extensions/%1").arg(category));
        settings_->setValue(id, false);
        settings_->endGroup();
        settings_->sync();
        return failUninstall(QStringLiteral("Could not clear the package activation setting"));
    }

    if (!QDir(packagePath).removeRecursively()) {
        settings_->beginGroup(QStringLiteral("extensions/%1").arg(category));
        settings_->setValue(id, false);
        settings_->endGroup();
        settings_->sync();
        return failUninstall(QStringLiteral("Could not remove the package directory"));
    }

    QString managerError;
    if (!manager->removePackage(id, &managerError))
        return failUninstall(QStringLiteral("Package files were removed, but manager state could not be updated: %1")
                                 .arg(managerError));

    if (error)
        error->clear();
    return true;
}

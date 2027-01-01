// SPDX-License-Identifier: GPL-3.0-or-later
#include "ExtensionPackageManagers.h"

bool ExtensionPackageManager::addPackage(const ExtensionPackageInfo &package,
                                         QString *error)
{
    if (package.type != category()) {
        if (error)
            *error = QStringLiteral("Package type '%1' cannot be managed by '%2'")
                         .arg(package.type, category());
        return false;
    }
    if (package.id.trimmed().isEmpty()) {
        if (error)
            *error = QStringLiteral("Package id is empty");
        return false;
    }
    if (contains(package.id)) {
        if (error)
            *error = QStringLiteral("Duplicate package id: %1").arg(package.id);
        return false;
    }

    m_packages.append(ManagedExtensionPackage{package, false, false});
    if (error)
        error->clear();
    return true;
}

bool ExtensionPackageManager::setEnabled(const QString &id, bool enabled,
                                         QString *error)
{
    for (ManagedExtensionPackage &entry : m_packages) {
        if (entry.package.id != id)
            continue;

        if (enabled && exclusiveSelection()) {
            for (ManagedExtensionPackage &other : m_packages)
                other.enabled = false;
        }
        entry.enabled = enabled;
        if (!enabled)
            entry.executionEnabled = false;
        if (error)
            error->clear();
        return true;
    }

    if (error)
        *error = QStringLiteral("Unknown package id: %1").arg(id);
    return false;
}

bool ExtensionPackageManager::loadEnabledState(QSettings &settings, QString *error)
{
    settings.beginGroup(QStringLiteral("extensions/%1").arg(category()));
    for (const ManagedExtensionPackage &entry : m_packages) {
        const bool enabled = settings.value(entry.package.id, false).toBool();
        QString localError;
        if (!setEnabled(entry.package.id, enabled, &localError)) {
            settings.endGroup();
            if (error)
                *error = localError;
            return false;
        }
    }
    settings.endGroup();
    if (error)
        error->clear();
    return true;
}

bool ExtensionPackageManager::saveEnabledState(QSettings &settings, QString *error) const
{
    settings.beginGroup(QStringLiteral("extensions/%1").arg(category()));
    settings.remove(QString());
    for (const ManagedExtensionPackage &entry : m_packages)
        settings.setValue(entry.package.id, entry.enabled);
    settings.endGroup();
    settings.sync();

    if (settings.status() != QSettings::NoError) {
        if (error)
            *error = QStringLiteral("Could not persist package activation state");
        return false;
    }
    if (error)
        error->clear();
    return true;
}

bool ExtensionPackageManager::contains(const QString &id) const
{
    for (const ManagedExtensionPackage &entry : m_packages) {
        if (entry.package.id == id)
            return true;
    }
    return false;
}

ExtensionManagerDispatchResult ExtensionManagerRegistry::dispatch(
    const ExtensionDiscoveryResult &discovery)
{
    ExtensionManagerDispatchResult result;
    result.errors = discovery.errors;

    for (const ExtensionPackageInfo &package : discovery.packages) {
        ExtensionPackageManager *manager = nullptr;
        if (package.type == QStringLiteral("language"))
            manager = &m_languages;
        else if (package.type == QStringLiteral("passive"))
            manager = &m_passive;
        else if (package.type == QStringLiteral("theme"))
            manager = &m_themes;
        else if (package.type == QStringLiteral("active"))
            manager = &m_active;

        if (!manager) {
            result.errors.append(QStringLiteral("%1: unsupported package category")
                                     .arg(package.id));
            continue;
        }

        QString error;
        if (!manager->addPackage(package, &error)) {
            result.errors.append(QStringLiteral("%1: %2").arg(package.id, error));
            continue;
        }
        ++result.accepted;
    }

    return result;
}

bool ExtensionPackageManager::removePackage(const QString &id, QString *error)
{
    for (auto it = m_packages.begin(); it != m_packages.end(); ++it) {
        if (it->package.id != id)
            continue;
        if (it->enabled || it->executionEnabled) {
            if (error)
                *error = QStringLiteral("Disable the package before removing it");
            return false;
        }
        m_packages.erase(it);
        if (error)
            error->clear();
        return true;
    }

    if (error)
        *error = QStringLiteral("Unknown package id: %1").arg(id);
    return false;
}

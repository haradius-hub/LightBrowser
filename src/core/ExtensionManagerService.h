// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "ExtensionPackageManagers.h"

#include <memory>

class QSettings;

class ExtensionManagerService
{
public:
    explicit ExtensionManagerService(QString extensionsRoot,
                                     QString settingsFile = QString());

    // Creates the user extension directory if needed, discovers only
    // validated packages, then restores user-selected activation state.
    // Active extension code is never executed by this service.
    bool initialize();

    bool setEnabled(const QString &category, const QString &id, bool enabled,
                    QString *error = nullptr);

    // Imports a package directory after validation. The imported package is
    // always disabled and active extension code remains non-executable.
    bool installPackage(const QString &sourceDirectory, QString *error = nullptr);
    bool uninstallPackage(const QString &category, const QString &id,
                          QString *error = nullptr);

    const ExtensionManagerRegistry &registry() const { return registry_; }
    const QStringList &errors() const { return errors_; }
    QString extensionsRoot() const { return extensionsRoot_; }

private:
    ExtensionPackageManager *managerForCategory(const QString &category);

    QString extensionsRoot_;
    QString settingsFile_;
    std::unique_ptr<QSettings> settings_;
    ExtensionManagerRegistry registry_;
    QStringList errors_;
    bool initialized_ = false;
};

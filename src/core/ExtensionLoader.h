// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QList>
#include <QString>
#include <QStringList>

struct ExtensionPackageInfo
{
    QString id;
    QString name;
    QString version;
    QString type;
    QString path;
    QStringList permissions;
    QString locale;
    QString catalogue;
};

struct ExtensionDiscoveryResult
{
    QList<ExtensionPackageInfo> packages;
    QStringList errors;
};

class ExtensionLoader
{
public:
    // Discovers and validates packages. It never executes extension code.
    static ExtensionDiscoveryResult discoverPackages(const QString &extensionsRoot);

    // Validates the passive metadata format used by language packages.
    static bool validateLanguagePackage(const QString &packagePath,
                                        ExtensionPackageInfo *package,
                                        QString *error = nullptr);
};

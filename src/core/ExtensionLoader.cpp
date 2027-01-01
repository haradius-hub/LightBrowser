// SPDX-License-Identifier: GPL-3.0-or-later
#include "ExtensionLoader.h"

#include "ExtensionManifestValidator.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonObject>
#include <QSet>

ExtensionDiscoveryResult ExtensionLoader::discoverPackages(const QString &extensionsRoot)
{
    ExtensionDiscoveryResult result;
    const QFileInfo rootInfo(extensionsRoot);
    const QString root = rootInfo.canonicalFilePath();
    if (root.isEmpty() || !rootInfo.isDir() || rootInfo.isSymLink()) {
        result.errors.append(QStringLiteral("Extensions root is missing, invalid, or a symbolic link"));
        return result;
    }

    const QStringList categories{
        QStringLiteral("language"), QStringLiteral("passive"),
        QStringLiteral("active"), QStringLiteral("theme")
    };
    QSet<QString> discoveredIds;

    for (const QString &category : categories) {
        const QString categoryPath = QDir(root).filePath(category);
        const QFileInfo categoryInfo(categoryPath);
        if (categoryInfo.isSymLink()) {
            result.errors.append(QStringLiteral("Symbolic-link category directory rejected: %1").arg(category));
            continue;
        }
        if (!categoryInfo.exists())
            continue;
        if (!categoryInfo.isDir()) {
            result.errors.append(QStringLiteral("Invalid category directory: %1").arg(category));
            continue;
        }

        const QString canonicalCategory = categoryInfo.canonicalFilePath();
        QDir categoryDir(canonicalCategory);
        const QFileInfoList entries = categoryDir.entryInfoList(
            QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden, QDir::Name);

        for (const QFileInfo &entry : entries) {
            if (entry.isSymLink()) {
                result.errors.append(QStringLiteral("Symbolic-link package rejected: %1").arg(entry.filePath()));
                continue;
            }

            QString validationError;
            QJsonObject manifest;
            if (!ExtensionManifestValidator::validatePackage(
                    entry.filePath(), category, &validationError, &manifest)) {
                result.errors.append(QStringLiteral("%1: %2")
                                     .arg(entry.filePath(), validationError));
                continue;
            }
            ExtensionPackageInfo package;
            package.id = manifest.value(QStringLiteral("id")).toString();
            package.name = manifest.value(QStringLiteral("name")).toString();
            package.version = manifest.value(QStringLiteral("version")).toString();
            package.type = category;
            package.path = entry.canonicalFilePath();

            if (discoveredIds.contains(package.id)) {
                result.errors.append(QStringLiteral("Duplicate extension package id: %1").arg(package.id));
                continue;
            }
            discoveredIds.insert(package.id);

            const QJsonArray permissions = manifest.value(QStringLiteral("permissions")).toArray();
            for (const QJsonValue &permission : permissions)
                package.permissions.append(permission.toString());

            result.packages.append(package);
        }
    }

    return result;
}

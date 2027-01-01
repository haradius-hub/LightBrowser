// SPDX-License-Identifier: GPL-3.0-or-later
#include "ExtensionLoader.h"

#include "ExtensionManifestValidator.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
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
        if (!categoryInfo.exists())
            continue;
        if (categoryInfo.isSymLink() || !categoryInfo.isDir()) {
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
            if (!ExtensionManifestValidator::validatePackage(
                    entry.filePath(), category, &validationError)) {
                result.errors.append(QStringLiteral("%1: %2")
                                     .arg(entry.filePath(), validationError));
                continue;
            }

            QFile manifestFile(QDir(entry.filePath()).filePath(QStringLiteral("manifest.json")));
            if (!manifestFile.open(QIODevice::ReadOnly)) {
                result.errors.append(QStringLiteral("%1: cannot reopen validated manifest")
                                     .arg(entry.filePath()));
                continue;
            }
            const QJsonDocument document = QJsonDocument::fromJson(manifestFile.readAll());
            if (!document.isObject()) {
                result.errors.append(QStringLiteral("%1: manifest changed or became unreadable")
                                     .arg(entry.filePath()));
                continue;
            }

            const QJsonObject manifest = document.object();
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

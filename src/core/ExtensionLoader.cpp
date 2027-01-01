// SPDX-License-Identifier: GPL-3.0-or-later
#include "ExtensionLoader.h"

#include "ExtensionManifestValidator.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QFile>
#include <QRegularExpression>
#include <QSet>

bool ExtensionLoader::validateLanguagePackage(const QString &packagePath,
                                                   ExtensionPackageInfo *package,
                                                   QString *error)
{
    const auto fail = [error](const QString &message) {
        if (error)
            *error = message;
        return false;
    };
    if (!package)
        return fail(QStringLiteral("Language package output is missing"));

    const QFileInfo packageInfo(packagePath);
    const QString canonicalPackage = packageInfo.canonicalFilePath();
    if (canonicalPackage.isEmpty() || !packageInfo.isDir() || packageInfo.isSymLink())
        return fail(QStringLiteral("Language package directory is missing or unsafe"));

    const QString metadataPath = QDir(canonicalPackage).filePath(QStringLiteral("metadata.json"));
    QFile metadataFile(metadataPath);
    if (QFileInfo(metadataPath).isSymLink() || !metadataFile.open(QIODevice::ReadOnly)
        || metadataFile.size() > 16 * 1024)
        return fail(QStringLiteral("Missing, unsafe, or oversized metadata.json"));

    const QByteArray metadataBytes = metadataFile.readAll();
    const QJsonDocument metadataDocument = QJsonDocument::fromJson(metadataBytes);
    if (!metadataDocument.isObject())
        return fail(QStringLiteral("metadata.json is not a JSON object"));

    const QJsonObject metadata = metadataDocument.object();
    const QString locale = metadata.value(QStringLiteral("locale")).toString();
    const QString catalogue = metadata.value(QStringLiteral("catalogue")).toString();
    const QRegularExpression localeRegex(QStringLiteral("^[a-z]{2,3}(-[A-Z]{2})?$"));
    const QFileInfo catalogueInfo(QDir(canonicalPackage).filePath(catalogue));
    const QString canonicalCatalogue = catalogueInfo.canonicalFilePath();
    const QString expectedCatalogue =
        QDir::cleanPath(QDir(canonicalPackage).filePath(catalogue));
    const bool safeCatalogueName = !catalogue.isEmpty()
        && QFileInfo(catalogue).fileName() == catalogue
        && !catalogue.contains(QLatin1Char('/'))
        && !catalogue.contains(QLatin1Char('\\'))
        && catalogue.endsWith(QStringLiteral(".qm"), Qt::CaseInsensitive);
    const bool safeCatalogue = safeCatalogueName && !catalogueInfo.isSymLink()
        && catalogueInfo.isFile() && !canonicalCatalogue.isEmpty()
        && QDir::cleanPath(canonicalCatalogue) == expectedCatalogue;
    if (metadata.value(QStringLiteral("format_version")).toInt(-1) != 1
        || !localeRegex.match(locale).hasMatch()
        || metadata.value(QStringLiteral("name")).toString().trimmed().isEmpty()
        || metadata.value(QStringLiteral("native_name")).toString().trimmed().isEmpty()
        || !safeCatalogue)
        return fail(QStringLiteral("invalid language metadata or catalogue"));

    ExtensionPackageInfo validated;
    validated.id = packageInfo.fileName();
    validated.name = metadata.value(QStringLiteral("native_name")).toString();
    validated.version = QStringLiteral("1");
    validated.type = QStringLiteral("language");
    validated.path = canonicalPackage;
    validated.locale = locale;
    validated.catalogue = canonicalCatalogue;
    *package = validated;
    if (error)
        error->clear();
    return true;
}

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

            ExtensionPackageInfo package;
            package.type = category;
            package.path = entry.canonicalFilePath();

            if (category == QStringLiteral("language")) {
                QString validationError;
                if (!validateLanguagePackage(entry.filePath(), &package, &validationError)) {
                    result.errors.append(QStringLiteral("%1: %2")
                                             .arg(entry.filePath(), validationError));
                    continue;
                }
            } else {
                QString validationError;
                QJsonObject manifest;
                if (!ExtensionManifestValidator::validatePackage(
                        entry.filePath(), category, &validationError, &manifest)) {
                    result.errors.append(QStringLiteral("%1: %2")
                                         .arg(entry.filePath(), validationError));
                    continue;
                }
                package.id = manifest.value(QStringLiteral("id")).toString();
                package.name = manifest.value(QStringLiteral("name")).toString();
                package.version = manifest.value(QStringLiteral("version")).toString();
                const QJsonArray permissions = manifest.value(QStringLiteral("permissions")).toArray();
                for (const QJsonValue &permission : permissions)
                    package.permissions.append(permission.toString());
            }

            if (discoveredIds.contains(package.id)) {
                result.errors.append(QStringLiteral("Duplicate extension package id: %1").arg(package.id));
                continue;
            }
            discoveredIds.insert(package.id);

            result.packages.append(package);
        }
    }

    return result;
}

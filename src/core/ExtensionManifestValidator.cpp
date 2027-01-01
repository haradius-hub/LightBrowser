// SPDX-License-Identifier: GPL-3.0-or-later
#include "ExtensionManifestValidator.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QStringDecoder>

namespace
{
bool fail(QString *error, const QString &message)
{
    if (error)
        *error = message;
    return false;
}

bool validTextField(const QJsonObject &object, const QString &key)
{
    return object.value(key).isString()
        && !object.value(key).toString().trimmed().isEmpty();
}

bool safeResourcePath(const QString &rootPath, const QString &relativePath,
                      bool requireDirectory, QString *error)
{
    if (relativePath.isEmpty() || relativePath.startsWith('/')
        || relativePath.contains('\\') || relativePath.contains(':')) {
        return fail(error, QStringLiteral("Unsafe resource path: %1").arg(relativePath));
    }

    QString normalizedPath = relativePath;
    if (normalizedPath.endsWith('/'))
        normalizedPath.chop(1);
    const QStringList parts = normalizedPath.split('/', Qt::KeepEmptyParts);
    for (const QString &part : parts) {
        if (part == QStringLiteral("..") || part == QStringLiteral(".")
            || part.isEmpty()) {
            return fail(error, QStringLiteral("Unsafe resource path: %1").arg(relativePath));
        }
    }

    const QString root = QFileInfo(rootPath).canonicalFilePath();
    QString current = root;
    for (const QString &part : parts) {
        current = QDir(current).filePath(part);
        if (QFileInfo(current).isSymLink())
            return fail(error, QStringLiteral("Symbolic links are not allowed in package resources: %1").arg(relativePath));
    }
    const QString target = QFileInfo(QDir(rootPath).filePath(normalizedPath)).canonicalFilePath();
    if (root.isEmpty() || target.isEmpty())
        return fail(error, QStringLiteral("Missing resource: %1").arg(relativePath));

    const QString prefix = root.endsWith(QDir::separator())
        ? root : root + QDir::separator();
    #ifdef Q_OS_WIN
    constexpr Qt::CaseSensitivity pathCase = Qt::CaseInsensitive;
    #else
    constexpr Qt::CaseSensitivity pathCase = Qt::CaseSensitive;
    #endif
    if (!target.startsWith(prefix, pathCase))
        return fail(error, QStringLiteral("Resource escapes package directory: %1").arg(relativePath));

    const QFileInfo info(target);
    if (requireDirectory ? !info.isDir() : !info.isFile())
        return fail(error, QStringLiteral("Resource has wrong type: %1").arg(relativePath));

    return true;
}

bool validateResourceList(const QJsonValue &value, const QString &root,
                          QString *error)
{
    if (!value.isArray() || value.toArray().isEmpty())
        return fail(error, QStringLiteral("'resources' must be a non-empty array"));

    for (const QJsonValue &entry : value.toArray()) {
        if (!entry.isString())
            return fail(error, QStringLiteral("Every resource entry must be a string"));
        if (!safeResourcePath(root, entry.toString(), false, error)
            && !safeResourcePath(root, entry.toString(), true, error))
            return false;
    }
    return true;
}
} // namespace

bool ExtensionManifestValidator::validatePackage(const QString &packageRoot,
                                                  const QString &expectedCategory,
                                                  QString *error)
{
    static const QStringList categories{
        QStringLiteral("language"), QStringLiteral("passive"),
        QStringLiteral("active"), QStringLiteral("theme")
    };
    if (!categories.contains(expectedCategory))
        return fail(error, QStringLiteral("Unknown package category"));

    const QFileInfo rootInfo(packageRoot);
    const QString root = rootInfo.canonicalFilePath();
    if (root.isEmpty() || !rootInfo.isDir())
        return fail(error, QStringLiteral("Package directory does not exist"));

    const QString manifestPath = QDir(root).filePath(QStringLiteral("manifest.json"));
    if (QFileInfo(manifestPath).isSymLink())
        return fail(error, QStringLiteral("manifest.json must not be a symbolic link"));
    QFile manifestFile(manifestPath);
    if (!manifestFile.open(QIODevice::ReadOnly))
        return fail(error, QStringLiteral("Cannot open manifest.json"));

    constexpr qint64 maxManifestBytes = 64 * 1024;
    if (manifestFile.size() > maxManifestBytes)
        return fail(error, QStringLiteral("manifest.json exceeds 64 KiB"));

    const QByteArray data = manifestFile.readAll();
    QStringDecoder utf8Decoder(QStringDecoder::Utf8);
    utf8Decoder(data);
    if (utf8Decoder.hasError())
        return fail(error, QStringLiteral("manifest.json is not valid UTF-8"));

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(data, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject())
        return fail(error, QStringLiteral("Invalid JSON manifest: %1").arg(parseError.errorString()));

    const QJsonObject object = document.object();
    if (object.value(QStringLiteral("manifest_version")).toInt(-1) != 1)
        return fail(error, QStringLiteral("Unsupported manifest_version"));

    for (const QString &field : {QStringLiteral("name"), QStringLiteral("id"),
                                 QStringLiteral("version"), QStringLiteral("author"),
                                 QStringLiteral("description"), QStringLiteral("type")}) {
        if (!validTextField(object, field))
            return fail(error, QStringLiteral("Missing or invalid field: %1").arg(field));
    }

    static const QRegularExpression idPattern(QStringLiteral("^[a-z0-9]+(?:-[a-z0-9]+)*$"));
    static const QRegularExpression versionPattern(
        QStringLiteral("^(0|[1-9]\\d*)\\.(0|[1-9]\\d*)\\.(0|[1-9]\\d*)(?:-[0-9A-Za-z.-]+)?(?:\\+[0-9A-Za-z.-]+)?$"));
    if (!idPattern.match(object.value(QStringLiteral("id")).toString()).hasMatch())
        return fail(error, QStringLiteral("Invalid package id"));
    if (!versionPattern.match(object.value(QStringLiteral("version")).toString()).hasMatch())
        return fail(error, QStringLiteral("Invalid semantic version"));

    if (object.value(QStringLiteral("type")).toString() != expectedCategory)
        return fail(error, QStringLiteral("Manifest type does not match package directory"));

    const auto resource = [&](const QString &field, bool directory = false) {
        if (!object.value(field).isString())
            return fail(error, QStringLiteral("Missing or invalid field: %1").arg(field));
        return safeResourcePath(root, object.value(field).toString(), directory, error);
    };

    if (expectedCategory == QStringLiteral("language")) {
        if (!resource(QStringLiteral("strings")))
            return false;
    } else if (expectedCategory == QStringLiteral("passive")) {
        if (!validateResourceList(object.value(QStringLiteral("resources")), root, error))
            return false;
    } else if (expectedCategory == QStringLiteral("theme")) {
        if (!resource(QStringLiteral("colors")))
            return false;
        if (object.contains(QStringLiteral("icons"))
            && !resource(QStringLiteral("icons"), true))
            return false;
    } else {
        if (!resource(QStringLiteral("background")))
            return false;
        const QJsonValue permissions = object.value(QStringLiteral("permissions"));
        if (!permissions.isArray())
            return fail(error, QStringLiteral("Active extension requires a permissions array"));
        static const QStringList supportedPermissions{QStringLiteral("network-filter")};
        for (const QJsonValue &permission : permissions.toArray()) {
            if (!permission.isString() || !supportedPermissions.contains(permission.toString()))
                return fail(error, QStringLiteral("Unknown or invalid permission: %1").arg(permission.toString()));
        }
        if (object.contains(QStringLiteral("config"))
            && !resource(QStringLiteral("config")))
            return false;
    }

    if (error)
        error->clear();
    return true;
}

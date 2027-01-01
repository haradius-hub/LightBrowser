// SPDX-License-Identifier: GPL-3.0-or-later
#include "ExtensionManifestValidator.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>

namespace
{
bool fail(QString *error, const QString &message)
{
    if (error)
        *error = message;
    return false;
}

bool isValidUtf8(const QByteArray &data)
{
    qsizetype i = 0;
    while (i < data.size()) {
        const auto byte = static_cast<unsigned char>(data.at(i));
        if (byte <= 0x7F) {
            ++i;
            continue;
        }

        int continuationCount = 0;
        unsigned char secondMin = 0x80;
        unsigned char secondMax = 0xBF;
        if (byte >= 0xC2 && byte <= 0xDF) {
            continuationCount = 1;
        } else if (byte == 0xE0) {
            continuationCount = 2;
            secondMin = 0xA0; // Reject overlong encodings.
        } else if ((byte >= 0xE1 && byte <= 0xEC) || (byte >= 0xEE && byte <= 0xEF)) {
            continuationCount = 2;
        } else if (byte == 0xED) {
            continuationCount = 2;
            secondMax = 0x9F; // Reject UTF-16 surrogate code points.
        } else if (byte == 0xF0) {
            continuationCount = 3;
            secondMin = 0x90; // Reject overlong encodings.
        } else if (byte >= 0xF1 && byte <= 0xF3) {
            continuationCount = 3;
        } else if (byte == 0xF4) {
            continuationCount = 3;
            secondMax = 0x8F; // Limit to U+10FFFF.
        } else {
            return false;
        }

        if (i + continuationCount >= data.size())
            return false;
        const auto second = static_cast<unsigned char>(data.at(i + 1));
        if (second < secondMin || second > secondMax)
            return false;
        for (int offset = 2; offset <= continuationCount; ++offset) {
            const auto continuation = static_cast<unsigned char>(data.at(i + offset));
            if (continuation < 0x80 || continuation > 0xBF)
                return false;
        }
        i += continuationCount + 1;
    }
    return true;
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

    const QString root = QDir::fromNativeSeparators(
        QFileInfo(rootPath).canonicalFilePath());
    QString current = root;
    for (const QString &part : parts) {
        current = QDir(current).filePath(part);
        if (QFileInfo(current).isSymLink())
            return fail(error, QStringLiteral("Symbolic links are not allowed in package resources: %1").arg(relativePath));
    }
    const QString target = QDir::fromNativeSeparators(
        QFileInfo(QDir(rootPath).filePath(normalizedPath)).canonicalFilePath());
    if (root.isEmpty() || target.isEmpty())
        return fail(error, QStringLiteral("Missing resource: %1").arg(relativePath));

    const QString prefix = root.endsWith(QLatin1Char('/'))
        ? root : root + QLatin1Char('/');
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

class DuplicateKeyScanner
{
public:
    explicit DuplicateKeyScanner(const QByteArray &json) : m_json(json) {}

    bool hasDuplicates(QString *error)
    {
        m_position = 0;
        skipWhitespace();
        if (!parseValue(0, error))
            return false;
        skipWhitespace();
        return m_position == m_json.size()
            || fail(error, QStringLiteral("Unexpected trailing JSON data"));
    }

private:
    bool fail(QString *error, const QString &message)
    {
        if (error)
            *error = message;
        return false;
    }

    void skipWhitespace()
    {
        while (m_position < m_json.size()) {
            const char ch = m_json.at(m_position);
            if (ch != ' ' && ch != '\t' && ch != '\n' && ch != '\r')
                break;
            ++m_position;
        }
    }

    bool parseString(QString *decoded, QString *error)
    {
        if (m_position >= m_json.size() || m_json.at(m_position) != '"')
            return fail(error, QStringLiteral("Expected JSON string"));

        const qsizetype start = m_position++;
        while (m_position < m_json.size()) {
            const char ch = m_json.at(m_position++);
            if (ch == '"') {
                const QByteArray token = m_json.mid(start, m_position - start);
                const QJsonDocument wrapper = QJsonDocument::fromJson(
                    QByteArray("[") + token + QByteArray("]"));
                if (!wrapper.isArray() || wrapper.array().size() != 1
                    || !wrapper.array().at(0).isString()) {
                    return fail(error, QStringLiteral("Invalid JSON string token"));
                }
                if (decoded)
                    *decoded = wrapper.array().at(0).toString();
                return true;
            }
            if (ch == '\\') {
                if (m_position >= m_json.size())
                    return fail(error, QStringLiteral("Incomplete JSON escape"));
                ++m_position;
            } else if (static_cast<unsigned char>(ch) < 0x20) {
                return fail(error, QStringLiteral("Control character in JSON string"));
            }
        }
        return fail(error, QStringLiteral("Unterminated JSON string"));
    }

    bool parseObject(int depth, QString *error)
    {
        ++m_position;
        skipWhitespace();
        if (m_position < m_json.size() && m_json.at(m_position) == '}') {
            ++m_position;
            return true;
        }

        QSet<QString> keys;
        while (m_position < m_json.size()) {
            QString key;
            if (!parseString(&key, error))
                return false;
            if (keys.contains(key))
                return fail(error, QStringLiteral("Duplicate JSON object key: %1").arg(key));
            keys.insert(key);

            skipWhitespace();
            if (m_position >= m_json.size() || m_json.at(m_position) != ':')
                return fail(error, QStringLiteral("Expected ':' after JSON object key"));
            ++m_position;
            if (!parseValue(depth + 1, error))
                return false;
            skipWhitespace();

            if (m_position < m_json.size() && m_json.at(m_position) == '}') {
                ++m_position;
                return true;
            }
            if (m_position >= m_json.size() || m_json.at(m_position) != ',')
                return fail(error, QStringLiteral("Expected ',' or '}' in JSON object"));
            ++m_position;
            skipWhitespace();
        }
        return fail(error, QStringLiteral("Unterminated JSON object"));
    }

    bool parseArray(int depth, QString *error)
    {
        ++m_position;
        skipWhitespace();
        if (m_position < m_json.size() && m_json.at(m_position) == ']') {
            ++m_position;
            return true;
        }

        while (m_position < m_json.size()) {
            if (!parseValue(depth + 1, error))
                return false;
            skipWhitespace();
            if (m_position < m_json.size() && m_json.at(m_position) == ']') {
                ++m_position;
                return true;
            }
            if (m_position >= m_json.size() || m_json.at(m_position) != ',')
                return fail(error, QStringLiteral("Expected ',' or ']' in JSON array"));
            ++m_position;
            skipWhitespace();
        }
        return fail(error, QStringLiteral("Unterminated JSON array"));
    }

    bool parseValue(int depth, QString *error)
    {
        if (depth > 128)
            return fail(error, QStringLiteral("JSON nesting exceeds 128 levels"));
        skipWhitespace();
        if (m_position >= m_json.size())
            return fail(error, QStringLiteral("Unexpected end of JSON"));

        const char ch = m_json.at(m_position);
        if (ch == '{')
            return parseObject(depth, error);
        if (ch == '[')
            return parseArray(depth, error);
        if (ch == '"')
            return parseString(nullptr, error);

        // Qt's parser has already validated primitive syntax.
        while (m_position < m_json.size()) {
            const char current = m_json.at(m_position);
            if (current == ',' || current == ']' || current == '}'
                || current == ' ' || current == '\t'
                || current == '\n' || current == '\r')
                break;
            ++m_position;
        }
        return true;
    }

    const QByteArray &m_json;
    qsizetype m_position = 0;
};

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
                                                  QString *error,
                                                  QJsonObject *validatedManifest)
{
    static const QStringList categories{
        QStringLiteral("language"), QStringLiteral("passive"),
        QStringLiteral("active"), QStringLiteral("theme")
    };
    if (!categories.contains(expectedCategory))
        return fail(error, QStringLiteral("Unknown package category"));

    const QFileInfo rootInfo(packageRoot);
    const QString root = rootInfo.canonicalFilePath();
    if (rootInfo.isSymLink())
        return fail(error, QStringLiteral("Package directory must not be a symbolic link"));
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
    if (!isValidUtf8(data))
        return fail(error, QStringLiteral("manifest.json is not valid UTF-8"));

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(data, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject())
        return fail(error, QStringLiteral("Invalid JSON manifest: %1").arg(parseError.errorString()));

    QString duplicateKeyError;
    DuplicateKeyScanner duplicateKeyScanner(data);
    if (!duplicateKeyScanner.hasDuplicates(&duplicateKeyError))
        return fail(error, duplicateKeyError);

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

    if (validatedManifest)
        *validatedManifest = object;
    if (error)
        error->clear();
    return true;
}

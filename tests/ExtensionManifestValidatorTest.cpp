// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/core/ExtensionManifestValidator.h"

#include <QDir>
#include <QJsonArray>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

class ExtensionManifestValidatorTest : public QObject
{
    Q_OBJECT

private:
    static QJsonObject baseManifest(const QString &type)
    {
        return {
            {QStringLiteral("manifest_version"), 1},
            {QStringLiteral("name"), QStringLiteral("Test package")},
            {QStringLiteral("id"), QStringLiteral("test-package")},
            {QStringLiteral("version"), QStringLiteral("1.2.3")},
            {QStringLiteral("author"), QStringLiteral("Tests")},
            {QStringLiteral("description"), QStringLiteral("Validator test package")},
            {QStringLiteral("type"), type}
        };
    }

    static bool writeFile(const QString &path, const QByteArray &contents)
    {
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly))
            return false;
        return file.write(contents) == contents.size();
    }

    static bool writeManifest(const QString &root, const QJsonObject &manifest)
    {
        return writeFile(QDir(root).filePath(QStringLiteral("manifest.json")),
                         QJsonDocument(manifest).toJson(QJsonDocument::Compact));
    }

private slots:
    void acceptsValidLanguagePackage()
    {
        QTemporaryDir package;
        QVERIFY(package.isValid());
        QVERIFY(writeFile(QDir(package.path()).filePath(QStringLiteral("strings.qm")),
                          QByteArray("test-catalogue")));
        QJsonObject manifest = baseManifest(QStringLiteral("language"));
        manifest.insert(QStringLiteral("strings"), QStringLiteral("strings.qm"));
        QVERIFY(writeManifest(package.path(), manifest));

        QString error;
        QVERIFY2(ExtensionManifestValidator::validatePackage(
                     package.path(), QStringLiteral("language"), &error), qPrintable(error));
        QVERIFY(error.isEmpty());
    }

    void acceptsValidPassivePackage()
    {
        QTemporaryDir package;
        QVERIFY(package.isValid());
        QVERIFY(writeFile(QDir(package.path()).filePath(QStringLiteral("filters.txt")), "||ads.example^"));
        QJsonObject manifest = baseManifest(QStringLiteral("passive"));
        manifest.insert(QStringLiteral("resources"), QJsonArray{QStringLiteral("filters.txt")});
        QVERIFY(writeManifest(package.path(), manifest));

        QString error;
        QVERIFY2(ExtensionManifestValidator::validatePackage(
            package.path(), QStringLiteral("passive"), &error), qPrintable(error));
    }

    void acceptsValidThemePackage()
    {
        QTemporaryDir package;
        QVERIFY(package.isValid());
        QVERIFY(writeFile(QDir(package.path()).filePath(QStringLiteral("colors.json")), "{}"));
        QJsonObject manifest = baseManifest(QStringLiteral("theme"));
        manifest.insert(QStringLiteral("colors"), QStringLiteral("colors.json"));
        QVERIFY(writeManifest(package.path(), manifest));

        QString error;
        QVERIFY2(ExtensionManifestValidator::validatePackage(
            package.path(), QStringLiteral("theme"), &error), qPrintable(error));
    }

    void acceptsValidActivePackage()
    {
        QTemporaryDir package;
        QVERIFY(package.isValid());
        QVERIFY(writeFile(QDir(package.path()).filePath(QStringLiteral("background.js")), "/* test */"));
        QJsonObject manifest = baseManifest(QStringLiteral("active"));
        manifest.insert(QStringLiteral("background"), QStringLiteral("background.js"));
        manifest.insert(QStringLiteral("permissions"), QJsonArray{QStringLiteral("network-filter")});
        QVERIFY(writeManifest(package.path(), manifest));

        QString error;
        QVERIFY2(ExtensionManifestValidator::validatePackage(
            package.path(), QStringLiteral("active"), &error), qPrintable(error));
    }

    void rejectsCategoryMismatch()
    {
        QTemporaryDir package;
        QVERIFY(package.isValid());
        QVERIFY(writeFile(QDir(package.path()).filePath(QStringLiteral("strings.qm")), "x"));
        QVERIFY(writeManifest(package.path(), baseManifest(QStringLiteral("language"))));

        QString error;
        QVERIFY(!ExtensionManifestValidator::validatePackage(
            package.path(), QStringLiteral("active"), &error));
        QVERIFY(!error.isEmpty());
    }

    void rejectsParentTraversal()
    {
        QTemporaryDir package;
        QVERIFY(package.isValid());
        QJsonObject manifest = baseManifest(QStringLiteral("language"));
        manifest.insert(QStringLiteral("strings"), QStringLiteral("../outside.qm"));
        QVERIFY(writeManifest(package.path(), manifest));

        QString error;
        QVERIFY(!ExtensionManifestValidator::validatePackage(
            package.path(), QStringLiteral("language"), &error));
        QVERIFY(!error.isEmpty());
    }

    void rejectsUnknownPermission()
    {
        QTemporaryDir package;
        QVERIFY(package.isValid());
        QVERIFY(writeFile(QDir(package.path()).filePath(QStringLiteral("background.js")), "/* test */"));
        QJsonObject manifest = baseManifest(QStringLiteral("active"));
        manifest.insert(QStringLiteral("background"), QStringLiteral("background.js"));
        manifest.insert(QStringLiteral("permissions"),
                        QJsonArray{QStringLiteral("unrestricted-system-access")});
        QVERIFY(writeManifest(package.path(), manifest));

        QString error;
        QVERIFY(!ExtensionManifestValidator::validatePackage(
            package.path(), QStringLiteral("active"), &error));
        QVERIFY(error.contains(QStringLiteral("permission"), Qt::CaseInsensitive));
    }

    void rejectsInvalidUtf8()
    {
        QTemporaryDir package;
        QVERIFY(package.isValid());
        const QByteArray invalidJson = QByteArray(R"({"manifest_version":1,"name":")") + char(0xFF) + QByteArray(R"("})");
        QVERIFY(writeFile(QDir(package.path()).filePath(QStringLiteral("manifest.json")), invalidJson));

        QString error;
        QVERIFY(!ExtensionManifestValidator::validatePackage(
            package.path(), QStringLiteral("language"), &error));
        QVERIFY(error.contains(QStringLiteral("UTF-8")));
    }

    void rejectsDuplicateTopLevelKeys()
    {
        QTemporaryDir package;
        QVERIFY(package.isValid());
        const QByteArray manifest = R"({"manifest_version":1,"name":"First","name":"Second"})";
        QVERIFY(writeFile(QDir(package.path()).filePath(QStringLiteral("manifest.json")), manifest));

        QString error;
        QVERIFY(!ExtensionManifestValidator::validatePackage(
            package.path(), QStringLiteral("language"), &error));
        QVERIFY(error.contains(QStringLiteral("Duplicate JSON object key")));
    }

    void rejectsEscapedDuplicateKeys()
    {
        QTemporaryDir package;
        QVERIFY(package.isValid());
        const QByteArray manifest = R"({"manifest_version":1,"name":"First","na\u006de":"Second"})";
        QVERIFY(writeFile(QDir(package.path()).filePath(QStringLiteral("manifest.json")), manifest));

        QString error;
        QVERIFY(!ExtensionManifestValidator::validatePackage(
            package.path(), QStringLiteral("language"), &error));
        QVERIFY(error.contains(QStringLiteral("Duplicate JSON object key")));
    }

    void rejectsNestedDuplicateKeys()
    {
        QTemporaryDir package;
        QVERIFY(package.isValid());
        const QByteArray manifest = R"({"manifest_version":1,"name":"Test","nested":{"enabled":true,"enabled":false}})";
        QVERIFY(writeFile(QDir(package.path()).filePath(QStringLiteral("manifest.json")), manifest));

        QString error;
        QVERIFY(!ExtensionManifestValidator::validatePackage(
            package.path(), QStringLiteral("language"), &error));
        QVERIFY(error.contains(QStringLiteral("Duplicate JSON object key")));
    }

    void rejectsMissingResource()
    {
        QTemporaryDir package;
        QVERIFY(package.isValid());
        QJsonObject manifest = baseManifest(QStringLiteral("theme"));
        manifest.insert(QStringLiteral("colors"), QStringLiteral("colors.json"));
        QVERIFY(writeManifest(package.path(), manifest));

        QString error;
        QVERIFY(!ExtensionManifestValidator::validatePackage(
            package.path(), QStringLiteral("theme"), &error));
        QVERIFY(error.contains(QStringLiteral("Missing resource")));
    }
};

QTEST_APPLESS_MAIN(ExtensionManifestValidatorTest)
#include "ExtensionManifestValidatorTest.moc"

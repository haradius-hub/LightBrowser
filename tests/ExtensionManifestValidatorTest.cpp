// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/core/ExtensionManifestValidator.h"
#include "../src/core/ExtensionLoader.h"
#include "../src/core/ExtensionPackageManagers.h"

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

    void returnsTheExactManifestObjectThatWasValidated()
    {
        QTemporaryDir package;
        QVERIFY(package.isValid());
        QVERIFY(writeFile(QDir(package.path()).filePath(QStringLiteral("strings.qm")), "catalogue"));
        QJsonObject manifest = baseManifest(QStringLiteral("language"));
        manifest.insert(QStringLiteral("name"), QStringLiteral("Čeština"));
        manifest.insert(QStringLiteral("description"), QStringLiteral("Verified metadata"));
        QVERIFY(writeManifest(package.path(), manifest));

        QString error;
        QJsonObject validatedManifest;
        QVERIFY2(ExtensionManifestValidator::validatePackage(
            package.path(), QStringLiteral("language"), &error, &validatedManifest), qPrintable(error));
        QCOMPARE(validatedManifest.value(QStringLiteral("name")).toString(), QStringLiteral("Čeština"));
        QCOMPARE(validatedManifest.value(QStringLiteral("description")).toString(),
                 QStringLiteral("Verified metadata"));
        QCOMPARE(validatedManifest.value(QStringLiteral("type")).toString(), QStringLiteral("language"));
    }

    {
        QTemporaryDir package;
        QVERIFY(package.isValid());
        QVERIFY(writeFile(QDir(package.path()).filePath(QStringLiteral("strings.qm")), "catalogue"));
        QJsonObject manifest = baseManifest(QStringLiteral("language"));
        manifest.insert(QStringLiteral("name"), QStringLiteral("Čeština – český překlad"));
        QVERIFY(writeManifest(package.path(), manifest));

        QString error;
        QVERIFY2(ExtensionManifestValidator::validatePackage(
            package.path(), QStringLiteral("language"), &error), qPrintable(error));
    }

    void rejectsMalformedUtf8Sequences()
    {
        const QList<QByteArray> malformedSequences{
            QByteArray::fromHex("c0af"),       // Overlong encoding.
            QByteArray::fromHex("eda080"),     // UTF-16 surrogate.
            QByteArray::fromHex("f4908080"),   // Above U+10FFFF.
            QByteArray::fromHex("e282"),       // Truncated sequence.
            QByteArray::fromHex("e228a1")      // Invalid continuation byte.
        };

        for (const QByteArray &sequence : malformedSequences) {
            QTemporaryDir package;
            QVERIFY(package.isValid());
            const QByteArray manifest = QByteArray(R"({"manifest_version":1,"name":")")
                + sequence + QByteArray(R"(","id":"utf8-test","version":"1.0.0","author":"test","description":"test","type":"language","strings":"strings.qm"})");
            QVERIFY(writeFile(QDir(package.path()).filePath(QStringLiteral("manifest.json")), manifest));
            QVERIFY(writeFile(QDir(package.path()).filePath(QStringLiteral("strings.qm")), "catalogue"));

            QString error;
            QVERIFY(!ExtensionManifestValidator::validatePackage(
                package.path(), QStringLiteral("language"), &error));
            QVERIFY2(error.contains(QStringLiteral("UTF-8")), qPrintable(error));
        }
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

    void discoversValidatedPackagesWithoutExecutingThem()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        const QString languagePath = QDir(root.path()).filePath(QStringLiteral("language/czelang"));
        const QString activePath = QDir(root.path()).filePath(QStringLiteral("active/adblock"));
        QVERIFY(QDir().mkpath(languagePath));
        QVERIFY(QDir().mkpath(activePath));
        QVERIFY(writeFile(QDir(languagePath).filePath(QStringLiteral("strings.qm")), "catalogue"));
        QVERIFY(writeFile(QDir(activePath).filePath(QStringLiteral("background.js")),
                          "throw new Error('must never execute during discovery');"));

        QJsonObject language = baseManifest(QStringLiteral("language"));
        language.insert(QStringLiteral("id"), QStringLiteral("czelang"));
        language.insert(QStringLiteral("strings"), QStringLiteral("strings.qm"));
        QVERIFY(writeManifest(languagePath, language));

        QJsonObject active = baseManifest(QStringLiteral("active"));
        active.insert(QStringLiteral("id"), QStringLiteral("light-adblock"));
        active.insert(QStringLiteral("background"), QStringLiteral("background.js"));
        active.insert(QStringLiteral("permissions"), QJsonArray{QStringLiteral("network-filter")});
        QVERIFY(writeManifest(activePath, active));

        const ExtensionDiscoveryResult result = ExtensionLoader::discoverPackages(root.path());
        QCOMPARE(result.packages.size(), 2);
        QVERIFY(result.errors.isEmpty());
        QCOMPARE(result.packages.at(0).type, QStringLiteral("language"));
        QCOMPARE(result.packages.at(1).type, QStringLiteral("active"));
        QCOMPARE(result.packages.at(1).permissions,
                 QStringList{QStringLiteral("network-filter")});
    }

    void reportsInvalidPackagesAndContinuesDiscovery()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        const QString invalidPath = QDir(root.path()).filePath(QStringLiteral("active/bad-package"));
        const QString validPath = QDir(root.path()).filePath(QStringLiteral("theme/good-theme"));
        QVERIFY(QDir().mkpath(invalidPath));
        QVERIFY(QDir().mkpath(validPath));
        QVERIFY(writeFile(QDir(validPath).filePath(QStringLiteral("colors.json")), "{}"));

        QJsonObject invalid = baseManifest(QStringLiteral("active"));
        invalid.insert(QStringLiteral("background"), QStringLiteral("../escape.js"));
        invalid.insert(QStringLiteral("permissions"), QJsonArray{});
        QVERIFY(writeManifest(invalidPath, invalid));

        QJsonObject valid = baseManifest(QStringLiteral("theme"));
        valid.insert(QStringLiteral("colors"), QStringLiteral("colors.json"));
        QVERIFY(writeManifest(validPath, valid));

        const ExtensionDiscoveryResult result = ExtensionLoader::discoverPackages(root.path());
        QCOMPARE(result.packages.size(), 1);
        QCOMPARE(result.packages.first().type, QStringLiteral("theme"));
        QCOMPARE(result.errors.size(), 1);
    }

    void dispatchesPackagesToDedicatedManagers()
    {
        ExtensionDiscoveryResult discovery;
        ExtensionPackageInfo language;
        language.id = QStringLiteral("czelang");
        language.type = QStringLiteral("language");
        discovery.packages.append(language);

        ExtensionPackageInfo passive;
        passive.id = QStringLiteral("filter-data");
        passive.type = QStringLiteral("passive");
        discovery.packages.append(passive);

        ExtensionPackageInfo theme;
        theme.id = QStringLiteral("dark-theme");
        theme.type = QStringLiteral("theme");
        discovery.packages.append(theme);

        ExtensionPackageInfo active;
        active.id = QStringLiteral("light-adblock");
        active.type = QStringLiteral("active");
        active.permissions.append(QStringLiteral("network-filter"));
        discovery.packages.append(active);

        ExtensionManagerRegistry registry;
        const ExtensionManagerDispatchResult result = registry.dispatch(discovery);
        QCOMPARE(result.accepted, 4);
        QVERIFY(result.errors.isEmpty());
        QCOMPARE(registry.languages().packages().size(), 1);
        QCOMPARE(registry.passivePackages().packages().size(), 1);
        QCOMPARE(registry.themes().packages().size(), 1);
        QCOMPARE(registry.activeExtensions().packages().size(), 1);
        QVERIFY(!registry.activeExtensions().packages().first().executionEnabled);
    }

    void activeExtensionsCanBeEnabledIndependently()
    {
        ActiveExtensionManager manager;
        ExtensionPackageInfo first;
        first.id = QStringLiteral("one");
        first.type = QStringLiteral("active");
        ExtensionPackageInfo second;
        second.id = QStringLiteral("two");
        second.type = QStringLiteral("active");
        QString error;
        QVERIFY(manager.addPackage(first, &error));
        QVERIFY(manager.addPackage(second, &error));

        QVERIFY(manager.setEnabled(QStringLiteral("one"), true, &error));
        QVERIFY(manager.setEnabled(QStringLiteral("two"), true, &error));
        QVERIFY(manager.packages().at(0).enabled);
        QVERIFY(manager.packages().at(1).enabled);
        QVERIFY(!manager.packages().at(0).executionEnabled);
        QVERIFY(!manager.packages().at(1).executionEnabled);
        QVERIFY(manager.setEnabled(QStringLiteral("one"), false, &error));
        QVERIFY(!manager.packages().at(0).enabled);
        QVERIFY(manager.packages().at(1).enabled);
    }

    void themeSelectionIsExclusiveAndCanBeCleared()
    {
        ThemeManager manager;
        ExtensionPackageInfo first;
        first.id = QStringLiteral("light");
        first.type = QStringLiteral("theme");
        ExtensionPackageInfo second;
        second.id = QStringLiteral("dark");
        second.type = QStringLiteral("theme");
        QString error;
        QVERIFY(manager.addPackage(first, &error));
        QVERIFY(manager.addPackage(second, &error));

        QVERIFY(manager.setEnabled(QStringLiteral("light"), true, &error));
        QVERIFY(manager.setEnabled(QStringLiteral("dark"), true, &error));
        QVERIFY(!manager.packages().at(0).enabled);
        QVERIFY(manager.packages().at(1).enabled);
        QVERIFY(manager.setEnabled(QStringLiteral("dark"), false, &error));
        QVERIFY(!manager.packages().at(0).enabled);
        QVERIFY(!manager.packages().at(1).enabled);
    }

    void languageSelectionIsExclusive()
    {
        LanguageManager manager;
        ExtensionPackageInfo first;
        first.id = QStringLiteral("cs");
        first.type = QStringLiteral("language");
        ExtensionPackageInfo second;
        second.id = QStringLiteral("en");
        second.type = QStringLiteral("language");
        QString error;
        QVERIFY(manager.addPackage(first, &error));
        QVERIFY(manager.addPackage(second, &error));

        QVERIFY(manager.setEnabled(QStringLiteral("cs"), true, &error));
        QVERIFY(manager.setEnabled(QStringLiteral("en"), true, &error));
        QVERIFY(!manager.packages().at(0).enabled);
        QVERIFY(manager.packages().at(1).enabled);
    }

    void persistsActivationStateAcrossManagerInstances()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString settingsPath = QDir(directory.path()).filePath(QStringLiteral("settings.ini"));

        ActiveExtensionManager first;
        ExtensionPackageInfo one;
        one.id = QStringLiteral("one");
        one.type = QStringLiteral("active");
        ExtensionPackageInfo two;
        two.id = QStringLiteral("two");
        two.type = QStringLiteral("active");
        QString error;
        QVERIFY(first.addPackage(one, &error));
        QVERIFY(first.addPackage(two, &error));
        QVERIFY(first.setEnabled(QStringLiteral("one"), true, &error));
        QVERIFY(first.setEnabled(QStringLiteral("two"), true, &error));
        {
            QSettings settings(settingsPath, QSettings::IniFormat);
            QVERIFY(first.saveEnabledState(settings, &error));
        }

        ActiveExtensionManager restored;
        QVERIFY(restored.addPackage(one, &error));
        QVERIFY(restored.addPackage(two, &error));
        {
            QSettings settings(settingsPath, QSettings::IniFormat);
            QVERIFY(restored.loadEnabledState(settings, &error));
        }
        QVERIFY(restored.packages().at(0).enabled);
        QVERIFY(restored.packages().at(1).enabled);
        QVERIFY(!restored.packages().at(0).executionEnabled);
        QVERIFY(!restored.packages().at(1).executionEnabled);
    }

    void persistedThemeAndLanguageRemainExclusive()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString settingsPath = QDir(directory.path()).filePath(QStringLiteral("settings.ini"));
        QString error;

        ThemeManager themes;
        ExtensionPackageInfo light;
        light.id = QStringLiteral("light");
        light.type = QStringLiteral("theme");
        ExtensionPackageInfo dark;
        dark.id = QStringLiteral("dark");
        dark.type = QStringLiteral("theme");
        QVERIFY(themes.addPackage(light, &error));
        QVERIFY(themes.addPackage(dark, &error));
        QVERIFY(themes.setEnabled(QStringLiteral("dark"), true, &error));

        LanguageManager languages;
        ExtensionPackageInfo cs;
        cs.id = QStringLiteral("cs");
        cs.type = QStringLiteral("language");
        ExtensionPackageInfo en;
        en.id = QStringLiteral("en");
        en.type = QStringLiteral("language");
        QVERIFY(languages.addPackage(cs, &error));
        QVERIFY(languages.addPackage(en, &error));
        QVERIFY(languages.setEnabled(QStringLiteral("en"), true, &error));

        {
            QSettings settings(settingsPath, QSettings::IniFormat);
            QVERIFY(themes.saveEnabledState(settings, &error));
            QVERIFY(languages.saveEnabledState(settings, &error));
        }

        ThemeManager restoredThemes;
        QVERIFY(restoredThemes.addPackage(light, &error));
        QVERIFY(restoredThemes.addPackage(dark, &error));
        LanguageManager restoredLanguages;
        QVERIFY(restoredLanguages.addPackage(cs, &error));
        QVERIFY(restoredLanguages.addPackage(en, &error));
        {
            QSettings settings(settingsPath, QSettings::IniFormat);
            QVERIFY(restoredThemes.loadEnabledState(settings, &error));
            QVERIFY(restoredLanguages.loadEnabledState(settings, &error));
        }
        QVERIFY(!restoredThemes.packages().at(0).enabled);
        QVERIFY(restoredThemes.packages().at(1).enabled);
        QVERIFY(!restoredLanguages.packages().at(0).enabled);
        QVERIFY(restoredLanguages.packages().at(1).enabled);
    }

    void rejectsWrongManagerCategoryAndDuplicateIds()
    {
        LanguageManager manager;
        ExtensionPackageInfo wrong;
        wrong.id = QStringLiteral("wrong-category");
        wrong.type = QStringLiteral("active");
        QString error;
        QVERIFY(!manager.addPackage(wrong, &error));
        QVERIFY(error.contains(QStringLiteral("cannot be managed")));

        ExtensionPackageInfo language;
        language.id = QStringLiteral("czelang");
        language.type = QStringLiteral("language");
        QVERIFY(manager.addPackage(language, &error));
        QVERIFY(!manager.addPackage(language, &error));
        QVERIFY(error.contains(QStringLiteral("Duplicate package id")));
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
    {
        QTemporaryDir package;
        QVERIFY(package.isValid());
        QVERIFY(writeFile(QDir(package.path()).filePath(QStringLiteral("strings.qm")), "catalogue"));
        QJsonObject manifest = baseManifest(QStringLiteral("language"));
        manifest.insert(QStringLiteral("name"), QStringLiteral("Čeština – český překlad"));
        QVERIFY(writeManifest(package.path(), manifest));

        QString error;
        QVERIFY2(ExtensionManifestValidator::validatePackage(
            package.path(), QStringLiteral("language"), &error), qPrintable(error));
    }

    void rejectsMalformedUtf8Sequences()
    {
        const QList<QByteArray> malformedSequences{
            QByteArray::fromHex("c0af"),       // Overlong encoding.
            QByteArray::fromHex("eda080"),     // UTF-16 surrogate.
            QByteArray::fromHex("f4908080"),   // Above U+10FFFF.
            QByteArray::fromHex("e282"),       // Truncated sequence.
            QByteArray::fromHex("e228a1")      // Invalid continuation byte.
        };

        for (const QByteArray &sequence : malformedSequences) {
            QTemporaryDir package;
            QVERIFY(package.isValid());
            const QByteArray manifest = QByteArray(R"({"manifest_version":1,"name":")")
                + sequence + QByteArray(R"(","id":"utf8-test","version":"1.0.0","author":"test","description":"test","type":"language","strings":"strings.qm"})");
            QVERIFY(writeFile(QDir(package.path()).filePath(QStringLiteral("manifest.json")), manifest));
            QVERIFY(writeFile(QDir(package.path()).filePath(QStringLiteral("strings.qm")), "catalogue"));

            QString error;
            QVERIFY(!ExtensionManifestValidator::validatePackage(
                package.path(), QStringLiteral("language"), &error));
            QVERIFY2(error.contains(QStringLiteral("UTF-8")), qPrintable(error));
        }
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

    void discoversValidatedPackagesWithoutExecutingThem()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        const QString languagePath = QDir(root.path()).filePath(QStringLiteral("language/czelang"));
        const QString activePath = QDir(root.path()).filePath(QStringLiteral("active/adblock"));
        QVERIFY(QDir().mkpath(languagePath));
        QVERIFY(QDir().mkpath(activePath));
        QVERIFY(writeFile(QDir(languagePath).filePath(QStringLiteral("strings.qm")), "catalogue"));
        QVERIFY(writeFile(QDir(activePath).filePath(QStringLiteral("background.js")),
                          "throw new Error('must never execute during discovery');"));

        QJsonObject language = baseManifest(QStringLiteral("language"));
        language.insert(QStringLiteral("id"), QStringLiteral("czelang"));
        language.insert(QStringLiteral("strings"), QStringLiteral("strings.qm"));
        QVERIFY(writeManifest(languagePath, language));

        QJsonObject active = baseManifest(QStringLiteral("active"));
        active.insert(QStringLiteral("id"), QStringLiteral("light-adblock"));
        active.insert(QStringLiteral("background"), QStringLiteral("background.js"));
        active.insert(QStringLiteral("permissions"), QJsonArray{QStringLiteral("network-filter")});
        QVERIFY(writeManifest(activePath, active));

        const ExtensionDiscoveryResult result = ExtensionLoader::discoverPackages(root.path());
        QCOMPARE(result.packages.size(), 2);
        QVERIFY(result.errors.isEmpty());
        QCOMPARE(result.packages.at(0).type, QStringLiteral("language"));
        QCOMPARE(result.packages.at(1).type, QStringLiteral("active"));
        QCOMPARE(result.packages.at(1).permissions,
                 QStringList{QStringLiteral("network-filter")});
    }

    void reportsInvalidPackagesAndContinuesDiscovery()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        const QString invalidPath = QDir(root.path()).filePath(QStringLiteral("active/bad-package"));
        const QString validPath = QDir(root.path()).filePath(QStringLiteral("theme/good-theme"));
        QVERIFY(QDir().mkpath(invalidPath));
        QVERIFY(QDir().mkpath(validPath));
        QVERIFY(writeFile(QDir(validPath).filePath(QStringLiteral("colors.json")), "{}"));

        QJsonObject invalid = baseManifest(QStringLiteral("active"));
        invalid.insert(QStringLiteral("background"), QStringLiteral("../escape.js"));
        invalid.insert(QStringLiteral("permissions"), QJsonArray{});
        QVERIFY(writeManifest(invalidPath, invalid));

        QJsonObject valid = baseManifest(QStringLiteral("theme"));
        valid.insert(QStringLiteral("colors"), QStringLiteral("colors.json"));
        QVERIFY(writeManifest(validPath, valid));

        const ExtensionDiscoveryResult result = ExtensionLoader::discoverPackages(root.path());
        QCOMPARE(result.packages.size(), 1);
        QCOMPARE(result.packages.first().type, QStringLiteral("theme"));
        QCOMPARE(result.errors.size(), 1);
    }

    void dispatchesPackagesToDedicatedManagers()
    {
        ExtensionDiscoveryResult discovery;
        ExtensionPackageInfo language;
        language.id = QStringLiteral("czelang");
        language.type = QStringLiteral("language");
        discovery.packages.append(language);

        ExtensionPackageInfo passive;
        passive.id = QStringLiteral("filter-data");
        passive.type = QStringLiteral("passive");
        discovery.packages.append(passive);

        ExtensionPackageInfo theme;
        theme.id = QStringLiteral("dark-theme");
        theme.type = QStringLiteral("theme");
        discovery.packages.append(theme);

        ExtensionPackageInfo active;
        active.id = QStringLiteral("light-adblock");
        active.type = QStringLiteral("active");
        active.permissions.append(QStringLiteral("network-filter"));
        discovery.packages.append(active);

        ExtensionManagerRegistry registry;
        const ExtensionManagerDispatchResult result = registry.dispatch(discovery);
        QCOMPARE(result.accepted, 4);
        QVERIFY(result.errors.isEmpty());
        QCOMPARE(registry.languages().packages().size(), 1);
        QCOMPARE(registry.passivePackages().packages().size(), 1);
        QCOMPARE(registry.themes().packages().size(), 1);
        QCOMPARE(registry.activeExtensions().packages().size(), 1);
        QVERIFY(!registry.activeExtensions().packages().first().executionEnabled);
    }

    void activeExtensionsCanBeEnabledIndependently()
    {
        ActiveExtensionManager manager;
        ExtensionPackageInfo first;
        first.id = QStringLiteral("one");
        first.type = QStringLiteral("active");
        ExtensionPackageInfo second;
        second.id = QStringLiteral("two");
        second.type = QStringLiteral("active");
        QString error;
        QVERIFY(manager.addPackage(first, &error));
        QVERIFY(manager.addPackage(second, &error));

        QVERIFY(manager.setEnabled(QStringLiteral("one"), true, &error));
        QVERIFY(manager.setEnabled(QStringLiteral("two"), true, &error));
        QVERIFY(manager.packages().at(0).enabled);
        QVERIFY(manager.packages().at(1).enabled);
        QVERIFY(!manager.packages().at(0).executionEnabled);
        QVERIFY(!manager.packages().at(1).executionEnabled);
        QVERIFY(manager.setEnabled(QStringLiteral("one"), false, &error));
        QVERIFY(!manager.packages().at(0).enabled);
        QVERIFY(manager.packages().at(1).enabled);
    }

    void themeSelectionIsExclusiveAndCanBeCleared()
    {
        ThemeManager manager;
        ExtensionPackageInfo first;
        first.id = QStringLiteral("light");
        first.type = QStringLiteral("theme");
        ExtensionPackageInfo second;
        second.id = QStringLiteral("dark");
        second.type = QStringLiteral("theme");
        QString error;
        QVERIFY(manager.addPackage(first, &error));
        QVERIFY(manager.addPackage(second, &error));

        QVERIFY(manager.setEnabled(QStringLiteral("light"), true, &error));
        QVERIFY(manager.setEnabled(QStringLiteral("dark"), true, &error));
        QVERIFY(!manager.packages().at(0).enabled);
        QVERIFY(manager.packages().at(1).enabled);
        QVERIFY(manager.setEnabled(QStringLiteral("dark"), false, &error));
        QVERIFY(!manager.packages().at(0).enabled);
        QVERIFY(!manager.packages().at(1).enabled);
    }

    void languageSelectionIsExclusive()
    {
        LanguageManager manager;
        ExtensionPackageInfo first;
        first.id = QStringLiteral("cs");
        first.type = QStringLiteral("language");
        ExtensionPackageInfo second;
        second.id = QStringLiteral("en");
        second.type = QStringLiteral("language");
        QString error;
        QVERIFY(manager.addPackage(first, &error));
        QVERIFY(manager.addPackage(second, &error));

        QVERIFY(manager.setEnabled(QStringLiteral("cs"), true, &error));
        QVERIFY(manager.setEnabled(QStringLiteral("en"), true, &error));
        QVERIFY(!manager.packages().at(0).enabled);
        QVERIFY(manager.packages().at(1).enabled);
    }

    void persistsActivationStateAcrossManagerInstances()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString settingsPath = QDir(directory.path()).filePath(QStringLiteral("settings.ini"));

        ActiveExtensionManager first;
        ExtensionPackageInfo one;
        one.id = QStringLiteral("one");
        one.type = QStringLiteral("active");
        ExtensionPackageInfo two;
        two.id = QStringLiteral("two");
        two.type = QStringLiteral("active");
        QString error;
        QVERIFY(first.addPackage(one, &error));
        QVERIFY(first.addPackage(two, &error));
        QVERIFY(first.setEnabled(QStringLiteral("one"), true, &error));
        QVERIFY(first.setEnabled(QStringLiteral("two"), true, &error));
        {
            QSettings settings(settingsPath, QSettings::IniFormat);
            QVERIFY(first.saveEnabledState(settings, &error));
        }

        ActiveExtensionManager restored;
        QVERIFY(restored.addPackage(one, &error));
        QVERIFY(restored.addPackage(two, &error));
        {
            QSettings settings(settingsPath, QSettings::IniFormat);
            QVERIFY(restored.loadEnabledState(settings, &error));
        }
        QVERIFY(restored.packages().at(0).enabled);
        QVERIFY(restored.packages().at(1).enabled);
        QVERIFY(!restored.packages().at(0).executionEnabled);
        QVERIFY(!restored.packages().at(1).executionEnabled);
    }

    void persistedThemeAndLanguageRemainExclusive()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString settingsPath = QDir(directory.path()).filePath(QStringLiteral("settings.ini"));
        QString error;

        ThemeManager themes;
        ExtensionPackageInfo light;
        light.id = QStringLiteral("light");
        light.type = QStringLiteral("theme");
        ExtensionPackageInfo dark;
        dark.id = QStringLiteral("dark");
        dark.type = QStringLiteral("theme");
        QVERIFY(themes.addPackage(light, &error));
        QVERIFY(themes.addPackage(dark, &error));
        QVERIFY(themes.setEnabled(QStringLiteral("dark"), true, &error));

        LanguageManager languages;
        ExtensionPackageInfo cs;
        cs.id = QStringLiteral("cs");
        cs.type = QStringLiteral("language");
        ExtensionPackageInfo en;
        en.id = QStringLiteral("en");
        en.type = QStringLiteral("language");
        QVERIFY(languages.addPackage(cs, &error));
        QVERIFY(languages.addPackage(en, &error));
        QVERIFY(languages.setEnabled(QStringLiteral("en"), true, &error));

        {
            QSettings settings(settingsPath, QSettings::IniFormat);
            QVERIFY(themes.saveEnabledState(settings, &error));
            QVERIFY(languages.saveEnabledState(settings, &error));
        }

        ThemeManager restoredThemes;
        QVERIFY(restoredThemes.addPackage(light, &error));
        QVERIFY(restoredThemes.addPackage(dark, &error));
        LanguageManager restoredLanguages;
        QVERIFY(restoredLanguages.addPackage(cs, &error));
        QVERIFY(restoredLanguages.addPackage(en, &error));
        {
            QSettings settings(settingsPath, QSettings::IniFormat);
            QVERIFY(restoredThemes.loadEnabledState(settings, &error));
            QVERIFY(restoredLanguages.loadEnabledState(settings, &error));
        }
        QVERIFY(!restoredThemes.packages().at(0).enabled);
        QVERIFY(restoredThemes.packages().at(1).enabled);
        QVERIFY(!restoredLanguages.packages().at(0).enabled);
        QVERIFY(restoredLanguages.packages().at(1).enabled);
    }

    void rejectsWrongManagerCategoryAndDuplicateIds()
    {
        LanguageManager manager;
        ExtensionPackageInfo wrong;
        wrong.id = QStringLiteral("wrong-category");
        wrong.type = QStringLiteral("active");
        QString error;
        QVERIFY(!manager.addPackage(wrong, &error));
        QVERIFY(error.contains(QStringLiteral("cannot be managed")));

        ExtensionPackageInfo language;
        language.id = QStringLiteral("czelang");
        language.type = QStringLiteral("language");
        QVERIFY(manager.addPackage(language, &error));
        QVERIFY(!manager.addPackage(language, &error));
        QVERIFY(error.contains(QStringLiteral("Duplicate package id")));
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

// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/core/AdBlockFilterList.h"
#include "../src/core/AdBlockRequestInterceptor.h"
#include "../src/core/ExtensionManifestValidator.h"
#include "../src/core/ExtensionLoader.h"
#include "../src/core/ExtensionPackageManagers.h"
#include "../src/core/ExtensionManagerService.h"

#include <QDir>
#include <QJsonArray>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QSettings>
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
        manifest.insert(QStringLiteral("strings"), QStringLiteral("strings.qm"));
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

    void acceptsValidUtf8CzechMetadata()
    {
        QTemporaryDir package;
        QVERIFY(package.isValid());
        QVERIFY(writeFile(QDir(package.path()).filePath(QStringLiteral("strings.qm")), "catalogue"));
        QJsonObject manifest = baseManifest(QStringLiteral("language"));
        manifest.insert(QStringLiteral("strings"), QStringLiteral("strings.qm"));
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

        const QJsonObject language{
            {QStringLiteral("format_version"), 1},
            {QStringLiteral("locale"), QStringLiteral("cs-CZ")},
            {QStringLiteral("name"), QStringLiteral("Czech")},
            {QStringLiteral("native_name"), QStringLiteral("Čeština")},
            {QStringLiteral("catalogue"), QStringLiteral("strings.qm")}
        };
        QVERIFY(writeFile(QDir(languagePath).filePath(QStringLiteral("metadata.json")),
                          QJsonDocument(language).toJson(QJsonDocument::Compact)));

        QJsonObject active = baseManifest(QStringLiteral("active"));
        active.insert(QStringLiteral("id"), QStringLiteral("light-adblock"));
        active.insert(QStringLiteral("background"), QStringLiteral("background.js"));
        active.insert(QStringLiteral("permissions"), QJsonArray{QStringLiteral("network-filter")});
        QVERIFY(writeManifest(activePath, active));

        const ExtensionDiscoveryResult result = ExtensionLoader::discoverPackages(root.path());
        QCOMPARE(result.packages.size(), 2);
        QVERIFY(result.errors.isEmpty());
        QCOMPARE(result.packages.at(0).type, QStringLiteral("language"));
        QCOMPARE(result.packages.at(0).id, QStringLiteral("czelang"));
        QCOMPARE(result.packages.at(0).locale, QStringLiteral("cs-CZ"));
        QCOMPARE(result.packages.at(0).name, QStringLiteral("Čeština"));
        QCOMPARE(QFileInfo(result.packages.at(0).catalogue).fileName(), QStringLiteral("strings.qm"));
        QCOMPARE(result.packages.at(1).type, QStringLiteral("active"));
        QCOMPARE(result.packages.at(1).permissions,
                 QStringList{QStringLiteral("network-filter")});
    }

    void rejectsUnsafeLanguageMetadata()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        const QString languagePath =
            QDir(root.path()).filePath(QStringLiteral("language/unsafe-language"));
        QVERIFY(QDir().mkpath(languagePath));
        QVERIFY(writeFile(QDir(languagePath).filePath(QStringLiteral("strings.qm")), "catalogue"));
        const QJsonObject metadata{
            {QStringLiteral("format_version"), 1},
            {QStringLiteral("locale"), QStringLiteral("../escape")},
            {QStringLiteral("name"), QStringLiteral("Invalid")},
            {QStringLiteral("native_name"), QStringLiteral("Invalid")},
            {QStringLiteral("catalogue"), QStringLiteral("strings.qm")}
        };
        QVERIFY(writeFile(QDir(languagePath).filePath(QStringLiteral("metadata.json")),
                          QJsonDocument(metadata).toJson(QJsonDocument::Compact)));

        const ExtensionDiscoveryResult result = ExtensionLoader::discoverPackages(root.path());
        QVERIFY(result.packages.isEmpty());
        QCOMPARE(result.errors.size(), 1);
        QVERIFY(result.errors.first().contains(QStringLiteral("invalid language metadata")));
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

    void extensionServiceDiscoversAndRestoresActivationState()
    {
        QTemporaryDir root;
        QTemporaryDir settingsDirectory;
        QVERIFY(root.isValid());
        QVERIFY(settingsDirectory.isValid());

        const QString activePath = QDir(root.path()).filePath(QStringLiteral("active/light-adblock"));
        const QString darkPath = QDir(root.path()).filePath(QStringLiteral("theme/dark"));
        const QString lightPath = QDir(root.path()).filePath(QStringLiteral("theme/light"));
        QVERIFY(QDir().mkpath(activePath));
        QVERIFY(QDir().mkpath(darkPath));
        QVERIFY(QDir().mkpath(lightPath));
        QVERIFY(writeFile(QDir(activePath).filePath(QStringLiteral("background.js")), "/* inert test fixture */"));
        QVERIFY(writeFile(QDir(darkPath).filePath(QStringLiteral("colors.json")), "{}"));
        QVERIFY(writeFile(QDir(lightPath).filePath(QStringLiteral("colors.json")), "{}"));

        QJsonObject active = baseManifest(QStringLiteral("active"));
        active.insert(QStringLiteral("id"), QStringLiteral("light-adblock"));
        active.insert(QStringLiteral("background"), QStringLiteral("background.js"));
        active.insert(QStringLiteral("permissions"), QJsonArray{});
        QVERIFY(writeManifest(activePath, active));

        QJsonObject dark = baseManifest(QStringLiteral("theme"));
        dark.insert(QStringLiteral("id"), QStringLiteral("dark"));
        dark.insert(QStringLiteral("colors"), QStringLiteral("colors.json"));
        QVERIFY(writeManifest(darkPath, dark));

        QJsonObject light = baseManifest(QStringLiteral("theme"));
        light.insert(QStringLiteral("id"), QStringLiteral("light"));
        light.insert(QStringLiteral("colors"), QStringLiteral("colors.json"));
        QVERIFY(writeManifest(lightPath, light));

        const QString settingsFile =
            QDir(settingsDirectory.path()).filePath(QStringLiteral("settings.ini"));
        {
            ExtensionManagerService service(root.path(), settingsFile);
            QVERIFY(service.initialize());
            QCOMPARE(service.registry().activeExtensions().packages().size(), 1);
            QCOMPARE(service.registry().themes().packages().size(), 2);

            QString error;
            QVERIFY2(service.setEnabled(QStringLiteral("active"),
                                        QStringLiteral("light-adblock"), true, &error),
                     qPrintable(error));
            QVERIFY(service.registry().activeExtensions().packages().first().enabled);
            QVERIFY(!service.registry().activeExtensions().packages().first().executionEnabled);

            QVERIFY(service.setEnabled(QStringLiteral("theme"), QStringLiteral("dark"), true, &error));
            QVERIFY(service.setEnabled(QStringLiteral("theme"), QStringLiteral("light"), true, &error));
            QVERIFY(!service.registry().themes().packages().at(0).enabled);
            QVERIFY(service.registry().themes().packages().at(1).enabled);
        }

        ExtensionManagerService restored(root.path(), settingsFile);
        QVERIFY(restored.initialize());
        QVERIFY(restored.registry().activeExtensions().packages().first().enabled);
        QVERIFY(!restored.registry().activeExtensions().packages().first().executionEnabled);
        QVERIFY(!restored.registry().themes().packages().at(0).enabled);
        QVERIFY(restored.registry().themes().packages().at(1).enabled);
    }

    void installsValidatedPackageDisabledAndRejectsDuplicate()
    {
        QTemporaryDir extensionsRoot;
        QTemporaryDir source;
        QTemporaryDir settings;
        QVERIFY(extensionsRoot.isValid());
        QVERIFY(source.isValid());
        QVERIFY(settings.isValid());

        const QString sourcePath = QDir(source.path()).filePath(QStringLiteral("filter-data"));
        QVERIFY(QDir().mkpath(sourcePath));
        QVERIFY(writeFile(QDir(sourcePath).filePath(QStringLiteral("filters.txt")),
                          "||ads.example^"));
        QJsonObject manifest = baseManifest(QStringLiteral("passive"));
        manifest.insert(QStringLiteral("id"), QStringLiteral("filter-data"));
        manifest.insert(QStringLiteral("resources"),
                         QJsonArray{QStringLiteral("filters.txt")});
        QVERIFY(writeManifest(sourcePath, manifest));

        const QString settingsPath =
            QDir(settings.path()).filePath(QStringLiteral("settings.ini"));
        {
            QSettings staleSettings(settingsPath, QSettings::IniFormat);
            staleSettings.beginGroup(QStringLiteral("extensions/passive"));
            staleSettings.setValue(QStringLiteral("filter-data"), true);
            staleSettings.endGroup();
            staleSettings.sync();
            QCOMPARE(staleSettings.status(), QSettings::NoError);
        }

        {
            ExtensionManagerService service(extensionsRoot.path(), settingsPath);
            QVERIFY(service.initialize());

            QString error;
            QVERIFY2(service.installPackage(sourcePath, &error), qPrintable(error));
            QCOMPARE(service.registry().passivePackages().packages().size(), 1);
            const ManagedExtensionPackage installed =
                service.registry().passivePackages().packages().first();
            QCOMPARE(installed.package.id, QStringLiteral("filter-data"));
            QVERIFY(!installed.enabled);
            QVERIFY(QFileInfo(QDir(extensionsRoot.path()).filePath(
                                  QStringLiteral("passive/filter-data/filters.txt"))).isFile());

            QVERIFY(!service.installPackage(sourcePath, &error));
            QVERIFY(error.contains(QStringLiteral("already installed")));
            QCOMPARE(service.registry().passivePackages().packages().size(), 1);
        }

        ExtensionManagerService restored(extensionsRoot.path(), settingsPath);
        QVERIFY(restored.initialize());
        QCOMPARE(restored.registry().passivePackages().packages().size(), 1);
        QVERIFY(!restored.registry().passivePackages().packages().first().enabled);
    }

#ifdef Q_OS_UNIX
    void installsLanguagePackageDisabledAndRejectsDuplicate()
    {
        QTemporaryDir extensionsRoot;
        QTemporaryDir source;
        QTemporaryDir settings;
        QVERIFY(extensionsRoot.isValid());
        QVERIFY(source.isValid());
        QVERIFY(settings.isValid());

        const QString sourcePath = QDir(source.path()).filePath(QStringLiteral("czelang"));
        QVERIFY(QDir().mkpath(sourcePath));
        QVERIFY(writeFile(QDir(sourcePath).filePath(QStringLiteral("strings.qm")),
                          QByteArray("test-catalogue")));
        const QJsonObject metadata{
            {QStringLiteral("format_version"), 1},
            {QStringLiteral("locale"), QStringLiteral("cs-CZ")},
            {QStringLiteral("name"), QStringLiteral("Czech")},
            {QStringLiteral("native_name"), QStringLiteral("Čeština")},
            {QStringLiteral("catalogue"), QStringLiteral("strings.qm")}
        };
        QVERIFY(writeFile(QDir(sourcePath).filePath(QStringLiteral("metadata.json")),
                          QJsonDocument(metadata).toJson(QJsonDocument::Compact)));

        const QString settingsPath =
            QDir(settings.path()).filePath(QStringLiteral("settings.ini"));
        ExtensionManagerService service(extensionsRoot.path(), settingsPath);
        QVERIFY(service.initialize());

        QString error;
        QVERIFY2(service.installPackage(sourcePath, &error), qPrintable(error));
        const auto packages = service.registry().languages().packages();
        QCOMPARE(packages.size(), 1);
        const ManagedExtensionPackage installed = packages.first();
        QCOMPARE(installed.package.id, QStringLiteral("czelang"));
        QCOMPARE(installed.package.type, QStringLiteral("language"));
        QCOMPARE(installed.package.locale, QStringLiteral("cs-CZ"));
        QCOMPARE(installed.package.name, QStringLiteral("Čeština"));
        QCOMPARE(QFileInfo(installed.package.catalogue).fileName(),
                 QStringLiteral("strings.qm"));
        QVERIFY(QFileInfo(installed.package.catalogue).isFile());
        QVERIFY(!installed.enabled);
        QVERIFY(!installed.executionEnabled);

        QVERIFY(!service.installPackage(sourcePath, &error));
        QVERIFY(error.contains(QStringLiteral("already installed")));
        QCOMPARE(service.registry().languages().packages().size(), 1);

        ExtensionManagerService restored(extensionsRoot.path(), settingsPath);
        QVERIFY(restored.initialize());
        QCOMPARE(restored.registry().languages().packages().size(), 1);
        QVERIFY(!restored.registry().languages().packages().first().enabled);
    }

    void uninstallerRejectsPackageDirectorySymlink()
    {
        QTemporaryDir extensionsRoot;
        QTemporaryDir source;
        QTemporaryDir settings;
        QTemporaryDir outside;
        QVERIFY(extensionsRoot.isValid());
        QVERIFY(source.isValid());
        QVERIFY(settings.isValid());
        QVERIFY(outside.isValid());

        const QString sourcePath = QDir(source.path()).filePath(QStringLiteral("link-target-data"));
        QVERIFY(QDir().mkpath(sourcePath));
        QVERIFY(writeFile(QDir(sourcePath).filePath(QStringLiteral("filters.txt")), "||ads.example^"));
        QJsonObject manifest = baseManifest(QStringLiteral("passive"));
        manifest.insert(QStringLiteral("id"), QStringLiteral("link-target-data"));
        manifest.insert(QStringLiteral("resources"), QJsonArray{QStringLiteral("filters.txt")});
        QVERIFY(writeManifest(sourcePath, manifest));

        const QString outsideSentinel = QDir(outside.path()).filePath(QStringLiteral("keep.txt"));
        QVERIFY(writeFile(outsideSentinel, "must remain untouched"));
        const QString settingsPath = QDir(settings.path()).filePath(QStringLiteral("settings.ini"));
        ExtensionManagerService service(extensionsRoot.path(), settingsPath);
        QVERIFY(service.initialize());
        QString error;
        QVERIFY2(service.installPackage(sourcePath, &error), qPrintable(error));

        const QString installedPath =
            QDir(extensionsRoot.path()).filePath(QStringLiteral("passive/link-target-data"));
        QVERIFY(QDir(installedPath).removeRecursively());
        QVERIFY(QFile::link(outside.path(), installedPath));
        QVERIFY(QFileInfo(installedPath).isSymLink());

        QVERIFY(!service.uninstallPackage(QStringLiteral("passive"),
                                          QStringLiteral("link-target-data"), &error));
        QVERIFY(error.contains(QStringLiteral("unsafe")));
        QVERIFY(QFileInfo(outsideSentinel).isFile());
        QCOMPARE(service.registry().passivePackages().packages().size(), 1);
    }

    void installerRejectsUnreferencedSymbolicLinks()
    {
        QTemporaryDir extensionsRoot;
        QTemporaryDir source;
        QTemporaryDir settings;
        QVERIFY(extensionsRoot.isValid());
        QVERIFY(source.isValid());
        QVERIFY(settings.isValid());

        const QString sourcePath = QDir(source.path()).filePath(QStringLiteral("unsafe-data"));
        QVERIFY(QDir().mkpath(sourcePath));
        const QString resourcePath =
            QDir(sourcePath).filePath(QStringLiteral("filters.txt"));
        QVERIFY(writeFile(resourcePath, "||ads.example^"));
        const QString linkPath =
            QDir(sourcePath).filePath(QStringLiteral("unexpected-link"));
        QVERIFY(QFile::link(resourcePath, linkPath));
        QVERIFY(QFileInfo(linkPath).isSymLink());

        QJsonObject manifest = baseManifest(QStringLiteral("passive"));
        manifest.insert(QStringLiteral("id"), QStringLiteral("unsafe-data"));
        manifest.insert(QStringLiteral("resources"),
                         QJsonArray{QStringLiteral("filters.txt")});
        QVERIFY(writeManifest(sourcePath, manifest));

        ExtensionManagerService service(
            extensionsRoot.path(),
            QDir(settings.path()).filePath(QStringLiteral("settings.ini")));
        QVERIFY(service.initialize());

        QString error;
        QVERIFY(!service.installPackage(sourcePath, &error));
        QVERIFY(error.contains(QStringLiteral("symbolic link")));
        QVERIFY(service.registry().passivePackages().packages().isEmpty());
        QVERIFY(!QFileInfo(QDir(extensionsRoot.path()).filePath(
                               QStringLiteral("passive/unsafe-data"))).exists());
    }
#endif

    void uninstallsDisabledPackageAndClearsSavedState()
    {
        QTemporaryDir extensionsRoot;
        QTemporaryDir source;
        QTemporaryDir settings;
        QVERIFY(extensionsRoot.isValid());
        QVERIFY(source.isValid());
        QVERIFY(settings.isValid());

        const QString sourcePath = QDir(source.path()).filePath(QStringLiteral("removable-data"));
        QVERIFY(QDir().mkpath(sourcePath));
        QVERIFY(writeFile(QDir(sourcePath).filePath(QStringLiteral("filters.txt")), "||ads.example^"));
        QJsonObject manifest = baseManifest(QStringLiteral("passive"));
        manifest.insert(QStringLiteral("id"), QStringLiteral("removable-data"));
        manifest.insert(QStringLiteral("resources"), QJsonArray{QStringLiteral("filters.txt")});
        QVERIFY(writeManifest(sourcePath, manifest));

        const QString settingsPath = QDir(settings.path()).filePath(QStringLiteral("settings.ini"));
        ExtensionManagerService service(extensionsRoot.path(), settingsPath);
        QVERIFY(service.initialize());
        QString error;
        QVERIFY2(service.installPackage(sourcePath, &error), qPrintable(error));
        QVERIFY(service.setEnabled(QStringLiteral("passive"), QStringLiteral("removable-data"), true, &error));
        QVERIFY(!service.uninstallPackage(QStringLiteral("passive"), QStringLiteral("removable-data"), &error));
        QVERIFY(error.contains(QStringLiteral("Disable")));
        QVERIFY(service.setEnabled(QStringLiteral("passive"), QStringLiteral("removable-data"), false, &error));
        QVERIFY2(service.uninstallPackage(QStringLiteral("passive"), QStringLiteral("removable-data"), &error), qPrintable(error));
        QVERIFY(service.registry().passivePackages().packages().isEmpty());
        QVERIFY(!QFileInfo(QDir(extensionsRoot.path()).filePath(QStringLiteral("passive/removable-data"))).exists());

        QSettings saved(settingsPath, QSettings::IniFormat);
        saved.beginGroup(QStringLiteral("extensions/passive"));
        QVERIFY(!saved.contains(QStringLiteral("removable-data")));
        saved.endGroup();

        ExtensionManagerService restored(extensionsRoot.path(), settingsPath);
        QVERIFY(restored.initialize());
        QVERIFY(restored.registry().passivePackages().packages().isEmpty());
    }


    void loadsHostsAndExactDomainRules()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString path = QDir(directory.path()).filePath(QStringLiteral("filters.txt"));
        QVERIFY(writeFile(path,
            "# comment\n! Adblock list\n0.0.0.0 ads.example\n"
            "127.0.0.1 tracker.example\n||banner.example^\n"));
        AdBlockFilterList filters;
        QString error;
        QVERIFY2(filters.load(path, &error), qPrintable(error));
        QCOMPARE(filters.ruleCount(), 3);
        QVERIFY(filters.isBlocked(QUrl(QStringLiteral("https://ads.example/ad.js"))));
        QVERIFY(filters.isBlocked(QUrl(QStringLiteral("https://sub.ads.example/ad.js"))));
        QVERIFY(filters.isBlocked(QUrl(QStringLiteral("http://tracker.example/"))));
        QVERIFY(filters.isBlocked(QUrl(QStringLiteral("https://banner.example/"))));
        QVERIFY(!filters.isBlocked(QUrl(QStringLiteral("https://example.com/"))));
        QVERIFY(!filters.isBlocked(QUrl(QStringLiteral("file:///tmp/ads.example"))));
    }

    void loadsMultipleHostsAliasesAndInlineComments()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString path = QDir(directory.path()).filePath(QStringLiteral("filters.txt"));
        QVERIFY(writeFile(path,
            "0.0.0.0 ads.example tracker.example metrics.example # local aliases\\n"
            "127.0.0.1 pixel.example # another comment\\n"));
        AdBlockFilterList filters;
        QString error;
        QVERIFY2(filters.load(path, &error), qPrintable(error));
        QCOMPARE(filters.ruleCount(), 4);
        QVERIFY(filters.isBlocked(QUrl(QStringLiteral("https://ads.example/"))));
        QVERIFY(filters.isBlocked(QUrl(QStringLiteral("https://tracker.example/"))));
        QVERIFY(filters.isBlocked(QUrl(QStringLiteral("https://metrics.example/"))));
        QVERIFY(filters.isBlocked(QUrl(QStringLiteral("https://pixel.example/"))));
    }

    void rejectsUnsupportedOrUnsafeFilterRules()
    {
        const QList<QByteArray> invalidLists{
            QByteArray("||ads.example/path^\n"),
            QByteArray("||*.ads.example^\n"),
            QByteArray("192.0.2.1 ads.example\n"),
            QByteArray("||not a domain^\n"),
            QByteArray::fromHex("fffe")
        };
        for (const QByteArray &contents : invalidLists) {
            QTemporaryDir directory;
            QVERIFY(directory.isValid());
            const QString path = QDir(directory.path()).filePath(QStringLiteral("filters.txt"));
            QVERIFY(writeFile(path, contents));
            AdBlockFilterList filters;
            QString error;
            QVERIFY(!filters.load(path, &error));
            QVERIFY(!error.isEmpty());
            QVERIFY(filters.ruleCount() == 0);
        }
    }

    void failedReloadKeepsPreviousRules()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString path = QDir(directory.path()).filePath(QStringLiteral("filters.txt"));
        QVERIFY(writeFile(path, "||ads.example^\n"));
        AdBlockFilterList filters;
        QString error;
        QVERIFY(filters.load(path, &error));
        QVERIFY(writeFile(path, "||invalid/path^\n"));
        QVERIFY(!filters.load(path, &error));
        QVERIFY(filters.isBlocked(QUrl(QStringLiteral("https://ads.example/"))));
    }


    void requestInterceptorHonorsExplicitEnablement()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString path = QDir(directory.path()).filePath(QStringLiteral("filters.txt"));
        QVERIFY(writeFile(path, "||ads.example^\n"));

        AdBlockRequestInterceptor interceptor;
        QString error;
        QVERIFY2(interceptor.loadFilterLists(QStringList{path}, &error), qPrintable(error));
        const QUrl blockedUrl(QStringLiteral("https://ads.example/script.js"));
        const QUrl allowedUrl(QStringLiteral("https://content.example/article"));

        QVERIFY(!interceptor.isEnabled());
        QVERIFY(!interceptor.shouldBlock(blockedUrl));
        interceptor.setEnabled(true);
        QVERIFY(interceptor.isEnabled());
        QVERIFY(interceptor.shouldBlock(blockedUrl));
        QVERIFY(!interceptor.shouldBlock(allowedUrl));
        interceptor.setEnabled(false);
        QVERIFY(!interceptor.shouldBlock(blockedUrl));
    }

    void requestInterceptorLoadsMultipleListsAtomically()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString firstPath = QDir(directory.path()).filePath(QStringLiteral("first.txt"));
        const QString secondPath = QDir(directory.path()).filePath(QStringLiteral("second.txt"));
        const QString invalidPath = QDir(directory.path()).filePath(QStringLiteral("invalid.txt"));
        QVERIFY(writeFile(firstPath, "||ads-one.example^\n"));
        QVERIFY(writeFile(secondPath, "||ads-two.example^\n"));
        QVERIFY(writeFile(invalidPath, "||unsupported/path^\n"));

        AdBlockRequestInterceptor interceptor;
        QString error;
        QVERIFY2(interceptor.loadFilterLists(QStringList{firstPath, secondPath}, &error),
                 qPrintable(error));
        interceptor.setEnabled(true);
        QVERIFY(interceptor.shouldBlock(QUrl(QStringLiteral("https://ads-one.example/"))));
        QVERIFY(interceptor.shouldBlock(QUrl(QStringLiteral("https://ads-two.example/"))));
        QVERIFY(!interceptor.loadFilterLists(QStringList{invalidPath}, &error));
        QVERIFY(interceptor.shouldBlock(QUrl(QStringLiteral("https://ads-one.example/"))));
        QVERIFY(interceptor.shouldBlock(QUrl(QStringLiteral("https://ads-two.example/"))));
    }

    void validatesPassiveAdBlockPackageAndLoadsItsData()
    {
        QTemporaryDir package;
        QVERIFY(package.isValid());
        const QString filtersPath =
            QDir(package.path()).filePath(QStringLiteral("filters.txt"));
        QVERIFY(writeFile(filtersPath,
                          "! LightBrowser sample rules\n||ads.example^\n"));
        QJsonObject manifest = baseManifest(QStringLiteral("passive"));
        manifest.insert(QStringLiteral("id"), QStringLiteral("adblock-basic"));
        manifest.insert(QStringLiteral("resources"),
                        QJsonArray{QStringLiteral("filters.txt")});
        QVERIFY(writeManifest(package.path(), manifest));

        QString error;
        QVERIFY2(ExtensionManifestValidator::validatePackage(
                     package.path(), QStringLiteral("passive"), &error), qPrintable(error));
        AdBlockFilterList filters;
        QVERIFY2(filters.load(filtersPath, &error), qPrintable(error));
        QVERIFY(filters.isBlocked(QUrl(QStringLiteral("https://ads.example/script.js"))));
    }

    void rejectsOversizedManifest()
    {
        QTemporaryDir package;
        QVERIFY(package.isValid());
        QByteArray manifest = QJsonDocument(baseManifest(QStringLiteral("theme")))
                                  .toJson(QJsonDocument::Compact);
        manifest.append(64 * 1024 + 1 - manifest.size(), ' ');
        QVERIFY(writeFile(QDir(package.path()).filePath(QStringLiteral("manifest.json")), manifest));

        QString error;
        QVERIFY(!ExtensionManifestValidator::validatePackage(
            package.path(), QStringLiteral("theme"), &error));
        QVERIFY(error.contains(QStringLiteral("64 KiB")));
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

QTEST_GUILESS_MAIN(ExtensionManifestValidatorTest)
#include "ExtensionManifestValidatorTest.moc"

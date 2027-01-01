// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "ExtensionLoader.h"

#include <QList>
#include <QString>
#include <QStringList>
#include <QSettings>

struct ManagedExtensionPackage
{
    ExtensionPackageInfo package;
    // User-selected state. For active extensions this is only an activation
    // request; it never authorizes JavaScript execution by itself.
    bool enabled = false;
    bool executionEnabled = false;
};

class ExtensionPackageManager
{
public:
    virtual ~ExtensionPackageManager() = default;
    virtual QString category() const = 0;

    bool addPackage(const ExtensionPackageInfo &package, QString *error = nullptr);
    bool setEnabled(const QString &id, bool enabled, QString *error = nullptr);
    bool removePackage(const QString &id, QString *error = nullptr);
    bool loadEnabledState(QSettings &settings, QString *error = nullptr);
    bool saveEnabledState(QSettings &settings, QString *error = nullptr) const;
    const QList<ManagedExtensionPackage> &packages() const { return m_packages; }
    bool contains(const QString &id) const;

protected:
    virtual bool exclusiveSelection() const { return false; }

private:
    QList<ManagedExtensionPackage> m_packages;
};

class LanguageManager final : public ExtensionPackageManager
{
public:
    QString category() const override { return QStringLiteral("language"); }
protected:
    bool exclusiveSelection() const override { return true; }
};

class PassivePackageManager final : public ExtensionPackageManager
{
public:
    QString category() const override { return QStringLiteral("passive"); }
};

class ThemeManager final : public ExtensionPackageManager
{
public:
    QString category() const override { return QStringLiteral("theme"); }
protected:
    bool exclusiveSelection() const override { return true; }
};

class ActiveExtensionManager final : public ExtensionPackageManager
{
public:
    QString category() const override { return QStringLiteral("active"); }
    // User activation is a request only. Permission approval and a sandboxed
    // runtime are prerequisites for setting executionEnabled in a future host.
};

struct ExtensionManagerDispatchResult
{
    int accepted = 0;
    QStringList errors;
};

class ExtensionManagerRegistry
{
public:
    ExtensionManagerDispatchResult dispatch(const ExtensionDiscoveryResult &discovery);

    const LanguageManager &languages() const { return m_languages; }
    const PassivePackageManager &passivePackages() const { return m_passive; }
    const ThemeManager &themes() const { return m_themes; }
    const ActiveExtensionManager &activeExtensions() const { return m_active; }

    LanguageManager &languages() { return m_languages; }
    PassivePackageManager &passivePackages() { return m_passive; }
    ThemeManager &themes() { return m_themes; }
    ActiveExtensionManager &activeExtensions() { return m_active; }

private:
    LanguageManager m_languages;
    PassivePackageManager m_passive;
    ThemeManager m_themes;
    ActiveExtensionManager m_active;
};

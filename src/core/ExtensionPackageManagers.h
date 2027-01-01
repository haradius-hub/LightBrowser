// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "ExtensionLoader.h"

#include <QList>
#include <QString>
#include <QStringList>

struct ManagedExtensionPackage
{
    ExtensionPackageInfo package;
    bool executionEnabled = false;
};

class ExtensionPackageManager
{
public:
    virtual ~ExtensionPackageManager() = default;
    virtual QString category() const = 0;

    bool addPackage(const ExtensionPackageInfo &package, QString *error = nullptr);
    const QList<ManagedExtensionPackage> &packages() const { return m_packages; }
    bool contains(const QString &id) const;

protected:
    virtual bool initialEnabledState() const { return false; }

private:
    QList<ManagedExtensionPackage> m_packages;
};

class LanguageManager final : public ExtensionPackageManager
{
public:
    QString category() const override { return QStringLiteral("language"); }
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
};

class ActiveExtensionManager final : public ExtensionPackageManager
{
public:
    QString category() const override { return QStringLiteral("active"); }
    // Active extensions are always discovered disabled. Permission approval and
    // a sandboxed runtime are prerequisites for any future activation API.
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

private:
    LanguageManager m_languages;
    PassivePackageManager m_passive;
    ThemeManager m_themes;
    ActiveExtensionManager m_active;
};

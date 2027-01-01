// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QString>
#include <QJsonObject>

class ExtensionManifestValidator
{
public:
    // expectedCategory must be one of: language, passive, active, theme.
    // The package must contain a manifest.json and all referenced resources.
    static bool validatePackage(const QString &packageRoot,
                                const QString &expectedCategory,
                                QString *error = nullptr,
                                QJsonObject *validatedManifest = nullptr);
};

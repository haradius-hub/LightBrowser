// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QSet>
#include <QString>
#include <QUrl>

class AdBlockFilterList
{
public:
    // Loads a deliberately small, data-only subset: hosts-file entries and
    // exact-domain Adblock Plus rules of the form ||example.com^.
    bool load(const QString &filePath, QString *error = nullptr);
    bool isBlocked(const QUrl &url) const;
    int ruleCount() const { return domains_.size(); }
    void clear() { domains_.clear(); }

private:
    static QString normalizedDomain(const QString &domain);
    QSet<QString> domains_;
};

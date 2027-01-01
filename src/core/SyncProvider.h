// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QString>

// Contract for asynchronous password-vault synchronization backends.
// Implementations must never receive the master password or vault encryption key.
class SyncProvider : public QObject
{
    Q_OBJECT

public:
    enum class Mode {
        Manual,
        OnStart,
        Automatic
    };
    Q_ENUM(Mode)

    explicit SyncProvider(QObject *parent = nullptr) : QObject(parent) {}
    ~SyncProvider() override = default;

    virtual QString providerId() const = 0;
    virtual bool isConfigured() const = 0;
    virtual void startSync(Mode mode) = 0;
    virtual void cancelSync() = 0;

signals:
    void progressChanged(int percentage, const QString &status);
    void syncFinished(bool success, const QString &message);
};

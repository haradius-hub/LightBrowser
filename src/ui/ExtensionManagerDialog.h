// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QDialog>

class QTreeWidget;
class QTreeWidgetItem;
class ExtensionManagerService;

class ExtensionManagerDialog final : public QDialog
{
    Q_OBJECT

public:
    explicit ExtensionManagerDialog(ExtensionManagerService &service,
                                     QWidget *parent = nullptr);

private:
    void rebuildPackageList();
    void handleItemChanged(QTreeWidgetItem *item, int column);

    ExtensionManagerService &service_;
    QTreeWidget *packages_;
    bool rebuilding_ = false;
};

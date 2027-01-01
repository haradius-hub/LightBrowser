// SPDX-License-Identifier: GPL-3.0-or-later
#include "ExtensionManagerDialog.h"

#include "../core/ExtensionManagerService.h"

#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTreeWidget>
#include <QUrl>
#include <QVBoxLayout>

namespace
{
constexpr int CategoryRole = Qt::UserRole;
constexpr int PackageIdRole = Qt::UserRole + 1;
}

ExtensionManagerDialog::ExtensionManagerDialog(ExtensionManagerService &service,
                                               QWidget *parent)
    : QDialog(parent), service_(service), packages_(new QTreeWidget(this))
{
    setWindowTitle(tr("Extension manager"));
    resize(680, 480);

    auto *layout = new QVBoxLayout(this);
    auto *notice = new QLabel(
        tr("Package activation is separate from code execution. Active extension "
           "JavaScript is currently disabled by the browser."), this);
    notice->setWordWrap(true);
    layout->addWidget(notice);

    if (!service_.errors().isEmpty()) {
        auto *diagnostics = new QLabel(
            tr("Some packages or saved settings could not be loaded. Details are available in this message's tooltip."),
            this);
        diagnostics->setWordWrap(true);
        diagnostics->setToolTip(service_.errors().join(QLatin1Char('\n')));
        layout->addWidget(diagnostics);
    }

    packages_->setColumnCount(2);
    packages_->setHeaderLabels({tr("Package"), tr("Version")});
    packages_->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    packages_->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    packages_->setRootIsDecorated(true);
    layout->addWidget(packages_);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    auto *installPackage = buttons->addButton(tr("Install package..."),
                                               QDialogButtonBox::ActionRole);
    connect(installPackage, &QPushButton::clicked, this, [this] {
        const QString source = QFileDialog::getExistingDirectory(
            this, tr("Select extension package directory"));
        if (source.isEmpty())
            return;

        QString error;
        if (!service_.installPackage(source, &error)) {
            QMessageBox::warning(this, tr("Package installation failed"), error);
            return;
        }
        rebuildPackageList();
        QMessageBox::information(this, tr("Extension manager"),
                                 tr("Package installed. It remains disabled until you enable it."));
    });

    auto *uninstallPackage = buttons->addButton(tr("Uninstall selected"),\n                                                   QDialogButtonBox::ActionRole);\n    uninstallPackage->setEnabled(false);\n    connect(packages_, &QTreeWidget::itemSelectionChanged, this, [this, uninstallPackage] {\n        QTreeWidgetItem *item = packages_->currentItem();\n        uninstallPackage->setEnabled(item && item->data(0, PackageIdRole).isValid());\n    });\n    connect(uninstallPackage, &QPushButton::clicked, this, [this] {\n        QTreeWidgetItem *item = packages_->currentItem();\n        if (!item || !item->data(0, PackageIdRole).isValid())\n            return;\n        const QString category = item->data(0, CategoryRole).toString();\n        const QString id = item->data(0, PackageIdRole).toString();\n        if (QMessageBox::question(this, tr("Uninstall package"),\n                                  tr("Remove package \\"%1\\" and its files?").arg(item->text(0)))\n            != QMessageBox::Yes)\n            return;\n        QString error;\n        if (!service_.uninstallPackage(category, id, &error)) {\n            QMessageBox::warning(this, tr("Package removal failed"), error);\n            return;\n        }\n        rebuildPackageList();\n    });\n\n    auto *openFolder = buttons->addButton(tr("Open extensions folder"),
                                          QDialogButtonBox::ActionRole);
    connect(openFolder, &QPushButton::clicked, this, [this] {
        if (!QDesktopServices::openUrl(QUrl::fromLocalFile(service_.extensionsRoot()))) {
            QMessageBox::warning(this, tr("Extension manager"),
                                 tr("Could not open the extensions directory."));
        }
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    connect(packages_, &QTreeWidget::itemChanged,
            this, &ExtensionManagerDialog::handleItemChanged);
    rebuildPackageList();
}

void ExtensionManagerDialog::rebuildPackageList()
{
    rebuilding_ = true;
    packages_->clear();

    const auto addCategory = [this](const QString &category,
                                    const QString &label,
                                    const auto &manager) {
        auto *root = new QTreeWidgetItem(packages_);
        root->setText(0, label);
        root->setFlags(Qt::ItemIsEnabled);
        for (const ManagedExtensionPackage &entry : manager.packages()) {
            auto *item = new QTreeWidgetItem(root);
            item->setText(0, entry.package.name);
            item->setText(1, entry.package.version);
            item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable
                           | Qt::ItemIsUserCheckable);
            item->setCheckState(0, entry.enabled ? Qt::Checked : Qt::Unchecked);
            item->setData(0, CategoryRole, category);
            item->setData(0, PackageIdRole, entry.package.id);
            if (category == QStringLiteral("active")) {
                item->setToolTip(0, tr("Activation is recorded, but code execution is disabled."));
            }
        }
        root->setExpanded(true);
    };

    const ExtensionManagerRegistry &registry = service_.registry();
    addCategory(QStringLiteral("language"), tr("Language packs"), registry.languages());
    addCategory(QStringLiteral("passive"), tr("Data packages"), registry.passivePackages());
    addCategory(QStringLiteral("active"), tr("Active extensions"), registry.activeExtensions());
    addCategory(QStringLiteral("theme"), tr("Themes"), registry.themes());
    rebuilding_ = false;
}

void ExtensionManagerDialog::handleItemChanged(QTreeWidgetItem *item, int column)
{
    if (rebuilding_ || column != 0 || !item
        || !item->data(0, PackageIdRole).isValid())
        return;

    const QString category = item->data(0, CategoryRole).toString();
    const QString id = item->data(0, PackageIdRole).toString();
    const bool enabled = item->checkState(0) == Qt::Checked;
    QString error;
    if (!service_.setEnabled(category, id, enabled, &error))
        QMessageBox::warning(this, tr("Extension manager"), error);
    rebuildPackageList();
}

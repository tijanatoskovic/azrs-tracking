#include "SettingsDialog.hpp"

#include <QMessageBox>

#include "../../git/Config/RepositoryConfig.hpp"

SettingsDialog::SettingsDialog(git::Repository *repo, QWidget *parent)
    : QDialog(parent), ui(), _repo(repo) {
    ui.setupUi(this);

    setupGlobalTab();
    setupLocalTab();

    connect(ui.buttonBox, &QDialogButtonBox::accepted, this, &SettingsDialog::applySettings);
    connect(ui.pbNew, &QPushButton::clicked, this, &SettingsDialog::addRemote);
    connect(ui.pbDelete, &QPushButton::clicked, this, &SettingsDialog::deleteRemote);
}

void SettingsDialog::setupLocalTab() const {
    if (_repo == nullptr) {
        ui.tabWidget->setTabEnabled(ui.tabWidget->indexOf(ui.localTab), false);
        return;
    }

    const auto config = _repo->getConfig();
    if (const auto username = config->getThis<std::string>("user.name"); username.has_value()) {
        ui.lelUsername->setText(QString::fromStdString(username.value()));
    }

    if (const auto email = config->getThis<std::string>("user.email"); email.has_value()) {
        ui.lelEmail->setText(QString::fromStdString(email.value()));
    }

    setupTable(config);
}

void SettingsDialog::setupTable(const git::RepositoryConfig *config) const {
    ui.tableWidget->setColumnCount(colCount);
    ui.tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);

    const QStringList headers{"Remote Name", "Remote URL"};
    ui.tableWidget->setHorizontalHeaderLabels(headers);
    ui.tableWidget->horizontalHeader()->setStretchLastSection(true);

    const auto remotes = config->getRemotes();

    ui.tableWidget->setRowCount(0);
    int currentRow = 0;

    for (const auto &remote : remotes) {
        auto remoteName = remote.getName();
        auto remoteUrl  = remote.getUrl();

        ui.tableWidget->insertRow(currentRow);
        formatRow(currentRow, remoteName, remoteUrl);
        currentRow++;
    }

    ui.tableWidget->insertRow(currentRow);
    formatRow(currentRow, "", "");
}

void SettingsDialog::setupGlobalTab() const {
    const auto *config = git::Config::global();

    if (const auto username = config->getThis<std::string>("user.name"); username.has_value()) {
        ui.legUsername->setText(QString::fromStdString(username.value()));
    }

    if (const auto email = config->getThis<std::string>("user.email"); email.has_value()) {
        ui.legEmail->setText(QString::fromStdString(email.value()));
    }
}

void SettingsDialog::applySettings() {
    try {
        const std::string globalUsername = ui.legUsername->text().toStdString();
        const std::string globalEmail    = ui.legEmail->text().toStdString();

        const auto *globalConfig = git::Config::global();
        globalConfig->set("user.name", globalUsername);
        globalConfig->set("user.email", globalEmail);

        if (_repo) {
            const std::string localUsername = ui.lelUsername->text().toStdString();
            const std::string localEmail    = ui.lelEmail->text().toStdString();

            const auto localConfig = _repo->getConfig();
            localConfig->set("user.name", localUsername);
            localConfig->set("user.email", localEmail);

            const auto remotes = localConfig->getRemotes();

            const auto rowCount = ui.tableWidget->rowCount();
            for (int i = 0; i < rowCount; i++) {
                const auto remoteName   = ui.tableWidget->item(i, 0)->text().toStdString();
                const auto newRemoteUrl = ui.tableWidget->item(i, 1)->text().toStdString();

                for (const auto &remote : remotes) {
                    if (remote.getName() == remoteName) {
                        remote.setUrl(newRemoteUrl);
                    }
                }
            }
        }

        accept();
    } catch (const std::exception &e) {
        QMessageBox::critical(this, tr("Error"), e.what());
    }
}

void SettingsDialog::addRemote() {
    const auto lastRow = ui.tableWidget->rowCount() - 1;

    try {
        const std::string remoteName = ui.tableWidget->item(lastRow, 0)->text().toStdString();
        const std::string remoteUrl  = ui.tableWidget->item(lastRow, 1)->text().toStdString();

        formatRow(lastRow, remoteName, remoteUrl);

        auto config = _repo->getConfig();
        config->addRemote(remoteName, remoteUrl);

        const int row = ui.tableWidget->rowCount();
        ui.tableWidget->insertRow(row);
        formatRow(row, "", "");
    } catch (const std::exception &e) {
        QMessageBox::critical(this, tr("Error"), e.what());
        formatRow(lastRow, "", "");
    }
}

void SettingsDialog::formatRow(const int row, const std::string &firstCol,
                               const std::string &secondCol) const {
    const auto itemName = new QTableWidgetItem(QString::fromStdString(firstCol));
    itemName->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    itemName->setToolTip(QString::fromStdString(firstCol));
    ui.tableWidget->setItem(row, 0, itemName);

    const auto itemUrl = new QTableWidgetItem(QString::fromStdString(secondCol));
    itemUrl->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    itemUrl->setToolTip(QString::fromStdString(secondCol));
    ui.tableWidget->setItem(row, 1, itemUrl);
}

void SettingsDialog::deleteRemote() {
    try {
        const QList<QModelIndex> selectedIndexes = ui.tableWidget->selectionModel()->selectedRows();
        QList<int> selectedRows;
        for (const QModelIndex &index : selectedIndexes) {
            selectedRows.append(index.row());
        }

        const auto lastRow = ui.tableWidget->rowCount() - 1;
        if (selectedRows.contains(lastRow)) {
            selectedRows.removeAll(lastRow);
        }

        const auto config  = _repo->getConfig();
        const auto remotes = config->getRemotes();

        for (const auto &row : selectedRows) {
            const auto remoteName = ui.tableWidget->item(row, 0)->text().toStdString();
            for (const auto &remote : remotes) {
                if (remoteName == remote.getName()) {
                    config->deleteRemote(remote);
                }
            }
        }

        setupTable(config);
    } catch (const std::exception &e) {
        QMessageBox::critical(this, tr("Error"), e.what());
    }
}

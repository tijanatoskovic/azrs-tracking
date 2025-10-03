#include "SettingsDialog.hpp"

#include <QMessageBox>

#include "../../git/Config/RepositoryConfig.hpp"

SettingsDialog::SettingsDialog(git::Repository *repo, QWidget *parent)
    : QDialog(parent), _ui(), _repo(repo) {
    _ui.setupUi(this);

    setupGlobalTab();
    setupLocalTab();

    connect(_ui.buttonBox, &QDialogButtonBox::accepted, this, &SettingsDialog::applySettings);
    connect(_ui.pbNew, &QPushButton::clicked, this, &SettingsDialog::addRemote);
    connect(_ui.pbDelete, &QPushButton::clicked, this, &SettingsDialog::deleteRemote);
}

void SettingsDialog::setupLocalTab() const {
    if (_repo == nullptr) {
        _ui.tabWidget->setTabEnabled(_ui.tabWidget->indexOf(_ui.localTab), false);
        return;
    }

    auto *const config = _repo->getConfig();
    if (const auto username = config->getThis<std::string>("user.name"); username.has_value()) {
        _ui.lelUsername->setText(QString::fromStdString(username.value()));
    }

    if (const auto email = config->getThis<std::string>("user.email"); email.has_value()) {
        _ui.lelEmail->setText(QString::fromStdString(email.value()));
    }

    setupTable(config);
}

void SettingsDialog::setupTable(const git::RepositoryConfig *config) const {
    _ui.tableWidget->setColumnCount(colCount);
    _ui.tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);

    const QStringList headers{"Remote Name", "Remote URL"};
    _ui.tableWidget->setHorizontalHeaderLabels(headers);
    _ui.tableWidget->horizontalHeader()->setStretchLastSection(true);

    const auto& remotes = config->getRemotes();

    _ui.tableWidget->setRowCount(0);
    int currentRow = 0;

    for (const auto &remote : remotes) {
        auto remoteName = remote.getName();
        auto remoteUrl  = remote.getUrl();

        _ui.tableWidget->insertRow(currentRow);
        formatRow(currentRow, remoteName, remoteUrl);
        currentRow++;
    }

    _ui.tableWidget->insertRow(currentRow);
    formatRow(currentRow, "", "");
}

void SettingsDialog::setupGlobalTab() const {
    const auto *config = git::Config::global();

    if (const auto username = config->getThis<std::string>("user.name"); username.has_value()) {
        _ui.legUsername->setText(QString::fromStdString(username.value()));
    }

    if (const auto email = config->getThis<std::string>("user.email"); email.has_value()) {
        _ui.legEmail->setText(QString::fromStdString(email.value()));
    }
}

void SettingsDialog::applySettings() {
    try {
        const std::string globalUsername = _ui.legUsername->text().toStdString();
        const std::string globalEmail    = _ui.legEmail->text().toStdString();

        const auto *globalConfig = git::Config::global();
        globalConfig->set("user.name", globalUsername);
        globalConfig->set("user.email", globalEmail);

        if (_repo != nullptr) {
            const std::string localUsername = _ui.lelUsername->text().toStdString();
            const std::string localEmail    = _ui.lelEmail->text().toStdString();

            auto *const localConfig = _repo->getConfig();
            localConfig->set("user.name", localUsername);
            localConfig->set("user.email", localEmail);

            const auto remotes = localConfig->getRemotes();

            const auto rowCount = _ui.tableWidget->rowCount();
            for (int i = 0; i < rowCount; i++) {
                const auto remoteName   = _ui.tableWidget->item(i, 0)->text().toStdString();
                const auto newRemoteUrl = _ui.tableWidget->item(i, 1)->text().toStdString();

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
    const auto lastRow = _ui.tableWidget->rowCount() - 1;

    try {
        const std::string remoteName = _ui.tableWidget->item(lastRow, 0)->text().toStdString();
        const std::string remoteUrl  = _ui.tableWidget->item(lastRow, 1)->text().toStdString();

        formatRow(lastRow, remoteName, remoteUrl);

        auto *config = _repo->getConfig();
        config->addRemote(remoteName, remoteUrl);

        const int row = _ui.tableWidget->rowCount();
        _ui.tableWidget->insertRow(row);
        formatRow(row, "", "");
    } catch (const std::exception &e) {
        QMessageBox::critical(this, tr("Error"), e.what());
        formatRow(lastRow, "", "");
    }
}

void SettingsDialog::formatRow(const int row, const std::string &firstCol,
                               const std::string &secondCol) const {
    auto *const itemName = new QTableWidgetItem(QString::fromStdString(firstCol));
    itemName->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    itemName->setToolTip(QString::fromStdString(firstCol));
    _ui.tableWidget->setItem(row, 0, itemName);

    auto *const itemUrl = new QTableWidgetItem(QString::fromStdString(secondCol));
    itemUrl->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    itemUrl->setToolTip(QString::fromStdString(secondCol));
    _ui.tableWidget->setItem(row, 1, itemUrl);
}

void SettingsDialog::deleteRemote() {
    try {
        const QList<QModelIndex> selectedIndexes =
            _ui.tableWidget->selectionModel()->selectedRows();
        QList<int> selectedRows;
        for (const QModelIndex &index : selectedIndexes) {
            selectedRows.append(index.row());
        }

        const auto lastRow = _ui.tableWidget->rowCount() - 1;
        if (selectedRows.contains(lastRow)) {
            selectedRows.removeAll(lastRow);
        }

        auto *const config  = _repo->getConfig();
        const auto remotes = config->getRemotes();

        for (const auto &row : selectedRows) {
            const auto remoteName = _ui.tableWidget->item(row, 0)->text().toStdString();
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

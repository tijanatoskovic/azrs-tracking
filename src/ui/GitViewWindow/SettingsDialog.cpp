#include "SettingsDialog.hpp"

SettingsDialog::SettingsDialog(git::Repository *repo, QWidget *parent)
    : QDialog(parent), ui(), _repo(repo) {
    ui.setupUi(this);

    setupGlobalTab();
    setupLocalTab();

    connect(ui.buttonBox, &QDialogButtonBox::accepted, this, &SettingsDialog::applySettings);
    connect(ui.buttonBox, &QDialogButtonBox::rejected, this, &SettingsDialog::reject);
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

// TODO: popravi širinu kolona
void SettingsDialog::setupTable(const git::RepositoryConfig *config) const {
    ui.tableWidget->setColumnCount(colCount);

    const QStringList headers{"Remote Name", "Remote URL"};
    ui.tableWidget->setHorizontalHeaderLabels(headers);
    ui.tableWidget->horizontalHeader()->setStretchLastSection(true);

    ui.tableWidget->setRowCount(0);
    const auto remotes = config->getRemotes();

    for (const auto &remote : remotes) {
        const int row = ui.tableWidget->rowCount();
        ui.tableWidget->insertRow(row);

        auto remoteName = QString::fromStdString(remote.getName());
        auto remoteUrl  = QString::fromStdString(remote.getUrl());

        // TODO: vidi šta ćeš sa ovim pokazivačima
        const auto itemName = new QTableWidgetItem(remoteName);
        itemName->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        itemName->setToolTip(remoteName);
        ui.tableWidget->setItem(row, 0, itemName);

        const auto itemUrl = new QTableWidgetItem(remoteUrl);
        itemUrl->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        itemUrl->setToolTip(remoteUrl);
        ui.tableWidget->setItem(row, 1, itemUrl);

        ui.tableWidget->resizeColumnsToContents();
    }

    // TODO: ovo će morati drugačije
    const int row = ui.tableWidget->rowCount();
    ui.tableWidget->insertRow(row);

    const auto itemName = new QTableWidgetItem("");
    ui.tableWidget->setItem(row, 0, itemName);

    const auto itemUrl = new QTableWidgetItem("");
    ui.tableWidget->setItem(row, 1, itemUrl);

    ui.tableWidget->resizeColumnsToContents();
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
    const std::string globalUsername = ui.legUsername->text().toStdString();
    const std::string globalEmail    = ui.legEmail->text().toStdString();

    const auto *globalConfig = git::Config::global();
    globalConfig->set("user.name", globalUsername);
    globalConfig->set("user.email", globalEmail);

    if (_repo) {
        const std::string localUsername = ui.lelUsername->text().toStdString();
        const std::string localEmail    = ui.lelEmail->text().toStdString();

        const auto *localConfig = _repo->getConfig();
        localConfig->set("user.name", localUsername);
        localConfig->set("user.email", localEmail);

        // TODO: dodaj ažuriranje tabele
    }

    accept();
}

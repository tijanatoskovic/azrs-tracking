#include "SettingsDialog.hpp"

SettingsDialog::SettingsDialog(git::Repository *repo , QWidget *parent) : QDialog(parent), ui(), _repo(repo) {
    ui.setupUi(this);

    setupGlobalTab();
    setupLocalTab();

    connect(ui.buttonBox, &QDialogButtonBox::accepted, this, &SettingsDialog::applySettings);
    connect(ui.buttonBox, &QDialogButtonBox::rejected, this, &SettingsDialog::reject);
}

void SettingsDialog::setupLocalTab() {
    if (_repo == nullptr) {
        ui.tabWidget->setTabEnabled(ui.tabWidget->indexOf(ui.localTab), false);
        return;
    }

    auto config = _repo->getConfig();

    const auto username = config->get<std::string>("user.name");
    const auto email    = config->get<std::string>("user.email");

    ui.lelUsername->setText(QString::fromStdString(username));
    ui.lelEmail->setText(QString::fromStdString(email));

    setupTable(config);
}

// TODO: popravi širinu kolona
void SettingsDialog::setupTable(const git::RepositoryConfig *config) {
    ui.tableWidget->setColumnCount(colCount);

    QStringList headers{"Remote Name", "Remote URL"};
    ui.tableWidget->setHorizontalHeaderLabels(headers);
    ui.tableWidget->horizontalHeader()->setStretchLastSection(true);

    ui.tableWidget->setRowCount(0);
    const auto remotes = config->getRemotes();

    for (const auto &remote : remotes) {
        const int row = ui.tableWidget->rowCount();
        ui.tableWidget->insertRow(row);

        auto remoteName = QString::fromStdString(remote.getName());
        auto remoteUrl = QString::fromStdString(remote.getUrl());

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

void SettingsDialog::setupGlobalTab() {
    git::Config &config = git::Config::global();

    const auto username = config.get<std::string>("user.name");
    const auto email    = config.get<std::string>("user.email");

    ui.legUsername->setText(QString::fromStdString(username));
    ui.legEmail->setText(QString::fromStdString(email));
}

void SettingsDialog::applySettings() {
    const std::string globalUsername = ui.legUsername->text().toStdString();
    const std::string globalEmail = ui.legEmail->text().toStdString();

    git::Config &globalConfig = git::Config::global();
    globalConfig.set("user.name", globalUsername);
    globalConfig.set("user.email", globalEmail);

    if (_repo) {
        const std::string localUsername = ui.lelUsername->text().toStdString();
        const std::string localEmail = ui.lelEmail->text().toStdString();

        auto localConfig = _repo->getConfig();
        localConfig->set("user.name", localUsername);
        localConfig->set("user.email", localEmail);

        // TODO: dodaj ažuriranje tabele
    }

    accept();
}
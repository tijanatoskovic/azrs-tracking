#include "SettingsDialog.hpp"
#include <QVBoxLayout>
#include <QLabel>

SettingsDialog::SettingsDialog(git::Repository *repo , QWidget *parent) : QDialog(parent), ui(), _repo(repo) {
    ui.setupUi(this);

    setupGlobalTab();

    if (_repo) {
        setupLocalTab();
    }
}

Ui::SettingsDialog SettingsDialog::getUi() const {
    return ui;
}

void SettingsDialog::setupLocalTab() {
    auto config = _repo->getConfig();

    const auto username = config->get<std::string>("user.name");
    const auto email    = config->get<std::string>("user.email");

    ui.lelUsername->setText(QString::fromStdString(username));
    ui.lelEmail->setText(QString::fromStdString(email));

    // TODO: dodati tabelu [remote|url]
}

void SettingsDialog::setupGlobalTab() {
    git::Config &config = git::Config::global();

    const auto username = config.get<std::string>("user.name");
    const auto email    = config.get<std::string>("user.email");

    ui.legUsername->setText(QString::fromStdString(username));
    ui.legEmail->setText(QString::fromStdString(email));
}
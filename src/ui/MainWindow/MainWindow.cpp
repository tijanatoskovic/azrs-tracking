#include "MainWindow.hpp"

#include <QFileDialog>
#include <QMessageBox>

#include "ui/SettingsDialog/SettingsDialog.hpp"
#include "ui_CloneDialog.h"
#include "ui_CredentialsDialog.h"

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), _ui(), _gitViewWindow(nullptr) {
    _ui.setupUi(this);

    connect(_ui.open_button, &QPushButton::clicked, this, &MainWindow::open);
    connect(_ui.clone_button, &QPushButton::clicked, this, &MainWindow::clone);
    connect(_ui.new_button, &QPushButton::clicked, this, &MainWindow::newRepository);
    connect(_ui.config_button, &QPushButton::clicked, this, &MainWindow::config);

    git::Repository::addCredentialsCallback([this](const std::string &fromUrl) {
        QDialog credentialsDialog(this);
        Ui::CredentialsDialog dialogUi;
        dialogUi.setupUi(&credentialsDialog);

        if (!fromUrl.empty()) {
            dialogUi.leUsername->setText(QString::fromStdString(fromUrl));
        }

        credentialsDialog.exec();
        if (credentialsDialog.result() != QDialog::Accepted) {
            return std::make_pair(std::string(), std::string());
        }

        return std::make_pair(dialogUi.leUsername->text().toStdString(),
                              dialogUi.lePassword->text().toStdString());
    });
}

void MainWindow::openNewWindow(const std::string &path) {
    _gitViewWindow = std::make_unique<GitViewWindow>(path);
    _gitViewWindow->show();
    close();
}

void MainWindow::open() {
    const QString repoPath = QFileDialog::getExistingDirectory(
        this, tr("Open Repository..."), QDir::homePath(),
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
    if (repoPath == nullptr) {
        return;
    }

    try {
        openNewWindow(repoPath.toStdString());
    } catch (const std::runtime_error &e) {
        QMessageBox::critical(this, tr("Error"), e.what());
    }
}

void MainWindow::clone() {
    QDialog cloneDialog = QDialog(this);
    Ui::CloneDialog dialogUi;
    dialogUi.setupUi(&cloneDialog);

    connect(dialogUi.pbOpen, &QPushButton::clicked, [this, &dialogUi] {
        QString repoPath = QFileDialog::getExistingDirectory(
            this, tr("New Repository..."), QDir::homePath(),
            QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
        if (repoPath == nullptr) {
            return;
        }

        dialogUi.lePath->setText(repoPath);
    });

    cloneDialog.exec();
    if (cloneDialog.result() != QDialog::Accepted) {
        return;
    }

    try {
        const auto path = git::Repository::cloneRepository(dialogUi.leUrl->text().toStdString(),
                                                           dialogUi.lePath->text().toStdString());
        openNewWindow(path);
    } catch (const std::runtime_error &e) {
        QMessageBox::critical(this, tr("Error"), e.what());
    }
}

void MainWindow::newRepository() {
    const QString repoPath = QFileDialog::getExistingDirectory(
        this, tr("New Repository..."), QDir::homePath(),
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
    if (repoPath == nullptr) {
        return;
    }

    try {
        const auto path = git::Repository::newRepository(repoPath.toStdString());
        openNewWindow(path);
    } catch (const std::runtime_error &e) {
        QMessageBox::critical(this, tr("Error"), e.what());
    }
}

void MainWindow::config() {
    SettingsDialog settingsDialog(nullptr, this);
    settingsDialog.exec();
}

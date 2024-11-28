#include "MainWindow.hpp"

#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QInputDialog>
#include <QLabel>
#include <QMessageBox>

#include "ui_CloneDialog.h"

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), _gitViewWindow(nullptr) {
    ui.setupUi(this);

    connect(ui.open_button, &QPushButton::clicked, this, &MainWindow::open);
    connect(ui.clone_button, &QPushButton::clicked, this, &MainWindow::clone);
    connect(ui.new_button, &QPushButton::clicked, this, &MainWindow::newRepo);
}

void MainWindow::openNewWindow(const std::string &path) {
    _gitViewWindow = std::make_unique<GitViewWindow>(path);
    _gitViewWindow->show();
    close();
}

void MainWindow::open() {
    QString repoPath = QFileDialog::getExistingDirectory(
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

    connect(dialogUi.pbOpen, &QPushButton::clicked, [this, &dialogUi]() {
        QString repoPath = QFileDialog::getExistingDirectory(
            this, tr("New Repository..."), QDir::homePath(),
            QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
        if (repoPath == nullptr) {
            return;
        }

        dialogUi.lePath->setText(repoPath);
    });

    cloneDialog.exec();
    bool ok = cloneDialog.result() == QDialog::Accepted;

    if (!ok) {
        return;
    }

    try {
        auto path = git::Repository::cloneRepository(dialogUi.leUrl->text().toStdString(),
                                                     dialogUi.lePath->text().toStdString());
        openNewWindow(path);
    } catch (const std::runtime_error &e) {
        QMessageBox::critical(this, tr("Error"), e.what());
    }
}

void MainWindow::newRepo() {
    QString repoPath = QFileDialog::getExistingDirectory(
        this, tr("New Repository..."), QDir::homePath(),
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
    if (repoPath == nullptr) {
        return;
    }

    try {
        auto path = git::Repository::newRepository(repoPath.toStdString());
        openNewWindow(path);
    } catch (const std::runtime_error &e) {
        QMessageBox::critical(this, tr("Error"), e.what());
    }
}
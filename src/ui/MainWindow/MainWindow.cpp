#include "MainWindow.hpp"

#include <QFileDialog>
#include <QInputDialog>
#include <iostream>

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

    openNewWindow(repoPath.toStdString());
}

void MainWindow::clone() {
    bool ok;
    QString url = QInputDialog::getText(this, tr("Clone"), tr("URL to clone:"), QLineEdit::Normal,
                                        nullptr, &ok);
    if (!ok || url.isEmpty()) {
        return;
    }

    QString repoPath = QFileDialog::getExistingDirectory(
        this, tr("Clone to..."), QDir::homePath(),
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
    if (repoPath == nullptr) {
        return;
    }

    auto path = git::Repository::cloneRepository(url.toStdString(), repoPath.toStdString());
    openNewWindow(path);
}

void MainWindow::newRepo() {

    QString repoPath = QFileDialog::getExistingDirectory(
            this, tr("New Repository..."), QDir::homePath(),
            QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
    if (repoPath == nullptr) {
        return;
    }

    auto path = git::Repository::newRepository(repoPath.toStdString());
    openNewWindow(path);
}
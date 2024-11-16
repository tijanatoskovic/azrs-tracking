#include "../mainwindow/mainwindow.hpp"

#include "./ui_mainwindow.h"

#include "../gitviewwindow/gitviewwindow.hpp"
#include <QFileDialog>
#include <iostream>
#include <QInputDialog>

MainWindow::MainWindow(QWidget *parent):
    QMainWindow(parent),
    ui(new Ui::MainWindow),
    _gitViewWindow(nullptr)
{
    ui->setupUi(this);

    connect(ui->open_button, &QPushButton::clicked, this, &MainWindow::open);
    connect(ui->clone_button, &QPushButton::clicked, this, &MainWindow::clone);
}

MainWindow::~MainWindow()
{
    delete ui;
    delete _gitViewWindow;
}

void MainWindow::openNewWindow(const std::string &path){
    _gitViewWindow = new GitViewWindow(path);
    _gitViewWindow->show();
    close();
}

void MainWindow::open(){

    QString repoPath = QFileDialog::getExistingDirectory(this,
                                                             tr("Open Repository...",
                                                                "/home",
                                                                QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks));
    if(repoPath == nullptr){
        return;
    }

    openNewWindow(repoPath.toStdString());
}

void MainWindow::clone(){

    bool ok;
    QString url = QInputDialog::getText(this, tr("Clone"),
                                         tr("URL to clone:"), QLineEdit::Normal,
                                        nullptr, &ok);
    if (!ok || url.isEmpty()) {
        return;
    }

    QString repoPath = QFileDialog::getExistingDirectory(this,
                                                         tr("Clone to...",
                                                            "/home",
                                                            QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks));
    if(repoPath == nullptr){
        return;
    }

    auto path = git::Repository::cloneRepository(url.toStdString(), repoPath.toStdString());
    openNewWindow(path);
}
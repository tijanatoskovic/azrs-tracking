#include "GitViewWindow.hpp"

#include <QDialog>
#include <QMessageBox>
#include <QScrollBar>
#include <QStandardItemModel>
#include <QTreeView>
#include <iostream>

#include "git/File/File.hpp"
#include "ui/GitTreeScene/GitTreeScene.hpp"
#include "ui/palette.hpp"
#include "ui_BranchDialog.h"
#include "ui_CommitDialog.h"

GitViewWindow::GitViewWindow(const std::string &repoPath, QWidget *parent)
    : QMainWindow(parent),
      ui(),
      _repo(repoPath),
      _model(this),
      _gitTreeScene(&_repo, this),
      _mainWindow(nullptr) {
    ui.setupUi(this);

    ui.gitGraphicsView->setScene(&_gitTreeScene);
    auto rect        = _gitTreeScene.itemsBoundingRect();
    auto rectOriginX = rect.x();
    auto rectOriginY = rect.y();
    rect.setWidth(rect.width() + rectOriginX);
    rect.setHeight(rect.height() + rectOriginY);
    rect.setX(0);
    rect.setY(0);
    _gitTreeScene.setSceneRect(rect);
    ui.gitGraphicsView->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    ui.gitGraphicsView->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    ui.gitGraphicsView->setRenderHint(QPainter::Antialiasing);
    ui.gitGraphicsView->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    ui.gitFilesView->setModel(&_model);

    const git::Directory &_currentDirectory = _repo.getDirectory();

    _model.setHorizontalHeaderLabels({QString::fromStdString(_currentDirectory.getName())});
    populateTree(_model.invisibleRootItem(), _currentDirectory);

    connect(ui.actionBack, &QAction::triggered, this, &GitViewWindow::backToMainWindow);
    connect(ui.actionSystem, &QAction::triggered, this, &GitViewWindow::setSystemTheme);
    connect(ui.actionDark, &QAction::triggered, this, &GitViewWindow::setDarkTheme);
    connect(ui.actionLight, &QAction::triggered, this, &GitViewWindow::setLightTheme);
    connect(ui.commitButton, &QPushButton::clicked, this, &GitViewWindow::createCommit);
    connect(ui.branchButton, &QPushButton::clicked, this, &GitViewWindow::createNewBranch);
    connect(ui.pbTest, &QPushButton::clicked, this, &GitViewWindow::testAmend);
}

void GitViewWindow::backToMainWindow() {
    _mainWindow = std::make_unique<MainWindow>();
    _mainWindow->show();
    close();
}
void GitViewWindow::setSystemTheme() {
    palette::set("system");
}
void GitViewWindow::setDarkTheme() {
    palette::set("dark");
}
void GitViewWindow::setLightTheme() {
    palette::set("light");
}

QColor GitViewWindow::textBrush(const git::File::Status status) {
    switch (status) {
        case git::File::Status::CURRENT:
            return Qt::darkGray;
        case git::File::Status::IGNORED:
            return Qt::gray;
        case git::File::Status::MODIFIED:
            return {255, 140, 0};
        case git::File::Status::ADDED:
            return {144, 238, 144};
    }

    throw std::runtime_error("Unknown file status");
}

void GitViewWindow::populateTree(QStandardItem *parentItem, const git::Directory &directory) {
    for (const auto &file : directory.getFiles()) {
        QColor color        = textBrush(file->getStatus());
        QString displayText = QString::fromStdString(file->getName());

        auto *nameItem = new QStandardItem(displayText);
        nameItem->setForeground(color);
        parentItem->appendRow(nameItem);

        if (const auto *dir = dynamic_cast<const git::Directory *>(file.get())) {
            populateTree(nameItem, *dir);
        }
    }
}

void GitViewWindow::createCommit() {
    QDialog commitDialog = QDialog(this);
    Ui::CommitDialog dialogUi;

    dialogUi.setupUi(&commitDialog);

    dialogUi.teCommit->setFocus();

    commitDialog.exec();
    bool ok = commitDialog.result() == QDialog::Accepted;

    if (!ok) {
        return;
    }

    try {
        std::string msg    = dialogUi.teCommit->toPlainText().toStdString();
        git::Author author = _repo.getAuthor();

        if (msg.empty()) {
            throw std::runtime_error("Commit message cannot be empty.");
        }

        _repo.commit(msg, author);

        _repo.updateFileStatus();
        const git::Directory &_currentDirectory = _repo.getDirectory();
        _model.clear();
        populateTree(_model.invisibleRootItem(), _currentDirectory);

    } catch (const std::runtime_error &e) {
        QMessageBox::critical(this, tr("Error"), tr(e.what()));  // TODO: fix text wrapping
    }
}

void GitViewWindow::createNewBranch() {
    QDialog branchDialog = QDialog(this);
    Ui::BranchDialog dialog;

    dialog.setupUi(&branchDialog);
    branchDialog.exec();
    bool ok = branchDialog.result() == QDialog::Accepted;

    if (!ok) {
        return;
    }

    try {
        std::string branchName = dialog.leBranch->text().toStdString();

        if (branchName.empty()) {
            throw std::runtime_error("Branch must have a name");
        }

        _repo.addBranch(branchName);
    } catch (const std::runtime_error &e) {
        QMessageBox::critical(this, tr("Error"), tr(e.what()));
    }
}

void GitViewWindow::testAmend() {
    auto deca = _repo.getInitialCommit()->getChildren();
    auto dete1 = *deca.begin();
    auto dete2 = *dete1->getChildren().begin();
    dete2->amend(dete2->getAuthor(), "test!");
}

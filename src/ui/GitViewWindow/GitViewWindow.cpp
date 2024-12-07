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
    connect(ui.mergeButton, &QPushButton::clicked, this, &GitViewWindow::executeMerge);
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

    commitDialog.exec();
    bool ok = commitDialog.result() == QDialog::Accepted;

    if (!ok) {
        return;
    }

    try {
        std::string msg = dialogUi.textEdit->toPlainText().toStdString();
        git::Author author("Jane Doe",
                           "Jane Doe's mail");  // TODO: dodati getter za autora u klasu Repository
        if (msg.empty()) {
            throw std::runtime_error("Commit message cannot be empty.");
        }
        _repo.commit(msg, author);
    } catch (const std::runtime_error &e) {
        QMessageBox::critical(this, tr("Error"), tr(e.what()));  // TODO: fix text wrapping
    }

    // TODO: dodati ažuriranje boje fajlovima
}

void GitViewWindow::executeMerge() {
    const std::vector<std::unique_ptr<git::Branch>>& branches = _repo.getBranches();
    git::Branch* currentBranch = nullptr;
    git::Branch* targetBranch = nullptr;
    QString currentBranchName;
    QString targetBranchName;
    std::vector<std::string> refs;

    for (const auto &branch : branches) {
        const git::Branch &branchObject = *branch.get();
        if (branchObject.getBranchName() == "main") {
            currentBranch = branch.get();
            refs.push_back(currentBranch->getBranchName());
            currentBranchName = QString::fromStdString(currentBranch->getBranchName());
        }
        else if (branchObject.getBranchName() == "dev") {
            targetBranch = branch.get();
            refs.push_back(targetBranch->getBranchName());
            targetBranchName = QString::fromStdString(targetBranch->getBranchName());
        }
    }

    // Get references for the branches to merge using getBranchReference()
    std::vector<git_reference*> branchRefs;
    for (const auto& branch : refs) {
        git::Branch* branchObject = nullptr;
        if (branch == "main") {
            branchObject = currentBranch;
        } else if (branch == "dev") {
            branchObject = targetBranch;
        }

        if (branchObject) {
            git_reference* ref = branchObject->getBranchReference();
            branchRefs.push_back(ref);
        }
    }

    QMessageBox::StandardButton reply = QMessageBox::question(
        this, tr("Confirm Merge"),
        tr("Do you want to merge branch '%1' into '%2'?").arg(targetBranchName, currentBranchName),
        QMessageBox::Yes | QMessageBox::No);

    if (reply != QMessageBox::Yes) {
        return;
    }

    // Merge using references
    std::vector<std::string> refStrings;
    for (auto& ref : branchRefs) {
        refStrings.push_back(git_reference_name(ref));
    }

    for (const auto &ref : refStrings) {
        std::cout << ref << std::endl;
    }


    currentBranch->merge(refStrings, false);

    QMessageBox::information(this, tr("Merge Success"),
                             tr("Branch '%1' has been successfully merged into '%2'.")
                                 .arg(targetBranchName, currentBranchName));
}


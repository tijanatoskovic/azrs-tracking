#include "GitViewWindow.hpp"
#include <QScrollBar>
#include <QMessageBox>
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

    auto rect             = _gitTreeScene.itemsBoundingRect();
    const auto rectOrigin = rect.topLeft();
    rect.setTopLeft(QPoint(0, 0));
    rect.setSize(rect.size() + QSizeF(rectOrigin.x(), rectOrigin.y()));

    _gitTreeScene.setSceneRect(rect);
    ui.gitGraphicsView->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    ui.gitGraphicsView->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    ui.gitGraphicsView->setRenderHint(QPainter::Antialiasing);
    ui.gitGraphicsView->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    ui.gitFilesView->setModel(&_model);

    _deletedFiles = _repo.getDeletedFiles();

    auto drawDir = [this] {
        const git::Directory &_currentDirectory = _repo.getDirectory();
        _model.setHorizontalHeaderLabels({QString::fromStdString(_currentDirectory.getName())});
        populateTree(_model.invisibleRootItem(), _currentDirectory);

        for (const auto &file : _deletedFiles) {
            auto *nameItem = new QStandardItem(QString::fromStdString(file));
            nameItem->setForeground(Qt::red);
            _model.appendRow(nameItem);
        }
    };

    drawDir();
    _repo.addFileCallback([this, drawDir](const std::string &) {
        _repo.updateFiles();
        _model.clear();
        drawDir();
    });

    _watcherThread = std::make_unique<std::thread>([&] { _repo.loop(); });

    connect(ui.actionBack, &QAction::triggered, this, &GitViewWindow::backToMainWindow);

    connect(ui.actionSystem, &QAction::triggered, [] { palette::set("system"); });
    connect(ui.actionDark, &QAction::triggered, [] { palette::set("dark"); });
    connect(ui.actionLight, &QAction::triggered, [] { palette::set("light"); });

    connect(ui.commitButton, &QPushButton::clicked, this, &GitViewWindow::createCommit);
    connect(ui.branchButton, &QPushButton::clicked, this, &GitViewWindow::createNewBranch);
}

void GitViewWindow::backToMainWindow() {
    _mainWindow = std::make_unique<MainWindow>();
    _mainWindow->show();
    close();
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
    QString displayText = nullptr;
    QStandardItem *nameItem = nullptr;
    for (const auto &file : directory.getFiles()) {
        QColor color        = textBrush(file->getStatus());
        displayText = QString::fromStdString(file->getName());

        nameItem = new QStandardItem(displayText);
        if (file->getStatus() == git::File::Status::CURRENT) {
            parentItem->appendRow(nameItem);
        } else {
            nameItem->setForeground(color);
            parentItem->appendRow(nameItem);
        }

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
        QMessageBox::critical(this, tr("Error"), tr(e.what()));  //TODO: fix text wrapping
    }
}

void GitViewWindow::createNewBranch() {
    QDialog branchDialog(this);
    Ui::BranchDialog dialog;

    dialog.setupUi(&branchDialog);
    branchDialog.exec();

    if (branchDialog.result() != QDialog::Accepted) {
        return;
    }

    try {
        const std::string branchName = dialog.leBranch->text().toStdString();

        if (branchName.empty()) {
            throw std::runtime_error("Branch must have a name");
        }

        _repo.addBranch(branchName);
    } catch (const std::runtime_error &e) {
        QMessageBox::critical(this, tr("Error"), tr(e.what()));
    }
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

    std::vector<git_reference*> branchRefs;
    for (const auto& branch : refs) {
        git::Branch* branchObject = nullptr;
        if (branch == "dev") {
            branchObject = targetBranch;
        }

        if (branchObject) {
            git_reference* ref = branchObject->getBranchReference();
            branchRefs.push_back(ref);
        }
    }

    std::vector<std::string> refStrings;
    for (auto& ref : branchRefs) {
        refStrings.push_back(git_reference_name(ref));
    }

    currentBranch->checkout(currentBranch);
    currentBranch->merge();

    QMessageBox::information(this, tr("Merge Success"),
                             tr("Branch '%1' has been successfully merged into '%2'.")
                                 .arg(targetBranchName, currentBranchName));
}


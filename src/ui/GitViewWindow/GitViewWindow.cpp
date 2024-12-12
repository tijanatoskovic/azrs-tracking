#include "GitViewWindow.hpp"

#include <QScrollBar>
#include <QStandardItemModel>
#include <QTreeView>
#include <QDialog>
#include <QMessageBox>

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
    connect(ui.stashPush, &QPushButton::clicked, this, &GitViewWindow::stashPush);

    connect(ui.stashPush, &QPushButton::clicked, this, &GitViewWindow::stashPop);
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
        git::Author author("Jane Doe", "Jane Doe's mail");   // TODO: dodati getter za autora u klasu Repository
        if (msg.empty()) {
            throw std::runtime_error("Commit message cannot be empty.");
        }
        _repo.commit(msg, author);
    } catch (const std::runtime_error &e) {
        QMessageBox::critical(this, tr("Error"), tr(e.what())); // TODO: fix text wrapping
    }

    // TODO: dodati ažuriranje boje fajlovima
}

void GitViewWindow::stashPush() {
    _repo.stashPush();
}

void GitViewWindow::stashPop() {
    _repo.stashPop();
}

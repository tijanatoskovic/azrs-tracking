#include "GitViewWindow.hpp"

#include <QStandardItemModel>
#include <QTreeView>

#include "git/File/File.hpp"
#include "ui/GitTreeScene/GitTreeScene.hpp"

GitViewWindow::GitViewWindow(const std::string &repoPath, QWidget *parent)
    : QMainWindow(parent),
      _repo(repoPath),
      _model(this),
      _gitTreeScene(_repo, this),
      _mainWindow(nullptr) {
    ui.setupUi(this);

    _gitTreeScene.setSceneRect(ui.gitGraphicsView->rect());
    ui.gitGraphicsView->setScene(&_gitTreeScene);
    ui.gitGraphicsView->setRenderHint(QPainter::Antialiasing);
    ui.gitGraphicsView->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    ui.gitFilesView->setModel(&_model);

    const git::Directory &_currentDirectory = _repo.getDirectory();

    _model.setHorizontalHeaderLabels({QString::fromStdString(_currentDirectory.getName())});
    populateTree(_model.invisibleRootItem(), _currentDirectory);

    connect(ui.actionBack, &QAction::triggered, this, &GitViewWindow::backToMainWindow);
}

void GitViewWindow::backToMainWindow() {
    _mainWindow = std::make_unique<MainWindow>();
    _mainWindow->show();
    close();
}

QBrush GitViewWindow::textBrush(git::File::Status status) const {
    switch (status) {
        case git::File::Status::ADDED:
            return QBrush(QColor(144, 238, 144), Qt::SolidPattern);
        case git::File::Status::MODIFIED:
            return QBrush(QColor(255, 140, 0),Qt::SolidPattern);
        case git::File::Status::CURRENT:
            return QBrush(Qt::white, Qt::SolidPattern);
        default:
            return QBrush(QColor(128, 128, 128), Qt::SolidPattern);
    }
}

void GitViewWindow::populateTree(QStandardItem *parentItem, const git::Directory &directory) {
    git::File::Status directoryStatus = directory.getStatus();

    for (const auto &file : directory.getFiles()) {
        git::File::Status status = file->getStatus();
        QBrush backgroundBrush = textBrush(status);
        QString displayText = QString::fromStdString(file->getName());

        QStandardItem *nameItem = new QStandardItem(displayText);
        nameItem->setForeground(backgroundBrush);
        parentItem->appendRow(nameItem);

        if (const git::Directory *dir = dynamic_cast<const git::Directory *>(file.get())) {
            populateTree(nameItem, *dir);
        }
    }

    parentItem->setForeground(textBrush(directoryStatus));

}


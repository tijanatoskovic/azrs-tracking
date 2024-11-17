#include "gitviewwindow.hpp"

#include <QStandardItemModel>
#include <QTreeView>

#include "ui/gittreescene/gittreescene.hpp"
#include "ui_gitviewwindow.h"

GitViewWindow::GitViewWindow(const std::string &repoPath, QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::GitViewWindow)
    , _gitTreeScene(new GitTreeScene(parent))
    , _mainWindow(nullptr)
    , _repo(repoPath)
    , _model(this)
{
    ui->setupUi(this);

    _gitTreeScene->setSceneRect(ui->gitGraphicsView->rect());
    ui->gitGraphicsView->setScene(_gitTreeScene);
    connect(ui->actionBack, &QAction::triggered, this, &GitViewWindow::backToMainWindow);

    git::Directory _currentDirectory= _repo.getDirectory();

    _model.setHorizontalHeaderLabels({ QString::fromStdString(_currentDirectory.getName()) });

    populateTree(_model.invisibleRootItem(), _currentDirectory);

    ui->gitFilesView->setModel(&_model);
    ui->gitFilesView->setAnimated(true);
    ui->gitFilesView->setEditTriggers(QAbstractItemView::NoEditTriggers);

}

GitViewWindow::~GitViewWindow()
{
    delete _gitTreeScene;
    delete ui;
    delete _mainWindow;
}

void GitViewWindow::backToMainWindow() {
    _mainWindow = new MainWindow();
    _mainWindow->show();
    close();
}

void GitViewWindow::populateTree(QStandardItem *parentItem, const git::Directory &directory)
{
    for (const auto &file : directory.getFiles()) {
        QStandardItem *nameItem = new QStandardItem(QString::fromStdString(file->getName()));

        if(const git::Directory *dir = dynamic_cast<const git::Directory *>(file.get())) {
            parentItem->appendRow(nameItem);
            populateTree(nameItem, *dir);
        }
        else {
        parentItem->appendRow(nameItem);
        }
    }
}

// TODO:
/*
    It is possible to give the view hints about the data it is handling in order to improve its performance
 when displaying large numbers of items. One approach that can be taken for views that are intended to display
items with equal heights is to set the uniformRowHeights property to true.
*/

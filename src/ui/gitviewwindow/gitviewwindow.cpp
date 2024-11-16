#include "gitviewwindow.hpp"
#include "ui_gitviewwindow.h"
#include "../gittreescene/gittreescene.hpp"
#include "../../git/Repository.hpp"
#include <QTreeView>
#include <QStandardItemModel>

GitViewWindow::GitViewWindow(const std::string &repoPath, QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::GitViewWindow)
    , _gitTreeScene(new GitTreeScene(parent))
    , _mainWindow(nullptr)
    , _repo(repoPath)
    , _currentDirectory(nullptr)
{
    ui->setupUi(this);

    _gitTreeScene->setSceneRect(ui->gitGraphicsView->rect());
    ui->gitGraphicsView->setScene(_gitTreeScene);
    connect(ui->actionBack, &QAction::triggered, this, &GitViewWindow::backToMainWindow);

    loadDirectory(repoPath);
}

GitViewWindow::~GitViewWindow()
{
    delete _gitTreeScene;
    delete ui;
    delete _mainWindow;
    delete _currentDirectory;
}

void GitViewWindow::backToMainWindow() {
    _mainWindow = new MainWindow();
    _mainWindow->show();
    close();
}

void GitViewWindow::loadDirectory(const std::string &dirPath)
{
    if (_currentDirectory) {
        delete _currentDirectory;
    }

    _currentDirectory = new Directory(dirPath);

    QStandardItemModel *model = new QStandardItemModel(this);
    model->setHorizontalHeaderLabels({ "Name" });

    QStandardItem *rootItem = new QStandardItem(QString::fromStdString(_currentDirectory->getName()));
    rootItem->setData(QString::fromStdString(dirPath));
    model->appendRow({ rootItem });

    populateTree(rootItem, *_currentDirectory);

    ui->gitFilesView->setModel(model);
    ui->gitFilesView->setAnimated(true);
    ui->gitFilesView->setEditTriggers(QAbstractItemView::NoEditTriggers);
}

void GitViewWindow::populateTree(QStandardItem *parentItem, const Directory &directory)
{
    for (const File &file : directory.getFiles()) {
        QStandardItem *nameItem = new QStandardItem(QString::fromStdString(file.getName()));

        if (std::filesystem::is_directory(file.getPath())) {
            parentItem->appendRow(nameItem);

            Directory subDir(file.getPath());
            populateTree(nameItem, subDir);

        } else {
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

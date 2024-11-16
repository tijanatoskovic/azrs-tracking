#include "gitviewwindow.hpp"
#include "ui_gitviewwindow.h"
#include "../gittreescene/gittreescene.hpp"
#include "/home/asuka/disk/GitMosaic/src/git/Repository.hpp"

GitViewWindow::GitViewWindow(const std::string &repoPath, QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::GitViewWindow)
    , _gitTreeScene(new GitTreeScene(parent))
    , _mainWindow(nullptr)
    , _repo(repoPath)
{
    ui->setupUi(this);

    _gitTreeScene->setSceneRect(ui->gitGraphicsView->rect());
    ui->gitGraphicsView->setScene(_gitTreeScene);
    connect(ui->actionBack, &QAction::triggered, this, &GitViewWindow::backToMainWindow);
}

GitViewWindow::~GitViewWindow()
{
    delete ui;
    delete _mainWindow;
}

void GitViewWindow::backToMainWindow() {
    _mainWindow = new MainWindow();
    _mainWindow->show();
    close();
}


#include "gitviewwindow.hpp"
#include "ui_gitviewwindow.h"
#include "../gittreescene/gittreescene.hpp"

GitViewWindow::GitViewWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::GitViewWindow)
    , _gitTreeScene(new GitTreeScene(parent))
{
    ui->setupUi(this);

    _gitTreeScene->setSceneRect(ui->gitGraphicsView->rect());
    ui->gitGraphicsView->setScene(_gitTreeScene);
}

GitViewWindow::~GitViewWindow()
{
    delete ui;
}

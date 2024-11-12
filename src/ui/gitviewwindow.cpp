#include "gitviewwindow.hpp"
#include "ui_gitviewwindow.h"

GitViewWindow::GitViewWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::GitViewWindow)
{
    ui->setupUi(this);
}

GitViewWindow::~GitViewWindow()
{
    delete ui;
}

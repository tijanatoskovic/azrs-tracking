#include "../mainwindow/mainwindow.hpp"

#include "./ui_mainwindow.h"

#include "../gitviewwindow/gitviewwindow.hpp"

MainWindow::MainWindow(QWidget *parent):
    QMainWindow(parent),
    ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    connect(ui->open_button, &QPushButton::clicked, this, &MainWindow::openNewWindow);
}

MainWindow::~MainWindow()
{
    delete ui;
    delete w;
}

void MainWindow::openNewWindow(){
    w->show();
    this->close();
}


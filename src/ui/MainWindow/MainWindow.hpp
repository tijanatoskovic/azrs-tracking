#ifndef MAINWINDOW_HPP
#define MAINWINDOW_HPP

#include <QMainWindow>

#include "ui/GitViewWindow/GitViewWindow.hpp"
#include "ui_MainWindow.h"

class GitViewWindow;

class MainWindow : public QMainWindow {
    Q_OBJECT

   public:
    MainWindow(QWidget *parent = nullptr);

    void openNewWindow(const std::string &path);

   private slots:
    void open();
    void clone();
    void newRepo();

   private:
    Ui::MainWindow ui;
    std::unique_ptr<GitViewWindow> _gitViewWindow;
};
#endif  // MAINWINDOW_HPP

#ifndef GITVIEWWINDOW_HPP
#define GITVIEWWINDOW_HPP

#include <QMainWindow>
#include <QGraphicsScene>

#include "../mainwindow/mainwindow.hpp"
#include "../../git/Repository.hpp"

namespace Ui {
class GitViewWindow;
}

class MainWindow;

class GitViewWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit GitViewWindow(const std::string &repoPath, QWidget *parent = nullptr);
    ~GitViewWindow();

private slots:
    void backToMainWindow();

private:
    git::Repository _repo;
    Ui::GitViewWindow *ui;
    QGraphicsScene *_gitTreeScene;
    MainWindow *_mainWindow;
};

#endif // GITVIEWWINDOW_HPP

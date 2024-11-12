#ifndef GITVIEWWINDOW_HPP
#define GITVIEWWINDOW_HPP

#include <QMainWindow>
#include <QGraphicsScene>

#include "../mainwindow/mainwindow.hpp"

namespace Ui {
class GitViewWindow;
}

class MainWindow;

class GitViewWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit GitViewWindow(QWidget *parent = nullptr);
    ~GitViewWindow();

private slots:
    void backToMainWindow();

private:
    Ui::GitViewWindow *ui;
    QGraphicsScene *_gitTreeScene;
    MainWindow *_mainWindow;
};

#endif // GITVIEWWINDOW_HPP

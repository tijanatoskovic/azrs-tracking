#ifndef MAINWINDOW_HPP
#define MAINWINDOW_HPP

#include <QMainWindow>

#include "../gitviewwindow/gitviewwindow.hpp"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void openNewWindow();

private:
    Ui::MainWindow *ui;
    GitViewWindow *w = new GitViewWindow();
};
#endif // MAINWINDOW_HPP

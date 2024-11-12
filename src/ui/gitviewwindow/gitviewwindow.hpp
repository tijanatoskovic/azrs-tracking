#ifndef GITVIEWWINDOW_HPP
#define GITVIEWWINDOW_HPP

#include <QMainWindow>
#include <QGraphicsScene>

namespace Ui {
class GitViewWindow;
}

class GitViewWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit GitViewWindow(QWidget *parent = nullptr);
    ~GitViewWindow();

private:
    Ui::GitViewWindow *ui;
    QGraphicsScene *_gitTreeScene;
};

#endif // GITVIEWWINDOW_HPP

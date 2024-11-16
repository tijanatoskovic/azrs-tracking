#ifndef GITVIEWWINDOW_HPP
#define GITVIEWWINDOW_HPP

#include <QMainWindow>
#include <QGraphicsScene>
#include <QStandardItem>

#include <filesystem>

#include "../mainwindow/mainwindow.hpp"
#include "../../git/Repository.hpp"
#include "../../git/File.hpp"
#include "../../git/Directory.hpp"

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
    void loadDirectory(const std::string& dirPath);
    void populateTree(QStandardItem *parentItem, const Directory &directory);

private slots:
    void backToMainWindow();

private:
    git::Repository _repo;
    Ui::GitViewWindow *ui;
    QGraphicsScene *_gitTreeScene;
    MainWindow *_mainWindow;
    Directory *_currentDirectory;
};

#endif // GITVIEWWINDOW_HPP

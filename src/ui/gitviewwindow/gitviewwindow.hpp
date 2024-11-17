#ifndef GITVIEWWINDOW_HPP
#define GITVIEWWINDOW_HPP

#include <QMainWindow>
#include <QGraphicsScene>
#include <QStandardItem>
#include <QStandardItemModel>

#include <filesystem>

#include "ui/mainwindow/mainwindow.hpp"
#include "git/Repository/Repository.hpp"
#include "git/File/File.hpp"
#include "git/Directory/Directory.hpp"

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
    void populateTree(QStandardItem *parentItem, const git::Directory &directory);

private slots:
    void backToMainWindow();

private:
    git::Repository _repo;
    Ui::GitViewWindow *ui;
    QGraphicsScene *_gitTreeScene;
    MainWindow *_mainWindow;
    QStandardItemModel _model;
};

#endif // GITVIEWWINDOW_HPP

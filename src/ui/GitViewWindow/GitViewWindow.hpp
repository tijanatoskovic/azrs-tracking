#ifndef GITVIEWWINDOW_HPP
#define GITVIEWWINDOW_HPP

#include <QStandardItemModel>
#include <filesystem>

#include "git/Directory/Directory.hpp"
#include "git/Repository/Repository.hpp"
#include "ui/GitTreeScene/GitTreeScene.hpp"
#include "ui/MainWindow/MainWindow.hpp"
#include "ui_GitViewWindow.h"

class MainWindow;

class GitViewWindow : public QMainWindow {
    Q_OBJECT

   public:
    explicit GitViewWindow(const std::string &repoPath, QWidget *parent = nullptr);

    git::File::Status populateTree(QStandardItem *parentItem, const git::Directory &directory);
    QBrush textBrush(git::File::Status status) const;
    git::File::Status combineStatus(git::File::Status current, git::File::Status child) const;

   private slots:
    void backToMainWindow();

   private:
    Ui::GitViewWindow ui;
    git::Repository _repo;
    QStandardItemModel _model;
    GitTreeScene _gitTreeScene;
    std::unique_ptr<MainWindow> _mainWindow;
};

#endif  // GITVIEWWINDOW_HPP

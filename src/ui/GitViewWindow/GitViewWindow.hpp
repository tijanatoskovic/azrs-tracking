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

   private slots:
    void backToMainWindow();
    void setSystemTheme();
    void setDarkTheme();
    void setLightTheme();
    void createCommit();
    void createNewBranch();
    void testAmend();

   private:
    static void populateTree(QStandardItem *parentItem, const git::Directory &directory);
    static QColor textBrush(git::File::Status status);

    Ui::GitViewWindow ui;
    git::Repository _repo;
    QStandardItemModel _model;
    GitTreeScene _gitTreeScene;
    std::unique_ptr<MainWindow> _mainWindow;
};

#endif  // GITVIEWWINDOW_HPP

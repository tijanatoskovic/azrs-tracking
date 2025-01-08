#ifndef GITVIEWWINDOW_HPP
#define GITVIEWWINDOW_HPP

#include <QStandardItemModel>
#include <filesystem>
#include <thread>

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
    GitViewWindow(const GitViewWindow &) = delete;
    GitViewWindow(GitViewWindow &&)      = delete;

    ~GitViewWindow() override;

    GitViewWindow &operator=(const GitViewWindow &) = delete;
    GitViewWindow &operator=(GitViewWindow &&)      = delete;

   private slots:
    void backToMainWindow();
    void createCommit();
    void createNewBranch();
    void showContextMenu(const QPoint &point);
    void addFile(const git::File *file);
    void handleComboBox(int idx) const;
    void redraw();
    void updateFileTree();
    void pull();
    void push() const;
    void repoSettings();

   signals:
    void gitRedraw();
    void filesRedraw();

   private:
    static void populateTree(QStandardItem *parentItem, const git::Directory &directory);
    static QColor textBrush(git::File::Status status);
    void updateIcons(const std::string &theme);
    void fillComboBox(const std::string &path1, const std::string &path2) const;

    Ui::GitViewWindow ui;
    git::Repository _repo;
    QStandardItemModel _model;
    GitTreeScene _gitTreeScene;
    std::unique_ptr<MainWindow> _mainWindow;
    std::unique_ptr<std::thread> _watcherThread;
    std::vector<std::string> _deletedFiles;
};

#endif  // GITVIEWWINDOW_HPP

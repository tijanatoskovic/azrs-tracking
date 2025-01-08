#include "GitViewWindow.hpp"

#include <QMessageBox>
#include <QScrollBar>
#include <QStandardItemModel>
#include <QStyleHints>
#include <QTreeView>

#include "git/File/File.hpp"
#include "ui/GitTreeScene/GitTreeScene.hpp"
#include "ui/palette.hpp"
#include "ui_BranchDialog.h"
#include "ui_CommitDialog.h"
#include "SettingsDialog.hpp"
#include "ui_SettingsDialog.h"

GitViewWindow::GitViewWindow(const std::string &repoPath, QWidget *parent)
    : QMainWindow(parent),
      ui(),
      _repo(repoPath),
      _model(this),
      _gitTreeScene(&_repo, this),
      _mainWindow(nullptr) {
    ui.setupUi(this);

    ui.gitGraphicsView->setScene(&_gitTreeScene);

    auto rect             = _gitTreeScene.itemsBoundingRect();
    const auto rectOrigin = rect.topLeft();
    rect.setTopLeft(QPoint(0, 0));
    rect.setSize(rect.size() + QSizeF(rectOrigin.x(), rectOrigin.y()));

    _gitTreeScene.setSceneRect(rect);
    ui.gitGraphicsView->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    ui.gitGraphicsView->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    ui.gitGraphicsView->setRenderHint(QPainter::Antialiasing);
    ui.gitGraphicsView->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    ui.gitGraphicsView->verticalScrollBar()->setSliderPosition(0);
    ui.gitGraphicsView->horizontalScrollBar()->setSliderPosition(0);
    ui.gitFilesView->setModel(&_model);
    ui.gitFilesView->setContextMenuPolicy(Qt::CustomContextMenu);

    updateIcons("system");

    _deletedFiles = _repo.getDeletedFiles();

    updateFileTree();
    _repo.addFileCallback([this](const std::string &) { emit filesRedraw(); });

    _repo.addGitCallback([this] { emit gitRedraw(); });

    _watcherThread = std::make_unique<std::thread>([&] { _repo.loop(); });

    connect(ui.actionBack, &QAction::triggered, this, &GitViewWindow::backToMainWindow);

    connect(ui.actionSystem, &QAction::triggered, [this] {
        palette::set("system");
        updateIcons("system");
    });
    connect(ui.actionDark, &QAction::triggered, [this] {
        palette::set("dark");
        updateIcons("dark");
    });
    connect(ui.actionLight, &QAction::triggered, [this] {
        palette::set("light");
        updateIcons("light");
    });
    connect(ui.comboBoxStash, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            &GitViewWindow::handleComboBox);

    connect(ui.actionSystem, &QAction::triggered, [] { palette::set("system"); });
    connect(ui.actionDark, &QAction::triggered, [] { palette::set("dark"); });
    connect(ui.actionLight, &QAction::triggered, [] { palette::set("light"); });
    connect(ui.actionSettings, &QAction::triggered, this, &GitViewWindow::repoSettings);

    connect(ui.commitButton, &QPushButton::clicked, this, &GitViewWindow::createCommit);
    connect(ui.branchButton, &QPushButton::clicked, this, &GitViewWindow::createNewBranch);
    connect(ui.pullButton, &QPushButton::clicked, this, &GitViewWindow::pull);
    connect(ui.pushButton, &QPushButton::clicked, this, &GitViewWindow::push);
    connect(ui.gitFilesView, &QTreeView::customContextMenuRequested, this,
            &GitViewWindow::showContextMenu);

    connect(this, &GitViewWindow::gitRedraw, this, &GitViewWindow::redraw);
    connect(this, &GitViewWindow::filesRedraw, this, &GitViewWindow::updateFileTree);
}

GitViewWindow::~GitViewWindow() {
    _repo.stop();
    _watcherThread->join();
}

void GitViewWindow::backToMainWindow() {
    _mainWindow = std::make_unique<MainWindow>();
    _mainWindow->show();
    close();
}

QColor GitViewWindow::textBrush(const git::File::Status status) {
    switch (status) {
        case git::File::Status::CURRENT:
            return Qt::darkGray;
        case git::File::Status::IGNORED:
            return Qt::gray;
        case git::File::Status::MODIFIED:
            return {255, 140, 0};
        case git::File::Status::ADDED:
            return {144, 238, 144};
        default:
            throw std::runtime_error("Unknown file status");
    }
}

void GitViewWindow::populateTree(QStandardItem *parentItem, const git::Directory &directory) {
    QString displayText     = nullptr;
    QStandardItem *nameItem = nullptr;
    for (const auto &file : directory.getFiles()) {
        QColor color = textBrush(file->getStatus());
        displayText  = QString::fromStdString(file->getName());

        nameItem = new QStandardItem(displayText);

        nameItem->setData(QVariant::fromValue(static_cast<void *>(file.get())), Qt::UserRole);

        if (file->getStatus() == git::File::Status::CURRENT) {
            parentItem->appendRow(nameItem);
        } else {
            nameItem->setForeground(color);
            parentItem->appendRow(nameItem);
        }

        if (const auto *dir = dynamic_cast<const git::Directory *>(file.get())) {
            populateTree(nameItem, *dir);
        }
    }
}

void GitViewWindow::createCommit() {
    QDialog commitDialog = QDialog(this);
    Ui::CommitDialog dialogUi;

    dialogUi.setupUi(&commitDialog);

    dialogUi.teCommit->setFocus();

    commitDialog.exec();
    bool ok = commitDialog.result() == QDialog::Accepted;

    if (!ok) {
        return;
    }

    try {
        std::string msg    = dialogUi.teCommit->toPlainText().toStdString();
        git::Author author = _repo.getAuthor();

        if (msg.empty()) {
            throw std::runtime_error("Commit message cannot be empty.");
        }

        _repo.commit(msg, author);

        _repo.updateFileStatus();
        const git::Directory &_currentDirectory = _repo.getDirectory();
        _model.clear();
        populateTree(_model.invisibleRootItem(), _currentDirectory);

    } catch (const std::runtime_error &e) {
        QMessageBox::critical(this, tr("Error"), tr(e.what()));  // TODO: fix text wrapping
    }
}

void GitViewWindow::createNewBranch() {
    QDialog branchDialog(this);
    Ui::BranchDialog dialog;

    dialog.setupUi(&branchDialog);
    branchDialog.exec();

    if (branchDialog.result() != QDialog::Accepted) {
        return;
    }

    try {
        const std::string branchName = dialog.leBranch->text().toStdString();

        if (branchName.empty()) {
            throw std::runtime_error("Branch must have a name");
        }
        const bool checked = dialog.cbCheckout->isChecked();
        const git::Branch *branch = _repo.addBranch(branchName);
        if (checked) {
            branch->checkout();
        }

    } catch (const std::runtime_error &e) {
        QMessageBox::critical(this, tr("Error"), tr(e.what()));
    }
}

void GitViewWindow::showContextMenu(const QPoint &point) {
    // determine which item was clicked
    const QModelIndex index = ui.gitFilesView->indexAt(point);
    if (index.isValid()) {
        const QStandardItem *item = _model.itemFromIndex(index);
        // QStandardItem --> File
        auto *file = static_cast<git::File *>(item->data(Qt::UserRole).value<void *>());
        if (file != nullptr) {
            QMenu menu(this);
            const QAction *addAction = menu.addAction("add");
            connect(addAction, &QAction::triggered, this, [this, file]() { addFile(file); });
            QAction *cancelAction = menu.addAction("cancel");
            connect(cancelAction, &QAction::triggered, &menu, &QMenu::close);

            menu.exec(ui.gitFilesView->viewport()->mapToGlobal(point));
        }
    }
}

void GitViewWindow::addFile(const git::File *file) {
    _repo.addToStageArea(file);
}

void GitViewWindow::updateIcons(const std::string &theme) {
    // prevent triggering action when theme is changed
    ui.comboBoxStash->blockSignals(true);
    // added placeholder for comboBox
    ui.comboBoxStash->clear();
    ui.comboBoxStash->addItem(tr("Select an action"));
    ui.comboBoxStash->setItemData(0, QVariant(0), Qt::UserRole - 1);
    if (theme == "system") {
        auto const scheme = QGuiApplication::styleHints()->colorScheme();
        if (scheme == Qt::ColorScheme::Dark) {
            ui.pullButton->setIcon(QIcon(":/icons/pull_w.png"));
            ui.pushButton->setIcon(QIcon(":/icons/push_w.png"));
            fillComboBox(":/icons/stash_w.svg", ":/icons/pop_w.svg");
        } else {
            ui.pullButton->setIcon(QIcon(":/icons/pull_b.png"));
            ui.pushButton->setIcon(QIcon(":/icons/push_b.png"));
            fillComboBox(":/icons/stash_b.svg", ":/icons/pop_b.svg");
        }
    } else if (theme == "dark") {
        ui.pullButton->setIcon(QIcon(":/icons/pull_w.png"));
        ui.pushButton->setIcon(QIcon(":/icons/push_w.png"));
        fillComboBox(":/icons/stash_w.svg", ":/icons/pop_w.svg");
    } else {
        ui.pullButton->setIcon(QIcon(":/icons/pull_b.png"));
        ui.pushButton->setIcon(QIcon(":/icons/push_b.png"));
        fillComboBox(":/icons/stash_b.svg", ":/icons/pop_b.svg");
    }
    ui.comboBoxStash->blockSignals(false);
    disconnect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, nullptr, nullptr);
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, [this] {
        palette::set("system");
        updateIcons("system");
    });
}

void GitViewWindow::handleComboBox(int idx) const {
    if (idx == 0) {
        return;
    }

    if (ui.comboBoxStash->itemText(idx) == "stash") {
        try {
            _repo.stashPush();
        } catch (const std::runtime_error &e) {
            QMessageBox::critical(nullptr, tr("Error"), QString::fromStdString(e.what()));
        }
    } else {
        try {
            _repo.stashPop();
        } catch (const std::runtime_error &e) {
            QMessageBox::critical(nullptr, tr("Error"), QString::fromStdString(e.what()));
        }
    }
    ui.comboBoxStash->setCurrentIndex(0);
}

void GitViewWindow::redraw() {
    _repo.updateCommits();
    _gitTreeScene.redraw();
    updateFileTree();
}

void GitViewWindow::updateFileTree() {
    _model.clear();
    _repo.updateFiles();

    const git::Directory &_currentDirectory = _repo.getDirectory();
    _model.setHorizontalHeaderLabels({QString::fromStdString(_currentDirectory.getName())});
    populateTree(_model.invisibleRootItem(), _currentDirectory);

    for (const auto &file : _deletedFiles) {
        auto *nameItem = new QStandardItem(QString::fromStdString(file));
        nameItem->setForeground(Qt::red);
        _model.appendRow(nameItem);
    }
}

void GitViewWindow::fillComboBox(const std::string &path1, const std::string &path2) const {
    ui.comboBoxStash->addItem(QIcon(path1.c_str()), tr("stash"));
    ui.comboBoxStash->addItem(QIcon(path2.c_str()), tr("pop"));
}

void GitViewWindow::pull() {
    try {
        _repo.pull();
    } catch (const std::runtime_error &e) {
        QMessageBox::critical(nullptr, tr("Error"), QString::fromStdString(e.what()));
    }
}

void GitViewWindow::push() const {
    try {
        _repo.push();
    } catch (const std::runtime_error &e) {
        QMessageBox::critical(nullptr, tr("Error"), QString::fromStdString(e.what()));
    }
}

void GitViewWindow::repoSettings() {
    SettingsDialog settingsDialog(&_repo, this);
    settingsDialog.exec();
}
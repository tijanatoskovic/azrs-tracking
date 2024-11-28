#include "MainWindow.hpp"

#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QInputDialog>
#include <QLabel>
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), _gitViewWindow(nullptr) {
    ui.setupUi(this);

    connect(ui.open_button, &QPushButton::clicked, this, &MainWindow::open);
    connect(ui.clone_button, &QPushButton::clicked, this, &MainWindow::clone);
    connect(ui.new_button, &QPushButton::clicked, this, &MainWindow::newRepo);
}

void MainWindow::openNewWindow(const std::string &path) {
    _gitViewWindow = std::make_unique<GitViewWindow>(path);
    _gitViewWindow->show();
    close();
}

void MainWindow::open() {
    QString repoPath = QFileDialog::getExistingDirectory(
        this, tr("Open Repository..."), QDir::homePath(),
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
    if (repoPath == nullptr) {
        return;
    }

    try {
        openNewWindow(repoPath.toStdString());
    } catch (const std::runtime_error &e) {
        QMessageBox::critical(this, tr("Error"), e.what());
    }
}

void MainWindow::clone() {
    QDialog openDialog = QDialog(this);
    QVBoxLayout qvBoxLayout(&openDialog);
    QLineEdit leUrl;
    QLineEdit lePath;
    QPushButton pbOpen(tr("Open"));
    QHBoxLayout qhBoxLayout;
    QDialogButtonBox btns(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);

    openDialog.setMinimumSize(400, 250);

    qvBoxLayout.addStretch();
    qvBoxLayout.addWidget(new QLabel(tr("URL:")));
    qvBoxLayout.addWidget(&leUrl);
    qvBoxLayout.addWidget(new QLabel(tr("Path:")));
    qvBoxLayout.addLayout(&qhBoxLayout);

    qhBoxLayout.addWidget(&lePath);
    qhBoxLayout.addWidget(&pbOpen);
    qhBoxLayout.setContentsMargins(0, 0, 0, 20);
    qvBoxLayout.addStretch();
    qvBoxLayout.addWidget(&btns);

    connect(&btns, &QDialogButtonBox::accepted, &openDialog, &QDialog::accept);
    connect(&btns, &QDialogButtonBox::rejected, &openDialog, &QDialog::reject);
    connect(&pbOpen, &QPushButton::clicked, [this, &lePath]() {
        QString repoPath = QFileDialog::getExistingDirectory(
            this, tr("New Repository..."), QDir::homePath(),
            QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
        if (repoPath == nullptr) {
            return;
        }

        lePath.setText(repoPath);
    });

    openDialog.exec();
    bool ok = openDialog.result() == QDialog::Accepted;

    if (!ok) {
        return;
    }

    try {
        auto path = git::Repository::cloneRepository(leUrl.text().toStdString(),
                                                     lePath.text().toStdString());
        openNewWindow(path);
    } catch (const std::runtime_error &e) {
        QMessageBox::critical(this, tr("Error"), e.what());
    }
}

void MainWindow::newRepo() {
    QString repoPath = QFileDialog::getExistingDirectory(
        this, tr("New Repository..."), QDir::homePath(),
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
    if (repoPath == nullptr) {
        return;
    }

    try {
        auto path = git::Repository::newRepository(repoPath.toStdString());
        openNewWindow(path);
    } catch (const std::runtime_error &e) {
        QMessageBox::critical(this, tr("Error"), e.what());
    }
}
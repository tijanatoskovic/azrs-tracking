#include <QApplication>

#include "ui/mainwindow/mainwindow.hpp"
#include "git/git.hpp"

int main(int argc, char *argv[]) {
    git::init();
    QApplication a(argc, argv);

    MainWindow w;
    w.show();

    auto status = a.exec();

    git::shutdown();
    return status;
}

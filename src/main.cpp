#include <QApplication>
#include <QTranslator>
#include <QFile>

#include "ui/mainwindow/mainwindow.hpp"
#include "git/git.hpp"

int main(int argc, char *argv[]) {
    git::init();
    QApplication app(argc, argv);

    QTranslator translator;
    if (translator.load(QLocale(), "GitMosaic", "_", ":/i18n")) {
        app.installTranslator(&translator);
    }

    MainWindow window;
    window.show();

    auto status = app.exec();

    git::shutdown();
    return status;
}

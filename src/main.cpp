#include <QTranslator>

#include "git/git.hpp"
#include "ui/MainWindow/MainWindow.hpp"
#include "ui/palette.hpp"

int main(int argc, char *argv[]) {
    git::init();

    qputenv("SNAP", "1");

    QApplication app(argc, argv);
    QApplication::setStyle("fusion");
    ActivePalette::get()->set("system");

    QTranslator translator;
    if (translator.load(QLocale(), "GitMosaic", "_", ":/i18n")) {
        QApplication::installTranslator(&translator);
    }

    MainWindow window;
    window.show();

    const auto status = QApplication::exec();

    git::shutdown();
    return status;
}

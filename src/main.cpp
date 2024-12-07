#include <QTranslator>
#include <iostream>

#include "git/git.hpp"
#include "ui/MainWindow/MainWindow.hpp"
#include "ui/palette.hpp"

int main(int argc, char *argv[]) {
    git::init();

    std::cout << "1\n";

    git::Deferer defer;
    defer([]() { std::cout << "2\n"; });
    defer([]() { std::cout << "3\n"; });

    std::cout << "4\n";

    QApplication const app(argc, argv);
    QApplication::setStyle("fusion");
    palette::set("system");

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

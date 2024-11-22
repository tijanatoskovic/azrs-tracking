#include <QApplication>
#include <QFile>
#include <QStyleHints>
#include <QTranslator>

#include "git/git.hpp"
#include "ui/MainWindow/MainWindow.hpp"

int main(int argc, char *argv[]) {
    git::init();
    QApplication app(argc, argv);

    Q_INIT_RESOURCE(breeze);
    auto set_theme = [&app]() {
        auto scheme   = QGuiApplication::styleHints()->colorScheme();
        QString theme = (scheme == Qt::ColorScheme::Dark) ? "dark" : "light";
        QFile file(":/" + theme + "/stylesheet.qss");
        file.open(QFile::ReadOnly | QFile::Text);
        QTextStream stream(&file);
        app.setStyleSheet(stream.readAll());
    };

    set_theme();
    QObject::connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, set_theme);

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

#include "palette.hpp"

#include <QApplication>
#include <QPalette>
#include <QStyleHints>

namespace dark {
    constexpr auto background = QColor(53, 53, 53);
    const auto light          = background.lighter(150);
    const auto dark           = background.darker(150);
    const auto mid            = background.darker(130);
    constexpr QColor black(25, 25, 25);

    const QPalette palette(Qt::white, background, light, dark, mid, Qt::white, black);
}  // namespace dark

namespace light {
    constexpr auto background = QColor(239, 239, 239);
    const auto light          = background.lighter(150);
    const auto dark           = background.darker(150);
    const auto mid            = background.darker(130);

    const QPalette palette(Qt::black, background, light, dark, mid, Qt::black, Qt::white);
}  // namespace light

void palette::set(const std::string& theme) {
    QPalette selectedPalette;

    QObject::disconnect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, nullptr,
                        nullptr);

    if (theme == "dark") {
        selectedPalette = dark::palette;
    } else if (theme == "light") {
        selectedPalette = light::palette;
    } else {
        auto const scheme = QGuiApplication::styleHints()->colorScheme();
        selectedPalette   = (scheme == Qt::ColorScheme::Dark) ? dark::palette : light::palette;
        QObject::connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged,
                         [theme]() { set(theme); });
    }

    QApplication::setPalette(selectedPalette);
}

#include "palette.hpp"

#include <QApplication>
#include <QPalette>
#include <QStyleHints>

namespace light {
    const auto red    = QColor::fromString("#C71A1A");
    const auto orange = QColor::fromString("#CE5F27");
    const auto yellow = QColor::fromString("#B38719");
    const auto green  = QColor::fromString("#3D7300");
    const auto blue   = QColor::fromString("#015D8E");
    const auto indigo = QColor::fromString("#721E99");
    const auto violet = QColor::fromString("#A32960");

    const auto background = QColor::fromString("#efefef");
    const Palette::Colors colors{
        .text             = Qt::black,
        .lightText        = QColor::fromString("#454545"),
        .background       = background,
        .light            = background.lighter(150),
        .dark             = background.darker(150),
        .mid              = background.darker(100),
        .base             = Qt::white,
        .labelColor       = blue,
        .activeLabelColor = indigo,
        .added            = green,
        .modified         = blue,
        .deleted          = red,
        .colors{red, orange, yellow, green, blue, indigo, violet},
        .iconSuffix = "b",
    };
    const Palette palette(colors);
}  // namespace light

namespace dark {
    const auto red    = QColor::fromString("#C83D2D");
    const auto orange = QColor::fromString("#E4852C");
    const auto yellow = QColor::fromString("#FAD12C");
    const auto green  = QColor::fromString("#78C035");
    const auto blue   = QColor::fromString("#76A7D4");
    const auto indigo = QColor::fromString("#CD84E0");
    const auto violet = QColor::fromString("#D55D83");

    const QColor text       = Qt::white;
    const QColor background = QColor::fromString("#353535");
    const Palette::Colors colors{
        .text             = text,
        .lightText        = text.darker(200),
        .background       = background,
        .light            = background.lighter(150),
        .dark             = background.darker(150),
        .mid              = background.lighter(100),
        .base             = QColor::fromString("#191919"),
        .labelColor       = blue,
        .activeLabelColor = indigo,
        .added            = green,
        .modified         = blue,
        .deleted          = red,
        .colors{red, orange, yellow, green, blue, indigo, violet},
        .iconSuffix = "w",
    };
    const Palette palette(colors);
}  // namespace dark

namespace pink {
    const auto red    = QColor::fromString("#C71A1A");
    const auto orange = QColor::fromString("#CE5F27");
    const auto yellow = QColor::fromString("#B38719");
    const auto green  = QColor::fromString("#3D7300");
    const auto blue   = QColor::fromString("#015D8E");
    const auto indigo = QColor::fromString("#721E99");
    const auto violet = QColor::fromString("#A32960");

    const auto pink1 = QColor::fromString("#A02C56");
    const auto pink2 = QColor::fromString("#CF4F80");
    const auto pink3 = QColor::fromString("#DA6C91");

    const QColor background = QColor::fromString("#E991AD");
    const Palette::Colors colors{
        .text             = Qt::black,
        .lightText        = QColor::fromString("#454545"),
        .background       = background,
        .light            = background.lighter(150),
        .dark             = background.darker(150),
        .mid              = background.darker(100),
        .base             = QColor::fromString("#FFE9F0"),
        .labelColor       = pink3,
        .activeLabelColor = pink1,
        .added            = green,
        .modified         = blue,
        .deleted          = red,
        .colors{pink1, pink2, pink3},
        .iconSuffix = "b",
    };
    const Palette palette(colors);
}  // namespace pink

Palette::Palette(Colors colors) : _colors(std::move(colors)) {}
QColor Palette::text() const {
    return _colors.text;
}
QColor Palette::lightText() const {
    return _colors.lightText;
}
QColor Palette::background() const {
    return _colors.background;
}
QColor Palette::light() const {
    return _colors.light;
}
QColor Palette::dark() const {
    return _colors.dark;
}
QColor Palette::mid() const {
    return _colors.mid;
}
QColor Palette::base() const {
    return _colors.base;
}
QColor Palette::labelColor() const {
    return _colors.labelColor;
}
QColor Palette::activeLabelColor() const {
    return _colors.activeLabelColor;
}
QColor Palette::added() const {
    return _colors.added;
}
QColor Palette::modified() const {
    return _colors.modified;
}
QColor Palette::deleted() const {
    return _colors.deleted;
}

QPalette Palette::palette() const {
    return {text(), background(), light(), dark(), mid(), text(), base()};
}
std::string Palette::iconSuffix() const {
    return _colors.iconSuffix;
}
std::vector<QColor> Palette::colors() const {
    return _colors.colors;
}

ActivePalette::ActivePalette() {
    set("system");
}

ActivePalette *ActivePalette::get() {
    static ActivePalette palette;
    return &palette;
}

void ActivePalette::set(const std::string &theme) {
    Palette const *old = _current;
    disconnect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, nullptr, nullptr);

    if (theme == "dark") {
        _current = &dark::palette;
    } else if (theme == "light") {
        _current = &light::palette;
    } else if (theme == "pink") {
        _current = &pink::palette;
    } else {
        if (QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark) {
            _current = &dark::palette;
        } else {
            _current = &light::palette;
        }
        connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged,
                [this, theme] { set(theme); });
    }

    if (old != _current) {
        QApplication::setPalette(_current->palette());
        emit changed();
    }
}

QColor ActivePalette::text() const {
    return _current->text();
}
QColor ActivePalette::lightText() const {
    return _current->lightText();
}
QColor ActivePalette::background() const {
    return _current->background();
}
QColor ActivePalette::light() const {
    return _current->light();
}
QColor ActivePalette::dark() const {
    return _current->dark();
}
QColor ActivePalette::mid() const {
    return _current->background();
}
QColor ActivePalette::base() const {
    return _current->base();
}
QColor ActivePalette::labelColor() const {
    return _current->labelColor();
}
QColor ActivePalette::activeLabelColor() const {
    return _current->activeLabelColor();
}
QColor ActivePalette::added() const {
    return _current->added();
}
QColor ActivePalette::modified() const {
    return _current->modified();
}
QColor ActivePalette::deleted() const {
    return _current->deleted();
}
QPalette ActivePalette::palette() const {
    return _current->palette();
}
std::string ActivePalette::iconSuffix() const {
    return _current->iconSuffix();
}
std::vector<QColor> ActivePalette::colors() const {
    return _current->colors();
}

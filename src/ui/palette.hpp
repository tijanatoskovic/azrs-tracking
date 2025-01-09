#ifndef PALETTE_HPP
#define PALETTE_HPP

#include <qobject.h>

#include <QPalette>
#include <string>

class Palette {
   public:
    struct Colors {
        QColor text;
        QColor lightText;
        QColor background;
        QColor light;
        QColor dark;
        QColor mid;
        QColor base;

        std::string iconSuffix;

        QColor labelColor;
        QColor activeLabelColor;
        QColor added;
        QColor modified;
        QColor deleted;

        std::vector<QColor> colors;
    };

    explicit Palette(Colors colors);

    [[nodiscard]] QColor text() const;
    [[nodiscard]] QColor lightText() const;
    [[nodiscard]] QColor background() const;
    [[nodiscard]] QColor light() const;
    [[nodiscard]] QColor dark() const;
    [[nodiscard]] QColor mid() const;
    [[nodiscard]] QColor base() const;
    [[nodiscard]] QPalette palette() const;

    [[nodiscard]] std::string iconSuffix() const;

    [[nodiscard]] QColor labelColor() const;
    [[nodiscard]] QColor activeLabelColor() const;
    [[nodiscard]] QColor added() const;
    [[nodiscard]] QColor modified() const;
    [[nodiscard]] QColor deleted() const;

    [[nodiscard]] std::vector<QColor> colors() const;

   private:
    const Colors _colors;
};

class ActivePalette final : public QObject {
    Q_OBJECT

   public:
    static ActivePalette *get();
    void set(const std::string &theme);

    [[nodiscard]] QColor text() const;
    [[nodiscard]] QColor lightText() const;
    [[nodiscard]] QColor background() const;
    [[nodiscard]] QColor light() const;
    [[nodiscard]] QColor dark() const;
    [[nodiscard]] QColor mid() const;
    [[nodiscard]] QColor base() const;
    [[nodiscard]] QPalette palette() const;

    [[nodiscard]] std::string iconSuffix() const;

    [[nodiscard]] QColor labelColor() const;
    [[nodiscard]] QColor activeLabelColor() const;
    [[nodiscard]] QColor added() const;
    [[nodiscard]] QColor modified() const;
    [[nodiscard]] QColor deleted() const;

    [[nodiscard]] std::vector<QColor> colors() const;

   signals:
    void changed() const;

   private:
    ActivePalette();

    Palette const *_current{};
};

#endif  // PALETTE_HPP

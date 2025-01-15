#include "GitTreeArrow.hpp"

#include <qgraphicssceneevent.h>

#include <QMenu>
#include <QMessageBox>

#include "ui/palette.hpp"

namespace {
    constexpr int factor = 3;
}

void GitTreeArrow::contextMenuEvent(QGraphicsSceneContextMenuEvent *event) {
    QMenu menu;
    const QAction *checkoutAction = menu.addAction("Checkout");

    connect(checkoutAction, &QAction::triggered, this, &GitTreeArrow::checkout);

    menu.exec(event->screenPos());
}

void GitTreeArrow::checkout() const {
    try {
        _branch->checkout();
    } catch (const std::runtime_error &e) {
        QMessageBox::critical(nullptr, tr("Error"), QString::fromStdString(e.what()));
    }
}

void GitTreeArrow::updateArrowShape() {
    const QFont font("Arial", 12);
    const QFontMetrics fm(font);
    const int textWidth  = fm.horizontalAdvance(_text);
    const int textHeight = fm.height();

    const int arrowWidth  = std::max(16 * factor, textWidth + 10 * factor);
    const int arrowHeight = std::max(4 * factor, textHeight + 2 * factor);
    const int rectWidth   = std::max(16 * factor, textWidth + 10 * factor) -
                          3 * factor;  // sirina pravougaonog dela strelice (3 je visina spica)

    setPolygon(QPolygonF{QPointF(_x + 5 * factor, _y),
                         QPointF(_x + 8 * factor, _y + arrowHeight / 2),
                         QPointF(_x + arrowWidth, _y + arrowHeight / 2),
                         QPointF(_x + arrowWidth, _y - arrowHeight / 2),
                         QPointF(_x + 8 * factor, _y - arrowHeight / 2)});

    // vertikalno i horizontalno centriranje teksta
    if (auto *textItem = dynamic_cast<QGraphicsTextItem *>(childItems().first())) {
        textItem->setPlainText(_text);
        textItem->setFont(font);

        const QRectF textRect = textItem->boundingRect();

        const int textX = _x + 5 * factor + (rectWidth - textRect.width()) / 2;
        const int textY = _y - textRect.height() / 2;

        textItem->setPos(textX, textY);
    }
}

GitTreeArrow::GitTreeArrow(git::Branch *branch, const int x, const int y, QGraphicsItem *parent)
    : QGraphicsPolygonItem(parent),
      _text(QString::fromStdString(branch->getBranchName())),
      _branch(branch),
      _x(x),
      _y(y) {
    setBrush(ActivePalette::get()->labelColor());
    setFlag(ItemIsMovable);
    setFlag(ItemIsSelectable);
    auto *text = new QGraphicsTextItem(_text, this);
    text->setDefaultTextColor(ActivePalette::get()->base());

    updateArrowShape();
}

void GitTreeArrow::setArrowColor() { this->setBrush(ActivePalette::get()->activeLabelColor()); }

git::Branch *GitTreeArrow::getBranch() const { return _branch; }

QPainterPath GitTreeArrow::shape() const {
    QPainterPath path;
    path.addPolygon(polygon());
    return path;
}

bool GitTreeArrow::checkCollision(const GitTreeArrow *otherArrow) const {
    if (!otherArrow) {
        return false;
    }

    const QRectF myBounds    = this->sceneBoundingRect();
    const QRectF otherBounds = otherArrow->sceneBoundingRect();

    return myBounds.intersects(otherBounds);
}

void GitTreeArrow::contextMenuDragAndDrop(const GitTreeArrow *otherArrow, const QPointF &pos) {
    _targetArrow = otherArrow;

    if (!_targetArrow) {
        restorePosition();
        return;
    }

    auto *currentBranch = _branch->getRepository()->findCurrentBranch();
    if (!currentBranch) {
        restorePosition();
        return;
    }

    if (currentBranch->getBranchName() != _targetArrow->getBranch()->getBranchName()) {
        restorePosition();
        return;
    }

    QMenu menu;

    auto *mergeAction  = menu.addAction("Merge " + _text + " into " + _targetArrow->_text);
    auto *rebaseAction = menu.addAction("Rebase " + _text + " onto " + _targetArrow->_text);
    menu.addAction("Cancel");

    connect(mergeAction, &QAction::triggered, this, &GitTreeArrow::merge);
    connect(rebaseAction, &QAction::triggered, this, &GitTreeArrow::rebase);

    menu.exec(QCursor::pos());
    restorePosition();
}

void GitTreeArrow::merge() const {
    try {
        if (!_targetArrow) {
            return;
        }
        _targetArrow->getBranch()->merge(_text.toStdString(), true);

    } catch (const std::runtime_error &e) {
        QMessageBox::critical(nullptr, tr("Error"), QString::fromStdString(e.what()));
    }
}

void GitTreeArrow::rebase() const {
    try {
        if (!_targetArrow) {
            return;
        }
        _branch->rebase(_targetArrow->getBranch());
    } catch (const std::runtime_error &e) {
        QMessageBox::critical(nullptr, tr("Error"), QString::fromStdString(e.what()));
    }
}

void GitTreeArrow::storeInitialPosition() { _initialPos = pos(); }

void GitTreeArrow::restorePosition() {
    setPos(_initialPos);
    setZValue(0);
}

void GitTreeArrow::mousePressEvent(QGraphicsSceneMouseEvent *event) {
    setZValue(1);
    QGraphicsPolygonItem::mousePressEvent(event);
}

int GitTreeArrow::getArrowWidth() const {
    const QFont font("Arial", 12);
    const QFontMetrics fm(font);
    const int textWidth = fm.horizontalAdvance(_text);
    return std::max(16 * factor, textWidth + 10 * factor);
}

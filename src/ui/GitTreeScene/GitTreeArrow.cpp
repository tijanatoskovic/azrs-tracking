#include "GitTreeArrow.hpp"

#include <qgraphicssceneevent.h>

#include <QAction>
#include <QBrush>
#include <QFontMetrics>
#include <QGraphicsTextItem>
#include <QMessageBox>
#include <QPainterPath>
#include <cmath>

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
    QFont font("Arial", 12);
    QFontMetrics fm(font);
    int textWidth  = fm.horizontalAdvance(_text);
    int textHeight = fm.height();

    int arrowWidth  = std::max(16 * factor, textWidth + 10 * factor);
    int arrowHeight = std::max(4 * factor, textHeight + 2 * factor);
    int rectWidth   = std::max(16 * factor, textWidth + 10 * factor) -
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

        QRectF textRect = textItem->boundingRect();

        int textX = _x + 5 * factor + (rectWidth - textRect.width()) / 2;
        int textY = _y - textRect.height() / 2;

        textItem->setPos(textX, textY);
    }
}

GitTreeArrow::GitTreeArrow(git::Branch *branch, const int x, const int y, QGraphicsItem *parent)
    : QGraphicsPolygonItem(parent),
      _branch(branch),
      _text(QString::fromStdString(branch->getBranchName())),
      _x(x),
      _y(y) {
    setBrush(Qt::red);
    setFlag(QGraphicsPolygonItem::ItemIsMovable);
    setFlag(QGraphicsPolygonItem::ItemIsSelectable);
    new QGraphicsTextItem(_text, this);

    updateArrowShape();
}

void GitTreeArrow::setArrowColor() {
    this->setBrush(Qt::blue);
}

git::Branch *GitTreeArrow::getBranch() const {
    return _branch;
}

QPainterPath GitTreeArrow::shape() const {
    QPainterPath path;
    path.addPolygon(polygon());
    return path;
}

bool GitTreeArrow::checkCollision(const GitTreeArrow *otherArrow) const {
    if (!otherArrow) {
        return false;
    }

    QRectF myBounds    = this->sceneBoundingRect();
    QRectF otherBounds = otherArrow->sceneBoundingRect();

    return myBounds.intersects(otherBounds);
}

void GitTreeArrow::contextMenuDragAndDrop(const GitTreeArrow *otherArrow, const QPointF &pos) {
    if (!otherArrow) {
        restorePosition();
        return;
    }

    _targetArrow = otherArrow;

    QMenu menu;

    if (_branch->getRepository()->findCurrentBranch() == nullptr) {
        QMessageBox::warning(
            nullptr, tr("Warning"),
            tr("Cannot perform merge in detached HEAD state. Please checkout a branch first."));

        restorePosition();
        return;
    }

    if (_branch->getRepository()->findCurrentBranch()->getBranchName() ==
        _targetArrow->getBranch()->getBranchName()) {
        QAction *mergeAction  = menu.addAction("Merge " + _text + " into " + otherArrow->_text);
        QAction *cancelAction = menu.addAction("Cancel");
        connect(mergeAction, &QAction::triggered, this, &GitTreeArrow::merge);
        connect(mergeAction, &QAction::triggered, this, &GitTreeArrow::cancel);

        menu.exec(QCursor::pos());
    }

    if (_branch->getRepository()->findCurrentBranch()->getBranchName() ==
        _branch->getBranchName()) {
        QAction *rebaseAction = menu.addAction("Rebase " + _text + " onto " + otherArrow->_text);
        QAction *cancelAction = menu.addAction("Cancel");

        connect(rebaseAction, &QAction::triggered, this, &GitTreeArrow::rebase);

        menu.exec(QCursor::pos());
    }

    restorePosition();
}

void GitTreeArrow::merge() const {
    try {
        if (!_targetArrow) {
            return;
        }

        git::Repository *repo      = _branch->getRepository();
        git::Branch *currentBranch = repo->findCurrentBranch();

        // Provera detached HEAD stanja
        if (!currentBranch) {
            QMessageBox::warning(
                nullptr, tr("Warning"),
                tr("Cannot perform merge in detached HEAD state. Please checkout a branch first."));
            return;
        }

        // Provera da li je grana NA KOJU prevlacimo (_targetArrow) aktivna
        if (currentBranch->getBranchName() != _targetArrow->getBranch()->getBranchName()) {
            QMessageBox::warning(
                nullptr, tr("Warning"),
                tr("Cannot merge. The target branch must be active. Please checkout %1 first.")
                    .arg(QString::fromStdString(_targetArrow->getBranch()->getBranchName())));
            return;
        }

        // Ovde smo sigurni da je ciljna grana aktivna, možemo izvršiti merge
        //_branch->merge(_text.toStdString(), true);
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

        git::Repository *repo      = _branch->getRepository();
        git::Branch *currentBranch = repo->findCurrentBranch();

        // Provera detached HEAD stanja
        if (!currentBranch) {
            QMessageBox::warning(nullptr, tr("Warning"),
                                 tr("Cannot perform rebase in detached HEAD state. Please checkout "
                                    "a branch first."));
            return;
        }

        // Provera da li je grana koja se rebase-uje aktivna
        if (currentBranch->getBranchName() != _branch->getBranchName()) {
            QMessageBox::warning(nullptr, tr("Warning"),
                                 tr("Please checkout %1 before performing the rebase operation.")
                                     .arg(QString::fromStdString(_branch->getBranchName())));
            return;
        }

        // Provera da li pokušavamo da rebase-ujemo na istu granu
        if (_branch->getBranchName() == _targetArrow->getBranch()->getBranchName()) {
            QMessageBox::warning(nullptr, tr("Warning"), tr("Cannot rebase a branch onto itself."));
            return;
        }

        _branch->rebase(_targetArrow->getBranch());
    } catch (const std::runtime_error &e) {
        QMessageBox::critical(nullptr, tr("Error"), QString::fromStdString(e.what()));
    }
}

void GitTreeArrow::cancel() const {}

void GitTreeArrow::storeInitialPosition() {
    _initialPos = pos();
}

void GitTreeArrow::restorePosition() {
    setPos(_initialPos);
    setZValue(0);
}

void GitTreeArrow::mousePressEvent(QGraphicsSceneMouseEvent *event) {
    setZValue(1);
    QGraphicsPolygonItem::mousePressEvent(event);
}

int GitTreeArrow::getArrowWidth() const {
    QFont font("Arial", 12);
    QFontMetrics fm(font);
    int textWidth = fm.horizontalAdvance(_text);
    return std::max(16 * factor, textWidth + 10 * factor);
}
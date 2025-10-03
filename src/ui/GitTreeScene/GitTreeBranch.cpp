#include "GitTreeBranch.hpp"

#include <QDrag>
#include <QGraphicsSceneEvent>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QPainter>
#include <QStyleOption>

#include "ui/palette.hpp"

namespace {
    constexpr auto paddingX  = 5.0;
    constexpr auto paddingY  = 0.0;
    constexpr auto roundness = 5.0;
}  // namespace

GitTreeBranch::GitTreeBranch(git::Branch *branch, const int x, const int y, const bool active,
                             QGraphicsItem *parent)
    : GitTreeBranch(branch, {x, y}, active, parent) {}

GitTreeBranch::GitTreeBranch(git::Branch *branch, const QPoint position, const bool active,
                             QGraphicsItem *parent)
    : QGraphicsPathItem(parent),
      _active(active),
      _text(QString::fromStdString(branch->getName())),
      _branch(branch),
      _position(position) {
    if (_active) {
        setBrush(ActivePalette::get()->activeLabelColor());
        setAcceptDrops(true);
    } else {
        setBrush(ActivePalette::get()->labelColor());
        setAcceptDrops(false);
    }

    setPen({Qt::transparent});
    setFlag(ItemIsSelectable);

    _textLabel = new QGraphicsTextItem(_text, this);
    _textLabel->setDefaultTextColor(ActivePalette::get()->base());
    _textLabel->setPos(_position.x() + paddingX,
                       _position.y() - _textLabel->boundingRect().height() / 2);

    const auto textSize = _textLabel->boundingRect();

    QPainterPath path;
    path.addRoundedRect({_position.x() * 1.0, position.y() - textSize.height() / 2 - paddingY,
                         textSize.width() + 2 * paddingX, textSize.height() + 2 * paddingY},
                        roundness, roundness);
    setPath(path);
}

void GitTreeBranch::dropEvent(QGraphicsSceneDragDropEvent *event) {
    QGraphicsPathItem::dropEvent(event);

    if (!event->mimeData()->property("pointer").isValid()) {
        return;
    }

    event->acceptProposedAction();

    if (_active) {
        setBrush(ActivePalette::get()->activeLabelColor());
    } else {
        setBrush(ActivePalette::get()->labelColor());
    }

    const auto *other =
        *static_cast<GitTreeBranch **>(event->mimeData()->property("pointer").data());

    droppedBranch(other);
}

void GitTreeBranch::dragEnterEvent(QGraphicsSceneDragDropEvent *event) {
    QGraphicsPathItem::dragEnterEvent(event);

    if (_active) {
        setBrush(ActivePalette::get()->activeLabelColor().darker(150));
    } else {
        setBrush(ActivePalette::get()->labelColor().darker(150));
    }
}
void GitTreeBranch::dragLeaveEvent(QGraphicsSceneDragDropEvent *event) {
    QGraphicsPathItem::dragLeaveEvent(event);

    if (_active) {
        setBrush(ActivePalette::get()->activeLabelColor());
    } else {
        setBrush(ActivePalette::get()->labelColor());
    }
}

void GitTreeBranch::mousePressEvent(QGraphicsSceneMouseEvent *event) {
    QGraphicsPathItem::mousePressEvent(event);

    if (event->button() != Qt::LeftButton) {
        return;
    }

    setAcceptDrops(false);

    auto *drag = new QDrag(this);
    drag->setPixmap(pixmap());

    auto *mimeData = new QMimeData;
    mimeData->setProperty("pointer", QVariant::fromValue(this));
    drag->setMimeData(mimeData);

    setVisible(false);
    drag->exec();
    setVisible(true);

    if (_active) {
        setAcceptDrops(true);
    }
}

QPixmap GitTreeBranch::pixmap() {
    QPixmap pixmap(boundingRect().size().toSize());
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    const QStyleOptionGraphicsItem opt;
    painter.translate(-boundingRect().topLeft());
    paint(&painter, &opt);
    for (QGraphicsItem *child : childItems()) {
        painter.save();
        painter.translate(child->mapToParent(pos()));
        child->paint(&painter, &opt);
        painter.restore();
    }

    return pixmap;
}

void GitTreeBranch::contextMenuEvent(QGraphicsSceneContextMenuEvent *event) {
    QMenu menu;
    const QAction *checkoutAction = menu.addAction(tr("Checkout"));

    connect(checkoutAction, &QAction::triggered, this, &GitTreeBranch::checkout);

    menu.exec(event->screenPos());
}

void GitTreeBranch::checkout() const {
    try {
        _branch->checkout();
    } catch (const std::runtime_error &e) {
        QMessageBox::critical(nullptr, tr("Error"), QString::fromStdString(e.what()));
    }
}

git::Branch *GitTreeBranch::getBranch() const {
    return _branch;
}

void GitTreeBranch::droppedBranch(const GitTreeBranch *other) {
    QMenu menu;

    const auto *mergeAction  = menu.addAction("Merge " + other->_text + " into " + _text);
    const auto *rebaseAction = menu.addAction("Rebase " + other->_text + " onto " + _text);
    menu.addAction(tr("Cancel"));

    connect(mergeAction, &QAction::triggered, [this, &other] { merge(other); });
    connect(rebaseAction, &QAction::triggered, [this, &other] { rebase(other); });
    menu.exec(QCursor::pos());
}

void GitTreeBranch::merge(const GitTreeBranch *other) const {
    try {
        getBranch()->merge(other->getBranch()->getName(), true);
    } catch (const std::runtime_error &e) {
        QMessageBox::critical(nullptr, tr("Error"), QString::fromStdString(e.what()));
    }
}

void GitTreeBranch::rebase(const GitTreeBranch *other) const {
    try {
        _branch->rebase(other->getBranch());
    } catch (const std::runtime_error &e) {
        QMessageBox::critical(nullptr, tr("Error"), QString::fromStdString(e.what()));
    }
}

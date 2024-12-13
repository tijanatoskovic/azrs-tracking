#include "GitTreeNode.hpp"

#include <QAction>
#include <QGraphicsSceneHoverEvent>
#include <QMessageBox>
#include <QPainter>
#include <QString>
#include <QToolTip>

#include "git/Author/Author.hpp"
#include "git/Commit/Commit.hpp"

namespace {
    constexpr int r = 10;
}

GitTreeNode::GitTreeNode(git::Commit *commit, const int x, const int y, GitTreeScene *scene, QGraphicsItem *parent)
    : QGraphicsEllipseItem(x - (r / 2), y - (r / 2), r, r, parent), _commit(commit), _scene(scene), _x(x), _y(y) {
    setPen(Qt::NoPen);
    setBrush(Qt::green);
    setAcceptHoverEvents(true);
}

GitTreeNode::GitTreeNode(const GitTreeNode &other)
    : QGraphicsEllipseItem(other._x, other._y, r, r, other.parentItem()),
      _x(other._x),
      _y(other._y) {
    setPen(Qt::NoPen);
    setBrush(Qt::green);
}

GitTreeNode::GitTreeNode(GitTreeNode &&other) noexcept
    : QGraphicsEllipseItem(other._x, other._y, r, r, other.parentItem()),
      _x(other._x),
      _y(other._y) {
    setPen(Qt::NoPen);
    setBrush(Qt::green);
}

git::Commit *GitTreeNode::getCommit() const {
    return _commit;
}

int GitTreeNode::getX() const {
    return _x;
}

int GitTreeNode::getY() const {
    return _y;
}

void GitTreeNode::hoverEnterEvent(QGraphicsSceneHoverEvent *event) {
    git::Author author = _commit->getAuthor();
    QString authorInfo = QString("Author: %1\nEmail: %2")
                             .arg(QString::fromStdString(author.getName()))
                             .arg(QString::fromStdString(author.getEmail()));

    QToolTip::showText(event->screenPos(), authorInfo);
    QToolTip::setFont(QFont("Arial", 12));
    QToolTip::setPalette(QPalette(Qt::white, Qt::black));
    QGraphicsEllipseItem::hoverEnterEvent(event);
}

void GitTreeNode::hoverLeaveEvent(QGraphicsSceneHoverEvent *event) {
    QToolTip::hideText();
    QGraphicsEllipseItem::hoverLeaveEvent(event);
}

void GitTreeNode::contextMenuEvent(QGraphicsSceneContextMenuEvent *event) {
    QMenu contextMenu;

    QAction *headAction   = contextMenu.addAction("Set HEAD");
    QAction *revertAction = contextMenu.addAction("Revert");

    connect(headAction, &QAction::triggered, this, &GitTreeNode::setHeadColor);
    connect(headAction, &QAction::triggered, this, &GitTreeNode::setHeadCallback);

    //   connect(revertAction, &QAction::triggered, this, &GitTreeNode::revert);

    contextMenu.exec(event->screenPos());

    qDebug() << "Signal triggered on" << &_commit;
}

void GitTreeNode::setHeadColor() {
    setBrush(Qt::blue);
}

void GitTreeNode::resetHeadColor() {
    setBrush(Qt::green);
}

void GitTreeNode::setHeadCallback() {
    try {
        _commit->setHead();
        _scene->updateHead(this);
    }catch (const std::runtime_error &e) {
        QMessageBox::critical(nullptr, tr("Error"), QString::fromStdString(e.what()));

    }
}

void GitTreeNode::revert() {
    // TODO: Implementacija reverta slota
}

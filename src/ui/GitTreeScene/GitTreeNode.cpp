#include "GitTreeNode.hpp"

#include <QAction>
#include <QGraphicsSceneHoverEvent>
#include <QMessageBox>
#include <QPainter>
#include <QString>
#include <QToolTip>

#include "git/Author/Author.hpp"
#include "git/Commit/Commit.hpp"
#include "ui_AmendDialog.h"

#include "ui_RevertDialog.h"
namespace {
    constexpr float r = 10;
}

GitTreeNode::GitTreeNode(git::Commit *commit, const float x, const float y, GitTreeScene *scene,
                         QGraphicsItem *parent)
    : QGraphicsEllipseItem(x - (r / 2), y - (r / 2), r, r, parent),
      _commit(commit),
      _scene(scene),
      _x(x),
      _y(y) {
    setPen(Qt::NoPen);
    setBrush(Qt::green);
    setAcceptHoverEvents(true);
}

GitTreeNode::GitTreeNode(const GitTreeNode &other)
    : QGraphicsEllipseItem(other._x, other._y, r, r, other.parentItem()),
      _commit(other._commit),
      _scene(other._scene),
      _x(other._x),
      _y(other._y) {
    setPen(Qt::NoPen);
    setBrush(Qt::green);
}

GitTreeNode::GitTreeNode(GitTreeNode &&other) noexcept
    : QGraphicsEllipseItem(other._x, other._y, r, r, other.parentItem()),
      _commit(other._commit),
      _scene(other._scene),
      _x(other._x),
      _y(other._y) {
    setPen(Qt::NoPen);
    setBrush(Qt::green);
}

git::Commit *GitTreeNode::getCommit() const {
    return _commit;
}

float GitTreeNode::getX() const {
    return _x;
}

float GitTreeNode::getY() const {
    return _y;
}

void GitTreeNode::hoverEnterEvent(QGraphicsSceneHoverEvent *event) {
    const git::Author author = _commit->getAuthor();
    const QString authorInfo = QString("Author: %1\nEmail: %2")
                                   .arg(QString::fromStdString(author.getName()))
                                   .arg(QString::fromStdString(author.getEmail()));

    QToolTip::showText(event->screenPos(), authorInfo);
    QToolTip::setPalette(QPalette(Qt::white, Qt::black));
    QGraphicsEllipseItem::hoverEnterEvent(event);
}

void GitTreeNode::hoverLeaveEvent(QGraphicsSceneHoverEvent *event) {
    QToolTip::hideText();
    QGraphicsEllipseItem::hoverLeaveEvent(event);
}

void GitTreeNode::contextMenuEvent(QGraphicsSceneContextMenuEvent *event) {
    QMenu contextMenu;

    const QAction *headAction                    = contextMenu.addAction("Set HEAD");
    const QAction *revertAction = contextMenu.addAction("Revert");
    QAction *amendAction                         = contextMenu.addAction("Amend");

    if (!_commit->getChildren().empty()) {
        contextMenu.removeAction(amendAction);
    }

    connect(headAction, &QAction::triggered, this, &GitTreeNode::setHeadColor);
    connect(headAction, &QAction::triggered, this, &GitTreeNode::setHeadCallback);
    connect(amendAction, &QAction::triggered, this, &GitTreeNode::amendCommit);

    connect(revertAction, &QAction::triggered, this, &GitTreeNode::revert);

    contextMenu.exec(event->screenPos());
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
    } catch (const std::runtime_error &e) {
        QMessageBox::critical(nullptr, tr("Error"), QString::fromStdString(e.what()));
    }
}

void GitTreeNode::revert() {
    QDialog revertDialog = QDialog(nullptr);
    Ui::RevertDialog dialog;

    dialog.setupUi(&revertDialog);
    std::string oldCommitMessage = _commit->getMessage();
    oldCommitMessage.pop_back();
    dialog.teRevert->setText(QString::fromStdString("Revert \"" + oldCommitMessage + "\"\n"));
    dialog.teRevert->setFocus();
    QTextCursor cursor = dialog.teRevert->textCursor();
    cursor.movePosition(QTextCursor::End);
    dialog.teRevert->setTextCursor(cursor);

    try {
        std::string commitMessage = dialog.teRevert->toPlainText().toStdString();
        if (commitMessage.empty()) {
            throw std::runtime_error("Commit message cannot be empty.");
        }
        _commit->revert(_commit->getAuthor(), commitMessage);
        revertDialog.exec();
        bool ok = revertDialog.result() == QDialog::Accepted;

        if (!ok) {
            return;
        }
    } catch (const std::runtime_error &e) {
        QMessageBox::critical(nullptr, tr("Error"), QString::fromStdString(e.what()));
    }
}

void GitTreeNode::amendCommit() {
    QDialog amendDialog = QDialog(nullptr);
    Ui::AmendDialog dialogUi;

    dialogUi.setupUi(&amendDialog);

    dialogUi.teAmend->setText(QString::fromStdString(_commit->getMessage()));
    dialogUi.teAmend->setFocus();
    QTextCursor cursor = dialogUi.teAmend->textCursor();
    cursor.movePosition(QTextCursor::End);
    dialogUi.teAmend->setTextCursor(cursor);

    amendDialog.exec();

    bool ok = amendDialog.result() == QDialog::Accepted;

    if (!ok) {
        return;
    }

    try {
        std::string msg    = dialogUi.teAmend->toPlainText().toStdString();
        git::Author author = _commit->getAuthor();

        if (msg.empty()) {
            throw std::runtime_error("Commit message cannot be empty.");
        }

        _commit->amend(author, msg);

    } catch (const std::runtime_error &e) {
        QMessageBox::critical(nullptr, tr("Error"), tr(e.what()));  // TODO: fix text wrapping
    }
}
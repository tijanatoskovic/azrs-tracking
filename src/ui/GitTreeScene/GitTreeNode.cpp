#include "GitTreeNode.hpp"

#include <QGraphicsSceneEvent>
#include <QMenu>
#include <QMessageBox>

#include "ui/palette.hpp"
#include "ui_AmendDialog.h"
#include "ui_RevertDialog.h"

namespace {
    constexpr float r = 10;
}

GitTreeNode::GitTreeNode(git::Commit *commit, const float x, const float y, const QColor color,
                         const bool head, QGraphicsItem *parent)
    : QGraphicsEllipseItem(x - (r / 2), y - (r / 2), r, r, parent), _commit(commit), _x(x), _y(y) {
    setPen(Qt::NoPen);
    setBrush(head ? ActivePalette::get()->text() : color);
    setToolTip(QString("Author: %1\nEmail: %2")
                   .arg(QString::fromStdString(_commit->getAuthor().getName()))
                   .arg(QString::fromStdString(_commit->getAuthor().getEmail())));
}

GitTreeNode::GitTreeNode(git::Commit *commit, const QPoint position, const QColor color, bool head,
                         QGraphicsItem *parent)
    : GitTreeNode(commit, position.x(), position.y(), color, head, parent) {}

git::Commit *GitTreeNode::getCommit() const {
    return _commit;
}

void GitTreeNode::contextMenuEvent(QGraphicsSceneContextMenuEvent *event) {
    QMenu contextMenu;

    const QAction *headAction   = contextMenu.addAction(tr("Checkout"));
    const QAction *revertAction = contextMenu.addAction(tr("Revert"));
    QAction *amendAction        = contextMenu.addAction(tr("Amend"));

    if (!_commit->getChildren().empty()) {
        contextMenu.removeAction(amendAction);
    }

    connect(headAction, &QAction::triggered, this, &GitTreeNode::checkout);
    connect(amendAction, &QAction::triggered, this, &GitTreeNode::amend);
    connect(revertAction, &QAction::triggered, this, &GitTreeNode::revert);

    contextMenu.exec(event->screenPos());
}

void GitTreeNode::checkout() const {
    try {
        _commit->checkout();
    } catch (const std::runtime_error &e) {
        QMessageBox::critical(nullptr, tr("Error"), QString::fromStdString(e.what()));
    }
}

void GitTreeNode::revert() const {
    QDialog revertDialog(nullptr);
    Ui::RevertDialog dialog;

    dialog.setupUi(&revertDialog);
    std::string oldCommitMessage = _commit->getMessage();
    if (!oldCommitMessage.empty() && oldCommitMessage.back() == '\n') {
        oldCommitMessage.pop_back();
    }
    dialog.teRevert->setText(QString::fromStdString("Revert \"" + oldCommitMessage + "\"\n"));
    dialog.teRevert->setFocus();
    QTextCursor cursor = dialog.teRevert->textCursor();
    cursor.movePosition(QTextCursor::End);
    dialog.teRevert->setTextCursor(cursor);
    revertDialog.exec();

    if (revertDialog.result() != QDialog::Accepted) {
        return;
    }

    try {
        std::string commitMessage = dialog.teRevert->toPlainText().toStdString();
        if (commitMessage.empty()) {
            throw std::runtime_error("Commit message cannot be empty.");
        }
        _commit->revert(_commit->getAuthor(), commitMessage);

    } catch (const std::runtime_error &e) {
        QMessageBox::critical(nullptr, tr("Error"), QString::fromStdString(e.what()));
    }
}

void GitTreeNode::amend() const {
    QDialog amendDialog(nullptr);
    Ui::AmendDialog dialogUi;

    dialogUi.setupUi(&amendDialog);

    dialogUi.teAmend->setText(QString::fromStdString(_commit->getMessage()));
    dialogUi.teAmend->setFocus();
    QTextCursor cursor = dialogUi.teAmend->textCursor();
    cursor.movePosition(QTextCursor::End);
    dialogUi.teAmend->setTextCursor(cursor);

    amendDialog.exec();

    if (amendDialog.result() != QDialog::Accepted) {
        return;
    }

    try {
        const auto msg    = dialogUi.teAmend->toPlainText().toStdString();
        const auto author = _commit->getAuthor();

        if (msg.empty()) {
            throw std::runtime_error("Commit message cannot be empty.");
        }

        _commit->amend(author, msg);

    } catch (const std::runtime_error &e) {
        QMessageBox::critical(nullptr, tr("Error"), e.what());
    }
}

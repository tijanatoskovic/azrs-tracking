#include "GitTreeLabel.hpp"

#include <QPen>

namespace {
    constexpr auto margin       = 25;
    constexpr auto gap          = 6;
    constexpr auto labelGap     = 3;
    constexpr auto markerHeight = 20;
    constexpr auto markerWidth  = 5;
}  // namespace

QString trimFirstLine(const std::string &input) {
    if (const auto pos = input.find('\n'); pos != std::string::npos) {
        return input.substr(0, pos).data();
    }

    return input.data();
}

GitTreeLabel::GitTreeLabel(git::Commit *commit, const int x, const int y, const QColor color,
                           QGraphicsItem *parent)
    : GitTreeLabel(commit, {x, y}, color, parent) {}

GitTreeLabel::GitTreeLabel(git::Commit *commit, const QPoint position, const QColor color,
                           QGraphicsItem *parent)
    : QGraphicsItem(parent),
      _commit(commit),
      _color(color),
      _position(position),
      _maxX(margin + markerWidth + 2 * gap) {
    _colorIndicator = std::make_unique<QGraphicsRectItem>(
        QRect(position.x() + margin, position.y() - markerHeight / 2, markerWidth, markerHeight),
        this);
    _colorIndicator->setPen({Qt::transparent});
    _colorIndicator->setBrush(color);

    _commitMessage = std::make_unique<QGraphicsTextItem>(trimFirstLine(commit->getMessage()), this);
    _commitMessage->setPos(position + QPoint(_maxX, -_commitMessage->boundingRect().height() / 2));
}

QRectF GitTreeLabel::boundingRect() const {
    return QRect();
}
void GitTreeLabel::paint(QPainter *painter, const QStyleOptionGraphicsItem *option,
                         QWidget *widget) {}

void GitTreeLabel::addBranch(git::Branch *branch, const bool active) {
    const QPoint position = _position + QPoint(_maxX + labelGap, 0);
    _branches.push_back(std::make_unique<GitTreeBranch>(branch, position, active, this));

    const auto *branchItem = _branches.back().get();
    _maxX += branchItem->boundingRect().width() + gap;
    _commitMessage->setPos(_position + QPoint(_maxX, -_commitMessage->boundingRect().height() / 2));
}

const std::vector<std::unique_ptr<GitTreeBranch>> &GitTreeLabel::getBranches() const {
    return _branches;
}

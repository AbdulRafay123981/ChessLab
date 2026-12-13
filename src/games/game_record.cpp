#include "chesslab/games/game_record.hpp"

#include <algorithm>
#include <utility>

namespace chesslab::games {

std::size_t GameNode::ply() const noexcept
{
    std::size_t count = 0;
    for (auto* node = this; node && node->parent; node = node->parent)
        ++count;
    return count;
}

GameRecord::GameRecord(chess::Variant variant, std::string initialFen)
    : variant_(variant)
{
    if (initialFen.empty()) {
        if (variant_ == chess::Variant::Chess960)
            initialFen = chess::Position::chess960StartingXfen(518);
        else
            initialFen = chess::Position{}.fen();
    }

    chess::Position initialPosition;
    if (!initialPosition.loadFen(initialFen, variant_)) {
        // A record always begins from a valid position. Fall back to the
        // appropriate standard start if a caller supplied an invalid FEN.
        variant_ = chess::Variant::Standard;
        initialFen = chess::Position{}.fen();
    }

    root_.fen = std::move(initialFen);
    current_ = &root_;
}

chess::Variant GameRecord::variant() const noexcept
{
    return variant_;
}

const GameNode& GameRecord::root() const noexcept
{
    return root_;
}

const GameNode* GameRecord::current() const noexcept
{
    return current_;
}

GameNode* GameRecord::current() noexcept
{
    return current_;
}

GameNode* GameRecord::addMove(std::string uciMove, std::string sanMove,
                              std::string resultingFen, GameNode* parent,
                              bool makeMainline)
{
    if (uciMove.empty() || sanMove.empty() || resultingFen.empty())
        return nullptr;

    if (!parent)
        parent = current_;
    if (!contains(parent))
        return nullptr;

    chess::Position parentPosition;
    if (!parentPosition.loadFen(parent->fen, variant_)
        || !parentPosition.isLegalUci(uciMove)) {
        return nullptr;
    }
    const auto canonicalSan = parentPosition.sanUci(uciMove);
    if (canonicalSan.empty() || canonicalSan != sanMove
        || !parentPosition.playUci(uciMove)
        || parentPosition.fen() != resultingFen) {
        return nullptr;
    }

    const auto duplicate = std::find_if(
        parent->children.begin(), parent->children.end(),
        [&uciMove](const auto& child) { return child->uciMove == uciMove; });
    if (duplicate != parent->children.end())
        return nullptr;

    auto child = std::make_unique<GameNode>();
    child->uciMove = std::move(uciMove);
    child->sanMove = std::move(sanMove);
    child->fen = std::move(resultingFen);
    child->parent = parent;
    auto* added = child.get();
    parent->children.push_back(std::move(child));

    if (makeMainline || !parent->mainlineChild)
        parent->mainlineChild = added;
    if (makeMainline)
        current_ = added;

    return added;
}

bool GameRecord::setMainlineChild(GameNode* parent, GameNode* child)
{
    if (!contains(parent) || !contains(child) || child->parent != parent)
        return false;
    parent->mainlineChild = child;
    return true;
}

bool GameRecord::setCurrent(GameNode* node)
{
    if (!contains(node))
        return false;
    current_ = node;
    return true;
}

bool GameRecord::goToParent() noexcept
{
    if (!current_ || !current_->parent)
        return false;
    current_ = current_->parent;
    return true;
}

bool GameRecord::goToMainlineChild() noexcept
{
    if (!current_ || !current_->mainlineChild)
        return false;
    current_ = current_->mainlineChild;
    return true;
}

bool GameRecord::selectChild(std::size_t index) noexcept
{
    if (!current_ || index >= current_->children.size())
        return false;
    current_ = current_->children[index].get();
    return true;
}

std::vector<const GameNode*> GameRecord::childrenOf(const GameNode& node) const
{
    if (!contains(&node))
        return {};
    std::vector<const GameNode*> result;
    result.reserve(node.children.size());
    for (const auto& child : node.children)
        result.push_back(child.get());
    return result;
}

std::vector<const GameNode*> GameRecord::mainline() const
{
    std::vector<const GameNode*> result;
    auto* node = root_.mainlineChild;
    while (node) {
        result.push_back(node);
        node = node->mainlineChild;
    }
    return result;
}

std::vector<const GameNode*> GameRecord::pathTo(const GameNode& target) const
{
    if (!contains(&target))
        return {};

    std::vector<const GameNode*> result;
    for (auto* node = &target; node && node->parent; node = node->parent)
        result.push_back(node);
    std::reverse(result.begin(), result.end());
    return result;
}

void GameRecord::setTag(std::string name, std::string value)
{
    if (name.empty())
        return;
    tags_.insert_or_assign(std::move(name), std::move(value));
}

const std::map<std::string, std::string>& GameRecord::tags() const noexcept
{
    return tags_;
}

const std::string& GameRecord::result() const noexcept
{
    return result_;
}

bool GameRecord::setResult(std::string result)
{
    if (result != "1-0" && result != "0-1"
        && result != "1/2-1/2" && result != "*")
        return false;
    result_ = std::move(result);
    return true;
}

bool GameRecord::contains(const GameNode* target) const noexcept
{
    if (!target)
        return false;
    if (target == &root_)
        return true;

    const auto visit = [target](const auto& self, const GameNode* node) -> bool {
        for (const auto& child : node->children) {
            if (child.get() == target || self(self, child.get()))
                return true;
        }
        return false;
    };
    return visit(visit, &root_);
}

} // namespace chesslab::games

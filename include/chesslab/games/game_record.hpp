#pragma once

#include "chesslab/chess/position.hpp"

#include <cstddef>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace chesslab::games {

// Each node represents the position after its incoming move. The root has no
// incoming move and stores the game's initial position.
struct GameNode {
    std::string uciMove;
    std::string sanMove;
    std::string fen;
    std::string comment;
    std::vector<unsigned> nags;
    GameNode* parent = nullptr;
    std::vector<std::unique_ptr<GameNode>> children;
    GameNode* mainlineChild = nullptr;

    [[nodiscard]] bool isRoot() const noexcept { return parent == nullptr; }
    [[nodiscard]] std::size_t ply() const noexcept;
};

class GameRecord final {
public:
    explicit GameRecord(
        chess::Variant variant = chess::Variant::Standard,
        std::string initialFen = {});

    GameRecord(const GameRecord&) = delete;
    GameRecord& operator=(const GameRecord&) = delete;
    GameRecord(GameRecord&&) = delete;
    GameRecord& operator=(GameRecord&&) = delete;

    [[nodiscard]] chess::Variant variant() const noexcept;
    [[nodiscard]] const GameNode& root() const noexcept;
    [[nodiscard]] const GameNode* current() const noexcept;
    [[nodiscard]] GameNode* current() noexcept;

    // Adds a move below parent. A null parent means the current node.
    // A mainline move becomes the selected continuation and current position.
    // A variation is retained as an alternative without moving the cursor.
    GameNode* addMove(std::string uciMove, std::string sanMove,
                      std::string resultingFen, GameNode* parent = nullptr,
                      bool makeMainline = true);

    [[nodiscard]] bool setMainlineChild(GameNode* parent, GameNode* child);
    [[nodiscard]] bool setCurrent(GameNode* node);
    [[nodiscard]] bool goToParent() noexcept;
    [[nodiscard]] bool goToMainlineChild() noexcept;
    [[nodiscard]] bool selectChild(std::size_t index) noexcept;

    [[nodiscard]] std::vector<const GameNode*> childrenOf(
        const GameNode& node) const;
    [[nodiscard]] std::vector<const GameNode*> mainline() const;
    [[nodiscard]] std::vector<const GameNode*> pathTo(
        const GameNode& node) const;

    void setTag(std::string name, std::string value);
    [[nodiscard]] const std::map<std::string, std::string>& tags() const noexcept;

    [[nodiscard]] const std::string& result() const noexcept;
    [[nodiscard]] bool setResult(std::string result);

private:
    [[nodiscard]] bool contains(const GameNode* node) const noexcept;

    chess::Variant variant_;
    GameNode root_;
    GameNode* current_ = nullptr;
    std::map<std::string, std::string> tags_;
    std::string result_ = "*";
};

} // namespace chesslab::games

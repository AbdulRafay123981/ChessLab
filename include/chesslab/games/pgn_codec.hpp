#pragma once

#include "chesslab/games/game_record.hpp"

#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace chesslab::games {

struct PgnParseResult {
    std::unique_ptr<GameRecord> record;
    std::string error;
    std::size_t errorOffset = 0;

    [[nodiscard]] explicit operator bool() const noexcept
    {
        return record != nullptr && error.empty();
    }
};

struct PgnCollectionParseResult {
    std::vector<std::unique_ptr<GameRecord>> records;
    std::string error;
    std::size_t errorOffset = 0;

    [[nodiscard]] explicit operator bool() const noexcept
    {
        return !records.empty() && error.empty();
    }
};

class PgnCodec final {
public:
    [[nodiscard]] static PgnParseResult parse(std::string_view pgn);
    [[nodiscard]] static PgnCollectionParseResult parseMany(std::string_view pgn);
    [[nodiscard]] static std::string write(const GameRecord& record);
    [[nodiscard]] static std::string writeMany(const std::vector<const GameRecord*>& records);
};

} // namespace chesslab::games

#pragma once

#include "chesslab/games/game_record.hpp"

#include <cstddef>
#include <memory>
#include <string>
#include <string_view>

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

class PgnCodec final {
public:
    [[nodiscard]] static PgnParseResult parse(std::string_view pgn);
    [[nodiscard]] static std::string write(const GameRecord& record);
};

} // namespace chesslab::games

#pragma once

#include <cstdint>
#include <optional>

namespace chesslab::match {

enum class Side {
    White,
    Black
};

enum class BonusType {
    None,
    FischerIncrement,
    BronsteinDelay
};

// A missing starting time means that side has no running clock.
// All durations are integer milliseconds.
struct TimeControl {
    std::optional<std::int64_t> whiteInitialMs = 5 * 60 * 1000;
    std::optional<std::int64_t> blackInitialMs = 5 * 60 * 1000;
    BonusType bonusType = BonusType::None;
    std::int64_t bonusMs = 0;

    [[nodiscard]] bool isValid() const noexcept;

    [[nodiscard]] static TimeControl unlimited() noexcept;
};

} // namespace chesslab::match

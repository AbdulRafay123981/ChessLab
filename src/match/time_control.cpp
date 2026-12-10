#include "chesslab/match/time_control.hpp"

namespace chesslab::match {

bool TimeControl::isValid() const noexcept
{
    if ((whiteInitialMs && *whiteInitialMs < 0)
        || (blackInitialMs && *blackInitialMs < 0)
        || bonusMs < 0) {
        return false;
    }

    if (bonusType == BonusType::None && bonusMs != 0) {
        return false;
    }

    if (!whiteInitialMs && !blackInitialMs
        && bonusType != BonusType::None) {
        return false;
    }

    return true;
}

TimeControl TimeControl::unlimited() noexcept
{
    TimeControl control;
    control.whiteInitialMs = std::nullopt;
    control.blackInitialMs = std::nullopt;
    return control;
}

} // namespace chesslab::match

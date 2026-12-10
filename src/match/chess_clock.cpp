#include "chesslab/match/chess_clock.hpp"

#include <algorithm>
#include <limits>

namespace chesslab::match {

ChessClock::ChessClock(TimeControl control)
    : control_(control)
{
    hasClock_[0] = control_.whiteInitialMs.has_value();
    hasClock_[1] = control_.blackInitialMs.has_value();
    remaining_[0] = control_.whiteInitialMs.value_or(0);
    remaining_[1] = control_.blackInitialMs.value_or(0);
}

bool ChessClock::isValid() const noexcept
{
    return control_.isValid();
}

ClockState ChessClock::state() const noexcept
{
    return state_;
}

Side ChessClock::activeSide() const noexcept
{
    return activeSide_;
}

bool ChessClock::start(Side firstSide, TimePoint now)
{
    if (!isValid()) {
        return false;
    }

    remaining_[0] = control_.whiteInitialMs.value_or(0);
    remaining_[1] = control_.blackInitialMs.value_or(0);
    activeSide_ = firstSide;
    flaggedSide_.reset();
    accumulatedTurnElapsedMs_ = 0;
    turnStartedAt_ = now;
    state_ = ClockState::Running;
    checkExpiration(now);
    return state_ == ClockState::Running;
}

bool ChessClock::pause(TimePoint now)
{
    if (state_ != ClockState::Running) {
        return false;
    }

    accumulatedTurnElapsedMs_ = elapsedForActiveSide(now);
    turnStartedAt_ = now;
    state_ = ClockState::Paused;
    checkExpiration(now);
    return state_ == ClockState::Paused;
}

bool ChessClock::resume(TimePoint now)
{
    if (state_ != ClockState::Paused) {
        return false;
    }

    turnStartedAt_ = now;
    state_ = ClockState::Running;
    checkExpiration(now);
    return state_ == ClockState::Running;
}

void ChessClock::stop() noexcept
{
    if (state_ == ClockState::Running) {
        settleActiveSide(SteadyClock::now());
    } else if (state_ == ClockState::Paused && hasClock_[index(activeSide_)]) {
        const auto charge = chargedElapsed(accumulatedTurnElapsedMs_);
        remaining_[index(activeSide_)] =
            std::max<std::int64_t>(0, remaining_[index(activeSide_)] - charge);
        accumulatedTurnElapsedMs_ = 0;
    }

    if (state_ != ClockState::Expired) {
        state_ = ClockState::Stopped;
    }
}

bool ChessClock::completeTurn(TimePoint now)
{
    if (state_ != ClockState::Running) {
        return false;
    }

    settleActiveSide(now);
    if (state_ == ClockState::Expired) {
        return false;
    }

    if (control_.bonusType == BonusType::FischerIncrement
        && hasClock_[index(activeSide_)]) {
        auto& remaining = remaining_[index(activeSide_)];
        if (remaining > std::numeric_limits<std::int64_t>::max() - control_.bonusMs) {
            remaining = std::numeric_limits<std::int64_t>::max();
        } else {
            remaining += control_.bonusMs;
        }
    }

    activeSide_ = opposite(activeSide_);
    turnStartedAt_ = now;
    accumulatedTurnElapsedMs_ = 0;
    state_ = ClockState::Running;
    checkExpiration(now);
    return state_ == ClockState::Running;
}

std::optional<std::int64_t> ChessClock::remainingMs(Side side, TimePoint now) const noexcept
{
    const auto sideIndex = index(side);
    if (!hasClock_[sideIndex]) {
        return std::nullopt;
    }

    auto remaining = remaining_[sideIndex];
    if ((state_ == ClockState::Running || state_ == ClockState::Paused)
        && side == activeSide_) {
        remaining -= chargedElapsed(elapsedForActiveSide(now));
    }
    return std::max<std::int64_t>(0, remaining);
}

std::optional<Side> ChessClock::flaggedSide(TimePoint now) noexcept
{
    if (flaggedSide_) {
        return flaggedSide_;
    }

    if ((state_ == ClockState::Running || state_ == ClockState::Paused)
        && hasClock_[index(activeSide_)]
        && remainingMs(activeSide_, now).value_or(1) == 0) {
        flaggedSide_ = activeSide_;
        state_ = ClockState::Expired;
        return flaggedSide_;
    }
    return std::nullopt;
}

std::size_t ChessClock::index(Side side) noexcept
{
    return side == Side::White ? 0U : 1U;
}

Side ChessClock::opposite(Side side) noexcept
{
    return side == Side::White ? Side::Black : Side::White;
}

std::int64_t ChessClock::elapsedForActiveSide(TimePoint now) const noexcept
{
    auto elapsed = accumulatedTurnElapsedMs_;
    if (state_ == ClockState::Running && now > turnStartedAt_) {
        const auto current = std::chrono::duration_cast<std::chrono::milliseconds>(
            now - turnStartedAt_).count();
        if (elapsed > std::numeric_limits<std::int64_t>::max() - current) {
            return std::numeric_limits<std::int64_t>::max();
        }
        elapsed += current;
    }
    return elapsed;
}

std::int64_t ChessClock::chargedElapsed(std::int64_t elapsed) const noexcept
{
    if (control_.bonusType == BonusType::BronsteinDelay) {
        return std::max<std::int64_t>(0, elapsed - control_.bonusMs);
    }
    return elapsed;
}

void ChessClock::settleActiveSide(TimePoint now) noexcept
{
    const auto sideIndex = index(activeSide_);
    if (hasClock_[sideIndex]) {
        const auto charge = chargedElapsed(elapsedForActiveSide(now));
        remaining_[sideIndex] = std::max<std::int64_t>(0, remaining_[sideIndex] - charge);
        if (remaining_[sideIndex] == 0) {
            flaggedSide_ = activeSide_;
            state_ = ClockState::Expired;
            return;
        }
    }
    accumulatedTurnElapsedMs_ = 0;
    turnStartedAt_ = now;
}

void ChessClock::checkExpiration(TimePoint now) noexcept
{
    if ((state_ == ClockState::Running || state_ == ClockState::Paused)
        && hasClock_[index(activeSide_)]
        && remainingMs(activeSide_, now).value_or(1) == 0) {
        flaggedSide_ = activeSide_;
        state_ = ClockState::Expired;
    }
}

} // namespace chesslab::match

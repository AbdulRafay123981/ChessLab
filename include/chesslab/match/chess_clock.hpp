#pragma once

#include "chesslab/match/time_control.hpp"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace chesslab::match {

enum class ClockState {
    Stopped,
    Running,
    Paused,
    Expired
};

// A clock driven by steady_clock, not by GUI timer ticks.
// TimePoint parameters make timing behaviour deterministic in unit tests.
class ChessClock {
public:
    using SteadyClock = std::chrono::steady_clock;
    using TimePoint = SteadyClock::time_point;

    explicit ChessClock(TimeControl control = {});

    [[nodiscard]] bool isValid() const noexcept;
    [[nodiscard]] ClockState state() const noexcept;
    [[nodiscard]] Side activeSide() const noexcept;

    // Resets both clocks and starts the selected side.
    bool start(Side firstSide, TimePoint now = SteadyClock::now());
    bool pause(TimePoint now = SteadyClock::now());
    bool resume(TimePoint now = SteadyClock::now());
    void stop() noexcept;

    // Completes the active side's turn, applies its increment if configured,
    // then starts the opponent's clock. Returns false if the active side flags.
    bool completeTurn(TimePoint now = SteadyClock::now());

    // nullopt means that side has no clock (unlimited time).
    [[nodiscard]] std::optional<std::int64_t> remainingMs(
        Side side, TimePoint now = SteadyClock::now()) const noexcept;

    [[nodiscard]] std::optional<Side> flaggedSide(
        TimePoint now = SteadyClock::now()) const noexcept;

private:
    [[nodiscard]] static std::size_t index(Side side) noexcept;
    [[nodiscard]] static Side opposite(Side side) noexcept;
    [[nodiscard]] std::int64_t elapsedForActiveSide(TimePoint now) const noexcept;
    [[nodiscard]] std::int64_t chargedElapsed(std::int64_t elapsed) const noexcept;
    void settleActiveSide(TimePoint now) noexcept;
    void checkExpiration(TimePoint now) noexcept;

    TimeControl control_;
    std::int64_t remaining_[2]{};
    bool hasClock_[2]{};
    Side activeSide_ = Side::White;
    ClockState state_ = ClockState::Stopped;
    TimePoint turnStartedAt_{};
    std::int64_t accumulatedTurnElapsedMs_ = 0;
    std::optional<Side> flaggedSide_;
};

} // namespace chesslab::match

#include "chesslab/match/chess_clock.hpp"

#include <chrono>
#include <cstdlib>
#include <iostream>

namespace {

using chesslab::match::BonusType;
using chesslab::match::ChessClock;
using chesslab::match::ClockState;
using chesslab::match::Side;
using chesslab::match::TimeControl;

void require(bool condition, const char* message)
{
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

ChessClock::TimePoint atMs(std::int64_t value)
{
    return ChessClock::TimePoint{} + std::chrono::milliseconds(value);
}

void testBasicClockAndTurnSwitch()
{
    TimeControl control;
    control.whiteInitialMs = 10'000;
    control.blackInitialMs = 8'000;

    ChessClock clock(control);
    require(clock.start(Side::White, atMs(0)), "clock starts");
    require(clock.remainingMs(Side::White, atMs(1'250)) == 8'750,
            "active side loses elapsed time");
    require(clock.remainingMs(Side::Black, atMs(1'250)) == 8'000,
            "inactive side does not lose time");
    require(clock.completeTurn(atMs(1'250)), "turn completes");
    require(clock.activeSide() == Side::Black, "turn switches to opponent");
    require(clock.remainingMs(Side::White, atMs(9'000)) == 8'750,
            "completed side clock is settled");
    require(clock.remainingMs(Side::Black, atMs(2'000)) == 7'250,
            "opponent clock begins at turn switch");
}

void testFischerIncrement()
{
    TimeControl control;
    control.whiteInitialMs = 10'000;
    control.blackInitialMs = 10'000;
    control.bonusType = BonusType::FischerIncrement;
    control.bonusMs = 500;

    ChessClock clock(control);
    require(clock.start(Side::White, atMs(0)), "Fischer clock starts");
    require(clock.completeTurn(atMs(1'200)), "Fischer turn completes");
    require(clock.remainingMs(Side::White, atMs(1'200)) == 9'300,
            "Fischer increment is added after elapsed time");
}

void testBronsteinDelay()
{
    TimeControl control;
    control.whiteInitialMs = 5'000;
    control.blackInitialMs = 5'000;
    control.bonusType = BonusType::BronsteinDelay;
    control.bonusMs = 2'000;

    ChessClock clock(control);
    require(clock.start(Side::White, atMs(0)), "Bronstein clock starts");
    require(clock.remainingMs(Side::White, atMs(1'500)) == 5'000,
            "time within delay is not charged");
    require(clock.completeTurn(atMs(3'000)), "Bronstein turn completes");
    require(clock.remainingMs(Side::White, atMs(3'000)) == 4'000,
            "only time beyond delay is charged");
}

void testPauseAndResume()
{
    TimeControl control;
    control.whiteInitialMs = 10'000;
    control.blackInitialMs = 10'000;

    ChessClock clock(control);
    require(clock.start(Side::White, atMs(0)), "clock starts");
    require(clock.pause(atMs(2'000)), "clock pauses");
    require(clock.state() == ClockState::Paused, "clock state is paused");
    require(clock.remainingMs(Side::White, atMs(9'000)) == 8'000,
            "paused clock does not continue running");
    require(clock.resume(atMs(10'000)), "clock resumes");
    require(clock.remainingMs(Side::White, atMs(11'500)) == 6'500,
            "resumed clock counts from resume point");
}

void testBronsteinDelaySurvivesPause()
{
    TimeControl control;
    control.whiteInitialMs = 10'000;
    control.blackInitialMs = 10'000;
    control.bonusType = BonusType::BronsteinDelay;
    control.bonusMs = 2'000;

    ChessClock clock(control);
    require(clock.start(Side::White, atMs(0)), "Bronstein clock starts");
    require(clock.pause(atMs(1'500)), "clock pauses during delay");
    require(clock.resume(atMs(5'000)), "clock resumes");
    require(clock.completeTurn(atMs(5'800)), "turn completes after resume");
    require(clock.remainingMs(Side::White, atMs(5'800)) == 9'200,
            "pause does not reset the per-move delay");
}

void testFlagFall()
{
    TimeControl control;
    control.whiteInitialMs = 1'000;
    control.blackInitialMs = 1'000;

    ChessClock clock(control);
    require(clock.start(Side::White, atMs(0)), "clock starts");
    require(clock.flaggedSide(atMs(999)) == std::nullopt,
            "side has not flagged before zero");
    require(clock.flaggedSide(atMs(1'000)) == Side::White,
            "zero remaining time flags active side");
    require(clock.state() == ClockState::Expired, "clock enters expired state");
    require(!clock.completeTurn(atMs(1'000)), "flagged side cannot complete turn");
}

void testUnlimitedAndValidation()
{
    ChessClock unlimited(TimeControl::unlimited());
    require(unlimited.isValid(), "unlimited control is valid");
    require(unlimited.start(Side::White, atMs(0)), "unlimited clock starts");
    require(!unlimited.remainingMs(Side::White, atMs(99'000)).has_value(),
            "unlimited side has no numeric countdown");
    require(!unlimited.flaggedSide(atMs(99'000)).has_value(),
            "unlimited clock never flags");

    TimeControl invalid;
    invalid.whiteInitialMs = -1;
    require(!invalid.isValid(), "negative starting time is rejected");
    require(!ChessClock(invalid).start(Side::White, atMs(0)),
            "invalid control cannot start");
}

} // namespace

int main()
{
    testBasicClockAndTurnSwitch();
    testFischerIncrement();
    testBronsteinDelay();
    testPauseAndResume();
    testBronsteinDelaySurvivesPause();
    testFlagFall();
    testUnlimitedAndValidation();
    std::cout << "All ChessLab clock tests passed.\n";
    return EXIT_SUCCESS;
}

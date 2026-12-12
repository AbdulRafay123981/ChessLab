#include "chesslab/chess/position.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>

namespace {

void require(bool condition, const char* message)
{
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void testStandardStartingPosition()
{
    chesslab::chess::Position position;

    require(position.whiteToMove(), "standard start has White to move");
    require(position.legalMovesUci().size() == 20,
            "standard starting position has 20 legal moves");
    require(position.isLegalUci("e2e4"), "e2e4 is legal in the starting position");
    require(!position.isLegalUci("e2e5"), "e2e5 is not legal in the starting position");
    require(position.playUci("e2e4"), "a legal UCI move can be played");
    require(!position.whiteToMove(), "Black is to move after 1. e4");
    require(position.fen().find(" b ") != std::string::npos,
            "FEN records Black to move after 1. e4");
    require(position.gameStatus().outcome == chesslab::chess::GameOutcome::Ongoing,
            "ordinary opening position is not terminal");
}

void testFailedFenLoadIsTransactional()
{
    chesslab::chess::Position position;
    const auto originalFen = position.fen();

    require(!position.loadFen("this is not a FEN"),
            "malformed FEN is rejected");
    require(position.fen() == originalFen,
            "failed FEN load leaves the previous position unchanged");
}

void testChess960XfenAndCastlingNotation()
{
    chesslab::chess::Position position;
    const std::string xfen =
        "r3k2r/8/8/8/8/8/8/R3K2R w HAha - 0 1";

    require(position.loadFen(xfen, chesslab::chess::Variant::Chess960),
            "Chess960 X-FEN with file-based castling rights loads");
    require(position.variant() == chesslab::chess::Variant::Chess960,
            "position remembers the Chess960 variant");

    const auto moves = position.legalMovesUci();
    require(std::find(moves.begin(), moves.end(), "e1h1") != moves.end(),
            "Chess960 kingside castling is encoded king-to-rook");
    require(std::find(moves.begin(), moves.end(), "e1a1") != moves.end(),
            "Chess960 queenside castling is encoded king-to-rook");
    require(position.isLegalUci("e1h1"),
            "Chess960 king-to-rook castling UCI is accepted");
    require(position.playUci("e1h1"),
            "Chess960 castling move can be applied");
}

void testChess960ScharnaglGenerator()
{
    using chesslab::chess::Position;
    using chesslab::chess::Variant;

    require(Position::chess960StartingXfen(-1).empty(),
            "negative Chess960 index is rejected");
    require(Position::chess960StartingXfen(960).empty(),
            "Chess960 index above 959 is rejected");
    require(Position::chess960StartingXfen(518)
                == "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w HAha - 0 1",
            "Scharnagl index 518 produces the orthodox starting array");

    std::vector<std::string> generated;
    generated.reserve(960);
    for (int index = 0; index < 960; ++index) {
        const auto xfen = Position::chess960StartingXfen(index);
        require(!xfen.empty(), "every valid Chess960 index generates an X-FEN");
        require(std::find(generated.begin(), generated.end(), xfen) == generated.end(),
                "every Chess960 index generates a unique starting position");

        Position position;
        require(position.loadFen(xfen, Variant::Chess960),
                "generated Chess960 X-FEN loads successfully");
        const auto legalMoves = position.legalMovesUci();
        const auto pawnMoves = std::count_if(
            legalMoves.begin(), legalMoves.end(),
            [](const std::string& move) {
                return move.size() >= 4
                    && (move[1] == '2' || move[1] == '7')
                    && (move[3] == '3' || move[3] == '4'
                        || move[3] == '5' || move[3] == '6');
            });
        require(pawnMoves == 16,
                "every generated starting position has all 16 pawn pushes");
        require(legalMoves.size() >= 18 && legalMoves.size() <= 24,
                "every generated starting position has a plausible legal move count");
        generated.push_back(xfen);
    }
}

void testCheckmateAndStalemate()
{
    using chesslab::chess::GameEndReason;
    using chesslab::chess::GameOutcome;
    using chesslab::chess::Position;

    Position checkmate;
    require(checkmate.loadFen(
                "rnb1kbnr/pppp1ppp/8/4p3/6Pq/5P2/PPPPP2P/RNBQKBNR w KQkq - 1 3"),
            "checkmate FEN loads");
    const auto mateStatus = checkmate.gameStatus();
    require(mateStatus.reason == GameEndReason::Checkmate,
            "checkmate is identified");
    require(mateStatus.outcome == GameOutcome::BlackWins,
            "side delivering checkmate is identified as winner");

    Position stalemate;
    require(stalemate.loadFen("7k/5K2/6Q1/8/8/8/8/8 b - - 0 1"),
            "stalemate FEN loads");
    const auto staleStatus = stalemate.gameStatus();
    require(staleStatus.reason == GameEndReason::Stalemate,
            "stalemate is identified");
    require(staleStatus.outcome == GameOutcome::Draw,
            "stalemate is a draw");
}

void testDrawRules()
{
    using chesslab::chess::GameEndReason;
    using chesslab::chess::GameOutcome;
    using chesslab::chess::Position;

    Position insufficient;
    require(insufficient.loadFen("8/8/8/8/8/8/4k3/7K w - - 0 1"),
            "bare-kings FEN loads");
    require(insufficient.gameStatus().reason == GameEndReason::InsufficientMaterial,
            "insufficient material is identified");

    Position fiftyMove;
    require(fiftyMove.loadFen("4k3/8/8/8/8/8/8/4K2R w - - 100 51"),
            "fifty-move FEN loads");
    const auto fiftyStatus = fiftyMove.gameStatus();
    require(fiftyStatus.outcome == GameOutcome::Ongoing,
            "fifty-move rule does not end the game automatically");
    require(fiftyStatus.canClaimFiftyMoveRule,
            "fifty-move draw claim is available at 100 half-moves");

    Position seventyFiveMove;
    require(seventyFiveMove.loadFen("4k3/8/8/8/8/8/8/4K2R w - - 150 76"),
            "seventy-five-move FEN loads");
    require(seventyFiveMove.gameStatus().reason == GameEndReason::SeventyFiveMoveRule,
            "seventy-five-move rule is an automatic draw");

    Position repetition;
    const char* cycle[] = {"g1f3", "g8f6", "f3g1", "f6g8"};
    for (int repeat = 0; repeat < 2; ++repeat) {
        for (const auto* move : cycle) {
            require(repetition.playUci(move), "knight repetition move is legal");
        }
    }
    const auto threefoldStatus = repetition.gameStatus();
    require(threefoldStatus.outcome == GameOutcome::Ongoing,
            "threefold repetition is claimable, not automatic");
    require(threefoldStatus.canClaimThreefoldRepetition,
            "threefold repetition claim is available");

    for (int repeat = 0; repeat < 2; ++repeat) {
        for (const auto* move : cycle) {
            require(repetition.playUci(move), "additional repetition move is legal");
        }
    }
    const auto fivefoldStatus = repetition.gameStatus();
    require(fivefoldStatus.reason == GameEndReason::FivefoldRepetition,
            "fivefold repetition is an automatic draw");
    require(fivefoldStatus.outcome == GameOutcome::Draw,
            "fivefold repetition produces a draw");
}

} // namespace

int main()
{
    testStandardStartingPosition();
    testFailedFenLoadIsTransactional();
    testChess960XfenAndCastlingNotation();
    testChess960ScharnaglGenerator();
    testCheckmateAndStalemate();
    testDrawRules();

    std::cout << "All ChessLab chess-domain tests passed.\n";
    return EXIT_SUCCESS;
}

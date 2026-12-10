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

} // namespace

int main()
{
    testStandardStartingPosition();
    testFailedFenLoadIsTransactional();
    testChess960XfenAndCastlingNotation();

    std::cout << "All ChessLab chess-domain tests passed.\n";
    return EXIT_SUCCESS;
}

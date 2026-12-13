#include "chesslab/games/game_record.hpp"

#include <cstdlib>
#include <iostream>

namespace {

using chesslab::chess::Position;
using chesslab::games::GameNode;
using chesslab::games::GameRecord;

void require(bool condition, const char* message)
{
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

struct PlayedMove {
    std::string san;
    std::string fen;
};

PlayedMove play(Position& position, const std::string& uci)
{
    const auto san = position.sanUci(uci);
    require(!san.empty() && position.playUci(uci), "test move is legal");
    return {san, position.fen()};
}

void testMainlineAndNavigation()
{
    GameRecord record;
    auto* root = record.current();
    Position position;

    const auto e4 = play(position, "e2e4");
    auto* e4Node = record.addMove("e2e4", e4.san, e4.fen);
    require(e4Node != nullptr, "first mainline move is added");
    require(e4Node->ply() == 1 && e4Node->parent == root,
            "first move has correct parent and ply");

    const auto e5 = play(position, "e7e5");
    auto* e5Node = record.addMove("e7e5", e5.san, e5.fen);
    require(e5Node != nullptr && e5Node->ply() == 2,
            "second mainline move is added");

    const auto nf3 = play(position, "g1f3");
    auto* nf3Node = record.addMove("g1f3", nf3.san, nf3.fen);
    require(nf3Node != nullptr && nf3Node->ply() == 3,
            "third mainline move is added");

    const auto line = record.mainline();
    require(line.size() == 3 && line[0] == e4Node
                && line[1] == e5Node && line[2] == nf3Node,
            "mainline traversal follows selected continuations");
    require(record.goToParent() && record.current() == e5Node,
            "navigation moves to the parent node");
    require(record.goToParent() && record.current() == e4Node,
            "navigation can move back through the line");
    require(record.goToMainlineChild() && record.current() == e5Node,
            "navigation follows the mainline continuation");
    require(record.pathTo(*nf3Node).size() == 3,
            "path to a node includes every move from the root");
}

void testVariationsAndMainlineSelection()
{
    GameRecord record;
    auto* root = record.current();
    Position mainPosition;
    const auto e4 = play(mainPosition, "e2e4");
    auto* e4Node = record.addMove("e2e4", e4.san, e4.fen);
    require(e4Node != nullptr, "mainline move is added");

    Position variationPosition;
    const auto d4 = play(variationPosition, "d2d4");
    auto* d4Node = record.addMove("d2d4", d4.san, d4.fen, root, false);
    require(d4Node != nullptr, "alternative first move is retained");
    require(record.current() == e4Node,
            "adding a variation does not move the current cursor");
    require(record.childrenOf(*root).size() == 2,
            "root retains both alternative moves");
    require(record.mainline().size() == 1 && record.mainline()[0] == e4Node,
            "new variation does not replace the existing mainline");

    require(record.setMainlineChild(root, d4Node),
            "an existing child can become the mainline continuation");
    require(record.setCurrent(root) && record.goToMainlineChild()
                && record.current() == d4Node,
            "navigation follows the newly selected mainline");
    require(record.setCurrent(root) && record.selectChild(0)
                && record.current() == e4Node,
            "a variation can be selected by child index");
}

void testRejectsInvalidMovesAndForeignNodes()
{
    GameRecord record;
    auto* root = record.current();
    Position position;
    const auto e4 = play(position, "e2e4");
    auto* e4Node = record.addMove("e2e4", e4.san, e4.fen);
    require(e4Node != nullptr, "valid move is accepted");

    require(record.addMove("e2e5", "e5", e4.fen, root, false) == nullptr,
            "illegal move from parent position is rejected");
    require(record.addMove("e2e4", "e4", e4.fen, root, false) == nullptr,
            "duplicate child move is rejected");
    require(record.addMove("e2e4", "d4", e4.fen, root, false) == nullptr,
            "SAN that disagrees with the UCI move is rejected");
    require(record.addMove("e7e5", "e5", "not a FEN", e4Node) == nullptr,
            "inconsistent resulting position is rejected");

    GameNode foreign;
    require(!record.setCurrent(&foreign),
            "a node owned by another record cannot become current");
    require(!record.setMainlineChild(root, &foreign),
            "a foreign node cannot become a mainline child");
    require(!record.setMainlineChild(e4Node, root),
            "a parent cannot select its own ancestor as a child");
}

void testTagsResultsAndChess960()
{
    GameRecord record;
    record.setTag("Event", "ChessLab test");
    record.setTag("White", "Engine A");
    require(record.tags().at("Event") == "ChessLab test",
            "PGN-style tags are retained");
    require(record.setResult("1-0") && record.result() == "1-0",
            "valid game result is stored");
    require(!record.setResult("win"),
            "invalid game result is rejected");
    require(record.result() == "1-0",
            "invalid result does not overwrite the previous result");

    GameRecord chess960(chesslab::chess::Variant::Chess960);
    require(chess960.variant() == chesslab::chess::Variant::Chess960,
            "Chess960 variant is retained");
    Position position;
    require(position.loadFen(chess960.root().fen,
                             chesslab::chess::Variant::Chess960),
            "default Chess960 root is a valid X-FEN");
}

} // namespace

int main()
{
    testMainlineAndNavigation();
    testVariationsAndMainlineSelection();
    testRejectsInvalidMovesAndForeignNodes();
    testTagsResultsAndChess960();
    std::cout << "All ChessLab game record tests passed.\n";
    return EXIT_SUCCESS;
}

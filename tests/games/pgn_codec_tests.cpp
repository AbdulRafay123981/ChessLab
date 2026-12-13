#include "chesslab/games/pgn_codec.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

namespace {

void require(bool condition, const char* message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

} // namespace

int main()
{
    using chesslab::games::PgnCodec;

    const std::string sample =
        "[Event \"ChessLab test\"]\n"
        "[Site \"Local \\\"board\\\"\"]\n"
        "[Result \"*\"]\n"
        "\n"
        "1. e4 {King pawn opening} (1. d4 d5) e5 "
        "2. Nf3 $6 Nc6 3. Bb5!? a6 *";

    auto parsed = PgnCodec::parse(sample);
    require(static_cast<bool>(parsed), "parse standard PGN with a variation");
    require(parsed.record->tags().at("Event") == "ChessLab test",
            "preserve tag values");
    require(parsed.record->tags().at("Site") == "Local \"board\"",
            "unescape quoted tag values");
    require(parsed.record->root().mainlineChild != nullptr,
            "create mainline root move");

    const auto& e4 = *parsed.record->root().mainlineChild;
    require(e4.sanMove == "e4", "store canonical SAN");
    require(e4.comment == "King pawn opening", "preserve brace comments");
    require(parsed.record->root().children.size() == 2,
            "retain alternative first moves at the root");
    require(parsed.record->root().children[1]->sanMove == "d4",
            "store variation branch");
    require(parsed.record->root().children[1]->mainlineChild != nullptr,
            "continue the variation mainline");

    const auto mainline = parsed.record->mainline();
    require(mainline.size() == 6, "preserve all mainline plies");
    require(mainline[2]->nags.size() == 1 && mainline[2]->nags[0] == 6,
            "preserve numeric annotation glyphs");
    require(mainline[4]->nags.size() == 1 && mainline[4]->nags[0] == 5,
            "convert symbolic annotations to NAGs");

    const auto serialized = PgnCodec::write(*parsed.record);
    require(serialized.find("(1. d4 1... d5") != std::string::npos
                || serialized.find("(1. d4 d5") != std::string::npos,
            "serialize a side variation");
    auto reparsed = PgnCodec::parse(serialized);
    require(static_cast<bool>(reparsed), "round-trip serialized PGN");
    require(reparsed.record->mainline().size() == mainline.size(),
            "round-trip mainline length");
    require(reparsed.record->root().mainlineChild->comment
                == "King pawn opening",
            "round-trip comments");

    auto badSan = PgnCodec::parse("1. e5 *");
    require(!badSan && badSan.error.find("SAN") != std::string::npos,
            "reject illegal SAN");

    auto badSetup = PgnCodec::parse("[SetUp \"1\"]\n\n1. e4 *");
    require(!badSetup, "reject SetUp without FEN");

    const auto chess960Fen =
        chesslab::chess::Position::chess960StartingXfen(518);
    const std::string chess960Pgn =
        "[Variant \"Chess960\"]\n"
        "[SetUp \"1\"]\n"
        "[FEN \"" + chess960Fen + "\"]\n\n*";
    auto chess960 = PgnCodec::parse(chess960Pgn);
    require(static_cast<bool>(chess960), "load Chess960 X-FEN");
    require(chess960.record->variant()
                == chesslab::chess::Variant::Chess960,
            "retain Chess960 variant");
    require(PgnCodec::write(*chess960.record).find("[Variant \"Chess960\"]")
                != std::string::npos,
            "write Chess960 variant tag");

    std::cout << "All PGN codec tests passed.\n";
    return 0;
}

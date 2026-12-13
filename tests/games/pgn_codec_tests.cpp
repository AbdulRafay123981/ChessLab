#include "chesslab/games/pgn_codec.hpp"

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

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

    const std::string collectionText =
        "[Event \"First game\"]\n[White \"Alpha\"]\n[Black \"Beta\"]\n[Result \"1-0\"]\n\n"
        "1. e4 e5 2. Nf3 1-0\n\n"
        "[Event \"Second game\"]\n[White \"Gamma\"]\n[Black \"Delta\"]\n[Result \"0-1\"]\n\n"
        "1. d4 d5 2. c4 e6 0-1\n";
    auto collection = PgnCodec::parseMany(collectionText);
    require(static_cast<bool>(collection), "parse a multi-game PGN collection");
    require(collection.records.size() == 2, "find both games in a PGN collection");
    require(collection.records[0]->tags().at("Event") == "First game",
            "preserve first game's tags");
    require(collection.records[1]->tags().at("Event") == "Second game",
            "preserve second game's tags");
    require(collection.records[0]->mainline().size() == 3
                && collection.records[1]->mainline().size() == 4,
            "keep each game's move tree independent");
    const std::vector<const chesslab::games::GameRecord*> collectionRecords = {
        collection.records[0].get(), collection.records[1].get()
    };
    const auto combined = PgnCodec::writeMany(collectionRecords);
    auto combinedAgain = PgnCodec::parseMany(combined);
    require(static_cast<bool>(combinedAgain) && combinedAgain.records.size() == 2,
            "round-trip a multi-game PGN collection");
    auto malformedCollection = PgnCodec::parseMany(
        "[Event \"Good\"]\n\n1. e4 *\n\n[Event \"Bad\"]\n\n1. e5 *");
    require(!malformedCollection && malformedCollection.records.empty(),
            "reject a collection containing an invalid game atomically");
    require(malformedCollection.errorOffset > 0,
            "report the malformed game's collection offset");
    std::cout << "All PGN codec tests passed.\n";
    return 0;
}

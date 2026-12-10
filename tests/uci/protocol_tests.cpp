#include "chesslab/uci/protocol.hpp"

#include <cstdlib>
#include <iostream>

namespace {

void require(bool condition, const char* message)
{
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void testOptionParsing()
{
    const auto hash = chesslab::uci::parseOption(
        "option name Hash type spin default 16 min 1 max 33554432");
    require(hash.has_value(), "Hash option is parsed");
    require(hash->name == "Hash", "option name is preserved");
    require(hash->type == chesslab::uci::OptionType::Spin, "spin option type is parsed");
    require(hash->defaultValue == "16", "spin default is parsed");
    require(hash->minimum == 1 && hash->maximum == 33554432,
            "spin bounds are parsed");

    const auto style = chesslab::uci::parseOption(
        "option name Style type combo default Normal var Normal var Risky var Very Risky");
    require(style.has_value(), "combo option is parsed");
    require(style->defaultValue == "Normal", "combo default is parsed");
    require(style->choices.size() == 3, "combo choices are parsed");
    require(style->choices[2] == "Very Risky", "multi-word combo choice is preserved");
}

void testInfoParsing()
{
    const auto info = chesslab::uci::parseInfo(
        "info depth 18 seldepth 27 multipv 2 score cp 34 nodes 123456 "
        "nps 987654 time 250 hashfull 42 tbhits 3 pv e2e4 e7e5 g1f3");
    require(info.has_value(), "info line is parsed");
    require(info->depth == 18 && info->selectiveDepth == 27,
            "depth values are parsed");
    require(info->multiPv == 2, "MultiPV index is parsed");
    require(info->score.has_value()
            && info->score->type == chesslab::uci::ScoreType::Centipawns
            && info->score->value == 34, "centipawn score is parsed");
    require(info->nodes == 123456 && info->nodesPerSecond == 987654,
            "node statistics are parsed");
    require(info->timeMs == 250 && info->hashFull == 42 && info->tablebaseHits == 3,
            "search statistics are parsed");
    require(info->principalVariation.size() == 3
            && info->principalVariation[0] == "e2e4",
            "principal variation is parsed");

    const auto mate = chesslab::uci::parseInfo(
        "info depth 22 score mate -3 upperbound pv h7h8q");
    require(mate.has_value() && mate->score.has_value(),
            "mate score line is parsed");
    require(mate->score->type == chesslab::uci::ScoreType::Mate
            && mate->score->value == -3 && mate->score->upperBound,
            "mate score and bound are parsed");
}

void testBestMoveParsing()
{
    const auto best = chesslab::uci::parseBestMove("bestmove e2e4 ponder e7e5");
    require(best.has_value(), "bestmove line is parsed");
    require(best->move == "e2e4" && best->ponder == "e7e5",
            "best move and ponder move are parsed");

    const auto noMove = chesslab::uci::parseBestMove("bestmove 0000");
    require(noMove.has_value() && noMove->move == "0000",
            "null best move is preserved");
}

} // namespace

int main()
{
    testOptionParsing();
    testInfoParsing();
    testBestMoveParsing();
    std::cout << "All ChessLab UCI protocol tests passed.\n";
    return EXIT_SUCCESS;
}

#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace chesslab::uci {

enum class OptionType {
    Check,
    Spin,
    Combo,
    Button,
    String,
    Unknown
};

struct EngineOption {
    std::string name;
    OptionType type = OptionType::Unknown;
    std::optional<std::string> defaultValue;
    std::optional<std::int64_t> minimum;
    std::optional<std::int64_t> maximum;
    std::vector<std::string> choices;
};

enum class ScoreType {
    Centipawns,
    Mate
};

struct EngineScore {
    ScoreType type = ScoreType::Centipawns;
    int value = 0;
    bool lowerBound = false;
    bool upperBound = false;
};

struct EngineInfo {
    std::optional<int> depth;
    std::optional<int> selectiveDepth;
    std::optional<int> multiPv;
    std::optional<std::int64_t> nodes;
    std::optional<std::int64_t> nodesPerSecond;
    std::optional<std::int64_t> timeMs;
    std::optional<int> hashFull;
    std::optional<int> tablebaseHits;
    std::optional<std::string> currentMove;
    std::optional<int> currentMoveNumber;
    std::optional<EngineScore> score;
    std::vector<std::string> principalVariation;
    std::optional<std::string> text;
};

struct BestMove {
    std::string move;
    std::optional<std::string> ponder;
};

[[nodiscard]] std::optional<EngineOption> parseOption(std::string_view line);
[[nodiscard]] std::optional<EngineInfo> parseInfo(std::string_view line);
[[nodiscard]] std::optional<BestMove> parseBestMove(std::string_view line);

} // namespace chesslab::uci

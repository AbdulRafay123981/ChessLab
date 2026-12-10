#include "chesslab/uci/protocol.hpp"

#include <charconv>
#include <string>
#include <string_view>

namespace chesslab::uci {
namespace {

std::string_view trim(std::string_view value)
{
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string_view::npos) {
        return {};
    }
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

std::vector<std::string_view> words(std::string_view value)
{
    std::vector<std::string_view> result;
    std::size_t position = 0;

    while (position < value.size()) {
        position = value.find_first_not_of(" \t", position);
        if (position == std::string_view::npos) {
            break;
        }
        const auto end = value.find_first_of(" \t", position);
        result.push_back(value.substr(position,
            end == std::string_view::npos ? value.size() - position : end - position));
        if (end == std::string_view::npos) {
            break;
        }
        position = end;
    }
    return result;
}

template <typename Number>
std::optional<Number> number(std::string_view value)
{
    Number parsed{};
    const auto result = std::from_chars(value.data(), value.data() + value.size(), parsed);
    if (result.ec != std::errc{} || result.ptr != value.data() + value.size()) {
        return std::nullopt;
    }
    return parsed;
}

bool marker(std::string_view word)
{
    return word == "default" || word == "min" || word == "max" || word == "var";
}

void append(std::string& target, std::string_view value)
{
    target.append(value.data(), value.size());
}

} // namespace

std::optional<EngineOption> parseOption(std::string_view line)
{
    const auto tokens = words(trim(line));
    if (tokens.size() < 5 || tokens[0] != "option" || tokens[1] != "name") {
        return std::nullopt;
    }

    std::size_t typeIndex = 2;
    while (typeIndex < tokens.size() && tokens[typeIndex] != "type") {
        ++typeIndex;
    }
    if (typeIndex == tokens.size() || typeIndex + 1 >= tokens.size()) {
        return std::nullopt;
    }

    EngineOption option;
    for (std::size_t i = 2; i < typeIndex; ++i) {
        if (!option.name.empty()) {
            option.name += ' ';
        }
        append(option.name, tokens[i]);
    }

    const auto type = tokens[typeIndex + 1];
    if (type == "check") option.type = OptionType::Check;
    else if (type == "spin") option.type = OptionType::Spin;
    else if (type == "combo") option.type = OptionType::Combo;
    else if (type == "button") option.type = OptionType::Button;
    else if (type == "string") option.type = OptionType::String;

    std::size_t i = typeIndex + 2;
    while (i < tokens.size()) {
        const auto key = tokens[i++];
        if (key == "default" && i < tokens.size()) {
            std::string value;
            append(value, tokens[i++]);
            while (i < tokens.size() && !marker(tokens[i])) {
                value += ' ';
                append(value, tokens[i++]);
            }
            option.defaultValue = std::move(value);
        } else if ((key == "min" || key == "max") && i < tokens.size()) {
            const auto parsed = number<std::int64_t>(tokens[i++]);
            if (parsed) {
                if (key == "min") option.minimum = *parsed;
                else option.maximum = *parsed;
            }
        } else if (key == "var" && i < tokens.size()) {
            std::string choice;
            append(choice, tokens[i++]);
            while (i < tokens.size() && !marker(tokens[i])) {
                choice += ' ';
                append(choice, tokens[i++]);
            }
            option.choices.push_back(std::move(choice));
        }
    }

    if (option.name.empty()) {
        return std::nullopt;
    }
    return option;
}

std::optional<EngineInfo> parseInfo(std::string_view line)
{
    const auto tokens = words(trim(line));
    if (tokens.empty() || tokens[0] != "info") {
        return std::nullopt;
    }

    EngineInfo info;
    std::size_t i = 1;
    while (i < tokens.size()) {
        const auto key = tokens[i++];
        const auto nextInt = [&]() -> std::optional<int> {
            if (i >= tokens.size()) return std::nullopt;
            return number<int>(tokens[i++]);
        };
        const auto nextInt64 = [&]() -> std::optional<std::int64_t> {
            if (i >= tokens.size()) return std::nullopt;
            return number<std::int64_t>(tokens[i++]);
        };

        if (key == "depth") info.depth = nextInt();
        else if (key == "seldepth") info.selectiveDepth = nextInt();
        else if (key == "multipv") info.multiPv = nextInt();
        else if (key == "nodes") info.nodes = nextInt64();
        else if (key == "nps") info.nodesPerSecond = nextInt64();
        else if (key == "time") info.timeMs = nextInt64();
        else if (key == "hashfull") info.hashFull = nextInt();
        else if (key == "tbhits") info.tablebaseHits = nextInt();
        else if (key == "currmovenumber") info.currentMoveNumber = nextInt();
        else if (key == "currmove" && i < tokens.size()) info.currentMove = std::string(tokens[i++]);
        else if (key == "score" && i + 1 < tokens.size()) {
            EngineScore score;
            if (tokens[i] == "cp") score.type = ScoreType::Centipawns;
            else if (tokens[i] == "mate") score.type = ScoreType::Mate;
            else {
                ++i;
                continue;
            }
            ++i;
            const auto parsed = nextInt();
            if (parsed) {
                score.value = *parsed;
                if (i < tokens.size() && tokens[i] == "lowerbound") {
                    score.lowerBound = true;
                    ++i;
                } else if (i < tokens.size() && tokens[i] == "upperbound") {
                    score.upperBound = true;
                    ++i;
                }
                info.score = score;
            }
        } else if (key == "pv") {
            for (; i < tokens.size(); ++i) {
                info.principalVariation.emplace_back(tokens[i]);
            }
            break;
        } else if (key == "string") {
            std::string value;
            for (; i < tokens.size(); ++i) {
                if (!value.empty()) value += ' ';
                append(value, tokens[i]);
            }
            info.text = std::move(value);
            break;
        }
        // Unknown UCI info fields are deliberately ignored for forward compatibility.
    }
    return info;
}

std::optional<BestMove> parseBestMove(std::string_view line)
{
    const auto tokens = words(trim(line));
    if (tokens.size() < 2 || tokens[0] != "bestmove") {
        return std::nullopt;
    }

    BestMove result;
    result.move = std::string(tokens[1]);
    if (tokens.size() >= 4 && tokens[2] == "ponder") {
        result.ponder = std::string(tokens[3]);
    }
    return result;
}

} // namespace chesslab::uci

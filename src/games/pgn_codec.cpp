#include "chesslab/games/pgn_codec.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace chesslab::games {
namespace {

enum class TokenKind { Atom, Comment, OpenVariation, CloseVariation };

struct Token {
    TokenKind kind = TokenKind::Atom;
    std::string text;
    std::size_t offset = 0;
};

std::string trim(std::string value)
{
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
        return {};
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

std::string normalizedSan(std::string san)
{
    std::replace(san.begin(), san.end(), '0', 'O');
    while (!san.empty() && (san.back() == '+' || san.back() == '#'))
        san.pop_back();
    return san;
}

bool isResult(const std::string& value)
{
    return value == "1-0" || value == "0-1"
        || value == "1/2-1/2" || value == "*";
}

std::string escapeTag(const std::string& value)
{
    std::string result;
    result.reserve(value.size());
    for (char ch : value) {
        if (ch == '\\' || ch == '"')
            result.push_back('\\');
        if (ch == '\n') {
            result += "\\n";
        } else if (ch == '\r') {
            result += "\\r";
        } else {
            result.push_back(ch);
        }
    }
    return result;
}

std::vector<Token> tokenize(std::string_view text)
{
    std::vector<Token> tokens;
    std::size_t i = 0;
    while (i < text.size()) {
        const char ch = text[i];
        if (std::isspace(static_cast<unsigned char>(ch))) {
            ++i;
            continue;
        }

        const auto start = i;
        if (ch == '(' || ch == ')') {
            tokens.push_back({ch == '(' ? TokenKind::OpenVariation
                                        : TokenKind::CloseVariation,
                              std::string(1, ch), i++});
            continue;
        }
        if (ch == '{') {
            ++i;
            std::string comment;
            while (i < text.size() && text[i] != '}')
                comment.push_back(text[i++]);
            if (i < text.size())
                ++i;
            tokens.push_back({TokenKind::Comment, trim(std::move(comment)), start});
            continue;
        }
        if (ch == ';') {
            ++i;
            std::string comment;
            while (i < text.size() && text[i] != '\n')
                comment.push_back(text[i++]);
            tokens.push_back({TokenKind::Comment, trim(std::move(comment)), start});
            continue;
        }

        while (i < text.size()
               && !std::isspace(static_cast<unsigned char>(text[i]))
               && text[i] != '(' && text[i] != ')' && text[i] != '{'
               && text[i] != ';') {
            ++i;
        }
        tokens.push_back({TokenKind::Atom,
                          std::string(text.substr(start, i - start)), start});
    }
    return tokens;
}

bool parseTags(std::string_view input, std::map<std::string, std::string>& tags,
               std::size_t& movetextOffset, std::string& error,
               std::size_t& errorOffset)
{
    std::size_t i = 0;
    while (i < input.size()) {
        while (i < input.size()
               && std::isspace(static_cast<unsigned char>(input[i])))
            ++i;
        if (i >= input.size() || input[i] != '[')
            break;

        const auto tagOffset = i++;
        while (i < input.size()
               && std::isspace(static_cast<unsigned char>(input[i])))
            ++i;
        const auto nameStart = i;
        while (i < input.size()
               && (std::isalnum(static_cast<unsigned char>(input[i]))
                   || input[i] == '_'))
            ++i;
        if (nameStart == i) {
            error = "Expected a PGN tag name.";
            errorOffset = tagOffset;
            return false;
        }
        std::string name(input.substr(nameStart, i - nameStart));
        while (i < input.size()
               && std::isspace(static_cast<unsigned char>(input[i])))
            ++i;
        if (i >= input.size() || input[i++] != '"') {
            error = "Expected a quoted PGN tag value.";
            errorOffset = i;
            return false;
        }

        std::string value;
        bool closed = false;
        while (i < input.size()) {
            char ch = input[i++];
            if (ch == '"') {
                closed = true;
                break;
            }
            if (ch == '\\' && i < input.size()) {
                const char escaped = input[i++];
                if (escaped == 'n') value.push_back('\n');
                else if (escaped == 'r') value.push_back('\r');
                else value.push_back(escaped);
            } else {
                value.push_back(ch);
            }
        }
        if (!closed) {
            error = "Unterminated quoted PGN tag value.";
            errorOffset = tagOffset;
            return false;
        }
        while (i < input.size()
               && std::isspace(static_cast<unsigned char>(input[i])))
            ++i;
        if (i >= input.size() || input[i++] != ']') {
            error = "Expected ']' after PGN tag.";
            errorOffset = i;
            return false;
        }
        tags.insert_or_assign(std::move(name), std::move(value));
    }
    movetextOffset = i;
    return true;
}

bool stripMoveNumber(std::string& token)
{
    std::size_t i = 0;
    while (i < token.size()
           && std::isdigit(static_cast<unsigned char>(token[i])))
        ++i;
    if (i == 0 || i == token.size() || token[i] != '.')
        return false;
    while (i < token.size() && token[i] == '.')
        ++i;
    token.erase(0, i);
    return true;
}

unsigned symbolicNag(const std::string& suffix)
{
    if (suffix == "!") return 1;
    if (suffix == "?") return 2;
    if (suffix == "!!") return 3;
    if (suffix == "??") return 4;
    if (suffix == "!?") return 5;
    if (suffix == "?!") return 6;
    return 0;
}

class Parser {
public:
    Parser(std::unique_ptr<GameRecord> record, std::vector<Token> tokens)
        : record_(std::move(record)), tokens_(std::move(tokens))
    {
    }

    PgnParseResult run()
    {
        chess::Position start;
        if (!start.loadFen(record_->root().fen, record_->variant()))
            return fail("The PGN starting position is invalid.", 0);

        GameNode* end = nullptr;
        if (!parseLine(record_->current(), start, false, end))
            return fail(error_, errorOffset_);
        if (index_ < tokens_.size()
            && tokens_[index_].kind == TokenKind::CloseVariation)
            return fail("Unexpected closing variation parenthesis.",
                        tokens_[index_].offset);
        return {std::move(record_), {}, 0};
    }

private:
    PgnParseResult fail(std::string message, std::size_t offset)
    {
        return {nullptr, std::move(message), offset};
    }

    bool parseLine(GameNode* startNode, chess::Position position,
                   bool variation, GameNode*& endNode)
    {
        GameNode* current = startNode;
        GameNode* previousMoveParent = nullptr;
        bool firstMove = true;

        while (index_ < tokens_.size()) {
            const Token& token = tokens_[index_];
            if (token.kind == TokenKind::CloseVariation) {
                if (!variation) {
                    error_ = "Unexpected closing variation parenthesis.";
                    errorOffset_ = token.offset;
                    return false;
                }
                ++index_;
                endNode = current;
                return true;
            }
            if (token.kind == TokenKind::OpenVariation) {
                ++index_;
                if (!previousMoveParent) {
                    error_ = "A variation must follow a move.";
                    errorOffset_ = token.offset;
                    return false;
                }
                chess::Position branchPosition;
                if (!branchPosition.loadFen(previousMoveParent->fen,
                                            record_->variant())) {
                    error_ = "Could not restore the position before a variation.";
                    errorOffset_ = token.offset;
                    return false;
                }
                GameNode* ignored = nullptr;
                if (!parseLine(previousMoveParent, std::move(branchPosition),
                               true, ignored))
                    return false;
                continue;
            }
            if (token.kind == TokenKind::Comment) {
                ++index_;
                if (!token.text.empty()) {
                    if (!current->comment.empty())
                        current->comment += "\n";
                    current->comment += token.text;
                }
                continue;
            }

            std::string san = token.text;
            ++index_;
            if (san.empty())
                continue;
            if (resultSeen_) {
                error_ = "Unexpected movetext after the game result.";
                errorOffset_ = token.offset;
                return false;
            }
            if (san.front() == '$') {
                unsigned nag = 0;
                const auto digits = std::string_view(san).substr(1);
                const auto parsed = std::from_chars(
                    digits.data(), digits.data() + digits.size(), nag);
                if (parsed.ec != std::errc{} || parsed.ptr != digits.data() + digits.size()
                    || !previousMoveParent) {
                    error_ = "Invalid or misplaced numeric annotation glyph.";
                    errorOffset_ = token.offset;
                    return false;
                }
                current->nags.push_back(nag);
                continue;
            }

            stripMoveNumber(san);
            if (san.empty() || san == "..." || san == "e.p." || san == "ep")
                continue;
            if (isResult(san)) {
                if (variation) {
                    error_ = "A game result cannot appear inside a variation.";
                    errorOffset_ = token.offset;
                    return false;
                }
                if (!record_->setResult(san)) {
                    error_ = "Invalid PGN game result.";
                    errorOffset_ = token.offset;
                    return false;
                }
                resultSeen_ = true;
                endNode = current;
                continue;
            }

            std::string annotation;
            while (!san.empty()
                   && (san.back() == '!' || san.back() == '?')) {
                annotation.insert(annotation.begin(), san.back());
                san.pop_back();
            }
            const unsigned nag = symbolicNag(annotation);
            if (san.empty()) {
                error_ = "An annotation has no move to annotate.";
                errorOffset_ = token.offset;
                return false;
            }

            std::string matchingUci;
            const auto targetSan = normalizedSan(san);
            for (const auto& uci : position.legalMovesUci()) {
                if (normalizedSan(position.sanUci(uci)) == targetSan) {
                    if (!matchingUci.empty()) {
                        error_ = "The SAN token is ambiguous in this position.";
                        errorOffset_ = token.offset;
                        return false;
                    }
                    matchingUci = uci;
                }
            }
            if (matchingUci.empty()) {
                error_ = "Illegal or unrecognized SAN move: " + san;
                errorOffset_ = token.offset;
                return false;
            }

            previousMoveParent = current;
            const auto canonicalSan = position.sanUci(matchingUci);
            if (!position.playUci(matchingUci)) {
                error_ = "Could not apply the parsed SAN move.";
                errorOffset_ = token.offset;
                return false;
            }
            auto* added = record_->addMove(matchingUci, canonicalSan,
                                           position.fen(), current,
                                           !firstMove || !variation);
            if (!added) {
                error_ = "Could not add the parsed move to the game tree.";
                errorOffset_ = token.offset;
                return false;
            }
            current = added;
            if (nag != 0)
                current->nags.push_back(nag);
            firstMove = false;
        }

        if (variation) {
            error_ = "Unclosed PGN variation.";
            errorOffset_ = tokens_.empty() ? 0 : tokens_.back().offset;
            return false;
        }
        endNode = current;
        return true;
    }

    std::unique_ptr<GameRecord> record_;
    std::vector<Token> tokens_;
    std::size_t index_ = 0;
    std::string error_;
    std::size_t errorOffset_ = 0;
    bool resultSeen_ = false;
};

void appendComment(std::ostringstream& out, const GameNode& node)
{
    if (!node.comment.empty())
        out << " {" << node.comment << "}";
}

void appendNagAndComment(std::ostringstream& out, const GameNode& node)
{
    for (unsigned nag : node.nags)
        out << " $" << nag;
    appendComment(out, node);
}

void writeLine(std::ostringstream& out, const GameNode* first,
               chess::Variant variant, bool emitInitialSiblings = true)
{
    const GameNode* node = first;
    bool firstInLine = true;
    while (node) {
        chess::Position before;
        if (!before.loadFen(node->parent->fen, variant))
            return;
        const auto fen = node->parent->fen;
        std::istringstream fenStream(fen);
        std::string placement, active, castling, ep;
        unsigned halfmove = 0;
        unsigned fullmove = 1;
        fenStream >> placement >> active >> castling >> ep >> halfmove >> fullmove;
        if (before.whiteToMove())
            out << fullmove << ". ";
        else if (firstInLine)
            out << fullmove << "... ";

        out << node->sanMove;
        appendNagAndComment(out, *node);

        if (!firstInLine || emitInitialSiblings) {
            for (const auto& sibling : node->parent->children) {
                if (sibling.get() == node)
                    continue;
                out << " (";
                writeLine(out, sibling.get(), variant, false);
                out << ")";
            }
        }
        out << ' ';
        node = node->mainlineChild;
        firstInLine = false;
    }
}

} // namespace

PgnParseResult PgnCodec::parse(std::string_view pgn)
{
    std::map<std::string, std::string> tags;
    std::size_t movetextOffset = 0;
    std::string error;
    std::size_t errorOffset = 0;
    if (!parseTags(pgn, tags, movetextOffset, error, errorOffset))
        return {nullptr, std::move(error), errorOffset};

    chess::Variant variant = chess::Variant::Standard;
    if (const auto it = tags.find("Variant"); it != tags.end()) {
        if (it->second == "Chess960" || it->second == "Fischerandom")
            variant = chess::Variant::Chess960;
        else if (it->second != "Standard" && it->second != "chess")
            return {nullptr, "Unsupported PGN variant: " + it->second, 0};
    }

    std::string initialFen;
    if (const auto it = tags.find("FEN"); it != tags.end())
        initialFen = it->second;
    if (!initialFen.empty()) {
        chess::Position check;
        if (!check.loadFen(initialFen, variant))
            return {nullptr, "The PGN FEN tag is invalid for the selected variant.", 0};
    } else if (tags.contains("SetUp") && tags.at("SetUp") == "1") {
        return {nullptr, "SetUp=1 requires a FEN tag.", 0};
    }

    auto record = std::make_unique<GameRecord>(variant, initialFen);
    for (auto& [name, value] : tags)
        record->setTag(name, value);

    auto tokens = tokenize(pgn.substr(movetextOffset));
    for (auto& token : tokens)
        token.offset += movetextOffset;
    return Parser(std::move(record), std::move(tokens)).run();
}

PgnCollectionParseResult PgnCodec::parseMany(std::string_view pgn)
{
    PgnCollectionParseResult collection;
    std::size_t gameStart = 0;

    const auto endsWithResult = [](std::string_view text) {
        const auto tokens = tokenize(text);
        for (auto it = tokens.rbegin(); it != tokens.rend(); ++it) {
            if (it->kind != TokenKind::Atom)
                continue;
            std::string atom = it->text;
            stripMoveNumber(atom);
            return isResult(atom);
        }
        return false;
    };

    const auto appendGame = [&](std::size_t end) -> bool {
        const auto chunk = pgn.substr(gameStart, end - gameStart);
        if (trim(std::string(chunk)).empty())
            return true;
        auto parsed = parse(chunk);
        if (!parsed) {
            collection.error = std::move(parsed.error);
            collection.errorOffset = gameStart + parsed.errorOffset;
            return false;
        }
        collection.records.push_back(std::move(parsed.record));
        return true;
    };

    std::size_t lineStart = 0;
    while (lineStart < pgn.size()) {
        std::size_t lineEnd = pgn.find('\n', lineStart);
        if (lineEnd == std::string_view::npos)
            lineEnd = pgn.size();
        const auto line = pgn.substr(lineStart, lineEnd - lineStart);
        const auto first = line.find_first_not_of(" \t\r");
        const bool startsTag = first != std::string_view::npos && line[first] == '[';
        if (startsTag && lineStart > gameStart
            && endsWithResult(pgn.substr(gameStart, lineStart - gameStart))) {
            if (!appendGame(lineStart)) {
                collection.records.clear();
                return collection;
            }
            gameStart = lineStart;
        }
        lineStart = lineEnd + (lineEnd < pgn.size() ? 1 : 0);
    }

    if (!appendGame(pgn.size())) {
        collection.records.clear();
        return collection;
    }
    if (collection.records.empty()) {
        collection.error = "No PGN games were found.";
        collection.errorOffset = 0;
    }
    return collection;
}

std::string PgnCodec::write(const GameRecord& record)
{
    std::map<std::string, std::string> tags = record.tags();
    tags.insert_or_assign("Result", record.result());
    if (record.variant() == chess::Variant::Chess960)
        tags.insert_or_assign("Variant", "Chess960");
    if (record.root().fen != chess::Position{}.fen()) {
        tags.insert_or_assign("SetUp", "1");
        tags.insert_or_assign("FEN", record.root().fen);
    }

    std::ostringstream out;
    for (const auto& [name, value] : tags)
        out << '[' << name << " \"" << escapeTag(value) << "\"]\n";
    if (!tags.empty())
        out << '\n';

    appendComment(out, record.root());
    writeLine(out, record.root().mainlineChild, record.variant());
    out << record.result();
    return out.str();
}

std::string PgnCodec::writeMany(const std::vector<const GameRecord*>& records)
{
    std::ostringstream out;
    bool first = true;
    for (const auto* record : records) {
        if (!record)
            continue;
        if (!first)
            out << "\n\n";
        out << write(*record);
        first = false;
    }
    return out.str();
}

} // namespace chesslab::games

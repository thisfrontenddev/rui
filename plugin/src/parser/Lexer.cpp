#include "Lexer.hpp"
#include <cctype>
#include <unordered_map>

namespace NightUI {

namespace {

const std::unordered_map<std::string, TokenType> kKeywords = {
    {"page", TokenType::Page},
    {"component", TokenType::Component},
    {"import", TokenType::Import},
    {"from", TokenType::From},
    {"use", TokenType::Use},
    {"atlas", TokenType::Atlas},
    {"font", TokenType::Font},
    {"styles", TokenType::Styles},
    {"If", TokenType::If},
    {"Else", TokenType::Else},
};

class LexerState {
public:
    LexerState(const std::string& source, const std::string& filename)
        : src_(source), filename_(filename) {}

    LexResult Run() {
        while (!AtEnd()) {
            SkipWhitespace();
            if (AtEnd()) break;

            char c = Peek();

            // Line comment
            if (c == '/' && PeekNext() == '/') {
                SkipLineComment();
                continue;
            }

            // String literal
            if (c == '"') {
                LexString();
                continue;
            }

            // Number literal
            if (std::isdigit(c)) {
                LexNumber();
                continue;
            }

            // Two-character tokens
            if (c == '<' && PeekNext() == '/') {
                Emit(TokenType::LAngleSlash, "</");
                Advance(); Advance();
                continue;
            }
            if (c == '/' && PeekNext() == '>') {
                Emit(TokenType::SlashRAngle, "/>");
                Advance(); Advance();
                continue;
            }
            if (c == '=' && PeekNext() == '>') {
                Emit(TokenType::Arrow, "=>");
                Advance(); Advance();
                continue;
            }

            // Single-character tokens
            switch (c) {
                case '<': Emit(TokenType::LAngle, "<"); Advance(); inTag_ = true; continue;
                case '>': Emit(TokenType::RAngle, ">"); Advance(); inTag_ = false; MaybeLexTextContent(); continue;
                case '{': Emit(TokenType::LBrace, "{"); Advance(); braceDepth_++; continue;
                case '}': Emit(TokenType::RBrace, "}"); Advance(); braceDepth_--; if (braceDepth_ <= 0) { braceDepth_ = 0; MaybeLexTextContent(); } continue;
                case '(': Emit(TokenType::LParen, "("); Advance(); continue;
                case ')': Emit(TokenType::RParen, ")"); Advance(); continue;
                case '=': Emit(TokenType::Equals, "="); Advance(); continue;
                case ',': Emit(TokenType::Comma, ","); Advance(); continue;
                case '.': Emit(TokenType::Dot, "."); Advance(); continue;
                case ':': Emit(TokenType::Colon, ":"); Advance(); continue;
                case ';': Emit(TokenType::Semicolon, ";"); Advance(); continue;
                case '+': Emit(TokenType::Plus, "+"); Advance(); continue;
                case '-': Emit(TokenType::Minus, "-"); Advance(); continue;
                case '*': Emit(TokenType::Star, "*"); Advance(); continue;
                case '/': Emit(TokenType::Slash, "/"); Advance(); continue;
                case '!': Emit(TokenType::Bang, "!"); Advance(); continue;
                case '?': Emit(TokenType::Question, "?"); Advance(); continue;
                default: break;
            }

            // Identifier or keyword
            if (std::isalpha(c) || c == '_') {
                LexIdentifier();
                continue;
            }

            // Unknown character
            Error("Unexpected character: " + std::string(1, c));
            Advance();
        }

        Emit(TokenType::Eof, "");
        return result_;
    }

private:
    bool AtEnd() const { return pos_ >= src_.size(); }
    char Peek() const { return AtEnd() ? '\0' : src_[pos_]; }
    char PeekNext() const { return (pos_ + 1 >= src_.size()) ? '\0' : src_[pos_ + 1]; }

    char Advance() {
        char c = src_[pos_++];
        if (c == '\n') { line_++; col_ = 1; }
        else { col_++; }
        return c;
    }

    void SkipWhitespace() {
        while (!AtEnd() && std::isspace(Peek())) {
            Advance();
        }
    }

    void SkipLineComment() {
        while (!AtEnd() && Peek() != '\n') Advance();
    }

    void LexString() {
        int startLine = line_, startCol = col_;
        Advance(); // skip opening "
        std::string value;
        while (!AtEnd() && Peek() != '"') {
            if (Peek() == '\\') {
                Advance();
                if (!AtEnd()) {
                    char esc = Advance();
                    switch (esc) {
                        case 'n': value += '\n'; break;
                        case 't': value += '\t'; break;
                        case '\\': value += '\\'; break;
                        case '"': value += '"'; break;
                        default: value += esc; break;
                    }
                }
            } else {
                value += Advance();
            }
        }
        if (!AtEnd()) Advance(); // skip closing "
        Token t{TokenType::StringLiteral, value, {filename_, startLine, startCol}};
        result_.tokens.push_back(t);
    }

    void LexNumber() {
        int startLine = line_, startCol = col_;
        std::string value;
        while (!AtEnd() && (std::isdigit(Peek()) || Peek() == '.')) {
            value += Advance();
        }
        Token t{TokenType::NumberLiteral, value, {filename_, startLine, startCol}};
        result_.tokens.push_back(t);
    }

    void LexIdentifier() {
        int startLine = line_, startCol = col_;
        std::string value;
        while (!AtEnd() && (std::isalnum(Peek()) || Peek() == '_')) {
            value += Advance();
        }
        TokenType type = TokenType::Identifier;
        auto it = kKeywords.find(value);
        if (it != kKeywords.end()) {
            type = it->second;
        }
        Token t{type, value, {filename_, startLine, startCol}};
        result_.tokens.push_back(t);
    }

    // After a > or } at the end of an expression, try to capture text content
    // until we hit < or { (start of next tag or expression)
    void MaybeLexTextContent() {
        if (inTag_ || braceDepth_ > 0) return;

        std::string text;
        int startLine = line_, startCol = col_;

        while (!AtEnd()) {
            char c = Peek();
            if (c == '<' || c == '{') break;
            text += Advance();
        }

        // Trim whitespace-only text
        std::string trimmed = text;
        size_t start = trimmed.find_first_not_of(" \t\n\r");
        size_t end = trimmed.find_last_not_of(" \t\n\r");
        if (start == std::string::npos) return; // all whitespace, skip

        // Trim leading/trailing whitespace but preserve inner spaces
        trimmed = trimmed.substr(start, end - start + 1);
        if (!trimmed.empty()) {
            Token t{TokenType::TextContent, trimmed, {filename_, startLine, startCol}};
            result_.tokens.push_back(t);
        }
    }

    void Emit(TokenType type, const std::string& value) {
        Token t{type, value, {filename_, line_, col_}};
        result_.tokens.push_back(t);
    }

    void Error(const std::string& msg) {
        result_.errors.push_back(filename_ + ":" + std::to_string(line_) + ":" + std::to_string(col_) + ": " + msg);
    }

    const std::string& src_;
    std::string filename_;
    size_t pos_ = 0;
    int line_ = 1;
    int col_ = 1;
    bool inTag_ = false;
    int braceDepth_ = 0;
    LexResult result_;
};

} // anonymous namespace

LexResult Lex(const std::string& source, const std::string& filename) {
    LexerState state(source, filename);
    return state.Run();
}

} // namespace NightUI

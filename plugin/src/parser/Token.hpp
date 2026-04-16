#pragma once
#include <string>
#include <string_view>
#include <vector>

namespace NightUI {

enum class TokenType {
    // Keywords
    Page,           // "page"
    Component,      // "component"
    Import,         // "import"
    From,           // "from"
    Use,            // "use"
    Atlas,          // "atlas"
    Font,           // "font"
    Styles,         // "styles"
    If,             // "If" (element, uppercase)
    Else,           // "Else" (element, uppercase)

    // Literals
    Identifier,     // variable names, tag names
    StringLiteral,  // "quoted string"
    NumberLiteral,  // 42, 3.14
    TextContent,    // bare text between tags

    // Symbols
    LAngle,         // <
    RAngle,         // >
    LAngleSlash,    // </
    SlashRAngle,    // />
    LBrace,         // {
    RBrace,         // }
    LParen,         // (
    RParen,         // )
    Equals,         // =
    Comma,          // ,
    Dot,            // .
    Colon,          // :
    Semicolon,      // ;
    Plus,           // +
    Minus,          // -
    Star,           // *
    Slash,          // /
    Bang,           // !
    Question,       // ?
    Arrow,          // =>

    // Special
    Comment,        // // line comment
    Eof,
    Error,          // lexer error with message
};

struct SourceLocation {
    std::string file;
    int line = 1;
    int column = 1;
};

struct Token {
    TokenType type;
    std::string value;
    SourceLocation loc;
};

} // namespace NightUI

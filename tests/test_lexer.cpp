#include <catch2/catch_test_macros.hpp>
#include "parser/Lexer.hpp"

using namespace NightUI;

TEST_CASE("Lexer: empty input produces EOF", "[lexer]") {
    auto result = Lex("");
    REQUIRE(result.errors.empty());
    REQUIRE(result.tokens.size() == 1);
    REQUIRE(result.tokens[0].type == TokenType::Eof);
}

TEST_CASE("Lexer: simple tag", "[lexer]") {
    auto result = Lex("<VStack>");
    REQUIRE(result.errors.empty());
    // < VStack >
    REQUIRE(result.tokens.size() == 4); // LAngle, Identifier, RAngle, Eof
    REQUIRE(result.tokens[0].type == TokenType::LAngle);
    REQUIRE(result.tokens[1].type == TokenType::Identifier);
    REQUIRE(result.tokens[1].value == "VStack");
    REQUIRE(result.tokens[2].type == TokenType::RAngle);
}

TEST_CASE("Lexer: self-closing tag with attribute", "[lexer]") {
    auto result = Lex(R"(<Button id="test" />)");
    REQUIRE(result.errors.empty());
    // < Button id = "test" />
    REQUIRE(result.tokens[0].type == TokenType::LAngle);
    REQUIRE(result.tokens[1].type == TokenType::Identifier);
    REQUIRE(result.tokens[1].value == "Button");
    REQUIRE(result.tokens[2].type == TokenType::Identifier);
    REQUIRE(result.tokens[2].value == "id");
    REQUIRE(result.tokens[3].type == TokenType::Equals);
    REQUIRE(result.tokens[4].type == TokenType::StringLiteral);
    REQUIRE(result.tokens[4].value == "test");
    REQUIRE(result.tokens[5].type == TokenType::SlashRAngle);
}

TEST_CASE("Lexer: expression in braces", "[lexer]") {
    auto result = Lex("{ruleCount + 1}");
    REQUIRE(result.errors.empty());
    REQUIRE(result.tokens[0].type == TokenType::LBrace);
    REQUIRE(result.tokens[1].type == TokenType::Identifier);
    REQUIRE(result.tokens[1].value == "ruleCount");
    REQUIRE(result.tokens[2].type == TokenType::Plus);
    REQUIRE(result.tokens[3].type == TokenType::NumberLiteral);
    REQUIRE(result.tokens[3].value == "1");
    REQUIRE(result.tokens[4].type == TokenType::RBrace);
}

TEST_CASE("Lexer: page keyword", "[lexer]") {
    auto result = Lex(R"(page MyPage("Title") {)");
    REQUIRE(result.errors.empty());
    REQUIRE(result.tokens[0].type == TokenType::Page);
    REQUIRE(result.tokens[1].type == TokenType::Identifier);
    REQUIRE(result.tokens[1].value == "MyPage");
    REQUIRE(result.tokens[2].type == TokenType::LParen);
    REQUIRE(result.tokens[3].type == TokenType::StringLiteral);
    REQUIRE(result.tokens[3].value == "Title");
    REQUIRE(result.tokens[4].type == TokenType::RParen);
    REQUIRE(result.tokens[5].type == TokenType::LBrace);
}

TEST_CASE("Lexer: closing tag", "[lexer]") {
    auto result = Lex("</VStack>");
    REQUIRE(result.errors.empty());
    REQUIRE(result.tokens[0].type == TokenType::LAngleSlash);
    REQUIRE(result.tokens[1].type == TokenType::Identifier);
    REQUIRE(result.tokens[1].value == "VStack");
    REQUIRE(result.tokens[2].type == TokenType::RAngle);
}

TEST_CASE("Lexer: text content between tags", "[lexer]") {
    auto result = Lex("<Text>Hello World</Text>");
    REQUIRE(result.errors.empty());
    // < Text > "Hello World" </ Text >
    REQUIRE(result.tokens[0].type == TokenType::LAngle);
    REQUIRE(result.tokens[1].type == TokenType::Identifier);
    REQUIRE(result.tokens[2].type == TokenType::RAngle);
    REQUIRE(result.tokens[3].type == TokenType::TextContent);
    REQUIRE(result.tokens[3].value == "Hello World");
    REQUIRE(result.tokens[4].type == TokenType::LAngleSlash);
}

TEST_CASE("Lexer: number attribute", "[lexer]") {
    auto result = Lex("<VStack padding={20} gap={8.5}>");
    REQUIRE(result.errors.empty());
    // Find the number tokens
    bool found20 = false, found8_5 = false;
    for (auto& t : result.tokens) {
        if (t.type == TokenType::NumberLiteral && t.value == "20") found20 = true;
        if (t.type == TokenType::NumberLiteral && t.value == "8.5") found8_5 = true;
    }
    REQUIRE(found20);
    REQUIRE(found8_5);
}

TEST_CASE("Lexer: comment skipping", "[lexer]") {
    auto result = Lex("// this is a comment\n<Text>");
    REQUIRE(result.errors.empty());
    // Comment should be skipped, first real token is <
    REQUIRE(result.tokens[0].type == TokenType::LAngle);
}

TEST_CASE("Lexer: arrow operator", "[lexer]") {
    auto result = Lex("=>");
    REQUIRE(result.errors.empty());
    REQUIRE(result.tokens[0].type == TokenType::Arrow);
}

TEST_CASE("Lexer: source location tracking", "[lexer]") {
    auto result = Lex("page\n  <Text>", "test.inkx");
    REQUIRE(result.errors.empty());
    REQUIRE(result.tokens[0].loc.file == "test.inkx");
    REQUIRE(result.tokens[0].loc.line == 1);
    // <Text> is on line 2
    REQUIRE(result.tokens[1].loc.line == 2);
}

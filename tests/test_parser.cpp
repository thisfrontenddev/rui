#include <catch2/catch_test_macros.hpp>
#include "parser/Lexer.hpp"
#include "parser/Parser.hpp"

using namespace NightUI;

static ParseResult ParseSource(const std::string& source) {
    auto lexResult = Lex(source);
    REQUIRE(lexResult.errors.empty());
    return Parse(lexResult.tokens);
}

TEST_CASE("Parser: minimal page", "[parser]") {
    auto result = ParseSource(R"(
        page TestPage("Test Title") {
            <VStack />
        }
    )");
    REQUIRE(result.errors.empty());
    REQUIRE(result.page != nullptr);
    REQUIRE(result.page->name == "TestPage");
    REQUIRE(result.page->title == "Test Title");
    REQUIRE(result.page->root != nullptr);
    REQUIRE(result.page->root->tag == "VStack");
    REQUIRE(result.page->root->selfClosing == true);
}

TEST_CASE("Parser: element with children", "[parser]") {
    auto result = ParseSource(R"(
        page Test("T") {
            <VStack>
                <Text>Hello</Text>
                <Button id="ok">OK</Button>
            </VStack>
        }
    )");
    REQUIRE(result.errors.empty());
    auto& root = result.page->root;
    REQUIRE(root->tag == "VStack");
    REQUIRE(root->children.size() == 2);

    // First child is Text with TextNode child "Hello"
    auto* text = std::get_if<std::unique_ptr<ElementNode>>(&root->children[0]);
    REQUIRE(text != nullptr);
    REQUIRE((*text)->tag == "Text");
    REQUIRE((*text)->children.size() == 1);
    auto* textContent = std::get_if<std::unique_ptr<TextNode>>(&(*text)->children[0]);
    REQUIRE(textContent != nullptr);
    REQUIRE((*textContent)->text == "Hello");

    // Second child is Button
    auto* btn = std::get_if<std::unique_ptr<ElementNode>>(&root->children[1]);
    REQUIRE(btn != nullptr);
    REQUIRE((*btn)->tag == "Button");
    REQUIRE((*btn)->FindAttr("id") != nullptr);
    REQUIRE((*btn)->FindAttr("id")->value.value == "ok");
}

TEST_CASE("Parser: string attribute", "[parser]") {
    auto result = ParseSource(R"(
        page T("T") {
            <Button id="my-btn" style="primary" />
        }
    )");
    REQUIRE(result.errors.empty());
    auto& root = result.page->root;
    REQUIRE(root->FindAttr("id")->value.kind == AttrValue::String);
    REQUIRE(root->FindAttr("id")->value.value == "my-btn");
    REQUIRE(root->FindAttr("style")->value.value == "primary");
}

TEST_CASE("Parser: expression attribute", "[parser]") {
    auto result = ParseSource(R"(
        page T("T") {
            <VStack padding={20} visible={isActive} />
        }
    )");
    REQUIRE(result.errors.empty());
    auto& root = result.page->root;
    REQUIRE(root->FindAttr("padding")->value.kind == AttrValue::Expression);
    REQUIRE(root->FindAttr("padding")->value.value == "20");
    REQUIRE(root->FindAttr("visible")->value.kind == AttrValue::Expression);
    REQUIRE(root->FindAttr("visible")->value.value == "isActive");
}

TEST_CASE("Parser: expression child (binding)", "[parser]") {
    auto result = ParseSource(R"(
        page T("T") {
            <Text>{ruleCount} rules</Text>
        }
    )");
    REQUIRE(result.errors.empty());
    auto& root = result.page->root;
    // Children: ExpressionNode("ruleCount"), TextNode(" rules")
    REQUIRE(root->children.size() == 2);
    auto* expr = std::get_if<std::unique_ptr<ExpressionNode>>(&root->children[0]);
    REQUIRE(expr != nullptr);
    REQUIRE((*expr)->expression == "ruleCount");
}

TEST_CASE("Parser: nested elements", "[parser]") {
    auto result = ParseSource(R"(
        page T("T") {
            <VStack>
                <HStack>
                    <Text>A</Text>
                    <Text>B</Text>
                </HStack>
            </VStack>
        }
    )");
    REQUIRE(result.errors.empty());
    auto& root = result.page->root;
    REQUIRE(root->tag == "VStack");
    REQUIRE(root->children.size() == 1);
    auto* hstack = std::get_if<std::unique_ptr<ElementNode>>(&root->children[0]);
    REQUIRE((*hstack)->tag == "HStack");
    REQUIRE((*hstack)->children.size() == 2);
}

TEST_CASE("Parser: error on mismatched tags", "[parser]") {
    auto result = ParseSource(R"(
        page T("T") {
            <VStack>
            </HStack>
        }
    )");
    REQUIRE(!result.errors.empty());
}

TEST_CASE("Parser: self-closing with no attributes", "[parser]") {
    auto result = ParseSource(R"(
        page T("T") {
            <ScrollArea />
        }
    )");
    REQUIRE(result.errors.empty());
    REQUIRE(result.page->root->tag == "ScrollArea");
    REQUIRE(result.page->root->selfClosing == true);
    REQUIRE(result.page->root->children.empty());
}

TEST_CASE("Parser: navigate attribute", "[parser]") {
    auto result = ParseSource(R"(
        page T("T") {
            <Button navigate="..">Back</Button>
        }
    )");
    REQUIRE(result.errors.empty());
    REQUIRE(result.page->root->FindAttr("navigate")->value.value == "..");
}

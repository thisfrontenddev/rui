#pragma once
#include <string>
#include <vector>
#include <memory>
#include <variant>
#include "Token.hpp"

namespace NightUI {

// Forward declarations
struct ElementNode;
struct TextNode;
struct ExpressionNode;

// A child of an element can be another element, text, or an expression
using ChildNode = std::variant<
    std::unique_ptr<ElementNode>,
    std::unique_ptr<TextNode>,
    std::unique_ptr<ExpressionNode>
>;

// Attribute value: string literal, number, expression, or boolean
struct AttrValue {
    enum Kind { String, Number, Expression, Bool } kind;
    std::string value; // raw string representation
};

struct Attribute {
    std::string name;       // e.g. "padding", "id", "style", "bind:text"
    AttrValue value;
    SourceLocation loc;
};

struct TextNode {
    std::string text;
    SourceLocation loc;
};

struct ExpressionNode {
    std::string expression; // raw expression text, e.g. "ruleCount + 1"
    SourceLocation loc;
};

struct ElementNode {
    std::string tag;                        // "VStack", "Text", "Button", etc.
    std::vector<Attribute> attributes;
    std::vector<ChildNode> children;
    bool selfClosing = false;
    SourceLocation loc;

    // Helper to find attribute by name, returns nullptr if not found
    const Attribute* FindAttr(const std::string& name) const {
        for (auto& attr : attributes) {
            if (attr.name == name) return &attr;
        }
        return nullptr;
    }
};

struct PageNode {
    std::string name;                       // "RulesEditor"
    std::string title;                      // "Outfit Rules"
    std::unique_ptr<ElementNode> root;      // single root element
    SourceLocation loc;
};

struct ParseResult {
    std::unique_ptr<PageNode> page;
    std::vector<std::string> errors;        // "file:line:col: message"
};

} // namespace NightUI

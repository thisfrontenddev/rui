#include "Parser.hpp"
#include <stdexcept>

namespace NightUI {

namespace {

class ParserState {
public:
    ParserState(const std::vector<Token>& tokens)
        : tokens_(tokens) {}

    ParseResult Run() {
        ParseResult result;
        try {
            result.page = ParsePage();
        } catch (const std::exception& e) {
            result.errors.push_back(e.what());
        }
        result.errors.insert(result.errors.end(), errors_.begin(), errors_.end());
        return result;
    }

private:
    const Token& Current() const {
        return tokens_[pos_];
    }

    const Token& Advance() {
        const Token& t = tokens_[pos_];
        if (pos_ < tokens_.size() - 1) pos_++;
        return t;
    }

    bool Check(TokenType type) const {
        return Current().type == type;
    }

    bool Match(TokenType type) {
        if (Check(type)) { Advance(); return true; }
        return false;
    }

    const Token& Expect(TokenType type) {
        if (Check(type)) return Advance();
        Error("Expected " + TokenName(type) + " but got '" + Current().value + "'");
        return Current();
    }

    void Error(const std::string& msg) {
        auto& loc = Current().loc;
        std::string err = loc.file + ":" + std::to_string(loc.line) + ":" + std::to_string(loc.column) + ": " + msg;
        errors_.push_back(err);
        throw std::runtime_error(err);
    }

    std::string TokenName(TokenType type) {
        switch (type) {
            case TokenType::Page: return "page";
            case TokenType::Identifier: return "identifier";
            case TokenType::LParen: return "(";
            case TokenType::RParen: return ")";
            case TokenType::LBrace: return "{";
            case TokenType::RBrace: return "}";
            case TokenType::LAngle: return "<";
            case TokenType::RAngle: return ">";
            case TokenType::LAngleSlash: return "</";
            case TokenType::SlashRAngle: return "/>";
            case TokenType::Equals: return "=";
            case TokenType::StringLiteral: return "string";
            default: return "token";
        }
    }

    // page MyPage("Title") { <Root ... /> }
    std::unique_ptr<PageNode> ParsePage() {
        auto page = std::make_unique<PageNode>();
        page->loc = Current().loc;

        Expect(TokenType::Page);
        page->name = Expect(TokenType::Identifier).value;
        Expect(TokenType::LParen);
        page->title = Expect(TokenType::StringLiteral).value;
        Expect(TokenType::RParen);
        Expect(TokenType::LBrace);

        page->root = ParseElement();

        Expect(TokenType::RBrace);
        return page;
    }

    // <Tag attr="val" ... > children </Tag>  OR  <Tag ... />
    std::unique_ptr<ElementNode> ParseElement() {
        auto elem = std::make_unique<ElementNode>();
        elem->loc = Current().loc;

        Expect(TokenType::LAngle);
        elem->tag = Expect(TokenType::Identifier).value;

        // Parse attributes
        while (!Check(TokenType::RAngle) && !Check(TokenType::SlashRAngle) && !Check(TokenType::Eof)) {
            elem->attributes.push_back(ParseAttribute());
        }

        // Self-closing
        if (Match(TokenType::SlashRAngle)) {
            elem->selfClosing = true;
            return elem;
        }

        Expect(TokenType::RAngle);

        // Parse children until closing tag
        while (!Check(TokenType::LAngleSlash) && !Check(TokenType::Eof)) {
            if (Check(TokenType::LAngle)) {
                elem->children.push_back(ParseElement());
            } else if (Check(TokenType::LBrace)) {
                elem->children.push_back(ParseExpressionChild());
            } else if (Check(TokenType::TextContent)) {
                auto text = std::make_unique<TextNode>();
                text->loc = Current().loc;
                text->text = Current().value;
                Advance();
                elem->children.push_back(std::move(text));
            } else {
                Error("Unexpected token in element body: '" + Current().value + "'");
            }
        }

        // Closing tag
        Expect(TokenType::LAngleSlash);
        auto closingTag = Expect(TokenType::Identifier).value;
        if (closingTag != elem->tag) {
            Error("Mismatched closing tag: expected </" + elem->tag + "> but got </" + closingTag + ">");
        }
        Expect(TokenType::RAngle);

        return elem;
    }

    // name="value" OR name={expression}
    Attribute ParseAttribute() {
        Attribute attr;
        attr.loc = Current().loc;
        attr.name = Expect(TokenType::Identifier).value;

        // Allow colon in attribute names for bind:text, on:click
        while (Match(TokenType::Colon)) {
            attr.name += ":";
            attr.name += Expect(TokenType::Identifier).value;
        }
        // Allow dash in attribute names for hold-X
        while (Match(TokenType::Minus)) {
            attr.name += "-";
            attr.name += Expect(TokenType::Identifier).value;
        }

        if (!Match(TokenType::Equals)) {
            // Boolean attribute: <Button disabled />
            attr.value = {AttrValue::Bool, "true"};
            return attr;
        }

        if (Check(TokenType::StringLiteral)) {
            attr.value = {AttrValue::String, Advance().value};
        } else if (Match(TokenType::LBrace)) {
            // Expression attribute: padding={20}, visible={isActive}
            std::string expr;
            int depth = 1;
            while (depth > 0 && !Check(TokenType::Eof)) {
                if (Check(TokenType::LBrace)) depth++;
                if (Check(TokenType::RBrace)) {
                    depth--;
                    if (depth == 0) break;
                }
                if (!expr.empty() && Current().value != "." && Current().value != "(" && Current().value != ")") {
                    // Add space between tokens, but not around dots or parens
                    if (expr.back() != '.' && expr.back() != '(' ) {
                        expr += " ";
                    }
                }
                expr += Current().value;
                Advance();
            }
            Expect(TokenType::RBrace);

            // Determine if it's a pure number
            AttrValue::Kind kind = AttrValue::Expression;
            attr.value = {kind, expr};
        } else {
            Error("Expected string or {expression} after =");
            attr.value = {AttrValue::String, ""};
        }

        return attr;
    }

    // {expression} as a child node
    std::unique_ptr<ExpressionNode> ParseExpressionChild() {
        auto expr = std::make_unique<ExpressionNode>();
        expr->loc = Current().loc;

        Expect(TokenType::LBrace);
        std::string content;
        int depth = 1;
        while (depth > 0 && !Check(TokenType::Eof)) {
            if (Check(TokenType::LBrace)) depth++;
            if (Check(TokenType::RBrace)) {
                depth--;
                if (depth == 0) break;
            }
            if (!content.empty()) content += " ";
            content += Current().value;
            Advance();
        }
        Expect(TokenType::RBrace);
        expr->expression = content;
        return expr;
    }

    const std::vector<Token>& tokens_;
    size_t pos_ = 0;
    std::vector<std::string> errors_;
};

} // anonymous namespace

ParseResult Parse(const std::vector<Token>& tokens) {
    ParserState state(tokens);
    return state.Run();
}

} // namespace NightUI

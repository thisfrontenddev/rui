#pragma once
#include "Token.hpp"
#include <string>
#include <vector>

namespace NightUI {

struct LexResult {
    std::vector<Token> tokens;
    std::vector<std::string> errors;   // "file:line:col: message"
};

LexResult Lex(const std::string& source, const std::string& filename = "<input>");

} // namespace NightUI

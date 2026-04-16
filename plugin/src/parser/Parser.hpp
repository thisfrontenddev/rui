#pragma once
#include "ASTNode.hpp"
#include "Token.hpp"
#include <vector>

namespace NightUI {

ParseResult Parse(const std::vector<Token>& tokens);

} // namespace NightUI

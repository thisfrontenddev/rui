#pragma once
#include "ASTNode.hpp"
#include "Token.hpp"
#include <vector>

namespace Rui {

ParseResult Parse(const std::vector<Token>& tokens);

} // namespace Rui

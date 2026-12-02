#pragma once

#include "lexer.hpp"

#include <string>
#include <vector>

namespace Lawnch::Modules::Calculator {

double evaluate_tokens(const std::vector<Token> &tokens);
std::string evaluate_expression(const std::string &expr);

} // namespace Lawnch::Modules::Calculator

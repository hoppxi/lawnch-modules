#pragma once

#include <string>
#include <vector>

namespace Lawnch::Modules::Calculator {

enum class TokenType {
  Number,
  Operator,
  UnaryMinus,
  PostfixFactorial,
  Function,
  LeftParen,
  RightParen,
  Comma
};

struct Token {
  TokenType type;
  std::string text;
};

std::vector<Token> tokenize(const std::string &expr);

} // namespace Lawnch::Modules::Calculator

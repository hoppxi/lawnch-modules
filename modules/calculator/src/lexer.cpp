#include "lexer.hpp"

#include <cctype>
#include <numbers>
#include <sstream>
#include <stdexcept>

namespace Lawnch::Modules::Calculator {

namespace {

std::string format_constant(double v) {
  std::ostringstream ss;
  ss.precision(16);
  ss << v;
  return ss.str();
}

bool expects_unary(const std::vector<Token> &tokens) {
  if (tokens.empty())
    return true;
  TokenType prev = tokens.back().type;
  return prev == TokenType::Operator || prev == TokenType::UnaryMinus ||
         prev == TokenType::LeftParen || prev == TokenType::Comma;
}

} // namespace

std::vector<Token> tokenize(const std::string &expr) {
  std::vector<Token> tokens;

  for (size_t i = 0; i < expr.size();) {
    unsigned char ch = static_cast<unsigned char>(expr[i]);
    if (std::isspace(ch)) {
      ++i;
      continue;
    }

    if (std::isdigit(ch) || ch == '.') {
      size_t j = i;
      bool saw_dot = false;
      while (j < expr.size() &&
             (std::isdigit(static_cast<unsigned char>(expr[j])) ||
              expr[j] == '.')) {
        if (expr[j] == '.') {
          if (saw_dot)
            throw std::runtime_error("Malformed number literal");
          saw_dot = true;
        }
        ++j;
      }
      std::string num = expr.substr(i, j - i);
      if (num == ".")
        throw std::runtime_error("Malformed number literal");
      tokens.push_back({TokenType::Number, std::move(num)});
      i = j;
      continue;
    }

    if (std::isalpha(ch)) {
      size_t j = i;
      while (j < expr.size() &&
             std::isalnum(static_cast<unsigned char>(expr[j]))) {
        ++j;
      }
      std::string ident = expr.substr(i, j - i);
      if (ident == "e") {
        tokens.push_back({TokenType::Number, format_constant(std::numbers::e)});
      } else if (ident == "pi") {
        tokens.push_back(
            {TokenType::Number, format_constant(std::numbers::pi)});
      } else {
        tokens.push_back({TokenType::Function, std::move(ident)});
      }
      i = j;
      continue;
    }

    if (ch == '(') {
      tokens.push_back({TokenType::LeftParen, "("});
      ++i;
    } else if (ch == ')') {
      tokens.push_back({TokenType::RightParen, ")"});
      ++i;
    } else if (ch == ',') {
      tokens.push_back({TokenType::Comma, ","});
      ++i;
    } else if (ch == '!') {
      tokens.push_back({TokenType::PostfixFactorial, "!"});
      ++i;
    } else if (ch == '-' && expects_unary(tokens)) {
      tokens.push_back({TokenType::UnaryMinus, "~"});
      ++i;
    } else if (ch == '+' && expects_unary(tokens)) {
      ++i; // unary + is a no-op
    } else if (ch == '+' || ch == '-' || ch == '*' || ch == '/' || ch == '^' ||
               ch == '%') {
      tokens.push_back({TokenType::Operator, std::string(1, expr[i])});
      ++i;
    } else {
      throw std::runtime_error(std::string("Unexpected character: ") + expr[i]);
    }
  }

  return tokens;
}

} // namespace Lawnch::Modules::Calculator

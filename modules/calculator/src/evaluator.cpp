#include "evaluator.hpp"

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <sstream>
#include <stack>
#include <stdexcept>

namespace Lawnch::Modules::Calculator {

namespace {

struct FuncDef {
  int arity;
  std::function<double(const std::vector<double> &)> fn;
};

double safe_factorial(double x) {
  if (x < 0.0 || x > 170.0)
    throw std::runtime_error("Factorial out of domain [0, 170]");
  return std::tgamma(x + 1.0);
}

const std::map<std::string, FuncDef> &builtin_functions() {
  static const std::map<std::string, FuncDef> funcs = {
      {"sqrt", {1, [](const auto &a) { return std::sqrt(a[0]); }}},
      {"cbrt", {1, [](const auto &a) { return std::cbrt(a[0]); }}},
      {"sin", {1, [](const auto &a) { return std::sin(a[0]); }}},
      {"cos", {1, [](const auto &a) { return std::cos(a[0]); }}},
      {"tan", {1, [](const auto &a) { return std::tan(a[0]); }}},
      {"sinh", {1, [](const auto &a) { return std::sinh(a[0]); }}},
      {"cosh", {1, [](const auto &a) { return std::cosh(a[0]); }}},
      {"tanh", {1, [](const auto &a) { return std::tanh(a[0]); }}},
      {"log", {1, [](const auto &a) { return std::log10(a[0]); }}},
      {"ln", {1, [](const auto &a) { return std::log(a[0]); }}},
      {"abs", {1, [](const auto &a) { return std::abs(a[0]); }}},
      {"ceil", {1, [](const auto &a) { return std::ceil(a[0]); }}},
      {"floor", {1, [](const auto &a) { return std::floor(a[0]); }}},
      {"round", {1, [](const auto &a) { return std::round(a[0]); }}},
      {"factorial", {1, [](const auto &a) { return safe_factorial(a[0]); }}},
      {"min", {2, [](const auto &a) { return std::min(a[0], a[1]); }}},
      {"max", {2, [](const auto &a) { return std::max(a[0], a[1]); }}},
      {"pow", {2, [](const auto &a) { return std::pow(a[0], a[1]); }}},
  };
  return funcs;
}

int op_precedence(const Token &t) {
  if (t.type == TokenType::UnaryMinus)
    return 4;
  if (t.text == "^")
    return 3;
  if (t.text == "*" || t.text == "/" || t.text == "%")
    return 2;
  if (t.text == "+" || t.text == "-")
    return 1;
  return 0;
}

bool is_right_associative(const Token &t) {
  return t.type == TokenType::UnaryMinus || t.text == "^";
}

void apply_op_stack(std::stack<double> &values, const Token &op) {
  if (op.type == TokenType::UnaryMinus) {
    if (values.empty())
      throw std::runtime_error("Syntax error");
    double x = values.top();
    values.pop();
    values.push(-x);
    return;
  }

  if (op.type == TokenType::PostfixFactorial) {
    if (values.empty())
      throw std::runtime_error("Syntax error");
    double x = values.top();
    values.pop();
    values.push(safe_factorial(x));
    return;
  }

  if (op.type == TokenType::Function) {
    const auto &funcs = builtin_functions();
    auto it = funcs.find(op.text);
    if (it == funcs.end())
      throw std::runtime_error("Unknown function: " + op.text);

    int arity = it->second.arity;
    if (static_cast<int>(values.size()) < arity)
      throw std::runtime_error("Not enough arguments for " + op.text);

    std::vector<double> args(static_cast<size_t>(arity));
    for (int i = arity - 1; i >= 0; --i) {
      args[static_cast<size_t>(i)] = values.top();
      values.pop();
    }
    values.push(it->second.fn(args));
    return;
  }

  if (values.size() < 2)
    throw std::runtime_error("Syntax error");
  double rhs = values.top();
  values.pop();
  double lhs = values.top();
  values.pop();

  if (op.text == "+")
    values.push(lhs + rhs);
  else if (op.text == "-")
    values.push(lhs - rhs);
  else if (op.text == "*")
    values.push(lhs * rhs);
  else if (op.text == "/") {
    if (rhs == 0.0)
      throw std::runtime_error("Division by zero");
    values.push(lhs / rhs);
  } else if (op.text == "%") {
    if (rhs == 0.0)
      throw std::runtime_error("Modulo by zero");
    values.push(std::fmod(lhs, rhs));
  } else if (op.text == "^") {
    values.push(std::pow(lhs, rhs));
  } else {
    throw std::runtime_error("Unknown operator: " + op.text);
  }
}

} // namespace

double evaluate_tokens(const std::vector<Token> &tokens) {
  std::stack<double> values;
  std::stack<Token> ops;

  for (const auto &tok : tokens) {
    switch (tok.type) {
    case TokenType::Number:
      values.push(std::stod(tok.text));
      break;

    case TokenType::Function:
    case TokenType::LeftParen:
      ops.push(tok);
      break;

    case TokenType::Comma:
      while (!ops.empty() && ops.top().type != TokenType::LeftParen) {
        apply_op_stack(values, ops.top());
        ops.pop();
      }
      if (ops.empty())
        throw std::runtime_error("Misplaced comma");
      break;

    case TokenType::RightParen:
      while (!ops.empty() && ops.top().type != TokenType::LeftParen) {
        apply_op_stack(values, ops.top());
        ops.pop();
      }
      if (ops.empty())
        throw std::runtime_error("Mismatched parentheses");
      ops.pop();
      if (!ops.empty() && ops.top().type == TokenType::Function) {
        apply_op_stack(values, ops.top());
        ops.pop();
      }
      break;

    case TokenType::PostfixFactorial:
      apply_op_stack(values, tok);
      break;

    case TokenType::Operator:
    case TokenType::UnaryMinus:
      while (!ops.empty() && ops.top().type != TokenType::LeftParen &&
             (op_precedence(ops.top()) > op_precedence(tok) ||
              (op_precedence(ops.top()) == op_precedence(tok) &&
               !is_right_associative(tok)))) {
        apply_op_stack(values, ops.top());
        ops.pop();
      }
      ops.push(tok);
      break;
    }
  }

  while (!ops.empty()) {
    if (ops.top().type == TokenType::LeftParen)
      throw std::runtime_error("Mismatched parentheses");
    apply_op_stack(values, ops.top());
    ops.pop();
  }

  if (values.size() != 1)
    throw std::runtime_error("Syntax error");

  double res = values.top();
  if (std::isnan(res) || std::isinf(res))
    throw std::runtime_error("Math domain error");
  return res;
}

std::string evaluate_expression(const std::string &expr) {
  auto tokens = tokenize(expr);
  if (tokens.empty())
    return "";
  double val = evaluate_tokens(tokens);
  if (val == 0.0)
    val = 0.0; // avoid "-0"
  std::ostringstream ss;
  ss.precision(10);
  ss << val;
  return ss.str();
}

} // namespace Lawnch::Modules::Calculator

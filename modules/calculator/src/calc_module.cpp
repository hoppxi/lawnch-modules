#include "evaluator.hpp"
#include "host_util.hpp"

#include <lawnch/lawnch_module_api.hpp>

#include <string>
#include <vector>

namespace Lawnch::Modules::Calculator {

class CalculatorModule : public Lawnch::Mod::Module {
public:
  bool init(const LawnchHostApi *host) override {
    Module::init(host);
    Common::log_msg(host_, "CalculatorModule", LAWNCH_MOD_LOG_INFO,
                    "Initialized");
    return true;
  }

  std::vector<Lawnch::Mod::Result> query(const std::string &term) override {
    std::string trimmed = Common::trim_ascii(term);
    if (trimmed.empty()) {
      Lawnch::Mod::Result hint;
      hint.item_id = "calc:hint";
      hint.name = "Calculator";
      hint.comment = "Supports +, -, *, /, ^, %, !, sqrt, sin, cos, pow, pi, e";
      hint.icon = "accessories-calculator";
      hint.category = "calculator";
      hint.track_history = false;
      return {std::move(hint)};
    }

    try {
      std::string out = evaluate_expression(trimmed);
      Lawnch::Mod::Result r;
      r.item_id = "calc:result";
      r.name = out;
      r.comment = trimmed + " = " + out + " (copy to clipboard)";
      r.icon = "accessories-calculator";
      r.category = "calculator";
      r.score = 100;
      r.track_history = false;
      r.action = Lawnch::Mod::Action::exec({"wl-copy", out});
      return {std::move(r)};
    } catch (const std::exception &e) {
      Common::log_msg(host_, "CalculatorModule", LAWNCH_MOD_LOG_DEBUG,
                      "Evaluation failed for '" + trimmed + "': " + e.what());
      Lawnch::Mod::Result err;
      err.item_id = "calc:error";
      err.name = std::string("Error: ") + e.what();
      err.comment = trimmed;
      err.icon = "dialog-error";
      err.category = "error";
      err.track_history = false;
      return {std::move(err)};
    }
  }
};

} // namespace Lawnch::Modules::Calculator

LAWNCH_MODULE_DEFINE(Lawnch::Modules::Calculator::CalculatorModule,
                     .flags = LAWNCH_MOD_FLAG_DISABLE_HISTORY |
                              LAWNCH_MOD_FLAG_DISABLE_SORT,
                     .id = "calculator", .name = "Calculator",
                     .version = "0.1.0", .author = "hoppxi",
                     .description = "Evaluate mathematical expressions cleanly",
                     .url = "https://github.com/hoppxi/lawnch-modules")

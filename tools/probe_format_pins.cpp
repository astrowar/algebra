// probe_format_pins.cpp — CARACTERIZAÇÃO do cluster S1 (core/format.cpp) ANTES da mudança.
// Pina byte-a-byte toda saída observável do módulo de formatação para que qualquer dedup
// interno reproduza EXATAMENTE isto. Comparativo: rodar antes/depois; diff deve ser vazio.
#include "symmath/core/expression.hpp"
#include "symmath/core/format.hpp"
#include "symmath/core/assumptions.hpp"
#include "symmath/calculus/differentiate.hpp"

#include <cstdio>
#include <string>
#include <vector>

using namespace symmath;

namespace {
void pin(const char* tag, const std::string& s) {
  std::printf("%-28s | %s\n", tag, s.c_str());
}
void pin_sz(const char* tag, std::size_t n) { std::printf("%-28s | %zu\n", tag, n); }
}  // namespace

int main() {
  const Expression x = symbol("x");
  const Expression y = symbol("y");

  // --- dump/format por NodeType -------------------------------
  pin("null", format(Expression()));
  pin("symbol", format(x));
  pin("constant_pi", format(constant("pi")));
  pin("number_int", format(number(-42)));
  pin("number_rat", format((number(3)) / (number(4))));
  pin("add", format(add({x, y})));
  pin("mul", format(mul({x, number(2)})));
  pin("pow", format(pow(x, number(3))));
  pin("div_sugar", format((number(1)) / (add({x, number(1)}))));
  pin("pow_neg", format(pow(x, number(-2))));
  pin("sin", format(sin(x)));
  pin("atan2_custom_shape", format(make_fn(FnKind::Tan, std::vector<Expression>{x, y})));
  pin("numeric_payload", format(approximate(Numeric{1.5})));
  pin("complex_re_im", format(complex_number(number(3), number(4))));
  pin("complex_neg_im", format(complex_number(number(3), (number(-3)) / (number(4)))));
  pin("complex_pure_im", format(complex_number(number(0), x)));
  pin("extended", format(positive_infinity()));
  pin("list", format(list({x, y})));
  pin("holdish_inactive", format(inactive(add({x, x}))));
  pin("derivative", format(differentiate(sin(x), x)));
  pin("join_default", join({x, y, number(1)}, " ; "));
    pin("nested_deep", format(add({mul({pow(x, number(2)), sin(y)}), number(1) / add({x, number(1)})})));

  // --- Assumptions ---------------------------------------------
  const Assumptions asm_single{Assumption{PredicateKind::Positive, x}};
  pin("assump_positive", format(asm_single));
  const Assumptions asm_rel{Assumption{PredicateKind::Greater, x, x, y}};
  pin("assump_greater", format(asm_rel));
  const Assumptions asm_eq{Assumption{PredicateKind::Equal, x, x, y}};
  pin("assump_equal", format(asm_eq));
  const Assumptions asm_multi{Assumption{PredicateKind::Real, x},
                              Assumption{PredicateKind::Nonzero, y},
                              Assumption{PredicateKind::Less, x, x, y}};
  pin("assump_multi", format(asm_multi));

  // --- format_into: fronteira de capacidade ---------------------
  const std::string want = format(add({x, y}));
  std::vector<char> buf(want.size() + 2, '\0');
  pin_sz("into_exact_cap", format_into(add({x, y}), buf.data(), want.size() + 1));
  pin_sz("into_one_less", format_into(add({x, y}), buf.data(), want.size()));
  pin_sz("into_null_buf", format_into(add({x, y}), nullptr, 0));
  const std::size_t req = format_into(asm_multi, nullptr, 0);
  pin_sz("into_assump_required", req);
  return 0;
}
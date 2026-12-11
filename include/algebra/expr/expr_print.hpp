#pragma once
// ── Expression tree — printing (internal) ─────────────────────────────────────
// The body of Expr::print_into(), split out of expr.hpp so both stay ≤ 200
// lines. Pulled in at the bottom of <algebra/expr.hpp>, by which time Expr
// is complete.
#include <algebra/expr/expr_core.hpp>

#include <string>
#include <vector>

namespace algebra {
namespace detail {
namespace expr {

// Operator precedence ranks for parenthesization (lower binds looser).
inline constexpr int prec_add = 0;
inline constexpr int prec_mul = 1;
inline constexpr int prec_pow = 2;
// Unary minus binds tighter than */÷ but looser than ^: -x^2 is -(x^2), and a
// Neg that stands as the base of a Pow must be parenthesized to survive a
// print/parse round trip ((-2)^2 == 4, whereas -2^2 == -4).
inline constexpr int prec_neg = 1;

// Print with parenthesization relative to parent_prec (see Expr::print).
// Text backend is detail::text::Sink, not a stream: the core appends, it does
// not drag ios/locale into every TU (TODO_TAMANHO_ESP32.md §S).
void print_into_impl(text::Sink& os, const Expr& n, int parent_prec, int depth = 0, int max_depth = -1);

// The key form of a numeric leaf: full round-trip precision for a Real, exact
// digits for Int/Rational. Two NumValues share a num_key iff they are the same
// number, which is what makes it safe to feed term ordering (simplify's like-term
// keys) and structural keys (canonicalize's sort_key) from one function. There
// used to be two byte-identical copies of this body under two names; independent
// oracles of "same number" drift silently, and a drift moves terms or combines
// terms that are not equal. Not the *display* form — print_num renders a
// Rational as `p / q` so a printed tree reparses; a key never has to.
[[nodiscard]] auto num_key(const NumValue& v) -> std::string;

}  // namespace expr
}  // namespace detail

// Nomes DISTINTOS das variáveis da árvore, ordenados. É a forma de APRESENTAÇÃO: quem
// precisa de texto (KeyList de Condition, vocabulário de Pattern, relatório) pede aqui; o
// core responde "quais símbolos" por identidades com expr_free_symbols(). Declorado no header
// de impressão porque devolve texto — o corpo fica numa TU (um corpo por função).
[[nodiscard]] auto expr_free_variable_names(const Expr& e) -> std::vector<std::string>;
[[nodiscard]] auto expr_free_variable_names(const UExpr& e) -> std::vector<std::string>;
[[nodiscard]] auto expr_free_variable_names(const Expr* e) -> std::vector<std::string>;

} // namespace algebra

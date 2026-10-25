#pragma once
// ── Condition trees — internal machinery (Phase 7) ────────────────────────────
// NNF normalization (De Morgan + atom flipping), evaluation under a
// valuation, and printing. Pulled in at the bottom of <algebra/condition.hpp>.
#include <algebra/condition/condition.hpp>
#include <algebra/manipulation/replace.hpp>   // replace()

#include <map>
#include <optional>
#include <sstream>

namespace algebra {

// Flip a comparison atom: NOT(a <op> b) is the flipped atom with the SAME
// sides (no side swapping — that would change inequality direction).
namespace detail {
namespace condition {

[[nodiscard]] auto flip_cmp(Condition::Op cmp) -> Condition::Op;

// Negate a condition structurally (may leave Not nodes — see to_nnf).
[[nodiscard]] auto negate(UCond c)
    -> UCond;

// Evaluate one comparison atom under a full valuation. Returns nullopt when
// any free variable of either side is unbound (the no-exceptions stand-in for
// the old throw); otherwise the exact truth value (leaf kinds preserved,
// NumValue comparison is kind-agnostic).
[[nodiscard]] auto eval_atom(const Condition& c,
                             const std::map<std::string, std::int64_t>& val)
    -> std::optional<bool>;

// Printing lives in the detail block below (it must be defined there for
// mutual recursion with the factories above).

inline constexpr int prec_or   = 0;
inline constexpr int prec_and  = 1;
inline constexpr int prec_not  = 2;   // unary '!'
inline constexpr int prec_atom = 3;

[[nodiscard]] auto cmp_symbol(Condition::Op cmp) -> std::string_view;

}  // namespace condition
}  // namespace detail

// ── NNF ───────────────────────────────────────────────────────────────────────

[[nodiscard]] auto to_nnf(UCond c)
    -> UCond;

// ── Evaluation ────────────────────────────────────────────────────────────────

[[nodiscard]] auto evaluate_condition(const Condition& c,
                                      const std::map<std::string, std::int64_t>& val)
    -> std::optional<bool>;

// ── Printing ──────────────────────────────────────────────────────────────────

namespace detail {
namespace condition {

[[nodiscard]] auto cmp_symbol_view(Condition::Op cmp) -> std::string_view;

void print_into_impl(std::ostringstream& os, const Condition& c,
                     int parent_prec);

}  // namespace condition
}  // namespace detail

} // namespace algebra

#pragma once
// ── Expression shape readers (internal) ──────────────────────────────────────
// One place that decides how a `Pow` node's exponent is read.
//
// Exponents in the tree are int64 (Monomial is map<string,int64_t>, a Pow
// leaf holds a NumValue). Before this header every reader wrote its own
// destructuring and its own range guard, and the guards disagreed — that is
// the shape ISSUES.md R24 lived in: the power combiner kept an int64 exponent
// in an `int`, so `simplify(x^2147483647 * x)` returned `x^-2147483648`
// (signed overflow). These readers hand back the int64 the tree stores and
// leave the ceiling decision — what fits an index, what fits a matrix bound —
// to the caller, which is the place that knows the index.
//
// Include <algebra/expr.hpp> from user code; these are detail helpers.

#include <algebra/expr/expr_core.hpp>

#include <cstdint>
#include <optional>
#include <string_view>

namespace algebra {
namespace detail {
namespace expr {

// A `Pow` whose base is a Variable and whose exponent is integral.
// `var` views the base node's name: it is valid while the node is.
struct VarPower {
    std::string_view var;
    std::int64_t     exponent;
};

// Pow(base, <integral Number>): the exponent alone — `x^3`, `(x+y)^3` and
// `sin(x)^3` all answer 3. nullopt when the node is not a Pow, has no right
// child, or the exponent is not integral (`x^(1/2)`, `x^0.5`): those are the
// caller's "not my shape" cases, never a silent 0.
[[nodiscard]] auto as_int_power(const Expr& e) -> std::optional<std::int64_t>;

// Pow(Variable, <integral Number>): base name and exponent. nullopt for a
// composite or function base, or a non-integral exponent.
[[nodiscard]] auto as_var_power(const Expr& e) -> std::optional<VarPower>;

// Pow(`var`, <integral Number>) for one specific variable — the shape the
// collectors, coefficient readers and resultant builders want. nullopt when
// the base names a different symbol.
[[nodiscard]] auto as_var_power(const Expr& e, std::string_view var)
    -> std::optional<std::int64_t>;

// Apply(name, [single argument]) — a one-argument call of a named function
// (`tan(x)`, `sin(3*x)`). Returns the argument node, which `e` owns: the
// pointer is valid while `e` is. nullptr for any other shape, including a call
// of the right name with the wrong arity (`tan(x, y)`). The recognizer stops at
// the shape: whether a nested call (`tan(sin(x))`) is usable is the caller's
// decision, and the trig rules deliberately answer it differently.
[[nodiscard]] auto as_apply(const Expr& e, std::string_view name) -> const Expr*;

}  // namespace expr
}  // namespace detail
}  // namespace algebra

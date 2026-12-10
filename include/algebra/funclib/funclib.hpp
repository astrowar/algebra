#pragma once
// ── Function registry (U_SUBSTITUTION.md §6) ─────────────────────────────────
// The single table that knows which functions exist: name → kind + rule hooks.
// Modules consult it instead of scattering `"sin"`/`"cos"`/… string literals;
// adding a function is (mostly) ONE row here, not edits across strategies.
//
// Size discipline (same as the integration engine): a plain array of rows with
// function-pointer hooks — no virtuals, no RTTI, no std::function. Rows carry
// two optional rules:
//
//   anti_composed(g)  chain-rule reversal for u-substitution: F(g) such that
//                     d/dx F(g(x)) = f(g(x))·g'(x). Null ⇒ the engine cannot
//                     antidifferentiate the composite family yet.
//
//   integrate_self(x) direct rule ∫ f(x) dx for inner == x (the variable);
//                     null ⇒ no direct rule. Callers check their own
//                     preconditions (e.g. that x really is the variable).
//
// Construction strings live HERE only; consumers pass around Kind / Entry*.
#include <algebra/expr/expr.hpp>

#include <string_view>

namespace algebra::funclib {

enum class Kind : unsigned char {
    Unknown,
    Exp,
    Log,
    Sin,
    Cos,
    Tan,
    Cot,
    Sec,
    Csc,
    Atan,
    Asin,
    Acos,
    Sinh,
    Cosh,
    Tanh,
    Sqrt,
    Asinh,
    Acosh,
    Atanh,
};

// Symmetry metadata: the mathematical parity of a known function. Consumers
// that need a STRICTER subset than parity (e.g. domain-restricted folds such
// as asin(-x)) enumerate kinds explicitly — parity is knowledge, not licence.
enum class Parity : unsigned char {
    None,
    Odd,   // f(-x) = -f(x) wherever defined
    Even,  // f(-x) =  f(x) wherever defined
};

struct Entry {
    std::string_view name = {};
    Kind kind = Kind::Unknown;
    UExpr (*anti_composed)(const Expr& g) = nullptr;
    UExpr (*integrate_self)(const Expr& x) = nullptr;
    Parity parity = Parity::None;
};

// The row for `name`, or nullptr for an unknown function. Linear scan over a
// compact table — cheaper than any hash for ~20 entries, allocation-free.
[[nodiscard]] auto lookup(std::string_view name) -> const Entry*;

[[nodiscard]] auto kind_of(std::string_view name) -> Kind;

// Mathematical parity of a kind (Parity::None for Unknown and for functions
// with no symmetry: exp, log, sqrt, acos, acosh).
[[nodiscard]] auto parity_of(Kind k) -> Parity;

// The canonical name of a known kind ("" for Kind::Unknown), so consumers can
// build result nodes without holding string literals of their own.
[[nodiscard]] auto name_of(Kind k) -> std::string_view;

[[nodiscard]] auto known(std::string_view name) -> bool;

} // namespace algebra::funclib
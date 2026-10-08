#pragma once
// ── Expression tree — core (concept + constants) ──────────────────────────────
// The Numeric concept, the reserved mathematical constants, and the Expr
// forward declaration. Shared by expr.hpp, expr_eval.hpp, and expr_print.hpp
// (split of the former single expr.hpp).
#include <concepts>
#include <string_view>

namespace algebra {

// Reserved mathematical constants (Phase 5, spec §4): the parser reads them
// as ordinary Variable nodes by convention; this predicate distinguishes
// them from free variables for evaluation and differentiation. They still
// appear in free_variables() — callers that bind symbols must treat them as
// unbindable.
[[nodiscard]] inline auto is_math_constant(std::string_view n) -> bool {
    return n == "pi" || n == "e";
}

// ── Concept ────────────────────────────────────────────────────────────────────

template <typename T>
concept Numeric =
    std::default_initializable<T> &&
    std::constructible_from<T, int> &&
    requires(T a, T b) {
        { -a }  -> std::same_as<T>;
        { a + b } -> std::same_as<T>;
        { a - b } -> std::same_as<T>;
        { a * b } -> std::same_as<T>;
        { a / b } -> std::same_as<T>;
        { a < b } -> std::same_as<bool>;
        { a == b } -> std::same_as<bool>;
    };

template <Numeric N>
class Expr;

} // namespace algebra

#pragma once
// ── Equation solver — internal machinery ──────────────────────────────────────
// SolveResult + term classification (via matching) used by solve(). Split per
// concern (each header ≤ 200 lines); the per-degree solvers live in
// <algebra/solve_solvers.hpp>. Internal: include <algebra/solve.hpp>.

#include <algebra/expr.hpp>
#include <algebra/matching.hpp>
#include <algebra/parser.hpp>

#include <cmath>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {

// ── Result ────────────────────────────────────────────────────────────────────

struct SolveResult {
    bool        solved = false;
    std::vector<std::string> roots;
    std::string method;
};

// ── Term classification via matching ──────────────────────────────────────────

namespace detail {

// Attempt to match a single term (no Add/Sub at top level) against
// known polynomial-term shapes. Returns (coefficient, degree) on success.
//
// Patterns tried (in order):
//   1. Number(c)                → (c, 0)
//   2. var^n                    → (1, n)
//   3. a * var^n                → (a, n)
//   4. var                      → (1, 1)
//   5. a * var                  → (a, 1)
//   6. -(a * var^n) / -var^n    → (-a, n)  [Neg wrapper]

template <Numeric N>
struct TermInfo {
    N   coeff{};
    int degree = 0;
};

// Extract the numeric value from a binding that should be a Number node.
template <Numeric N>
[[nodiscard]] auto binding_as_number(const std::shared_ptr<const Expr<N>>& e) -> std::optional<N> {
    if (!e) return std::nullopt;
    if (e->op == Expr<N>::Op::Number) return e->value;
    return std::nullopt;
}

// Classify a single term using match() against polynomial-term patterns.
// Tries patterns in order of specificity:
//   1. a*x^n  → degree n, coeff a
//   2. x^n    → degree n, coeff 1
//   3. a*x    → degree 1, coeff a
//   4. x      → degree 1, coeff 1
//   5. a      → degree 0, coeff a

template <Numeric N>
[[nodiscard]] auto classify_term(const Expr<N>& term, std::string_view var)
    -> std::optional<TermInfo<N>> {
    using E = Expr<N>;
    const std::string v{var};   // pattern strings below need std::string

    // Handle Neg wrapper
    const E* target = &term;
    bool negated = false;
    if (term.op == E::Op::Neg) {
        target = term.lhs.get();
        negated = true;
    }

    auto apply_sign = [&](N c) -> N { return negated ? -c : c; };

    // Pattern 1: a * x^n  (explicit coefficient + power ≥ 2)
    {
        auto pat = parse<N>(v + "^n"); // x^n
        auto pat_mul = E::mul(E::variable("a"), std::move(pat));
        auto res = match(*target, *pat_mul, {"a", "n"});
        if (res.matched) {
            auto a = binding_as_number<N>(res.bindings["a"]);
            auto n = binding_as_number<N>(res.bindings["n"]);
            if (a && n && static_cast<int>(*n) >= 2)
                return TermInfo<N>{apply_sign(*a), static_cast<int>(*n)};
        }
    }

    // Pattern 2: x^n  (implicit coefficient 1, power ≥ 2)
    {
        auto pat = parse<N>(v + "^n");
        auto res = match(*target, *pat, {"n"});
        if (res.matched) {
            auto n = binding_as_number<N>(res.bindings["n"]);
            if (n && static_cast<int>(*n) >= 2)
                return TermInfo<N>{apply_sign(N{1}), static_cast<int>(*n)};
        }
    }

    // Pattern 3: a * x  (linear with explicit coefficient)
    {
        auto pat = parse<N>("a*" + v);
        auto res = match(*target, *pat, {"a"});
        if (res.matched) {
            auto a = binding_as_number<N>(res.bindings["a"]);
            if (a)
                return TermInfo<N>{apply_sign(*a), 1};
        }
    }

    // Pattern 4: x  (bare variable, coeff=1, degree=1)
    if (target->op == E::Op::Variable && target->name == var)
        return TermInfo<N>{apply_sign(N{1}), 1};

    // Pattern 5: a  (constant)
    if (target->op == E::Op::Number)
        return TermInfo<N>{apply_sign(target->value), 0};

    return std::nullopt;
}

// Walk the Add tree (any associativity) and extract all (coeff, degree) pairs.
template <Numeric N>
auto walk_add_tree(const Expr<N>& node, std::string_view var,
                   std::vector<TermInfo<N>>& out) -> bool {
    using E = Expr<N>;
    if (node.op == E::Op::Add) {
        if (!walk_add_tree(*node.lhs, var, out)) return false;
        if (!walk_add_tree(*node.rhs, var, out)) return false;
        return true;
    }
    // Base case: single term
    auto info = classify_term(node, var);
    if (!info) return false;
    out.push_back(*info);
    return true;
}

} // namespace detail
}  // namespace algebra

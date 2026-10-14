#pragma once
// ── Equation solver — internal machinery ──────────────────────────────────────
// SolveResult + term classification (via matching) used by solve(). Split per
// concern (each header ≤ 200 lines); the per-degree solvers live in
// <algebra/solve_solvers.hpp>. Internal: include <algebra/solve.hpp>.

#include <algebra/expr.hpp>
#include <algebra/matching.hpp>
#include <algebra/parser.hpp>

#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {

// ── Result ────────────────────────────────────────────────────────────────────

enum class SolveStatus { Finite, All, None, Partial, Unknown };

struct SolveResult {
    SolveStatus                        status = SolveStatus::Unknown;
    std::vector<std::unique_ptr<Expr>> expr_roots;  // symbolic roots (Phase E)
    std::vector<std::string> roots;                 // legacy string roots
    std::string method;

    // Backward-compat: true when the solver reached a definitive answer
    // (Finite, All, or None — as opposed to Unknown/Partial).
    [[nodiscard]] auto solved() const -> bool {
        return status != SolveStatus::Unknown;
    }
};

// ── Term classification via matching ──────────────────────────────────────────

namespace detail {
namespace solve {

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

struct TermInfo {
    NumValue coeff{};
    int      degree = 0;
};

// Extract the numeric value from a binding that should be a Number node.
[[nodiscard]] inline auto binding_as_number(const std::shared_ptr<const Expr>& e)
    -> std::optional<NumValue> {
    if (!e) return std::nullopt;
    if (e->op == Expr::Op::Number) return e->num;
    return std::nullopt;
}

// Classify a single term using match() against polynomial-term patterns.
// Tries patterns in order of specificity:
//   1. a*x^n  → degree n, coeff a
//   2. x^n    → degree n, coeff 1
//   3. a*x    → degree 1, coeff a
//   4. x      → degree 1, coeff 1
//   5. a      → degree 0, coeff a

[[nodiscard]] inline auto classify_term(const Expr& term, std::string_view var)
    -> std::optional<TermInfo> {
    using E = Expr;
    const std::string v{var};   // pattern strings below need std::string

    // Handle Neg wrapper
    const E* target = &term;
    bool negated = false;
    if (term.op == E::Op::Neg) {
        target = term.lhs.get();
        negated = true;
    }

    auto apply_sign = [&](NumValue c) { return negated ? -c : c; };

    // Pattern 1: a * x^n  (explicit coefficient + power ≥ 2)
    {
        auto pat = parse(v + "^n"); // x^n
        auto pat_mul = E::mul(E::variable("a"), std::move(pat));
        auto res = match(*target, *pat_mul, {"a", "n"});
        if (res.matched) {
            auto a = binding_as_number(res.bindings.at("a"));
            auto n = binding_as_number(res.bindings.at("n"));
            if (a && n) {
                if (auto ni = n->as_int())
                    if (*ni >= 2) return TermInfo{apply_sign(*a), static_cast<int>(*ni)};
            }
        }
    }

    // Pattern 2: x^n  (implicit coefficient 1, power ≥ 2)
    {
        auto pat = parse(v + "^n");
        auto res = match(*target, *pat, {"n"});
        if (res.matched) {
            auto n = binding_as_number(res.bindings.at("n"));
            if (n) {
                if (auto ni = n->as_int())
                    if (*ni >= 2) return TermInfo{apply_sign(NumValue{std::int64_t{1}}), static_cast<int>(*ni)};
            }
        }
    }

    // Pattern 3: a * x  (linear with explicit coefficient)
    {
        auto pat = parse("a*" + v);
        auto res = match(*target, *pat, {"a"});
        if (res.matched) {
            auto a = binding_as_number(res.bindings.at("a"));
            if (a)
                return TermInfo{apply_sign(*a), 1};
        }
    }

    // Pattern 4: x  (bare variable, coeff=1, degree=1)
    if (target->op == E::Op::Variable && target->name == var)
        return TermInfo{apply_sign(NumValue{std::int64_t{1}}), 1};

    // Pattern 5: a  (constant)
    if (target->op == E::Op::Number)
        return TermInfo{apply_sign(target->num), 0};

    return std::nullopt;
}

// Walk the Add tree (any associativity) and extract all (coeff, degree) pairs.
inline auto walk_add_tree(const Expr& node, std::string_view var,
                          std::vector<TermInfo>& out) -> bool {
    using E = Expr;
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

}  // namespace solve
}  // namespace detail
}  // namespace algebra

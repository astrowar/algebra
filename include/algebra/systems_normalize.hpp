#pragma once
// ── Diophantine systems — normalization (Phase 7, internal) ────────────────────
// NNF → conjuncts/atoms, support validation, and the plan consumed by the
// bound-derivation and search stages. Internal: included by
// <algebra/systems.hpp> (after the public types are declared).
#include <algebra/condition.hpp>
#include <algebra/expr.hpp>
#include <algebra/polynomial.hpp>   // CoefficientMap + try_to_polynomial

#include <algorithm>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace algebra {
namespace detail {
namespace systems {

// A Real (IEEE-754) leaf anywhere in the tree → the exact tiers cannot
// apply (the equality engine gates the same way).
[[nodiscard]] inline auto has_real_leaf(const Expr& e) -> bool {
    switch (e.op) {
        case Expr::Op::Number:  return e.num.is_real();
        case Expr::Op::Variable: return false;
        case Expr::Op::Neg:     return has_real_leaf(*e.lhs);
        case Expr::Op::Add:
        case Expr::Op::Sub:
        case Expr::Op::Mul:
        case Expr::Op::Div:
        case Expr::Op::Pow:     return has_real_leaf(*e.lhs) || has_real_leaf(*e.rhs);
        case Expr::Op::Apply:
            for (auto& a : e.args) if (has_real_leaf(*a)) return true;
            return false;
    }
    return false;
}

// One comparison atom of the normalized condition. The sides keep their
// original Expr trees (owned); the polynomial view is derived on demand.
struct Atom {
    Condition::Op cmp = Condition::Op::Eq;
    std::unique_ptr<Expr> lhs;
    std::unique_ptr<Expr> rhs;
    std::vector<std::string> vars;   // sorted free variables

    [[nodiscard]] auto is_equation() const -> bool { return cmp == Condition::Op::Eq; }

    // P = lhs - rhs (fresh tree).
    [[nodiscard]] auto side() const -> std::unique_ptr<Expr> {
        return Expr::sub(lhs->clone(), rhs->clone());
    }

    // Exact coefficient map of P; nullopt when P is outside the polynomial
    // grammar (function call, division by a variable, Real leaf, overflow).
    [[nodiscard]] auto polynomial() const -> std::optional<polynomial::CoefficientMap> {
        polynomial::CoefficientMap m;
        if (!polynomial::try_to_polynomial(*side(), m)) return std::nullopt;
        return m;
    }
};

// Validation of one atom. Returns nullopt on a support gap; the plan then
// reports Indeterminate(UnsupportedExpression) with `*detail`. A free
// variable outside the query's variable list is a programming error (throws).
[[nodiscard]] inline auto validate_atom(const Condition& c,
                                        const std::vector<std::string>& vars,
                                        std::string& detail)
    -> std::optional<Atom> {
    auto make_detail = [&](const std::string& what, const Expr& e) {
        detail = what + " in " + e.print();
    };
    if (has_real_leaf(*c.lhs) || has_real_leaf(*c.rhs)) {
        make_detail("Real (IEEE-754) leaf — exact integer reasoning not applicable",
                    *c.lhs);
        return std::nullopt;
    }
    for (auto& v : c.free_variables()) {
        if (std::find(vars.begin(), vars.end(), v) == vars.end()) {
            if (is_math_constant(v)) {
                make_detail("mathematical constant ('" + v + "') has no integer value",
                            *c.lhs);
                return std::nullopt;
            }
            throw std::runtime_error{
                "solve_systems: free variable '" + v + "' not in the variable list"};
        }
    }
    // The single support test: P = lhs - rhs must be an exact polynomial
    // (function calls, division by a variable, Real leaves, and overflow all
    // fail here; division by a nonzero constant is fine and stays exact).
    polynomial::CoefficientMap m;
    if (!polynomial::try_to_polynomial(*c.lhs, m)
        || !polynomial::try_to_polynomial(*Expr::sub(c.lhs->clone(), c.rhs->clone()), m)) {
        make_detail("not a polynomial over the integers (function call or division "
                   "by a variable)", *c.lhs);
        return std::nullopt;
    }
    Atom a;
    a.cmp = c.op;
    a.lhs = c.lhs->clone();
    a.rhs = c.rhs->clone();
    a.vars = c.free_variables();
    return a;
}

// A conjunct of the NNF condition: a list of disjuncts, each a list of
// atoms. A conjunct with a single disjunct is "pure" — its atoms hold in
// every solution, so its atoms may drive box derivation and pruning.
struct Conjunct {
    std::vector<std::vector<Atom>> disjuncts;
    [[nodiscard]] auto pure() const -> bool { return disjuncts.size() == 1; }
};

// The normalized query. `blocked` is the first support gap found (the query
// is then reported Indeterminate without searching).
struct Plan {
    std::vector<Conjunct> conjuncts;
    SystemReason blocked = SystemReason::None;
    std::string blocked_detail;

    [[nodiscard]] auto ok() const -> bool { return blocked == SystemReason::None; }
};

// ── Plan construction ──────────────────────────────────────────────────────────
//
// Supported NNF shape (Phase 7): the condition is an And (or a single
// conjunct) whose conjuncts are each either one atom or an Or of atoms.
// Deeper alternation (an And nested under an Or, e.g. `a || (b && c)`) is
// reported unsupported — the caller can distribute the condition.

[[nodiscard]] inline auto validate_atom_or_block(const Condition& c,
                                                  const std::vector<std::string>& vars,
                                                  Plan& plan) -> std::optional<Atom> {
    std::string detail;
    auto a = validate_atom(c, vars, detail);
    if (!a) {
        plan.blocked = SystemReason::UnsupportedExpression;
        plan.blocked_detail = std::move(detail);
    }
    return a;
}

// Lift a condition node into the plan. `root_and` distinguishes the top
// level (whose conjuncts become plan entries) from disjuncts (whose
// children must all be atoms in Phase 7).
// Lift a condition node into the plan. An And's children become top-level
// conjuncts; anything else is a single conjunct (one atom or an Or of
// atoms). A struct rather than an auto lambda, so the recursion is legal.
struct Adder {
    Plan& plan;
    const std::vector<std::string>& vars;

    auto add(const Condition& c) -> void {
        switch (c.op) {
            case Condition::Op::True:
                return;                       // vacuously true — no conjunct
            case Condition::Op::False: {
                Conjunct cj;
                cj.disjuncts.emplace_back();   // empty disjunct → infeasible
                plan.conjuncts.push_back(std::move(cj));
                return;
            }
            case Condition::Op::And:           // defensive: NNF flattens these
                for (auto& ch : c.children) add(*ch);
                return;
            case Condition::Op::Or: {
                Conjunct cj;
                for (auto& ch : c.children) {
                    if (!ch->is_atom()) {
                        plan.blocked = SystemReason::UnsupportedExpression;
                        plan.blocked_detail =
                            "disjunction " + ch->print()
                            + " — Phase 7 supports Or of atoms only; distribute the condition";
                        return;
                    }
                    auto a = validate_atom_or_block(*ch, vars, plan);
                    if (plan.blocked != SystemReason::None) return;
                    auto& d = cj.disjuncts.emplace_back();
                    d.push_back(std::move(*a));
                }
                plan.conjuncts.push_back(std::move(cj));
                return;
            }
            default: {   // atom
                Conjunct cj;
                auto a = validate_atom_or_block(c, vars, plan);
                if (plan.blocked != SystemReason::None) return;
                auto& d = cj.disjuncts.emplace_back();
                d.push_back(std::move(*a));
                plan.conjuncts.push_back(std::move(cj));
            }
        }
    }
};

inline auto build_plan(std::unique_ptr<Condition> cond,
                       const std::vector<std::string>& vars) -> Plan {
    Plan plan;
    auto nnf = to_nnf(std::move(cond));
    Adder adder{plan, vars};

    switch (nnf->op) {
        case Condition::Op::And:
            for (auto& ch : nnf->children) {
                if (plan.blocked != SystemReason::None) break;
                adder.add(*ch);
            }
            break;
        default:   // Or (disjuncts) or a single atom
            if (plan.blocked != SystemReason::None) break;
            adder.add(*nnf);
            break;
    }
    return plan;
}

}  // namespace systems
}  // namespace detail
} // namespace algebra

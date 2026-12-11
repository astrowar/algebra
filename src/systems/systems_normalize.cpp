// ── Definitions for <algebra/systems_normalize.hpp> (compiled once, not per TU)───────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
// Include the parent first: <systems.hpp> pulls this child header in at
// the bottom of its own body, so a direct child include would mark it seen
// before its declarations exist.
#include <algebra/systems/systems.hpp>
#include <algebra/systems/systems_normalize.hpp>

#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace algebra::detail::systems {

auto has_real_leaf(const Expr& e) -> bool {
    switch (e.op) {
        case Expr::Op::Number:  return e.num().is_real();
        case Expr::Op::Variable: return false;
        case Expr::Op::Neg:     return has_real_leaf(*e.lhs);
        case Expr::Op::Add:
        case Expr::Op::Sub:
        case Expr::Op::Mul:
        case Expr::Op::Div:
        case Expr::Op::Pow:     return has_real_leaf(*e.lhs) || has_real_leaf(*e.rhs);
        case Expr::Op::Apply:
            for (auto& a : e.args()) if (has_real_leaf(*a)) return true;
            return false;
    }
    return false;
}

auto validate_atom(const Condition& c,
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
    for (auto v : c.free_variables()) {                 // v is a string_view now
        const std::string name{v};
        if (std::find(vars.begin(), vars.end(), name) == vars.end()) {
            if (is_math_constant(name)) {
                make_detail("mathematical constant ('" + name + "') has no integer value",
                            *c.lhs);
                return std::nullopt;
            }
            make_detail("free variable '" + name + "' not in the variable list", *c.lhs);
            return std::nullopt;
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
    for (auto v : c.free_variables()) a.vars.emplace_back(v);   // borda: view -> text
    return a;
}

auto validate_atom_or_block(const Condition& c,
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

auto build_plan(UCond cond,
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
}  // namespace algebra::detail::systems

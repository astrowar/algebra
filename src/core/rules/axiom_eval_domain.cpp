// ── Axiom evaluation — the domain gate (see axiom_eval_detail.hpp) ───────────
// Tri-state truth over instantiated domains. The gate is the Batch B contract's
// heart: an axiom fires only when its quantifier domain HOLDS for the argument;
// False and Unknown BOTH refuse (an unverifiable membership is not a licence),
// following the NonZero/Positive guard precedent of the condition layer.
#include "core/rules/axiom_eval_detail.hpp"

#include <set>

namespace algebra {
namespace detail {
namespace axeval {

auto app1(const std::string& fn, UExpr a) -> UExpr {
    return Expr::app1(fn, std::move(a));   // core builder (auditoria U4)
}

auto compile_lhs(const Axiom& a) -> Pattern {
    auto fv = expr_free_variable_names(*a.lhs);   // vocabulário de Pattern é TEXTO por contrato
    return Pattern(a.lhs->clone(), std::set<std::string>(fv.begin(), fv.end()));
}

auto instantiate_rhs(const Axiom& a, const Pattern& pat,
                     const MatchResult& m) -> UExpr {
    std::set<std::string> metas;
    for (const auto& v : pat.variables())
        metas.insert(v.name);
    return Replacement(a.rhs->clone(), std::move(metas), pat).instantiate(m);
}

auto num_of(const Expr& e) -> std::optional<NumValue> {
    auto v = N(e);
    if (!v.ok()) return std::nullopt;
    return v;
}

auto eval_tri(const Condition& c, const Bindings& bound) -> Tri {
    switch (c.op) {
        case Condition::Op::True:  return Tri::True;
        case Condition::Op::False: return Tri::False;
        case Condition::Op::Not: {
            if (!c.sub) return Tri::Unknown;
            const auto t = eval_tri(*c.sub, bound);
            if (t == Tri::True) return Tri::False;
            if (t == Tri::False) return Tri::True;
            return Tri::Unknown;
        }
        case Condition::Op::And: {
            bool all_true = true, any_false = false;
            for (const auto& ch : c.children) {
                const auto t = eval_tri(*ch, bound);
                if (t == Tri::False) any_false = true;
                if (t != Tri::True) all_true = false;
            }
            if (any_false) return Tri::False;
            return all_true ? Tri::True : Tri::Unknown;
        }
        case Condition::Op::Or: {
            bool all_false = true, any_true = false;
            for (const auto& ch : c.children) {
                const auto t = eval_tri(*ch, bound);
                if (t == Tri::True) any_true = true;
                if (t != Tri::False) all_false = false;
            }
            if (any_true) return Tri::True;
            return all_false ? Tri::False : Tri::Unknown;
        }
        default: break;   // atoms below
    }
    // Atoms: captured variables resolve through the bindings, then both sides
    // compare as closed numerics. Anything that will not evaluate stays Unknown.
    auto side = [&](const Expr& e) -> std::optional<NumValue> {
        if (e.op == Expr::Op::Variable) {
            auto it = bound.find(e.sym_id());
            if (it == bound.end() || !it->second) return std::nullopt;
            return num_of(*it->second);
        }
        return num_of(e);
    };
    auto l = side(*c.lhs);
    auto r = side(*c.rhs);
    if (!l || !r) return Tri::Unknown;
    switch (c.op) {
        case Condition::Op::Eq: return (*l == *r) ? Tri::True : Tri::False;
        case Condition::Op::Ne: return (*l != *r) ? Tri::True : Tri::False;
        case Condition::Op::Lt: return (*l <  *r) ? Tri::True : Tri::False;
        case Condition::Op::Le: return (*l <= *r) ? Tri::True : Tri::False;
        case Condition::Op::Gt: return (*l >  *r) ? Tri::True : Tri::False;
        case Condition::Op::Ge: return (*l >= *r) ? Tri::True : Tri::False;
        default: return Tri::Unknown;
    }
}

} // namespace axeval
} // namespace detail
} // namespace algebra
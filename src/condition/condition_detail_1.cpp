// ── Definitions for <algebra/condition_detail.hpp> (compiled once, not per TU)────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
// Include the parent first: <condition.hpp> pulls this child header in at
// the bottom of its own body, so a direct child include would mark it seen
// before its declarations exist.
#include <algebra/condition/condition.hpp>
#include <algebra/condition/condition_detail.hpp>

#include <map>
#include <optional>
#include <sstream>

namespace algebra::detail::condition {

auto flip_cmp(Condition::Op cmp) -> Condition::Op {
    switch (cmp) {
        case Condition::Op::Eq: return Condition::Op::Ne;
        case Condition::Op::Ne: return Condition::Op::Eq;
        case Condition::Op::Lt: return Condition::Op::Ge;
        case Condition::Op::Ge: return Condition::Op::Lt;
        case Condition::Op::Le: return Condition::Op::Gt;
        case Condition::Op::Gt: return Condition::Op::Le;
        // Non-comparison nodes never reach here (invariant-backed); a benign
        // value keeps the no-exceptions build total.
        default:               return Condition::Op::Eq;
    }
}

auto negate(UCond c)
    -> UCond {
    switch (c->op) {
        case Condition::Op::True:  return Condition::false_c();
        case Condition::Op::False: return Condition::true_c();
        case Condition::Op::Not:   return std::move(c->sub);
        case Condition::Op::And: {
            std::vector<UCond> neg;
            for (auto& ch : c->children) neg.push_back(negate(std::move(ch)));
            return Condition::connective(Condition::Op::Or, std::move(neg));
        }
        case Condition::Op::Or: {
            std::vector<UCond> neg;
            for (auto& ch : c->children) neg.push_back(negate(std::move(ch)));
            return Condition::connective(Condition::Op::And, std::move(neg));
        }
        default:   // comparison atom
            return Condition::atom(flip_cmp(c->op), std::move(c->lhs), std::move(c->rhs));
    }
}

auto eval_atom(const Condition& c,
               const std::map<std::string, std::int64_t>& val)
    -> std::optional<bool> {
    auto bind = [&](UExpr e) -> std::optional<NumValue> {
        for (const auto& v : e->free_variables()) {
            auto it = val.find(v);
            if (it == val.end()) return std::nullopt;   // unbound: no value
            e = replace(std::move(e), v, Expr::number_int(it->second));
        }
        return e->evaluate();
    };
    auto l = bind(c.lhs->clone());
    auto r = bind(c.rhs->clone());
    if (!l || !r) return std::nullopt;
    switch (c.op) {
        case Condition::Op::Eq: return *l == *r;
        case Condition::Op::Ne: return *l != *r;
        case Condition::Op::Lt: return *l < *r;
        case Condition::Op::Le: return *l <= *r;
        case Condition::Op::Gt: return *l > *r;
        case Condition::Op::Ge: return *l >= *r;
        default: return std::nullopt;   // not a comparison atom (invariant)
    }
}

auto cmp_symbol(Condition::Op cmp) -> std::string_view {
    switch (cmp) {
        case Condition::Op::Eq: return "==";
        case Condition::Op::Ne: return "!=";
        case Condition::Op::Lt: return "<";
        case Condition::Op::Le: return "<=";
        case Condition::Op::Gt: return ">";
        case Condition::Op::Ge: return ">=";
        default: return "";   // not a comparison atom (invariant)
    }
}

auto cmp_symbol_view(Condition::Op cmp) -> std::string_view {
    return cmp_symbol(cmp);
}
}  // namespace algebra::detail::condition

namespace algebra {

auto to_nnf(UCond c)
    -> UCond {
    switch (c->op) {
        case Condition::Op::True:
        case Condition::Op::False:
        case Condition::Op::Eq:
        case Condition::Op::Ne:
        case Condition::Op::Lt:
        case Condition::Op::Le:
        case Condition::Op::Gt:
        case Condition::Op::Ge:
            return c;
        case Condition::Op::Not:
            return detail::condition::negate(to_nnf(std::move(c->sub)));
        case Condition::Op::And:
        case Condition::Op::Or: {
            std::vector<UCond> out;
            for (auto& ch : c->children)
                out.push_back(to_nnf(std::move(ch)));
            return Condition::connective(c->op, std::move(out));
        }
    }
    return c;
}

auto evaluate_condition(const Condition& c,
                        const std::map<std::string, std::int64_t>& val)
    -> std::optional<bool> {
    switch (c.op) {
        case Condition::Op::True:  return true;
        case Condition::Op::False: return false;
        case Condition::Op::Not:
            if (auto r = evaluate_condition(*c.sub, val)) return !*r;
            return std::nullopt;
        case Condition::Op::And:
            for (auto& ch : c.children) {
                if (auto r = evaluate_condition(*ch, val)) {
                    if (!*r) return false;
                } else return std::nullopt;
            }
            return true;
        case Condition::Op::Or:
            for (auto& ch : c.children)
                if (auto r = evaluate_condition(*ch, val))
                    if (*r) return true;
            return std::nullopt;
        default:   // comparison atom
            {
                // All variables bound? (evaluation throws otherwise)
                for (const auto& v : c.free_variables())
                    if (val.find(v) == val.end()) return std::nullopt;
                return detail::condition::eval_atom(c, val);
            }
    }
}
}  // namespace algebra

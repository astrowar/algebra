#pragma once
// ── Condition trees — internal machinery (Phase 7) ────────────────────────────
// NNF normalization (De Morgan + atom flipping), evaluation under a
// valuation, and printing. Pulled in at the bottom of <algebra/condition.hpp>.
#include <algebra/condition.hpp>
#include <algebra/manipulation.hpp>   // replace()

#include <map>
#include <optional>
#include <sstream>

namespace algebra {

// Flip a comparison atom: NOT(a <op> b) is the flipped atom with the SAME
// sides (no side swapping — that would change inequality direction).
namespace detail {
namespace condition {

[[nodiscard]] inline auto flip_cmp(Condition::Op cmp) -> Condition::Op {
    switch (cmp) {
        case Condition::Op::Eq: return Condition::Op::Ne;
        case Condition::Op::Ne: return Condition::Op::Eq;
        case Condition::Op::Lt: return Condition::Op::Ge;
        case Condition::Op::Ge: return Condition::Op::Lt;
        case Condition::Op::Le: return Condition::Op::Gt;
        case Condition::Op::Gt: return Condition::Op::Le;
        default:               throw std::runtime_error{"flip_cmp: not a comparison atom"};
    }
}

// Negate a condition structurally (may leave Not nodes — see to_nnf).
[[nodiscard]] inline auto negate(std::unique_ptr<Condition> c)
    -> std::unique_ptr<Condition> {
    switch (c->op) {
        case Condition::Op::True:  return Condition::false_c();
        case Condition::Op::False: return Condition::true_c();
        case Condition::Op::Not:   return std::move(c->sub);
        case Condition::Op::And: {
            std::vector<std::unique_ptr<Condition>> neg;
            for (auto& ch : c->children) neg.push_back(negate(std::move(ch)));
            return Condition::connective(Condition::Op::Or, std::move(neg));
        }
        case Condition::Op::Or: {
            std::vector<std::unique_ptr<Condition>> neg;
            for (auto& ch : c->children) neg.push_back(negate(std::move(ch)));
            return Condition::connective(Condition::Op::And, std::move(neg));
        }
        default:   // comparison atom
            return Condition::atom(flip_cmp(c->op), std::move(c->lhs), std::move(c->rhs));
    }
}

// Evaluate one comparison atom under a full valuation. The caller ensures
// every free variable of both sides is bound (evaluation is exact: the
// sides keep their leaf kinds, NumValue comparison is kind-agnostic).
[[nodiscard]] inline auto eval_atom(const Condition& c,
                                    const std::map<std::string, std::int64_t>& val)
    -> bool {
    auto bind = [&](std::unique_ptr<Expr> e) -> NumValue {
        for (const auto& v : e->free_variables()) {
            auto it = val.find(v);
            if (it == val.end()) throw std::runtime_error{"eval_atom: unbound '" + v + "'"};
            e = replace(std::move(e), v, Expr::number_int(it->second));
        }
        return e->evaluate();
    };
    const NumValue l = bind(c.lhs->clone());
    const NumValue r = bind(c.rhs->clone());
    switch (c.op) {
        case Condition::Op::Eq: return l == r;
        case Condition::Op::Ne: return l != r;
        case Condition::Op::Lt: return l < r;
        case Condition::Op::Le: return l <= r;
        case Condition::Op::Gt: return l > r;
        case Condition::Op::Ge: return l >= r;
        default: throw std::runtime_error{"eval_atom: not a comparison atom"};
    }
}

// Printing lives in the detail block below (it must be defined there for
// mutual recursion with the factories above).

inline constexpr int prec_or   = 0;
inline constexpr int prec_and  = 1;
inline constexpr int prec_not  = 2;   // unary '!'
inline constexpr int prec_atom = 3;

[[nodiscard]] inline auto cmp_symbol(Condition::Op cmp) -> std::string_view {
    switch (cmp) {
        case Condition::Op::Eq: return "==";
        case Condition::Op::Ne: return "!=";
        case Condition::Op::Lt: return "<";
        case Condition::Op::Le: return "<=";
        case Condition::Op::Gt: return ">";
        case Condition::Op::Ge: return ">=";
        default: throw std::runtime_error{"cmp_symbol: not a comparison atom"};
    }
}

}  // namespace condition
}  // namespace detail

// ── NNF ───────────────────────────────────────────────────────────────────────

[[nodiscard]] inline auto to_nnf(std::unique_ptr<Condition> c)
    -> std::unique_ptr<Condition> {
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
            std::vector<std::unique_ptr<Condition>> out;
            for (auto& ch : c->children)
                out.push_back(to_nnf(std::move(ch)));
            return Condition::connective(c->op, std::move(out));
        }
    }
    return c;
}

// ── Evaluation ────────────────────────────────────────────────────────────────

[[nodiscard]] inline auto evaluate_condition(const Condition& c,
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

// ── Printing ──────────────────────────────────────────────────────────────────

namespace detail {
namespace condition {

[[nodiscard]] inline auto cmp_symbol_view(Condition::Op cmp) -> std::string_view {
    return cmp_symbol(cmp);
}

inline void print_into_impl(std::ostringstream& os, const Condition& c,
                            int parent_prec) {
    using Op = Condition::Op;
    int my_prec = prec_atom;
    switch (c.op) {
        case Op::Or:  my_prec = prec_or;  break;
        case Op::And: my_prec = prec_and; break;
        case Op::Not: my_prec = prec_not; break;
        default: break;
    }
    const bool parens = my_prec < parent_prec;
    if (parens) os << '(';
    switch (c.op) {
        case Op::True:  os << "True"; break;
        case Op::False: os << "False"; break;
        case Op::Not:
            os << '!';
            print_into_impl(os, *c.sub, prec_not + 1);
            break;
        case Op::And: {
            for (std::size_t i = 0; i < c.children.size(); ++i) {
                if (i) os << " && ";
                auto& ch = *c.children[i];
                // A Or nested in an And needs parens: (a || b) && c
                const int child_prec =
                    ch.op == Op::Or ? prec_or : (ch.op == Op::Not ? prec_not : prec_atom);
                print_into_impl(os, ch, child_prec > my_prec ? child_prec : my_prec + 1);
            }
            break;
        }
        case Op::Or: {
            for (std::size_t i = 0; i < c.children.size(); ++i) {
                if (i) os << " || ";
                auto& ch = *c.children[i];
                // An And nested in an Or needs parens: (a && b) || c
                const int child_prec =
                    ch.op == Op::And ? prec_and : (ch.op == Op::Not ? prec_not : prec_atom);
                print_into_impl(os, ch, child_prec > my_prec ? child_prec : my_prec + 1);
            }
            break;
        }
        default:   // comparison atom: sides are pure arithmetic (no parens needed)
            os << c.lhs->print() << ' ' << cmp_symbol(c.op) << ' ' << c.rhs->print();
            break;
    }
    if (parens) os << ')';
}

}  // namespace condition
}  // namespace detail

inline auto Condition::print() const -> std::string {
    std::ostringstream os;
    detail::condition::print_into_impl(os, *this, 0);
    return os.str();
}

} // namespace algebra

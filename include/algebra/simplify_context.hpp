#pragma once
// ── simplify with assumptions (WL parity: Simplify[expr, assumptions]) ──────
// Context-free simplify() has no knowledge of variable domains. This
// overload parses the assumption string with the Phase 7 condition grammar
// ("x > 0 && y > 0"), extracts a sign-constraint set into an
// EqualityContext, runs the context rules (elementary_rules.hpp — every
// rule fires only under a proved sign fact) once, and finishes with the
// context-free simplify.
//
// Soundness: failure to prove a sign fact leaves the sub-tree untouched,
// exactly as in the equality engine — the result is always valid on the
// assumption's domain, and no context-free rule ever sees the assumptions.
// Contradictory assumptions throw (PL-04, via EqualityContext::validate).
//
// Extraction (sound, deliberately incomplete):
//   - NNF first; And-branches are processed conjunctively;
//   - atoms comparing a (possibly negated) variable against an exact
//     constant map to the sign region they force:
//     x > 0 → Positive, x >= 0 → NonNegative, x == 0 → Zero,
//     x != 0 → NonZero, x < 0 → Negative, x <= 0 → NonPositive,
//     x > c (c > 0) → Positive, x < c (c < 0) → NonZero, etc.;
//   - Or / Not / richer predicates prove nothing (no unsound extraction);
//   - a constraint that forces no region (e.g. x < 5) is skipped.
#include <algebra/condition.hpp>
#include <algebra/equality_types.hpp>
#include <algebra/elementary_rules.hpp>
#include <algebra/parser.hpp>
#include <algebra/simplify.hpp>

#include <functional>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

namespace algebra::detail::simplify::assumptions {

// Sign region a `cmp(variable, constant)` atom forces on the variable, in
// the EqualityContext encoding: bit0 = can be negative, bit1 = can be
// zero, bit2 = can be positive. 0 = contradiction, 7 = no restriction.
[[nodiscard]] inline auto atom_region(Condition::Op cmp, bool var_first,
                                      const NumValue& c) -> unsigned {
    constexpr unsigned NEG = 1u, ZERO = 2u, POS = 4u, ALL = 7u;
    // Order the atom as (var, const), then flip the comparison so the
    // variable's own sign is compared.
    auto flip = [](Condition::Op k) {
        switch (k) {
            case Condition::Op::Lt: return Condition::Op::Gt;
            case Condition::Op::Gt: return Condition::Op::Lt;
            case Condition::Op::Le: return Condition::Op::Ge;
            case Condition::Op::Ge: return Condition::Op::Le;
            default: return k;
        }
    };
    auto k = var_first ? cmp : flip(cmp);
    const bool cpos = c > NumValue{std::int64_t{0}};
    const bool cneg = c < NumValue{std::int64_t{0}};
    // The region must be exactly what the atom forces (soundness):
    //   x > c:  c ≥ 0 → POS only;  c < 0 → x > -1 admits -0.5, 0, 1 → ALL
    //   x < c:  c ≤ 0 → NEG only;   c > 0 → x < 5 admits -1, 0, 3 → ALL
    switch (k) {
        case Condition::Op::Gt:                 // x > c
            return cneg ? ALL : POS;
        case Condition::Op::Ge:                 // x >= c
            return cpos ? POS : cneg ? ALL : ZERO | POS;
        case Condition::Op::Lt:                 // x < c
            return cpos ? ALL : NEG;
        case Condition::Op::Le:                 // x <= c
            return cpos ? ALL : cneg ? NEG : ZERO | NEG;
        case Condition::Op::Eq:                 // x == c
            return cpos ? POS : cneg ? NEG : ZERO;
        case Condition::Op::Ne:                 // x != c
            return (cpos || cneg) ? ALL : NEG | POS;
        default:
            return 0u;
    }
}

[[nodiscard]] inline auto region_constraint(unsigned r) -> Constraint {
    constexpr unsigned NEG = 1u, ZERO = 2u, POS = 4u;
    switch (r) {
        case POS:          return Constraint::Positive;
        case NEG:          return Constraint::Negative;
        case ZERO:         return Constraint::Zero;
        case ZERO | POS:   return Constraint::NonNegative;
        case NEG | ZERO:   return Constraint::NonPositive;
        case NEG | POS:    return Constraint::NonZero;
        default:           return Constraint::Real;
    }
}

// NNF condition → EqualityContext sign constraints (see header comment).
[[nodiscard]] inline auto extract_context(const Condition& cond) -> EqualityContext {
    EqualityContext ctx;
    std::function<void(const Condition&)> walk = [&](const Condition& c) {
        switch (c.op) {
            case Condition::Op::And:
                for (const auto& ch : c.children) walk(*ch);
                break;
            case Condition::Op::Or:
            case Condition::Op::Not:
            case Condition::Op::True:
            case Condition::Op::False:
                break;  // no sound per-symbol sign extraction
            default: {
                // One side a (negated) variable, the other an exact constant.
                auto side_of = [](const Expr& s)
                    -> std::optional<std::pair<std::string, bool>> {
                    if (s.op == Expr::Op::Variable)
                        return std::pair{s.name, false};
                    if (s.op == Expr::Op::Neg && s.lhs
                        && s.lhs->op == Expr::Op::Variable)
                        return std::pair{s.lhs->name, true};
                    return std::nullopt;
                };
                auto a = side_of(*c.lhs);
                auto b = side_of(*c.rhs);
                if (!a && !b) break;
                const bool var_first = static_cast<bool>(a);
                const auto& vs = var_first ? *a : *b;      // (name, negated)
                const Expr& kside = var_first ? *c.rhs : *c.lhs;
                if (kside.op != Expr::Op::Number) break;   // only var-vs-const
                NumValue cc = kside.num;
                auto k = c.op;
                if (vs.second) {                          // -var: flip both sides
                    switch (k) {
                        case Condition::Op::Lt: k = Condition::Op::Gt; break;
                        case Condition::Op::Gt: k = Condition::Op::Lt; break;
                        case Condition::Op::Le: k = Condition::Op::Ge; break;
                        case Condition::Op::Ge: k = Condition::Op::Le; break;
                        default: break;                   // Eq/Ne symmetric
                    }
                    cc = -cc;
                }
                const unsigned r = atom_region(k, true, cc);
                if (r != 7u && r != 0u)
                    ctx.symbols[vs.first].push_back(region_constraint(r));
                break;
            }
        }
    };
    walk(cond);
    return ctx;
}

}  // namespace algebra::detail::simplify::assumptions

namespace algebra {

// Simplify under assumptions — WL parity: Simplify[expr, x > 0].
// Pipeline: context-free simplify → context rules (proved sign facts only)
// → context-free simplify. One context pass: the rules replace the
// sqrt/log argument, so no rewritten node re-matches (termination is
// trivial and the result is independent of pass order).
[[nodiscard]] inline auto simplify(std::unique_ptr<Expr> e,
                                   std::string_view assumptions)
    -> std::unique_ptr<Expr> {
    if (assumptions.empty()) return simplify(std::move(e));
    auto ctx = detail::simplify::assumptions::extract_context(
        *to_nnf(parse_condition(assumptions)));
    if (std::string err = ctx.validate(); !err.empty())
        throw std::runtime_error{"simplify: " + err};
    auto t = simplify(std::move(e));
    t = detail::elementary::context_rules_pass(std::move(t), ctx);
    return simplify(std::move(t));
}

}  // namespace algebra

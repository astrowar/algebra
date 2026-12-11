// ── Definitions for <algebra/simplify_context.hpp> (compiled once, not per TU)────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/simplify/simplify_context.hpp>
#include <algebra/parser/parser_condition.hpp>
#include <algebra/parser/parser.hpp>

#include <map>
#include <optional>
#include <string>
#include <string_view>

namespace algebra::detail::simplify::assumptions {

namespace {

// Comparison flip: order an atom as (var, const) by reversing the comparison when
// the variable landed on the right. Pure, so it is a function rather than a
// closure rebuilt per call.
auto flipped(Condition::Op k) -> Condition::Op {
    switch (k) {
        case Condition::Op::Lt: return Condition::Op::Gt;
        case Condition::Op::Gt: return Condition::Op::Lt;
        case Condition::Op::Le: return Condition::Op::Ge;
        case Condition::Op::Ge: return Condition::Op::Le;
        default: return k;
    }
}

// One side of a relational atom read as (variable name, negated?). Stateless.
auto side_of(const Expr& s) -> std::optional<std::pair<std::string, bool>> {
    if (s.op == Expr::Op::Variable)
        return std::pair{std::string(s.name()), false};
    if (s.op == Expr::Op::Neg && s.lhs && s.lhs->op == Expr::Op::Variable)
        return std::pair{std::string(s.lhs->name()), true};
    return std::nullopt;
}

}  // namespace

auto atom_region(Condition::Op cmp, bool var_first,
                 const NumValue& c) -> unsigned {
    constexpr unsigned NEG = 1u, ZERO = 2u, POS = 4u, ALL = 7u;
    // Order the atom as (var, const), then flip the comparison so the
    // variable's own sign is compared.
    auto k = var_first ? cmp : flipped(cmp);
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

auto region_constraint(unsigned r) -> Constraint {
    constexpr unsigned NEG = 1u, ZERO = 2u, POS = 4u;
    switch (r) {
        case POS:          return Constraint::Positive;
        case NEG:          return Constraint::Negative;
        case ZERO:         return Constraint::Zero;
        case ZERO | POS:   return Constraint::NonNegative;
        case NEG | ZERO:   return Constraint::NonPositive;
        case NEG | POS:    return Constraint::NonZero;
        default:           return Constraint::RealValued;
    }
}

namespace {

// Same reasoning as simplify_pi.cpp / simplify_combine_1.cpp: the walker is
// self-referential and its state is the context being built, so `std::function`
// bought nothing and cost an invoker + thunk + a heap allocation per node.
auto walk_condition(const Condition& c, EqualityContext& ctx) -> void {
    switch (c.op) {
        case Condition::Op::And:
            for (const auto& ch : c.children) walk_condition(*ch, ctx);
            break;
        case Condition::Op::Or:
        case Condition::Op::Not:
        case Condition::Op::True:
        case Condition::Op::False:
            break;  // no sound per-symbol sign extraction
        default: {
            // One side a (negated) variable, the other an exact constant.
            auto a = side_of(*c.lhs);
            auto b = side_of(*c.rhs);
            if (!a && !b) break;
            const bool var_first = static_cast<bool>(a);
            const auto& vs = var_first ? *a : *b;      // (name, negated)
            const Expr& kside = var_first ? *c.rhs : *c.lhs;
            if (kside.op != Expr::Op::Number) break;   // only var-vs-const
            NumValue cc = kside.num();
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
                ctx.symbols.add_constraint(vs.first,
                                           static_cast<unsigned>(region_constraint(r)));
            // Linear bound on (var + offset): x >= -1 ⇒ x + 1 is
            // NonNegative. Registered for every var-vs-const atom so
            // sign_of can use it on shifted sums.
            if (auto ci = cc.as_int()) {
                Constraint sf = Constraint::RealValued;
                switch (k) {
                    case Condition::Op::Gt: sf = Constraint::Positive; break;
                    case Condition::Op::Ge: sf = Constraint::NonNegative; break;
                    case Condition::Op::Lt: sf = Constraint::Negative; break;
                    case Condition::Op::Le: sf = Constraint::NonPositive; break;
                    case Condition::Op::Eq: sf = Constraint::Zero; break;
                    case Condition::Op::Ne: sf = Constraint::NonZero; break;
                    default: break;
                }
                if (sf != Constraint::RealValued)
                    ctx.shifted[vs.first]
                        .push_back(EqualityContext::ShiftedFact{-*ci, sf});
            }
            break;
        }
    }
}

}  // namespace

auto extract_context(const Condition& cond) -> EqualityContext {
    EqualityContext ctx;
    walk_condition(cond, ctx);
    return ctx;
}
}  // namespace algebra::detail::simplify::assumptions

namespace algebra {

auto simplify(UExpr e,
              std::string_view assumptions,
              std::string* err)
    -> UExpr {
    if (assumptions.empty()) return simplify(std::move(e));
    auto cond = parse_condition(assumptions, default_variable_names(),
                                 kMaxParseDepth, err);
    if (!cond) return nullptr;   // malformed assumption context
    auto ctx = detail::simplify::assumptions::extract_context(
        *to_nnf(std::move(cond)));
    if (std::string verr = ctx.validate(); !verr.empty()) {
        if (err) *err = "simplify: " + verr;
        return nullptr;
    }
    auto t = simplify(std::move(e));
    t = detail::elementary::context_rules_pass(std::move(t), ctx);
    return simplify(std::move(t));
}
}  // namespace algebra

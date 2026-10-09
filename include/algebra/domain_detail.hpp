#pragma once
// ── Domain — internal helpers ─────────────────────────────────────────────────
// Trivially-true guard detection (algebra::guard_trivially_true) plus the
// detail helpers: guard merging/simplification and single-symbol linear-form
// extraction. Split out of domain.hpp; requires the core types from
// <algebra/domain.hpp> (DomainGuard, DomainInfo, try_eval).
#include <algebra/domain_eval.hpp>
#include <algebra/expr.hpp>
#include <algebra/numeric.hpp>

#include <algorithm>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace algebra {
namespace detail {
namespace domain {
// A guard that holds at every point of the base domain, independent of any
// context facts (Phase 5). Such guards discharge domain obligations without
// context: they are mathematical identities over the reals, restricted to
// what the guard set can express.
[[nodiscard]] inline auto guard_trivially_true(const DomainGuard& g) -> bool {
    using E = Expr;
    const auto& a = *g.arg;
    switch (g.kind) {
        case GuardKind::NonNegative:
            // Even powers, principal roots, and absolute values are
            // nonnegative wherever defined.
            if (a.op == E::Op::Pow && a.rhs->op == E::Op::Number) {
                if (auto ex = try_eval(*a.rhs, {}))
                    if (ex->denominator() == 1 && static_cast<std::int64_t>(*ex) >= 2
                        && static_cast<std::int64_t>(*ex) % 2 == 0)
                        return true;
            }
            if (a.op == E::Op::Apply && a.args.size() == 1
                && (a.name == "sqrt" || a.name == "abs"))
                return true;
            return false;
        case GuardKind::Positive:
        case GuardKind::NonZero:
            // exp is strictly positive (hence nonzero) everywhere.
            return a.op == E::Op::Apply && a.args.size() == 1 && a.name == "exp";
    }
    return false;
}

inline auto merge_domain(DomainInfo& a, DomainInfo b) -> void {
    for (auto& g : b.guards) a.guards.push_back(std::move(g));
    if (b.unresolved) {
        if (a.unresolved && !a.unresolved_reason.empty()) a.unresolved_reason += "; ";
        a.unresolved_reason += b.unresolved_reason;
        a.unresolved = true;
    }
    a.empty_domain |= b.empty_domain;
}

// Drop constant-true guards; a constant-false guard means the expression is
// undefined everywhere (e.g. 1/0).
inline auto simplify_guards(DomainInfo& info) -> void {
    if (info.empty_domain) { info.guards.clear(); return; }
    std::vector<DomainGuard> kept;
    kept.reserve(info.guards.size());
    for (auto& g : info.guards) {
        if (auto c = try_eval(*g.arg, {})) {
            if (g.satisfied_at(/*v*/ {})) continue;          // constant-true → drop
            info.empty_domain = true;
            info.guards.clear();
            return;                                          // constant-false
        }
        kept.push_back(std::move(g));
    }
    info.guards = std::move(kept);
}

// e as a·sym + b (single-symbol linear form); nullopt if not linear.
struct LinearForm { Rational a; Rational b; std::string sym; };

[[nodiscard]] inline auto linear_form(const Expr& e) -> std::optional<LinearForm> {
    using E = Expr;
    switch (e.op) {
        case E::Op::Number:
            if (e.num.is_real()) return std::nullopt;
            return LinearForm{Rational{0}, e.num.to_rational(), {}};
        case E::Op::Variable: return LinearForm{Rational{1}, Rational{0}, e.name};
        case E::Op::Neg: {
            auto f = linear_form(*e.lhs);
            if (!f) return std::nullopt;
            f->a = -f->a; f->b = -f->b;
            return f;
        }
        case E::Op::Add:
        case E::Op::Sub: {
            auto l = linear_form(*e.lhs), r = linear_form(*e.rhs);
            if (!l || !r) return std::nullopt;
            if (!l->sym.empty() && !r->sym.empty() && l->sym != r->sym)
                return std::nullopt;
            Rational sign = e.op == E::Op::Add ? Rational{1} : Rational{-1};
            return LinearForm{l->a + sign * r->a, l->b + sign * r->b,
                              !l->sym.empty() ? l->sym : r->sym};
        }
        case E::Op::Mul: {
            if (auto lc = try_eval(*e.lhs, {})) {
                auto f = linear_form(*e.rhs);
                if (!f) return std::nullopt;
                f->a *= *lc; f->b *= *lc;
                return f;
            }
            if (auto rc = try_eval(*e.rhs, {})) {
                auto f = linear_form(*e.lhs);
                if (!f) return std::nullopt;
                f->a *= *rc; f->b *= *rc;
                return f;
            }
            return std::nullopt;
        }
        case E::Op::Div: {
            auto rc = try_eval(*e.rhs, {});
            if (!rc || *rc == Rational{0}) return std::nullopt;
            auto f = linear_form(*e.lhs);
            if (!f) return std::nullopt;
            f->a /= *rc; f->b /= *rc;
            return f;
        }
        case E::Op::Pow: {
            auto ex = try_eval(*e.rhs, {});
            if (ex && *ex == Rational{1}) return linear_form(*e.lhs);
            if (ex && *ex == Rational{0}) return LinearForm{Rational{0}, Rational{1}, {}};
            return std::nullopt;
        }
        case E::Op::Apply:
            return std::nullopt;
    }
    return std::nullopt;
}
}  // namespace domain
}  // namespace detail
} // namespace algebra

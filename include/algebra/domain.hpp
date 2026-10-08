#pragma once
// ── Domain analysis — Phase 2 ─────────────────────────────────────────────────
// Tracks the definedness conditions (guards) of an expression over the real
// base domain, and finds explicit domain witnesses: valuations where one
// expression is defined and the other is not.
//
//   Domain(x + y)     = Domain(x) ∩ Domain(y)
//   Domain(x / y)     = Domain(x) ∩ Domain(y) ∩ {y ≠ 0}
//   Domain(f(args))   = Domain(args) ∩ declared preconditions of f
//   Domain(x^n)       = n ∈ ℤ_{≥0}: total;  n ∈ ℤ_{<0}: {x ≠ 0};
//                       n ∉ ℤ: {x ≥ 0};  symbolic: unresolved
//
// Guards are *necessary* conditions for definedness: a violated guard proves
// undefinedness, so an explicit valuation violating a guard (while the other
// side stays defined) is a sound SameDomain NotEqual witness. Guard sets are
// incomplete in general (e.g. Domain(x^y) is not characterizable here) —
// uncharacterizable cases are marked `unresolved` and block Equal claims.
//
// Original-domain guards: analysis reads the tree as written, so every
// denominator/root/log constraint survives any later rewriting — the hole at
// x=1 in (x²-1)/(x-1) is a guard of the original expression, not of x+1.

#include <algebra/canonicalize.hpp>
#include <algebra/domain_coerce.hpp>

#include <algorithm>
#include <cstddef>
#include <functional>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

namespace algebra {

// ── Function semantics (domain part) ─────────────────────────────────────────

enum class ArgDomain { Any, NonNegative, Positive };

struct FunctionSemantics {
    bool pure = true;
    // Definedness requirement applied to every argument:
    //   sqrt → NonNegative, log → Positive, exp/sin/cos → Any
    ArgDomain arg_requirement = ArgDomain::Any;
};

using FunctionRegistry = std::map<std::string, FunctionSemantics>;

// ── Guards ────────────────────────────────────────────────────────────────────

enum class GuardKind { NonZero, NonNegative, Positive };

[[nodiscard]] inline auto to_string(GuardKind k) -> std::string_view {
    switch (k) {
        case GuardKind::NonZero:     return "!=0";
        case GuardKind::NonNegative: return ">=0";
        case GuardKind::Positive:    return ">0";
    }
    return "?";
}

// Exact rational valuation: symbol → value. Witnesses are mathematical
// (base-domain) objects, hence Rational regardless of the coefficient type N.
using Valuation = std::map<std::string, Rational>;

// Exact evaluation of a Rational expression at a valuation; nullopt when
// undefined (0-divisor), unbound, or beyond exact reach (Apply, non-integer
// or large exponents). Conservative by design.
[[nodiscard]] inline auto try_eval(const Expr<Rational>& e, const Valuation& vals)
    -> std::optional<Rational> {
    using E = Expr<Rational>;
    switch (e.op) {
        case E::Op::Number:   return e.value;
        case E::Op::Variable: {
            auto it = vals.find(e.name);
            if (it == vals.end()) return std::nullopt;
            return it->second;
        }
        case E::Op::Neg: {
            auto x = try_eval(*e.lhs, vals);
            return x ? std::optional{-(*x)} : std::nullopt;
        }
        case E::Op::Add: {
            auto x = try_eval(*e.lhs, vals), y = try_eval(*e.rhs, vals);
            return x && y ? std::optional{*x + *y} : std::nullopt;
        }
        case E::Op::Sub: {
            auto x = try_eval(*e.lhs, vals), y = try_eval(*e.rhs, vals);
            return x && y ? std::optional{*x - *y} : std::nullopt;
        }
        case E::Op::Mul: {
            auto x = try_eval(*e.lhs, vals), y = try_eval(*e.rhs, vals);
            return x && y ? std::optional{*x * *y} : std::nullopt;
        }
        case E::Op::Div: {
            auto x = try_eval(*e.lhs, vals), y = try_eval(*e.rhs, vals);
            if (!x || !y || *y == Rational{0}) return std::nullopt;
            return *x / *y;
        }
        case E::Op::Pow: {
            auto ex = try_eval(*e.rhs, vals);
            if (!ex || ex->denominator() != 1) return std::nullopt;
            auto k = static_cast<std::int64_t>(*ex);
            if (k < 0 || k > 32) return std::nullopt;
            auto b = try_eval(*e.lhs, vals);
            if (!b) return std::nullopt;
            Rational r{1};
            for (std::int64_t i = 0; i < k; ++i) r *= *b;
            return r;
        }
        case E::Op::Apply:
            return std::nullopt;   // no exact evaluation of functions
    }
    return std::nullopt;
}

// A definedness condition over an expression. Deep-copied (owns its tree).
struct DomainGuard {
    GuardKind kind;
    std::unique_ptr<Expr<Rational>> arg;

    DomainGuard() = default;
    DomainGuard(GuardKind k, std::unique_ptr<Expr<Rational>> a)
        : kind{k}, arg{std::move(a)} {}
    DomainGuard(const DomainGuard& o) : kind{o.kind}, arg{o.arg ? o.arg->clone() : nullptr} {}
    DomainGuard(DomainGuard&&) noexcept = default;
    auto operator=(const DomainGuard& o) -> DomainGuard& {
        kind = o.kind;
        arg = o.arg ? o.arg->clone() : nullptr;
        return *this;
    }
    auto operator=(DomainGuard&&) noexcept -> DomainGuard& = default;

    // Canonical multiset key: two guards are "the same" iff same kind and
    // structurally equal argument (injective S-expression key).
    [[nodiscard]] auto key() const -> std::string {
        return std::string(to_string(kind)) + ":" + detail::sort_key(*arg);
    }

    [[nodiscard]] auto print() const -> std::string {
        return arg->print() + " " + std::string(to_string(kind));
    }

    // The constraint holds at v (exact). Undefined argument ⇒ not satisfied.
    [[nodiscard]] auto satisfied_at(const Valuation& v) const -> bool {
        auto x = try_eval(*arg, v);
        if (!x) return false;
        switch (kind) {
            case GuardKind::NonZero:     return *x != Rational{0};
            case GuardKind::NonNegative: return *x >= Rational{0};
            case GuardKind::Positive:    return *x > Rational{0};
        }
        return false;
    }
};

// Conjunction of guards plus soundness flags.
struct DomainInfo {
    std::vector<DomainGuard> guards;
    bool unresolved = false;      // uncharacterizable (unregistered fn, x^y, ...)
    std::string unresolved_reason;
    bool empty_domain = false;    // a guard is violated at every valuation

    [[nodiscard]] auto is_total() const -> bool {
        return guards.empty() && !unresolved && !empty_domain;
    }

    // Canonical key for multiset-equivalence comparison.
    [[nodiscard]] auto key() const -> std::string {
        std::vector<std::string> keys;
        keys.reserve(guards.size());
        for (const auto& g : guards) keys.push_back(g.key());
        std::sort(keys.begin(), keys.end());
        std::string s;
        for (const auto& k : keys) s += k + ";";
        if (unresolved) s += "UNRESOLVED:" + unresolved_reason;
        if (empty_domain) s += "EMPTY";
        return s;
    }

    [[nodiscard]] auto describe() const -> std::string {
        if (empty_domain) return "undefined everywhere";
        if (guards.empty()) return "total";
        std::string s;
        for (const auto& g : guards) { if (!s.empty()) s += " and "; s += g.print(); }
        return s;
    }
};

namespace detail {

auto merge_domain(DomainInfo& a, DomainInfo b) -> void {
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

[[nodiscard]] inline auto linear_form(const Expr<Rational>& e) -> std::optional<LinearForm> {
    using E = Expr<Rational>;
    switch (e.op) {
        case E::Op::Number:   return LinearForm{Rational{0}, e.value, {}};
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

}  // namespace detail

// ── Domain analysis ───────────────────────────────────────────────────────────

[[nodiscard]] inline auto analyze_domain(const Expr<Rational>& e,
                                         const FunctionRegistry& registry) -> DomainInfo {
    using E = Expr<Rational>;
    switch (e.op) {
        case E::Op::Number:
        case E::Op::Variable:
            return {};
        case E::Op::Neg:
            return analyze_domain(*e.lhs, registry);
        case E::Op::Add:
        case E::Op::Sub:
        case E::Op::Mul: {
            auto info = analyze_domain(*e.lhs, registry);
            detail::merge_domain(info, analyze_domain(*e.rhs, registry));
            detail::simplify_guards(info);
            return info;
        }
        case E::Op::Div: {
            auto info = analyze_domain(*e.lhs, registry);
            detail::merge_domain(info, analyze_domain(*e.rhs, registry));
            info.guards.emplace_back(GuardKind::NonZero, e.rhs->clone());
            detail::simplify_guards(info);
            return info;
        }
        case E::Op::Pow: {
            auto info = analyze_domain(*e.lhs, registry);
            if (auto ex = try_eval(*e.rhs, {})) {
                if (ex->denominator() == 1) {
                    if (static_cast<std::int64_t>(*ex) < 0)
                        info.guards.emplace_back(GuardKind::NonZero, e.lhs->clone());
                    // exponent ≥ 0: total (evaluation convention 0^0 = 1)
                } else {
                    info.guards.emplace_back(GuardKind::NonNegative, e.lhs->clone());
                }
            } else {
                info.unresolved = true;
                info.unresolved_reason = "symbolic or non-numeric exponent";
            }
            detail::simplify_guards(info);
            return info;
        }
        case E::Op::Apply: {
            DomainInfo info;
            for (const auto& a : e.args)
                detail::merge_domain(info, analyze_domain(*a, registry));
            auto it = registry.find(e.name);
            if (it == registry.end()) {
                info.unresolved = true;
                info.unresolved_reason =
                    "function '" + e.name + "' has no registered domain semantics";
            } else if (it->second.arg_requirement != ArgDomain::Any) {
                auto kind = it->second.arg_requirement == ArgDomain::Positive
                    ? GuardKind::Positive : GuardKind::NonNegative;
                for (const auto& a : e.args) info.guards.emplace_back(kind, a->clone());
            }
            detail::simplify_guards(info);
            return info;
        }
    }
    return {};
}

template <Numeric N>
[[nodiscard]] auto analyze_domain(const Expr<N>& e,
                                  const FunctionRegistry& registry) -> DomainInfo {
    return analyze_domain(*coerce_to_rational(e), registry);
}

}  // namespace algebra

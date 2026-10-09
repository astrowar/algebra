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
//
// Split per concern (each header ≤ 200 lines):
//   domain_eval.hpp      try_eval — exact rational evaluation at a valuation
//   domain_detail.hpp    guard_trivially_true + detail helpers (merge/simplify/linear)
//   domain_analyze.hpp   analyze_domain — original-domain guard collection
#include <algebra/canonicalize.hpp>
#include <algebra/domain_coerce.hpp>

#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {

// ── Function semantics (domain part) ─────────────────────────────────────────

enum class ArgDomain {
    Any,          // no definedness requirement (total function)
    NonNegative,  // every argument must be >= 0 (sqrt)
    Positive,     // every argument must be > 0 (log)
    CosNonZero    // cos of every argument must be != 0 (tan)
};

struct FunctionSemantics {
    bool pure = true;
    // Definedness requirement applied to every argument.
    ArgDomain arg_requirement = ArgDomain::Any;
    // Registered but the real domain is not expressible with the current
    // guard set (e.g. asin/acos need -1 <= u <= 1). Domain analysis marks
    // such applications unresolved rather than assuming an unrestricted
    // domain (Phase 5, spec §5).
    bool uncharacterizable = false;
};

using FunctionRegistry = std::map<std::string, FunctionSemantics>;

// The standard elementary functions (Phase 5, spec §3/§5). Unknown names
// stay uninterpreted (unresolved) — registration is what makes a function
// understood.
[[nodiscard]] inline auto default_function_registry() -> FunctionRegistry {
    FunctionRegistry r;
    // Pure and total on the reals.
    for (const char* n : {"sin", "cos", "exp", "sinh", "cosh", "tanh",
                          "atan", "abs", "sign", "floor", "ceil"})
        r[n] = FunctionSemantics{};
    r["sqrt"] = FunctionSemantics{true, ArgDomain::NonNegative};
    r["log"]  = FunctionSemantics{true, ArgDomain::Positive};
    r["tan"]  = FunctionSemantics{true, ArgDomain::CosNonZero};
    // Interval domains not expressible with the current guard set:
    // characterizing them is deferred (spec §5), and deferring means
    // unresolved — never silently total.
    r["asin"] = FunctionSemantics{true, ArgDomain::Any, true};
    r["acos"] = FunctionSemantics{true, ArgDomain::Any, true};
    return r;
}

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

// Forward declaration: defined in <algebra/domain_eval.hpp> (included at the
// bottom of this header, after the types it documents).
namespace detail {
namespace domain {
[[nodiscard]] auto try_eval(const Expr& e, const Valuation& vals)
    -> std::optional<Rational>;
}  // namespace domain
}  // namespace detail

// A definedness condition over an expression. Deep-copied (owns its tree).
struct DomainGuard {
    GuardKind kind;
    std::unique_ptr<Expr> arg;

    DomainGuard() = default;
    DomainGuard(GuardKind k, std::unique_ptr<Expr> a)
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
        return std::string(to_string(kind)) + ":" + detail::canonicalize::sort_key(*arg);
    }

    [[nodiscard]] auto print() const -> std::string {
        return arg->print() + " " + std::string(to_string(kind));
    }

    // The constraint holds at v (exact). Undefined argument ⇒ not satisfied.
    [[nodiscard]] auto satisfied_at(const Valuation& v) const -> bool {
        auto x = detail::domain::try_eval(*arg, v);
        if (!x) return false;
        switch (kind) {
            case GuardKind::NonZero:     return *x != Rational{0};
            case GuardKind::NonNegative: return *x >= Rational{0};
            case GuardKind::Positive:    return *x > Rational{0};
        }
        return false;
    }

    // Decisive violation: the argument evaluates exactly at v AND the value
    // violates the guard. This is the only basis on which a domain witness
    // may call a side "undefined" — an inexact argument (e.g. cos(x) at
    // x = 1) yields no verdict, so `!satisfied_at` alone would turn
    // "unproven" into "undefined" (a false NotEqual).
    [[nodiscard]] auto decisively_violated_at(const Valuation& v) const -> bool {
        auto x = detail::domain::try_eval(*arg, v);
        if (!x) return false;
        switch (kind) {
            case GuardKind::NonZero:     return *x == Rational{0};
            case GuardKind::NonNegative: return *x < Rational{0};
            case GuardKind::Positive:    return *x <= Rational{0};
        }
        return false;
    }
};

namespace detail {
namespace domain {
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
}  // namespace domain
}  // namespace detail

// Core types above; try_eval, the detail helpers, guard_trivially_true,
// and analyze_domain live in the split headers included below.
} // namespace algebra

#include <algebra/domain_eval.hpp>
#include <algebra/domain_detail.hpp>
#include <algebra/domain_analyze.hpp>

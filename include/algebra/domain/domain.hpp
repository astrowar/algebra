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
#include <algebra/expr/expr.hpp>
#include <algebra/expr/symbol_store.hpp>

#include <algebra/numeric/numeric.hpp>

#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// Forward declaration only: DomainGuard::key() needs ONE internal helper;
// the private header itself stays a .cpp-only dependency (house rule).
namespace algebra::detail::canonicalize { auto sort_key(const Expr&) -> std::string; }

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
[[nodiscard]] auto default_function_registry() -> FunctionRegistry;

// ── Guards ────────────────────────────────────────────────────────────────────

enum class GuardKind { NonZero, NonNegative, Positive };

[[nodiscard]] auto to_string(GuardKind k) -> std::string_view;

// Exact rational valuation: symbol → value. Witnesses are mathematical
// (base-domain) objects, hence Rational regardless of the coefficient type N.
// Exact values keyed by SYMBOL IDENTITY, never by printed name: names are
// presentation (P4), ids are identity, and a string-keyed map drags tree
// instantiations into every evaluating TU. Names enter at the edge via
// intern_name() — same content, same id.
using Valuation = std::map<SymbolId, Rational>;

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
    UExpr arg;

    DomainGuard() = default;
    DomainGuard(GuardKind k, UExpr a)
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
    // Bodies live in src/domain/domain_detail.cpp (one TU, not per includer;
    // the inline forms dragged string machinery into every domain user —
    // TODO_PRIORITARIO.md P4 dedupe).
    // NOTE: this TEXT form survives only as an input to the context fingerprint
    // (EqualityContext::id(), src/equality/equality_types_1.cpp). Every LOGICAL
    // comparison goes through same_guard below — prose never decides anything.
    [[nodiscard]] auto key() const -> std::string;

    [[nodiscard]] auto print() const -> std::string;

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

// Guard identity WITHOUT text (TODO_PRIORITARIO.md P4): same kind AND same
// canonical argument. This is what `a.key() == b.key()` was trying to say —
// comparing rendered prose — said now directly:
//   - fast path: structurally_equal (no allocation);
//   - fallback: canonicalize both sides and compare canonically.
// Body in src/domain/domain_detail.cpp.
[[nodiscard]] auto same_guard(const DomainGuard& a, const DomainGuard& b) -> bool;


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
    [[nodiscard]] auto key() const -> std::string;


    [[nodiscard]] auto describe() const -> std::string;
};
// Multiset identity WITHOUT text (body in src/domain/domain_detail.cpp — one TU,
// not per includer): guards match pairwise, order-free, and soundness flags agree.
// Compares the `unresolved` FLAG, never `unresolved_reason`: prose must not decide
// whether two domains are equivalent (P5).
[[nodiscard]] auto same_domain(const DomainInfo& a, const DomainInfo& b) -> bool;


}  // namespace domain
}  // namespace detail

// Core types above; try_eval, the detail helpers, guard_trivially_true,
// and analyze_domain live in the split headers included below.
} // namespace algebra

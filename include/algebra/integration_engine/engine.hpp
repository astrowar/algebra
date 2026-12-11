#pragma once
// ── Integration Engine v2 (follows Integration_v2.md) ─────────────────────────
// A size-optimised symbolic integration engine.
//
// The doc's IntegrationStrategy (§17) is a class with VIRTUAL canApply/apply.
// Virtual dispatch costs a vtable per strategy class plus RTTI — the opposite of
// a small binary. Here the same idea is a plain FUNCTION POINTER ("manual
// vtable"): no per-class vtable, no RTTI, no std::function (type-erasure would
// add ~32 B per callback and code bloat). canApply is folded into apply — a
// strategy returns nullptr when it does not match — so each strategy is ONE
// callback. The engine is then an iterative first-success fold over a compact
// strategy table (the first_of combinator, §13.2); the recursion lives in the
// strategies themselves (linearity, by parts), which call back into the engine
// for their sub-integrals.
//
// Size discipline: function pointers (not virtual/std::function), small reused
// combinators, no std::map/std::set, no exceptions on the hot path, exact
// leaves only. This module is a leaf (nothing else calls it) and is gated like
// the rest of integration, so -D…=OFF drops it entirely.
//
#include <algebra/expr/expr.hpp>

#include <string_view>

namespace algebra::engine {

// ── Result (doc §13.3), compact ───────────────────────────────────────────────
enum class Status : unsigned char {
    Success,        // an antiderivative was produced
    Unevaluated,    // no strategy applied; the integrand is preserved
    Unsupported,    // a subexpression is outside the supported fragment
    ResourceLimit,  // the firing budget was exhausted (NOT a non-elementary claim)
};

struct Result {
    Status status = Status::Unevaluated;
    UExpr  antiderivative;    // owned; null unless Success
    bool   verified = false;  // dF/dx was checked against the integrand (§14)
    int    firings = 0;       // strategy callbacks invoked (budget accounting)
};

// ── Shared engine state (§12 safeguards) ──────────────────────────────────────
struct Context {
    std::string_view var;     // the integration variable (presentation/boundary text)
    // The SAME variable as an identity, resolved once (P4). Every coefficient-map query
    // in the engine asks `var_sym()` instead of handing text down: the maps are keyed by
    // SymbolId, so decoding per node would be both slower and easier to get wrong.
    [[nodiscard]] auto var_sym() const -> SymbolId {
        if (var_id == kNoSymbol && !var.empty())
            var_id = find_symbol(var);
        return var_id;
    }
    int  budget = 256;        // remaining strategy firings (bounds the search). Measured: a
                              // recursive by-parts like ∫x³cos(x) needs ~100+ (each rejected
                              // strategy still pays one), so 64 aborted textbook cases with
                              // ResourceLimit — an honest-but-wrong refusal. Callers may still
                              // pass a smaller budget explicitly (IE-17 does); the ceiling only
                              // bounds runaway searches (§12), it is not a correctness knob.
    bool ran_out = false;     // set when the budget hit zero during the run
private:
    mutable SymbolId var_id = kNoSymbol;   // cache above; recomputed only while unresolved
};

// ── A strategy is a CALLBACK: a plain function pointer ────────────────────────
// Recognises the integrand's shape and returns the antiderivative, or nullptr
// when it does not apply / fails. canApply is folded in (one pointer, no vtable).
// A recursive strategy calls solve() for its sub-integrals.
using Strategy = UExpr (*)(const Expr& integrand, Context& ctx);

// ── Public entry point ────────────────────────────────────────────────────────
// Integrate `integrand` with respect to `variable`. Runs the first_of combinator
// over the strategy table, verifies by differentiation (§14), returns a Result.
// `budget` bounds the strategy firings (combinatorial-explosion safeguard).
[[nodiscard]] auto integrate(const Expr& integrand, std::string_view variable,
                             int budget = 256) -> Result;

} // namespace algebra::engine
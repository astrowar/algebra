#pragma once
// ── Solve result vocabulary — PUBLIC contract ─────────────────────────────────
// Promoted out of solve_detail.hpp (TODO_PRIORITARIO.md P1/P2): solve() RETURNS
// these types, so they are the API surface, not implementation detail. The
// solving machinery stays private; the result does not.
#include <algebra/solve/root_store.hpp>

#include <cstddef>
#include <string_view>
#include <utility>

namespace algebra {

// ── Result ────────────────────────────────────────────────────────────────────

enum class SolveStatus { Finite, All, None, Partial, Unknown };

// The solving method as CODE, never prose: diagnostics are enums, and display
// names are the reporting layer's job (to_string below is the name table).
enum class SolveMethod {
    Unknown,               // not determined yet
    Identity,              // equation holds/fails identically
    Constant,              // no variable involved
    NotPolynomial,         // outside the polynomial family
    Linear,
    Quadratic,             // exact quadratic formula
    QuadraticSymbolic,     // symbolic coefficients reached the quadratic tier
    DegenerateQuadratic,   // leading coefficient vanished (a = 0)
    QuadraticIrrational,   // irrational roots (numeric form)
    RationalRoot,          // found by the rational-root theorem
    NoRationalRoots,       // searched, nothing found
    SymbolicCoefficients,  // no parametric formula available
    BeyondCardanoFerrari,  // real coefficients, degree past the closed forms
    CoefficientOverflow,   // coefficients cannot scale into int64
    Cubic,                 // Cardano
    DegenerateCubic,       // a = 0 or overflow fallback
    Quartic,               // Ferrari
    DegenerateQuartic,     // a = 0 or overflow fallback
    ContentGcdDividedOut,  // content GCD divided out; roots assume content != 0
};

#ifdef ALGEBRA_NO_REPORT
inline auto to_string(SolveMethod) -> std::string_view { return {}; }
#else
// Display name of a method code — reporting layer only; never parsed back.
[[nodiscard]] auto to_string(SolveMethod m) -> std::string_view;
#endif

// Roots cross the boundary as POINTER + LEN — no container is part of the API.
// The machinery lives in root_store.hpp: one fixed-array backend, ours (no
// external library; see TODO_PRIORITARIO.md P3).
struct SolveResult {
    SolveStatus                        status = SolveStatus::Unknown;
    SolveMethod                        method = SolveMethod::Unknown;

    [[nodiscard]] auto root_count() const noexcept -> std::size_t { return roots_.count(); }
    [[nodiscard]] auto roots_refused() const noexcept -> bool { return roots_.refused(); }

    // Borrowed access (indexing contract: i < root_count()).
    [[nodiscard]] auto root_at(std::size_t i) const noexcept -> const Expr* { return roots_.at(i); }
    [[nodiscard]] auto root_at(std::size_t i) noexcept -> Expr* { return roots_.at(i); }

    // Producer-side intake: refuses (flagged via roots_refused) when full.
    auto add_root(UExpr e) -> bool { return roots_.add(std::move(e)); }

    // Release slot i to the caller (result-to-result merges), order preserved.
    auto take_root(std::size_t i) -> UExpr { return roots_.take(i); }

    [[nodiscard]] auto solved() const -> bool {
        return status != SolveStatus::Unknown;
    }

private:
    detail::solve::RootStore roots_;
};
}  // namespace algebra

#pragma once
// ── Equation solver — internal machinery ──────────────────────────────────────
// SolveResult + term classification (via matching) used by solve(). Split per
// concern (each header ≤ 200 lines); the per-degree solvers live in
// <algebra/solve_solvers.hpp>. Internal: include <algebra/solve.hpp>.
//
#include <algebra/parser/parser.hpp>

#include <cassert>

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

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

// Root-store bound DERIVED from the solver's own policy, not guessed: the
// rational-root search caps at 100 attempts (one root per accepted division),
// and a residual quadratic/cubic/quartic factor adds at most 3 — 104 is the
// mathematical ceiling; 128 keeps margin. Beyond it roots are REFUSED and
// flagged (roots_refused), never dropped silently.
inline constexpr std::size_t kMaxRootStore = 128;

// Roots live in bounded inline storage and cross the boundary as POINTER + LEN:
// no container is part of the API, and solving allocates nothing on the heap.
struct SolveResult {
    SolveStatus                        status = SolveStatus::Unknown;
    SolveMethod                        method = SolveMethod::Unknown;
    bool                               roots_refused = false;   // store filled

    [[nodiscard]] auto root_count() const noexcept -> std::size_t { return n_roots_; }

    // Borrowed access (indexing contract: i < root_count(), asserted).
    [[nodiscard]] auto root_at(std::size_t i) const noexcept -> const Expr* {
        assert(i < n_roots_);
        return roots_[i].get();
    }
    [[nodiscard]] auto root_at(std::size_t i) noexcept -> Expr* {
        assert(i < n_roots_);
        return roots_[i].get();
    }

    // Producer-side intake: moves one root in; refuses (flagged) when full.
    auto add_root(UExpr e) -> bool {
        if (n_roots_ == kMaxRootStore) { roots_refused = true; return false; }
        roots_[n_roots_] = std::move(e);
        ++n_roots_;
        return true;
    }

    // Release slot i to the caller (result-to-result merges), order preserved.
    auto take_root(std::size_t i) -> UExpr {
        assert(i < n_roots_);
        UExpr out = std::move(roots_[i]);
        for (std::size_t k = i + 1; k < n_roots_; ++k) roots_[k - 1] = std::move(roots_[k]);
        --n_roots_;
        return out;
    }

    [[nodiscard]] auto solved() const -> bool {
        return status != SolveStatus::Unknown;
    }

private:
    std::unique_ptr<Expr> roots_[kMaxRootStore];
    std::size_t           n_roots_ = 0;
};

// ── Term classification via matching ──────────────────────────────────────────

namespace detail {
namespace solve {

// Extract the bound sub-expression as a cloned Expr (symbolic coefficient).
[[nodiscard]] auto binding_as_expr(const Expr& e)
    -> std::optional<UExpr>;

// Extract a NumValue from an Expr if it is a Number leaf.
[[nodiscard]] auto expr_as_num(const Expr& e) -> std::optional<NumValue>;

// Classify a single term by inspecting the expression tree directly.
// Returns (coefficient expression, degree).
//
//   1. a * x^n  → coeff = a, degree = n   (n >= 2)
//   2. x^n      → coeff = 1, degree = n   (n >= 2)
//   3. a * x    → coeff = a, degree = 1
//   4. x        → coeff = 1, degree = 1
//   5. a        → coeff = a, degree = 0
//
// Handles Mul operands in any order (simplify may reorder them).
struct TermInfo {
    UExpr coeff;
    // int64, the width the tree stores exponents at. This field indexes the
    // dense coefficient vector built below; read as an `int` it wrapped (an
    // exponent of 2^31 came back negative) and the vector was indexed out of
    // range — a segfault reachable from solve(x^2147483648).
    std::int64_t degree = 0;
};

// Ceiling on the degree solve() will accept, stated once. solve() represents a
// polynomial as a dense coefficient vector [c_0 .. c_n], so its ceiling is a
// memory bound rather than a mathematical one; above it the input is refused
// (reported as "not polynomial") instead of allocated.
inline constexpr std::int64_t kMaxSolveDegree = 4096;

[[nodiscard]] auto classify_term(const Expr& term, std::string_view var)
    -> std::optional<TermInfo>;

// Walk the Add tree (any associativity) and extract all (coeff, degree) pairs.
auto walk_add_tree(const Expr& node, std::string_view var,
                   std::vector<TermInfo>& out) -> bool;

// ── Polynomial coefficient extraction ─────────────────────────────────────────

// Returns [c_0, c_1, ..., c_n] where c_i is the coefficient of x^i as an
// Expr. Returns nullopt when the input is not a univariate polynomial in `var`
// or its degree exceeds kMaxSolveDegree (the no-exceptions stand-in for the
// old throw; callers report "not polynomial").
[[nodiscard]] auto polynomial_coefficients(UExpr expr,
                                           std::string_view var)
    -> std::optional<std::vector<UExpr>>;

// ── Multi-variable linear term classification ─────────────────────────────────

struct LinearTerm {
    UExpr coeff;
    std::string var;  // empty = constant
};

[[nodiscard]] auto classify_linear_term(const Expr& term,
                                        const std::vector<std::string>& vars)
    -> std::optional<LinearTerm>;

auto walk_linear_add_tree(const Expr& node,
                          const std::vector<std::string>& vars,
                          std::vector<LinearTerm>& out) -> bool;

// ── Linear equation extraction ────────────────────────────────────────────────

struct LinearEq {
    std::map<std::string, UExpr> coeffs;
    UExpr constant;
};

[[nodiscard]] auto extract_linear_eq(const Expr& expr,
                                     const std::vector<std::string>& vars)
    -> LinearEq;

}  // namespace solve
}  // namespace detail
}  // namespace algebra

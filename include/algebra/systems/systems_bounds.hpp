#pragma once
// ── Diophantine systems — box derivation (Phase 7, internal) ───────────────────
// Exact box (interval) reasoning over the integer variables. A box is only
// ever SHRNK by sound rules:
//   • inequality atoms on a single variable (sign facts, linear bounds)
//   • equation atoms via the dominant-monomial rule: a v^e = −R, where R's
//     bounds are computed exactly from the OTHER variables' current boxes;
//     every monomial of R must involve only already-boxed variables.
// The derivation runs to a fixpoint (boxes only shrink ⇒ it terminates).
// An overflow or an uncomputable bound widens to ±∞ — never to a wrong value.
#include <algebra/polynomial/polynomial.hpp>   // CoefficientMap + overflow-checked arithmetic
#include <algebra/systems/systems.hpp>

#include <cstdint>
#include <map>
#include <optional>

// Forward declarations only: Range's inline arithmetic needs TWO overflow-safe
// Rational helpers that live in the private polynomial layer. The contract stays
// exact; the private header remains a .cpp-only dependency (house rule).
namespace algebra::detail::polynomial {
[[nodiscard]] auto safe_mul(const Rational& a, const Rational& b)
    -> std::optional<Rational>;
[[nodiscard]] auto safe_add(const Rational& a, const Rational& b)
    -> std::optional<Rational>;
}  // namespace algebra::detail::polynomial

namespace algebra {
namespace detail {
namespace systems {

// ── Exact range with ±∞ ends ───────────────────────────────────────────────────

// DADO PURO ("Dados != Função", 2026-12-11): extremos e flags, nada mais. A aritmética é
// função livre do módulo — definida em src/core/systems/systems_range.cpp — porque corpo em
// header é cobrado POR TU e o alvo é flash limitado (ROM primeiro; lentidão se paga com bytes).
struct Range {
    bool     lo_inf = false;   // lower end = −∞
    bool     hi_inf = false;   // upper end = +∞
    Rational lo{0}, hi{0};     // meaningful ends
};

[[nodiscard]] auto range_all() -> Range;
[[nodiscard]] auto range_point(Rational v) -> Range;
[[nodiscard]] auto range_empty(const Range& r) -> bool;
// Sum/product of ranges (endpoint-wise; infinities propagate). The product assumes
// nonnegative factors — the caller guarantees it by working with power ranges (≥ 0).
[[nodiscard]] auto range_add(const Range& a, const Range& b) -> Range;
[[nodiscard]] auto range_mul(const Range& a, const Range& b) -> Range;
// Scale by an exact coefficient (a negative c flips the ends).
[[nodiscard]] auto range_scale(const Range& r, const Rational& c) -> Range;
// −R: reflete os extremos (isolar v^e = −R/a).
[[nodiscard]] auto range_neg(const Range& x) -> Range;

// ── Box: mesma política (dado em systems.hpp, funções aqui) ───────────────────────────
[[nodiscard]] auto box_finite(const Box& b) -> bool;
[[nodiscard]] auto box_is_empty(const Box& b) -> bool;
[[nodiscard]] auto box_size(const Box& b) -> std::optional<std::int64_t>;
void box_refine(Box& b, std::optional<std::int64_t> nlo, std::optional<std::int64_t> nhi);
[[nodiscard]] auto box_contains(const Box& b, std::int64_t v) -> bool;
[[nodiscard]] auto box_eq(const Box& a, const Box& b) -> bool;
// ── Exact integer power / root ────────────────────────────────────────────────

// w^e for w, e ≥ 0 integers; nullopt on int64 overflow (caller widens to ∞).
[[nodiscard]] auto ipow(std::int64_t w, std::int64_t e)
    -> std::optional<Rational>;

// Largest k ≥ 0 with k^e ≤ n (n ≥ 0); nullopt on overflow.
[[nodiscard]] auto iroot_floor(std::int64_t n, std::int64_t e)
    -> std::optional<std::int64_t>;

// Smallest k ≥ 0 with k^e ≥ n (n ≥ 0); nullopt on overflow.
[[nodiscard]] auto iroot_ceil(std::int64_t n, std::int64_t e)
    -> std::optional<std::int64_t>;

// Floor of an exact rational (round toward −∞).
[[nodiscard]] auto rfloor(const Rational& n) -> std::int64_t;
// Ceiling of an exact rational.
[[nodiscard]] auto rceil(const Rational& n) -> std::int64_t;

// Largest integer k with k^e ≤ n (exact rational n); nullopt when unbounded
// or not representable. For even e, n must be ≥ 0 (else nullopt).
[[nodiscard]] auto floor_root(const Rational& n, std::int64_t e)
    -> std::optional<std::int64_t>;

// Smallest integer k with k^e ≥ n (exact rational n); symmetric above.
[[nodiscard]] auto ceil_root(const Rational& n, std::int64_t e)
    -> std::optional<std::int64_t>;

// ── Monomial ranges ─────────────────────────────────────────────────────────────

// The range of w^e (e ≥ 1) over the box of w; ±∞ when not derivable.
// Even e: w^e ≥ 0; odd e: sign follows w.
[[nodiscard]] auto power_range(const Box& b, std::int64_t e) -> Range;

// Range of the monomial c · ∏ w^e over the current boxes.
[[nodiscard]] auto monomial_range(const polynomial::Monomial& mon,
                                  const Rational& c,
                                  const std::map<std::string, Box>& boxes)
    -> Range;

// Sum the per-monomial ranges of a coefficient map.
[[nodiscard]] auto map_range(const polynomial::CoefficientMap& m,
                             const std::map<std::string, Box>& boxes)
    -> Range;

// ── Box refinement from one atom ──────────────────────────────────────────────

struct Refine {
    Box box;                // candidate refinement of the target variable
    bool infeasible = false;
    bool derived = false;
};

// Equation atom: P = Σ m = 0. Take the dominant pure-power monomial
// a·v^e (highest v-exponent, no other variable); the remaining monomials R
// must involve only already-boxed variables. Then v^e = −R/a and exact roots
// of the resulting interval give a (possibly empty) refinement.
[[nodiscard]] auto refine_from_equation(const Atom& a, const std::string& v,
                                        const std::map<std::string, Box>& boxes)
    -> Refine;

// Inequality atom: P cmp 0 where P = Σ m over a single variable v.
//   • sign facts on a pure monomial  c·v^e  (v > 0, 2y^3 ≥ 0, …)
//   • linear bounds on  c·v + d        (x + 5 ≤ 0 → x ≤ −5)
// Anything richer is left to the search's leaf evaluation (no bound derived).
[[nodiscard]] auto refine_from_inequality(const Atom& a, const std::string& v,
                                          const std::map<std::string, Box>& boxes)
    -> Refine;

}  // namespace systems
}  // namespace detail
} // namespace algebra

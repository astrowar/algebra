// ── Definitions for <algebra/solve_solvers.hpp> — Cardano & Ferrari ─────────
// Numeric real-root solvers for cubic and quartic polynomials, used by
// solve_higher() when the rational-root search leaves an irreducible factor
// of degree 3 or 4 (TODO_CAPACIDAD.md §2).
//
// Cubic: depressed form t³ + p t + q with Cardano's discriminant
//   Δ = (q/2)² + (p/3)³
//   Δ > 0  → one real root (u + v, cube roots)
//   Δ < 0  → three real roots (casus irreducibilis, trigonometric form)
//   Δ = 0  → repeated roots (closed rational formulas)
// Quartic: Ferrari. Depress x = t − b/4a, then split into two quadratics via
// the resolvent cubic 8λ³ − 4pλ² − 8rλ + (4pr − q²) = 0 (solved with the
// cubic solver below). Biquadratic (q = 0) is a quadratic in t².
//
// Roots are computed in double precision (the library's Real leaf), then
// snapped to exact integers when they land on one within tolerance — the same
// contract as solve_quadratic_numeric for exact inputs.
#include <algebra/core/text_sink.hpp>
#include <algebra/solve/solve_solvers.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <string>
#include <vector>

namespace algebra::detail::solve {
namespace {

// ── Core numeric root finders (double coefficients, monic-normalized) ───────

// Real roots of the monic-normalized cubic x³ + b x² + c x + d (a folded in).
auto cubic_real_roots(double a, double b, double c, double d)
    -> std::vector<double> {
    b /= a; c /= a; d /= a;
    const double shift = -b / 3.0;
    // Depressed: t³ + p t + q with t = x − shift.
    const double p = c - b * b / 3.0;
    const double q = 2.0 * b * b * b / 27.0 - b * c / 3.0 + d;
    const double disc = (q / 2.0) * (q / 2.0) + (p / 3.0) * (p / 3.0) * (p / 3.0);
    constexpr double tol = 1e-12;

    std::vector<double> roots;
    if (std::abs(disc) <= tol && std::abs(p) <= tol && std::abs(q) <= tol) {
        roots.push_back(shift);  // triple root
    } else if (disc > tol) {
        const double sq = std::sqrt(disc);
        const double u = std::cbrt(-q / 2.0 + sq);
        const double v = std::cbrt(-q / 2.0 - sq);
        roots.push_back(u + v + shift);  // one real root
    } else if (disc < -tol) {
        // Three real roots (casus irreducibilis): trigonometric form.
        const double m = 2.0 * std::sqrt(-p / 3.0);
        double arg = (3.0 * q) / (2.0 * p) * std::sqrt(-3.0 / p);
        arg = std::clamp(arg, -1.0, 1.0);
        const double phi = std::acos(arg) / 3.0;
        for (int k = 0; k < 3; ++k)
            roots.push_back(m * std::cos(phi - 2.0 * std::numbers::pi_v<double> * k / 3.0)
                            + shift);
    } else {
        // disc == 0 with not-all-zero p, q: one simple + one double root.
        roots.push_back(3.0 * q / p + shift);
        roots.push_back(-3.0 * q / (2.0 * p) + shift);
    }
    return roots;
}

// Real roots of a*x⁴ + b*x³ + c*x² + d*x + e (Ferrari).
auto quartic_real_roots(double a, double b, double c, double d, double e)
    -> std::vector<double> {
    b /= a; c /= a; d /= a; e /= a;
    const double s = b / 4.0;  // x = t − s depresses the quartic

    // Depressed: t⁴ + p t² + q t + r  (canonical Ferrari coefficients,
    // monic-normalized: p = c − 3b²/8, q = d − bc/2 + b³/8,
    // r = e − bd/4 + b²c/16 − 3b⁴/256, with x = t − b/4).
    const double p = c - 3.0 * b * b / 8.0;
    const double q = d - b * c / 2.0 + b * b * b / 8.0;
    const double r = e - b * d / 4.0 + b * b * c / 16.0
                   - 3.0 * b * b * b * b / 256.0;

    auto quad_real = [](double qa, double qb, double qc) -> std::vector<double> {
        const double dd = qb * qb - 4.0 * qa * qc;
        std::vector<double> out;
        if (dd < 0.0) return out;
        const double sq = std::sqrt(dd);
        out.push_back((-qb + sq) / (2.0 * qa));
        if (std::abs(sq) > 1e-14) out.push_back((-qb - sq) / (2.0 * qa));
        return out;
    };

    std::vector<double> ts;
    if (std::abs(q) < 1e-14) {
        // Biquadratic: quadratic in t².
        for (double u : quad_real(1.0, p, r))
            if (u >= 0.0) {
                ts.push_back(std::sqrt(u));
                if (u > 0.0) ts.push_back(-std::sqrt(u));
            }
    } else {
        // Resolvent cubic in λ: 8λ³ − 4pλ² − 8rλ + (4pr − q²) = 0.
        for (double lam : cubic_real_roots(8.0, -4.0 * p, -8.0 * r,
                                           4.0 * p * r - q * q)) {
            const double w = 2.0 * lam - p;
            if (w <= 1e-14) continue;  // need a positive square factor
            const double m = q / (2.0 * w);
            const double k = std::sqrt(w);
            // (t² + λ)² = w (t − m)²  →  t² ∓ k t + (λ ± k m) = 0
            for (double t : quad_real(1.0, -k, lam + k * m)) ts.push_back(t);
            for (double t : quad_real(1.0,  k, lam - k * m)) ts.push_back(t);
        }
    }

    std::vector<double> roots;
    for (double t : ts) roots.push_back(t - s);
    // Refine each root by a few Newton steps against the ORIGINAL polynomial
    // (kills the double-root error blow-up of the Ferrari splitting).
    const auto pval = [&](double x) -> double {
        return (((a * x + b) * x + c) * x + d) * x + e;
    };
    const auto pder = [&](double x) -> double {
        return ((4.0 * a * x + 3.0 * b) * x + 2.0 * c) * x + d;
    };
    for (auto& x : roots) {
        for (int it = 0; it < 3; ++it) {
            const double f = pval(x), df = pder(x);
            if (df == 0.0) break;
            x -= f / df;
        }
    }
    return roots;
}

// Deduplicate roots within a relative tolerance and sort ascending.
// Ties are merged with an absolute floor of 1e-6 so that near-double roots
// (e.g. 1 ± 1e-8 around a double root) do not survive as distinct entries.
auto dedupe_sort(std::vector<double> roots) -> std::vector<double> {
    std::sort(roots.begin(), roots.end());
    std::vector<double> out;
    for (double x : roots) {
        if (!out.empty()) {
            const double gap = std::abs(x - out.back());
            const double rel = 1e-9 * std::max(1.0, std::abs(x));
            if (gap <= std::max(rel, 1e-6)) continue;  // duplicate
        }
        out.push_back(x);
    }
    return out;
}

// Snap a double root to an exact integer when it lands on one; report as
// integer or 12-digit decimal (same contract as solve_quadratic_numeric).
auto append_root(SolveResult& r, double x) -> void {
    const double near = std::round(x);
    if (std::abs(x - near) <= 1e-9 * std::max(1.0, std::abs(x))) {
        r.expr_roots.push_back(Expr::number(NumValue{std::int64_t{static_cast<std::int64_t>(near)}}));
        r.roots.push_back(std::to_string(static_cast<std::int64_t>(near)));
    } else {
        char b[48];
        const std::size_t n = detail::text::format_real(x, 12, b, sizeof b);
        (void)n;  // NUL-terminated buffer is the contract
        r.roots.push_back(b);
        r.expr_roots.push_back(Expr::number(NumValue{x}));
    }
}

}  // namespace

auto solve_cubic_numeric(NumValue a, NumValue b, NumValue c, NumValue d)
    -> SolveResult {
    if (a == NumValue{std::int64_t{0}} || !a.ok() || !b.ok() || !c.ok() || !d.ok()) {
        SolveResult r;
        r.status = SolveStatus::Unknown;
        r.method = "degenerate cubic (a = 0 or overflow)";
        return r;
    }
    auto roots = dedupe_sort(cubic_real_roots(a.to_real(), b.to_real(),
                                              c.to_real(), d.to_real()));
    SolveResult r;
    r.method = "cubic (cardano)";
    if (roots.empty()) {
        r.status = SolveStatus::None;
        r.roots.push_back("no real roots");
        return r;
    }
    for (double x : roots) append_root(r, x);
    r.status = SolveStatus::Finite;
    return r;
}

auto solve_quartic_numeric(NumValue a, NumValue b, NumValue c, NumValue d,
                           NumValue e) -> SolveResult {
    if (a == NumValue{std::int64_t{0}} || !a.ok() || !b.ok() || !c.ok()
        || !d.ok() || !e.ok()) {
        SolveResult r;
        r.status = SolveStatus::Unknown;
        r.method = "degenerate quartic (a = 0 or overflow)";
        return r;
    }
    auto roots = dedupe_sort(quartic_real_roots(a.to_real(), b.to_real(),
                                                c.to_real(), d.to_real(),
                                                e.to_real()));
    SolveResult r;
    r.method = "quartic (ferrari)";
    if (roots.empty()) {
        r.status = SolveStatus::None;
        r.roots.push_back("no real roots");
        return r;
    }
    for (double x : roots) append_root(r, x);
    r.status = SolveStatus::Finite;
    return r;
}

}  // namespace algebra::detail::solve
// ── Definitions for <algebra/factor.hpp> (compiled once, not per TU)──────────────────
//
// factor() produces a *verified* factorization: it emits c · ∏ p_i^e_i where the
// p_i are distinct and the product, re-extracted to a coefficient map, is exactly
// the input. Every decomposition branch (difference of squares, perfect square,
// rational roots) is gated by that check, so a heuristic that does not actually
// factor the input simply does not fire and the input comes back unchanged. This
// is the same "soundness gate" the multivariate GCD uses: the function either
// returns a factorization that was checked to multiply back to the input, or it
// reports that nothing factorable was found. It never returns a wrong factorization.
#include <algebra/manipulation/factor.hpp>
#include <algebra/simplify/simplify.hpp>
#include <algebra/polynomial/polynomial.hpp>
#include <algebra/expr/expr_eval.hpp>

#include "core/numeric/numeric_detail.hpp"
#include "core/polynomial/polynomial_detail.hpp"
#include <algebra/polynomial/polynomial_ops.hpp>

#include <algorithm>
#include <cstdint>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {

namespace {

using NV = NumValue;
using E = Expr;
using M = detail::polynomial::CoefficientMap;
using Mon = detail::polynomial::Monomial;

// ── coefficient-map helpers ────────────────────────────────────────────────

auto to_map(const Expr& e) -> std::optional<M> {
    M m;
    if (!detail::polynomial::try_to_polynomial(e, m)) return std::nullopt;
    return m;
}

// gcd of the coefficients, seeded by the first non-zero one so a negative
// common factor keeps its sign (a lower bound over the coefficients, never a
// re-read). 0 for the zero polynomial.
Rational content_of(const M& m) {
    Rational g{0};
    bool seeded = false;
    for (const auto& [mon, c] : m) {
        if (c == Rational{0}) continue;
        g = seeded ? detail::numeric::rational_gcd(g, c) : c;
        seeded = true;
    }
    return g;
}

// Divide every coefficient by c (c != 0); an overflow-safe add.
auto primitive(const M& m, const Rational& c) -> M {
    M out;
    for (const auto& [mon, cc] : m)
        if (!detail::polynomial::add_term(out, mon, cc / c)) return M{};
    return out;
}

// Smallest positive rational d with d·m integral: the lcm of the coefficient
// denominators (1 for an already-integral map). Pushing this d out of a factor
// and into the surrounding scalar is what makes a factor primitive — the move
// behind 2·(x+1/2) → 2x+1.
auto clear_denoms(const M& m) -> Rational {
    std::int64_t d = 1;
    for (const auto& [mon, c] : m) {
        (void)mon;
        auto dd = c.denominator() < 0 ? -c.denominator() : c.denominator();
        if (dd > 1) d = (d / std::gcd(d, dd)) * dd;
    }
    return Rational{d};
}

// Is c·mon the square of a rational times a monomial? i.e. c·mon =
// (sqrt_c)^2 · base^2 with base a monomial (all exponents even) and sqrt_c
// rational. This is the "is this term a perfect square" test diff-of-squares
// runs on; it is what lets x^4-1 be seen as (x^2)^2 - 1^2.
auto sqrt_term(const Mon& mon, const Rational& c)
    -> std::optional<std::pair<Mon, Rational>> {
    if (c <= Rational{0}) return std::nullopt;
    for (const auto& [n, ex] : mon)
        if (ex & 1) return std::nullopt;
    auto sn = detail::expr::isqrt(c.numerator());
    auto sd = detail::expr::isqrt(c.denominator());
    if (!sn || !sd) return std::nullopt;
    Mon base;
    for (const auto& [n, ex] : mon)
        if (ex > 0) base[n] = ex / 2;
    return std::make_pair(std::move(base), Rational{*sn, *sd});
}

// ── factor bookkeeping ─────────────────────────────────────────────────────

// One distinct factor with its multiplicity.
struct Factor { M map; std::int64_t mult; };

// Merge two factor lists, summing the multiplicity of equal factor maps.
auto merge_factors(std::vector<Factor> a, std::vector<Factor> b)
    -> std::vector<Factor> {
    std::map<M, std::int64_t> acc;
    for (auto& f : a) acc[f.map] += f.mult;
    for (auto& f : b) acc[f.map] += f.mult;
    std::vector<Factor> out;
    for (auto& [m, e] : acc)
        if (e > 0) out.push_back({std::move(m), e});
    return out;
}

// Difference of squares: p = A^2 - B^2 with A, B single-term squares (what
// x^2-1, x^2-y^2 and x^4-1 are, at the map level). Returns {A, B}.
auto diff_of_squares(const M& p) -> std::optional<std::pair<M, M>> {
    if (p.size() != 2) return std::nullopt;
    auto [m1, c1] = *p.begin();
    auto [m2, c2] = *p.rbegin();
    auto try_order = [&](const Mon& pos_mon, const Rational& pos_c,
                         const Mon& neg_mon, const Rational& neg_c)
        -> std::optional<std::pair<M, M>> {
        if (pos_c <= Rational{0} || neg_c >= Rational{0}) return std::nullopt;
        auto A = sqrt_term(pos_mon, pos_c);   // A^2 = pos_c·pos_mon
        auto B = sqrt_term(neg_mon, -neg_c);   // B^2 = |neg_c|·neg_mon
        if (!A || !B) return std::nullopt;
        return std::make_pair(M{{A->first, A->second}}, M{{B->first, B->second}});
    };
    if (auto r = try_order(m1, c1, m2, c2)) return r;
    if (auto r = try_order(m2, c2, m1, c1)) return r;
    return std::nullopt;
}

// A 2-variable homogeneous quadratic a·x^2 + b·x·y + c·y^2 that is the square of
// a linear form: b^2 = 4·a·c, then p = (sx·x + sy·y)^2 with sx^2=a, sy^2=c.
// Returns the linear form L (L^2 == p) or nullopt; the caller verifies.
auto square_quadratic(const M& p) -> std::optional<M> {
    SymbolId vx = kNoSymbol, vy = kNoSymbol;   // as duas variaveis do quadrado perfeito
    Rational a{0}, b{0}, c{0};
    for (const auto& [mon, cc] : p) {
        if (detail::polynomial::monomial_degree(mon) != 2) return std::nullopt;
    }
    for (const auto& [mon, cc] : p) {
        (void)cc;
        if (mon.size() == 1 && mon.begin()->second == 2) {
            const SymbolId n = mon.begin()->first;
            if (vx == kNoSymbol) vx = n;
            else if (vy == kNoSymbol) vy = n;
        }
    }
    if (vx == kNoSymbol || vy == kNoSymbol || vx == vy) return std::nullopt;
    for (const auto& [mon, cc] : p) {
        auto ix = mon.find(vx);
        auto iy = mon.find(vy);
        bool pure_x = (ix != mon.end() && ix->second == 2 && mon.size() == 1);
        bool pure_y = (iy != mon.end() && iy->second == 2 && mon.size() == 1);
        bool mixed = (ix != mon.end() && iy != mon.end() && ix->second == 1 &&
                      iy->second == 1 && mon.size() == 2);
        if (!pure_x && !pure_y && !mixed) return std::nullopt;
        if (pure_x) a = cc;
        else if (pure_y) c = cc;
        else b = cc;
    }
    if (b * b != Rational{4} * a * c) return std::nullopt;
    if (a == Rational{0} && c == Rational{0}) return std::nullopt;
    auto sa = sqrt_term(Mon{{vx, 2}}, a);
    auto sc = sqrt_term(Mon{{vy, 2}}, c);
    if (!sa || !sc) return std::nullopt;
    for (auto sx : {Rational{1}, Rational{-1}})
        for (auto sy : {Rational{1}, Rational{-1}}) {
            auto s1 = sx * sa->second;
            auto s2 = sy * sc->second;
            if (Rational{2} * s1 * s2 != b) continue;
            M L;
            if (!detail::polynomial::add_term(L, sa->first, s1)) return std::nullopt;
            if (!detail::polynomial::add_term(L, sc->first, s2)) return std::nullopt;
            return L;
        }
    return std::nullopt;
}

// Rational roots of a univariate-in-`var` polynomial, each with its
// multiplicity, when the whole polynomial splits into distinct linear factors
// (x - r). nullopt when it does not (the caller falls through). Bounded: the
// quadratic formula covers degree ≤ 2; a cubic is reduced by one rational root
// (rational-root theorem over the *bounded* integer divisor set) then re-runs
// the quadratic case on the exact quotient.
auto rational_roots(const M& p, SymbolId var)
    -> std::optional<std::vector<std::pair<Rational, std::int64_t>>> {
    // Coefficients in `var`: exp -> Rational (any other variable disqualifies).
    std::map<std::int64_t, Rational> coeffs;
    for (const auto& [mon, cc] : p) {
        std::int64_t ex = 0;
        for (const auto& [n, d] : mon) {
            if (n != var) return std::nullopt;
            ex = d;
        }
        auto it = coeffs.find(ex);
        Rational sum = (it != coeffs.end() ? it->second : Rational{0}) + cc;
        if (sum == Rational{0}) {
            if (it != coeffs.end()) coeffs.erase(it);
        } else
            coeffs[ex] = sum;
    }
    while (!coeffs.empty() && coeffs.begin()->second == Rational{0})
        coeffs.erase(coeffs.begin());
    if (coeffs.size() < 2) return std::nullopt;
    const std::int64_t deg = coeffs.rbegin()->first;
    if (deg > 3) return std::nullopt;

    auto quadratic = [&](const Rational& A, const Rational& B, const Rational& C)
        -> std::vector<std::pair<Rational, std::int64_t>> {
        auto disc = B * B - Rational{4} * A * C;
        auto sn = detail::expr::isqrt(disc.numerator());
        auto sd = detail::expr::isqrt(disc.denominator());
        if (!sn || !sd) return {};
        auto sq = Rational{*sn, *sd};
        if (A == Rational{0}) return {};   // not actually quadratic
        if (sq == Rational{0})
            return {{-B / (Rational{2} * A), 2}};   // double root
        return {{(-B + sq) / (Rational{2} * A), 1}, {(-B - sq) / (Rational{2} * A), 1}};
    };

    if (deg == 1) {
        auto A = coeffs[1];
        auto C = coeffs.count(0) ? coeffs[0] : Rational{0};
        if (A == Rational{0}) return std::nullopt;
        std::vector<std::pair<Rational, std::int64_t>> v{
            std::make_pair(-C / A, std::int64_t{1})};
        return v;   // the single root
    }

    if (deg == 2) {
        auto A = coeffs[2];
        auto B = coeffs.count(1) ? coeffs[1] : Rational{0};
        auto C = coeffs.count(0) ? coeffs[0] : Rational{0};
        auto roots = quadratic(A, B, C);
        if (roots.empty()) return std::nullopt;
        return roots;
    }

    // Cubic: one rational root (p | const, q | leading, a bounded divisor set),
    // then the exact quadratic quotient.
    auto int_of = [](const Rational& r) -> std::int64_t {
        return r.denominator() == 1 ? r.numerator() : 0;   // primitive ⇒ integral
    };
    auto ai = int_of(coeffs.rbegin()->second);
    auto di = int_of(coeffs.begin()->second);
    if (ai == 0 || di == 0) return std::nullopt;
    auto divisors = [](std::int64_t n) -> std::vector<std::int64_t> {
        std::vector<std::int64_t> v;
        n = n < 0 ? -n : n;
        for (std::int64_t k = 1; k * k <= n; ++k)
            if (n % k == 0) { v.push_back(k); if (k != n / k) v.push_back(n / k); }
        return v;
    };
    auto evaluate = [&p, &var](const Rational& r) -> Rational {
        Rational v{0};
        for (const auto& [mon, cc] : p) {
            // A monomial that does not mention `var` is a constant term: it
            // contributes cc (r^0 = 1), not zero.
            auto itv = mon.find(var);
            std::int64_t ex = (itv == mon.end()) ? 0 : itv->second;
            auto term = detail::polynomial::safe_pow_int(r, ex);
            if (!term) return Rational{0};
            v = cc * *term + v;
        }
        return v;
    };
    for (auto pd : divisors(di))
        for (auto qd : divisors(ai))
            for (auto sgn : {std::int64_t{1}, std::int64_t{-1}}) {
                auto r = Rational{sgn * pd, qd};
                if (evaluate(r) != Rational{0}) continue;   // not a root
                M lin;
                lin[Mon{{var, 1}}] = Rational{1};
                if (r != Rational{0}) lin[Mon{{}}] = -r;
                auto [quot, rem] = detail::poly_ops::divide(p, lin);
                if (!rem.empty()) return std::nullopt;      // evaluation lied
                // Re-run the quadratic case on the (deg 2) quotient.
                Rational qA{0}, qB{0}, qC{0};
                for (const auto& [mon, cc] : quot) {
                    std::int64_t ex = 0;
                    for (const auto& [n, d] : mon)
                        if (n == var) ex = d;
                    else return std::nullopt;
                    if (ex == 2) qA = cc;
                    else if (ex == 1) qB = cc;
                    else if (ex == 0) qC = cc;
                }
                auto rest = quadratic(qA, qB, qC);
                if (rest.empty()) return std::nullopt;
                std::vector<std::pair<Rational, std::int64_t>> out{{r, 1}};
                for (auto& [rr, mm] : rest) out.push_back({rr, mm});
                return out;
            }
    return std::nullopt;
}

// ── the recursive decomposition ────────────────────────────────────────────

// Decompose a *primitive* polynomial p into its distinct factors with
// multiplicity. Only the branches above are tried; anything they do not resolve
// is returned as a single factor (irreducible for this engine).
auto decompose(const M& p) -> std::vector<Factor> {
    if (auto sq = square_quadratic(p)) {
        auto sub = decompose(*sq);
        std::vector<Factor> out;
        for (auto& f : sub) out.push_back({f.map, 2 * f.mult});
        return out;
    }
    if (auto ab = diff_of_squares(p)) {
        M a = ab->first, b = ab->second;
        auto left = detail::polynomial::sub_map(a, b);
        auto right = detail::polynomial::add_map(a, b);
        std::vector<Factor> l, r;
        if (left && !left->empty()) l = decompose(*left);
        if (right && !right->empty()) r = decompose(*right);
        if (l.empty()) l = {Factor{std::move(a), 1}};
        if (r.empty()) r = {Factor{std::move(b), 1}};
        return merge_factors(std::move(l), std::move(r));
    }
    {
        std::vector<SymbolId> vars;   // identidades distintas do suporte
        for (const auto& [mon, c] : p) {
            (void)c;
            for (const auto& [n, d] : mon) {
                (void)d;
                if (std::find(vars.begin(), vars.end(), n) == vars.end())
                    vars.push_back(n);
            }
        }
        if (vars.size() == 1)
            if (auto roots = rational_roots(p, vars.front())) {
                std::vector<Factor> out;
                for (auto& [r, mm] : *roots) {
                    M lin;
                    lin[Mon{{vars.front(), 1}}] = Rational{1};
                    if (r != Rational{0}) lin[Mon{{}}] = -r;
                    out.push_back({std::move(lin), mm});
                }
                // Fold equal linear factors into a single entry with summed
                // multiplicity, so (x+1)^3 prints as one power, not (x+1)(x+1)^2.
                {
                    std::map<M, std::int64_t> folded;
                    for (auto& f : out) folded[f.map] += f.mult;
                    out.clear();
                    for (auto& [m, e] : folded) out.push_back({std::move(m), e});
                }
                // The monic factors multiply to p divided by its leading
                // coefficient; emit that coefficient as a constant factor so the
                // product is exact (2x^2+7x+3 = 2·(x+1/2)(x+3)).
                Rational lead{0};
                std::int64_t maxex = -1;
                for (const auto& [mon, cc] : p) {
                    auto it = mon.find(vars.front());
                    std::int64_t ex = (it == mon.end()) ? 0 : it->second;
                    if (ex > maxex) { maxex = ex; lead = cc; }
                }
                if (lead != Rational{0} && lead != Rational{1})
                    out.insert(out.begin(), Factor{M{{Mon{{}}, lead}}, 1});
                return out;
            }
    }
    return {Factor{p, 1}};
}

}  // namespace

auto factor(UExpr e) -> FactorResult {
    // Refusal, not a crash: the recursion below is one frame per factor level,
    // so a tree deeper than kMaxTransformDepth is left alone (Expr::too_deep).
    if (expr_too_deep(e)) return {std::move(e), false, "depth limit"};

    auto pm = to_map(*e);
    if (!pm || pm->empty()) return {std::move(e), false, {}};
    if (!expr_has_free_variables(e)) return {std::move(e), false, {}};   // constante: nada a fatorar

    Rational content = content_of(*pm);
    M prim = content == Rational{0} ? M{} : primitive(*pm, content);

    auto factors = decompose(prim);
    const bool has_content = content != Rational{1} && content != Rational{0};
    // "Changed" when the factorization is non-trivial: more than one distinct
    // factor, a repeated factor, or a genuine common coefficient pulled out.
    bool split = factors.size() > 1;
    for (auto& f : factors)
        if (f.mult > 1) split = true;
    if (!split && has_content) {
        auto& f = factors[0].map;
        split = detail::polynomial::monomial_degree(f.begin()->first) > 0;
    }
    if (!split) return {std::move(e), false, {}};

    // Build the factored tree. The decomposition is exact up to a rational
    // scalar — `content` when present, plus the leading-coefficient constant the
    // rational-root branch emits. Reabsorb that scalar into the factors to make
    // them primitive with integer coefficients: 2·(x+1/2)(x+3) → (2x+1)(x+3),
    // the same "content × primitive part" normal form factor_terms uses.
    Rational scalar = has_content ? content : Rational{1};
    UExpr inner;
    for (const auto& fin : factors) {
        auto f = fin;   // local copy: we may clear denominators in place
        if (detail::polynomial::max_total_degree(f.map) == 0) {
            scalar *= f.map.begin()->second;   // pure constant → absorb into scalar
            continue;
        }
        auto d = clear_denoms(f.map);
        if (d != Rational{1}) {
            for (auto& [mon, c] : f.map) c = c * d;   // factor → integral
            scalar = scalar / d;
        }
        auto t = detail::polynomial::from_polynomial(f.map);
        if (!t) return {std::move(e), false, {}};
        if (f.mult > 1) t = E::pow(std::move(t), E::number(NV{f.mult}));
        if (inner) inner = E::mul(std::move(inner), std::move(t));
        else inner = std::move(t);
    }
    if (!inner) return {std::move(e), false, {}};   // nothing factorable left
    if (scalar != Rational{1}) {
        auto cf = E::number(NV{scalar});   // NumValue keeps the sign
        inner = E::mul(std::move(cf), std::move(inner));
    }

    // Soundness gate: the factorization must multiply back to the input exactly.
    auto result = simplify(std::move(inner));
    auto rm = to_map(*result);
    if (!rm || *rm != *pm) return {std::move(e), false, {}};

    // Name the method after the top-level split that produced the result, so a
    // caller can tell which branch fired (ISSUES-era tests key on this string).
    std::string method = "factorization";
    if (diff_of_squares(*pm))
        method = "difference_of_squares";
    else if (square_quadratic(*pm))
        method = "perfect_square";
    else if (factors.size() == 2 && !has_content)
        method = "quadratic";

    return {std::move(result), true, std::move(method)};
}

}  // namespace algebra

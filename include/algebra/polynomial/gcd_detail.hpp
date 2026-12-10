#pragma once
// ── Polynomial GCD — internal split-TU declarations ───────────────────────────────
// INTERNAL header (house precedent: equality/equality_detail.hpp): tipos, pequenos
// helpers inline e declaracoes compartilhadas entre os TUs do GCD multivariado.
// Nao e API publica — a superficie permanece <algebra/polynomial/polynomial_gcd.hpp>.
#include <algebra/polynomial/polynomial_gcd.hpp>
#include <algebra/polynomial/polynomial_detail.hpp>
#include <algebra/core/limits.hpp>
#include <algebra/numeric/int128.hpp>
#include <algorithm>
#include <cstdint>
#include <limits>
#include <map>
#include <numeric>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
namespace algebra::detail::poly_ops {

using polynomial::CoefficientMap;
using polynomial::Monomial;

// A working map that crossed the named budget (kMaxGcdWorkMonomials) stops
// being worth the cost; the caller degrades to the honest answer 1. This is
// the *performance* bound R32 defers to TODO_POLYNOMIAL.md: correctness is
// total, the swell is what is refused.
inline auto within_budget(const CoefficientMap& m) -> bool {
    return static_cast<int>(m.size()) <= kMaxGcdWorkMonomials;
}

// Why a recursive gcd step stopped short of a completed gcd. A refusal is a
// *degradation to 1*, not a coprimality proof — the public GcdStatus surfaces it.
enum class Refusal { None, Overflow, ResourceLimit, Verification };

// The outcome of one recursive gcd computation, carrying both the value and
// whether it is a *completed* gcd or a refusal. `value` is the (monic) gcd when
// complete and the neutral 1 when a step was refused.
struct GcdOut {
    bool complete = false;
    CoefficientMap value;
    Refusal reason = Refusal::Overflow;
};

inline GcdOut make_coprime() { return GcdOut{true, CoefficientMap{{{}, Rational{1}}}, Refusal::None}; }
inline GcdOut make_common(CoefficientMap v) { return GcdOut{true, std::move(v), Refusal::None}; }
inline GcdOut make_refusal(Refusal r) { return GcdOut{false, CoefficientMap{{{}, Rational{1}}}, r}; }

// The deeper (overflow) refusal wins when several steps are refused at once.
// A completed step (None) carries no reason, so it never masks a refusal.
inline auto worse_reason(Refusal a, Refusal b) -> Refusal {
    if (a == Refusal::None) return b;
    if (b == Refusal::None) return a;
    auto rank = [](Refusal r) { return static_cast<int>(r); };  // Overflow<ResourceLimit<Verification
    return rank(a) >= rank(b) ? a : b;
}


// ── A fraction field over R = ℚ[remaining variables] ───────────────────────
struct Frac {
    CoefficientMap num;
    CoefficientMap den;   // non-empty; default is the zero element 0/1
    Frac() : num{}, den{{{}, Rational{1}}} {}
    Frac(CoefficientMap n, CoefficientMap d) : num(std::move(n)), den(std::move(d)) {}
    [[nodiscard]] auto zero() const -> bool { return num.empty(); }
};

using FUni = std::map<std::int64_t, Frac>;

namespace poly_kernel {

using IntPoly = std::vector<std::int64_t>;  // ascending; zero = empty vector;
                                            // nonzero => last coeff != 0 (guide §4)

// Full int64 range (was +-2^62): the library-wide guard allows anything
// representable, and the extra 2x headroom flips medium-magnitude PRS cases
// that used to refuse (measured 2026-12-09). INT64_MIN edges are handled
// explicitly: igcd walks in Int128, and the final sign flip refuses rather
// than negating INT64_MIN.
constexpr std::int64_t kKernelBound = std::numeric_limits<std::int64_t>::max();
constexpr std::int64_t kKernelMinBound = std::numeric_limits<std::int64_t>::min();
constexpr std::int64_t kKernelMaxExp = 1 << 20;  // dense-array sanity cap per exponent
enum class DenseStatus { Ok, SparseFallback };

auto gsub(std::int64_t a, std::int64_t b) -> std::optional<std::int64_t>;
auto gmul(std::int64_t a, std::int64_t b) -> std::optional<std::int64_t>;
auto trim_tail(IntPoly& p) -> void;
auto igcd(std::int64_t a, std::int64_t b) -> std::int64_t;
auto content_of(const IntPoly& p) -> std::int64_t;
auto primitive_part(IntPoly& p) -> bool;
auto dense_rationals(const CoefficientMap& m, const std::string& x,
                     std::vector<Rational>& out) -> DenseStatus;
auto clear_and_primalize(const std::vector<Rational>& q, IntPoly& out) -> bool;
auto fpnorm(std::int64_t v, std::int64_t p) -> std::int64_t;
auto fpmul(std::int64_t a, std::int64_t b, std::int64_t p) -> std::int64_t;
auto fpinv(std::int64_t a, std::int64_t p) -> std::int64_t;
auto reduce_mod(const IntPoly& src, std::int64_t p) -> IntPoly;
auto fp_divrem(const IntPoly& f_in, const IntPoly& g_in, std::int64_t p,
               IntPoly& q_out, IntPoly& r_out) -> bool;
auto fp_gcd(const IntPoly& a_in, const IntPoly& b_in, std::int64_t p) -> IntPoly;
auto certify_coprime_modular(const IntPoly& ia, const IntPoly& ib) -> bool;
auto prem_primitive(const IntPoly& A, const IntPoly& B) -> std::optional<IntPoly>;
auto gcd_prim_int(const IntPoly& Ain, const IntPoly& Bin) -> std::optional<IntPoly>;
auto crt_layer(std::vector<Int128>& acc, Int128& mod, const IntPoly& h_scaled,
               std::int64_t p) -> bool;
auto fp_make_monic(IntPoly g, std::int64_t p) -> IntPoly;
auto try_modular_candidate(const std::vector<Int128>& acc, const Int128& mod,
                           std::size_t best_deg, const std::string& x,
                           const CoefficientMap& orig_a, const CoefficientMap& orig_b)
    -> std::optional<IntPoly>;
auto gcd_modular_certified(const IntPoly& ia, const IntPoly& ib, const std::string& x,
                           const CoefficientMap& orig_a, const CoefficientMap& orig_b)
    -> std::optional<IntPoly>;

}  // namespace poly_kernel

auto u_degree(const Univariate& u) -> std::int64_t;
auto u_lc(const Univariate& u) -> const CoefficientMap&;
auto u_shift(const Univariate& u, std::int64_t shift)
    -> std::optional<Univariate>;
auto u_mul(const Univariate& a, const CoefficientMap& factor)
    -> std::optional<Univariate>;
auto u_sub(const Univariate& a, const Univariate& b) -> std::optional<Univariate>;
auto to_univariate(const CoefficientMap& m, std::string_view x)
    -> std::optional<Univariate>;
auto from_univariate(const Univariate& u, std::string_view x)
    -> CoefficientMap;
auto x_degree(const Univariate& u) -> std::int64_t;
auto make_monic(CoefficientMap m) -> CoefficientMap;
auto content_checked(const Univariate& u) -> GcdOut;
auto content(const Univariate& u) -> CoefficientMap;
auto divide_by_content(const Univariate& u, const CoefficientMap& d)
    -> std::optional<Univariate>;
auto fr_mul(const Frac& a, const Frac& b) -> std::optional<Frac>;
auto fr_add(const Frac& a, const Frac& b, bool neg) -> std::optional<Frac>;
auto fr_div(const Frac& a, const Frac& b) -> std::optional<Frac>;
auto funi_degree(const FUni& u) -> std::int64_t;
auto funi_lc(const FUni& u) -> const Frac&;
auto funi_shift(const FUni& u, std::int64_t k) -> std::optional<FUni>;
auto funi_mul(const FUni& a, const FUni& b) -> std::optional<FUni>;
auto funi_sub(const FUni& a, const FUni& b, bool neg) -> std::optional<FUni>;
auto field_divide(FUni f, const FUni& g)
    -> std::optional<std::pair<FUni, FUni>>;
auto field_gcd(CoefficientMap a, CoefficientMap b, std::string_view x) -> GcdOut;
auto gcd_checked_impl(CoefficientMap a, CoefficientMap b) -> GcdOut;
auto to_public(GcdOut g) -> GcdResult;
auto gcd_multivariate(const CoefficientMap& a, const CoefficientMap& b)
    -> CoefficientMap;
auto gcd_multivariate_checked(const CoefficientMap& a, const CoefficientMap& b)
    -> GcdResult;

}  // namespace algebra::detail::poly_ops

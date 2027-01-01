// Priority 2: expression <-> algebraic number conversion.
//
// Method (exact rational arithmetic only; no floating point anywhere):
//   * A variable-free expression built from rational constants,
//     rational powers of rational constants, I and Add/Mul/Pow is
//     evaluated in a tensor ring Q[x_p]/(x_p^L - p) over the primes
//     p occurring in the (factored) radicands, tensored with Q[i]/(i^2+1)
//     when I occurs. L is the lcm of the denominators of all rational
//     exponents, so every radical b^(p/q) is a monomial in the prime
//     L-th roots times a rational coefficient. This is a compositum
//     built by prime-root tensoring, not by composing fields pairwise:
//     `compose_fields` is not used (and is not linked from every build
//     of this tree), so this module stays self-contained.
//   * The value's polynomial is found by the first linear dependence
//     of 1, z, z^2, ... in the tensor ring (as in `minpoly(Element)`).
//     It may be reducible when the tensor ring is not a field; the
//     embedding is then certified by isolating the value's interval
//     (resp. Re/Im box) and calling the existing `root_in_interval`
//     / `root_in_box`, which factor the polynomial and pick the
//     irreducible factor containing the certified interval. Generator
//     intervals are refined with `isolate_real` until isolation
//     succeeds; failure is reported, never guessed.
//   * `from_algebraic` returns radical forms only when the minpoly
//     forces them (quadratic, binomial); otherwise a real `RootOf`
//     with the distinct-real-root index. Complex numbers of degree
//     >= 3 are refused: this engine's `RootOf` index is a real-root
//     ordering, and inventing a complex ordering would risk a wrong
//     expression.
//   * Branch policies for Pow (added on branch v2): a `Pow(base,
//     p/q)` with rational exponent that the tensor/tower paths
//     refuse (plus nested `Pow(Pow(rational, _), _)` up front, where
//     tensor flattening can be wrong) is routed through the
//     Number-level rational power `pow(Number, Rational,
//     BranchPolicy)` (algebraic_nthroot.cpp), converting `base`
//     with `to_algebraic` first. The policy is
//     chosen per node, never silently changed for the whole engine:
//       - base provably real AND q odd  -> `RealRoot` (the engine's
//         documented DEC-02 real-root convention, e.g.
//         (-8)^(1/3) == -2, (-1)^(2/3) == 1, (-8)^(2/3) == 4).
//         This preserves the previous public default for exactly
//         that subset.
//       - otherwise (complex base, or even q) -> `PrincipalComplex`
//         (arg in (-pi, pi], boundary to +pi/n; e.g. sqrt(i) ==
//         (1+i)/sqrt(2), sqrt(-i) == (1-i)/sqrt(2),
//         (-1)^(1/4) == (1+i)/sqrt(2), sqrt(-4) == 2*I,
//         (-1)^(3/2) == -I). For positive real bases the two
//         policies agree, so this does not move positive roots.
//     The Number-level principal values of negative real bases with
//     odd q (e.g. (-8)^(1/3) principal == 1+i*sqrt(3)) are
//     available through `pow(Number, Rational, PrincipalComplex)`
//     directly; `to_algebraic` deliberately keeps the DEC-02 value
//     above, as the previous audit recorded. When the nth-root TU is
//     not linked (algebraic_nthroot.cpp is not in CMakeLists.txt),
//     the weak `pow` pointer below is null and the tensor/tower
//     paths below are used unchanged instead of failing to link.
//   * Sums/products of Numbers from different fields (e.g.
//     sqrt(2+sqrt(2)) + sqrt(3)) are combined by `combine_numbers`:
//     first the Number `add`/`mul` (same field / rational), then
//     `compose_embedded` when that TU is linked (weak pointer),
//     then a two-field tensor `Q[x]/(m1) x Q[y]/(m2)` whose
//     minpoly is isolated from the sum/product interval. All of
//     these are success-only fallbacks: a failure falls through to
//     the tensor error, never to a guessed value.
#include "symmath/core/rational_value.hpp"

// Entry points from algebraic_nthroot.cpp / algebraic_compositum.cpp,
// declared BEFORE algebraic.hpp so the header's ordinary declarations
// merge with these. algebraic_expression.cpp is compiled only in the
// Full profile, where both defining TUs are always linked, so the
// calls below are direct (a weak reference would not pull the
// defining archive member, since the linker only searches archives
// for strong undefined symbols).
namespace symmath::algebraic {
struct Number;
struct Limits;
enum class BranchPolicy : std::uint8_t;
struct EmbeddedField;
struct EmbeddedCompositum;
template <typename T>
struct Result;
Result<Number> pow(const Number&, const ::symmath::Rational&,
                   BranchPolicy, const Limits&);
Result<EmbeddedCompositum> compose_embedded(
    const EmbeddedField&, const EmbeddedField&, const Limits&);
}  // namespace symmath::algebraic

#include "algebra/algebraic_internal.hpp"

#include <algorithm>
#include <cstdint>
#include <functional>
#include <map>
#include <numeric>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "symmath/core/constants.hpp"

namespace symmath::algebraic {
namespace {

// --------------------------------------------------------------- rationals
bool rat_is_zero(const Rational& r) { return r.is_zero(); }
std::optional<int64_t> rat_as_int64(const Rational& r) {
  if (!r.is_integer() || !r.numerator().fits_long_long()) return std::nullopt;
  return r.numerator().to_long_long();
}

// Solve A x = b over Q by Gauss-Jordan (exact). nullopt if inconsistent.
std::optional<std::vector<Rational>> solve_linear_system(
    std::vector<std::vector<Rational>> a, std::vector<Rational> b) {
  const std::size_t rows = a.size();
  if (rows == 0) return std::nullopt;
  const std::size_t cols = a[0].size();
  std::vector<std::size_t> pivots(cols, static_cast<std::size_t>(-1));
  std::size_t r = 0;
  for (std::size_t c = 0; c < cols && r < rows; ++c) {
    std::size_t piv = rows;
    for (std::size_t i = r; i < rows; ++i)
      if (!a[i][c].is_zero()) { piv = i; break; }
    if (piv == rows) continue;
    std::swap(a[piv], a[r]);
    std::swap(b[piv], b[r]);
    const auto inv = detail::r_div(Rational{1}, a[r][c]);
    if (!inv) return std::nullopt;
    for (std::size_t j = c; j < cols; ++j) a[r][j] = detail::r_mul(a[r][j], *inv);
    b[r] = detail::r_mul(b[r], *inv);
    for (std::size_t i = 0; i < rows; ++i) {
      if (i == r || a[i][c].is_zero()) continue;
      const Rational factor = a[i][c];
      for (std::size_t j = c; j < cols; ++j)
        a[i][j] = detail::r_sub(a[i][j], detail::r_mul(factor, a[r][j]));
      b[i] = detail::r_sub(b[i], detail::r_mul(factor, b[r]));
    }
    pivots[c] = r;
    ++r;
  }
  for (std::size_t i = 0; i < rows; ++i) {
    bool all_zero = true;
    for (std::size_t j = 0; j < cols; ++j)
      if (!a[i][j].is_zero()) all_zero = false;
    if (all_zero && !b[i].is_zero()) return std::nullopt;
  }
  std::vector<Rational> x(cols, Rational{});
  for (std::size_t c = 0; c < cols; ++c)
    if (pivots[c] != static_cast<std::size_t>(-1)) x[c] = b[pivots[c]];
  return x;
}

// Rational power of a rational by an integer exponent (binary, exact).
std::optional<Rational> rational_pow_int(const Rational& base, int64_t exp) {
  if (exp < -100000 || exp > 100000) return std::nullopt;
  if (base.is_zero()) {
    if (exp > 0) return Rational{};
    return std::nullopt;
  }
  Rational result{1};
  Rational b = exp < 0 ? detail::r_div(Rational{1}, base).value() : base;
  uint64_t e = exp < 0 ? static_cast<uint64_t>(-(exp + 1)) + 1ull
                       : static_cast<uint64_t>(exp);
  while (e != 0) {
    if (e & 1ull) result = detail::r_mul(result, b);
    e >>= 1;
    if (e != 0) b = detail::r_mul(b, b);
  }
  return result;
}

// --------------------------------------------------------- prime factoring
std::optional<uint64_t> integer_to_uint64(const Integer& n) {
  if (n.is_negative()) return std::nullopt;
  const std::string digits = n.to_decimal();
  uint64_t v = 0;
  for (const char ch : digits) {
    if (ch < '0' || ch > '9') return std::nullopt;
    const uint64_t d = static_cast<uint64_t>(ch - '0');
    if (v > (UINT64_MAX - d) / 10ull) return std::nullopt;
    v = v * 10ull + d;
  }
  return v;
}
uint64_t add_mod(uint64_t a, uint64_t b, uint64_t mod) {
  uint64_t s = a + b;  // unsigned wrap is intentional (see below)
  if (s < a || s >= mod) s -= mod;
  return s;
}
uint64_t mul_mod(uint64_t a, uint64_t b, uint64_t mod) {
  uint64_t result = 0;
  while (b != 0) {
    if (b & 1ull) result = add_mod(result, a, mod);
    a = add_mod(a, a, mod);
    b >>= 1;
  }
  return result;
}
uint64_t pow_mod(uint64_t a, uint64_t e, uint64_t mod) {
  uint64_t result = 1 % mod;
  while (e != 0) {
    if (e & 1ull) result = mul_mod(result, a, mod);
    a = mul_mod(a, a, mod);
    e >>= 1;
  }
  return result;
}
bool is_prime_uint64(uint64_t n) {
  if (n < 2) return false;
  for (const uint64_t p : {2ull, 3ull, 5ull, 7ull, 11ull, 13ull, 17ull, 19ull, 23ull, 29ull, 31ull, 37ull}) {
    if (n % p == 0) return n == p;
  }
  uint64_t d = n - 1;
  unsigned r = 0;
  while ((d & 1ull) == 0) { d >>= 1; ++r; }
  for (const uint64_t a : {2ull, 325ull, 9375ull, 28178ull, 450775ull, 9780504ull, 1795265022ull}) {
    if (a % n == 0) continue;
    uint64_t x = pow_mod(a, d, n);
    if (x == 1 || x == n - 1) continue;
    bool composite = true;
    for (unsigned i = 1; i < r; ++i) {
      x = mul_mod(x, x, n);
      if (x == n - 1) { composite = false; break; }
    }
    if (composite) return false;
  }
  return true;
}
// Factor n > 0 into prime powers. Trial division by primes up to 1e6;
// a remainder that fits in 64 bits is then decided by deterministic
// Miller-Rabin (prime => accept, composite => refuse honestly).
// Returns false (with `err`) rather than guessing primality.
bool factor_integer(const Integer& n, std::vector<std::pair<Integer, unsigned>>& out,
                    std::string& err) {
  if (n.is_zero() || n.is_negative()) { err = "factor_integer: non-positive input"; return false; }
  if (n == Integer{1}) return true;
  // Sieve to 1e6.
  const int LIM = 1000000;
  std::vector<bool> composite(static_cast<std::size_t>(LIM) + 1, false);
  std::vector<int> primes;
  for (int i = 2; i <= LIM; ++i) {
    if (!composite[static_cast<std::size_t>(i)]) {
      primes.push_back(i);
      if (static_cast<long long>(i) * i <= LIM)
        for (long long j = 1ll * i * i; j <= LIM; j += i)
          composite[static_cast<std::size_t>(j)] = true;
    }
  }
  Integer rem = n;
  for (const int p : primes) {
    if (rem == Integer{1}) return true;
    if (const auto u = integer_to_uint64(rem)) {
      if (static_cast<uint64_t>(p) * static_cast<uint64_t>(p) > *u) {
        out.emplace_back(rem, 1);
        return true;
      }
    }
    if (rem % Integer{p} != Integer{0}) continue;
    unsigned count = 0;
    while (rem % Integer{p} == Integer{0}) { rem = rem / Integer{p}; ++count; }
    out.emplace_back(Integer{p}, count);
  }
  if (rem == Integer{1}) return true;
  if (const auto u = integer_to_uint64(rem)) {
    if (is_prime_uint64(*u)) {
      out.emplace_back(rem, 1);
      return true;
    }
    err = "prime factorisation refused: composite remainder with all factors > 1e6";
    return false;
  }
  err = "prime factorisation refused: integer exceeds 64 bits after trial division";
  return false;
}
std::optional<std::map<Integer, unsigned>> factor_map(const Integer& n_abs) {
  if (n_abs.is_zero()) return std::nullopt;
  if (n_abs == Integer{1}) return std::map<Integer, unsigned>{};
  std::vector<std::pair<Integer, unsigned>> fac;
  std::string err;
  if (!factor_integer(n_abs, fac, err)) return std::nullopt;
  std::map<Integer, unsigned> m;
  for (const auto& [p, c] : fac) m[p] = c;
  return m;
}

// ------------------------------------------------------------- expression
bool is_node(const Expression& e, AlgebraicNodeType t) {
  return !e.is_null() && is_kind(e.type(), t);
}
std::optional<Rational> as_rational_expr(const Expression& e) {
  if (!e.is_null() && is_kind(e.type(), NumericNodeType::Rational)) return e.try_rational();
  return std::nullopt;
}
Expression rational_expr(const Rational& r) {
  return ::symmath::rational(r.numerator(), r.denominator());
}
struct RationalPowLeaf {
  Rational base;
  Rational exponent;  // reduced, denominator > 0
};
std::optional<RationalPowLeaf> flatten_rational_pow(const Expression& e) {
  if (!e.is_null() && is_kind(e.type(), AlgebraicNodeType::Pow)) {
    const auto args = e.args();
    if (args.size() == 2) {
      if (const auto ex = as_rational_expr(args[1])) {
        if (const auto inner = flatten_rational_pow(args[0])) {
          const auto total = detail::r_mul(inner->exponent, *ex);
          return RationalPowLeaf{inner->base, total};
        }
      }
    }
    return std::nullopt;
  }
  if (const auto r = as_rational_expr(e)) return RationalPowLeaf{*r, Rational{1}};
  return std::nullopt;
}

// ------------------------------------------------------------ tensor ring
struct TensorCtx {
  int L = 1;  // prime-root degree; 1 means no prime generators
  std::vector<Integer> primes;  // sorted, distinct
  bool has_i = false;
  std::size_t prime_pow() const {
    std::size_t d = 1;
    for (std::size_t i = 0; i < primes.size(); ++i) d *= static_cast<std::size_t>(L);
    return d;
  }
  std::size_t dim() const { return (has_i ? 2u : 1u) * prime_pow(); }
  // index = i_exp * L^r + sum_j e_j * L^(r-1-j)
  std::size_t encode(int i_exp, const std::vector<int>& exps) const {
    std::size_t value = 0;
    for (const int e : exps) value = value * static_cast<std::size_t>(L) + static_cast<std::size_t>(e);
    return static_cast<std::size_t>(i_exp) * prime_pow() + value;
  }
  void decode(std::size_t idx, int& i_exp, std::vector<int>& exps) const {
    exps.assign(primes.size(), 0);
    const std::size_t pp = prime_pow();
    if (has_i) { i_exp = static_cast<int>(idx / pp); idx %= pp; } else { i_exp = 0; }
    for (std::size_t k = primes.size(); k-- > 0;) {
      exps[k] = static_cast<int>(idx % static_cast<std::size_t>(L));
      idx /= static_cast<std::size_t>(L);
    }
  }
};
using Tensor = std::vector<Rational>;

Tensor tensor_zero(const TensorCtx& ctx) { return Tensor(ctx.dim(), Rational{}); }
Tensor tensor_one(const TensorCtx& ctx) {
  Tensor t = tensor_zero(ctx);
  t[0] = Rational{1};
  return t;
}
Tensor tensor_const(const TensorCtx& ctx, const Rational& c) {
  Tensor t = tensor_zero(ctx);
  if (!c.is_zero()) t[0] = c;
  return t;
}
Tensor tensor_add(const Tensor& a, const Tensor& b) {
  Tensor r(a.size());
  for (std::size_t i = 0; i < a.size(); ++i) r[i] = detail::r_add(a[i], b[i]);
  return r;
}
Tensor tensor_neg(const Tensor& a) {
  Tensor r(a.size());
  for (std::size_t i = 0; i < a.size(); ++i) r[i] = detail::r_neg(a[i]);
  return r;
}
Tensor tensor_mul(const TensorCtx& ctx, const Tensor& a, const Tensor& b) {
  Tensor r = tensor_zero(ctx);
  for (std::size_t ia = 0; ia < a.size(); ++ia) {
    if (a[ia].is_zero()) continue;
    int ia_i; std::vector<int> ea;
    ctx.decode(ia, ia_i, ea);
    for (std::size_t ib = 0; ib < b.size(); ++ib) {
      if (b[ib].is_zero()) continue;
      int ib_i; std::vector<int> eb;
      ctx.decode(ib, ib_i, eb);
      std::vector<int> e(ea.size());
      Rational coeff = detail::r_mul(a[ia], b[ib]);
      for (std::size_t j = 0; j < ea.size(); ++j) {
        int s = ea[j] + eb[j];
        if (s >= ctx.L) {
          s -= ctx.L;
          coeff = detail::r_mul(coeff, Rational{ctx.primes[j]});
        }
        e[j] = s;
      }
      if (ia_i + ib_i >= 2) coeff = detail::r_neg(coeff);  // I^2 = -1
      const int i_exp = (ia_i + ib_i) % 2;
      r[ctx.encode(i_exp, e)] = detail::r_add(r[ctx.encode(i_exp, e)], coeff);
    }
  }
  return r;
}
std::optional<Tensor> tensor_inverse(const TensorCtx& ctx, const Tensor& b) {
  const std::size_t d = ctx.dim();
  std::vector<std::vector<Rational>> mat(d, std::vector<Rational>(d));
  for (std::size_t j = 0; j < d; ++j) {
    Tensor basis = tensor_zero(ctx);
    basis[j] = Rational{1};
    const Tensor col = tensor_mul(ctx, b, basis);
    for (std::size_t i = 0; i < d; ++i) mat[i][j] = col[i];
  }
  std::vector<Rational> rhs(d, Rational{});
  rhs[0] = Rational{1};
  const auto sol = solve_linear_system(mat, rhs);
  if (!sol) return std::nullopt;
  // Exact verification before trusting the solve.
  if (tensor_mul(ctx, b, *sol) != tensor_one(ctx)) return std::nullopt;
  return sol;
}
std::optional<Tensor> tensor_pow_int(const TensorCtx& ctx, const Tensor& base, int64_t exp) {
  if (exp == 0) return tensor_one(ctx);
  if (exp > 0) {
    Tensor result = tensor_one(ctx);
    Tensor cur = base;
    uint64_t e = static_cast<uint64_t>(exp);
    while (e != 0) {
      if (e & 1ull) result = tensor_mul(ctx, result, cur);
      e >>= 1;
      if (e != 0) cur = tensor_mul(ctx, cur, cur);
    }
    return result;
  }
  if (exp == INT64_MIN) return std::nullopt;
  const auto pos = tensor_pow_int(ctx, base, -exp);
  if (!pos) return std::nullopt;
  return tensor_inverse(ctx, *pos);
}
bool tensor_is_zero(const Tensor& t) {
  for (const Rational& c : t)
    if (!c.is_zero()) return false;
  return true;
}
std::optional<Rational> tensor_rational_value(const Tensor& t) {
  for (std::size_t i = 1; i < t.size(); ++i)
    if (!t[i].is_zero()) return std::nullopt;
  return t[0];
}

// Radical leaf: base^(p/q) with base rational, p/q reduced. `ctx` must
// already contain every prime of |base| (collection pass guarantees it).
Result<Tensor> radical_leaf(const TensorCtx& ctx, const Rational& base, const Rational& exp) {
  auto err = [](ErrorCode c, const std::string& m) {
    return Result<Tensor>::make_err(c, m);
  };
  if (base.is_zero()) {
    if (exp.is_negative() || rat_is_zero(exp)) return err(ErrorCode::DivisionByZero, "0 raised to non-positive power");
    return Result<Tensor>::make_ok(tensor_zero(ctx));
  }
  if (exp.is_integer()) {
    const auto e64 = rat_as_int64(exp);
    if (!e64) return err(ErrorCode::BudgetExceeded, "integer exponent out of range");
    if (const auto v = rational_pow_int(base, *e64))
      return Result<Tensor>::make_ok(tensor_const(ctx, *v));
    return err(ErrorCode::BudgetExceeded, "rational power computation failed");
  }
  const auto q_opt = rat_as_int64(Rational{exp.denominator()});
  const auto p_opt = rat_as_int64(exp.numerator());
  if (!q_opt || !p_opt || *q_opt < 1) return err(ErrorCode::BudgetExceeded, "rational exponent out of range");
  const int64_t q = *q_opt;
  const int64_t p = *p_opt;
  if (base.is_negative()) {
    // Odd denominator: engine real-root convention (DEC-02: the real
    // odd root, sign = sign(base)^p), NOT the principal complex root.
    // Even denominator 2 below is principal (sqrt(-4) == 2*I); every
    // other even denominator needs a root of unity and is refused.
    if (q % 2 == 1) {
      const auto pos = radical_leaf(ctx, detail::r_abs(base), exp);
      if (!pos.ok) return pos;
      if (p % 2 != 0) return Result<Tensor>::make_ok(tensor_neg(pos.value));
      return pos;
    }
    if (q == 2) {
      const auto pos = radical_leaf(ctx, detail::r_abs(base), exp);
      if (!pos.ok) return pos;
      Tensor i_elem = tensor_zero(ctx);
      i_elem[ctx.encode(1, std::vector<int>(ctx.primes.size(), 0))] = Rational{1};
      const auto ipow = tensor_pow_int(ctx, i_elem, p);
      if (!ipow) return err(ErrorCode::InternalInvariant, "I^p computation failed");
      return Result<Tensor>::make_ok(tensor_mul(ctx, pos.value, *ipow));
    }
    return err(ErrorCode::Unsupported,
               "negative base with even denominator != 2 needs a root of unity");
  }
  // Positive base: factor numerator and denominator.
  const auto num_map = factor_map(base.numerator().abs());
  const auto den_map = factor_map(base.denominator());
  if (!num_map || !den_map)
    return err(ErrorCode::Unsupported, "prime factorisation of radicand not certified");
  const int64_t scale = ctx.L / q;  // L is a multiple of q by construction
  std::vector<int> rems(ctx.primes.size(), 0);
  Rational coeff{1};
  for (std::size_t j = 0; j < ctx.primes.size(); ++j) {
    const Integer& prime = ctx.primes[j];
    auto find_exp = [](const std::map<Integer, unsigned>& m, const Integer& p) -> unsigned {
      const auto it = m.find(p);
      return it == m.end() ? 0u : it->second;
    };
    const long long f = static_cast<long long>(find_exp(*num_map, prime)) -
                        static_cast<long long>(find_exp(*den_map, prime));
    const int64_t e = static_cast<int64_t>(f) * p * scale;
    int rem = static_cast<int>(((e % ctx.L) + ctx.L) % ctx.L);
    rems[j] = rem;
    const int64_t k = (e - rem) / ctx.L;  // coeff *= prime^k
    if (k > 0) {
      coeff = detail::r_mul(coeff, Rational{prime.pow(static_cast<unsigned>(k))});
    } else if (k < 0) {
      const auto v = rational_pow_int(Rational{prime}, k);
      if (!v) return err(ErrorCode::BudgetExceeded, "radical coefficient failed");
      coeff = detail::r_mul(coeff, *v);
    }
  }
  Tensor t = tensor_zero(ctx);
  t[ctx.encode(0, rems)] = coeff;
  return Result<Tensor>::make_ok(t);
}

// ----------------------------------------------------------- collection
struct CollectState {
  bool has_i = false;
  int L = 1;
  bool bad = false;
  std::string bad_msg;
  std::set<Integer> primes;
};
void collect_walk(const Expression& e, CollectState& st) {
  if (e.is_null() || st.bad) return;
  if (is_constant_named(e, "I")) st.has_i = true;
  if (is_kind(e.type(), NumericNodeType::Complex)) st.has_i = true;
  if (is_node(e, AlgebraicNodeType::Pow)) {
    if (const auto leaf = flatten_rational_pow(e)) {
      if (!leaf->exponent.is_integer()) {
        const auto q = rat_as_int64(Rational{leaf->exponent.denominator()});
        if (!q || *q < 2) {
          st.bad = true; st.bad_msg = "rational exponent denominator out of range";
          return;
        }
        const long long g = std::gcd(static_cast<long long>(st.L), static_cast<long long>(*q));
        const long long factor = static_cast<long long>(*q) / g;
        if (factor > 64 / st.L) { st.bad = true; st.bad_msg = "lcm of exponent denominators exceeds 64"; return; }
        st.L = static_cast<int>(st.L * factor);
        // Factor the base (numerator and denominator).
        if (leaf->base.is_negative() && *q == 2) st.has_i = true;  // sqrt of a negative needs I
        if (!leaf->base.numerator().is_zero() && leaf->base.numerator().abs() != Integer{1}) {
          if (const auto m = factor_map(leaf->base.numerator().abs()))
            for (const auto& [p, c] : *m) st.primes.insert(p);
          else { st.bad = true; st.bad_msg = "prime factorisation of radicand not certified"; return; }
        }
        if (leaf->base.denominator() != Integer{1}) {
          if (const auto m = factor_map(leaf->base.denominator()))
            for (const auto& [p, c] : *m) st.primes.insert(p);
          else { st.bad = true; st.bad_msg = "prime factorisation of radicand denominator not certified"; return; }
        }
      }
    }
  }
  for (const Expression& child : e.args()) collect_walk(child, st);
}
Result<TensorCtx> collect_context(const Expression& e, const Limits& limits) {
  CollectState st;
  collect_walk(e, st);
  if (st.bad) return Result<TensorCtx>::make_err(ErrorCode::Unsupported, st.bad_msg);
  TensorCtx ctx;
  ctx.has_i = st.has_i;
  ctx.L = st.L;
  if (ctx.L > 1) ctx.primes.assign(st.primes.begin(), st.primes.end());
  if (ctx.dim() > limits.max_degree)
    return Result<TensorCtx>::make_err(ErrorCode::BudgetExceeded,
                                        "tensor dimension exceeds max_degree");
  return Result<TensorCtx>::make_ok(ctx);
}

// ------------------------------------------------------------- evaluation
Result<Tensor> eval_tensor(const TensorCtx& ctx, const Expression& e) {
  auto unsupported = [](const std::string& m) {
    return Result<Tensor>::make_err(ErrorCode::Unsupported, m);
  };
  if (e.is_null()) return unsupported("null expression");
  if (const auto r = as_rational_expr(e)) return Result<Tensor>::make_ok(tensor_const(ctx, *r));
  if (is_kind(e.type(), NumericNodeType::Approximate))
    return unsupported("floating-point node is not accepted");
  if (is_kind(e.type(), AtomicNodeType::Constant)) {
    if (is_constant_named(e, "I")) {
      Tensor t = tensor_zero(ctx);
      t[ctx.encode(1, std::vector<int>(ctx.primes.size(), 0))] = Rational{1};
      return Result<Tensor>::make_ok(t);
    }
    return unsupported("constant other than I is not algebraic by construction");
  }
  if (is_kind(e.type(), AtomicNodeType::Symbol)) {
    return unsupported("symbol present: expression must be variable-free");
  }
  if (is_kind(e.type(), NumericNodeType::Complex)) {
    const auto args = e.args();
    if (args.size() != 2) return unsupported("Complex node with != 2 parts");
    const auto re = eval_tensor(ctx, args[0]);
    if (!re.ok) return re;
    const auto im = eval_tensor(ctx, args[1]);
    if (!im.ok) return im;
    Tensor i_elem = tensor_zero(ctx);
    i_elem[ctx.encode(1, std::vector<int>(ctx.primes.size(), 0))] = Rational{1};
    return Result<Tensor>::make_ok(tensor_add(re.value, tensor_mul(ctx, im.value, i_elem)));
  }
  if (is_node(e, AlgebraicNodeType::Add)) {
    Tensor sum = tensor_zero(ctx);
    for (const Expression& child : e.args()) {
      const auto v = eval_tensor(ctx, child);
      if (!v.ok) return v;
      sum = tensor_add(sum, v.value);
    }
    return Result<Tensor>::make_ok(sum);
  }
  if (is_node(e, AlgebraicNodeType::Mul)) {
    Tensor prod = tensor_one(ctx);
    for (const Expression& child : e.args()) {
      const auto v = eval_tensor(ctx, child);
      if (!v.ok) return v;
      prod = tensor_mul(ctx, prod, v.value);
    }
    return Result<Tensor>::make_ok(prod);
  }
  if (is_node(e, AlgebraicNodeType::Pow)) {
    const auto args = e.args();
    if (args.size() != 2) return unsupported("Pow node with != 2 operands");
    const auto ex = as_rational_expr(args[1]);
    if (!ex) return unsupported("non-rational exponent");
    if (ex->is_integer()) {
      const auto e64 = rat_as_int64(*ex);
      if (!e64) return unsupported("integer exponent out of range");
      const auto base = eval_tensor(ctx, args[0]);
      if (!base.ok) return base;
      if (*e64 == 0) {
        if (tensor_is_zero(base.value))
          return Result<Tensor>::make_err(ErrorCode::Unsupported, "0^0 is undefined");
        return Result<Tensor>::make_ok(tensor_one(ctx));
      }
      if (*e64 < 0 && tensor_is_zero(base.value))
        return Result<Tensor>::make_err(ErrorCode::DivisionByZero, "zero to a negative power");
      if (const auto v = tensor_pow_int(ctx, base.value, *e64))
        return Result<Tensor>::make_ok(*v);
      return Result<Tensor>::make_err(ErrorCode::NonInvertible,
                                      "base is a zero divisor in the tensor ring");
    }
    // Non-integer rational exponent: only rational-constant bases (and
    // Pow chains over them, flattened here).
    if (const auto leaf = flatten_rational_pow(args[0])) {
      const auto total = detail::r_mul(leaf->exponent, *ex);
      return radical_leaf(ctx, leaf->base, total);
    }
    return unsupported("rational power of a non-constant algebraic base is out of scope");
  }
  if (is_kind(e.type(), FunctionalNodeType::Fn)) {
    return unsupported("function node is not algebraic by construction");
  }
  return unsupported("node type is not supported by to_algebraic");
}

// ------------------------------------------------------- polynomial parse
// Parse a rational-coefficient univariate polynomial in one dummy
// symbol. Used only for top-level RootOf.
Result<QPoly> poly_from_expression(const Expression& e) {
  auto unsupported = [](const std::string& m) {
    return Result<QPoly>::make_err(ErrorCode::Unsupported, m);
  };
  std::optional<Identifier> var;
  std::function<Result<QPoly>(const Expression&)> parse;
  parse = [&](const Expression& x) -> Result<QPoly> {
    if (const auto r = as_rational_expr(x)) return Result<QPoly>::make_ok(QPoly{*r});
    if (is_kind(x.type(), AtomicNodeType::Symbol)) {
      const auto id = x.try_symbol_identity();
      if (!id) return unsupported("bad symbol");
      if (!var) { var = *id; return Result<QPoly>::make_ok(QPoly{Rational{}, Rational{1}}); }
      if (*var != *id) return unsupported("polynomial in more than one symbol");
      return Result<QPoly>::make_ok(QPoly{Rational{}, Rational{1}});
    }
    if (is_node(x, AlgebraicNodeType::Add)) {
      QPoly sum;
      for (const Expression& child : x.args()) {
        const auto v = parse(child);
        if (!v.ok) return v;
        sum = detail::p_add(sum, v.value);
      }
      return Result<QPoly>::make_ok(sum);
    }
    if (is_node(x, AlgebraicNodeType::Mul)) {
      QPoly prod{Rational{1}};
      for (const Expression& child : x.args()) {
        const auto v = parse(child);
        if (!v.ok) return v;
        prod = detail::p_mul(prod, v.value);
      }
      return Result<QPoly>::make_ok(prod);
    }
    if (is_node(x, AlgebraicNodeType::Pow)) {
      const auto args = x.args();
      if (args.size() != 2) return unsupported("Pow node with != 2 operands");
      const auto ex = as_rational_expr(args[1]);
      const auto e64 = ex ? rat_as_int64(*ex) : std::nullopt;
      if (!ex || !e64 || *e64 < 0 || *e64 > 10000)
        return unsupported("polynomial exponent must be a non-negative integer");
      const auto base = parse(args[0]);
      if (!base.ok) return base;
      QPoly result{Rational{1}};
      for (int64_t i = 0; i < *e64; ++i) result = detail::p_mul(result, base.value);
      return Result<QPoly>::make_ok(result);
    }
    return unsupported("polynomial parse: unsupported node");
  };
  return parse(e);
}
Result<Number> to_algebraic_rootof(const Expression& e, const Limits& limits) {
  const auto args = e.args();
  if (args.size() != 2) return Result<Number>::make_err(ErrorCode::Unsupported, "RootOf needs 2 operands");
  const auto idx = as_rational_expr(args[1]);
  const auto idx64 = idx ? rat_as_int64(*idx) : std::nullopt;
  if (!idx || !idx64 || *idx64 < 0 || *idx64 > 4294967295LL)
    return Result<Number>::make_err(ErrorCode::Unsupported, "RootOf index must be a non-negative integer");
  const auto poly = poly_from_expression(args[0]);
  if (!poly.ok) return Result<Number>::make_err(poly.error.code, poly.error.message);
  return rootof(poly.value, static_cast<uint32_t>(*idx64), limits);
}


// ------------------------------------------------ RootOf arithmetic ----
// Expressions built from a SINGLE RootOf atom with rational constants
// via Add/Mul and integer Pow (including division, represented as a
// negative integer Pow) are rational functions of that root. Reduce
// them modulo the root's minpoly in Q[t]/m (proved irreducible by
// make_field) and evaluate with eval_at: no radical form is ever
// assumed, so this works for non-radical minima such as t^5-t-1.
bool contains_rootof(const Expression& e) {
  if (is_node(e, AlgebraicNodeType::RootOf)) return true;
  for (const Expression& child : e.args())
    if (contains_rootof(child)) return true;
  return false;
}
struct RootOfAtom {
  QPoly poly;
  std::uint32_t index = 0;
  Expression expr;
  bool set = false;
};
struct RatFunc {
  QPoly num;
  QPoly den;  // never empty (zero polynomial)
};
std::optional<RatFunc> ratfunc_pow(RatFunc base, int64_t e) {
  if (e < 0) std::swap(base.num, base.den);
  const int64_t n = e < 0 ? -e : e;
  if (n > 1000) return std::nullopt;
  RatFunc result{QPoly{Rational{1}}, QPoly{Rational{1}}};
  for (int64_t i = 0; i < n; ++i) {
    result.num = detail::p_mul(result.num, base.num);
    result.den = detail::p_mul(result.den, base.den);
    detail::trim(result.num);
    detail::trim(result.den);
    if (result.num.size() > 2048 || result.den.size() > 2048) return std::nullopt;
    if (result.den.empty()) return std::nullopt;
  }
  return result;
}
std::optional<RatFunc> parse_ratfunc(const Expression& e, RootOfAtom& atom) {
  if (const auto r = as_rational_expr(e)) return RatFunc{QPoly{*r}, QPoly{Rational{1}}};
  if (is_node(e, AlgebraicNodeType::RootOf)) {
    const auto args = e.args();
    if (args.size() != 2) return std::nullopt;
    const auto idx = as_rational_expr(args[1]);
    const auto idx64 = idx ? rat_as_int64(*idx) : std::nullopt;
    if (!idx || !idx64 || *idx64 < 0 || *idx64 > 4294967295LL) return std::nullopt;
    const auto poly = poly_from_expression(args[0]);
    if (!poly.ok) return std::nullopt;
    if (!atom.set) {
      atom.set = true;
      atom.poly = poly.value;
      atom.index = static_cast<std::uint32_t>(*idx64);
      atom.expr = e;
    } else if (atom.poly != poly.value || atom.index != static_cast<std::uint32_t>(*idx64)) {
      return std::nullopt;  // two different RootOf atoms: compositum
    }
    return RatFunc{QPoly{Rational{}, Rational{1}}, QPoly{Rational{1}}};
  }
  if (is_node(e, AlgebraicNodeType::Add)) {
    RatFunc result{QPoly{}, QPoly{Rational{1}}};
    for (const Expression& child : e.args()) {
      const auto c = parse_ratfunc(child, atom);
      if (!c) return std::nullopt;
      result.num = detail::p_add(detail::p_mul(result.num, c->den),
                                 detail::p_mul(c->num, result.den));
      result.den = detail::p_mul(result.den, c->den);
      detail::trim(result.num);
      detail::trim(result.den);
      if (result.den.empty()) return std::nullopt;
    }
    return result;
  }
  if (is_node(e, AlgebraicNodeType::Mul)) {
    RatFunc result{QPoly{Rational{1}}, QPoly{Rational{1}}};
    for (const Expression& child : e.args()) {
      const auto c = parse_ratfunc(child, atom);
      if (!c) return std::nullopt;
      result.num = detail::p_mul(result.num, c->num);
      result.den = detail::p_mul(result.den, c->den);
      detail::trim(result.num);
      detail::trim(result.den);
      if (result.den.empty()) return std::nullopt;
    }
    return result;
  }
  if (is_node(e, AlgebraicNodeType::Pow)) {
    const auto args = e.args();
    if (args.size() != 2) return std::nullopt;
    const auto ex = as_rational_expr(args[1]);
    const auto e64 = ex ? rat_as_int64(*ex) : std::nullopt;
    if (!ex || !e64 || !ex->is_integer() || *e64 > 10000 || *e64 < -10000) return std::nullopt;
    const auto base = parse_ratfunc(args[0], atom);
    if (!base) return std::nullopt;
    return ratfunc_pow(*base, *e64);
  }
  return std::nullopt;
}
Result<Number> to_algebraic_rootof_arith(const Expression& e, const Limits& limits) {
  RootOfAtom atom;
  const auto fn = parse_ratfunc(e, atom);
  if (!fn || !atom.set)
    return Result<Number>::make_err(ErrorCode::Unsupported,
                                    "expression in a RootOf atom is not a rational function of a single root");
  const auto a = to_algebraic_rootof(atom.expr, limits);
  if (!a.ok) return Result<Number>::make_err(a.error.code, a.error.message);
  const QPoly& m = a.value.minpoly();
  QPoly num_r = detail::p_rem(fn->num, m);
  QPoly den_r = detail::p_rem(fn->den, m);
  detail::trim(num_r);
  detail::trim(den_r);
  if (den_r.empty())
    return Result<Number>::make_err(ErrorCode::DivisionByZero,
                                    "RootOf denominator vanishes at the root");
  if (num_r.empty()) return Result<Number>::make_ok(from_rational_number(Rational{}));
  const auto field = make_field(m, limits);
  if (!field.ok) return Result<Number>::make_err(field.error.code, field.error.message);
  const auto num_elem = from_coefficients(field.value, num_r, limits);
  if (!num_elem.ok) return Result<Number>::make_err(num_elem.error.code, num_elem.error.message);
  const auto den_elem = from_coefficients(field.value, den_r, limits);
  if (!den_elem.ok) return Result<Number>::make_err(den_elem.error.code, den_elem.error.message);
  const auto value = div(num_elem.value, den_elem.value);
  if (!value.ok) return Result<Number>::make_err(value.error.code, value.error.message);
  QPoly coeffs = value.value.coefficients();
  detail::trim(coeffs);
  return eval_at(a.value, coeffs);
}

// --------------------------------------------------- nested radicals ----
// Real radical towers built from rational constants by Add/Mul and
// sqrt of a sub-tower (affine steps only: a + b*B). Each step keeps
// a monic minpoly plus an isolating interval: affine steps shift and
// scale the minpoly; sqrt(B) composes B's minpoly with z^2 and picks
// the unique root whose square equals B (via equal()), certifying the
// principal real root. Complex radicands and sums of two different
// radicals are refused (tensor ring / Unsupported), never guessed.
struct TowerValue {
  QPoly poly;  // monic irreducible; for a point, t - c
  RationalInterval interval;
  bool point = false;
  Rational point_value{};
};
TowerValue tower_rational(const Rational& c) {
  TowerValue v;
  v.poly = {detail::r_neg(c), Rational{1}};
  v.interval = *RationalInterval::build(c, c);
  v.point = true;
  v.point_value = c;
  return v;
}
std::optional<TowerValue> tower_affine(const TowerValue& v, const Rational& a, const Rational& b) {
  if (b.is_zero()) return std::nullopt;
  if (v.point) return tower_rational(detail::r_add(a, detail::r_mul(b, v.point_value)));
  const std::size_t deg = v.poly.size() - 1;
  QPoly result;
  QPoly shift_pow{Rational{1}};  // (t - a)^i
  for (std::size_t i = 0; i <= deg; ++i) {
    const auto coeff = rational_pow_int(b, static_cast<int64_t>(deg - i));
    if (!coeff) return std::nullopt;
    QPoly term = detail::p_scale(shift_pow, detail::r_mul(v.poly[i], *coeff));
    result = detail::p_add(result, term);
    shift_pow = detail::p_mul(shift_pow, QPoly{detail::r_neg(a), Rational{1}});
  }
  detail::trim(result);
  if (result.empty() || result.size() != deg + 1 || !result.back().is_one()) return std::nullopt;
  Rational lo = detail::r_add(a, detail::r_mul(b, v.interval.lower()));
  Rational hi = detail::r_add(a, detail::r_mul(b, v.interval.upper()));
  if (b.is_negative()) std::swap(lo, hi);
  const auto iv = RationalInterval::build(lo, hi);
  if (!iv) return std::nullopt;
  TowerValue out;
  out.poly = std::move(result);
  out.interval = *iv;
  out.point = false;
  return out;
}
std::optional<TowerValue> tower_sqrt(const TowerValue& v, const Limits& limits) {
  if (v.point) {
    if (v.point_value.is_negative()) return std::nullopt;
    if (const auto root = exact_sqrt(v.point_value)) return tower_rational(*root);
    TowerValue out;
    out.poly = {detail::r_neg(v.point_value), Rational{}, Rational{1}};
    const auto iv = RationalInterval::build(Rational{}, detail::r_add(v.point_value, Rational{1}));
    if (!iv) return std::nullopt;
    out.interval = *iv;
    out.point = false;
    return out;
  }
  auto bnum = root_in_interval(v.poly, v.interval.lower(), v.interval.upper(), limits);
  if (!bnum.ok) return std::nullopt;
  if (bnum.value.point_exact()) {
    if (bnum.value.interval().lower().is_negative()) return std::nullopt;
    return tower_sqrt(tower_rational(bnum.value.interval().lower()), limits);
  }
  // Refine the isolating interval of B until positivity is certified.
  Number refined = bnum.value;
  static constexpr std::uint32_t kBits[] = {8, 12, 16, 24, 32, 48, 64, 96};
  for (const std::uint32_t bits : kBits) {
    if (refined.interval().lower() > Rational{}) break;
    const auto iv = isolate_real(refined, bits, limits);
    if (!iv.ok) return std::nullopt;
    refined.interval_ = iv.value;
  }
  if (!(refined.interval().lower() > Rational{})) return std::nullopt;  // B <= 0 unproved-positive
  const std::size_t deg = v.poly.size() - 1;
  QPoly composed(2 * deg + 1, Rational{});
  for (std::size_t i = 0; i <= deg; ++i) composed[2 * i] = v.poly[i];
  const auto roots = roots_real(composed, limits);
  if (!roots.ok) return std::nullopt;
  for (const RealRoot& rr : roots.value) {
    const Number& cand = rr.number;
    // Exact sign, not an interval endpoint test: roots_real intervals
    // may touch 0 as an endpoint, and both +/- roots square to B.
    const auto cand_sign = sign(cand);
    if (!cand_sign.ok || cand_sign.value <= 0) continue;  // negative (or zero) root
    if (cand.point_exact() && cand.interval().lower() < Rational{}) continue;
    const auto squared = pow(cand, 2);
    if (!squared.ok) continue;
    const auto eq = equal(squared.value, refined);
    if (eq.ok && eq.value == Truth::True) {
      TowerValue out;
      out.poly = cand.minpoly();
      out.interval = cand.interval();
      out.point = cand.point_exact();
      if (out.point) out.point_value = cand.interval().lower();
      return out;
    }
  }
  return std::nullopt;
}
std::optional<std::pair<Rational, Expression>> coeff_times_sqrt(const Expression& e) {
  std::function<std::optional<std::pair<Rational, Expression>>(const Expression&)> go =
      [&](const Expression& x) -> std::optional<std::pair<Rational, Expression>> {
    if (is_node(x, AlgebraicNodeType::Pow)) {
      const auto args = x.args();
      if (args.size() == 2) {
        if (const auto ex = as_rational_expr(args[1])) {
          if (*ex == Rational{Integer{1}, Integer{2}}) return std::make_pair(Rational{1}, args[0]);
        }
      }
      return std::nullopt;
    }
    if (is_node(x, AlgebraicNodeType::Mul)) {
      Rational coeff{1};
      bool found = false;
      Expression base;
      for (const Expression& f : x.args()) {
        if (const auto r = as_rational_expr(f)) {
          coeff = detail::r_mul(coeff, *r);
          continue;
        }
        const auto sub = go(f);
        if (!sub) return std::nullopt;
        if (found) return std::nullopt;
        found = true;
        coeff = detail::r_mul(coeff, sub->first);
        base = sub->second;
      }
      if (!found) return std::nullopt;
      return std::make_pair(coeff, base);
    }
    return std::nullopt;
  };
  return go(e);
}
std::optional<TowerValue> tower_parse(const Expression& e, const Limits& limits) {
  std::function<std::optional<TowerValue>(const Expression&)> go =
      [&](const Expression& x) -> std::optional<TowerValue> {
    if (const auto r = as_rational_expr(x)) return tower_rational(*r);
    if (is_node(x, AlgebraicNodeType::Add)) {
      Rational a{};
      bool have_radical = false;
      TowerValue inner;
      Rational coeff;
      for (const Expression& child : x.args()) {
        if (const auto r = as_rational_expr(child)) {
          a = detail::r_add(a, *r);
          continue;
        }
        const auto cs = coeff_times_sqrt(child);
        if (!cs) return std::nullopt;
        if (have_radical) return std::nullopt;  // two different radicals
        const auto radicand = go(cs->second);
        if (!radicand) return std::nullopt;
        const auto v = tower_sqrt(*radicand, limits);
        if (!v) return std::nullopt;
        have_radical = true;
        inner = *v;
        coeff = cs->first;
      }
      if (!have_radical) return tower_rational(a);
      return tower_affine(inner, a, coeff);
    }
    if (is_node(x, AlgebraicNodeType::Mul)) {
      Rational product{1};
      bool have_nonrat = false;
      TowerValue nonrat;
      for (const Expression& child : x.args()) {
        if (const auto r = as_rational_expr(child)) {
          product = detail::r_mul(product, *r);
          continue;
        }
        const auto v = go(child);
        if (!v) return std::nullopt;
        if (have_nonrat) return std::nullopt;  // product of two radicals
        have_nonrat = true;
        nonrat = *v;
      }
      if (!have_nonrat) return tower_rational(product);
      return tower_affine(nonrat, Rational{}, product);
    }
    if (is_node(x, AlgebraicNodeType::Pow)) {
      const auto args = x.args();
      if (args.size() == 2) {
        if (const auto ex = as_rational_expr(args[1])) {
          if (*ex == Rational{Integer{1}, Integer{2}}) {
            const auto base = go(args[0]);
            if (!base) return std::nullopt;
            return tower_sqrt(*base, limits);
          }
        }
      }
      return std::nullopt;
    }
    return std::nullopt;
  };
  return go(e);
}
Result<Number> tower_to_number(const Expression& e, const Limits& limits) {
  const auto v = tower_parse(e, limits);
  if (!v) return Result<Number>::make_err(ErrorCode::Unsupported, "nested radical tower not in affine/sqrt form");
  if (v->point) return Result<Number>::make_ok(from_rational_number(v->point_value));
  return root_in_interval(v->poly, v->interval.lower(), v->interval.upper(), limits);
}
// sqrt((F^m)^(1/2)) with even m: principal value is |F|^(m/2).
Result<Number> square_power_abs(const Expression& e, const Limits& limits) {
  auto unsupported = [](const std::string& m) {
    return Result<Number>::make_err(ErrorCode::Unsupported, m);
  };
  if (!is_node(e, AlgebraicNodeType::Pow)) return unsupported("not a Pow");
  const auto args = e.args();
  if (args.size() != 2) return unsupported("Pow needs 2 operands");
  const auto ex = as_rational_expr(args[1]);
  if (!ex || (*ex != Rational{Integer{1}, Integer{2}} && *ex != Rational{Integer{-1}, Integer{2}}))
    return unsupported("square_power_abs: exponent must be +/-1/2");
  if (!is_node(args[0], AlgebraicNodeType::Pow)) return unsupported("square_power_abs: base must be a Pow");
  const auto inner = args[0].args();
  if (inner.size() != 2) return unsupported("square_power_abs: inner Pow needs 2 operands");
  const auto mexp = as_rational_expr(inner[1]);
  const auto m64 = mexp ? rat_as_int64(*mexp) : std::nullopt;
  if (!mexp || !mexp->is_integer() || !m64 || *m64 == 0 || *m64 % 2 != 0 || *m64 > 1000 || *m64 < -1000)
    return unsupported("square_power_abs: inner exponent must be a nonzero even integer");
  const auto f = to_algebraic(inner[0], limits);
  if (!f.ok) return Result<Number>::make_err(f.error.code, f.error.message);
  if (f.value.has_complex_box()) return unsupported("square_power_abs: base is complex");
  const auto h = pow(f.value, *m64 / 2);
  if (!h.ok) return Result<Number>::make_err(h.error.code, h.error.message);
  const auto s = sign(h.value);
  if (!s.ok) return Result<Number>::make_err(s.error.code, s.error.message);
  Result<Number> abs_h = s.value < 0 ? neg(h.value) : h;
  if (!abs_h.ok) return Result<Number>::make_err(abs_h.error.code, abs_h.error.message);
  if (*ex == Rational{Integer{-1}, Integer{2}}) return inv(abs_h.value);
  return abs_h;
}

// ------------------------------------------------------- tensor -> Number
std::optional<RationalInterval> widen_if_point(const RationalInterval& iv, std::uint32_t bits) {
  if (!iv.is_point()) return iv;
  const Rational delta(Integer{1}, Integer{2}.pow(bits));
  const auto out = RationalInterval::build(detail::r_sub(iv.lower(), delta),
                                           detail::r_add(iv.upper(), delta));
  return out;
}
// Evaluate a (real) tensor element as an interval in the generator
// intervals. `want_i` selects the monomials with i_exp == want_i.
std::optional<RationalInterval> eval_interval(const TensorCtx& ctx, const Tensor& t,
                                              const std::vector<RationalInterval>& gen_iv,
                                              int want_i) {
  RationalInterval sum = *RationalInterval::build(Rational{}, Rational{});
  for (std::size_t idx = 0; idx < t.size(); ++idx) {
    if (t[idx].is_zero()) continue;
    int ie; std::vector<int> exps;
    ctx.decode(idx, ie, exps);
    if (ie != want_i) continue;
    RationalInterval term = *RationalInterval::build(t[idx], t[idx]);
    for (std::size_t j = 0; j < exps.size(); ++j) {
      for (int k = 0; k < exps[j]; ++k) term = term.mul(gen_iv[j]);
    }
    sum = sum.add(term);
  }
  return sum;
}
Result<QPoly> minpoly_of_tensor(const TensorCtx& ctx, const Tensor& z) {
  const std::size_t d = ctx.dim();
  std::vector<std::vector<Rational>> powers;
  powers.push_back(tensor_one(ctx));
  Tensor cur = tensor_one(ctx);
  for (std::size_t deg = 1; deg <= d; ++deg) {
    cur = tensor_mul(ctx, cur, z);
    powers.push_back(cur);
    // Solve sum_{i<deg} c_i * powers[i] = -powers[deg].
    std::vector<std::vector<Rational>> mat(d, std::vector<Rational>(deg));
    std::vector<Rational> rhs(d);
    for (std::size_t i = 0; i < d; ++i) {
      for (std::size_t j = 0; j < deg; ++j) mat[i][j] = powers[j][i];
      rhs[i] = detail::r_neg(powers[deg][i]);
    }
    if (const auto sol = solve_linear_system(mat, rhs)) {
      QPoly mp = *sol;
      mp.push_back(Rational{1});
      detail::trim(mp);
      return Result<QPoly>::make_ok(std::move(mp));
    }
  }
  return Result<QPoly>::make_err(ErrorCode::InternalInvariant, "no dependence by dimension");
}
Result<Number> tensor_to_number(const TensorCtx& ctx, const Tensor& z, const Limits& limits) {
  if (const auto r = tensor_rational_value(z)) {
    if (ctx.has_i) {
      // A rational value inside the complex tensor: only when every
      // non-constant coefficient vanishes (tensor_rational_value
      // checks exactly that).
      return Result<Number>::make_ok(from_rational_number(*r));
    }
    return Result<Number>::make_ok(from_rational_number(*r));
  }
  const auto mp = minpoly_of_tensor(ctx, z);
  if (!mp.ok) return Result<Number>::make_err(mp.error.code, mp.error.message);
  // Split into real and imaginary parts (without I / with I).
  Tensor real_part = tensor_zero(ctx);
  Tensor imag_part = tensor_zero(ctx);
  for (std::size_t i = 0; i < z.size(); ++i) {
    int ie; std::vector<int> exps;
    ctx.decode(i, ie, exps);
    if (ie == 0) real_part[i] = z[i];
    else imag_part[i] = z[i];
  }
  const bool is_complex = !tensor_is_zero(imag_part);
  // Generator numbers p^(1/L), positive real roots.
  std::vector<Number> gen_numbers;
  std::vector<RationalInterval> gen_iv;
  for (const Integer& prime : ctx.primes) {
    QPoly poly(static_cast<std::size_t>(ctx.L) + 1, Rational{});
    poly[0] = detail::r_neg(Rational{prime});
    poly[static_cast<std::size_t>(ctx.L)] = Rational{1};
    const auto num = root_in_interval(poly, Rational{}, Rational{prime + Integer{1}}, limits);
    if (!num.ok) return Result<Number>::make_err(num.error.code, num.error.message);
    gen_numbers.push_back(num.value);
    gen_iv.push_back(num.value.interval());
  }
  static constexpr std::uint32_t kBits[] = {8, 12, 16, 24, 32, 48, 64, 96};
  Result<Number> last = Result<Number>::make_err(ErrorCode::BudgetExceeded, "isolation failed");
  for (const std::uint32_t bits : kBits) {
    if (!is_complex) {
      const auto iv = eval_interval(ctx, z, gen_iv, 0);
      if (!iv) return Result<Number>::make_err(ErrorCode::BudgetExceeded, "interval evaluation failed");
      const auto widened = widen_if_point(*iv, bits);
      if (!widened) return Result<Number>::make_err(ErrorCode::BudgetExceeded, "interval widening failed");
      last = root_in_interval(mp.value, widened->lower(), widened->upper(), limits);
      if (last.ok) return last;
    } else {
      const auto re = eval_interval(ctx, real_part, gen_iv, 0);
      const auto im = eval_interval(ctx, imag_part, gen_iv, 1);
      if (!re || !im) return Result<Number>::make_err(ErrorCode::BudgetExceeded, "interval evaluation failed");
      const auto re_w = widen_if_point(*re, bits);
      const auto im_w = widen_if_point(*im, bits);
      if (!re_w || !im_w) return Result<Number>::make_err(ErrorCode::BudgetExceeded, "interval widening failed");
      last = root_in_box(mp.value, *re_w, *im_w, limits);
      if (last.ok) return last;
    }
    // Refine generator intervals for the next attempt.
    bool refined = false;
    for (std::size_t i = 0; i < gen_numbers.size(); ++i) {
      const auto r = isolate_real(gen_numbers[i], bits, limits);
      if (!r.ok) return Result<Number>::make_err(r.error.code, r.error.message);
      gen_iv[i] = r.value;
      refined = true;
    }
    (void)refined;
  }
  return last;
}

// ------------------------------------------------- Number-level Pow ----
// Branch-policy routing for Pow (see file header). The nth-root TU is
// reached only through a weak function pointer: when
// algebraic_nthroot.cpp is linked (standalone test line) the pointer
// is non-null and this path runs; otherwise pow_via_number fails
// honestly and to_algebraic falls through to the tensor/tower paths.
using RationalPowNumberFn =
    Result<Number> (*)(const Number&, const Rational&, BranchPolicy, const Limits&);
RationalPowNumberFn rational_pow_number_fn() {
  RationalPowNumberFn fn = &pow;
  return fn;
}
using ComposeEmbeddedFn = Result<EmbeddedCompositum> (*)(const EmbeddedField&,
                                                          const EmbeddedField&,
                                                          const Limits&);
ComposeEmbeddedFn compose_embedded_fn() {
  ComposeEmbeddedFn fn = &compose_embedded;
  return fn;
}
bool number_is_provably_real(const Number& a) {
  if (!a.has_complex_box()) return true;
  const auto r = is_real(a);
  return r.ok && r.value;
}
BranchPolicy pow_policy_for(const Number& base, const Rational& exponent) {
  if (exponent.is_integer()) return BranchPolicy::PrincipalComplex;
  const bool odd_denominator =
      exponent.denominator() % Integer{2} != Integer{0};
  if (odd_denominator && number_is_provably_real(base))
    return BranchPolicy::RealRoot;  // DEC-02 real-root convention
  return BranchPolicy::PrincipalComplex;
}
// nth_root/pow return complex-box Numbers even for real roots
// (via roots_complex); the tensor/tower paths return real-interval
// Numbers, and `equal`/`from_algebraic` treat the two forms
// differently. Re-isolate a provably real result as a real Number
// whenever its Re interval (refined if needed) isolates it; on
// failure keep the box result (still exact, just boxed).
Result<Number> canonicalize_real_number(const Number& r, const Limits& limits) {
  if (!r.has_complex_box()) return Result<Number>::make_ok(r);
  const auto real = is_real(r);
  if (!real.ok || !real.value) return Result<Number>::make_ok(r);
  const RationalInterval first = r.re_interval();
  if (const auto c = root_in_interval(r.minpoly(), first.lower(), first.upper(), limits); c.ok)
    return c;
  for (const std::uint32_t bits : {8u, 16u, 32u, 64u, 96u, 128u}) {
    const auto refined = isolate_real(r, bits, limits);
    if (!refined.ok) break;
    if (const auto c = root_in_interval(r.minpoly(), refined.value.lower(),
                                        refined.value.upper(), limits); c.ok)
      return c;
  }
  return Result<Number>::make_ok(r);
}
Result<Number> pow_via_number(const Expression& expr, const Limits& limits) {
  const auto args = expr.args();
  if (args.size() != 2)
    return Result<Number>::make_err(ErrorCode::Unsupported, "Pow node with != 2 operands");
  const auto ex = as_rational_expr(args[1]);
  if (!ex)
    return Result<Number>::make_err(ErrorCode::Unsupported, "non-rational exponent");
  const RationalPowNumberFn fn = rational_pow_number_fn();
  if (!fn)
    return Result<Number>::make_err(ErrorCode::Unsupported,
                                    "Number rational pow not linked (algebraic_nthroot.cpp)");
  const auto base = to_algebraic(args[0], limits);
  if (!base.ok) return Result<Number>::make_err(base.error.code, base.error.message);
  if (ex->is_zero() && base.value.point_exact() &&
      base.value.interval().lower().is_zero())
    return Result<Number>::make_err(ErrorCode::Unsupported, "0^0 is undefined");
  const auto r = fn(base.value, *ex, pow_policy_for(base.value, *ex), limits);
  if (!r.ok) return r;
  return canonicalize_real_number(r.value, limits);
}

// ------------------------------------------- two-field compositum ----
// Q[x]/(m1) x Q[y]/(m2) tensor used only to combine two real Numbers
// whose fields differ (the fallback when compose_embedded is not
// linked). The first linear dependence of 1, theta, theta^2, ... in
// the tensor ring gives an annihilator of theta = x +/- y (or x*y);
// the embedding is then certified by isolating theta in the
// sum/product interval, exactly as tensor_to_number does.
struct TwoFieldCtx {
  QPoly m1;
  QPoly m2;
  std::size_t d1 = 0;
  std::size_t d2 = 0;
  std::size_t index(std::size_t i, std::size_t j) const { return i * d2 + j; }
};
using TwoVec = std::vector<Rational>;
TwoVec two_vec_zero(const TwoFieldCtx& ctx) { return TwoVec(ctx.d1 * ctx.d2, Rational{}); }
TwoVec two_mul(const TwoFieldCtx& ctx, const TwoVec& a, const TwoVec& b) {
  const std::size_t w1 = 2 * ctx.d1;
  const std::size_t w2 = 2 * ctx.d2;
  std::vector<std::vector<Rational>> acc(w1, std::vector<Rational>(w2, Rational{}));
  for (std::size_t ia = 0; ia < ctx.d1; ++ia)
    for (std::size_t ja = 0; ja < ctx.d2; ++ja) {
      if (a[ctx.index(ia, ja)].is_zero()) continue;
      for (std::size_t ib = 0; ib < ctx.d1; ++ib)
        for (std::size_t jb = 0; jb < ctx.d2; ++jb) {
          if (b[ctx.index(ib, jb)].is_zero()) continue;
          acc[ia + ib][ja + jb] = detail::r_add(
              acc[ia + ib][ja + jb],
              detail::r_mul(a[ctx.index(ia, ja)], b[ctx.index(ib, jb)]));
        }
    }
  // Reduce x^i, i >= d1, descending: x^d1 = -sum_k m1[k] x^k.
  for (std::size_t i = w1; i-- > ctx.d1;) {
    for (std::size_t j = 0; j < w2; ++j) {
      if (acc[i][j].is_zero()) continue;
      const Rational c = acc[i][j];
      acc[i][j] = Rational{};
      for (std::size_t k = 0; k < ctx.d1; ++k)
        acc[i - ctx.d1 + k][j] =
            detail::r_sub(acc[i - ctx.d1 + k][j], detail::r_mul(c, ctx.m1[k]));
    }
  }
  // Reduce y^j, j >= d2, descending: y^d2 = -sum_k m2[k] y^k.
  for (std::size_t i = 0; i < w1; ++i) {
    for (std::size_t j = w2; j-- > ctx.d2;) {
      if (acc[i][j].is_zero()) continue;
      const Rational c = acc[i][j];
      acc[i][j] = Rational{};
      for (std::size_t k = 0; k < ctx.d2; ++k)
        acc[i][j - ctx.d2 + k] =
            detail::r_sub(acc[i][j - ctx.d2 + k], detail::r_mul(c, ctx.m2[k]));
    }
  }
  TwoVec out = two_vec_zero(ctx);
  for (std::size_t i = 0; i < ctx.d1; ++i)
    for (std::size_t j = 0; j < ctx.d2; ++j) out[ctx.index(i, j)] = acc[i][j];
  return out;
}
Result<QPoly> two_field_minpoly(const TwoFieldCtx& ctx, const TwoVec& theta) {
  const std::size_t dim = ctx.d1 * ctx.d2;
  std::vector<TwoVec> powers;
  powers.push_back(two_vec_zero(ctx));
  powers.back()[ctx.index(0, 0)] = Rational{1};
  TwoVec cur = powers.back();
  for (std::size_t deg = 1; deg <= dim; ++deg) {
    cur = two_mul(ctx, cur, theta);
    powers.push_back(cur);
    std::vector<std::vector<Rational>> mat(dim, std::vector<Rational>(deg));
    std::vector<Rational> rhs(dim);
    for (std::size_t row = 0; row < dim; ++row) {
      for (std::size_t j = 0; j < deg; ++j) mat[row][j] = powers[j][row];
      rhs[row] = detail::r_neg(powers[deg][row]);
    }
    if (const auto sol = solve_linear_system(mat, rhs)) {
      QPoly mp = *sol;
      mp.push_back(Rational{1});
      detail::trim(mp);
      return Result<QPoly>::make_ok(std::move(mp));
    }
  }
  return Result<QPoly>::make_err(ErrorCode::InternalInvariant,
                                 "two-field: no dependence by dimension");
}
Result<Number> isolate_real_combination(const QPoly& poly, Number a, Number b,
                                        bool is_add, const Limits& limits) {
  Result<Number> last = Result<Number>::make_err(ErrorCode::BudgetExceeded,
                                                 "combination isolation failed");
  static constexpr std::uint32_t kBits[] = {8, 12, 16, 24, 32, 48, 64, 96};
  for (const std::uint32_t bits : kBits) {
    RationalInterval iv = is_add ? a.interval().add(b.interval())
                                 : a.interval().mul(b.interval());
    if (const auto widened = widen_if_point(iv, bits)) {
      last = root_in_interval(poly, widened->lower(), widened->upper(), limits);
      if (last.ok) return last;
    }
    const auto ra = isolate_real(a, bits, limits);
    if (!ra.ok) return Result<Number>::make_err(ra.error.code, ra.error.message);
    a.interval_ = ra.value;
    const auto rb = isolate_real(b, bits, limits);
    if (!rb.ok) return Result<Number>::make_err(rb.error.code, rb.error.message);
    b.interval_ = rb.value;
  }
  return last;
}
Result<Number> combine_via_two_field_tensor(const Number& a, const Number& b,
                                            bool is_add, const Limits& limits) {
  if (!number_is_provably_real(a) || !number_is_provably_real(b))
    return Result<Number>::make_err(ErrorCode::Unsupported,
                                    "two-field tensor fallback: non-real operand");
  TwoFieldCtx ctx;
  ctx.m1 = a.minpoly();
  ctx.m2 = b.minpoly();
  if (ctx.m1.empty() || ctx.m2.empty())
    return Result<Number>::make_err(ErrorCode::InvalidPolynomial, "two-field: empty minpoly");
  ctx.d1 = ctx.m1.size() - 1;
  ctx.d2 = ctx.m2.size() - 1;
  if (ctx.d1 * ctx.d2 > limits.max_degree)
    return Result<Number>::make_err(ErrorCode::BudgetExceeded,
                                    "two-field degree exceeds max_degree");
  TwoVec x = two_vec_zero(ctx);
  x[ctx.index(1, 0)] = Rational{1};
  TwoVec y = two_vec_zero(ctx);
  y[ctx.index(0, 1)] = Rational{1};
  TwoVec theta;
  if (is_add) {
    theta = two_vec_zero(ctx);
    for (std::size_t i = 0; i < theta.size(); ++i)
      theta[i] = detail::r_add(x[i], y[i]);
  } else {
    theta = two_mul(ctx, x, y);
  }
  const auto mp = two_field_minpoly(ctx, theta);
  if (!mp.ok) return Result<Number>::make_err(mp.error.code, mp.error.message);
  return isolate_real_combination(mp.value, a, b, is_add, limits);
}

// Combine two Numbers via compose_embedded (when linked): evaluate
// each operand's coefficients at the compositum images, add/multiply
// the resulting Elements, and isolate the result from its interval
// (real) or box (complex). Failure is honest: the caller falls back
// to the two-field tensor.
Result<Number> combine_via_compose_embedded(const Number& a, const Number& b,
                                            bool is_add, const Limits& limits) {
  const ComposeEmbeddedFn fn = compose_embedded_fn();
  if (!fn)
    return Result<Number>::make_err(ErrorCode::Unsupported,
                                    "compose_embedded not linked");
  const auto fa = make_field(a.minpoly(), limits);
  if (!fa.ok) return Result<Number>::make_err(fa.error.code, fa.error.message);
  const auto fb = make_field(b.minpoly(), limits);
  if (!fb.ok) return Result<Number>::make_err(fb.error.code, fb.error.message);
  if (fa.value.modulus() != a.minpoly() || fb.value.modulus() != b.minpoly())
    return Result<Number>::make_err(ErrorCode::InvalidPolynomial,
                                    "compose_embedded: field modulus mismatch");
  EmbeddedField efa;
  efa.field = fa.value;
  efa.root = a;
  EmbeddedField efb;
  efb.field = fb.value;
  efb.root = b;
  const auto comp = fn(efa, efb, limits);
  if (!comp.ok) return Result<Number>::make_err(comp.error.code, comp.error.message);
  const auto ea = ::symmath::algebraic::eval(a.coefficients(), comp.value.image_first);
  if (!ea.ok) return Result<Number>::make_err(ea.error.code, ea.error.message);
  const auto eb = ::symmath::algebraic::eval(b.coefficients(), comp.value.image_second);
  if (!eb.ok) return Result<Number>::make_err(eb.error.code, eb.error.message);
  const auto res = is_add ? ::symmath::algebraic::add(ea.value, eb.value)
                          : ::symmath::algebraic::mul(ea.value, eb.value);
  if (!res.ok) return Result<Number>::make_err(res.error.code, res.error.message);
  const auto mp = ::symmath::algebraic::minpoly(res.value);
  if (!mp.ok) return Result<Number>::make_err(mp.error.code, mp.error.message);
  if (number_is_provably_real(a) && number_is_provably_real(b))
    return isolate_real_combination(mp.value, a, b, is_add, limits);
  auto box_of_number = [](const Number& n) -> std::pair<RationalInterval, RationalInterval> {
    if (n.has_complex_box()) return {n.re_interval(), n.im_interval()};
    return {n.interval(), *RationalInterval::build(Rational{}, Rational{})};
  };
  const auto [re_a, im_a] = box_of_number(a);
  const auto [re_b, im_b] = box_of_number(b);
  RationalInterval re;
  RationalInterval im;
  if (is_add) {
    re = re_a.add(re_b);
    im = im_a.add(im_b);
  } else {
    re = re_a.mul(re_b).sub(im_a.mul(im_b));
    im = re_a.mul(im_b).add(im_a.mul(re_b));
  }
  return root_in_box(mp.value, re, im, limits);
}

// Combine two Numbers: same-field Number arithmetic first, then the
// embedding-aware compositum, then the two-field tensor fallback.
Result<Number> combine_numbers(const Number& a, const Number& b, bool is_add,
                              const Limits& limits) {
  const auto direct = is_add ? ::symmath::algebraic::add(a, b)
                             : ::symmath::algebraic::mul(a, b);
  if (direct.ok) return direct;
  if (const auto r = combine_via_compose_embedded(a, b, is_add, limits); r.ok) return r;
  if (const auto r = combine_via_two_field_tensor(a, b, is_add, limits); r.ok) return r;
  return Result<Number>::make_err(ErrorCode::Unsupported,
                                  "different fields: compositum unavailable");
}

// Generic Add/Mul fallback: evaluate each child with to_algebraic
// (smaller expressions, so this terminates) and combine Numbers.
// Handles e.g. sqrt(2+sqrt(2)) + sqrt(3), whose summands come from
// the tower / tensor paths but live in different fields.
Result<Number> generic_number_eval(const Expression& e, const Limits& limits) {
  const bool is_add = is_node(e, AlgebraicNodeType::Add);
  const bool is_mul = is_node(e, AlgebraicNodeType::Mul);
  if (!is_add && !is_mul)
    return Result<Number>::make_err(ErrorCode::Unsupported,
                                    "generic eval: not Add/Mul");
  const auto args = e.args();
  if (args.empty())
    return Result<Number>::make_err(ErrorCode::Unsupported, "generic eval: empty Add/Mul");
  const auto first = to_algebraic(args[0], limits);
  if (!first.ok) return Result<Number>::make_err(first.error.code, first.error.message);
  Result<Number> acc = first;
  for (std::size_t i = 1; i < args.size(); ++i) {
    const auto child = to_algebraic(args[i], limits);
    if (!child.ok) return Result<Number>::make_err(child.error.code, child.error.message);
    acc = combine_numbers(acc.value, child.value, is_add, limits);
    if (!acc.ok) return acc;
  }
  return acc;
}

}  // namespace

// ------------------------------------------------------------- public API
Result<Number> to_algebraic(const Expression& expr, const Limits& limits) {
  if (expr.is_null())
    return Result<Number>::make_err(ErrorCode::Unsupported, "null expression");
  if (is_node(expr, AlgebraicNodeType::RootOf)) return to_algebraic_rootof(expr, limits);
  // Compound expressions in a RootOf atom are rational functions of a
  // single root; the tensor ring has no RootOf node, so this path is
  // taken before it. A parse failure is an honest Unsupported (the
  // tensor path would refuse the same expression).
  if (contains_rootof(expr)) return to_algebraic_rootof_arith(expr, limits);
  // Nested Pow(Pow(rational, _), _) is the one shape the tensor
  // ring's flattening can get *wrong* (successfully): it merges
  // ((-1)^2)^(1/2) into (-1)^1 == -1 instead of evaluating the base
  // first (1^(1/2) == 1). For that shape only, try the Number-level
  // branch-policy power first; every other Pow uses the tensor
  // primary below, whose canonical real Numbers `equal` /
  // `from_algebraic` already understand.
  if (is_node(expr, AlgebraicNodeType::Pow)) {
    const auto args = expr.args();
    if (args.size() == 2 && is_node(args[0], AlgebraicNodeType::Pow) &&
        as_rational_expr(args[1]) && flatten_rational_pow(args[0])) {
      if (const auto r = pow_via_number(expr, limits); r.ok) return r;
    }
  }
  // Primary path: prime-root tensor ring. Only when it refuses do the
  // fallback paths run, so every previously accepted expression keeps
  // its previous result exactly.
  Result<Number> primary;
  if (const auto ctx = collect_context(expr, limits); ctx.ok) {
    if (const auto value = eval_tensor(ctx.value, expr); value.ok)
      primary = tensor_to_number(ctx.value, value.value, limits);
    else
      primary = Result<Number>::make_err(value.error.code, value.error.message);
  } else {
    primary = Result<Number>::make_err(ctx.error.code, ctx.error.message);
  }
  if (primary.ok) return primary;
  if (const auto sq = square_power_abs(expr, limits); sq.ok) return sq;
  if (const auto tw = tower_to_number(expr, limits); tw.ok) return tw;
  // Pow shapes the tensor/tower paths refuse (complex bases,
  // even denominators != 2 for negative bases, powers of non-
  // constant algebraic bases): Number-level branch-policy power.
  // Success-only, so error codes from the primary path are
  // preserved whenever this also fails.
  if (is_node(expr, AlgebraicNodeType::Pow)) {
    const auto args = expr.args();
    if (args.size() == 2 && as_rational_expr(args[1])) {
      if (const auto r = pow_via_number(expr, limits); r.ok) return r;
    }
  }
  if (const auto gen = generic_number_eval(expr, limits); gen.ok) return gen;
  return primary;
}

namespace {
// Rational expression for a Rational value (presentation helper).
Expression expr_rat(const Rational& r) { return rational_expr(r); }
Expression rational_poly_expr(const QPoly& mp) {
  const Expression var = ::symmath::symbol("x");
  std::vector<Expression> terms;
  for (std::size_t i = mp.size(); i-- > 0;) {
    if (mp[i].is_zero()) continue;
    Expression term;
    if (i == 0) {
      term = expr_rat(mp[i]);
    } else if (i == 1) {
      term = mp[i] == Rational{1} ? var : ::symmath::make_mul({expr_rat(mp[i]), var});
    } else {
      term = mp[i] == Rational{1} ? ::symmath::make_pow(var, ::symmath::number(static_cast<long long>(i)))
                                   : ::symmath::make_mul({expr_rat(mp[i]),
                                                          ::symmath::make_pow(var, ::symmath::number(static_cast<long long>(i)))});
    }
    terms.push_back(term);
  }
  if (terms.empty()) return ::symmath::number(0);
  if (terms.size() == 1) return terms[0];
  return ::symmath::make_add(terms);
}
bool interval_above(const RationalInterval& iv, const Rational& r) { return iv.lower() > r; }
bool interval_below(const RationalInterval& iv, const Rational& r) { return iv.upper() < r; }
}  // namespace

Result<Expression> from_algebraic(const Number& a, const Limits& limits) {
  if (!a.valid())
    return Result<Expression>::make_err(ErrorCode::InvalidPolynomial, "invalid number");
  if (a.point_exact()) return Result<Expression>::make_ok(expr_rat(a.interval().lower()));
  const QPoly mp = a.minpoly();
  const std::size_t deg = mp.size() - 1;
  if (deg == 1) {
    // t - r with r = -mp[0].
    return Result<Expression>::make_ok(expr_rat(detail::r_neg(mp[0])));
  }
  if (!a.has_complex_box()) {
    // Real number.
    if (deg == 2) {
      const Rational r = detail::r_div(detail::r_neg(mp[1]), Rational{2}).value();
      const Rational s = detail::r_sub(detail::r_mul(r, r), mp[0]);
      if (s.is_zero()) return Result<Expression>::make_ok(expr_rat(r));
      if (s.is_negative())
        return Result<Expression>::make_err(ErrorCode::InternalInvariant,
                                            "quadratic real number with negative discriminant");
      const Expression sqrt_expr = ::symmath::sqrt(expr_rat(s));
      auto signed_form = [&](bool negative) -> Expression {
        if (r.is_zero())
          return negative ? ::symmath::make_mul({::symmath::number(-1), sqrt_expr}) : sqrt_expr;
        return negative ? (expr_rat(r) - sqrt_expr) : (expr_rat(r) + sqrt_expr);
      };
      for (const std::uint32_t bits : {8u, 16u, 32u, 64u, 128u}) {
        if (interval_below(a.interval(), r)) return Result<Expression>::make_ok(signed_form(true));
        if (interval_above(a.interval(), r)) return Result<Expression>::make_ok(signed_form(false));
        const auto refined = isolate_real(a, bits, limits);
        if (!refined.ok) return Result<Expression>::make_err(refined.error.code, refined.error.message);
        if (interval_below(refined.value, r)) return Result<Expression>::make_ok(signed_form(true));
        if (interval_above(refined.value, r)) return Result<Expression>::make_ok(signed_form(false));
      }
      return Result<Expression>::make_err(ErrorCode::BudgetExceeded,
                                          "cannot decide the sign of the quadratic radical");
    }
    // Binomial t^deg - n (n = -mp[0]).
    bool binomial = mp[0] != Rational{} && mp.back() == Rational{1};
    for (std::size_t i = 1; i < mp.size() - 1 && binomial; ++i)
      if (!mp[i].is_zero()) binomial = false;
    if (binomial) {
      const Rational base = detail::r_neg(mp[0]);
      Expression expr = ::symmath::make_pow(expr_rat(base),
                                            ::symmath::rational(1LL, static_cast<long long>(deg)));
      if (deg % 2 == 0) {
        for (const std::uint32_t bits : {8u, 16u, 32u, 64u, 128u}) {
          if (interval_below(a.interval(), Rational{}))
            return Result<Expression>::make_ok(::symmath::make_mul({::symmath::number(-1), expr}));
          if (interval_above(a.interval(), Rational{}))
            return Result<Expression>::make_ok(expr);
          const auto refined = isolate_real(a, bits, limits);
          if (!refined.ok) return Result<Expression>::make_err(refined.error.code, refined.error.message);
          if (interval_below(refined.value, Rational{}))
            return Result<Expression>::make_ok(::symmath::make_mul({::symmath::number(-1), expr}));
          if (interval_above(refined.value, Rational{}))
            return Result<Expression>::make_ok(expr);
        }
        return Result<Expression>::make_err(ErrorCode::BudgetExceeded,
                                            "cannot decide the sign of the binomial root");
      }
      return Result<Expression>::make_ok(expr);
    }
    // General real case: RootOf with distinct-real-root index.
    const auto roots = roots_real(mp, limits);
    if (!roots.ok) return Result<Expression>::make_err(roots.error.code, roots.error.message);
    std::size_t index = 0;
    for (const RealRoot& rr : roots.value) {
      const auto cmp = compare_real(rr.number, a, limits);
      if (!cmp.ok) return Result<Expression>::make_err(cmp.error.code, cmp.error.message);
      if (cmp.value == Ordering::Less) ++index;
    }
    return Result<Expression>::make_ok(::symmath::root_of(rational_poly_expr(mp),
                                                          static_cast<long long>(index)));
  }
  // Complex number with a certified box.
  if (deg == 2) {
    const Rational r = detail::r_div(detail::r_neg(mp[1]), Rational{2}).value();
    const Rational disc = detail::r_sub(detail::r_mul(r, r), mp[0]);
    if (!disc.is_negative())
      return Result<Expression>::make_err(ErrorCode::Unsupported,
                                          "complex box with non-negative discriminant");
    const Rational s = detail::r_neg(disc);
    // s is a rational square when the imaginary part is rational.
    Expression imag_part = ::symmath::make_mul({::symmath::imaginary_unit(),
                                                ::symmath::sqrt(expr_rat(s))});
    if (const auto u = exact_sqrt(s)) {
      imag_part = u->is_one() ? ::symmath::imaginary_unit()
                              : ::symmath::make_mul({::symmath::imaginary_unit(), expr_rat(*u)});
    }
    auto signed_form = [&](bool negative) -> Expression {
      if (r.is_zero())
        return negative ? ::symmath::make_mul({::symmath::number(-1), imag_part}) : imag_part;
      return negative ? (expr_rat(r) - imag_part) : (expr_rat(r) + imag_part);
    };
    if (a.im_interval().lower() > Rational{})
      return Result<Expression>::make_ok(signed_form(false));
    if (a.im_interval().upper() < Rational{})
      return Result<Expression>::make_ok(signed_form(true));
    return Result<Expression>::make_err(ErrorCode::BudgetExceeded,
                                        "cannot decide the sign of the imaginary part");
  }
  return Result<Expression>::make_err(
      ErrorCode::Unsupported,
      "complex Number of degree >= 3: RootOf index is a real-root ordering in this engine");
}

Result<Expression> algebraic_reduce(const Expression& expr, const Limits& limits) {
  const auto value = to_algebraic(expr, limits);
  if (!value.ok) return Result<Expression>::make_err(value.error.code, value.error.message);
  return from_algebraic(value.value, limits);
}

namespace {
// Flatten Mul chains into factors (nested Mul nodes included).
void flatten_mul_factors(const Expression& e, std::vector<Expression>& out) {
  if (is_node(e, AlgebraicNodeType::Mul)) {
    for (const Expression& child : e.args()) flatten_mul_factors(child, out);
  } else {
    out.push_back(e);
  }
}
// Value of a factor that is a rational constant, or a rational constant
// raised to an integer power (e.g. 7^-1); nullopt otherwise.
std::optional<Rational> rational_factor_value(const Expression& e) {
  if (const auto r = as_rational_expr(e)) return *r;
  if (is_node(e, AlgebraicNodeType::Pow)) {
    const auto args = e.args();
    if (args.size() == 2) {
      if (const auto base = as_rational_expr(args[0])) {
        if (const auto ex = as_rational_expr(args[1])) {
          const auto e64 = rat_as_int64(*ex);
          if (ex->is_integer() && e64) return rational_pow_int(*base, *e64);
        }
      }
    }
  }
  return std::nullopt;
}
// True when e == r * pi for a rational r (pi alone, r*pi, pi/r, ...).
bool parse_pi_multiple(const Expression& e, Rational& r) {
  if (is_constant_named(e, "pi")) { r = Rational{1}; return true; }
  if (!is_node(e, AlgebraicNodeType::Mul)) return false;
  std::vector<Expression> factors;
  flatten_mul_factors(e, factors);
  int pi_count = 0;
  Rational product{1};
  for (const Expression& f : factors) {
    if (is_constant_named(f, "pi")) { ++pi_count; continue; }
    const auto v = rational_factor_value(f);
    if (!v) return false;
    product = detail::r_mul(product, *v);
  }
  if (pi_count != 1) return false;
  r = product;
  return true;
}
// True when e == r * I * pi for a rational r.
bool parse_imag_pi_multiple(const Expression& e, Rational& r) {
  if (!is_node(e, AlgebraicNodeType::Mul)) return false;
  std::vector<Expression> factors;
  flatten_mul_factors(e, factors);
  int i_count = 0;
  int pi_count = 0;
  Rational product{1};
  for (const Expression& f : factors) {
    if (is_constant_named(f, "I")) { ++i_count; continue; }
    if (is_constant_named(f, "pi")) { ++pi_count; continue; }
    const auto v = rational_factor_value(f);
    if (!v) return false;
    product = detail::r_mul(product, *v);
  }
  if (i_count != 1 || pi_count != 1) return false;
  r = product;
  return true;
}
}  // namespace

Result<Truth> is_algebraic(const Expression& expr, const Limits& limits) {
  if (to_algebraic(expr, limits).ok) return Result<Truth>::make_ok(Truth::True);
  if (is_constant_named(expr, "pi") || is_constant_named(expr, "e"))
    return Result<Truth>::make_ok(Truth::False);
  if (is_kind(expr.type(), FunctionalNodeType::Fn)) {
    const auto kind = expr.try_fn_kind();
    const auto args = expr.args();
    if (kind && args.size() == 1 &&
        (*kind == FnKind::Sin || *kind == FnKind::Cos || *kind == FnKind::Tan ||
         *kind == FnKind::Exp || *kind == FnKind::Log)) {
      // Rational multiples of pi: sin/cos (and tan away from poles)
      // of r*pi are algebraic, as roots of unity combinations.
      Rational r;
      if (*kind == FnKind::Sin || *kind == FnKind::Cos) {
        if (parse_pi_multiple(args[0], r)) return Result<Truth>::make_ok(Truth::True);
      } else if (*kind == FnKind::Tan) {
        if (parse_pi_multiple(args[0], r)) {
          const auto twice = detail::r_mul(r, Rational{2});
          if (twice.is_integer() && twice.numerator().fits_long_long() &&
              twice.numerator().to_long_long() % 2 != 0)
            return Result<Truth>::make_ok(Truth::Unknown);  // pole: undefined
          return Result<Truth>::make_ok(Truth::True);
        }
      } else if (*kind == FnKind::Exp) {
        // exp(r * I * pi) is a root of unity, hence algebraic.
        if (parse_imag_pi_multiple(args[0], r)) return Result<Truth>::make_ok(Truth::True);
      }
      const auto arg_value = to_algebraic(args[0], limits);
      if (arg_value.ok) {
        const QPoly mp = arg_value.value.minpoly();
        const bool is_zero = mp.size() == 2 && mp[0].is_zero() && mp[1] == Rational{1};
        const bool is_one = mp.size() == 2 && mp[0] == Rational{-1} && mp[1] == Rational{1};
        if (is_zero && (*kind == FnKind::Sin || *kind == FnKind::Cos ||
                        *kind == FnKind::Tan || *kind == FnKind::Exp))
          return Result<Truth>::make_ok(Truth::True);  // 0 / 1 / -1 values
        if (is_one && *kind == FnKind::Log)
          return Result<Truth>::make_ok(Truth::True);  // log(1) == 0
        if (!is_zero && (*kind != FnKind::Log || !is_one))
          return Result<Truth>::make_ok(Truth::False);  // Lindemann-Weierstrass
      }
    }
  }
  // Gelfond-Schneider: alpha algebraic != 0, 1 and beta algebraic
  // irrational imply alpha^beta transcendental. Base -1 is excluded
  // (branch convention for negative bases is engine-specific).
  if (is_node(expr, AlgebraicNodeType::Pow) && expr.args().size() == 2) {
    const auto base = to_algebraic(expr.args()[0], limits);
    const auto expo = to_algebraic(expr.args()[1], limits);
    if (base.ok && expo.ok && expo.value.minpoly().size() > 2) {
      const bool excluded_base = base.value.point_exact() &&
          (base.value.interval().lower() == Rational{} ||
           base.value.interval().lower() == Rational{1} ||
           base.value.interval().lower() == Rational{-1});
      if (!excluded_base) return Result<Truth>::make_ok(Truth::False);
    }
  }
  return Result<Truth>::make_ok(Truth::Unknown);
}

Result<Truth> algebraic_equal(const Expression& a, const Expression& b, const Limits& limits) {
  const auto va = to_algebraic(a, limits);
  const auto vb = to_algebraic(b, limits);
  if (!va.ok || !vb.ok) return Result<Truth>::make_ok(Truth::Unknown);
  const auto eq = equal(va.value, vb.value);
  if (!eq.ok) return Result<Truth>::make_ok(Truth::Unknown);
  return eq;
}

}  // namespace symmath::algebraic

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

}  // namespace

// ------------------------------------------------------------- public API
Result<Number> to_algebraic(const Expression& expr, const Limits& limits) {
  if (expr.is_null())
    return Result<Number>::make_err(ErrorCode::Unsupported, "null expression");
  if (is_node(expr, AlgebraicNodeType::RootOf)) return to_algebraic_rootof(expr, limits);
  const auto ctx = collect_context(expr, limits);
  if (!ctx.ok) return Result<Number>::make_err(ctx.error.code, ctx.error.message);
  const auto value = eval_tensor(ctx.value, expr);
  if (!value.ok) return Result<Number>::make_err(value.error.code, value.error.message);
  return tensor_to_number(ctx.value, value.value, limits);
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
      const auto arg_value = to_algebraic(args[0], limits);
      if (arg_value.ok) {
        const QPoly mp = arg_value.value.minpoly();
        const bool is_zero = mp.size() == 2 && mp[0].is_zero() && mp[1] == Rational{1};
        const bool is_one = mp.size() == 2 && mp[0] == Rational{-1} && mp[1] == Rational{1};
        if (!is_zero && (*kind != FnKind::Log || !is_one))
          return Result<Truth>::make_ok(Truth::False);
      }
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

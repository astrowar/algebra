// algebraic_embedded_test — differential-style field checks with NO
// filesystem and NO Python at test time.
//
// Unlike tests/algebraic_harness.cpp (host-only, reads a JSON Lines file
// produced by tools/gen_algebraic_cases.py), every case below is written
// by hand in this file: moduli, inputs and expected coefficient vectors
// are literal constants. This is the suite that can run on limited
// hardware without a filesystem. The SymPy oracle was used only to
// double-check the hand-computed expectations at authoring time, never
// to generate this file.
//
// Vectors are in ascending order; [] is zero. Each block is a distinct
// situation (fractions, non-monic modulus, subfield elements, dense
// Eisenstein modulus, negative/extreme powers, big integers, redundant
// input, reducible moduli), not repetitions of the same shape.
//
// Harness discipline: `take()` records a failure and returns false so
// the current case stops instead of cascading through an invalid value;
// `expect_error` is generic over Result<T>; `expect_elem` verifies the
// canonical form (degree < field degree, positive denominators, unique
// zero) in addition to coefficient equality.
#include "harness.hpp"

#include <symmath/algebra/algebraic.hpp>

#include <cstdint>
#include <initializer_list>
#include <optional>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;
namespace alg = symmath::algebraic;
using namespace symmath::algebraic;
using alg::pow;  // avoid std::pow ambiguity in this TU

namespace {

Rational R(long long n, long long d = 1) { return Rational{Integer{n}, Integer{d}}; }
Rational Rbig(const Integer& n, const Integer& d) { return Rational{n, d}; }
QPoly poly(std::initializer_list<long long> cs) {  // (num, den) pairs
  check(cs.size() % 2 == 0, "poly(): even number of (num, den) pairs");
  QPoly p;
  auto it = cs.begin();
  for (; it != cs.end() && it + 1 != cs.end(); it += 2) {
    check(*it != 0 || *(it + 1) != 0, "poly(): pair not (0, 0)");
    check(*(it + 1) != 0, "poly(): denominator != 0");
    p.push_back(R(*it, *(it + 1)));
  }
  return p;
}
QPoly poly_i(std::initializer_list<long long> cs) {
  QPoly p;
  for (long long n : cs) p.push_back(R(n));
  return p;
}
template <typename T>
bool take(const alg::Result<T>& r, T& out, const std::string& what = "") {
  const bool ok = r.ok;
  check(ok, what + " [ok]");
  if (!ok) std::cout << "  error " << static_cast<int>(r.error.code) << ": "
                     << r.error.message << "\n";
  if (ok) out = std::move(r.value);
  return ok;
}
template <typename T>
std::optional<T> take_opt(const alg::Result<T>& r, const std::string& what = "") {
  T v;
  if (!take(r, v, what)) return std::nullopt;
  return v;
}
std::optional<Field> field_ok(const QPoly& m, const std::string& id) {
  const auto r = make_field(m);
  check(r.ok, id + ": make_field succeeds");
  if (!r.ok) return std::nullopt;
  return r.value;
}
std::optional<Element> elem(const Field& f, const QPoly& coeffs) {
  return take_opt(from_coefficients(f, coeffs), "from_coefficients");
}
std::optional<Element> rat_ll(const Field& f, long long n, long long d = 1) {
  return take_opt(from_rational(f, R(n, d)), "from_rational");
}
std::optional<Element> gen(const Field& f) { return take_opt(generator(f), "generator"); }
void expect_elem(const Field& f, const Element& e, const QPoly& expected, const std::string& id) {
  QPoly exp = expected;
  while (!exp.empty() && exp.back().is_zero()) exp.pop_back();
  check(e.coefficients().size() <= f.degree() + 1, id + ": canonical length <= degree+1");
  check(e.coefficients().size() <= f.degree(), id + ": canonical length");
  for (const Rational& c : e.coefficients())
    check(c.denominator() > Integer{0}, id + ": denominator positive");
  check(e.is_zero() == exp.empty(), id + ": unique zero representation");
  check(e.coefficients() == exp, id + ": coefficients match");
  if (e.coefficients() != exp) {
    std::cout << "  expected [";
    for (std::size_t i = 0; i < exp.size(); ++i)
      std::cout << (i ? "," : "") << exp[i].numerator().to_decimal() << "/"
                << exp[i].denominator().to_decimal();
    std::cout << "] got [";
    for (std::size_t i = 0; i < e.coefficients().size(); ++i)
      std::cout << (i ? "," : "") << e.coefficients()[i].numerator().to_decimal() << "/"
                << e.coefficients()[i].denominator().to_decimal();
    std::cout << "]\n";
  }
}
void expect_rat(const alg::Result<Rational>& r, const Rational& expected, const std::string& id) {
  check(r.ok && r.value == expected, id + ": rational value");
}
void expect_poly(const alg::Result<QPoly>& r, const QPoly& expected, const std::string& id) {
  check(r.ok && r.value == expected, id + ": polynomial");
}
template <typename T>
void expect_error(const alg::Result<T>& r, ErrorCode code, const std::string& id) {
  check(!r.ok && r.error.code == code, id + ": expected error");
}

// One full differential check for a hand-written case: reduce, add, sub,
// mul, neg, inv, div, pow, distribute (both forms), a*inv(a) == 1,
// eval(modulus, generator) == 0, and (when given) trace/norm/minpoly of `a`.
// Returns false on the first failed operation (no cascade).
struct Case {
  const char* id;
  QPoly modulus;
  QPoly a_in, b_in, c_in;
  std::int64_t k;
  QPoly exp_reduce_a, exp_reduce_b, exp_reduce_c;
  QPoly exp_add, exp_sub, exp_mul, exp_neg_a, exp_inv_a, exp_div_ab, exp_pow, exp_distribute;
  bool has_invariants = false;
  Rational exp_trace{1}, exp_norm{1};
  QPoly exp_minpoly;
};

bool run_case(const Case& tc) {
  Field f;
  if (!take(make_field(tc.modulus), f, std::string(tc.id) + ": make_field")) return false;
  check(f.degree() == tc.modulus.size() - 1, std::string(tc.id) + ": degree");
  const auto a = elem(f, tc.a_in);
  const auto b = elem(f, tc.b_in);
  const auto c = elem(f, tc.c_in);
  if (!a || !b || !c) return false;
  expect_elem(f, *a, tc.exp_reduce_a, std::string(tc.id) + " reduce_a");
  expect_elem(f, *b, tc.exp_reduce_b, std::string(tc.id) + " reduce_b");
  expect_elem(f, *c, tc.exp_reduce_c, std::string(tc.id) + " reduce_c");
  Element v;
  if (!take(add(*a, *b), v, std::string(tc.id) + " add")) return false;
  expect_elem(f, v, tc.exp_add, std::string(tc.id) + " add");
  if (!take(sub(*a, *b), v, std::string(tc.id) + " sub")) return false;
  expect_elem(f, v, tc.exp_sub, std::string(tc.id) + " sub");
  if (!take(mul(*a, *b), v, std::string(tc.id) + " mul")) return false;
  expect_elem(f, v, tc.exp_mul, std::string(tc.id) + " mul");
  if (!take(neg(*a), v, std::string(tc.id) + " neg_a")) return false;
  expect_elem(f, v, tc.exp_neg_a, std::string(tc.id) + " neg_a");
  if (!take(inv(*a), v, std::string(tc.id) + " inv_a")) return false;
  expect_elem(f, v, tc.exp_inv_a, std::string(tc.id) + " inv_a");
  if (!take(div(*a, *b), v, std::string(tc.id) + " div_ab")) return false;
  expect_elem(f, v, tc.exp_div_ab, std::string(tc.id) + " div_ab");
  if (!take(pow(*a, tc.k), v, std::string(tc.id) + " pow_a_k")) return false;
  expect_elem(f, v, tc.exp_pow, std::string(tc.id) + " pow_a_k");
  Element bc, abc;
  if (!take(add(*b, *c), bc, std::string(tc.id) + " b+c")) return false;
  if (!take(mul(*a, bc), v, std::string(tc.id) + " distribute")) return false;
  expect_elem(f, v, tc.exp_distribute, std::string(tc.id) + " distribute a*(b+c)");
  Element ab, ac;
  if (!take(mul(*a, *b), ab, std::string(tc.id) + " a*b")) return false;
  if (!take(mul(*a, *c), ac, std::string(tc.id) + " a*c")) return false;
  if (!take(add(ab, ac), abc, std::string(tc.id) + " a*b+a*c")) return false;
  expect_elem(f, abc, tc.exp_distribute, std::string(tc.id) + " distribute a*b+a*c");
  Element ia;
  if (!take(inv(*a), ia, std::string(tc.id) + " inv_a (again)")) return false;
  if (!take(mul(*a, ia), v, std::string(tc.id) + " a*inv(a)")) return false;
  expect_elem(f, v, poly_i({1}), std::string(tc.id) + " a*inv(a) == 1");
  const auto g = gen(f);
  if (!g) return false;
  const auto ev = eval(tc.modulus, *g);
  check(ev.ok && ev.value.is_zero(), std::string(tc.id) + " eval(modulus, generator) == 0");
  if (tc.has_invariants) {
    expect_rat(trace(*a), tc.exp_trace, std::string(tc.id) + " trace_a");
    expect_rat(norm(*a), tc.exp_norm, std::string(tc.id) + " norm_a");
    expect_poly(minpoly(*a), tc.exp_minpoly, std::string(tc.id) + " minpoly_a");
  }
  return true;
}

int suite_algebraic_embedded() {
  group("embedded: hand-written differential cases (no filesystem, no Python)");

  // Fracionario em Q(sqrt(2)): a = 1/2 + alpha/3, b = 1 + 2*alpha,
  // c = -1 + alpha/2. a^2 = 17/36 + alpha/3; inv(a) = 18 - 12*alpha.
  run_case({"emb sqrt2 frac", poly_i({-2, 0, 1}),
            poly({1, 2, 1, 3}), poly_i({1, 2}), poly({-1, 1, 1, 2}), 3,
            poly({1, 2, 1, 3}), poly_i({1, 2}), poly({-1, 1, 1, 2}),
            poly({3, 2, 7, 3}), poly({-1, 2, -5, 3}), poly({11, 6, 4, 3}),
            poly({-1, 2, -1, 3}), poly_i({18, -12}), poly({5, 42, 2, 21}),
            poly({11, 24, 35, 108}), poly({5, 3, 5, 4}),
            true, R(1), R(1, 36), poly({1, 36, -1, 1, 1, 1})});

  // Q(cbrt(2)): a = 1 + alpha, b = alpha, c = 1 + alpha + alpha^2.
  run_case({"emb cbrt2", poly_i({-2, 0, 0, 1}),
            poly_i({1, 1}), poly_i({0, 1}), poly_i({1, 1, 1}), 2,
            poly_i({1, 1}), poly_i({0, 1}), poly_i({1, 1, 1}),
            poly_i({1, 2}), poly_i({1}), poly_i({0, 1, 1}), poly_i({-1, -1}),
            poly({1, 3, -1, 3, 1, 3}), poly({1, 1, 0, 1, 1, 2}), poly_i({1, 2, 1}),
            poly_i({3, 3, 3}),
            true, R(3), R(3), poly_i({-3, 3, -3, 1})});

  // Q(i): a = 1/2 + (1/3)*i, b = 2 + 3*i, c = 1.
  run_case({"emb gaussian", poly_i({1, 0, 1}),
            poly({1, 2, 1, 3}), poly_i({2, 3}), poly_i({1}), 2,
            poly({1, 2, 1, 3}), poly_i({2, 3}), poly_i({1}),
            poly({5, 2, 10, 3}), poly({-3, 2, -8, 3}), poly({0, 1, 13, 6}),
            poly({-1, 2, -1, 3}), poly({18, 13, -12, 13}), poly({2, 13, -5, 78}),
            poly({5, 36, 1, 3}), poly({1, 2, 5, 2}),
            true, R(1), R(13, 36), poly({13, 36, -1, 1, 1, 1})});

  // Plastico: alpha^3 = alpha + 1. inv(alpha) = alpha^2 - 1.
  run_case({"emb plastic", poly_i({-1, -1, 0, 1}),
            poly_i({0, 1}), poly_i({1}), poly_i({0, 1}), 6,
            poly_i({0, 1}), poly_i({1}), poly_i({0, 1}),
            poly_i({1, 1}), poly_i({-1, 1}), poly_i({0, 1}), poly_i({0, -1}),
            poly_i({-1, 0, 1}), poly_i({0, 1}), poly_i({1, 2, 1}), poly_i({0, 1, 1}),
            true, R(0), R(1), poly_i({-1, -1, 0, 1})});

  // Raiz da unidade: alpha^4 = -1. inv(alpha) = -alpha^3.
  run_case({"emb t4+1", poly_i({1, 0, 0, 0, 1}),
            poly_i({0, 1}), poly_i({1, 1}), poly_i({1, 0, 1}), 7,
            poly_i({0, 1}), poly_i({1, 1}), poly_i({1, 0, 1}),
            poly_i({1, 2}), poly_i({-1}), poly_i({0, 1, 1}), poly_i({0, -1}),
            poly_i({0, 0, 0, -1}), poly({1, 2, 1, 2, -1, 2, 1, 2}),
            poly_i({0, 0, 0, -1}), poly_i({0, 2, 1, 1}),
            true, R(0), R(1), poly_i({1, 0, 0, 0, 1})});

  // alpha^5 = alpha + 1 (quintica sem radical).
  run_case({"emb t5", poly_i({-1, -1, 0, 0, 0, 1}),
            poly_i({0, 1}), poly_i({1}), poly_i({0, 0, 1}), 2,
            poly_i({0, 1}), poly_i({1}), poly_i({0, 0, 1}),
            poly_i({1, 1}), poly_i({-1, 1}), poly_i({0, 1}), poly_i({0, -1}),
            poly_i({-1, 0, 0, 0, 1}), poly_i({0, 1}), poly_i({0, 0, 1}),
            poly_i({0, 1, 0, 1}),
            true, R(0), R(1), poly_i({-1, -1, 0, 0, 0, 1})});

  // Modulo denso de Eisenstein (p=2): m = x^5 + 2x^4 - 4x^3 + 6x^2 + 2x - 2.
  // a = 2 - 3t + t^2 + 2t^4, b = 1 + 2t - t^3 + t^4, c = 1 + t.
  run_case({"emb dense eisenstein", poly_i({-2, 2, 6, -4, 2, 1}),
            poly_i({2, -3, 1, 0, 2}), poly_i({1, 2, 0, -1, 1}), poly_i({1, 1}), 3,
            poly_i({2, -3, 1, 0, 2}), poly_i({1, 2, 0, -1, 1}), poly_i({1, 1}),
            poly_i({3, -1, 1, -1, 3}), poly_i({1, -5, 1, 1, 1}),
            poly_i({-154, 199, 409, -422, 279}), poly_i({-2, 3, -1, 0, -2}),
            poly({52168, 63001, 41186, 63001, -23941, 63001, 27537, 63001, 20521, 126002}),
            poly({2810, 271, -6927, 271, 3237, 271, -822, 271, -659, 271}),
            poly_i({-92574, 118736, 244278, -254425, 164423}),
            poly_i({-148, 194, 395, -413, 277}),
            true, R(332), R(126002),
            poly_i({-126002, 147844, -5852, -3346, -332, 1})});

  // Subcorpos em Q(alpha), alpha^4 = 2: minpoly/trace/norm de elementos
  // que nao geram o corpo (detecta minpoly = modulo do corpo).
  {
    const auto f_opt = field_ok(poly_i({-2, 0, 0, 0, 1}), "emb alpha^4=2");
    if (f_opt) {
      const Field& f = *f_opt;
      const auto alpha = gen(f);
      if (alpha) {
        auto invar = [&](const Element& x, const QPoly& mp, const Rational& tr,
                         const Rational& nm, const std::string& id) {
          expect_poly(minpoly(x), mp, id + " minpoly");
          expect_rat(trace(x), tr, id + " trace");
          expect_rat(norm(x), nm, id + " norm");
        };
        invar(*rat_ll(f, 0), poly_i({0, 1}), R(0), R(0), "emb 0");
        invar(*rat_ll(f, 1), poly_i({-1, 1}), R(4), R(1), "emb 1");
        invar(*rat_ll(f, 3), poly_i({-3, 1}), R(12), R(81), "emb 3");
        invar(*alpha, poly_i({-2, 0, 0, 0, 1}), R(0), R(-2), "emb alpha");
        const auto a2 = take_opt(pow(*alpha, 2), "emb alpha^2");
        if (a2) {
          invar(*a2, poly_i({-2, 0, 1}), R(0), R(4), "emb alpha^2");
          const auto one_plus = take_opt(add(*rat_ll(f, 1), *a2), "emb 1+alpha^2");
          if (one_plus) invar(*one_plus, poly_i({-1, -2, 1}), R(4), R(1), "emb 1+alpha^2");
          const auto two_a2 = take_opt(mul(*rat_ll(f, 2), *a2), "emb 2*alpha^2");
          if (two_a2) invar(*two_a2, poly_i({-8, 0, 1}), R(0), R(64), "emb 2*alpha^2");
        }
        const auto one_plus_a = take_opt(add(*rat_ll(f, 1), *alpha), "emb 1+alpha");
        if (one_plus_a)
          invar(*one_plus_a, poly_i({-1, -4, 6, -4, 1}), R(4), R(-1), "emb 1+alpha");
      }
    }
  }

  // Potencias negativas e extremas: Q(sqrt(2)) e Q(i), incluindo
  // INT64_MIN (negacao nao pode estourar) e 0^0 == 1 (convencao da API).
  {
    const auto f_opt = field_ok(poly_i({-2, 0, 1}), "emb powers sqrt2");
    if (f_opt) {
      const Field& f = *f_opt;
      const auto a = gen(f);
      if (a) {
        Element v;
        if (take(pow(*a, 0), v, "emb pow(a,0)")) expect_elem(f, v, poly_i({1}), "emb a^0");
        if (take(pow(*a, 1), v, "emb pow(a,1)")) expect_elem(f, v, poly_i({0, 1}), "emb a^1");
        if (take(pow(*a, -1), v, "emb pow(a,-1)")) expect_elem(f, v, poly({0, 1, 1, 2}), "emb a^-1");
        if (take(pow(*a, -2), v, "emb pow(a,-2)")) expect_elem(f, v, poly({1, 2}), "emb a^-2");
        if (take(pow(*a, -3), v, "emb pow(a,-3)")) expect_elem(f, v, poly({0, 1, 1, 4}), "emb a^-3");
        if (take(pow(*a, -10), v, "emb pow(a,-10)")) expect_elem(f, v, poly({1, 32}), "emb a^-10");
        if (take(pow(*a, 100), v, "emb pow(a,100)")) expect_elem(f, v, poly_i({1125899906842624}), "emb a^100");
        if (take(pow(*a, 101), v, "emb pow(a,101)")) expect_elem(f, v, poly_i({0, 1125899906842624}), "emb a^101");
        const auto zero = rat_ll(f, 0);
        if (zero) {
          if (take(pow(*zero, 10), v, "emb pow(0,10)")) expect_elem(f, v, poly_i({}), "emb 0^10");
          if (take(pow(*zero, 0), v, "emb pow(0,0)")) expect_elem(f, v, poly_i({1}), "emb 0^0 == 1");
          expect_error(pow(*zero, -1), ErrorCode::DivisionByZero, "emb 0^-1");
          expect_error(inv(*zero), ErrorCode::DivisionByZero, "emb inv(0)");
        }
      }
    }
    const auto fi_opt = field_ok(poly_i({1, 0, 1}), "emb powers Q(i)");
    if (fi_opt) {
      const Field& fi = *fi_opt;
      const auto i = gen(fi);
      if (i) {
        Element v;
        if (take(pow(*i, INT64_MAX), v, "emb pow(i,INT64_MAX)"))
          expect_elem(fi, v, poly_i({0, -1}), "emb i^INT64_MAX == -i");
        if (take(pow(*i, INT64_MIN), v, "emb pow(i,INT64_MIN)"))
          expect_elem(fi, v, poly_i({1}), "emb i^INT64_MIN == 1");
      }
    }
  }

  // eval em elemento nao-gerador: eval(minpoly(a), a) == 0 (eval de fato
  // usa o argumento; reduzir modulo o campo so seria certo no gerador).
  {
    const auto f_opt = field_ok(poly_i({-2, 0, 0, 1}), "emb eval alpha^4=2");
    if (f_opt) {
      const auto alpha = gen(*f_opt);
      if (alpha) {
        const auto a2 = take_opt(pow(*alpha, 2), "emb eval alpha^2");
        if (a2) {
          const auto mp = minpoly(*a2);
          check(mp.ok, "emb eval minpoly(alpha^2)");
          if (mp.ok) {
            const auto ev = eval(mp.value, *a2);
            check(ev.ok && ev.value.is_zero(), "emb eval(minpoly(alpha^2), alpha^2) == 0");
          }
        }
      }
    }
  }

  // Modulo nao-monomico: 2t^2 - 1 (monico t^2 - 1/2). alpha^2 = 1/2,
  // alpha^4 = 1/4, inv(alpha) = 2*alpha. 4t^2 - 2 normaliza ao mesmo campo.
  {
    const auto f_opt = field_ok(poly_i({-1, 0, 2}), "emb 2t^2-1");
    if (f_opt) {
      const Field& f = *f_opt;
      check(f.modulus() == poly({-1, 2, 0, 1, 1, 1}), "emb 2t^2-1 monic t^2 - 1/2");
      const auto g = gen(f);
      if (g) {
        Element v;
        if (take(pow(*g, 2), v, "emb alpha^2")) expect_elem(f, v, poly({1, 2}), "emb 2t^2-1 alpha^2 = 1/2");
        if (take(pow(*g, 4), v, "emb alpha^4")) expect_elem(f, v, poly({1, 4}), "emb 2t^2-1 alpha^4 = 1/4");
        if (take(inv(*g), v, "emb inv(alpha)")) expect_elem(f, v, poly_i({0, 2}), "emb 2t^2-1 inv(alpha) = 2*alpha");
      }
      const auto f2 = field_ok(poly_i({-2, 0, 4}), "emb 4t^2-2");
      if (f2) check(f2->modulus() == f.modulus(), "emb scaled modulus normalizes identically");
    }
  }

  // Inteiros de precisao arbitaria: (2^k + alpha)(2^k - alpha) = 2^(2k) - 2
  // em Q(sqrt(2)), para k ate 1024 (construidos via Integer::pow, sem
  // passar por long long).
  {
    const auto f_opt = field_ok(poly_i({-2, 0, 1}), "emb big");
    if (f_opt) {
      const Field& f = *f_opt;
      for (unsigned k : {32u, 64u, 128u, 256u, 512u, 1024u}) {
        const Integer two_k = Integer{2}.pow(k);
        const QPoly plus{ Rbig(two_k, Integer{1}), Rbig(Integer{1}, Integer{1}) };
        const QPoly minus{ Rbig(two_k, Integer{1}), Rbig(Integer{-1}, Integer{1}) };
        const auto xp = elem(f, plus);
        const auto xm = elem(f, minus);
        if (xp && xm) {
          Element v;
          if (take(mul(*xp, *xm), v, "emb big product")) {
            const QPoly expected{ Rbig(Integer{2}.pow(2 * k) - Integer{2}, Integer{1}) };
            expect_elem(f, v, expected, "emb (2^k+a)(2^k-a) = 2^(2k)-2");
          }
        }
      }
    }
  }

  // Denominadores de precisao arbitaria: a = (1 + alpha)/2^64 em
  // Q(sqrt(2)). a^2 = (3 + 2*alpha)/2^128, inv(a) = 2^64*(alpha - 1),
  // trace(a) = 1/2^63, norm(a) = -1/2^128, minpoly(a) =
  // t^2 - (1/2^63)*t - 1/2^128.
  {
    const auto f_opt = field_ok(poly_i({-2, 0, 1}), "emb big denominators");
    if (f_opt) {
      const Field& f = *f_opt;
      const Integer two64 = Integer{2}.pow(64);
      const Integer two128 = Integer{2}.pow(128);
      const Integer two63 = Integer{2}.pow(63);
      const QPoly a_coeffs{Rbig(Integer{1}, two64), Rbig(Integer{1}, two64)};
      const auto a = elem(f, a_coeffs);
      if (a) {
        Element v;
        if (take(pow(*a, 2), v, "emb bigden a^2")) {
          const QPoly expected{Rbig(Integer{3}, two128), Rbig(Integer{2}, two128)};
          expect_elem(f, v, expected, "emb bigden a^2 = (3+2a)/2^128");
        }
        if (take(inv(*a), v, "emb bigden inv(a)")) {
          const QPoly expected{Rbig(-two64, Integer{1}), Rbig(two64, Integer{1})};
          expect_elem(f, v, expected, "emb bigden inv(a) = 2^64(a-1)");
        }
        if (take(mul(*rat_ll(f, 1), *a), v, "emb bigden identity")) {
          // a * 1 == a (sanity on the same element)
          expect_elem(f, v, a_coeffs, "emb bigden a*1 == a");
        }
        expect_rat(trace(*a), Rbig(Integer{1}, two63), "emb bigden trace(a) = 1/2^63");
        expect_rat(norm(*a), Rbig(Integer{-1}, two128), "emb bigden norm(a) = -1/2^128");
        expect_poly(minpoly(*a),
                    QPoly{Rbig(Integer{-1}, two128), Rbig(Integer{-1}, two63), Rbig(Integer{1}, Integer{1})},
                    "emb bigden minpoly(a)");
      }
    }
  }

  // Entrada redundante: a + m*q com a = 3 + 2*alpha, q = 1 + alpha,
  // m = t^2 - 2 reduz para a.
  {
    const auto f_opt = field_ok(poly_i({-2, 0, 1}), "emb redundant");
    if (f_opt) {
    const auto red = elem(*f_opt, poly_i({1, 0, 1, 1}));
    if (red) expect_elem(*f_opt, *red, poly_i({3, 2}), "emb a + m*q reduces to a");
  }
  }

  // Operacoes entre corpos distintos: DomainMismatch (nao simulacao).
  {
    const auto f1 = field_ok(poly_i({-2, 0, 1}), "emb cross f1");
    const auto f2 = field_ok(poly_i({1, 0, 1}), "emb cross f2");
    if (f1 && f2) {
      const auto a = gen(*f1);
      const auto b = gen(*f2);
      if (a && b) {
        expect_error(add(*a, *b), ErrorCode::DomainMismatch, "emb add cross-field");
        expect_error(mul(*a, *b), ErrorCode::DomainMismatch, "emb mul cross-field");
        expect_error(div(*a, *b), ErrorCode::DomainMismatch, "emb div cross-field");
      }
    }
  }

  // Irredutibilidade: x^4+1 (sem fatoracao modulo nenhum primo) deve ser
  // aceito; produtos de irreduciveis sem raizes racionais devem ser
  // rejeitados.
  {
    const std::initializer_list<QPoly> irreducible = {
        poly_i({4, 0, 1}), poly_i({3, 3, 0, 1}), poly_i({1, 0, 0, 0, 1}),
        poly_i({1, 0, 0, 0, 0, 0, 0, 0, 1}),
        poly_i({-2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1}),
        poly_i({-2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1}),
        poly_i({-2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1})};
    for (const QPoly& m : irreducible) {
      check(make_field(m).ok, "emb irreducible modulus accepted");
    }
    const std::initializer_list<QPoly> reducible = {
        poly_i({6, 0, -5, 0, 1}),    // (t^2-2)(t^2-3)
        poly_i({4, 0, 0, 0, 1}),    // t^4 + 4
        poly_i({4, 0, -4, 0, 1}),   // (t^2-2)^2
        poly_i({-1, 0, 1}),         // t^2 - 1
        poly_i({1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1}),  // t^12 + 1
        poly_i({2, 0, 0, 3, 0, 0, 1}),                  // t^6 + 3t^3 + 2
        poly_i({6, 0, 5, 0, 1}),                       // t^4 + 5t^2 + 6
        poly_i({1, 0, 3, 0, 3, 0, 1}),                 // t^6 + 3t^4 + 3t^2 + 1
        poly_i({-4, 0, 0, 0, 0, 0, 1}),                // t^6 - 4
        poly_i({-4, 0, 0, 0, 0, 0, 0, 0, 1}),           // t^8 - 4
    };
    for (const QPoly& m : reducible) {
      expect_error(make_field(m), ErrorCode::ReducibleModulus, "emb reducible modulus rejected");
    }
  }

  return 0;
}
SYM_MATH_REGISTER("algebraic_embedded", "algebraic", suite_algebraic_embedded);

}  // namespace

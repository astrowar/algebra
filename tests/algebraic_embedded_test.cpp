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
// situation (fractions, non-monic modulus, subfield, big coefficients,
// redundant input, reducible with degree >= 2 factors), not repetitions
// of the same shape.
#include "harness.hpp"

#include <symmath/algebra/algebraic.hpp>

#include <cstdint>
#include <initializer_list>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;
namespace alg = symmath::algebraic;
using namespace symmath::algebraic;
using alg::pow;  // avoid std::pow ambiguity in this TU

namespace {

Rational R(long long n, long long d = 1) { return Rational{Integer{n}, Integer{d}}; }
QPoly poly(std::initializer_list<long long> cs) {  // (num, den) pairs
  QPoly p;
  auto it = cs.begin();
  for (; it != cs.end() && it + 1 != cs.end(); it += 2) p.push_back(R(*it, *(it + 1)));
  return p;
}
QPoly poly_i(std::initializer_list<long long> cs) {
  QPoly p;
  for (long long n : cs) p.push_back(R(n));
  return p;
}
template <typename T>
T unwrap(const alg::Result<T>& r, const std::string& what = "") {
  check(r.ok, what + " [ok]");
  if (!r.ok) std::cout << "  error " << static_cast<int>(r.error.code) << ": "
                       << r.error.message << "\n";
  return r.value;
}
Field field_ok(const QPoly& m, const std::string& id) {
  const auto r = make_field(m);
  check(r.ok, id + ": make_field succeeds");
  return r.value;
}
Element elem(const Field& f, const QPoly& coeffs) {
  return unwrap(from_coefficients(f, coeffs), "from_coefficients");
}
Element rat_ll(const Field& f, long long n, long long d = 1) {
  return unwrap(from_rational(f, R(n, d)), "from_rational");
}
Element gen(const Field& f) { return unwrap(generator(f), "generator"); }
void expect_elem(const Element& e, const QPoly& expected, const std::string& id) {
  QPoly exp = expected;
  while (!exp.empty() && exp.back().is_zero()) exp.pop_back();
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
void expect_error(const alg::Result<Field>& r, ErrorCode code, const std::string& id) {
  check(!r.ok && r.error.code == code, id + ": expected error");
}

// One full differential check for a hand-written case: reduce, add, sub,
// mul, neg, inv, div, pow, distribute (both forms), a*inv(a) == 1,
// eval(modulus, generator) == 0, and (when given) trace/norm/minpoly of `a`.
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

void run_case(const Case& tc) {
  const auto fr = make_field(tc.modulus);
  check(fr.ok, std::string(tc.id) + ": make_field");
  if (!fr.ok) return;
  const Field f = fr.value;
  check(f.degree() == tc.modulus.size() - 1, std::string(tc.id) + ": degree");
  const Element a = elem(f, tc.a_in);
  const Element b = elem(f, tc.b_in);
  const Element c = elem(f, tc.c_in);
  expect_elem(a, tc.exp_reduce_a, std::string(tc.id) + " reduce_a");
  expect_elem(b, tc.exp_reduce_b, std::string(tc.id) + " reduce_b");
  expect_elem(c, tc.exp_reduce_c, std::string(tc.id) + " reduce_c");
  expect_elem(unwrap(add(a, b)), tc.exp_add, std::string(tc.id) + " add");
  expect_elem(unwrap(sub(a, b)), tc.exp_sub, std::string(tc.id) + " sub");
  expect_elem(unwrap(mul(a, b)), tc.exp_mul, std::string(tc.id) + " mul");
  expect_elem(unwrap(neg(a)), tc.exp_neg_a, std::string(tc.id) + " neg_a");
  expect_elem(unwrap(inv(a)), tc.exp_inv_a, std::string(tc.id) + " inv_a");
  expect_elem(unwrap(div(a, b)), tc.exp_div_ab, std::string(tc.id) + " div_ab");
  expect_elem(unwrap(pow(a, tc.k)), tc.exp_pow, std::string(tc.id) + " pow_a_k");
  expect_elem(unwrap(mul(a, unwrap(add(b, c)))), tc.exp_distribute,
              std::string(tc.id) + " distribute a*(b+c)");
  expect_elem(unwrap(add(unwrap(mul(a, b)), unwrap(mul(a, c)))), tc.exp_distribute,
              std::string(tc.id) + " distribute a*b+a*c");
  expect_elem(unwrap(mul(a, unwrap(inv(a)))), poly_i({1}),
              std::string(tc.id) + " a*inv(a) == 1");
  const auto ev = unwrap(eval(tc.modulus, gen(f)));
  check(ev.is_zero(), std::string(tc.id) + " eval(modulus, generator) == 0");
  if (tc.has_invariants) {
    expect_rat(trace(a), tc.exp_trace, std::string(tc.id) + " trace_a");
    expect_rat(norm(a), tc.exp_norm, std::string(tc.id) + " norm_a");
    expect_poly(minpoly(a), tc.exp_minpoly, std::string(tc.id) + " minpoly_a");
  }
}

int suite_algebraic_embedded() {
  group("embedded: hand-written differential cases (no filesystem, no Python)");

  // Fracionario em Q(sqrt(2)): a = 1/2 + alpha/3, b = 1 + 2*alpha,
  // c = -1 + alpha/2. a^2 = 17/36 + alpha/3; inv(a) = 18 - 12*alpha
  // (pois a * (18 - 12*alpha) = 9 + 6*alpha - 6*alpha - 12*2/3 = 9 - 8 = 1).
  run_case({"emb sqrt2 frac", poly_i({-2, 0, 1}),
            poly({1, 2, 1, 3}), poly_i({1, 2}), poly({-1, 1, 1, 2}), 3,
            poly({1, 2, 1, 3}), poly_i({1, 2}), poly({-1, 1, 1, 2}),
            poly({3, 2, 7, 3}), poly({-1, 2, -5, 3}), poly({11, 6, 4, 3}),
            poly({-1, 2, -1, 3}), poly_i({18, -12}), poly({5, 42, 2, 21}),
            poly({11, 24, 35, 108}), poly({5, 3, 5, 4}),
            true, R(1), R(1, 36), poly({1, 36, -1, 1, 1, 1})});

  // Q(cbrt(2)): a = 1 + alpha, b = alpha, c = 1 + alpha + alpha^2.
  // inv(a) = (1 - alpha + alpha^2)/3 (pois (1+alpha)(1-alpha+alpha^2) = 3).
  run_case({"emb cbrt2", poly_i({-2, 0, 0, 1}),
            poly_i({1, 1}), poly_i({0, 1}), poly_i({1, 1, 1}), 2,
            poly_i({1, 1}), poly_i({0, 1}), poly_i({1, 1, 1}),
            poly_i({1, 2}), poly_i({1}), poly_i({0, 1, 1}), poly_i({-1, -1}),
            poly({1, 3, -1, 3, 1, 3}), poly({1, 1, 0, 1, 1, 2}), poly_i({1, 2, 1}),
            poly_i({3, 3, 3}),
            true, R(3), R(3), poly_i({-3, 3, -3, 1})});

  // Q(i): a = 1/2 + (1/3)*i, b = 2 + 3*i, c = 1.
  // a^2 = 5/36 + (1/3)*i; inv(a) = 18/13 - (12/13)*i; a*b = (13/6)*i.
  run_case({"emb gaussian", poly_i({1, 0, 1}),
            poly({1, 2, 1, 3}), poly_i({2, 3}), poly_i({1}), 2,
            poly({1, 2, 1, 3}), poly_i({2, 3}), poly_i({1}),
            poly({5, 2, 10, 3}), poly({-3, 2, -8, 3}), poly({0, 1, 13, 6}),
            poly({-1, 2, -1, 3}), poly({18, 13, -12, 13}), poly({2, 13, -5, 78}),
            poly({5, 36, 1, 3}), poly({1, 2, 5, 2}),
            true, R(1), R(13, 36), poly({13, 36, -1, 1, 1, 1})});

  // Plastico: alpha^3 = alpha + 1. inv(alpha) = alpha^2 - 1 (alpha^3 - alpha = 1).
  run_case({"emb plastic", poly_i({-1, -1, 0, 1}),
            poly_i({0, 1}), poly_i({1}), poly_i({0, 1}), 6,
            poly_i({0, 1}), poly_i({1}), poly_i({0, 1}),
            poly_i({1, 1}), poly_i({-1, 1}), poly_i({0, 1}), poly_i({0, -1}),
            poly_i({-1, 0, 1}), poly_i({0, 1}), poly_i({1, 2, 1}), poly_i({0, 1, 1}),
            true, R(0), R(1), poly_i({-1, -1, 0, 1})});

  // Raiz da unidade: alpha^4 = -1. inv(alpha) = -alpha^3; alpha^7 = -alpha^3.
  run_case({"emb t4+1", poly_i({1, 0, 0, 0, 1}),
            poly_i({0, 1}), poly_i({1, 1}), poly_i({1, 0, 1}), 7,
            poly_i({0, 1}), poly_i({1, 1}), poly_i({1, 0, 1}),
            poly_i({1, 2}), poly_i({-1}), poly_i({0, 1, 1}), poly_i({0, -1}),
            poly_i({0, 0, 0, -1}), poly({1, 2, 1, 2, -1, 2, 1, 2}),
            poly_i({0, 0, 0, -1}), poly_i({0, 2, 1, 1}),
            true, R(0), R(1), poly_i({1, 0, 0, 0, 1})});

  // alpha^5 = alpha + 1 (quintica sem radical): inv(alpha) = [-1,0,0,0,1].
  run_case({"emb t5", poly_i({-1, -1, 0, 0, 0, 1}),
            poly_i({0, 1}), poly_i({1}), poly_i({0, 0, 1}), 2,
            poly_i({0, 1}), poly_i({1}), poly_i({0, 0, 1}),
            poly_i({1, 1}), poly_i({-1, 1}), poly_i({0, 1}), poly_i({0, -1}),
            poly_i({-1, 0, 0, 0, 1}), poly_i({0, 1}), poly_i({0, 0, 1}),
            poly_i({0, 1, 0, 1}),
            true, R(0), R(1), poly_i({-1, -1, 0, 0, 0, 1})});

  // Modulo nao-monomico: 2t^2 - 1 (monico t^2 - 1/2). alpha^2 = 1/2,
  // alpha^4 = 1/4, inv(alpha) = 2*alpha. 4t^2 - 2 normaliza ao mesmo campo.
  {
    const Field f = field_ok(poly_i({-1, 0, 2}), "emb 2t^2-1");
    check(f.modulus() == poly({-1, 2, 0, 1, 1, 1}), "emb 2t^2-1 monic t^2 - 1/2");
    expect_elem(unwrap(pow(gen(f), 2)), poly({1, 2}), "emb 2t^2-1 alpha^2 = 1/2");
    expect_elem(unwrap(pow(gen(f), 4)), poly({1, 4}), "emb 2t^2-1 alpha^4 = 1/4");
    expect_elem(unwrap(inv(gen(f))), poly_i({0, 2}), "emb 2t^2-1 inv(alpha) = 2*alpha");
    const Field f2 = field_ok(poly_i({-2, 0, 4}), "emb 4t^2-2");
    check(f2.modulus() == f.modulus(), "emb scaled modulus normalizes identically");
  }

  // Big coefficients: (2^10 + alpha)(2^10 - alpha) = 2^20 - 2 em Q(sqrt(2)).
  {
    const Field f = field_ok(poly_i({-2, 0, 1}), "emb big");
    expect_elem(unwrap(mul(elem(f, poly_i({1024, 1})), elem(f, poly_i({1024, -1})))),
                poly_i({1048574}), "emb (1024+a)(1024-a) = 2^20 - 2");
  }

  // Entrada redundante: a + m*q com a = 3 + 2*alpha, q = 1 + alpha,
  // m = t^2 - 2 reduz para a.
  {
    const Field f = field_ok(poly_i({-2, 0, 1}), "emb redundant");
    expect_elem(elem(f, poly_i({1, 0, 1, 1})), poly_i({3, 2}),
                "emb a + m*q reduces to a");
  }

  // Modulos redutiveis devem ser recusados, incluindo produtos cujos
  // fatores tem grau >= 2 e sem raizes racionais.
  expect_error(make_field(poly_i({6, 0, -5, 0, 1})), ErrorCode::ReducibleModulus,
               "emb (t^2-2)(t^2-3) = t^4 - 5t^2 + 6");
  expect_error(make_field(poly_i({4, 0, 0, 0, 1})), ErrorCode::ReducibleModulus,
               "emb t^4 + 4 reducible");
  expect_error(make_field(poly_i({4, 0, -4, 0, 1})), ErrorCode::ReducibleModulus,
               "emb (t^2-2)^2 = t^4 - 4t^2 + 4");
  expect_error(make_field(poly_i({-1, 0, 1})), ErrorCode::ReducibleModulus,
               "emb t^2 - 1 has divisors of zero");

  return 0;
}
SYM_MATH_REGISTER("algebraic_embedded", "algebraic", suite_algebraic_embedded);

}  // namespace

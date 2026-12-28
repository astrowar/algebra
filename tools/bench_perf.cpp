// bench_perf — benchmark de workloads representativos contra a API atual.
//
// Mede por operação: tempo (mediana de 3 janelas), alocações/op e bytes/op
// (contador global de operator new/delete), com sink volátil para impedir
// eliminação de código morto.
//
// Build (Release, contra build-rel/libsymmath.a):
//   g++ -std=c++23 -O3 -DNDEBUG -I include tools/bench_perf.cpp build-rel/libsymmath.a -o /tmp/bench_perf
// Uso: /tmp/bench_perf [min_ms]   (janela alvo por caso, default 150 ms)
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

#include "symmath/algebra/expand.hpp"
#include "symmath/algebra/factor.hpp"
#include "symmath/algebra/polynomial.hpp"
#include "symmath/algebra/simplify.hpp"
#include "symmath/algebra/trigonometric.hpp"
#include "symmath/calculus/differentiate.hpp"
#include "symmath/calculus/integrate.hpp"
#include "symmath/calculus/limit.hpp"
#include "symmath/calculus/series.hpp"
#include "symmath/core/equivalence.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/format.hpp"
#include "symmath/core/identifier.hpp"
#include "symmath/engine/patterns.hpp"
#include "symmath/solver/ode_exact.hpp"
#include "symmath/solver/ode_families.hpp"

using namespace symmath;
using namespace std::chrono;

static std::atomic<unsigned long long> g_alloc_count{0};
static std::atomic<unsigned long long> g_alloc_bytes{0};
void* operator new(std::size_t n) {
  if (void* p = std::malloc(n ? n : 1)) {
    g_alloc_count.fetch_add(1, std::memory_order_relaxed);
    g_alloc_bytes.fetch_add(n, std::memory_order_relaxed);
    return p;
  }
  throw std::bad_alloc();
}
void* operator new[](std::size_t n) { return ::operator new(n); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }

static volatile long long g_sink = 0;

struct Case {
  const char* name;
  std::function<void()> fn;
};

static void run_case(const Case& c, int min_ms) {
  // warmup (sem medir)
  for (int i = 0; i < 8; ++i) c.fn();
  std::vector<double> times_us;
  std::vector<double> allocs, bytes;
  for (int round = 0; round < 3; ++round) {
    g_alloc_count.store(0, std::memory_order_relaxed);
    g_alloc_bytes.store(0, std::memory_order_relaxed);
    const auto t0 = steady_clock::now();
    unsigned long long iters = 0;
    while (true) {
      c.fn();
      ++iters;
      if (iters >= 8 && duration_cast<milliseconds>(steady_clock::now() - t0).count() >= min_ms) break;
    }
    const double elapsed_us = duration_cast<microseconds>(steady_clock::now() - t0).count();
    times_us.push_back(elapsed_us / static_cast<double>(iters));
    allocs.push_back(static_cast<double>(g_alloc_count.load(std::memory_order_relaxed)) / iters);
    bytes.push_back(static_cast<double>(g_alloc_bytes.load(std::memory_order_relaxed)) / iters);
  }
  std::sort(times_us.begin(), times_us.end());
  std::sort(allocs.begin(), allocs.end());
  std::sort(bytes.begin(), bytes.end());
  std::printf("%-42s %10.2f us/op  %9.1f alloc/op  %9.1f bytes/op\n",
              c.name, times_us[1], allocs[1], bytes[1]);
}

static Expression X() { return symbol("x"); }
static Expression Y() { return symbol("y"); }
static Expression N(long long v) { return number(v); }
static Expression SUB(const Expression& a, const Expression& b) { return add({a, mul({N(-1), b})}); }
static Expression DIV(const Expression& a, const Expression& b) { return mul({a, pow(b, -1)}); }

int main(int argc, char** argv) {
  const int min_ms = argc > 1 ? std::atoi(argv[1]) : 150;
  const Expression x = X(), y = Y();

  std::vector<Case> cases;
  const Expression binom10 = pow(add({x, N(1)}), 10);
  const Expression cubic3 = pow(add({pow(x, 2), pow(y, 2), N(1)}), 3);
  const Expression trig_sq = add({pow(sin(x), 2), pow(cos(x), 2)});
  const Expression rat = DIV(SUB(pow(x, 2), N(1)), SUB(x, N(1)));
  const Expression deriv_arg = mul({sin(pow(x, 2)), exp(x)});
  const Expression int_arg = mul({x, sin(x)});
  const Expression int_recip = DIV(N(1), add({pow(x, 2), N(1)}));
  const Expression deep = sin(cos(exp(x)));
  const Expression f_poly = SUB(pow(x, 3), add({pow(x, 2), x, N(1)}));
  const Expression gcd_a = SUB(pow(x, 4), N(1));
  const Expression gcd_b = SUB(pow(x, 2), N(1));

  cases.push_back({"expand (x+1)^10", [&] { g_sink += format(expand(binom10)).size(); }});
  cases.push_back({"expand (x^2+y^2+1)^3", [&] { g_sink += format(expand(cubic3)).size(); }});
  cases.push_back({"simplify sin^2+cos^2", [&] { g_sink += format(simplify(trig_sq)).size(); }});
  cases.push_back({"simplify (x^2-1)/(x-1)", [&] { g_sink += format(simplify(rat)).size(); }});
  cases.push_back({"full_simplify sin^2+cos^2", [&] { g_sink += format(full_simplify(trig_sq)).size(); }});
  cases.push_back({"differentiate sin(x^2)*exp(x)", [&] { g_sink += format(differentiate(deriv_arg, x)).size(); }});
  cases.push_back({"differentiate sin(cos(exp(x)))", [&] { g_sink += format(differentiate(deep, x)).size(); }});
  cases.push_back({"integrate x*sin(x)", [&] {
    auto r = integrate(int_arg, x);
    g_sink += r.value.is_null() ? 0 : format(r.value).size();
  }});
  cases.push_back({"integrate 1/(x^2+1)", [&] {
    auto r = integrate(int_recip, x);
    g_sink += r.value.is_null() ? 0 : format(r.value).size();
  }});
  cases.push_back({"equivalent(x+1, 1+x)", [&] { g_sink += equivalent(add({x, N(1)}), add({N(1), x})) ? 1 : 0; }});
  cases.push_back({"equivalent(x^2+2x+1, (x+1)^2)", [&] {
    g_sink += equivalent(add({pow(x, 2), mul({N(2), x}), N(1)}), pow(add({x, N(1)}), 2)) ? 1 : 0;
  }});
  cases.push_back({"format x^2+3x+1", [&] { g_sink += format(add({pow(x, 2), mul({N(3), x}), N(1)})).size(); }});
  cases.push_back({"factor x^3-x^2-x-1", [&] { g_sink += format(factor(f_poly)).size(); }});
  cases.push_back({"polynomial_gcd(x^4-1, x^2-1)", [&] { g_sink += format(polynomial_gcd(gcd_a, gcd_b)).size(); }});
  cases.push_back({"limit sin(x)/x, x->0", [&] {
    auto r = limit(DIV(sin(x), x), limit_point(x, N(0)));
    g_sink += r.value.is_null() ? 0 : format(r.value).size();
  }});
  cases.push_back({"series exp(x), order 8", [&] {
    auto r = series(exp(x), x, 8);
    g_sink += format(normal_series(r)).size();
  }});
  const Pattern add_xy = headed(Identifier{"add"}, {variable(Identifier{"x_"}), variable(Identifier{"y_"})});
  cases.push_back({"match_flat add(b,a) vs add{x_,y_}", [&] {
    auto r = match_flat(add({y, x}), add_xy);
    g_sink += r ? 1 : 0;
  }});
  const RewriteRule rule{0, headed(Identifier{"add"}, {variable(Identifier{"x_"}), literal(N(1))}),
                         [](const MatchResult& m) {
                           const auto b = m.bound(Identifier{"x_"});
                           return b ? pow(*b, 2) : number(0);
                         }};
  cases.push_back({"replace_all add{x_,1} -> x^2", [&] {
    g_sink += format(replace_all(add({x, N(1)}), {rule})).size();
  }});
  const Expression build_arg = add({mul({N(3), pow(x, 2)}), mul({N(2), x}), N(5)});
  cases.push_back({"construction add(3x^2,2x,5)", [&] { g_sink += format(build_arg).size(); }});
  auto dsolve_cc = [&](std::vector<Expression> coeffs, Expression forcing) {
    OdeSpec spec;
    spec.kind = OdeClass::ConstantCoefficients;
    spec.order = 2;
    spec.coeffs = std::move(coeffs);
    spec.qx = std::move(forcing);
    const auto r = ode_solve_exact(spec);
    g_sink += r.family.is_null() ? 0 : format(r.family).size();
  };
  cases.push_back({"dsolve y''+y=0", [&] { dsolve_cc({N(1), N(0), N(1)}, Expression()); }});
  cases.push_back({"dsolve y''+2y'+y=sin(x)", [&] { dsolve_cc({N(1), N(2), N(1)}, sin(x)); }});
  cases.push_back({"dsolve y''-y=0", [&] { dsolve_cc({N(-1), N(0), N(1)}, Expression()); }});
  cases.push_back({"dsolve y'+x*y=0", [&] {
    OdeSpec spec;
    spec.kind = OdeClass::FirstOrderLinear;
    spec.order = 1;
    spec.px = x;
    spec.qx = N(0);
    const auto r = ode_solve_exact(spec);
    g_sink += r.family.is_null() ? 0 : format(r.family).size();
  }});
  cases.push_back({"dsolve IVP y''+y=0 Laplace", [&] {
    OdeSpec spec;
    spec.kind = OdeClass::ConstantCoefficients;
    spec.order = 2;
    spec.coeffs = {N(1), N(0), N(1)};
    const auto r = ode_solve_ivp_laplace(spec, {{0, N(0), N(1)}, {1, N(0), N(0)}});
    g_sink += r.solution.is_null() ? 0 : format(r.solution).size();
  }});

  std::printf("bench_perf — min_ms=%d\n", min_ms);
  for (const auto& c : cases) run_case(c, min_ms);
  std::printf("sink=%lld\n", (long long)g_sink);
  return 0;
}

// bench_everyday — microbenchmark de workloads do DIA A DIA (operações
// representativas tiradas das suítes reais; NÃO stress). Mede por operação:
// tempo/op, alocações/op (contador global de operator new/delete), bytes/op
// e pico de bytes vivos durante a janela cronometrada.
//
// Uso: ./bench_everyday [min_ms]   (janela alvo por operação, default 150ms)
// Build (Release, contra build/libsymmath.a):
//   g++ -std=c++17 -O2 -I include tools/bench_everyday.cpp build/libsymmath.a -o bench_everyday.exe
// Build (-pg, para gprof): mesmo comando com -pg contra build-prof/libsymmath.a.
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

#include "symmath/algebra/expand.hpp"
#include "symmath/algebra/factor.hpp"
#include "symmath/algebra/simplify.hpp"
#include "symmath/algebra/trigonometric.hpp"
#include "symmath/algebra/rational.hpp"
#include "symmath/algebra/complex.hpp"
#include "symmath/algebra/groebner.hpp"
#include "symmath/calculus/differentiate.hpp"
#include "symmath/calculus/integrate.hpp"
#include "symmath/calculus/limit.hpp"
#include "symmath/calculus/series.hpp"
#include "symmath/core/equivalence.hpp"
#include "symmath/core/format.hpp"
#include "symmath/engine/patterns.hpp"
#include "symmath/inequalities/inequality_solve.hpp"
#include "symmath/linalg/matrix.hpp"
#include "symmath/linalg/solve.hpp"
#include "symmath/solver/solve.hpp"

using namespace symmath;
using namespace std::chrono;

// --- Contadores globais de alocação (substituem operator new/delete) ---------
std::atomic<unsigned long long> g_alloc_count{0};
std::atomic<unsigned long long> g_alloc_bytes{0};
std::atomic<long long> g_live_bytes{0};
std::atomic<long long> g_peak_live{0};

static void* counted_alloc(std::size_t n) {
  void* p = std::malloc(n ? n : 1);
  if (p) {
    g_alloc_count.fetch_add(1, std::memory_order_relaxed);
    g_alloc_bytes.fetch_add(n, std::memory_order_relaxed);
    long long live = g_live_bytes.fetch_add(static_cast<long long>(n), std::memory_order_relaxed) +
                     static_cast<long long>(n);
    long long peak = g_peak_live.load(std::memory_order_relaxed);
    while (live > peak && !g_peak_live.compare_exchange_weak(peak, live, std::memory_order_relaxed)) {
    }
  }
  return p;
}
void* operator new(std::size_t n) {
  if (void* p = counted_alloc(n)) return p;
  throw std::bad_alloc();
}
void* operator new[](std::size_t n) {
  if (void* p = counted_alloc(n)) return p;
  throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t n) noexcept {
  g_live_bytes.fetch_sub(static_cast<long long>(n), std::memory_order_relaxed);
  std::free(p);
}
void operator delete[](void* p, std::size_t n) noexcept {
  g_live_bytes.fetch_sub(static_cast<long long>(n), std::memory_order_relaxed);
  std::free(p);
}

// --- Runner ------------------------------------------------------------------
struct Case {
  const char* name;
  std::function<void()> run;
};
volatile long long g_sink = 0;

static void run_case(const Case& c, long long min_ms) {
  for (int i = 0; i < 3; ++i) c.run();  // warmup
  unsigned long long reps = 1;
  double seconds = 0;
  double allocs_per = 0, bytes_per = 0;
  while (seconds * 1000.0 < static_cast<double>(min_ms) && reps <= (1ULL << 22)) {
    unsigned long long before_count = g_alloc_count.load(std::memory_order_relaxed);
    unsigned long long before_bytes = g_alloc_bytes.load(std::memory_order_relaxed);
    auto t0 = steady_clock::now();
    for (unsigned long long i = 0; i < reps; ++i) c.run();
    auto t1 = steady_clock::now();
    seconds = duration<double>(t1 - t0).count();
    allocs_per = static_cast<double>(g_alloc_count.load(std::memory_order_relaxed) - before_count) /
                 static_cast<double>(reps);
    bytes_per = static_cast<double>(g_alloc_bytes.load(std::memory_order_relaxed) - before_bytes) /
                static_cast<double>(reps);
    if (seconds * 1000.0 >= static_cast<double>(min_ms)) break;
    reps *= 2;
  }
  std::printf("%-34s %9llu reps %9.2f us/op %9.1f allocs/op %10.0f B/op\n", c.name, reps,
              seconds * 1e6 / static_cast<double>(reps), allocs_per, bytes_per);
}

int main(int argc, char** argv) {
  const long long min_ms = argc > 1 ? std::atoll(argv[1]) : 150;
  const Expression X = symbol("x"), Y = symbol("y");
  const auto N = [](long long v) { return number(v); };

  const Expression binom3 = pow(add({X, N(1)}), 3);
  const Expression binom2 = pow(add({X, N(1)}), 2);
  const Expression poly4 = add({pow(X, 4), mul({N(-5), pow(X, 2)}), N(4)});
  const Expression poly6 = add({pow(X, 6), N(-1)});
  const Expression frac = add({pow(X, 2), N(-1)}) / add({X, N(-1)});
  const Expression trig_id = add({pow(sin(X), 2), pow(cos(X), 2)});
  const Expression trig_prod = mul({sin(add({X, Y})), cos(add({X, mul({N(-1), Y})}))});
  const Expression diff_in = mul({sin(pow(X, 2)), exp(X)});
  const Expression int_in = mul({pow(X, 2), exp(mul({N(-1), X}))});
  const Expression limit_in = sin(X) / X;
  const Expression seq_in = exp(X);
  const Expression quad_eq = cond_equal(add({pow(X, 2), mul({N(-3), X}), N(2)}), N(0));
  const Expression cubic_eq = cond_equal(add({pow(X, 3), N(-2)}), N(0));
  const Expression pw_abs = piecewise({cond_greater(X, N(0)), X, cond_leq(X, N(0)), mul({N(-1), X})});
  const Expression cx_in = mul({complex_number(N(1), N(2)), complex_number(N(3), N(4))});

  std::vector<Case> cases;
  cases.push_back({"expand (x+1)^3", [&] { g_sink += format(expand(binom3)).size(); }});
  cases.push_back({"expand_all (x+y)^3*z", [&] {
    g_sink += format(expand_all(mul({pow(add({X, Y}), 3), symbol("z")}))).size(); }});
  cases.push_back({"factor x^4-5x^2+4", [&] { g_sink += format(factor(poly4)).size(); }});
  cases.push_back({"factor x^6-1", [&] { g_sink += format(factor(poly6)).size(); }});
  cases.push_back({"simplify (x^2-1)/(x-1)", [&] { g_sink += format(simplify(frac)).size(); }});
  cases.push_back({"simplify x/x", [&] { g_sink += format(simplify(X / X)).size(); }});
  cases.push_back({"full_simplify sin^2+cos^2", [&] { g_sink += format(full_simplify(trig_id)).size(); }});
  cases.push_back({"trig_expand sin(x+y)*cos(x-y)", [&] { g_sink += format(trig_expand(trig_prod)).size(); }});
  cases.push_back({"trig_reduce sin^2+cos^2", [&] { g_sink += format(trig_reduce(trig_id)).size(); }});
  cases.push_back({"trig_factor sin^2-cos^2", [&] {
    g_sink += format(trig_factor(add({pow(sin(X), 2), mul({N(-1), pow(cos(X), 2)})}))).size(); }});
  cases.push_back({"differentiate sin(x^2)*exp(x)", [&] { g_sink += format(differentiate(diff_in, X)).size(); }});
  cases.push_back({"differentiate order=2", [&] { g_sink += format(differentiate(diff_in, X, 2)).size(); }});
  cases.push_back({"integrate x^2*exp(-x)", [&] {
    auto r = integrate(int_in, X); g_sink += r.value.is_null() ? 0 : format(r.value).size(); }});
  cases.push_back({"limit sin(x)/x @ 0", [&] {
    auto r = limit(limit_in, limit_point(X, N(0))); g_sink += r.value.is_null() ? 0 : format(r.value).size(); }});
  cases.push_back({"series exp(x), order 6", [&] {
    auto s = series(seq_in, X, 6); g_sink += format(normal_series(s)).size(); }});
  cases.push_back({"solve_one x^2-3x+2==0", [&] {
    auto r = solve_one({quad_eq}, X); g_sink += static_cast<long long>(r.solutions.size()); }});
  cases.push_back({"solve_one x^3-2==0", [&] {
    auto r = solve_one({cubic_eq}, X); g_sink += static_cast<long long>(r.solutions.size()); }});
  cases.push_back({"solve linear 2x2", [&] {
    auto r = solve({cond_equal(add({mul({N(2), X}), Y}), N(3)),
                    cond_equal(add({X, mul({N(2), Y})}), N(4))},
                   {X, Y});
    g_sink += static_cast<long long>(r.solutions.size()); }});
  cases.push_back({"reduce_inequality x^2>1", [&] {
    auto r = reduce_inequality(cond_greater(pow(X, 2), N(1)), X);
    g_sink += static_cast<long long>(r.pieces.size()); }});
  cases.push_back({"reduce_inequality (x+1)/(x-1)>0", [&] {
    auto r = reduce_inequality(cond_greater(add({X, N(1)}) / add({X, N(-1)}), N(0)), X);
    g_sink += static_cast<long long>(r.pieces.size()); }});
  cases.push_back({"power_expand (x*y)^(1/2) pos", [&] {
    g_sink += format(power_expand(pow(mul({X, Y}), rational(1, 2)),
                                  assumptions({positive(X), positive(Y)}))).size(); }});
  cases.push_back({"piecewise_expand 2*|x|", [&] {
    g_sink += format(piecewise_expand(mul({N(2), pw_abs}))).size(); }});
  cases.push_back({"complex_expand (1+2i)(3+4i)", [&] { g_sink += format(complex_expand(cx_in)).size(); }});
  cases.push_back({"match_with_bindings f(x_,x_)", [&] {
    auto r = match_with_bindings(custom_function(Identifier{"f"}, {symbol("a"), symbol("a")}),
                                 headed(Identifier{"f"}, {variable(Identifier{"x"}), variable(Identifier{"x"})}));
    g_sink += r.matched() ? 1 : 0; }});
  cases.push_back({"replace_all f(x_,x_) -> p(x)", [&] {
    RewriteRule rule{1, headed(Identifier{"f"}, {variable(Identifier{"x"}), variable(Identifier{"x"})}),
                     [](const MatchResult& m) { return custom_function(Identifier{"p"}, {m.bound(Identifier{"x"})}); }};
    g_sink += format(replace_all(list({custom_function(Identifier{"f"}, {symbol("a"), symbol("a")}),
                                      custom_function(Identifier{"f"}, {symbol("a"), symbol("b")})}), {rule}))
                  .size(); }});
  cases.push_back({"determinant 3x3", [&] {
    Matrix m = Matrix::from_rows({Vector({number(1), number(2), number(3)}),
                                  Vector({number(0), number(1), number(4)}),
                                  Vector({number(5), number(6), number(0)})});
    auto r = determinant(m); g_sink += r.value.is_null() ? 0 : format(r.value).size(); }});
  cases.push_back({"equivalent(x+1, 1+x)", [&] { g_sink += equivalent(add({X, N(1)}), add({N(1), X})) ? 1 : 0; }});
  cases.push_back({"format x^2+3x+1", [&] { g_sink += format(add({pow(X, 2), mul({N(3), X}), N(1)})).size(); }});
  cases.push_back({"groebner small system", [&] {
    auto r = groebner(std::vector<Expression>{add({pow(X, 2), pow(Y, 2), N(-1)}),
                                              add({X, mul({N(-1), Y})})},
                      std::vector<Expression>{X, Y}, GroebnerOrder::Lex, groebner_qq());
    g_sink += static_cast<long long>(r.basis.size()); }});

  for (const Case& c : cases) run_case(c, min_ms);
  std::printf("sink=%lld total_allocs=%llu total_bytes=%llu\n", g_sink, g_alloc_count.load(),
              g_alloc_bytes.load());
  return 0;
}

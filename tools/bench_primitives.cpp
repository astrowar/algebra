// bench_primitives — custo das primitivas que todo o motor usa a cada nó.
// Complementa bench_everyday: se args()/construtores dominam, o ganho vem de
// reduzir cópias de AST, não de reescrever algoritmos.
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <vector>
#include "symmath/core/expression.hpp"
#include "symmath/core/format.hpp"
using namespace symmath;
using namespace std::chrono;

std::atomic<unsigned long long> g_alloc_count{0};
std::atomic<unsigned long long> g_alloc_bytes{0};
void* operator new(std::size_t n) {
  if (void* p = std::malloc(n ? n : 1)) {
    g_alloc_count.fetch_add(1, std::memory_order_relaxed);
    g_alloc_bytes.fetch_add(n, std::memory_order_relaxed);
    return p;
  }
  throw std::bad_alloc();
}
void* operator new[](std::size_t n) {
  if (void* p = std::malloc(n ? n : 1)) {
    g_alloc_count.fetch_add(1, std::memory_order_relaxed);
    g_alloc_bytes.fetch_add(n, std::memory_order_relaxed);
    return p;
  }
  throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }
volatile long long g_sink = 0;

struct Case { const char* name; std::function<void()> run; };
static void run_case(const Case& c, long long min_ms) {
  for (int i = 0; i < 3; ++i) c.run();
  unsigned long long reps = 1; double seconds = 0, ap = 0, bp = 0;
  while (seconds * 1000.0 < static_cast<double>(min_ms) && reps <= (1ULL << 22)) {
    unsigned long long bc = g_alloc_count.load(), bb = g_alloc_bytes.load();
    auto t0 = steady_clock::now();
    for (unsigned long long i = 0; i < reps; ++i) c.run();
    auto t1 = steady_clock::now();
    seconds = duration<double>(t1 - t0).count();
    ap = static_cast<double>(g_alloc_count.load() - bc) / reps;
    bp = static_cast<double>(g_alloc_bytes.load() - bb) / reps;
    if (seconds * 1000.0 >= static_cast<double>(min_ms)) break;
    reps *= 2;
  }
  std::printf("%-32s %9llu reps %9.2f ns/op %7.1f allocs/op %8.0f B/op\n", c.name, reps,
              seconds * 1e9 / reps, ap, bp);
}

int main(int argc, char** argv) {
  const long long min_ms = argc > 1 ? std::atoll(argv[1]) : 200;
  const Expression X = symbol("x"), Y = symbol("y");
  Expression deep = X;
  for (int i = 0; i < 20; ++i) deep = add({deep, Y});  // cadeia de 20 Adds
  Expression wide = add({X, Y, X, Y, X, Y, X, Y, X});
  std::vector<Case> cases;
  cases.push_back({"args() deep (20 Add)", [&] { g_sink += static_cast<long long>(deep.args().size()); }});
  cases.push_back({"args() wide (9 termos)", [&] { g_sink += static_cast<long long>(wide.args().size()); }});
  cases.push_back({"make_mul(x, y, 2)", [&] { g_sink += format(make_mul({X, Y, number(2)})).size(); }});
  cases.push_back({"make_add(x, y, 2)", [&] { g_sink += format(make_add({X, Y, number(2)})).size(); }});
  cases.push_back({"number(42)", [&] { g_sink += format(number(42)).size(); }});
  cases.push_back({"symbol(\"x\")", [&] { g_sink += format(symbol("x")).size(); }});
  cases.push_back({"expr_equal(deep, deep)", [&] { g_sink += expr_equal(deep, deep) ? 1 : 0; }});
  cases.push_back({"try_rational(number(42))", [&] { g_sink += number(42).try_rational().has_value() ? 1 : 0; }});
  cases.push_back({"format(deep)", [&] { g_sink += format(deep).size(); }});
  cases.push_back({"format(wide)", [&] { g_sink += format(wide).size(); }});
  for (const Case& c : cases) run_case(c, min_ms);
  return 0;
}

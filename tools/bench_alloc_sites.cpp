// bench_alloc_sites — atribui cada alocação (operator new) ao seu chamador
// imediato (return address) e imprime o top-N por contagem. Uso:
//   ./bench_alloc_sites 200 | python tools/addr2line_sites.py bench_alloc_sites.exe
// Requer build com -g (lib e harness) para addr2line resolver linhas.
// NÃO mede tempo: só onde as alocações nascem, em workloads do dia a dia.
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <algorithm>
#include <vector>
#include "symmath/algebra/expand.hpp"
#include "symmath/algebra/factor.hpp"
#include "symmath/algebra/simplify.hpp"
#include "symmath/algebra/trigonometric.hpp"
#include "symmath/calculus/differentiate.hpp"
#include "symmath/calculus/integrate.hpp"
#include "symmath/calculus/limit.hpp"
#include "symmath/calculus/series.hpp"
#include "symmath/inequalities/inequality_solve.hpp"
#include "symmath/solver/solve.hpp"

using namespace symmath;
// Tabela hash de armazenamento ESTATICO (zero-init, sem construtor): operator new
// roda durante a inicializacao estatica, antes de qualquer global com ctor.
struct SiteEntry { std::uintptr_t addr = 0; unsigned long long count = 0; };
SiteEntry g_sites[65536];
void* counted_alloc(std::size_t n) {
  void* p = std::malloc(n ? n : 1);
  if (p) {
    const std::uintptr_t addr = reinterpret_cast<std::uintptr_t>(__builtin_return_address(1));
    std::size_t slot = static_cast<std::size_t>(addr * 2654435761ULL) & 65535u;
    while (g_sites[slot].addr != 0 && g_sites[slot].addr != addr) slot = (slot + 1) & 65535u;
    if (g_sites[slot].addr == 0) g_sites[slot].addr = addr;
    g_sites[slot].count++;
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
void operator delete(void*) noexcept {}
void operator delete[](void*) noexcept {}
void operator delete(void*, std::size_t) noexcept {}
void operator delete[](void*, std::size_t) noexcept {}

struct Case { const char* name; std::function<void()> run; };
volatile long long g_sink = 0;

int main(int argc, char** argv) {
  const long long reps = argc > 1 ? std::atoll(argv[1]) : 200;
  const Expression X = symbol("x"), Y = symbol("y");
  const auto N = [](long long v) { return number(v); };
  const Expression binom3 = pow(add({X, N(1)}), 3);
  const Expression poly4 = add({pow(X, 4), mul({N(-5), pow(X, 2)}), N(4)});
  const Expression frac = add({pow(X, 2), N(-1)}) / add({X, N(-1)});
  const Expression trig_id = add({pow(sin(X), 2), pow(cos(X), 2)});
  const Expression diff_in = mul({sin(pow(X, 2)), exp(X)});
  const Expression int_in = mul({pow(X, 2), exp(mul({N(-1), X}))});
  const Expression quad_eq = cond_equal(add({pow(X, 2), mul({N(-3), X}), N(2)}), N(0));
  std::vector<Case> cases;
  cases.push_back({"integrate x^2*exp(-x)", [&] { auto r = integrate(int_in, X); g_sink += r.value.is_null() ? 0 : 1; }});
  cases.push_back({"reduce_inequality (x+1)/(x-1)>0", [&] {
    auto r = reduce_inequality(cond_greater(add({X, N(1)}) / add({X, N(-1)}), N(0)), X);
    g_sink += static_cast<long long>(r.pieces.size()); }});
  cases.push_back({"simplify (x^2-1)/(x-1)", [&] { g_sink += simplify(frac).args().size(); }});
  cases.push_back({"differentiate order=2", [&] { g_sink += differentiate(diff_in, X, 2).args().size(); }});
  cases.push_back({"series exp(x) order 6", [&] { g_sink += normal_series(series(exp(X), X, 6)).args().size(); }});
  cases.push_back({"expand (x+1)^3", [&] { g_sink += expand(binom3).args().size(); }});
  cases.push_back({"factor x^4-5x^2+4", [&] { g_sink += factor(poly4).args().size(); }});
  cases.push_back({"solve_one x^2-3x+2==0", [&] { g_sink += static_cast<long long>(solve_one({quad_eq}, X).solutions.size()); }});
  for (const Case& c : cases) {
    for (auto& e : g_sites) e = SiteEntry{};
    for (long long i = 0; i < reps; ++i) c.run();
    std::printf("== %s (%lld reps) ==\n", c.name, reps);
    std::vector<std::pair<std::uintptr_t, unsigned long long>> rows;
    for (const auto& e : g_sites) if (e.addr != 0) rows.emplace_back(e.addr, e.count);
    std::sort(rows.begin(), rows.end(), [](auto& a, auto& b) { return a.second > b.second; });
    for (size_t i = 0; i < rows.size() && i < 15; ++i)
      std::printf("  0x%llx  %llu\n", static_cast<unsigned long long>(rows[i].first), rows[i].second);
  }
  return 0;
}

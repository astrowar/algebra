// probe_alloc_sites.cpp — PERFIL de call-sites das alocações por operação (checklist item 5).
// Hook operator new captura backtrace RAW (endereços); resolução posterior com addr2line.
// Reentrância: dentro do hook não há mais contagem (backtrace pode alocar).
#include "symmath/calculus/integrate.hpp"
#include "symmath/core/expression.hpp"

#include <execinfo.h>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <vector>

namespace {
bool g_armed = false;
bool g_in_hook = false;
unsigned long long g_total = 0;
std::map<std::vector<void*>, unsigned long long> g_sites;
}  // namespace

void* operator new(size_t sz) {
  void* p = std::malloc(sz ? sz : 1);
  if (g_armed && !g_in_hook) {
    g_in_hook = true;
    ++g_total;
    void* bt[6] = {nullptr};
    const int n = ::backtrace(bt, 6);
    std::vector<void*> key(bt, bt + (n > 4 ? 4 : n));  // até caller direto+2
    ++g_sites[key];
    g_in_hook = false;
  }
  return p;
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, size_t sz) noexcept { std::free(p); (void)sz; }
void* operator new[](size_t sz) {
  void* p = std::malloc(sz ? sz : 1);
  if (g_armed && !g_in_hook) { g_in_hook = true; ++g_total; g_in_hook = false; }
  return p;
}
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete[](void* p, size_t sz) noexcept { std::free(p); (void)sz; }

using namespace symmath;
Expression X() { return symbol("x"); }

int main() {
  auto rational_case = [] {
    return integrate(number(1) / (pow(X(), 2) - number(1)), X());
  };
  (void)rational_case();  // warm-up
  g_armed = true;
  const auto r = rational_case();
  g_armed = false;
  std::printf("total=%llu resolved=%d sites=%zu\n", g_total, r.resolved() ? 1 : 0, g_sites.size());
  // TODOS os sites p/ agregação externa por função
  for (const auto& [key, count] : g_sites) {
    std::printf("%llu :", count);
    for (void* f : key) std::printf(" %p", f);
    std::printf("\n");
  }
  return 0;
}
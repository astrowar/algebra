// probe_alloc.cpp — baseline de heap por operação (seção 3.3 da missão de tamanho).
// Hooka operator new/delete globalmente e roda um conjunto FIXO de operações simbólicas,
// reportando alocações e pico por operação. Números são COMPARATIVOS antes/depois no host
// (x86-64: ponteiros 8B sobrestimam estruturas vs ESP32 4B) — nunca valor absoluto.
//
// Compilar contra o build com exceções (build-sz-host):
//   g++ -std=c++17 -I include tools/probe_alloc.cpp build-sz-host/libsymmath.a -o probe_alloc.exe
#include "symmath/calculus/integrate.hpp"
#include "symmath/calculus/differentiate.hpp"
#include "symmath/calculus/limit.hpp"
#include "symmath/core/expression.hpp"

#include <cstdio>
#include <cstdlib>

namespace {
unsigned long long g_live = 0, g_peak = 0, g_count = 0, g_allocs = 0;
bool g_armed = false;

void note(size_t bytes) {
  if (!g_armed) return;
  ++g_count;
  ++g_allocs;
  g_live += static_cast<long long>(bytes);
  if (static_cast<unsigned long long>(g_live) > g_peak) g_peak = g_live;
}
void unnote(size_t bytes) {
  if (!g_armed || bytes == 0) return;
  --g_count;
  g_live -= static_cast<long long>(bytes);
}
}  // namespace

// Base: malloc direto — chamar ::operator new aqui seria recursao infinita
// (a definicao global substitui a padrao).
void* operator new(size_t sz) {
  void* p = std::malloc(sz ? sz : 1);
  note(sz);
  return p;
}
void operator delete(void* p) noexcept {
  if (p) { unnote(8); std::free(p); }  // sem tamanho: delta aproximado so no contador
}
void operator delete(void* p, size_t sz) noexcept {
  if (p) { unnote(sz); std::free(p); }
}
void* operator new[](size_t sz) {
  void* p = std::malloc(sz ? sz : 1);
  note(sz);
  return p;
}
void operator delete[](void* p) noexcept {
  if (p) { unnote(8); std::free(p); }
}
void operator delete[](void* p, size_t sz) noexcept {
  if (p) { unnote(sz); std::free(p); }
}

using namespace symmath;

Expression X() { return symbol("x"); }
Expression one() { return number(1); }

struct OpCase { const char* name; int (*run)(); };

int op_integrate_sin() { return integrate(sin(X()), X()).resolved() ? 1 : 0; }
int op_integrate_rational() {
  return integrate(one() / (pow(X(), 2) - one()), X()).resolved() ? 1 : 0;
}
int op_integrate_poly() { return integrate(pow(X(), 3), X()).resolved() ? 1 : 0; }
int op_differentiate_trig() { return !differentiate(sin(number(3) * X()), X()).is_null() ? 1 : 0; }
int op_differentiate_quotient() {
  return !differentiate((pow(X(), 2) + X()) / (X() - one()), X()).is_null() ? 1 : 0;
}
int op_limit_basic() {
  LimitResult r = limit(sin(X()) / X(), limit_point(X(), one()));
  return r.resolved() ? 1 : 0;
}

int main() {
  OpCase cases[] = {
      {"integrate sin(x)", op_integrate_sin},
      {"integrate 1/(x^2-1)", op_integrate_rational},
      {"integrate x^3", op_integrate_poly},
      {"differentiate sin(3x)", op_differentiate_trig},
      {"differentiate (x^2+x)/(x-1)", op_differentiate_quotient},
      {"limit sin(x)/x@1", op_limit_basic},
  };
  for (const OpCase& c : cases) {
    (void)c.run();  // warm-up fora do contador: paga estáticos uma vez só
    g_armed = true;
    g_live = g_peak = g_count = g_allocs = 0;
    const int ok = c.run();
    g_armed = false;
    printf("%-30s allocs=%llu pico_bytes=%llu live_final=%lld status=%s\n", c.name,
           g_allocs, g_peak, g_live, ok ? "ok" : "null/reject");
  }
  return 0;
}
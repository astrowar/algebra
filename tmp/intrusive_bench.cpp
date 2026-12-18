// [INTRUSIVE-RC/F3] Micro-benchmark cópia/destruição ANTES→DEPOIS da troca do ownership.
// Workloads deliberadamente FORA do território de poly_canon/integ/solve (contaminação com o
// agente irmão): pura construção/fábrica/cópia/DAG/ninho — caminho exclusivamente NodePtr.
#include <symmath/core/expression.hpp>
#include <symmath/algebra/expand.hpp>

#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <vector>

namespace {
unsigned long long g_live = 0, g_peak = 0, g_allocs = 0;
struct Prefix { std::size_t size; };
constexpr std::size_t kPrefix = 16;
}

void* operator new(std::size_t n) {
  ++g_allocs;
  char* raw = static_cast<char*>(std::malloc(n + kPrefix));
  if (!raw) throw std::bad_alloc();
  reinterpret_cast<Prefix*>(raw)->size = n;
  g_live += n;
  if (g_live > g_peak) g_peak = g_live;
  return raw + kPrefix;
}
void operator delete(void* p) noexcept {
  if (!p) return;
  char* raw = static_cast<char*>(p) - kPrefix;
  g_live -= reinterpret_cast<Prefix*>(raw)->size;
  std::free(raw);
}
void operator delete(void* p, std::size_t) noexcept { operator delete(p); }
void* operator new[](std::size_t n) { return operator new(n); }
void operator delete[](void* p) noexcept { operator delete(p); }
void operator delete[](void* p, std::size_t) noexcept { operator delete(p); }

namespace {
double qpc_ms() {
  static LARGE_INTEGER freq{};
  LARGE_INTEGER now;
  QueryPerformanceCounter(&now);
  if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);
  return static_cast<double>(now.QuadPart) * 1000.0 / static_cast<double>(freq.QuadPart);
}

using symmath::Expression;

// W1: N cópias por valor de Expression estrutural + destruições (custo do handle na cópia).
void bench_copy_destroy(int rounds) {
  const Expression seed = symmath::expand(
      symmath::pow(symmath::symbol("x") + symmath::number(1), symmath::number(8)));
  double t0 = qpc_ms();
  unsigned long long sink = 0;
  for (int r = 0; r < rounds; ++r) {
    Expression e = seed;                     // copia (rc+1)
    for (int i = 0; i < 50; ++i) {
      Expression c = e;                      // 50 cópias por semente
      sink += symmath::count_nodes(c);       // traversal leitura
    }                                         // 50 destruições em cascata aqui
  }
  double ms = qpc_ms() - t0;
  std::printf("W1 copy-destroy: %d rodadas x51 copias = %.2f ms (%.1f ns/copia+destrucao) sink=%llu\n",
              rounds, ms, ms * 1e6 / (rounds * 51.0), sink);
}

// W2: DAG compartilhado ×200 destruições (caminho rc→0 com subárvores pineadas).
void bench_dag_destroy(int rounds) {
  double t0 = qpc_ms();
  for (int r = 0; r < rounds; ++r) {
    const Expression x = symmath::symbol("x");
    const Expression shared = x * x - symmath::number(1);
    {
      const Expression use_a = shared * shared;
      const Expression heavy = symmath::expand(symmath::pow(use_a, symmath::number(4)));
      if (heavy.is_null()) std::abort();
    }  // destruição completa do DAG aqui
  }
  std::printf("W2 dag-x%d: %.2f ms total\n", rounds, qpc_ms() - t0);
}

// W3: ninho profundo 120 níveis construído+destruído (cascata rc→0 recursal-acotada QV2).
void bench_ninho(int rounds) {
  double t0 = qpc_ms();
  for (int r = 0; r < rounds; ++r) {
    Expression deep = symmath::symbol("x");
    for (int i = 0; i < 120; ++i) deep = deep + symmath::number(1);
  }
  std::printf("W3 ninho-120 x%d: %.2f ms total\n", rounds, qpc_ms() - t0);
}
}  // namespace

int main() {
  std::printf("[bench ownership intrusivo] sizeof(Expression)=%zu sizeof(Node)=%zu\n",
              sizeof(Expression), sizeof(symmath::Node));
  bench_copy_destroy(2000);   // ~102k árvores de 8 nós expandidos... controlado
  bench_dag_destroy(300);
  bench_ninho(300);
  std::printf("heap vivo final=%llu pico=%llu alocs=%llu\n", g_live, g_peak, g_allocs);
  return 0;
}
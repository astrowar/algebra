// probe_destroy_deep.cpp — EVIDÊNCIA QV2 elo 1 (VIA D): destruição iterativa heap±0.
// Mede alocações NETVAS durante a DESTRUÇÃO de cadeias profundas e reuso compartilhado (DAG):
// constrói fora do contador, reseta DENTRO — delta de allocs no destroy deve ser ~0 e nenhum
// novo operator new além dos frees naturais. Antes/depois VIA-D comparável pelo mesmo binário.
#include "symmath/core/expression.hpp"
#include "symmath/core/format.hpp"

#include <cstdio>
#include <cstdlib>

namespace {
long long g_live = 0, g_peak = 0, g_allocs = 0, g_frees = 0;
bool g_armed = false;
void note_new(size_t s) {
  if (!g_armed) return;
  ++g_allocs; g_live += static_cast<long long>(s);
  if (static_cast<unsigned long long>(g_live) > g_peak) g_peak = g_live;
}
}  // namespace

void* operator new(size_t sz) { void* p = std::malloc(sz ? sz : 1); note_new(sz); return p; }
void operator delete(void* p) noexcept {
  if (p && g_armed) { --g_frees; g_live -= 16; }  // aproximação por falta de tamanho sem-size
  std::free(p);
}
void operator delete(void* p, size_t sz) noexcept {
  if (p && g_armed) { --g_frees; g_live -= static_cast<long long>(sz); }
  std::free(p);
}
void* operator new[](size_t sz) { void* p = std::malloc(sz ? sz : 1); note_new(sz); return p; }
void operator delete[](void* p) noexcept { if (p && g_armed) --g_frees; std::free(p); }
void operator delete[](void* p, size_t sz) noexcept {
  if (p && g_armed) { --g_frees; g_live -= static_cast<long long>(sz); }
  std::free(p);
}

using namespace symmath;

int main() {
  // cadeia esquerda profunda 500 (teto host 512-provisório comporta)
  Expression chain = symbol("x");
  for (int i = 0; i < 500; ++i) chain = chain + symbol("x");
  const std::string form = format(chain);   // sanity: construção+saida antes do destroy medido

  g_armed = true;
  g_live = g_peak = g_allocs = g_frees = 0;
  chain = Expression();                     // DESTRUIÇÃO medida (iterativa VIA D)
  g_armed = false;
  std::printf("deep_chain_500 destroy: allocs=%lld frees=%lld live_final=%lld\n",
              g_allocs, g_frees, g_live);

  // DAG reuso compartilhado: subárvore usada em dois pais; destruição também medida
  Expression shared_leaf = mul({symbol("y"), symbol("z")});
  Expression dag = add({shared_leaf, shared_leaf, pow(shared_leaf, number(2))});
  (void)format(dag);
  g_armed = true;
  g_live = g_peak = g_allocs = g_frees = 0;
  dag = Expression();
  shared_leaf = Expression();               // última posse vai aqui => floresta compartilhada morre aqui
  g_armed = false;
  std::printf("dag_shared destroy:     allocs=%lld frees=%lld live_final=%lld\n",
              g_allocs, g_frees, g_live);
  std::printf("form_len=%zu ok\n", form.size());
  return 0;
}
// F1 parte B: onde mora a Folga DENTRO do Node (uniao vs type vs args) + tamanho REAL do
// bloco make_shared por no (histograma fixo, sem containers globais).
#include <symmath/core/expression.hpp>
#include <cstdio>
#include <cstdlib>
#include <new>
namespace {
unsigned long long g_req[256] = {0};   // indexa tamanho ate 255B
unsigned long long g_allocs = 0;
bool g_capture = false;
}
void* operator new(std::size_t n) {
  ++g_allocs;
  if (g_capture && n <= 255) g_req[n]++;
  void* p = std::malloc(n);
  if (!p) throw std::bad_alloc();
  return p;
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
int main() {
  namespace sm = symmath;
  std::printf("[F1b-uniao]\n");
  std::printf("sizeof(NumericValue)=%zu sizeof(Identifier)=%zu sizeof(FnPayload)=%zu\n",
              sizeof(sm::NumericValue), sizeof(sm::Identifier), sizeof(sm::FnPayload));
  std::printf("offsetof(Node,value)=%zu offsetof(Node,symbol_id)=%zu offsetof(Node,fn_payload)=%zu offsetof(Node,extended)=%zu\n",
              offsetof(sm::Node, value), offsetof(sm::Node, symbol_id),
              offsetof(sm::Node, fn_payload), offsetof(sm::Node, extended));
  // bloco por no: apenas fabrica number(1) (Rational folha): 1 aloc Node+controle (+1 vector? args vazio nao aloca)
  g_allocs = 0;
  for (int i = 0; i < 256; ++i) g_req[i] = 0;
  g_capture = true;
  for (int i = 0; i < 1000; ++i) { sm::Expression e = sm::number(i); (void)e; }
  g_capture = false;
  std::printf("[F1b-bloco-por-no-hoje] (1000x number(): alocs=%llu)\n", g_allocs);
  for (int s = 0; s < 256; ++s) if (g_req[s] >= 500) std::printf("  %d B x %llu\n", s, g_req[s]);
}

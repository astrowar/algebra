// F1 PROBE DE ENCAIXE — refcontagem intrusiva no ownership do Node
// Pergunta: onde cabem rc(4B)+flags? rc dentro do Node ou sidecar na mesma alocação?
// Mede layout REAL de sizeof(Node), folgas de padding e o custo de alocação por nó hoje
// (make_shared<const Node>: bloco de controle _Sp_counted_* + Node) vs o sidecar proposto.
#include <symmath/core/expression.hpp>

#include <cstddef>
#include <cstdio>
#include <new>
#if 0
#include <unordered_map>
#endif

namespace sm = symmath;

namespace {
// Contador de pedidos de alocação POR TAMANHO (para ver o bloco por-noh de make_shared na prática)

unsigned long long g_live_bytes = 0, g_peak_bytes = 0, g_allocs = 0;
}  // namespace

void* operator new(std::size_t n) {
  ++g_allocs;
  g_live_bytes += n;
  if (g_live_bytes > g_peak_bytes) g_peak_bytes = g_live_bytes;
  void* p = std::malloc(n);
  if (!p) throw std::bad_alloc();
  return p;
}
void operator delete(void* p) noexcept {
  // não subtrai bytes aqui (histórico suficiente para o pico)
  std::free(p);
}
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void* operator new[](std::size_t n) { return operator new(n); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }

int main() {
  using sm::Node;
  std::printf("[F1-layout]\n");
  std::printf("sizeof(Node)            = %zu\n", sizeof(Node));
  std::printf("alignof(Node)           = %zu\n", alignof(Node));
  std::printf("offsetof(type)          = %zu\n", offsetof(Node, type));
  std::printf("offsetof(args)          = %zu\n", offsetof(Node, args));
  std::printf("sizeof(vector<NodePtr>) = %zu\n", sizeof(std::vector<sm::NodePtr>));
  std::printf("sizeof(NodePtr handle)  = %zu\n", sizeof(sm::NodePtr));
  // Folga útil: space entre fim da união-candidato e início de args, mais cauda após args.
  const std::size_t off_args = offsetof(Node, args);
  const std::size_t head_slack = off_args - 4 - sizeof(std::uint32_t);  // type em [0,4)
  std::printf("folga-head[type..args)  = %zu B além de `type`(4B)\n", head_slack);
  const std::size_t tail = sizeof(Node) - off_args - sizeof(std::vector<sm::NodePtr>);
  std::printf("cauda-pos-args          = %zu B\n", tail);

  // Custo real por nó HOJE: construir N Expressões folha/estruturais e ler histograma de tamanhos.
  std::printf("[F1-alloc-hoje]\n");
  const int kN = 50000;
  {
    unsigned long long base_allocs = g_allocs;
    for (int i = 0; i < kN; ++i) {
      sm::Expression e = sm::symbol("x") * sm::number(i % 7) + sm::sin(sm::symbol("y"));
      // destruído em cada volta: DAG trivial, uso exclusivo por construção
    }
    unsigned long long node_side = g_allocs - base_allocs;
    std::printf("alocs totais p/ %d expressões (mul+add+sin+racionais+símbolos) = %llu\n", kN, node_side);

  }
  std::printf("[F1-sidecar-proposto]\n");
  // Sidecar: header {u32 rc; pad} ANTES do Node na MESMA alocação.
  struct alignas(8) SidecarHeader { std::uint32_t rc; };
  const std::size_t pad = alignof(Node) >= sizeof(SidecarHeader) ? alignof(Node) : sizeof(SidecarHeader);
  std::printf("sizeof(header+pad)      = %zu\n", pad);
  std::printf("alocação por nó proposta = %zu + %zu = %zu B (sem controle block, sem átomos)\n",
              pad, sizeof(Node), pad + sizeof(Node));
  std::printf("economia por nó vs bloco de controle atual ≈ %lld B\n",
              static_cast<long long>(sizeof(sm::NodePtr)) /*ptr*/ + 24 /*_Sp_counted: vptr+2 contadores*/ - pad);
  return 0;
}
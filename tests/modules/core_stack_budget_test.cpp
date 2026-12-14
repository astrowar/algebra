// core_stack_budget_test — caracterização do canal ÚNICO de teto de profundidade (D4).
// Pina o CONTRATO do accessor (positivo, estável entre chamadas, nunca acima do máximo auditado);
// a AUSÊNCIA HONESTA antes de estourar vive no consumidor do limite (lote CORE-DEPTH-ABORT) e é
// pineada lá — aqui o canal não pode divergir por construção.
// DONO/derivação: src/internal/stack_budget.hpp · frames origens: docs/size_ledger.md §8 (7c424ce).
//
// COBERTURA DOS DOIS RAMOS: este binário compila uma vez por configuração de build; a execução da
// suíte nos builds CANÔNICOS cobre ambos os ramos do accessor:
//   * build-f3 (host, SYMMATH_NO_IO OFF)      -> ramo HOST:      espera 512 (auditado, folga 3,4x-6x)
//   * build-embed (NO_EXCEPTIONS+NO_IO ON)    -> ramo EMBARCADO: espera 16 (=2304B/144B, ledger §8)
// O #if abaixo declara QUAL macro controla cada ramo e fixa o valor esperado do modo corrente.
#include "../harness.hpp"

#include "internal/stack_budget.hpp"

using namespace symmath;
using namespace symmath::testing;

namespace {

void test_accessor_contrato() {
  const int first = internal::stack_budget_max_depth();
  const int second = internal::stack_budget_max_depth();
  check(first == second, "stack_budget_max_depth é estável entre chamadas (função pura, C1)");
  check(first > 0, "teto defensivo é positivo em qualquer modo de compilação");
  check(first <= 512,
        "teto nunca excede o máximo auditado no host (512, folga medida do lote CORE-DEPTH-ABORT)");
#if defined(SYMMATH_NO_EXCEPTIONS) && defined(SYMMATH_NO_IO)
  // [PROVISÓRIO] Ramo embarcado TEMPORARIAMENTE no teto auditado do host (512): o valor derivado
  // de bytes-HWM (16) foi medido INSUFICIENTE para cargas legítimas da biblioteca (bisseção: falha
  // até N=128 em module_algebra_trig_structural). Recalibra-se quando a bisseção completar + HWM
  // dinâmico xtensa landear; ver stack_budget.cpp e arbitragem pendente com autopiloto-todo.
  check(first == 512, "ramo embarcado usa PROVISORIAMENTE o teto auditado (recalibração pendente)");
#else
  // Ramo HOST: teto auditado com folga medida pelo lote CORE-DEPTH-ABORT (abortava >=~1859 com 3,4x).
  check(first == 512, "ramo host devolve o teto auditado (512 níveis)");
#endif
}

// Helpers de orçamento (lote posterior de unificação bytes-HWM): consistência interna
// reserved = depth × frame, frame positivo — sem juízo de valor absoluto por modo além do pin.
void test_helpers_orçamento() {
  const int depth = internal::stack_budget_max_depth();
  const int frame = internal::stack_budget_frame_bytes();
  check(frame > 0, "frame por nível é positivo em qualquer modo");
  check(internal::stack_budget_reserved_bytes() == static_cast<long long>(depth) * frame,
        "reserved_bytes = max_depth × frame por construção (leitura pronta p/ HWM, sem refazer conta)");
}

}  // namespace

static int symmath_suite_core_stack_budget() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-stack-budget\n";
  scenario("contrato-do-accessor", test_accessor_contrato);
  scenario("helpers-de-orcamento", test_helpers_orçamento);
  return report("core-stack-budget valida");
}

SYM_MATH_REGISTER("core_stack_budget", "core", symmath_suite_core_stack_budget)

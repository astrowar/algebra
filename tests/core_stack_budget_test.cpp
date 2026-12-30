// core_stack_budget — família "core".
// Espelho estrutural de docs/tests/core.md §tests/core_stack_budget_test.cpp: caracterização do
// canal ÚNICO de teto de profundidade (D4, src/internal/stack_budget.hpp; frames origens
// docs/size_ledger.md §8). Pina o CONTRATO do accessor; a AUSÊNCIA HONESTA antes de estourar
// vive no consumidor (lote CORE-DEPTH-ABORT, pineada em core_expression_test.cpp) — aqui o canal
// não pode divergir por construção.
#include "harness.hpp"
#include "symmath/engine/status.hpp"

#include "internal/stack_budget.hpp"   // canal ÚNICO do teto (D4): leitura direta, sem espelho manual

using namespace symmath;
using namespace symmath::testing;

namespace {

// Por quê: o teto é um canal ÚNICO (D4) — dois consumidores que espelham o número divergem em
// silêncio; quem consome lê daqui. Contrato: função pura C1 (estável entre chamadas), positiva
// em qualquer modo, nunca acima do máximo auditado no host (512). O valor esperado do modo
// corrente é fixado pelo #if abaixo — ambos os ramos cobertos na execução dos builds canônicos.
// [L-CORE-DEC] O teto é DERIVADO, não um literal: floor(HWM auditado / frame medido).
// Estes pins travam a derivação (HWM e frame são as únicas constantes); o valor 512 segue
// dos HWM auditados atuais (512 × frame de cada modo), e uma nova medição de HWM xtensa
// só pode entrar trocando a constante de HWM do header.
void test_contrato_do_accessor() {
  const int first = internal::stack_budget_max_depth();
  const int second = internal::stack_budget_max_depth();
  check(first == second, "stack_budget_max_depth é estável entre chamadas (função pura, C1)");
  check(first > 0, "teto defensivo é positivo em qualquer modo de compilação");
  check(first <= 512,
        "teto nunca excede o máximo auditado no host (512, folga medida do lote CORE-DEPTH-ABORT)");
  const long long hwm = internal::stack_budget_hwm_bytes();
  const int frame = internal::stack_budget_frame_bytes_value();
  // REVIEW(contract)[likely]: hwm == max_depth * frame is definitional (max_depth is hwm/frame
  // and hwm is an exact multiple), so it adds no independent evidence; only first == 512 pins.
  check(frame > 0 && hwm == static_cast<long long>(first) * frame,
        "derivação L-CORE-DEC: HWM auditado == max_depth × frame (valor apertado, sem folga oculta)");
  check(static_cast<long long>(first) * frame <= hwm &&
            static_cast<long long>(first + 1) * frame > hwm,
        "frame × depth <= HWM < frame × (depth+1): teto é o maior inteiro que respeita o HWM");
  check(internal::stack_budget_frame_bytes() == frame,
        "stack_budget_frame_bytes() runtime delega à constante constexpr do header (fonte única)");
#if defined(SYMMATH_NO_EXCEPTIONS) && defined(SYMMATH_NO_IO)
  // Ramo embarcado: 512 derivado de HWM 73728 / frame 144 (auditado). Medição dinâmica
  // xtensa/bisseção segue residual; o valor 512 NÃO é mais um provisório espelhado.
  check(first == 512, "ramo embarcado devolve 512 derivado do HWM auditado (73728/144)");
#else
  // Ramo HOST: teto auditado com folga medida pelo lote CORE-DEPTH-ABORT (abortava >=~1859 com 3,4x).
  check(first == 512, "ramo host devolve o teto auditado (512 níveis, 114688/224)");
#endif
}

// Helpers de orçamento (unificação bytes-HWM): consistência interna por construção — frame por
// nível positivo e reserved_bytes == depth × frame, leitura pronta p/ HWM sem refazer conta.
void test_helpers_de_orcamento() {
  const int depth = internal::stack_budget_max_depth();
  const int frame = internal::stack_budget_frame_bytes();
  check(frame > 0, "frame por nível é positivo em qualquer modo");
  check(internal::stack_budget_reserved_bytes() == static_cast<long long>(depth) * frame,
        "reserved_bytes = max_depth × frame por construção (leitura pronta p/ HWM, sem refazer conta)");
  check(internal::stack_budget_reserved_bytes() <= internal::stack_budget_hwm_bytes(),
        "reserved_bytes <= HWM auditado por construção (derivação L-CORE-DEC)");
}

}  // namespace

static int symmath_suite_core_stack_budget() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-stack-budget\n";
  scenario("contrato_do_accessor", test_contrato_do_accessor);
  scenario("helpers_de_orcamento", test_helpers_de_orcamento);
  return report("core-stack-budget valida");
}

SYM_MATH_REGISTER("core_stack_budget", "core", symmath_suite_core_stack_budget)
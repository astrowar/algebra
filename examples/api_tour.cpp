// Tour da superfície pública SymMath — documentação executável COMPLETA do que existe hoje.
// (Alvo único de exemplo "tour do estado atual": o antigo examples/demo.cpp — catálogo
//  dois-por-operação — foi fundido aqui; os casos math dele já viviam em tests/modules e
//  neste tour, e o índice do registro tipado de Operation vive em sec_estados_catalogo.)
//
// Este arquivo não afirma resultados: ele mostra a FORMA das chamadas, imprime ao vivo o que o
// motor devolve DE VERDADE, e declara ausências com um nome (FailureKind / IntegrationStatus /
// NumericStatus / SolveStatus) em vez de silêncio. Os códigos citados nas decisões (CAL-001,
// DEC-04=B, DEC-07=B, DEC-10=C, SLD-02/03, MAT-01..03, NUM-03, F2/DES-09) vivem em
// docs/TODO.md §DEC e docs/TODO.md.
//
// Convenção deste arquivo: cada seção imprime ao vivo; logo abaixo, o comentário "saída real:"
// cola o que o binário devolveu quando este tour foi gravado. Se uma linha divergir do
// comentário, o MOTOR mudou — rode, recole o comentário, nunca edite o código para "casar"
// com prosa. Ausência honesta (null, proven_empty, falta=not-supported) éFEATURE mostrada,
// não bug escondido.
//
// Leitura da saída:
//   pow(add(x,1),3)  — dump estruturado da árvore (add/mul/pow são nós tipados, sem colapso);
//   falta=none       — FailureKind::None; qualquer outro nome é AUSÊNCIA DECLARADA com motivo.
// Divisão física (medição de flash): as 41 seções vivem em examples/tour/tour_fam_<familia>.hpp,
// extraídas VERBATIM deste arquivo-monólito (commit 22081aa); aqui apenas as INCLUDEI na ordem
// canônica e listo as funções em tour_secoes(). Os tours por família (alvos tour_* no CMake)
// rodam UM cabeçalho cada para caber no orçamento do ESP32 — mesma superfície, binários menores.

#include "tour/tour_fam_core.hpp"
#include "tour/tour_fam_algebra.hpp"
#include "tour/tour_fam_calculus.hpp"
#include "tour/tour_fam_engine.hpp"
#include "tour/tour_fam_linalg.hpp"
#include "tour/tour_fam_numeric.hpp"
#include "tour/tour_fam_solver.hpp"

// A ordem do tour É a ordem deste vetor — uma linha por seção, fácil de auditar.
std::vector<void (*)()> tour_secoes() {
  return {sec_construcao, sec_forma_avancada, sec_inteiros_racionais, sec_complexos,
          sec_simbolos, sec_equivalencia, sec_racional_guardado, sec_guarded_pipeline,
          sec_estrutura, sec_polinomios, sec_polinomios_coef, sec_trigonometria,
          sec_simplificacao, sec_derivadas, sec_integrais_indefinidas,
          sec_integrais_definidas, sec_limites, sec_limites_vetorial, sec_series,
          sec_motor_regras, sec_motor_matching, sec_motor_combinatorio,
          sec_motor_niveis, sec_linalg_sistemas, sec_linalg_determinantes,
          sec_matmul_valores, sec_espectro_lp, sec_lp_simplex, sec_numeric_valores,
          sec_numeric_integral_sum, sec_numeric_sumas, sec_numeric_ode,
          sec_numeric_otimizacao, sec_solver_raizes_fechadas, sec_solver_solve_values,
          sec_solver_rootof_familias, sec_solver_familias, sec_solver_familias_diag,
          sec_solver_canal_numerico, sec_estados, sec_estados_catalogo};
}

int run_body() {
  // Saída via fwrite em stdout: um único processo escreve em ordem — o buffering do CRT preserva
  // a sequência de bytes; fflush no fim garante visibilidade mesmo com pipe (papél do antigo unitbuf).
  say(std::string("SymMath ") + symmath_version() + " — tour da superfície pública (saídas REAIS, coladas no código)");
  for (void (*secao)() : tour_secoes()) secao();
  out("\nNada acima foi afirmado pela prosa: cada linha foi IMPRESSA pelo motor. Ver docs/API.md.\n");
  std::fflush(stdout);
  return 0;
}

int main() {
#ifdef SYMMATH_NO_EXCEPTIONS
  // Modo embarcado: coordenada fora do alcance e dimensao incompativel sao trap, nao excecao.
  return run_body();
#else
  try {
    return run_body();
  } catch (const std::exception& error) {
    std::fprintf(stderr, "excecao nao esperada no exemplo: %s\n", error.what());
    return 1;
  }
#endif
}
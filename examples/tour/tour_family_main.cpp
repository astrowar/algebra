// Driver dos tours POR FAMÍLIA do tour da superfície pública SymMath.
//
// Por que existe: o monólito examples/api_tour.cpp exercita TODA a superfície (~340 símbolos) e,
// com o libstdc++ linkado ESTATICAMENTE (como no ESP32), seu binário stripped mede ~985 KB — acima
// do orçamento de 512 KB pedido pelo dono para deixar ROM ao software do usuário. Os tours por
// família rodam UM cabeçalho exampleS/tour/tour_fam_<família>.hpp cada: o gc-sections remove os
// módulos da biblioteca que aquela família não toca, então CADA binário cabe sob o orçamento
// (números medidos em docs/size_ledger.md §exemplos). O monólito continua existindo como doc
// host-side rotulado; juntos, monólito + 7 famílias cobrem a MESMA superfície (mesmas seções,
// extraídas verbatim — nenhuma operação documentada foi removida).
//
// Compilação: -DSYM_MATH_TOUR_FAMILY_<NOME> seleciona a família (ver CMakeLists.txt).
// Saída: mesmo mecanismo do monólito (stdout puro via fwrite — sem iostream/locale).

#include <string>
#include <vector>

#if defined(SYM_MATH_TOUR_FAMILY_CORE)
#include "tour_fam_core.hpp"
namespace {
std::vector<void (*)()> tour_secoes() {
  return {sec_construcao, sec_forma_avancada, sec_inteiros_racionais, sec_complexos,
          sec_simbolos, sec_equivalencia, sec_racional_guardado, sec_guarded_pipeline,
          sec_estrutura, sec_estados, sec_estados_catalogo};
}
const char* const kFamilia = "core";
}  // namespace
#elif defined(SYM_MATH_TOUR_FAMILY_ALGEBRA)
#include "tour_fam_algebra.hpp"
namespace {
std::vector<void (*)()> tour_secoes() {
  return {sec_polinomios, sec_polinomios_coef, sec_trigonometria, sec_simplificacao};
}
const char* const kFamilia = "algebra";
}  // namespace
#elif defined(SYM_MATH_TOUR_FAMILY_CALCULUS)
#include "tour_fam_calculus.hpp"
namespace {
std::vector<void (*)()> tour_secoes() {
  // Meta de flash por binário ≤512 KB: o bloco completo de calculus media 537.102 B stripped
  // (perfil contratual estático); dividido em calculus (derivadas+integrais, medido 482.830 B)
  // e analysis (limites+séries, medido 341.006 B) cada sub-tour cabe sob o orçamento.
  return {sec_derivadas, sec_integrais_indefinidas, sec_integrais_definidas};
}
const char* const kFamilia = "calculus";
}  // namespace
#elif defined(SYM_MATH_TOUR_FAMILY_ANALYSIS)
#include "tour_fam_calculus.hpp"
namespace {
std::vector<void (*)()> tour_secoes() {
  return {sec_limites, sec_limites_vetorial, sec_series};
}
const char* const kFamilia = "analysis";
}  // namespace
#elif defined(SYM_MATH_TOUR_FAMILY_ENGINE)
#include "tour_fam_engine.hpp"
namespace {
std::vector<void (*)()> tour_secoes() {
  return {sec_motor_regras, sec_motor_matching, sec_motor_combinatorio, sec_motor_niveis};
}
const char* const kFamilia = "engine";
}  // namespace
#elif defined(SYM_MATH_TOUR_FAMILY_LINALG)
#include "tour_fam_linalg.hpp"
namespace {
std::vector<void (*)()> tour_secoes() {
  return {sec_linalg_sistemas, sec_linalg_determinantes, sec_matmul_valores,
          sec_espectro_lp, sec_lp_simplex};
}
const char* const kFamilia = "linalg";
}  // namespace
#elif defined(SYM_MATH_TOUR_FAMILY_NUMERIC)
#include "tour_fam_numeric.hpp"
namespace {
std::vector<void (*)()> tour_secoes() {
  return {sec_numeric_valores, sec_numeric_integral_sum, sec_numeric_sumas,
          sec_numeric_ode, sec_numeric_otimizacao};
}
const char* const kFamilia = "numeric";
}  // namespace
#elif defined(SYM_MATH_TOUR_FAMILY_SOLVER)
#include "tour_fam_solver.hpp"
namespace {
std::vector<void (*)()> tour_secoes() {
  return {sec_solver_raizes_fechadas, sec_solver_solve_values, sec_solver_rootof_familias,
          sec_solver_familias, sec_solver_familias_diag, sec_solver_canal_numerico};
}
const char* const kFamilia = "solver";
}  // namespace
#else
#error "defina exatamente UMA família: -DSYM_MATH_TOUR_FAMILY_{CORE,ALGEBRA,CALCULUS,ANALYSIS,ENGINE,LINALG,NUMERIC,SOLVER}"
#endif

int main() {
  say(std::string("SymMath ") + symmath_version() + std::string(" — tour da família ") + kFamilia +
      " (sub-tour do monólito api_tour; mesma seção, verbatim)");
  for (void (*secao)() : tour_secoes()) secao();
  out("\nFamília concluída; superfície completa vive no monólito examples/api_tour.cpp.\n");
  std::fflush(stdout);
  return 0;
}
// solve_probe0.cpp — HIPÓTESE S1: Bhaskara paramétrica usa B=1 quando o termo x está AUSENTE
// (solve_detail.cpp: `(*coeffs)[1].is_null() ? number(1)`), onde B deveria ser 0.
// Rodar contra build-audit-diag/libsymmath.a (mesmas fontes do commit auditado).
#include "symmath/symmath.hpp"
#include <cstdio>
#include <string>

using namespace symmath;

static Expression X() { return symbol("x"); }
static Expression sq(const Expression& e) { return pow(e, static_cast<long long>(2)); }

static void show_case(const char* id, const Expression& eq, const std::vector<Expression>& unknowns) {
  std::printf("%s | input: %s = 0\n", id, format(eq).c_str());
  try {
    const SolutionSet s = solve({cond_equal(eq, number(0))}, unknowns);
    std::printf("  status=%s failure=%s conditions=%zu solutions=%zu\n",
                solve_status_name(s.status), failure_kind_name(s.failure),
                s.conditions.items().size(), s.solutions.size());
    for (const auto& bindings : s.solutions) {
      for (const auto& rep : bindings)
        std::printf("  ROOT: %s = %s\n", format(rep.from).c_str(), format(rep.to).c_str());
    }
  } catch (const std::exception& e) {
    std::printf("  THREW: %s\n", e.what());
  }
}

int main() {
  // Controle 1: quadrática numérica pura (caminho canon polynomial — deve dar ±2)
  show_case("CTRL-num", sq(X()) - number(4), {X()});   // x^2 - 4 = 0 → {-2, 2}
  // Hipótese: termo x AUSENTE com átomo extra (força caminho paramétrico)
  // x^2 + z - 4 = 0 → raízes corretas: ±sqrt(4-z). Bug previsto: (−1±sqrt(17−4z))/2.
  {
    Expression eq = pow(X(), 2) + symbol("z") - number(4);
    show_case("HYP-absent-b", eq, {X()});
  }
  // Controle 2: mesmo caso MAS com termo bx presente e coeficiente simbólico (golden coberto)
  {
    Expression eq = pow(X(), 2) + symbol("b") * X() + symbol("c");
    show_case("CTRL-param-with-b", eq, {X()});
  }
  // Hyp variante 2: z*x^2 + c = 0 (líder simbólico, termo x ausente) → raízes ±sqrt(-c/z).
  {
    Expression eq = symbol("z") * pow(X(), 2) + symbol("c");
    show_case("HYP-absent-b-leading-sym", eq, {X()});
  }
  // Hyp variante 3: com hypotheses real/nonzero — o CAMUS D=0 também usa b=1?
  // x^2 - 2xy + y^2 tipo não; simples: D=0 exigido por claim Equal(D,0)... ver relatório.
  // Aqui só repetimos HYP-absent-b sem assumptions (default) já feito.
  return 0;
}
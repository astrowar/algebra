// Prova de equivalência até constante dos re-pins da fusão row_* (missão EXEC dez/2026).
// Para cada par OLD (forma vigente antes da remoção) / NEW (forma que a via geral assume depois),
// escrito em DSL de usuário:
//   (a) verifica D(P_new − P_old) ≡ 0 estruturalmente (simplify → zero canônico);
//   (b) confirma BOTH primitivas como antiderivadas da MESMA função f via o oráculo do módulo
//       (calc_detail::confirms_antiderivative) — duas primitivas do mesmo f diferem por constante.
// Derivada zero (ou dupla confirmação) ⇒ re-pin legítimo sob a precedência da casa: mudança legítima
// de forma exige prova de equivalência, nunca silenciosa.
#include "expr_parser.hpp"

#include "calculus/calc_detail.hpp"

#include <symmath/algebra/simplify.hpp>
#include <symmath/calculus/differentiate.hpp>
#include <symmath/core/equivalence.hpp>
#include <symmath/core/format.hpp>

#include <cstdio>
#include <string>

using namespace symmath;

static int check_pair(const char* id, const std::string& dsl,
                      const std::string& old_dsl, const std::string& new_dsl) {
  const Expression x = symbol("x");
  const Expression f = testing::net::parse_expression(dsl);
  const Expression p_old = testing::net::parse_expression(old_dsl);
  const Expression p_new = testing::net::parse_expression(new_dsl);
  const Expression derivada = simplify(differentiate(p_new - p_old, x));
  const auto q = derivada.try_rational();
  const bool zero_estrutural = q.has_value() && q->is_zero();
  const bool zero_por_equivalencia = equivalent(derivada, number(0));
  const bool conf_old = calc_detail::confirms_antiderivative(f, p_old, x);
  const bool conf_new = calc_detail::confirms_antiderivative(f, p_new, x);
  const int ok = zero_estrutural || zero_por_equivalencia || (conf_old && conf_new);
  std::printf("%-14s %-16s %s  [D(diff)=0:%d/%d conf_old=%d conf_new=%d]\n", id, dsl.c_str(),
              ok ? "EQUIVALENTES-ATE-CONSTANTE" : "FALHOU",
              zero_estrutural, zero_por_equivalencia, conf_old, conf_new);
  if (!ok) std::printf("    D(P_new-P_old) = %s\n", format(derivada).c_str());
  return ok;
}

int main() {
  int falhas = 0;
  // PASSO 1 — família atan 5-em-1: formas OLD/NEW das saídas medidas (out_base vs out_atanfuse)
  falhas += !check_pair("repin-rat017", "1/(x^2+x+1)",
      "2*pow(3,-1/2)*arctan((1+2*x)*pow(3,-1/2))",
      "2*pow(3,-1/2)*arctan(2*pow(3,-1/2)*(x+1/2))");
  falhas += !check_pair("repin-rat019", "1/(2*x^2-x+3)",
      "2*pow(23,-1/2)*arctan((4*x-1)*pow(23,-1/2))",
      "2*pow(23,-1/2)*arctan(4*pow(23,-1/2)*(x-1/4))");
  falhas += !check_pair("repin-rat020", "1/(3*x^2+6*x+10)",
      "2*pow(84,-1/2)*arctan((6*x+6)*pow(84,-1/2))",
      "2*pow(84,-1/2)*arctan(6*pow(84,-1/2)*(x+1))");
  falhas += !check_pair("repin-rat018", "1/(x^2+2*x+5)",
      "1/2*arctan((2*x+2)/4)",
      "1/2*arctan((x+1)/2)");
  falhas += !check_pair("repin-inv026", "1/(x^2-6*x+13)",
      "1/2*arctan((2*x-6)/4)",
      "1/2*arctan((x-3)/2)");
  // PASSO 2 — trinceta: formas OLD/NEW das saídas medidas (out_base vs out_trifuse)
  falhas += !check_pair("repin-rat004", "1/(2*x+1)",
      "1/2*log(2*x+1)",
      "1/2*log(x+1/2)");
  falhas += !check_pair("repin-rat005", "1/(3*x-2)",
      "1/3*log(3*x-2)",
      "1/3*log(x-2/3)");
  falhas += !check_pair("repin-rat045", "2*x/(x^2-9)",
      "log(x^2-9)",
      "log(x-3)+log(x+3)");
  falhas += !check_pair("repin-log004", "log(3*x+2)",
      "x*log(3*x+2)-x+2/3*log(3*x+2)",
      "x*log(3*x+2)-x+2/3*log(x+2/3)");
  falhas += !check_pair("repin-rat038", "x^2/(x^3+1)",
      "1/3*log(x^3+1)",
      "1/3*log(x+1)+1/3*log(x^2-x+1)");
  std::printf("\n%s (%d falha(s))\n",
              falhas == 0 ? "TODOS OS PARES EQUIVALENTES-ATE-CONSTANTE" : "HA VERO", falhas);
  return falhas == 0 ? 0 : 1;
}
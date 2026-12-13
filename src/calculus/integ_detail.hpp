// integ_detail.hpp — mecânica das técnicas de integração L7/L8/L9 (unidade privada interna).
//
// NÃO é API pública: vive sob src/calculus/ e pertence à linha calculus-integral-series do
// manifesto. Concentra o PLANEJAMENTO algébrico que integrate.cpp consome; toda primitiva
// publicada continua passando pelo oráculo oficial (calc_detail::confirms_antiderivative):
// estas funções PROPÕEM estrutura, nunca fecham resultado sozinhas.
//   * L9 (G&R 2.101): divisão imprópria — separa a parte inteira E(x) do resto próprio;
//   * L8 (G&R 2.102/2.103): frações parciais sobre Q — fatoração por raízes racionais
//     (teorema das raízes racionais + Ruffini, técnica espelhada do solver SEM editar
//     solver/solve_detail.cpp, cujas primitivas são reutilizadas read-only) e método do
//     "cover-up" para os coeficientes; quadrática irreduzível fecha por 2.103-5 (rama atan);
//   * L7 (G&R 2.322–2.323, 2.72x): классificação LIATE determinística dos fatores de um
//     produto para a escolha única de u na integração por partes;
//   * F4 (docs/module_interaction_findings.md): condições de polo publicáveis pelas hipóteses
//     EXISTENTES (nonzero(x − raiz)) — canal observável hoje, sem header público novo.
// Ausência honesta em tudo que não dobra exatamente: nullopt, jamais palpite.
#pragma once

#include <optional>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/rational_value.hpp"

namespace symmath {
namespace calc_integ {

using IntegrationTrail = std::vector<Expression>;   // integrandos já vistos no caminho da recurse

// true quando `e` já consta do trilha (deteccção de ciclo da integração por partes).
bool on_trail(const IntegrationTrail& trail, const Expression& e);

// --- L9: divisão imprópria ---------------------------------------------------------------
// grau(num) >= grau(den) >= 1 (ambos univariados em `var`): devolve {E(x), resto} com
// num = E*den + resto (resto pode ser zero => divisão exata). nullopt fora dessa forma.
struct ImproperSplit {
  Expression quotient;      // parte inteira E(x) (polinômio renderizado)
  Expression remainder;     // phi(x) — pode ser o número zero
};
std::optional<ImproperSplit> split_improper(const Expression& numerator,
                                            const Expression& denominator,
                                            const Expression& var);

// --- L8: frações parciais sobre Q ----------------------------------------------------------
// Plano de um quociente PRÓPRIO phi/den: termos elementares A/(x−a)^j prontos para recursão
// e, quando resta UMA quadrática irreduzível sobre Q, os dados de (Mx+N)/(Ax²+Bx+C).
struct ProperPlan {
  std::vector<Expression> terms;      // frações elementares (cada uma casa numa linha da tabela)
  bool quadratic = false;             // há termo quadrático pendente
  std::vector<Rational> quad;         // quadrática em grau CRESCENTE [C, B, A] (size == 3)
  Rational m_coeff;                   // M de Mx+N
  Rational n_coeff;                   // N de Mx+N
};
std::optional<ProperPlan> plan_proper_rational(const Expression& numerator,
                                               const Expression& denominator,
                                               const Expression& var);

// Primitiva de (Mx+N)/(Ax²+Bx+C) pela fórmula G&R 2.103-5 (rama arctan, exige AC > B²/4 com
// sqrt racional EXATO). A parte logarítmica emerge naturalmente (M/2A)·log(Q). nullopt fora
// da dobra exata — ausência honesta, nunca aproximação.
std::optional<Expression> quadratic_antiderivative(const ProperPlan& plan, const Expression& var);

// --- L7: classificação LIATE ---------------------------------------------------------------
// Posto determinístico da categoria do fator (menor = escolhido como u):
// 0 Log, 1 InvoTrig, 2 Algebraic, 3 Trig, 4 Exponential. Args devem ser afins em `var`.
// nullopt quando o fator não é classificável (mantém a ausência honesta das linhas atuais).
enum PartsRank { Log = 0, InverseTrig = 1, Algebraic = 2, Trig = 3, Exponential = 4 };
std::optional<int> liate_rank(const Expression& factor, const Expression& var);

// --- F4: condições de polo -------------------------------------------------------------------
// Raízes RACIONAIS dos denominadores (nós Powexpo-negative) do integrando, publicadas como
// hipóteses nonzero(x − raiz) — o canal existente de Assumptions (needs_conditions() observa).
// Canal informacional (finding F4): propagação downstream plena segue GAP documentado.
std::optional<Assumptions> pole_conditions(const Expression& integrand, const Expression& var);

}  // namespace calc_integ
}  // namespace symmath
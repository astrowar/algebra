// Desigualdades — regras de transformação com PRÉ-CONDIÇÕES verificáveis (§3/§4/§5/§11 da
// spec do dono). Lei da casa registrada na spec: cada transformação produz a forma EQUIVALENTE
// E as condições SUFICIENTES que garantem sua validade (via Assumptions) — nunca só rewrite AST.
// Inversão de sentido é PROIBIDA sem condição de sinal estabelecida (SignAnalysis + hipóteses).
#pragma once
#include "symmath/core/api.hpp"
#include "symmath/core/failure_detail.hpp"

#include "symmath/core/assumptions.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/inequalities/inequality.hpp"

namespace symmath {

/// Resultado de UMA regra (§11): conclusão equivalente + condições suficientes + o nome
/// canônico da regra aplicada (prova estrutural: sem prova nada publicado).
/// Em falha (failure != None), apenas failure+reason são significativos; `result` ecoa a
/// entrada RECEBIDA para recuperação sem recomposição (mesma precedência de FrontierReport).
struct RuleOutcome {
  InequalitySystem result;              // sistema equivalente produzido
  Assumptions conditions;               // condições SUFICIENTES de validade (vazio = incondicional)
  const char* rule = nullptr;           // literal canônico da regra (§11) — diagnostico
  /* [DESIG-REPL/feedback do dono] BASE do sinal que legitimou uma inversão/preservação de
   * sentido — literal canônico legível de APRESENTAÇÃO (não é recusa): quem monta a borda
   * publica a condição COMO PARTE DA JUSTIFICATIVA da prova ('regra:...(...)'), nunca como
   * obrigação pendente ao usuário. Valores: "divisor_positivo", "divisor_negativo_inverteu",
   * "sinal_estabelecido" (demonstrado internamente), "sinal_via_hipotese" (veio de hipótese
   * declarada). nullptr quando a regra não depende de decisão de sinal. */
  const char* sign_basis = nullptr;
  FailureKind failure = FailureKind::None;
  FailureDetail reason = FailureDetail::None;         // causa NOMEADA em falha (matriz normativa)
  /**
   * @details Indica se o resultado de uma regra não é uma falha.
   * @return true quando `failure` não é falha.
   */
  SYMMATH_API bool ok() const { return !is_failure(failure); }
};

/**
 * @details Combina duas constraints encadeadas pelo termo do meio em uma única constraint.
 * @param first Primeira constraint (a R1 b).
 * @param second Segunda constraint (b R2 c).
 * @return Outcome com a constraint a R' c, ou recusa nomeada.
 * @note Exige coincidência estrutural do termo do meio; estrito em qualquer elo torna o resultado estrito; orientações opostas recusam.
 */
SYMMATH_API RuleOutcome transitive_chain(const InequalityConstraint& first,
                                         const InequalityConstraint& second);

/**
 * @details Soma o mesmo valor aos dois lados de uma constraint.
 * @param constraint Constraint a transformar.
 * @param value Valor somado aos dois lados.
 * @return Outcome com a constraint transformada, ou recusa nomeada.
 * @note Não exige verificação de sinal; value nulo recusa.
 */
SYMMATH_API RuleOutcome add_both_sides(const InequalityConstraint& constraint,
                                       const Expression& value);

/**
 * @details Multiplica os dois lados de uma constraint por um fator.
 * @param constraint Constraint a transformar.
 * @param multiplier Fator aplicado aos dois lados.
 * @param hypotheses Hipóteses de sinal do multiplicador.
 * @return Outcome com a constraint transformada e a condição de sinal estabelecida, ou recusa nomeada.
 * @note Sinal positivo preserva e negativo inverte; multiplicador zero recusa "zero_multiplier_collapse" e sinal indeterminado recusa "multiplier_sign_unknown" — nunca inverte sem sinal estabelecido.
 */
SYMMATH_API RuleOutcome multiply_both_sides(const InequalityConstraint& constraint,
                                            const Expression& multiplier,
                                            const Assumptions& hypotheses = {});

/**
 * @details Divide os dois lados de uma constraint por um divisor.
 * @param constraint Constraint a transformar.
 * @param divisor Divisor aplicado aos dois lados.
 * @param hypotheses Hipóteses de sinal do divisor.
 * @return Outcome com a constraint transformada e a condição de sinal estabelecida, ou recusa nomeada.
 * @note Divisor zero recusa "zero_divisor" e sinal indeterminado recusa; o quociente é representado como pow(divisor, -1).
 */
SYMMATH_API RuleOutcome divide_both_sides(const InequalityConstraint& constraint,
                                          const Expression& divisor,
                                          const Assumptions& hypotheses = {});

/**
 * @details Soma os lados correspondentes de duas constraints.
 * @param first Primeira constraint.
 * @param second Segunda constraint.
 * @return Outcome com a constraint somada, ou recusa nomeada.
 * @note Exige orientações compatíveis (ambas para cima ou ambas para baixo); estrito em qualquer posição torna o resultado estrito.
 */
SYMMATH_API RuleOutcome combine_additive(const InequalityConstraint& first,
                                         const InequalityConstraint& second);
/**
 * @details Multiplica os lados correspondentes de duas constraints.
 * @param first Primeira constraint.
 * @param second Segunda constraint.
 * @param hypotheses Hipóteses de sinal dos extremos menores.
 * @return Outcome com a constraint multiplicada e as condições publicadas, ou recusa nomeada.
 * @note Exige orientações compatíveis e NonNegative estabelecido nos dois extremos menores; sem isso recusa "sign_premise_missing".
 */
SYMMATH_API RuleOutcome combine_multiplicative(const InequalityConstraint& first,
                                               const InequalityConstraint& second,
                                               const Assumptions& hypotheses = {});

// --- Normalização/isolamento (§12 transformations/normalize + isolate_variable) ------------

/**
 * @details Isola a variável numa desigualdade afim.
 * @param constraint Constraint afim na variável.
 * @param var Variável a isolar.
 * @param hypotheses Hipóteses de sinal do coeficiente líder.
 * @return Outcome com a variável isolada, ou recusa nomeada.
 * @note Coeficiente negativo inverte o sentido; sinal do líder não estabelecido recusa "multiplier_sign_unknown" e forma não afim recusa "non_affine_in_variable".
 */
SYMMATH_API RuleOutcome normalize_linear(const InequalityConstraint& constraint,
                                         const Expression& var,
                                         const Assumptions& hypotheses = {});

// --- Potenciação/radiciação (§6) e recíproco -----------------------------------------------

/**
 * @details Eleva os dois lados de uma constraint a um expoente ímpar.
 * @param constraint Constraint a transformar.
 * @param exponent Expoente ímpar.
 * @return Outcome com a constraint transformada, preservando a relação.
 * @note Incondicional em ℝ: potência de expoente ímpar é estritamente crescente; expoente não ímpar recusa.
 */
SYMMATH_API RuleOutcome power_odd_exponent(const InequalityConstraint& constraint,
                                           long long exponent);

/**
 * @details Eleva os dois lados de uma constraint a um expoente par positivo.
 * @param constraint Constraint a transformar.
 * @param exponent Expoente par positivo.
 * @param hypotheses Hipóteses de sinal dos lados.
 * @return Outcome com a constraint transformada, ou recusa nomeada.
 * @note Exige NonNegative estabelecido nos dois extremos; NotEqual fica fora. Sem NonNegative recusa "power_even_requires_nonnegative".
 */
SYMMATH_API RuleOutcome power_even_exponent(const InequalityConstraint& constraint,
                                            long long exponent,
                                            const Assumptions& hypotheses = {});

/**
 * @details Substitui os dois lados de uma constraint por seus recíprocos.
 * @param constraint Constraint a transformar.
 * @param hypotheses Hipóteses de sinal dos dois lados.
 * @return Outcome com a constraint transformada, ou recusa nomeada.
 * @note Para relações diferentes de igualdade, exige Positive nos dois lados e inverte o sentido; igualdade exige apenas ambos não nulos.
 */
SYMMATH_API RuleOutcome reciprocal_transform(const InequalityConstraint& constraint,
                                             const Assumptions& hypotheses = {});

// --- Monotonicidade (§7 catálogo mínimo sonoro) ----------------------------------------------

/**
 * @details Aplica a função exponencial aos dois lados de uma constraint.
 * @param constraint Constraint a transformar.
 * @return Outcome com a constraint transformada, preservando a relação.
 * @note Incondicional em ℝ: exp é estritamente crescente.
 */
SYMMATH_API RuleOutcome exp_monotone(const InequalityConstraint& constraint);

// --- Valor absoluto (§8 AbsoluteValueExpansion) -------------------------------------------------

/**
 * @details Expande uma desigualdade com valor absoluto no lado esquerdo em casos estruturais.
 * @param constraint Constraint com |arg| no lado esquerdo.
 * @param hypotheses Hipóteses de sinal do raio.
 * @return Outcome com sistema equivalente (conjunção ou disjunção de casos), ou recusa nomeada.
 * @note Para <, <=, >, >= vale para qualquer raio real; = e != exigem NonNegative do raio, senão recusam "sign_premise_missing". Padrão fora de Fn(Abs,...) recusa "abs_pattern_expected".
 */
SYMMATH_API RuleOutcome absolute_value_expansion(const InequalityConstraint& constraint,
                                                 const Assumptions& hypotheses = {});

}  // namespace symmath
// Desigualdades — regras de transformação com PRÉ-CONDIÇÕES verificáveis (§3/§4/§5/§11 da
// spec do dono). Lei da casa registrada na spec: cada transformação produz a forma EQUIVALENTE
// E as condições SUFICIENTES que garantem sua validade (via Assumptions) — nunca só rewrite AST.
// Inversão de sentido é PROIBIDA sem condição de sinal estabelecida (SignAnalysis + hipóteses).
#pragma once
#include "symmath/core/api.hpp"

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
  const char* reason = nullptr;         // causa NOMEADA em falha (matriz normativa)
  SYMMATH_API bool ok() const { return !is_failure(failure); }
};

/// §2 — TRANSITIVIDADE: combina duas constraints cujo termo do MEIO coincide
/// (a R1 b e b R2 c ⇒ a R' c; estrito em qualquer posição ⇒ estrito, ≤/< mistos ⇒ <).
/// Incondicional em ℝ (totalidade — spec §2; complexos ficam FORA: rota Complex não herda).
SYMMATH_API RuleOutcome transitive_chain(const InequalityConstraint& first,
                                         const InequalityConstraint& second);

/// §3 — ADITIVA: soma `value` aos dois lados; NÃO exige verificação de sinal (proveda:
/// a<b ⇔ a+c<b+c em ℝ para todo c — subtração é o mesmo regra com c negativo).
SYMMATH_API RuleOutcome add_both_sides(const InequalityConstraint& constraint,
                                       const Expression& value);

/// §4 — MULTIPLICATIVA: multiplica os dois lados por `multiplier`. O sentido é decidido pelo
/// SINAL do multiplicador via sign_of(+hipóteses): Positive preserva, Negative INVERTE
/// (relation_reverse), Zero ⇒ recusa nomeada "zero_multiplier_collapse" (estrita colapsa;
/// divisão inválida). Sinal Unknown sem hipótese ⇒ recusa "multiplier_sign_unknown" —
/// NUNCA inversão sem condição de sinal estabelecida (lei da spec §4). Em sucesso, a condição
/// de sinal estabelecida é PUBLICADA em `conditions` (nonzero/positive/negative conforme).
SYMMATH_API RuleOutcome multiply_both_sides(const InequalityConstraint& constraint,
                                            const Expression& multiplier,
                                            const Assumptions& hypotheses = {});

/// §4 — DIVISÃO: mesma tabela multiplicativa com divisor ≠ 0 obrigatório (zero ⇒ recusa
/// nomeada "zero_divisor"); quociente é representado como pow(divisor, -1) nos lados.
SYMMATH_API RuleOutcome divide_both_sides(const InequalityConstraint& constraint,
                                          const Expression& divisor,
                                          const Assumptions& hypotheses = {});

/// §5 — OPERAÇÕES ENTRE DUAS desigualdades: soma de duas constraints compartilhando operador
/// (a<b e c<d ⇒ a+c < b+d). Multiplicação entre duas constraints só com sinais ESTABELECIDOS
/// dos quatro lados (0<=a<b e 0<=c<d ⇒ ac<bd); sinais desconhecidos ⇒ recusa nomeada
/// "sign_premise_missing" (não existe regra geral — spec §5).
SYMMATH_API RuleOutcome combine_additive(const InequalityConstraint& first,
                                         const InequalityConstraint& second);
SYMMATH_API RuleOutcome combine_multiplicative(const InequalityConstraint& first,
                                               const InequalityConstraint& second,
                                               const Assumptions& hypotheses = {});

// --- Normalização/isolamento (§12 transformations/normalize + isolate_variable) ------------

/// Isola a variável numa desigualdade afim: A·v + B R C ⇝ v R'((−B)/A), com R' o sentido
/// INVERTIDO quando o sinal do líder A é NEGATIVO estabelecido.
/// LEITOR AFIM: dono único internal::linear_form (REUSE — consolidado com o solver).
/// DECISÃO DE SENTIDO (§4/§13): líder RACIONAL decide pela ordem canônica em Q; líder simbólico
/// exige hipóteses (positive/negative via SignAnalysis) — sem sinal estabelecido => recusa
/// nomeada "multiplier_sign_unknown" (jamais inversão silenciosa). Condição publicada: o próprio
/// sinal estabelecido (greater/less vs 0, ou positive). Fora do domínio afim (variável dentro de
/// Fn, produto não-linear, expoente ≠ 1) => "non_affine_in_variable".
SYMMATH_API RuleOutcome normalize_linear(const InequalityConstraint& constraint,
                                         const Expression& var,
                                         const Assumptions& hypotheses = {});

// --- Potenciação/radiciação (§6) e recíproco -----------------------------------------------

/// Expoente ÍMPAR: x↦xⁿ é estritamente crescente em ℝ (biJetiva) => preserva TODA relação,
/// inclusive = e ≠ (injetoval). Incondicional em ℝ (spec §6: "expoente ímpar positivo:
/// estritamente crescente ⇒ preserva (-3<2 ⇒ -27<8)").
SYMMATH_API RuleOutcome power_odd_exponent(const InequalityConstraint& constraint,
                                           long long exponent);

/// Expoente PAR: NÃO globalmente monótono (-5<2 mas 25>4); só sob 0 ≤ a < b (spec §6).
/// Exige NonNegative estabelecido nos dois extremos menores via SignAnalysis+hipóteses;
/// sem isso => recusa "power_even_requires_nonnegative". NotEqual fica FORA (a≠b não implica
/// aⁿ≠bⁿ: falta informação de módulo — ausência ≠ palpite).
SYMMATH_API RuleOutcome power_even_exponent(const InequalityConstraint& constraint,
                                            long long exponent,
                                            const Assumptions& hypotheses = {});

/// Recíproco (§6/§11 ReciprocalTransformation): 0<a<b ⇒ 1/a > 1/b — decrescente EM cada
/// componente do domínio; exige Positive estabelecido nos DOIS lados (senão recusa
/// "reciprocal_sign_premise_missing"). Igualdade atravessa sem inversão.
SYMMATH_API RuleOutcome reciprocal_transform(const InequalityConstraint& constraint,
                                             const Assumptions& hypotheses = {});

// --- Monotonicidade (§7 catálogo mínimo sonoro) ----------------------------------------------

/// eˣ é estritamente crescente (e injetora) em TODO ℝ: preserva toda relação, incondicional.
/// Demais entradas do catálogo (x³ via power_odd; √x/[0,∞) e ln x/(0,∞) exigem condição de
/// domínio não-strita — gap do vocabulário Assumptions registrado em docs/desigualdades.md).
SYMMATH_API RuleOutcome exp_monotone(const InequalityConstraint& constraint);

// --- Valor absoluto (§8 AbsoluteValueExpansion) -------------------------------------------------

/// Expansões-chave com r qualquer REAL (análise de casos estrutural registrada no código):
///   |x| <  r ⇔ −r < x ∧ x < r          |x| <= r ⇔ −r <= x ∧ x <= r
///   |x| >  r ⇔ x < −r ∨ x > r          |x| >= r ⇔ x <= −r ∨ x >= r
/// As quatro equivalem SEM condição sobre r (caso r<=0 colapsa os dois lados — medido).
/// |x| = r e |x| != r EXIGEM r >= 0 estabelecido (r<0 quebra a equivalência: medido
/// |x|=−2 falso vs x=−2∨x=2 verdadeiro) => sem NonNegative(radius) recusa
/// "sign_premise_missing". Padrão fora de Fn(Abs,...) relacional binário => recusa
/// "abs_pattern_expected".
SYMMATH_API RuleOutcome absolute_value_expansion(const InequalityConstraint& constraint,
                                                 const Assumptions& hypotheses = {});

}  // namespace symmath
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

}  // namespace symmath
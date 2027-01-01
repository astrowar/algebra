// integrate_internal.hpp — ponte entre as TUs de integracao (integrate.cpp,
// integrate_pv.cpp, integrate_faces.cpp). Apenas declaracoes de funcoes que
// cruzam fronteiras de TU; as definicoes vivem em symmath:: (nao anonimo),
// para que o link resolva sem duplicar logica. Sem efeito no binario.
#pragma once

#include "symmath/calculus/integrate.hpp"
#include "internal/poly_canon.hpp"  // CanonBudget

namespace symmath {

// Ausencia calculada (Unevaluated) com falha estruturada e causa tipada.
// Definida em integrate.cpp (fora do namespace anonimo).
IntegrationResult missing(FailureKind kind,
                          IntegrationRefusal cause = IntegrationRefusal::None);

// Gate de polos transcendentais / fatia PV de ordem impar (definida em
// integrate_pv.cpp). Unico consumidor externo: a face definida de integrate.cpp.
std::optional<IntegrationResult> transcendental_pole_gate(const Expression& expression,
                                                          const Expression& var,
                                                          const Rational& lower,
                                                          const Rational& upper,
                                                          bool principal_value_opt_in);


// Tipos de corrida compartilhados (definidos aqui para que as TUs de faces
// definidas/iteradas usem a mesma estrutura sem duplicar a definicao).
struct PrimitiveAttemptDiag {
  bool depth_budget_exhausted = false;
};
struct IntegRun {
  IntegrateOptions opts;
  Assumptions assumptions;
  mutable PrimitiveAttemptDiag diag;
};

// Canal tipado da tentativa de primitiva (definido em integrate.cpp).
struct VerifiedPrimitiveOutcome {
  std::optional<Expression> value;              // presente somente com failure == None
  FailureKind failure = FailureKind::NotSupported;
};

// Gate de primitiva verificada (definido em integrate.cpp).
// Fecha o resultado Closed com a política de constante livre (definido em integrate.cpp).
IntegrationResult resolved(Expression primitive, const IntegRun& options = {});
// Outcome tipado da tentativa de primitiva: valor confirmado pelo oráculo ou FailureKind da recusa.
VerifiedPrimitiveOutcome verified_primitive_outcome(const Expression& e, const Expression& x,
                                                    const IntegRun& options = {});
// Primitiva verificada como nullopt mudo (wrapper de verified_primitive_outcome).
std::optional<Expression> verified_primitive(const Expression& e, const Expression& x,
                                             const IntegRun& options = {});
// Noma a recusa de primitiva para o caso conhecido (recíproco quadrático com parâmetro livre).
IntegrationRefusal classify_primitive_failure(const Expression& e, const Expression& var,
                                              const Assumptions& assumptions);

// Colisao de polo com borda (definido em integrate_definite.cpp).
struct PoleCollisionCheck {
  bool hit = false;
  CanonBudget budget;   // orçamento restante após a checagem (CanonBudget é move-only: nunca copiado)
};
PoleCollisionCheck pole_collides_with_bound(const Expression& expression, CanonBudget budget);


// Helpers promovidos do bloco anônimo de integrate.cpp (usados pelas faces
// definidas/iteradas em integrate_definite.cpp).
struct AbsWrappedLogResult {
  Expression value;
  bool changed = false;
};
// Gate estrutural de continuidade em toda R (FTC paramétrica).
bool integrand_continuous_em_todo_R(const Expression& expr);
// Simplifica as conditions de um resultado antes de publicá-lo (ponto único de publicação).
IntegrationResult publish_conditions(IntegrationResult result);
struct ReciprocalShape {
  std::vector<Expression> numerators;
  Expression denominator;
};
// Separa um produto em numeradores e um único denominador recíproco.
std::optional<ReciprocalShape> split_reciprocal(const Expression& e, const Assumptions* hypotheses = nullptr);
// Prova que um denominador Add nunca se anula em R sob as hipóteses.
bool denominator_positive_add_under(const Expression& den, const Expression& var,
                                    const Assumptions& assumptions);
// Devolve o denominador quando a forma é recíproca simples.
std::optional<Expression> reciprocal_denominator_of(const Expression& e, const Assumptions& assumptions);
// Reescreve logs de constantes racionais negativas como log(|constante|).
AbsWrappedLogResult abs_wrapped_log_args(const Expression& node);
// Denominador de um fator Pow(b, -k) com hipótese nonzero declarada.
std::optional<Expression> generic_reciprocal_denominator(const Expression& factor,
                                                         const Rational& power,
                                                         const Assumptions* hypotheses);
// Termo não-negativo para todo valor real (quadrado par, coeficiente >= 0, etc.).
bool term_is_nonnegative(const Expression& node, const Assumptions& assumptions);

}  // namespace symmath

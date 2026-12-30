// symmath_localize — conversao enum -> texto (UI/idioma).
//
// O nucleo da lib NAO carrega strings de exibicao: aqui vivem os
// helpers *_name (texto em ASCII estavel, historico). Trocar de idioma =
// trocar ESTE modulo (ou o equivalente da UI), sem tocar na lib. As
// declaracoes mantem o namespace symmath para compatibilidade de chamadas.
#pragma once
// Headers especificos dos tipos das declaracoes abaixo (sem o guarda-chuva:
// cada tipo vive em um unico header; ~30 em vez de 99).
#include "symmath/algebra/groebner.hpp"
#include "symmath/algebra/parity.hpp"
#include "symmath/algebra/simplify.hpp"
#include "symmath/calculus/continuity.hpp"
#include "symmath/calculus/differentiate.hpp"
#include "symmath/calculus/finite_sum.hpp"
#include "symmath/calculus/integrate.hpp"
#include "symmath/calculus/limit.hpp"
#include "symmath/calculus/rational_shape.hpp"
#include "symmath/calculus/sum_product.hpp"
#include "symmath/calculus/vector_ops.hpp"
#include "symmath/core/assumptions.hpp"
#include "symmath/core/attributes.hpp"
#include "symmath/core/equivalence.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/expression_enums.hpp"
#include "symmath/core/failure_detail.hpp"
#include "symmath/core/index.hpp"
#include "symmath/core/interval.hpp"
#include "symmath/core/numeric_core.hpp"
#include "symmath/core/numeric_facade.hpp"
#include "symmath/core/proof_origin.hpp"
#include "symmath/core/rational_value.hpp"
#include "symmath/core/serialization.hpp"
#include "symmath/engine/definitions.hpp"
#include "symmath/engine/patterns.hpp"
#include "symmath/engine/rules.hpp"
#include "symmath/inequalities/analysis.hpp"
#include "symmath/linalg/eigen.hpp"
#include "symmath/linalg/linear_programming.hpp"
#include "symmath/linalg/solve.hpp"
#include "symmath/numeric/ode.hpp"
#include "symmath/numeric/ode_advanced.hpp"
#include "symmath/numeric/optimize.hpp"
#include "symmath/numeric/result.hpp"
#include "symmath/numeric/sum.hpp"
#include "symmath/numeric/value.hpp"
#include "symmath/solver/algebraic.hpp"
#include "symmath/solver/ode_exact.hpp"
#include "symmath/solver/ode_families.hpp"
#include "symmath/solver/recurrence.hpp"
#include "symmath/solver/root_isolation.hpp"
#include "symmath/solver/solve.hpp"

namespace symmath {

/**
 * @details Devolve o literal ASCII canônico de uma ordenação entre algébricos.
 * @param order ordenação a nomear
 * @return literal ASCII da ordenação; "?" para valor fora da tabela.
 */
SYMMATH_API const char* algebraic_order_name(AlgebraicOrder order);

/**
 * @details Devolve o literal ASCII canônico de uma causa de recusa ao reconhecer um número algébrico.
 * @param refusal causa de recusa a nomear
 * @return literal ASCII da causa; "?" para valor fora da tabela.
 */
SYMMATH_API const char* algebraic_refusal_name(AlgebraicRefusal refusal);

/**
 * @details Devolve o literal diagnóstico estável do domínio da antiderivada indicado.
 * @param domain domínio a nomear
 * @return Literal "complex" ou "real"; valor fora do enum cai em "?".
 */
SYMMATH_API const char* antiderivative_domain_name(AntiderivativeDomain domain);

/**
 * @details Retorna o nome canônico de um Attribute.
 * @param attribute Atributo consultado.
 * @return Nome do atributo; "?" para valor fora do enum.
 */
SYMMATH_API const char* attribute_name(Attribute attribute);

/**
 * @details Devolve o nome diagnóstico do tipo de cota de erro.
 * @return Nome ASCII do tipo de cota, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* bound_kind_name(BoundKind kind);

/**
 * @details Devolve o literal ASCII canônico de uma política de forma fechada para raízes.
 * @param policy política a nomear
 * @return literal ASCII da política; "?" para valor fora da tabela.
 */
SYMMATH_API const char* closed_form_policy_name(ClosedFormPolicy policy);

/**
 * @details Nome diagnóstico estável (borda; nunca semântica): "unknown" / "outside_derivation_rules" / "sign_hypothesis_undeclared".
 * @return Literal diagnóstico estável correspondente.
 */
SYMMATH_API const char* component_block_cause_name(ComponentBlockCause cause);

/**
 * @details Retorna o nome diagnóstico de uma ConditionPolicy.
 * @param policy Política consultada.
 * @return Literal ASCII da política; "?" para valor fora do enum.
 */
SYMMATH_API const char* condition_policy_name(ConditionPolicy policy);

/**
 * @details Devolve o nome textual de uma consistência.
 * @return Literal ASCII da consistência, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* consistency_name(Consistency consistency);

/**
 * @details Devolve o literal diagnóstico estável da política de constante livre indicada.
 * @param policy política a nomear
 * @return Literal em minúsculas (ex.: "named-constant", "indexed"); valor fora do enum cai em "?".
 */
SYMMATH_API const char* constant_policy_name(ConstantPolicy policy);

/**
 * @details Devolve o nome textual do sentido de uma restrição.
 * @return Literal ASCII do sentido, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* constraint_sense_name(ConstraintSense sense);

/**
 * @details Devolve o literal diagnóstico estável da classe de continuidade indicada.
 * @param kind classe a nomear
 * @return Literal em minúsculas (ex.: "continuous", "jump"); valor fora do enum cai em "undetermined".
 */
SYMMATH_API const char* continuity_class_name(ContinuityClass kind);

/**
 * @details Devolve o literal diagnóstico estável do veredito de convergência indicado.
 * @param verdict veredito a nomear
 * @return Literal em snake_case (ex.: "converges_absolutely"); valor fora do enum cai em "?".
 */
SYMMATH_API const char* convergence_verdict_name(ConvergenceVerdict verdict);

/**
 * @details Devolve o literal diagnóstico estável da classe de ponto crítico indicada.
 * @param klass classe a nomear
 * @return Literal em snake_case (ex.: "not_a_critical_point"); valor fora do enum cai em "?".
 */
SYMMATH_API const char* critical_point_class_name(CriticalPointClass klass);

/**
 * @details Legacy: mesmo canal, nome historico.
 * @return Literal diagnóstico estável correspondente.
 * @note Mantido para consumidores ja escritos.
 */
SYMMATH_API const char* definite_refusal_name(IntegrationRefusal cause);

/**
 * @details Devolve o literal diagnóstico estável da definitude indicada.
 * @param kind definitude a nomear
 * @return Literal em snake_case (ex.: "positive_semidefinite"); valor fora do enum cai em "?".
 */
SYMMATH_API const char* definiteness_name(Definiteness kind);

/**
 * @details Retorna o nome diagnóstico de um DeserializationRefusal.
 * @param refusal Motivo consultado.
 * @return Literal ASCII; "?" para valor fora do enum.
 */
SYMMATH_API const char* deserialization_refusal_name(DeserializationRefusal refusal);

/**
 * @details Devolve o literal ASCII canônico do veredito diofantino.
 * @param verdict veredito a nomear
 * @return literal ASCII do veredito; "?" para valor fora da tabela.
 */
SYMMATH_API const char* diophantine_verdict_name(DiophantineVerdict verdict);

/**
 * @details Devolve o literal diagnóstico estável do tipo de direção de limite indicado.
 * @param kind tipo de direção a nomear
 * @return Literal em minúsculas com hífens (ex.: "from-below"); valor fora do enum cai em "?".
 */
SYMMATH_API const char* direction_kind_name(DirectionKind kind);

/**
 * @details Devolve o nome textual de um tipo de gate de autovalores.
 * @return Literal ASCII do gate, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* eigen_gate_kind_name(EigenGateKind kind);

/**
 * @details Devolve o nome textual de um desfecho de gate de autovalores.
 * @return Literal ASCII do desfecho, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* eigen_gate_outcome_name(EigenGateOutcome outcome);

/**
 * @details Devolve o literal diagnóstico estável do veredito de elementaridade indicado.
 * @param verdict Veredito a nomear.
 * @return Literal em minúsculas com hífens (ex.: "proven-non-elementary"); valor fora do enum cai em "undecided".
 */
SYMMATH_API const char* elementarity_verdict_name(ElementarityVerdict verdict);

/**
 * @details Devolve o nome textual de uma estratégia de avaliação.
 * @param strategy Estratégia cuja representação textual é pedida.
 * @return Nome ASCII da estratégia ou ? para valor desconhecido.
 */
SYMMATH_API const char* evaluation_strategy_name(EvaluationStrategy strategy);

/**
 * @details Retorna o nome diagnóstico de um ExactSqrtRefusal.
 * @param refusal Motivo consultado.
 * @return Literal ASCII; "?" para valor fora do enum.
 */
SYMMATH_API const char* exact_sqrt_refusal_name(ExactSqrtRefusal refusal);

/**
 * @details Devolve o nome textual de um status de fatoração LU.
 * @return Literal ASCII do status, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* factorization_status_name(FactorizationStatus status);

/**
 * @details Devolve o literal diagnóstico estável do status de soma finita.
 * @param status status a nomear
 * @return Literal em snake_case; valor fora do enum cai em "?".
 */
SYMMATH_API const char* finite_sum_status_name(FiniteSumStatus status);

/**
 * @details Devolve o literal ASCII canônico de um veredicto de `fix_constants`.
 * @param verdict veredicto a nomear
 * @return literal ASCII do veredicto; "?" para valor fora da tabela.
 */
SYMMATH_API const char* fix_constants_verdict_name(FixConstantsVerdict verdict);

/**
 * @details Devolve o nome estável da ordem monomial indicada.
 * @param order Ordem monomial cuja designação textual é solicitada.
 * @return Nome ASCII da ordem, nunca nulo.
 */
SYMMATH_API const char* groebner_order_name(GroebnerOrder order);

/**
 * @details Devolve o nome estável do status de um cálculo de Groebner.
 * @param status Status cuja designação textual é solicitada.
 * @return Nome ASCII do status, nunca nulo.
 */
SYMMATH_API const char* groebner_status_name(GroebnerStatus status);

/**
 * @details Devolve o nome estável do veredito de verificação de base de Groebner.
 * @param verdict Veredito cuja designação textual é solicitada.
 * @return Nome ASCII do veredito, nunca nulo.
 */
SYMMATH_API const char* groebner_verification_name(GroebnerVerification verdict);

/**
 * @details Devolve o literal diagnóstico estável da certeza de simetria da Hessiana indicada.
 * @param certainty certeza a nomear
 * @return Literal em snake_case ("verified_symmetric" ou "reported_unverified"); valor fora do enum cai em "?".
 */
SYMMATH_API const char* hessian_certainty_name(HessianCertainty certainty);

/**
 * @details Retorna o nome diagnóstico de um HoldKind.
 * @param kind Espécie consultada.
 * @return Literal ASCII; "?" para valor fora do enum.
 */
SYMMATH_API const char* hold_kind_name(HoldKind kind);

/**
 * @details Devolve o literal diagnóstico estável do caso de assíntota horizontal indicado.
 * @param k caso a nomear
 * @return Literal em snake_case (ex.: "none_by_degree"); valor fora do enum cai em "?".
 */
SYMMATH_API const char* horizontal_asymptote_case_name(HorizontalAsymptoteCase k);

/**
 * @details Retorna o nome diagnóstico de um IndexKind.
 * @param kind Tipo de índice consultado.
 * @return Literal ASCII do tipo; "?" para valor fora do enum.
 */
SYMMATH_API const char* index_kind_name(IndexKind kind);

/**
 * @details Retorna o nome diagnóstico de um IntervalRefusal.
 * @param refusal Motivo consultado.
 * @return Literal ASCII; "?" para valor fora do enum.
 */
SYMMATH_API const char* interval_refusal_name(IntervalRefusal refusal);

/**
 * @details Devolve o nome diagnóstico do veredito KKT.
 * @return Nome ASCII do veredito, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* kkt_verdict_name(KktVerdict verdict);

/**
 * @details Devolve o literal ASCII canonico de um tipo de extremo de Lagrange.
 * @param kind tipo de extremo a nomear
 * @return Literal em snake_case; valor fora do enum cai em "?".
 */
SYMMATH_API const char* lagrange_extremum_kind_name(LagrangeExtremumKind kind);

SYMMATH_API const char* laplace_refusal_name(LaplaceRefusal refusal);

/**
 * @details Devolve o literal diagnóstico estável do status de limite indicado.
 * @param status status a nomear
 * @return Literal em minúsculas com hífens (ex.: "does-not-exist"); valor fora do enum cai em "?".
 */
SYMMATH_API const char* limit_status_name(LimitStatus status);

/**
 * @details Devolve o nome textual de um status de programação linear.
 * @return Literal ASCII do status, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* lp_status_name(LpStatus status);

/**
 * @details Devolve o nome textual de um status de matriz.
 * @return Literal ASCII do status, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* matrix_status_name(MatrixStatus status);

/**
 * @details Retorna o nome diagnóstico de um NodeCategory.
 * @param category Categoria consultada.
 * @return Literal ASCII; "?" para valor fora do enum.
 */
SYMMATH_API const char* node_category_name(NodeCategory category);

/**
 * @details Retorna o nome diagnóstico de um NumericKind.
 * @param kind Espécie consultada.
 * @return Literal ASCII; "?" para valor fora do enum.
 */
SYMMATH_API const char* numeric_kind_name(NumericKind kind);

/**
 * @details Retorna o nome canônico de uma NumericOrigin.
 * @param origin Origem consultada.
 * @return Literal ASCII; "?" para valor fora do enum.
 */
SYMMATH_API const char* numeric_origin_name(NumericOrigin origin);

/**
 * @details Retorna o nome diagnóstico de uma NumericRefusal.
 * @param refusal Motivo consultado.
 * @return Literal ASCII; "?" para valor fora do enum.
 */
SYMMATH_API const char* numeric_refusal_name(NumericRefusal refusal);

/**
 * @details Devolve o nome diagnóstico do status numérico.
 * @return Nome ASCII do status, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* numeric_status_name(NumericStatus status);

/**
 * @details Devolve o nome diagnóstico do aviso numérico.
 * @return Nome ASCII do aviso, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* numeric_warning_name(NumericWarning warning);

/**
 * @details Devolve o nome diagnóstico do método numérico.
 * @return Nome ASCII do método, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* numerical_method_name(NumericalMethod method);

/**
 * @details Devolve o nome diagnóstico da face avançada de EDO.
 * @return Nome ASCII da face, ou "unknown-face" para valor fora de faixa.
 */
SYMMATH_API const char* ode_advanced_face_name(OdeAdvancedFace face);

/**
 * @details Devolve o literal ASCII canônico de uma classe de EDO.
 * @param kind classe a nomear
 * @return literal ASCII da classe; "?" para valor fora da tabela.
 */
SYMMATH_API const char* ode_class_name(OdeClass kind);

/**
 * @details Devolve o literal ASCII canônico de um motivo de classificação de EDO por equação.
 * @param reason motivo a nomear
 * @return literal ASCII do motivo; "?" para valor fora da tabela.
 */
SYMMATH_API const char* ode_classification_reason_name(OdeClassificationReason reason);

/**
 * @details Devolve o nome ASCII estável de uma família de EDO para diagnóstico e log, com literal próprio para a ausência de detecção automática.
 * @param family família a nomear
 * @return literal ASCII da família; Unspecified não dispara detecção automática.
 */
SYMMATH_API const char* ode_family_name(OdeFamily family);

/**
 * @details Devolve o nome diagnóstico do método de EDO.
 * @return Nome ASCII do método, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* ode_method_name(OdeMethod method);

/**
 * @details Devolve o literal ASCII canônico de um tipo de problema de EDO.
 * @param type tipo de problema a nomear
 * @return literal ASCII do tipo; "?" para valor fora da tabela.
 */
SYMMATH_API const char* ode_problem_type_name(OdeProblemType type);

/**
 * @details Devolve o literal ASCII canônico de um método de solução simbólica de EDO.
 * @param method método a nomear
 * @return literal ASCII do método; "?" para valor fora da tabela.
 */
SYMMATH_API const char* ode_solution_method_name(OdeSolutionMethod method);

/**
 * @details Devolve o literal ASCII canônico de um status de suporte de família de EDO.
 * @param status status de suporte a nomear
 * @return literal ASCII do status; "?" para valor fora da tabela.
 */
SYMMATH_API const char* ode_support_status_name(OdeSupportStatus status);

/**
 * @details Devolve o nome diagnóstico do escopo de otimização.
 * @return Nome ASCII do escopo, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* optimization_scope_name(OptimizationScope scope);

/**
 * @details Retorna o nome diagnóstico de um OrderResult.
 * @param result Resultado consultado.
 * @return Literal ASCII; "?" para valor fora do enum.
 */
SYMMATH_API const char* order_result_name(OrderResult result);

/**
 * @details Devolve o nome estável de um tipo de paridade.
 * @param parity Tipo de paridade cuja designação textual é solicitada.
 * @return Nome ASCII do tipo de paridade, nunca nulo.
 */
SYMMATH_API const char* parity_name(Parity parity);

/**
 * @details Devolve o nome textual de um resultado de comparação de padrões.
 * @param equality Resultado cuja representação textual é pedida.
 * @return Nome ASCII do resultado ou ? para valor desconhecido.
 */
SYMMATH_API const char* pattern_equality_name(PatternEquality equality);

/**
 * @details Devolve o nome textual de uma espécie de padrão.
 * @param kind Espécie cuja representação textual é pedida.
 * @return Nome ASCII da espécie ou ? para valor desconhecido.
 */
SYMMATH_API const char* pattern_kind_name(PatternKind kind);

/**
 * @details Retorna o literal canônico ASCII da origem de validação.
 * @param origin Origem consultada.
 * @return Literal snake_case; "?" para valor fora do enum.
 */
SYMMATH_API const char* proof_origin_name(ProofOrigin origin);

/** @details Nome diagnostico de uma Property; "?" fora do enum. */
SYMMATH_API const char* property_name(Property prop);

/**
 * @details Devolve o literal diagnóstico estável do veredito de análise racional indicado.
 * @param verdict veredito a nomear
 * @return Literal em snake_case (ex.: "not_a_rational_ratio"); valor fora do enum cai em "?".
 */
SYMMATH_API const char* rational_shape_verdict_name(RationalShapeVerdict verdict);

/**
 * @details Devolve o literal diagnóstico estável da completude de enumeração de raízes reais indicada.
 * @param k completude a nomear
 * @return Literal em snake_case (ex.: "complete_rational_split"); valor fora do enum cai em "?".
 */
SYMMATH_API const char* real_root_completeness_name(RealRootCompleteness k);

/**
 * @details Nome canonico (ASCII snake_case) da causa de recusa sobre retangulo.
 * @return Literal diagnostico estavel correspondente; valor fora do enum cai em "unclassified_rectangle_refusal".
 */
SYMMATH_API const char* rectangle_integration_refusal_name(RectangleIntegrationRefusal refusal);

/**
 * @details Devolve o literal ASCII canônico do veredito de uma recorrência linear.
 * @param verdict veredito a nomear
 * @return literal ASCII do veredito; "?" para valor fora da tabela.
 */
SYMMATH_API const char* recurrence_verdict_name(RecurrenceVerdict verdict);

/**
 * @details Retorna o nome ASCII canônico de um veredicto de relação.
 * @param verdict Veredicto a nomear.
 * @return Nome ASCII do veredicto: "true", "false" ou "undecided".
 * @note Valor fora do enumerador devolve "undecided".
 */
SYMMATH_API const char* relation_verdict_name(RelationVerdict verdict);

/**
 * @details Devolve o literal ASCII canônico de uma causa de recusa do isolamento de raízes reais.
 * @param refusal causa de recusa a nomear
 * @return literal ASCII da causa; "?" para valor fora da tabela.
 */
SYMMATH_API const char* root_isolation_refusal_name(RootIsolationRefusal refusal);

/**
 * @details Devolve o literal ASCII canônico de um domínio de resolução.
 * @param domain domínio a nomear
 * @return literal ASCII do domínio; "?" para valor fora da tabela.
 */
SYMMATH_API const char* solve_domain_name(SolveDomain domain);

/**
 * @details Devolve o literal ASCII canônico de uma causa de recusa do núcleo de resolução.
 * @param refusal causa de recusa a nomear
 * @return literal ASCII canônico da causa; "?" para valor fora da tabela.
 */
SYMMATH_API const char* solve_refusal_name(SolveRefusal refusal);

/**
 * @details Devolve o literal ASCII canônico de um status de solução.
 * @param status status a nomear
 * @return literal ASCII do status; "?" para valor fora da tabela.
 */
SYMMATH_API const char* solve_status_name(SolveStatus status);

/**
 * @details Devolve o nome textual de um motivo de parada do motor de regras.
 * @param reason Motivo cuja representação textual é pedida.
 * @return Nome ASCII do motivo ou ? para valor desconhecido.
 */
SYMMATH_API const char* stop_reason_name(StopReason reason);

/**
 * @details Devolve o nome diagnóstico do método de soma.
 * @return Nome ASCII do método, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* sum_method_name(SumMethod method);

/**
 * @details Devolve o nome estável do escopo de transformações de simplificação.
 * @param scope Escopo cuja designação textual é solicitada.
 * @return Nome ASCII do escopo, nunca nulo.
 */
SYMMATH_API const char* transformation_scope_name(TransformationScope scope);

/**
 * @details Devolve o nome textual de um tipo de zero.
 * @return Literal ASCII do tipo, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* zero_kind_name(ZeroKind kind);

/**
 * @details Nome diagnóstico (literal ASCII snake_case) de um FailureDetail.
 * @param detail Motivo consultado.
 * @return Literal normativo da failure_matrix; "?" para valor fora de faixa.
 * @note Conversão enum->texto vive aqui (localize): o núcleo só carrega o enum.
 */
SYMMATH_API const char* failure_detail_name(FailureDetail detail);

/**
 * @details Formata a matriz inteira como texto humano, uma linha por entrada.
 * @return Texto com cabeçalho e linhas por entrada.
 * @note Dump de diagnóstico: usa failure_detail_name (enum->texto), por isso
 * vive no localize; o núcleo expõe só a tabela (kFailureMatrix) e o lookup.
 */
SYMMATH_API std::string failure_matrix_as_text();

}  // namespace symmath

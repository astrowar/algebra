// Diagnostico do build — enumerador tipado das operacoes publicas. O registro nao
// usa strings: cada operacao tem uma identidade enumerada, e o nome textual existe
// apenas para relatorios humanos (operation_name).
#pragma once
#include "symmath/core/api.hpp"

#include <vector>

namespace symmath {

enum class Operation {
  // Expansao
  Expand,
  ExpandAll,
  // Fatoracao
  Factor,
  FactorTerms,
  FactorList,
  FactorComplete,
  FactorContentAndPrimitive,
  // Simplificacao
  Simplify,
  Refine,
  CandidateForms,
  BestCandidate,
  FullSimplify,
  // Expressoes racionais
  Together,
  Apart,
  Cancel,
  DomainRestrictions,
  // Polinomios
  Collect,
  Coefficient,
  CoefficientList,
  CoefficientRules,
  MonomialList,
  TermsList,
  Exponent,
  Degree,
  PolynomialQuotient,
  PolynomialRemainder,
  PolynomialGcd,
  // Estrutura
  Numerator,
  Denominator,
  Part,
  First,
  Last,
  PartPath,
  Length,
  Substitute,
  // Trigonometria, conversoes, especiais e complexos
  TrigExpand,
  TrigFactor,
  TrigReduce,
  TrigToExp,
  ExpToTrig,
  FunctionExpand,
  ComplexExpand,
  PowerExpand,
  // Padroes e reescrita
  MatchQ,
  ReplaceAll,
  ReplacePart,
  ReplaceAtLevels,
  // Avaliacao e motor de regras
  HeadOf,
  Hold,
  IsHeld,
  MapAtLevels,
  MapThread,
  ApplyToArgs,
  ApplyAtLevels,
  RebuildNode,
  Nest,
  NestList,
  NestWhile,
  FoldLeft,
  SelectSubexpressions,
  MapTerms,
  ComposeFunctions,
  DerivativeOperator,
  IsDerivative,
  DerivativeOrders,
  TotalOrder,
  OperatorForm,
  ExtendedValue,
  CustomFunction,
  InactiveTerm,
  PiecewiseTerm,
  DifferentiateMixed,
  LimitNested,
  LimitMultivariate,
  IntegrateIterated,
  Solve,
  SolveValues,
  ReduceEquations,
  FindInstance,
  NRoots,
  RootOf,
  NIntegrate,
  Differentiate,
  IntegrateWithOptions,
  IntegrateOverRegion,
  Integrate,
  DefiniteIntegral,
  Limit,
  TaylorSeries,
  NormalSeries,
  ComposeSeries,
  HasResidualTerm,
  SeriesExpansion,
  EvaluateNumeric,
  Transform,
  // Sentinela append-only (nunca uma operação real): conta os enumeradores
  // reais do catálogo para que a tabela em src/engine/status.cpp derive o
  // tamanho do enum em vez de um literal 95 à mão. Não aparece em
  // `declared_operations()` e `operation_name()`/`operation_is_stub()` a
  // recusam como valor não registrado.
  OperationCount
};

/**
 * @details Devolve a versão textual do SymMath.
 * @return Versão atual do pacote.
 */
SYMMATH_API const char* symmath_version();
/**
 * @details Indica se o build é um build de stub de depuração.
 * @return true somente em builds parcialmente stub; atualmente false.
 */
SYMMATH_API bool is_debug_stub_build();

/**
 * @details Lista as operações públicas declaradas no catálogo.
 * @return Vetor com todas as operações enumeradas em Operation.
 */
SYMMATH_API std::vector<Operation> declared_operations();
/**
 * @details Devolve o nome textual de uma operação do catálogo.
 * @param operation Operação cuja representação textual é pedida.
 * @return Nome ASCII da operação ou ? para valor fora da tabela.
 */
SYMMATH_API const char* operation_name(Operation operation);  // diagnostico / relatorio

/**
 * @details Indica se uma operação do catálogo é um stub sem implementação matemática.
 * @param operation Operação consultada.
 * @return true somente para operações medidas sem resolução real; valor fora do registro
 * (incluindo a sentinela `OperationCount`) falha fechado como stub, nunca como implementado.
 */
SYMMATH_API bool operation_is_stub(Operation operation);

}  // namespace symmath

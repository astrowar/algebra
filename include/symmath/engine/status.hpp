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
  Transform
};

SYMMATH_API const char* symmath_version();
SYMMATH_API bool is_debug_stub_build();

SYMMATH_API std::vector<Operation> declared_operations();
SYMMATH_API const char* operation_name(Operation operation);  // diagnostico / relatorio

// true enquanto a operacao for um esqueleto sem implementacao matematica.
SYMMATH_API bool operation_is_stub(Operation operation);

}  // namespace symmath

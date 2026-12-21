// struct_sizes — mede sizeof/alignof dos structs públicos da lib.
// Uso: g++ -std=c++17 -O2 -I include tools/struct_sizes.cpp build/libsymmath.a -o struct_sizes.exe
#include <cstdio>
#include "symmath/symmath.hpp"
#include "symmath/algebra/parity.hpp"
#include "symmath/calculus/rational_shape.hpp"
#include "symmath/core/numeric_core.hpp"
#include "symmath/calculus/vector_ops.hpp"
#include "symmath/inequalities/inequality_solve.hpp"
#include "symmath/inequalities/transformations.hpp"
#include "symmath/inequalities/analysis.hpp"
#include "symmath/inequalities/inequality.hpp"
#include "symmath/linalg/eigen.hpp"
#include "symmath/linalg/linear_programming.hpp"
#include "symmath/linalg/matrix.hpp"
#include "symmath/numeric/value.hpp"
#include "symmath/solver/solve.hpp"

using namespace symmath;
#define S(x) std::printf("%-32s sizeof=%3zu align=%zu\n", #x, sizeof(x), alignof(x))

int main() {
  S(Node); S(Expression); S(FnPayload); S(NumericValue); S(Identifier); S(Integer);
  S(Rational); S(Assumption); S(Assumptions); S(FrontierReport); S(Index);
  S(MachinePrecision); S(EquivalenceQuery); S(NumericFromExpression);
  S(Replacement); S(Pattern); S(NamedPredicate); S(RewriteRule); S(RewriteFunctor);
  S(SimplifyOptions); S(ResourceLimits); S(LevelSpec); S(TransformContext);
  S(RuleResult); S(Rule); S(TransformOptions); S(TransformResult); S(RewriteOptions);
  S(RewriteOutcome); S(CompositionOutcome);
  S(FactorEntry); S(FactorTermsResult); S(CoefficientRule); S(DegreeResult);
  S(SquareFreePart); S(SquareFreeResult); S(DomainRestriction); S(GuardedExpression);
  S(ParityReport); S(GroebnerDomain); S(GroebnerLimits); S(GroebnerStats);
  S(GroebnerResult); S(GroebnerReductionResult); S(GroebnerSolveLimits);
  S(GroebnerSolveResult); S(GroebnerExpressionResult); S(GroebnerVerificationResult);
  S(DiffVar); S(DerivativeVectorResult); S(IntegrateOptions); S(IteratedRange);
  S(IntegrationResult); S(Direction); S(LimitPoint); S(LimitResult); S(LimitOptions);
  S(LimitVectorResult); S(Hole); S(RationalSingularity); S(RationalShapeReport);
  S(SeriesData); S(SeriesSumOutcome); S(GradientResult); S(JacobianResult);
  S(HessianResult); S(VectorFieldOutcome); S(CriticalPointReport);
  S(RelationWitness); S(InequalityConstraint); S(InequalitySystem);
  S(InequalityReductionResult); S(RuleOutcome);
  S(Eigenpair); S(EigenResult); S(VariableBounds); S(LinearProgram); S(LpResult);
  S(SolutionSet); S(ReductionResult); S(SolveOptions); S(Replacement);
  S(Matrix); S(Vector);
  return 0;
}

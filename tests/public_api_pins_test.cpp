// public_api_pins — pins baratos de API pública que nenhum teste exercia
// (auditoria de cobertura/código morto 2026-12-31, RELATORIO_COBERTURA_E_
// CODIGO_MORTO_20261231.md §3.2): fábricas de LevelSpec, `definition_table`
// (declarada em definitions.hpp nesta rodada), literais `*_name` de localize,
// fábricas de Matrix e acessores/predicados inline. Ausência de teste NÃO é
// código morto: cada pin fixa o comportamento documentado, sem afrouxar.
#include "harness.hpp"

#include <symmath/symmath.hpp>

#include <string>

using namespace symmath;
using namespace symmath::testing;

namespace {

bool name_eq(const char* actual, const char* expected) { return std::string(actual) == expected; }

void test_level_spec_factories() {
  group("level_spec_factories");
  const LevelSpec all = every_level();
  check(all.depth == -1 && !all.include_self, "every_level: {-1, false}");
  const LevelSpec root = including_root();
  check(root.depth == -1 && root.include_self, "including_root: {-1, true}");
  const LevelSpec first = first_level();
  check(first.depth == 1 && !first.include_self, "first_level: {1, false}");
  check(at_depth(2).depth == 2 && !at_depth(2).include_self, "at_depth(2): {2, false}");
  check(at_depth(0).depth == 0 && at_depth(0).include_self, "at_depth(0): {0, true}");
  check(level_spec_equal(at_depth(2), at_depth(2)) && !level_spec_equal(at_depth(2), first_level()),
        "level_spec_equal: igualdade estrutural em depth+include_self");
}

void test_definition_table() {
  group("definition_table");
  const Identifier x{"x"};
  const RewriteTable table = definition_table({{x, rule_immediate(1, variable(x), symbol("y"))}});
  check(table.size() == 1 && table.rules_for(x).size() == 1,
        "definition_table: uma entrada, regra preservada na ordem dada");
  check(table.rules_for(Identifier{"z"}).empty(), "definition_table: assunto ausente -> vazio");
  const RewriteTable empty;
  check(empty.empty() && empty.size() == 0, "definition_table: tabela vazia permanece imutável");
  const RewriteOutcome outcome = rewrite(symbol("x"), table);
  check(!outcome.failed() && outcome.expression == symbol("y"),
        "definition_table: rewrite despacha sob o símbolo (x -> y)");
}

void test_name_literals() {
  group("name_literals");
  check(name_eq(finite_sum_status_name(FiniteSumStatus::ClosedExact), "closed_exact") &&
            name_eq(finite_sum_status_name(FiniteSumStatus::RefusedOutOfFamily),
                    "refused_out_of_family"),
        "finite_sum_status_name: literais exatos");
  check(name_eq(laplace_refusal_name(LaplaceRefusal::None), "none") &&
            name_eq(laplace_refusal_name(LaplaceRefusal::InvalidInput), "laplace_invalid_input") &&
            name_eq(laplace_refusal_name(LaplaceRefusal::OutOfTable), "laplace_out_of_table"),
        "laplace_refusal_name: literais exatos");
  check(name_eq(property_name(Property::Positive), "positive") &&
            name_eq(property_name(Property::NonZero), "nonzero") &&
            name_eq(property_name(Property::Real), "real"),
        "property_name: literais exatos");
  check(name_eq(bound_kind_name(BoundKind::Rigorous), "rigorous") &&
            name_eq(bound_kind_name(BoundKind::Unknown), "unknown"),
        "bound_kind_name: literais exatos");
  check(name_eq(evaluation_strategy_name(EvaluationStrategy::Sequential), "sequential") &&
            name_eq(evaluation_strategy_name(EvaluationStrategy::LeftmostInnermost),
                    "leftmost-innermost"),
        "evaluation_strategy_name: literais exatos");
  check(name_eq(fix_constants_verdict_name(FixConstantsVerdict::Determined), "determined") &&
            name_eq(fix_constants_verdict_name(FixConstantsVerdict::Underdetermined),
                    "underdetermined"),
        "fix_constants_verdict_name: literais exatos");
  check(name_eq(lp_status_name(LpStatus::Optimal), "optimal") &&
            name_eq(lp_status_name(LpStatus::Unbounded), "unbounded"),
        "lp_status_name: literais exatos");
  check(name_eq(matrix_status_name(MatrixStatus::Invertible), "invertible") &&
            name_eq(matrix_status_name(MatrixStatus::Singular), "singular"),
        "matrix_status_name: literais exatos");
  check(name_eq(numv_refusal_name(NumvRefusal::SymbolNotBound), "symbol_not_bound") &&
            name_eq(numv_refusal_name(NumvRefusal::DivisionByZero), "division_by_zero"),
        "numv_refusal_name: literais exatos");
  check(name_eq(pattern_equality_name(PatternEquality::Equal), "equal") &&
            name_eq(pattern_equality_name(PatternEquality::Indeterminate), "indeterminate"),
        "pattern_equality_name: literais exatos");
  check(name_eq(pattern_kind_name(PatternKind::Any), "any") &&
            name_eq(pattern_kind_name(PatternKind::Variable), "variable") &&
            name_eq(pattern_kind_name(PatternKind::Headed), "headed"),
        "pattern_kind_name: literais exatos");
  check(name_eq(solve_domain_name(SolveDomain::Complex), "complex") &&
            name_eq(solve_domain_name(SolveDomain::Integer), "integer"),
        "solve_domain_name: literais exatos");
  check(name_eq(solve_status_name(SolveStatus::Complete), "complete") &&
            name_eq(solve_status_name(SolveStatus::Generic), "generic"),
        "solve_status_name: literais exatos");
  check(name_eq(zero_kind_name(ZeroKind::Zero), "zero") &&
            name_eq(zero_kind_name(ZeroKind::NonZero), "non-zero"),
        "zero_kind_name: literais exatos");
}

void test_matrix_factories() {
  group("matrix_factories");
  // Índices 1-based (build_function/with_entry).
  const Matrix built = value_of(Matrix::from_function(2, 2, [](long long r, long long c) {
    return number(r * 10 + c);
  }));
  check(built.rows() == 2 && built.cols() == 2 && value_of(built.at(1, 2)) == number(12) &&
            value_of(built.at(2, 1)) == number(21),
        "Matrix::from_function: constrói linha a linha (1-based)");
  const Matrix identity = value_of(Matrix::identity(2));
  const Matrix edited = value_of(identity.with_entry(1, 2, number(5)));
  check(value_of(edited.at(1, 2)) == number(5) && value_of(identity.at(1, 2)) == number(0),
        "Matrix::with_entry: devolve cópia nova, original intacto");
  const Matrix powered = value_of(matrix_power(value_of(Matrix::identity(2)), 2));
  check(value_of(powered.at(1, 1)) == number(1) && value_of(powered.at(1, 2)) == number(0) &&
            value_of(powered.at(2, 2)) == number(1),
        "matrix_power(I_2, 2) == I_2");
}

void test_accessors_and_predicates() {
  group("accessors_and_predicates");
  check(symbol_of(symbol("x")) == Identifier{"x"}, "symbol_of: Symbol -> Identifier");
  check(symbol_of(number(1)).empty(), "symbol_of: não-Symbol -> Identifier vazio");
  check(is_numeric(NodeIdentity{NodeFamily::Numeric, 0}) &&
            !is_numeric(NodeIdentity{NodeFamily::Atomic, 0}),
        "is_numeric: família Numeric apenas");
  check(is_atomic(NodeIdentity{NodeFamily::Atomic, 0}) &&
            is_algebraic(NodeIdentity{NodeFamily::Algebraic, 0}) &&
            is_functional(NodeIdentity{NodeFamily::Functional, 0}) &&
            is_evaluation(NodeIdentity{NodeFamily::Evaluation, 0}) &&
            is_structural(NodeIdentity{NodeFamily::Structural, 0}) &&
            is_calculus(NodeIdentity{NodeFamily::Calculus, 0}) &&
            is_linear_algebra(NodeIdentity{NodeFamily::LinearAlgebra, 0}) &&
            is_logic(NodeIdentity{NodeFamily::Logic, 0}),
        "is_*: predicados de família (atomic/algebraic/functional/evaluation/structural/calculus/linalg/logic)");
  const RationalInterval point;
  check(point.is_point(), "RationalInterval default [0,0] é ponto");
  const auto interval = RationalInterval::build(Rational(0), Rational(1));
  check(interval.has_value() && !interval->is_point(), "RationalInterval [0,1] não é ponto");
  check(NumericValue(3LL).is_exact() && !NumericValue(0.5).is_exact(),
        "NumericValue::is_exact: exato vs MachineReal");
  SolutionSet generic;
  check(!generic.is_generic(), "SolutionSet default (Unknown) não é generic");
  generic.status = SolveStatus::Generic;
  check(generic.is_generic(), "SolutionSet::is_generic com status Generic");
}

static int symmath_suite_public_api_pins() {
  std::cout << "SymMath " << symmath_version() << " — modulo public-api-pins\n";
  test_level_spec_factories();
  test_definition_table();
  test_name_literals();
  test_matrix_factories();
  test_accessors_and_predicates();
  return report("public_api_pins: OK");
}

}  // namespace

SYM_MATH_REGISTER("public_api_pins", "public_api_pins", symmath_suite_public_api_pins)

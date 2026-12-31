// public_diagnostics_smoke_test — pins de fumaça (TEST_IMPROVEMENT_PLAN P3) para as
// 19 funções públicas sem caller em árvore (diagnósticos *_name, matrix_negate,
// is_special_function/special_function_kind, combine_additive,
// default_rewrite_functors). Superfície pública legítima (additive-only): o pin
// fixa o literal devolvido sem acoplar o teste a comportamento de motor.
#include "harness.hpp"

#include <symmath/algebra/groebner.hpp>
#include <symmath/algebra/simplify.hpp>
#include <symmath/calculus/integrate.hpp>
#include <symmath/calculus/sum_product.hpp>
#include <symmath/core/expression.hpp>
#include <symmath/inequalities/analysis.hpp>
#include <symmath/inequalities/inequality.hpp>
#include <symmath/inequalities/transformations.hpp>
#include <symmath/linalg/linear_programming.hpp>
#include <symmath/linalg/matrix.hpp>
#include <symmath/numeric/transcendent.hpp>
#include <symmath/solver/algebraic.hpp>
#include <symmath/solver/ode_exact.hpp>

#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

void test_diagnostic_names() {
  group("diagnostics_nomes");
  check(std::string(transcendent_refusal_name(TranscendentRefusal::ComposedDeferred)) ==
            "composed_transcendent_deferred",
        "transcendent_refusal_name(ComposedDeferred)");
  check(std::string(transcendent_refusal_name(TranscendentRefusal::InvalidDigitsRequest)) ==
            "digits_invalid_request",
        "transcendent_refusal_name(InvalidDigitsRequest)");
  // REVIEW(unhandled)[LIKELY]: sign_name is only checked for Negative/Positive/Unknown; expected NonPositive, Zero, NonNegative and NonZero pinned too, otherwise a wrong literal for those signs passes.
  check(sign_name(Sign::Negative) == "negative" && sign_name(Sign::Positive) == "positive" &&
            sign_name(Sign::Unknown) == "unknown",
        "sign_name: negativo/positivo/desconhecido");
  check(std::string(relation_verdict_name(RelationVerdict::True_)) == "true" &&
            std::string(relation_verdict_name(RelationVerdict::False_)) == "false" &&
            std::string(relation_verdict_name(RelationVerdict::Undecided)) == "undecided",
        "relation_verdict_name: tres veredictos");
  check(std::string(relation_verdict_name(static_cast<RelationVerdict>(999))) ==
            "unclassified_relation_verdict",
        "relation_verdict_name fora de faixa e distinto de Undecided");
  check(std::string(constraint_sense_name(ConstraintSense::AtLeast)) == "at-least" &&
            std::string(constraint_sense_name(ConstraintSense::Equal)) == "equal" &&
            std::string(constraint_sense_name(ConstraintSense::AtMost)) == "at-most",
        "constraint_sense_name: tres sentidos");
  check(std::string(convergence_verdict_name(ConvergenceVerdict::Converges)) == "converges" &&
            std::string(convergence_verdict_name(ConvergenceVerdict::Diverges)) == "diverges" &&
            std::string(convergence_verdict_name(ConvergenceVerdict::Unknown)) == "unknown",
        "convergence_verdict_name");
  check(std::string(convergence_test_name(ConvergenceTest::RatioTest)) == "ratio_test" &&
            std::string(convergence_test_name(ConvergenceTest::None)) == "none",
        "convergence_test_name");
  check(std::string(constant_policy_name(ConstantPolicy::NamedConstant)) == "named-constant" &&
            std::string(constant_policy_name(ConstantPolicy::None)) == "none",
        "constant_policy_name");
  check(std::string(antiderivative_domain_name(AntiderivativeDomain::Complex)) == "complex" &&
            std::string(antiderivative_domain_name(AntiderivativeDomain::Real)) == "real",
        "antiderivative_domain_name");
  check(std::string(hold_kind_name(HoldKind::All)) == "all" &&
            std::string(hold_kind_name(HoldKind::First)) == "first" &&
            std::string(hold_kind_name(HoldKind::Rest)) == "rest" &&
            std::string(hold_kind_name(HoldKind::None)) == "none",
        "hold_kind_name: quatro formas");
  check(std::string(algebraic_refusal_name(AlgebraicRefusal::Accepted)) == "aceito" &&
            std::string(algebraic_refusal_name(AlgebraicRefusal::ExpoenteInvalido)) ==
                "expoente_invalido",
        "algebraic_refusal_name");
  check(std::string(algebraic_order_name(AlgebraicOrder::Less)) == "less" &&
            std::string(algebraic_order_name(AlgebraicOrder::Greater)) == "greater",
        "algebraic_order_name");
  // REVIEW(unhandled)[LIKELY]: special_function_name is only checked for BesselJ/AiryAi/None; expected BesselY, ModifiedBesselI/K and ParabolicCylindrical pinned, otherwise a wrong literal passes.
  check(std::string(special_function_name(SpecialFunction::BesselJ)) == "BesselJ" &&
            std::string(special_function_name(SpecialFunction::AiryAi)) == "AiryAi" &&
            std::string(special_function_name(SpecialFunction::None)) == "none",
        "special_function_name");
  // REVIEW(unhandled)[LIKELY]: groebner_order_name is only checked for Lex/Grevlex; expected Grlex pinned, otherwise a wrong Grlex literal passes.
  check(std::string(groebner_order_name(GroebnerOrder::Lex)) == "lex" &&
            std::string(groebner_order_name(GroebnerOrder::Grevlex)) == "grevlex",
        "groebner_order_name");
  check(std::string(groebner_verification_name(GroebnerVerification::Valid)) == "valid" &&
            std::string(groebner_verification_name(GroebnerVerification::Unsupported)) ==
                "unsupported",
        "groebner_verification_name");
}

void test_special_function_roundtrip() {
  group("diagnostics_special_function");
  const Expression bessel = special_function(SpecialFunction::BesselJ, number(1), symbol("x"));
  check(!bessel.is_null(), "special_function(BesselJ, 1, x) constrói");
  check(is_special_function(bessel), "is_special_function(BesselJ)");
  check(special_function_kind(bessel) == SpecialFunction::BesselJ,
        "special_function_kind round-trip BesselJ");
  check(!is_special_function(symbol("x")), "is_special_function(simbolo puro) é false");
  check(special_function_kind(symbol("x")) == SpecialFunction::None,
        "special_function_kind(simbolo puro) é None");
}

void test_matrix_negate_and_combine() {
  group("diagnostics_matrix_negate_combine");
  std::vector<Vector> rows;
  rows.push_back(Vector{number(1), number(-2)});
  rows.push_back(Vector{number(3), number(0)});
  const Matrix m = std::get<Matrix>(Matrix::from_rows(rows));
  const Result<Matrix> neg = matrix_negate(m);
  check(std::holds_alternative<Matrix>(neg), "matrix_negate devolve Result<Matrix>");
  if (std::holds_alternative<Matrix>(neg)) {
    const Matrix& nm = std::get<Matrix>(neg);
    check(nm.rows() == 2 && nm.cols() == 2, "matrix_negate preserva dimensões");
    check(equivalent(std::get<Expression>(nm.at(1, 1)), number(-1)) &&
              equivalent(std::get<Expression>(nm.at(1, 2)), number(2)) &&
              equivalent(std::get<Expression>(nm.at(2, 1)), number(-3)) &&
              equivalent(std::get<Expression>(nm.at(2, 2)), number(0)),
          "matrix_negate nega cada entrada");
  }
  // REVIEW(contract)[LIKELY]: matrix_negate(Matrix{}) is only checked to hold a Matrix, not that it is the empty 0x0 matrix; expected rows()/cols() == 0 pinned, otherwise a non-empty wrong result passes.
  check(std::holds_alternative<Matrix>(matrix_negate(Matrix{})),
        "matrix_negate de vazia devolve Result<Matrix> (não erro)");

  InequalityConstraint first;
  first.lhs = symbol("a");
  first.relation = Relation::Less;
  first.rhs = symbol("b");
  InequalityConstraint second;
  second.lhs = symbol("c");
  second.relation = Relation::Less;
  second.rhs = symbol("d");
  const RuleOutcome out = combine_additive(first, second);
  // REVIEW(contract)[LIKELY]: combine_additive(a<b, c<d) is only checked for a non-empty rule name and a non-empty constraint list; expected the combined constraint (a+c < b+d) pinned, otherwise a wrong combination passes.
  check(out.rule != nullptr && std::string(out.rule) != "",
        "combine_additive(a<b, c<d) publica regra nomeada");
  check(!out.result.constraints.empty(), "combine_additive produz sistema não-vazio");
}

void test_default_rewrite_functors() {
  group("diagnostics_default_rewrite_functors");
  check(!default_rewrite_functors(TransformationScope::Automatic).empty(),
        "default_rewrite_functors(Automatic) não-vazio");
  check(!default_rewrite_functors(TransformationScope::Extended).empty(),
        "default_rewrite_functors(Extended) não-vazio");
}

int symmath_suite_public_diagnostics() {
  scenario("diagnostics_nomes", test_diagnostic_names);
  scenario("diagnostics_special_function", test_special_function_roundtrip);
  scenario("diagnostics_matrix_negate_combine", test_matrix_negate_and_combine);
  scenario("diagnostics_default_rewrite_functors", test_default_rewrite_functors);
  return report("public_diagnostics_smoke OK");
}

}  // namespace

SYM_MATH_REGISTER("public_diagnostics_smoke", "public_diagnostics_smoke",
                  symmath_suite_public_diagnostics)

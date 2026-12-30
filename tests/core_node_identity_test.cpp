// core_node_identity — migração docs/nodes.md: NodeFamily + enums por família
// + NodeIdentity como armazenamento de Node (NodeType removido) +
// NodeProperties chaveada por identidade. Pins: identidades de expressões
// reais, nomes estáveis, hash, fábricas dos novos nós e flags decididas.
#include "harness.hpp"
#include "symmath/core/node/node_identity.hpp"
#include "symmath/core/node/node_properties.hpp"
#include "symmath/engine/status.hpp"

#include <string>
#include <unordered_set>

using namespace symmath;
using namespace symmath::testing;

namespace {

// Expressões construídas expõem a identidade (família + subtipo) do nó.
void test_identidade_de_expressao() {
  check((N(2)).type() == identity_of(NumericNodeType::Rational), "number -> numeric.rational");
  check((approximate(Numeric{2.5})).type() == identity_of(NumericNodeType::Approximate),
        "approximate -> numeric.approximate");
  check((X()).type() == identity_of(AtomicNodeType::Symbol), "symbol -> atomic.symbol");
  check((constant("pi")).type() == identity_of(AtomicNodeType::Constant),
        "constant -> atomic.constant");
  check((add({X(), Y()})).type() == identity_of(AlgebraicNodeType::Add), "add -> algebraic.add");
  check((mul({X(), Y()})).type() == identity_of(AlgebraicNodeType::Mul), "mul -> algebraic.mul");
  check((pow(X(), N(2))).type() == identity_of(AlgebraicNodeType::Pow), "pow -> algebraic.pow");
  check((sin(X())).type() == identity_of(FunctionalNodeType::Fn), "sin -> functional.fn");
  check(family_of(X()) == NodeFamily::Atomic, "family_of(symbol) == atomic");
  check((derivative_term(X(), {1})).type() == identity_of(CalculusNodeType::Derivative),
        "derivative_term -> calculus.derivative");
  check((complex_number(N(1), N(2))).type() == identity_of(NumericNodeType::Complex),
        "complex_number -> numeric.complex");
  check((positive_infinity()).type() == identity_of(NumericNodeType::Extended),
        "positive_infinity -> numeric.extended");
  check((list({X(), Y()})).type() == identity_of(StructuralNodeType::List),
        "list -> structural.list");
  check((hold(HoldKind::All, {X()})).type() == identity_of(EvaluationNodeType::Hold),
        "hold -> evaluation.hold");
  check((inactive(X())).type() == identity_of(EvaluationNodeType::Inactive),
        "inactive -> evaluation.inactive");
  check((piecewise({cond_greater(X(), N(0)), X()})).type() ==
            identity_of(StructuralNodeType::Piecewise),
        "piecewise -> structural.piecewise");
  check((root_of(X() * X() - N(1), 0)).type() == identity_of(AlgebraicNodeType::RootOf),
        "root_of -> algebraic.rootof");
}

// Novos nós (docs/nodes.md §6): Sum, Product, Integral, Series, Matrix,
// Relation, LogicalOp e Boolean nascem como identidades próprias.
void test_novos_nos() {
  check((make_sum(X(), symbol("k"), N(0), N(10))).type() ==
            identity_of(CalculusNodeType::Sum),
        "make_sum -> calculus.sum");
  check((make_product(X(), symbol("k"), N(1), N(10))).type() ==
            identity_of(CalculusNodeType::Product),
        "make_product -> calculus.product");
  check((integral_term(X(), symbol("x"))).type() == identity_of(CalculusNodeType::Integral),
        "integral_term -> calculus.integral");
  check((integral_term(X(), symbol("x"), N(0), N(1))).type() ==
            identity_of(CalculusNodeType::Integral),
        "integral_term definido -> calculus.integral");
  check((series_term(X(), symbol("x"), N(0), 3)).type() ==
            identity_of(CalculusNodeType::Series),
        "series_term -> calculus.series");
  check((matrix_node({{X(), Y()}, {N(1), N(2)}})).type() ==
            identity_of(LinearAlgebraNodeType::Matrix),
        "matrix_node -> linear_algebra.matrix");
  check((cond_equal(X(), Y())).type() == identity_of(LogicNodeType::Relation),
        "cond_equal -> logic.relation");
  check(relation_kind_of(cond_geq(X(), Y())) == RelationKind::GreaterEq,
        "cond_geq carrega GreaterEq no payload");
  check((cond_and({X(), Y()})).type() == identity_of(LogicNodeType::LogicalOp),
        "cond_and -> logic.logical_op");
  check(logic_op_of(cond_not(X())) == RelationKind::Not, "cond_not carrega Not no payload");
  check((boolean_literal(true)).type() == identity_of(LogicNodeType::Boolean),
        "boolean_literal -> logic.boolean");
  check(is_boolean(boolean_literal(false)) && !bool_value_of(boolean_literal(false)),
        "boolean_literal(false) lê false");
  check(is_conditional(cond_equal(X(), Y())) && !is_conditional(X()),
        "is_conditional cobre Relation/LogicalOp");
}

// Famílias distintas com o mesmo ordinal de subtipo não colidem; nomes
// estáveis e hash consistente com a igualdade.
void test_familias_nomes_e_hash() {
  check(identity_of(NumericNodeType::Rational) != identity_of(AtomicNodeType::Symbol),
        "famílias distintas, mesmo ordinal 0, não colidem");
  check(node_identity_count(NodeFamily::Numeric) == static_cast<std::size_t>(NumericNodeType::Count) &&
            node_identity_count(NodeFamily::Count) == 0,
        "node_identity_count deriva do enum da família");
  check(std::string(node_family_name(NodeFamily::LinearAlgebra)) == "linear_algebra",
        "nome de família linear_algebra");
  check(node_identity_name(identity_of(CalculusNodeType::Derivative)) == "calculus.derivative",
        "nome composto calculus.derivative");
  check(node_identity_name(identity_of(LogicNodeType::LogicalOp)) == "logic.logical_op",
        "nome composto logic.logical_op");
  check(node_identity_name(NodeIdentity{NodeFamily::Calculus, 99}) == "?",
        "identidade inválida sem nome");
  std::unordered_set<NodeIdentity> seen;
  seen.insert(identity_of(AlgebraicNodeType::Add));
  check(seen.count(identity_of(AlgebraicNodeType::Add)) == 1 &&
            seen.count(identity_of(NumericNodeType::Rational)) == 0,
        "hash<NodeIdentity> consistente com ==");
}

// is_kind compara família + subtipo (nunca só o ordinal).
void test_is_kind() {
  check(is_kind(add({X(), Y()}).type(), AlgebraicNodeType::Add), "is_kind(Add) em add");
  check(!is_kind(add({X(), Y()}).type(), AlgebraicNodeType::Mul), "is_kind(Mul) não em add");
  check(is_kind(make_sum(X(), symbol("k"), N(0), N(1)).type(), CalculusNodeType::Sum),
        "is_kind(Sum) em make_sum");
}

// NodeProperties: flags decididas, chaveadas por identidade; reservados
// (Quantum, SpecialFunction, Tensor) sem propriedades presumidas.
void test_propriedades_por_identidade() {
  check(hasProperty(identity_of(AlgebraicNodeType::Add), NodeProperty::Commutative) &&
            !hasProperty(identity_of(AlgebraicNodeType::Mul), NodeProperty::Commutative),
        "só Add é comutativo (Mul depende dos operandos)");
  check(hasProperty(identity_of(AlgebraicNodeType::Mul), NodeProperty::Associative) &&
            hasProperty(identity_of(EvaluationNodeType::Hold), NodeProperty::HoldsArguments),
        "Mul associativa; Hold segura argumentos");
  check(hasProperty(identity_of(FunctionalNodeType::Lambda), NodeProperty::HasBoundVars) &&
            !hasProperty(identity_of(FunctionalNodeType::Lambda), NodeProperty::Evaluatable),
        "Lambda tem variáveis ligadas e não é avaliável");
  check(hasProperty(identity_of(NumericNodeType::Approximate), NodeProperty::Numeric) &&
            !hasProperty(identity_of(NumericNodeType::Extended), NodeProperty::Numeric),
        "Approximate é numérico; Extended não");
  check(hasProperty(identity_of(CalculusNodeType::Sum), NodeProperty::HasChildren) &&
            hasProperty(identity_of(LogicNodeType::Relation), NodeProperty::HasChildren),
        "Sum/Relation têm filhos e são avaliáveis");
  check(getNodeProperties(identity_of(QuantumNodeType::Commutator)) == NodeProperty::None &&
            getNodeProperties(identity_of(NumericNodeType::SpecialFunction)) == NodeProperty::None,
        "reservados sem propriedades presumidas");
  check(getNodeProperties(NodeIdentity{NodeFamily::Numeric, 99}) == NodeProperty::None &&
            !hasProperty(NodeIdentity{NodeFamily::Numeric, 99}, NodeProperty::HasChildren),
        "identidade inválida sem propriedades");
  check(!hasProperty(identity_of(AlgebraicNodeType::Add), NodeProperty::None),
        "hasProperty(..., None) é sempre false");
}

// try_identity_of (§27-§36, C-05): face sem-trap de identity_of. Devolve a
// identidade apenas para subtipos construtiveis; Count, valores fora do
// enumerador e reservados (Tensor, SpecialFunction, Quantum inteira)
// devolvem nullopt — identity_of segue existindo (unchecked) para nomear
// as identidades reservadas/invalidas.
// REVIEW(unhandled)[likely]: only a subset of subtypes is probed per family (e.g. Algebraic only
// Add/RootOf, Functional only Fn/Apply, Numeric only Rational/Extended); Lambda and most others are
// untested. Expected exhaustive coverage, as for the Count sentinels.
void test_try_identity_of() {
  check(try_identity_of(AlgebraicNodeType::Add) == identity_of(AlgebraicNodeType::Add) &&
            try_identity_of(AlgebraicNodeType::RootOf) == identity_of(AlgebraicNodeType::RootOf),
        "try_identity_of(Algebraic real) == identity_of");
  check(try_identity_of(AtomicNodeType::Symbol) == identity_of(AtomicNodeType::Symbol) &&
            try_identity_of(AtomicNodeType::Constant) == identity_of(AtomicNodeType::Constant),
        "try_identity_of(Atomic real) == identity_of");
  check(try_identity_of(CalculusNodeType::Integral) == identity_of(CalculusNodeType::Integral) &&
            try_identity_of(CalculusNodeType::Series) == identity_of(CalculusNodeType::Series),
        "try_identity_of(Calculus real) == identity_of");
  check(try_identity_of(EvaluationNodeType::Hold) == identity_of(EvaluationNodeType::Hold) &&
            try_identity_of(EvaluationNodeType::Inactive) == identity_of(EvaluationNodeType::Inactive),
        "try_identity_of(Evaluation real) == identity_of");
  check(try_identity_of(FunctionalNodeType::Fn) == identity_of(FunctionalNodeType::Fn) &&
            try_identity_of(FunctionalNodeType::Apply) == identity_of(FunctionalNodeType::Apply),
        "try_identity_of(Functional real) == identity_of");
  check(try_identity_of(LinearAlgebraNodeType::Matrix) ==
            identity_of(LinearAlgebraNodeType::Matrix),
        "try_identity_of(Matrix) == identity_of");
  check(try_identity_of(LogicNodeType::Boolean) == identity_of(LogicNodeType::Boolean) &&
            try_identity_of(LogicNodeType::LogicalOp) == identity_of(LogicNodeType::LogicalOp),
        "try_identity_of(Logic real) == identity_of");
  check(try_identity_of(NumericNodeType::Rational) == identity_of(NumericNodeType::Rational) &&
            try_identity_of(NumericNodeType::Extended) == identity_of(NumericNodeType::Extended),
        "try_identity_of(Numeric real) == identity_of");
  check(try_identity_of(StructuralNodeType::List) == identity_of(StructuralNodeType::List) &&
            try_identity_of(StructuralNodeType::Piecewise) ==
                identity_of(StructuralNodeType::Piecewise),
        "try_identity_of(Structural real) == identity_of");
  // Sentinela Count: nullopt nas dez familias, nunca identidade fabricada.
  check(!try_identity_of(AlgebraicNodeType::Count).has_value() &&
            !try_identity_of(AtomicNodeType::Count).has_value() &&
            !try_identity_of(CalculusNodeType::Count).has_value() &&
            !try_identity_of(EvaluationNodeType::Count).has_value() &&
            !try_identity_of(FunctionalNodeType::Count).has_value() &&
            !try_identity_of(LinearAlgebraNodeType::Count).has_value() &&
            !try_identity_of(LogicNodeType::Count).has_value() &&
            !try_identity_of(NumericNodeType::Count).has_value() &&
            !try_identity_of(QuantumNodeType::Count).has_value() &&
            !try_identity_of(StructuralNodeType::Count).has_value(),
        "try_identity_of(Count) é nullopt nas dez famílias");
  // Fora do enumerador: nullopt, sem fabricar ordinal extremo.
  check(!try_identity_of(static_cast<AlgebraicNodeType>(99)).has_value() &&
            !try_identity_of(static_cast<NumericNodeType>(99)).has_value() &&
            !try_identity_of(static_cast<AlgebraicNodeType>(-1)).has_value(),
        "try_identity_of fora do enumerador é nullopt");
  // Reservados: nullopt (identity_of continua nomeando-os).
  check(!try_identity_of(LinearAlgebraNodeType::Tensor).has_value(),
        "try_identity_of(Tensor reservado) é nullopt");
  check(!try_identity_of(NumericNodeType::SpecialFunction).has_value(),
        "try_identity_of(SpecialFunction reservado) é nullopt");
  check(!try_identity_of(QuantumNodeType::Commutator).has_value() &&
            !try_identity_of(QuantumNodeType::TensorProduct).has_value(),
        "try_identity_of(Quantum reservada) é nullopt");
  check(is_valid(identity_of(LinearAlgebraNodeType::Tensor)) &&
            is_reserved_identity(identity_of(LinearAlgebraNodeType::Tensor)),
        "identity_of(Tensor) segue nomeando o reservado (unchecked preservado)");
}

}  // namespace

static int symmath_suite_core_node_identity() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-node-identity\n";
  scenario("identidade_de_expressao", test_identidade_de_expressao);
  scenario("novos_nos", test_novos_nos);
  scenario("familias_nomes_e_hash", test_familias_nomes_e_hash);
  scenario("is_kind", test_is_kind);
  scenario("propriedades_por_identidade", test_propriedades_por_identidade);
  scenario("try_identity_of", test_try_identity_of);
  return report("core-node-identity valida");
}

SYM_MATH_REGISTER("core_node_identity", "core", symmath_suite_core_node_identity)

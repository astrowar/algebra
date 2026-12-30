// core_node_descriptor — docs/nodes_passo2.md Fases 1–3: validação de
// NodeIdentity, registro central de NodeDescriptors e invariantes universais
// de NodeProperties. Pins de fronteira (Count, 65535, família fora do enum)
// e da cobertura total: toda identidade válida tem descritor único, nomeado
// e com propriedades válidas.
#include "harness.hpp"
#include "symmath/core/node/node_descriptor.hpp"
#include "symmath/core/node/node_identity.hpp"
#include "symmath/core/node/node_properties.hpp"
#include "symmath/engine/status.hpp"

#include <set>
#include <string>
#include <unordered_set>

using namespace symmath;
using namespace symmath::testing;

namespace {

void test_validacao_familia_e_subtipo() {
  for (const NodeFamily family :
       {NodeFamily::Numeric, NodeFamily::Atomic, NodeFamily::Algebraic, NodeFamily::Functional,
        NodeFamily::Evaluation, NodeFamily::Structural, NodeFamily::Calculus,
        NodeFamily::LinearAlgebra, NodeFamily::Logic, NodeFamily::Quantum})
    check(is_valid_family(family), "família real é válida");
  check(!is_valid_family(NodeFamily::Count), "Count não é família de nó");
  check(!is_valid_family(static_cast<NodeFamily>(10)), "família fora do enum rejeitada");
  check(!is_valid_family(static_cast<NodeFamily>(255)), "família 255 rejeitada");

  check(is_valid_subtype(NodeFamily::Calculus, 0) && is_valid_subtype(NodeFamily::Calculus, 5),
        "subtipos reais de Calculus aceitos");
  check(!is_valid_subtype(NodeFamily::Calculus, 6), "sentinela Count de Calculus rejeitada");
  check(!is_valid_subtype(NodeFamily::Calculus, 65535), "subtipo 65535 rejeitado");
  check(!is_valid_subtype(NodeFamily::Count, 0), "subtipo sem família válida rejeitado");
  check(!is_valid_subtype(NodeFamily::Numeric, static_cast<std::uint16_t>(NumericNodeType::Count)),
        "Count de Numeric rejeitado");
}

void test_validacao_identidade_e_reserva() {
  check(is_valid(identity_of(AlgebraicNodeType::Add)), "identidade real válida");
  check(is_valid(identity_of(QuantumNodeType::Commutator)),
        "reservado é identidade válida (mas não construtível)");
  check(!is_valid(NodeIdentity{NodeFamily::Calculus, 65535}), "subtipo extremo inválido");
  check(!is_valid(NodeIdentity{NodeFamily::Count, 0}), "família Count inválida");
  check(!is_valid(NodeIdentity{NodeFamily::Numeric, 99}), "subtipo 99 inválido");
  check(is_reserved_identity(identity_of(QuantumNodeType::Adjoint)) &&
            is_reserved_identity(identity_of(NumericNodeType::SpecialFunction)) &&
            is_reserved_identity(identity_of(LinearAlgebraNodeType::Tensor)),
        "Quantum/Tensor/SpecialFunction são reservados");
  check(!is_reserved_identity(identity_of(AlgebraicNodeType::Add)), "Add não é reservado");
  check(is_constructible_identity(identity_of(LogicNodeType::Boolean)) &&
            !is_constructible_identity(identity_of(QuantumNodeType::Commutator)) &&
            !is_constructible_identity(NodeIdentity{NodeFamily::Numeric, 99}),
        "construtível = válida e não reservada");
}

void test_igualdade_e_ordem() {
  check(identity_of(NumericNodeType::Rational) != identity_of(AtomicNodeType::Symbol),
        "mesmo ordinal, famílias distintas: != ");
  check(identity_of(AlgebraicNodeType::Add) == identity_of(AlgebraicNodeType::Add),
        "identidade igual a si mesma");
  check(identity_of(NumericNodeType::Rational) < identity_of(AtomicNodeType::Symbol) &&
            identity_of(AtomicNodeType::Symbol) < identity_of(AtomicNodeType::Constant) &&
            identity_of(AlgebraicNodeType::Add) < identity_of(AlgebraicNodeType::Mul),
        "ordem canônica: família depois subtipo");
}

void test_descritores_cobrem_todas_as_identidades() {
  const std::vector<const NodeDescriptor*> all = all_node_descriptors();
  std::set<NodeIdentity> identities;
  std::set<std::string> names;
  std::size_t expected = 0;
  for (const NodeFamily family :
       {NodeFamily::Numeric, NodeFamily::Atomic, NodeFamily::Algebraic, NodeFamily::Functional,
        NodeFamily::Evaluation, NodeFamily::Structural, NodeFamily::Calculus,
        NodeFamily::LinearAlgebra, NodeFamily::Logic, NodeFamily::Quantum})
    expected += node_identity_count(family);  // ordinal de Count == nº de subtipos reais
  check(all.size() == expected, "registro cobre exatamente as identidades reais (sem Count)");
  for (const NodeDescriptor* descriptor : all) {
    check(is_valid(descriptor->identity), "descriptor de identidade válida");
    check(!descriptor->name.empty(), "descriptor com nome não vazio");
    check(std::string(descriptor->name) == node_identity_name(descriptor->identity),
          "nome do descriptor estável (= node_identity_name)");
    check(identities.insert(descriptor->identity).second, "sem identidade duplicada");
    check(names.insert(std::string(descriptor->name)).second, "sem nome duplicado");
    check(descriptor->properties == getNodeProperties(descriptor->identity),
          "propriedades do descriptor = tabela central");
    check(is_valid_properties(descriptor->identity, descriptor->properties),
          "propriedades do descriptor respeitam invariantes universais");
    check(descriptor->reserved == is_reserved_identity(descriptor->identity),
          "flag reserved coerente");
    const NodeDescriptor* found = describe(descriptor->identity);
    check(found != nullptr && found->identity == descriptor->identity &&
              found->name == descriptor->name,
          "describe() devolve o mesmo descriptor");
  }
  check(describe(NodeIdentity{NodeFamily::Calculus, 99}) == nullptr,
        "describe() rejeita subtipo inválido");
  check(describe(NodeIdentity{NodeFamily::Count, 0}) == nullptr, "describe() rejeita Count");
  check(describe(identity_of(QuantumNodeType::Commutator)) != nullptr,
        "describe() cobre reservado nomeado");
  check(describe(identity_of(CalculusNodeType::Derivative))->name == "calculus.derivative",
        "nome canônico calculus.derivative");
  check(describe(identity_of(LogicNodeType::LogicalOp))->name == "logic.logical_op",
        "nome canônico logic.logical_op");
}

void test_propriedades_universais() {
  check(hasProperty(identity_of(CalculusNodeType::Integral), NodeProperty::HasBoundVars) &&
            hasProperty(identity_of(CalculusNodeType::Sum), NodeProperty::HasBoundVars) &&
            hasProperty(identity_of(CalculusNodeType::Series), NodeProperty::HasBoundVars),
        "Integral/Sum/Series têm variável ligada");
  check(!hasProperty(identity_of(CalculusNodeType::Derivative), NodeProperty::HasBoundVars),
        "Derivative não carrega variável ligada explícita");
  check(is_valid_properties(identity_of(AlgebraicNodeType::Add),
                            NodeProperty::Commutative | NodeProperty::Associative |
                                NodeProperty::HasChildren | NodeProperty::Evaluatable),
        "propriedades reais de Add válidas");
  check(!is_valid_properties(identity_of(AlgebraicNodeType::Mul), NodeProperty::Commutative),
        "Mul com Commutative viola invariante universal");
  check(!is_valid_properties(identity_of(NumericNodeType::Rational), NodeProperty::HasChildren),
        "folha com HasChildren viola invariante");
  check(!is_valid_properties(identity_of(QuantumNodeType::Commutator),
                             NodeProperty::HasChildren),
        "reservado com propriedades viola invariante");
  check(is_valid_properties(identity_of(QuantumNodeType::Commutator), NodeProperty::None),
        "reservado com None é válido");
  check(is_valid_properties(NodeIdentity{NodeFamily::Numeric, 99}, NodeProperty::None),
        "identidade inválida com None aceita pela invariante");
  check(!is_valid_properties(identity_of(LogicNodeType::Boolean),
                             static_cast<NodeProperty>(1u << 20)),
        "flag desconhecida rejeitada");
}

}  // namespace

static int symmath_suite_core_node_descriptor() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-node-descriptor\n";
  scenario("validacao_familia_e_subtipo", test_validacao_familia_e_subtipo);
  scenario("validacao_identidade_e_reserva", test_validacao_identidade_e_reserva);
  scenario("igualdade_e_ordem", test_igualdade_e_ordem);
  scenario("descritores_cobrem_todas_as_identidades", test_descritores_cobrem_todas_as_identidades);
  scenario("propriedades_universais", test_propriedades_universais);
  return report("core-node-descriptor valida");
}

SYM_MATH_REGISTER("core_node_descriptor", "core", symmath_suite_core_node_descriptor)

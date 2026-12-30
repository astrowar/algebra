// Registro central de NodeDescriptors (docs/nodes_passo2.md §4).
#include "symmath/core/node/node_descriptor.hpp"
#include "symmath/core/expression.hpp"  // Expression completo + tipos de no (o header publico usa fwd.hpp)

#include <array>
#include <cstdint>
#include <string>

namespace symmath {

namespace {

constexpr std::array<NodeFamily, 10> kFamilies{{
    NodeFamily::Numeric, NodeFamily::Atomic, NodeFamily::Algebraic, NodeFamily::Functional,
    NodeFamily::Evaluation, NodeFamily::Structural, NodeFamily::Calculus,
    NodeFamily::LinearAlgebra, NodeFamily::Logic, NodeFamily::Quantum,
}};

// Armazenamento estável único: nomes materializados em vector<string> e
// descritores em vector<NodeDescriptor> no mesmo objeto estático — as views
// sobrevivem por quanto vive o registro (contrato single-thread do núcleo).
struct DescriptorStore {
  std::vector<std::string> names;
  std::vector<NodeDescriptor> descriptors;
  DescriptorStore() {
    for (const NodeFamily family : kFamilies) {
      for (std::size_t subtype = 0; subtype < node_identity_count(family); ++subtype) {
        const NodeIdentity identity{family, static_cast<std::uint16_t>(subtype)};
        if (!is_valid(identity)) continue;
        names.push_back(node_identity_name(identity));
        descriptors.push_back(NodeDescriptor{identity, std::string_view{},
                                             getNodeProperties(identity),
                                             is_reserved_identity(identity)});
      }
    }
    for (std::size_t i = 0; i < descriptors.size(); ++i)
      descriptors[i].name = std::string_view(names[i].data(), names[i].size());
  }
};

const DescriptorStore& store() {
  static const DescriptorStore instance;
  return instance;
}

}  // namespace

const NodeDescriptor* describe(NodeIdentity identity) {
  if (!is_valid(identity)) return nullptr;
  for (const NodeDescriptor& descriptor : store().descriptors)
    if (descriptor.identity == identity) return &descriptor;
  return nullptr;
}

std::vector<const NodeDescriptor*> all_node_descriptors() {
  std::vector<const NodeDescriptor*> out;
  out.reserve(store().descriptors.size());
  for (const NodeDescriptor& descriptor : store().descriptors) out.push_back(&descriptor);
  return out;
}

bool is_valid_properties(NodeIdentity identity, NodeProperty properties) {
  const std::uint32_t bits = static_cast<std::uint32_t>(properties);
  constexpr std::uint32_t kKnown = static_cast<std::uint32_t>(NodeProperty::Evaluatable) * 2u - 1u;
  if ((bits & ~kKnown) != 0) return false;
  if (!is_valid(identity) || is_reserved_identity(identity)) return properties == NodeProperty::None;
  const auto has = [&](NodeProperty flag) { return (properties & flag) != NodeProperty::None; };
  // Folhas escalares (arity 0): Complex tem filhos (real, imaginário).
  const bool leaf = is_any_of(identity, NumericNodeType::Rational, NumericNodeType::Approximate,
                              NumericNodeType::Extended) ||
                    is_any_of(identity, AtomicNodeType::Symbol, AtomicNodeType::Constant) ||
                    is_kind(identity, LogicNodeType::Boolean);
  const bool numeric_value = is_any_of(identity, NumericNodeType::Rational, NumericNodeType::Complex,
                                       NumericNodeType::Approximate);
  const bool bound = is_kind(identity, FunctionalNodeType::Lambda) ||
                     is_kind(identity, AlgebraicNodeType::RootOf) ||  // dummy do polinômio (NI-09)
                     is_any_of(identity, CalculusNodeType::Integral, CalculusNodeType::Limit,
                               CalculusNodeType::Sum, CalculusNodeType::Product,
                               CalculusNodeType::Series);
  if (has(NodeProperty::Numeric) != numeric_value) return false;
  if (has(NodeProperty::HoldsArguments) != is_kind(identity, EvaluationNodeType::Hold)) return false;
  if (has(NodeProperty::HasBoundVars) != bound) return false;
  if (has(NodeProperty::HasChildren) == leaf) return false;  // folhas sem filhos; demais têm
  if (has(NodeProperty::Commutative) && !is_kind(identity, AlgebraicNodeType::Add)) return false;
  if (has(NodeProperty::Associative) &&
      !is_any_of(identity, AlgebraicNodeType::Add, AlgebraicNodeType::Mul))
    return false;
  // Lambda é definição; Hold segura argumentos; Inactive é inerte: nenhuma é avaliável.
  if (has(NodeProperty::Evaluatable) &&
      (is_kind(identity, FunctionalNodeType::Lambda) || is_kind(identity, EvaluationNodeType::Hold) ||
       is_kind(identity, EvaluationNodeType::Inactive)))
    return false;
  return true;
}

}  // namespace symmath

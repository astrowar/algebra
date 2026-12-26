// CalculusNodeType — família Calculus (docs/nodes.md §1–§2, §6).
//
// Todos são nós reais (docs/nodes.md §6): Integral/Limit/Sum/Product/Series
// foram promovidos de FnKind/operções para NodeIdentity próprios — fábricas
// integral_term/make_sum/make_product/series_term em core/expression.hpp.
// Limit como nó (limit_term) é o único ainda sem fábrica pública; a operação
// limit() segue como nível superior.
#pragma once
#include "symmath/core/node/node_family.hpp"
#include "symmath/core/node/node_identity_fwd.hpp"

namespace symmath {

enum class CalculusNodeType {
  Derivative,
  Integral,  // integral_term (indefinida/definida)
  Limit,     // limit_term (limit() segue como operação)
  Sum,       // make_sum
  Product,   // make_product
  Series,    // series_term
  Count  // sentinela: nunca instancia um nó
};

constexpr NodeIdentity identity_of(CalculusNodeType subtype) {
  return NodeIdentity{NodeFamily::Calculus, static_cast<std::uint16_t>(subtype)};
}

}  // namespace symmath

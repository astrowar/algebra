// CalculusNodeType — família Calculus (docs/nodes.md §1–§2, §6).
//
// Todos são nós reais (docs/nodes.md §6): Integral/Limit/Sum/Product/Series
// foram promovidos de FnKind/operções para NodeIdentity próprios — fábricas
// integral_term/make_sum/make_product/series_term/limit_term em core/expression.hpp.
// A operação limit() segue como nível superior (avaliação).
#pragma once
#include "symmath/core/node/node_family.hpp"
#include "symmath/core/node/node_identity_fwd.hpp"

#include <optional>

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

/// Identidade (família Calculus + subtipo) de um subtipo da família Calculus.
constexpr NodeIdentity identity_of(CalculusNodeType subtype) {
  return NodeIdentity{NodeFamily::Calculus, static_cast<std::uint16_t>(subtype)};
}

/// Versao sem-trap de identity_of: devolve a identidade apenas para
/// subtipos reais. Count (sentinela) e valores fora do enumerador
/// devolvem nullopt em vez de fabricar uma identidade invalida.
/// identity_of permanece inalterado (unchecked) para compatibilidade.
constexpr std::optional<NodeIdentity> try_identity_of(CalculusNodeType subtype) {
  if (static_cast<std::uint16_t>(subtype) >=
      static_cast<std::uint16_t>(CalculusNodeType::Count))
    return std::nullopt;
  return NodeIdentity{NodeFamily::Calculus, static_cast<std::uint16_t>(subtype)};
}

}  // namespace symmath

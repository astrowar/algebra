// NumericNodeType — família Numeric (docs/nodes.md §1–§2).
//
// Rational/Complex/Approximate/Extended mapeiam NodeTypes reais do núcleo.
// SpecialFunction é RESERVADO: funções especiais vivem hoje em FnKind
// (Gamma, Beta, Si, ...) e não têm NodeIdentity próprio; a promoção a nó real
// exigiria tocar avaliação/diferenciação/formatador, fora desta etapa.
#pragma once
#include "symmath/core/node/node_family.hpp"
#include "symmath/core/node/node_identity_fwd.hpp"

namespace symmath {

enum class NumericNodeType {
  Rational,
  Complex,
  Approximate,  // identity_of(NumericNodeType::Approximate) (valor aproximado, double)
  Extended,
  SpecialFunction,  // RESERVADO: hoje codificado em FnKind
  Count  // sentinela: nunca instancia um nó
};

// Fábrica validada de identidade para esta família: o subtipo é o ordinal do
// enum; a validação de faixa acontece na conversão reversa (node_type_of).
constexpr NodeIdentity identity_of(NumericNodeType subtype) {
  return NodeIdentity{NodeFamily::Numeric, static_cast<std::uint16_t>(subtype)};
}

}  // namespace symmath

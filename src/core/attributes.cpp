// ESQUELETO: conjuntos de atributos imutaveis e enumerados.
#include "symmath/core/attributes.hpp"

#include <algorithm>

namespace symmath {

bool SymbolAttributes::has(Attribute attribute) const {
  return std::find(attributes_.begin(), attributes_.end(), attribute) != attributes_.end();
}

SymbolAttributes SymbolAttributes::with(Attribute attribute) const {
  if (has(attribute)) return *this;
  std::vector<Attribute> merged = attributes_;
  merged.push_back(attribute);
  return SymbolAttributes(std::move(merged));
}

SymbolAttributes SymbolAttributes::without(Attribute attribute) const {
  std::vector<Attribute> remaining;
  remaining.reserve(attributes_.size());
  for (const auto& item : attributes_)
    if (item != attribute) remaining.push_back(item);
  return SymbolAttributes(std::move(remaining));
}

SymbolAttributes attributes(std::initializer_list<Attribute> list) {
  return SymbolAttributes(list);
}

// --- construtores inline extraídos do header (declarações ficam no .hpp) ---
SymbolAttributes::SymbolAttributes(std::vector<Attribute> attributes)
    : attributes_(std::move(attributes)) {}

SymbolAttributes::SymbolAttributes(std::initializer_list<Attribute> attributes)
    : attributes_(attributes) {}

}  // namespace symmath

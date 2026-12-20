// internal/atom_keys.hpp — conjuntos de átomos de um CanonPoly: dona única.
// Antes: o bloco collect -> small_sort(atom_key_less) -> unique -> find repetido em
// algebra/{polynomial,rational,simplify_detail}.cpp (ver docs/audit_duplicidade_unificacao.md, F10).
// Ordem léxica histórica preservada (atom_key_less ≡ < byte-a-byte das strings).
#pragma once

#include <algorithm>
#include <optional>
#include <vector>

#include "internal/atom_intern.hpp"
#include "internal/poly_canon.hpp"
#include "internal/small_sort.hpp"

namespace symmath::internal {

// Átomos distintos de poly, ordenados por atom_key_less.
inline std::vector<AtomId> sorted_unique_atoms(const CanonPoly& poly) {
  std::vector<AtomId> keys;
  for (const auto& [mono, coeff] : poly)
    for (const auto& [key, exp] : mono) keys.push_back(key);
  small_sort(keys.begin(), keys.end(),
             [](AtomId left, AtomId right) { return atom_key_less(left, right); });
  keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
  return keys;
}

// União ordenada e sem duplicatas dos átomos de lhs e rhs.
inline std::vector<AtomId> union_sorted_atoms(const CanonPoly& lhs, const CanonPoly& rhs) {
  std::vector<AtomId> keys = sorted_unique_atoms(lhs);
  const std::vector<AtomId> more = sorted_unique_atoms(rhs);
  keys.insert(keys.end(), more.begin(), more.end());
  small_sort(keys.begin(), keys.end(),
             [](AtomId left, AtomId right) { return atom_key_less(left, right); });
  keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
  return keys;
}

// Interseção ordenada dos átomos de lhs e rhs.
inline std::vector<AtomId> shared_atoms(const CanonPoly& lhs, const CanonPoly& rhs) {
  const std::vector<AtomId> right = sorted_unique_atoms(rhs);
  std::vector<AtomId> result;
  for (const AtomId key : sorted_unique_atoms(lhs))
    if (std::find(right.begin(), right.end(), key) != right.end()) result.push_back(key);
  return result;
}

// O único átomo comum a lhs e rhs; nullopt se houver zero ou mais de um candidato.
inline std::optional<AtomId> single_shared_atom(const CanonPoly& lhs, const CanonPoly& rhs) {
  const std::vector<AtomId> common = shared_atoms(lhs, rhs);
  return common.size() == 1 ? std::optional<AtomId>(common.front()) : std::nullopt;
}

}  // namespace symmath::internal

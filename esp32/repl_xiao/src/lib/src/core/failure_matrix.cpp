// Diagnostico da MATRIZ NORMATIVA de motivos (core/failure_matrix.hpp, [B1]).
//
// Este TU existe apenas para as faces de diagnostico: nome de familia, busca por literal e a
// tabela inteira como texto. Nenhum caminho matematico o referencia — em lib estatica o objeto
// so entra no link quando alguem o chama (regra 5 do bloco normativo do header), logo familias
// que nao usam tooling pagam zero bytes e zero ciclos.
#include "symmath/core/failure_matrix.hpp"

namespace symmath {

namespace {

constexpr const char* kFamilyNames[] = {"numeric", "algebra", "solver", "calculus", "linalg",
                                        "engine", "inequalities"};   // [DESIG-FASE1] append-only
// Amarra a tabela de nomes a FailureFamily::Count (E-02): familia nova sem nome
// aqui quebra a compilacao, em vez de cair silenciosamente em "?" em runtime.
static_assert(sizeof(kFamilyNames) / sizeof(kFamilyNames[0]) ==
                  static_cast<std::size_t>(FailureFamily::Count),
              "kFamilyNames deve ter uma entrada por familia real (FailureFamily::Count)");

}  // namespace

const char* failure_family_name(FailureFamily family) {
  const auto index = static_cast<std::size_t>(family);
  if (index >= sizeof(kFamilyNames) / sizeof(kFamilyNames[0])) return "?";
  return kFamilyNames[index];
}

const FailureMatrixEntry* failure_matrix_lookup(FailureDetail reason) {
  if (reason == FailureDetail::None) return nullptr;
  for (const FailureMatrixEntry& entry : kFailureMatrix)
    if (entry.reason == reason) return &entry;
  return nullptr;
}

const FailureMatrixEntry* failure_matrix_lookup(FailureFamily family, FailureKind kind) {
  for (const FailureMatrixEntry& entry : kFailureMatrix)
    if (entry.family == family && entry.kind == kind) return &entry;
  return nullptr;
}

const FailureMatrixEntry* failure_matrix_lookup(FailureFamily family, FailureKind kind,
                                                FailureDetail reason) {
  for (const FailureMatrixEntry& entry : kFailureMatrix)
    if (entry.family == family && entry.kind == kind && entry.reason == reason) return &entry;
  return nullptr;
}

}  // namespace symmath

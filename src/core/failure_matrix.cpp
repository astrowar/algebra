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

/**
 * @details Formata uma entrada da matriz como uma linha de texto.
 * @param entry Entrada formatada.
 * @return Linha familia, especie, motivo e produtor.
 * @note Acumula em std::string (sem buffer fixo): produtores longos nao sao
 * truncados silenciosamente, como acontecia no buffer de 256 bytes anterior.
 */
std::string line_of(const FailureMatrixEntry& entry) {
  std::string line;
  line += failure_family_name(entry.family);
  line += " | ";
  line += failure_kind_name(entry.kind);
  line += " | ";
  line += entry.reason != nullptr ? entry.reason : "(canal tipado)";
  line += " | ";
  line += entry.producer != nullptr ? entry.producer : "";
  return line;
}

}  // namespace

const char* failure_family_name(FailureFamily family) {
  const auto index = static_cast<std::size_t>(family);
  if (index >= sizeof(kFamilyNames) / sizeof(kFamilyNames[0])) return "?";
  return kFamilyNames[index];
}

const FailureMatrixEntry* failure_matrix_lookup(const char* reason) {
  if (reason == nullptr) return nullptr;
  for (const FailureMatrixEntry& entry : kFailureMatrix)
    if (entry.reason != nullptr && std::string(entry.reason) == reason) return &entry;
  return nullptr;
}

const FailureMatrixEntry* failure_matrix_lookup(FailureFamily family, FailureKind kind) {
  for (const FailureMatrixEntry& entry : kFailureMatrix)
    if (entry.family == family && entry.kind == kind) return &entry;
  return nullptr;
}

const FailureMatrixEntry* failure_matrix_lookup(FailureFamily family, FailureKind kind,
                                                const char* reason) {
  for (const FailureMatrixEntry& entry : kFailureMatrix) {
    if (entry.family != family || entry.kind != kind) continue;
    if (entry.reason == reason) return &entry;  // nullptr == nullptr: canal tipado
    if (entry.reason != nullptr && reason != nullptr && std::string(entry.reason) == reason)
      return &entry;
  }
  return nullptr;
}

std::string failure_matrix_as_text() {
  std::string out("family | kind | reason | producer\n");
  for_each_failure_matrix_entry([&out](const FailureMatrixEntry& entry) {
    out += line_of(entry);
    out += '\n';
  });
  return out;
}

}  // namespace symmath

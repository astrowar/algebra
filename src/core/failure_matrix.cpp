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

/**
 * @details Anexa texto a um cursor sem ultrapassar o fim do buffer.
 * @param cursor Cursor de escrita avançado.
 * @param end Fim do buffer.
 * @param text Texto a anexar.
 * @note Texto nulo é ignorado.
 */
void append(char*& cursor, const char* const end, const char* text) {
  if (text == nullptr) return;
  while (*text != '\0' && cursor < end) {
    *cursor = *text;
    ++cursor;
    ++text;
  }
}

/**
 * @details Formata uma entrada da matriz como uma linha de texto.
 * @param entry Entrada formatada.
 * @return Linha família, espécie, motivo e produtor.
 */
std::string line_of(const FailureMatrixEntry& entry) {
  char buffer[256];
  char* cursor = buffer;
  const char* const end = buffer + sizeof(buffer);
  append(cursor, end, failure_family_name(entry.family));
  append(cursor, end, " | ");
  append(cursor, end, failure_kind_name(entry.kind));
  append(cursor, end, " | ");
  append(cursor, end, entry.reason != nullptr ? entry.reason : "(canal tipado)");
  append(cursor, end, " | ");
  append(cursor, end, entry.producer);
  std::size_t used = static_cast<std::size_t>(cursor - buffer);
  return std::string(buffer, used);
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

std::string failure_matrix_as_text() {
  std::string out("family | kind | reason | producer\n");
  for_each_failure_matrix_entry([&out](const FailureMatrixEntry& entry) {
    out += line_of(entry);
    out += '\n';
  });
  return out;
}

}  // namespace symmath
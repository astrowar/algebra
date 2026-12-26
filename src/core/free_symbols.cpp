// Fachada pública de símbolos livres — delega à implementação única interna.
#include "symmath/core/free_symbols.hpp"

#include "internal/free_symbols.hpp"

namespace symmath {

// mentions_symbol/has_free_symbol já são definidos em src/internal/ast_args.cpp
// (mesma assinatura pública declarada aqui); esta TU só expõe free_symbols_of.
std::vector<Identifier> free_symbols_of(const Expression& expression) {
  return internal::free_symbols_of(expression);
}

}  // namespace symmath

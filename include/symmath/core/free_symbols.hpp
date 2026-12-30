// Análise de símbolos livres — fachada pública (docs/nodes_passo2.md §7/§8).
//
// Respeita variáveis ligadas de Lambda, Sum/Product, Integral e Series:
// ocorrências do ligante no corpo não são livres. A implementação única
// vive em src/internal (ast_args.cpp / free_symbols.hpp); esta fachada só
// delega, sem segunda implementação.
#pragma once
#include "symmath/core/api.hpp"
#include "symmath/core/fwd.hpp"  // so declaracoes: const Expression&
#include "symmath/core/identifier.hpp"  // vector<Identifier> de retorno

#include <vector>

namespace symmath {

/**
 * @details Testa se `symbol` ocorre livremente em `expression`.
 * @param expression Expressão examinada.
 * @param symbol Símbolo (nó Symbol) procurado.
 * @return true quando há ocorrência livre (constantes não casam).
 */
SYMMATH_API bool mentions_symbol(const Expression& expression, const Expression& symbol);

/**
 * @details Testa se `expression` contém algum símbolo livre.
 * @param expression Expressão examinada.
 * @return true quando algum Symbol não é capturado por um ligante.
 */
SYMMATH_API bool has_free_symbol(const Expression& expression);

/**
 * @details Coleta os símbolos livres, em ordem de primeira aparição.
 * @param expression Expressão examinada.
 * @return Identificadores livres, sem duplicatas.
 */
SYMMATH_API std::vector<Identifier> free_symbols_of(const Expression& expression);

}  // namespace symmath

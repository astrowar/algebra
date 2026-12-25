// Enderecamento de niveis — valor tipado, sem strings.
//
// Concentra a especificacao de "onde aplicar" usada por Map, Apply, replace_all,
// transform e rewrite. Antes cada modulo tinha sua propria nocao de nivel; agora ha
// um unico valor compartilhado, imutavel e comparavel estruturalmente.
#pragma once
#include "symmath/core/api.hpp"

namespace symmath {

struct LevelSpec {
  // -1 representa "todos os niveis" (Infinity do Wolfram).
  long long depth = -1;
  bool include_self = false;  // nivel 0 (o proprio no)
};

/**
 * @details Cria uma especificação de níveis para todos os níveis, excluindo a raiz.
 * @return LevelSpec com depth -1 e include_self falso.
 */
SYMMATH_API inline LevelSpec every_level() { return LevelSpec{-1, false}; }
/**
 * @details Cria uma especificação de níveis para todos os níveis, incluindo a raiz.
 * @return LevelSpec com depth -1 e include_self verdadeiro.
 */
SYMMATH_API inline LevelSpec including_root() { return LevelSpec{-1, true}; }
/**
 * @details Cria uma especificação de níveis para uma profundidade exata.
 * @param depth Profundidade endereçada; zero inclui a raiz.
 * @return LevelSpec na profundidade indicada.
 */
SYMMATH_API inline LevelSpec at_depth(long long depth) { return LevelSpec{depth, depth == 0}; }
/**
 * @details Cria uma especificação de níveis para o primeiro nível, excluindo a raiz.
 * @return LevelSpec com depth 1 e include_self falso.
 */
SYMMATH_API inline LevelSpec first_level() { return LevelSpec{1, false}; }  // padrao de Map

/**
 * @details Compara duas especificações de níveis estruturalmente.
 * @param left Primeira especificação.
 * @param right Segunda especificação.
 * @return true quando depth e include_self coincidem.
 */
SYMMATH_API bool level_spec_equal(const LevelSpec& left, const LevelSpec& right);

}  // namespace symmath

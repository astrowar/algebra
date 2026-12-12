// Operacoes estruturais — ESQUELETO (superfice apenas; tudo devolve a entrada).
#pragma once

#include <string>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/index.hpp"

namespace symmath {

Expression numerator(const Expression& expression);
Expression denominator(const Expression& expression);

// Extracao de partes. O endereco diz a especie de selecao (posicao, a partir do
// fim, All, intervalo); fora de alcance devolve Expression nula.
Expression part(const Expression& expression, const Index& index);
Expression first(const Expression& expression);
Expression last(const Expression& expression);

// Extração aninhada por caminho: part_path(e, {position(2), position(3)}).
Expression part_path(const Expression& expression, std::initializer_list<Index> indices);
long long length(const Expression& expression);

struct Replacement {
  Expression from;
  Expression to;
};

Expression substitute(const Expression& expression,
                      const std::initializer_list<Replacement>& replacements);
Expression substitute(const Expression& expression, const Expression& from,
                      const Expression& to);

Expression evaluate_numeric(const Expression& expression);
Expression evaluate_numeric(const Expression& expression, const Assumptions& assumptions);

}  // namespace symmath

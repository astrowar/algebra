// Operacoes estruturais — ESQUELETO (superfice apenas; tudo devolve a entrada).
#pragma once
#include "symmath/core/api.hpp"

#include <string>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/index.hpp"

namespace symmath {

SYMMATH_API Expression numerator(const Expression& expression);
SYMMATH_API Expression denominator(const Expression& expression);

// Extracao de partes. O endereco diz a especie de selecao (posicao, a partir do
// fim, All, intervalo); fora de alcance devolve Expression nula.
SYMMATH_API Expression part(const Expression& expression, const Index& index);
SYMMATH_API Expression first(const Expression& expression);
SYMMATH_API Expression last(const Expression& expression);

// Extração aninhada por caminho: part_path(e, {position(2), position(3)}).
SYMMATH_API Expression part_path(const Expression& expression, std::initializer_list<Index> indices);
SYMMATH_API long long length(const Expression& expression);

struct Replacement {
  Expression from;
  Expression to;
};

SYMMATH_API Expression substitute(const Expression& expression,
                      const std::initializer_list<Replacement>& replacements);
// Ponte SOLVE→substitute (auditoria cross-domain gr-X03): ligações chegam como
// vector<vector<Replacement>> de SolutionSet; sem esta sobrecarga o consumidor era obrigado a
// reconstruir initializer_list na mão, exatamente onde o header de solve.hpp promete
// "ligações aplicáveis direto em substitute()".
SYMMATH_API Expression substitute(const Expression& expression,
                      const std::vector<Replacement>& replacements);
SYMMATH_API Expression substitute(const Expression& expression, const Expression& from,
                      const Expression& to);

SYMMATH_API Expression evaluate_numeric(const Expression& expression);
SYMMATH_API Expression evaluate_numeric(const Expression& expression, const Assumptions& assumptions);

}  // namespace symmath

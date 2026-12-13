// Operacoes estruturais — ESQUELETO (superfice apenas; tudo devolve a entrada).
#pragma once
#include "symmath/core/api.hpp"

#include <string>
#include <vector>

#include "symmath/algebra/rational.hpp"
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

// [DEC-05 fase 1 / COR-05] Consumidores receptivos aguas abajo (canal duplo):
// estas sobrecargas ACEIPTAN GuardedExpression, CONSUMEN sus condiciones internamente
// antes de operar y REPROPAGAN la restriccion en la salida:
//   * cada hypothesis se transporta por el MISMO reemplazo (Nonzero(x-1) con x->y
//     llega como Nonzero(y-1));
//   * si un punto reemplazado cae DENTRO del dominio vetado (Nonzero colapsa a
//     Nonzero(0), p.ej. sustituir x=1 bajo Nonzero(x-1)) el resultado es AUSENCIA
//     explicita: GuardedExpression{Expression(), Assumptions()};
//   * los denominadores nuevos que introduce la sustitucion (x -> 1/y) se registran
//     como Nonzero adicionales.
// La condicion NO se descarta: quien entra con dominio sale con dominio.
SYMMATH_API GuardedExpression substitute(const GuardedExpression& guarded,
                             const std::initializer_list<Replacement>& replacements);
SYMMATH_API GuardedExpression substitute(const GuardedExpression& guarded,
                             const std::vector<Replacement>& replacements);
SYMMATH_API GuardedExpression substitute(const GuardedExpression& guarded,
                             const Expression& from, const Expression& to);

SYMMATH_API Expression evaluate_numeric(const Expression& expression);
SYMMATH_API Expression evaluate_numeric(const Expression& expression, const Assumptions& assumptions);

}  // namespace symmath

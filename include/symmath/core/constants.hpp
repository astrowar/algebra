// Constantes matematicas — ESQUELETO. Identidade tipada, sem valor numerico:
// pi/e/I sao simbolos constantes cuja avaliacao pertence ao Numeric module.
#pragma once
#include "symmath/core/api.hpp"

#include <string_view>

#include "symmath/core/expression.hpp"

namespace symmath {

/// π como nó Constant (identidade tipada; o VALOR pertence ao caminho numérico opt-in).
/// Ex.: `sin(pi())` permanece a árvore — nada é avaliado no núcleo exato.
SYMMATH_API inline Expression pi() { return constant("pi"); }
/// e (base do logaritmo natural), mesma disciplina de pi().
SYMMATH_API inline Expression euler() { return constant("e"); }
/// I = √-1 como Constant (identidade canônica "I"; o símbolo livre "i" é índice comum);
/// aritmética fechada em Q(i) vive em algebra/complex.hpp.
SYMMATH_API inline Expression imaginary_unit() { return constant("I"); }

/// True quando o nó é Constant com exatamente este nome textual.
/// É consulta diagnóstica/estrutura: não compara por dump semântico — o nome é parte da identidade.
/// Ex.: `is_constant_named(pi(), "pi")` é true; `is_constant_named(euler(), "pi")` é false.
SYMMATH_API bool is_constant_named(const Expression& expression, std::string_view name);

}  // namespace symmath

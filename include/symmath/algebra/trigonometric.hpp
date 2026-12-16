// Transformacoes trigonometricas e de potencias REAIS (lote transcendentes):
// trig_expand/trig_reduce/trig_to_exp alimentados pelo motor interno de identidades
// (tan == sin/cos, reduções angulares, valores especiais); function_expand segue fiel
// à identidade por decisão declarada. Ausência honesta: fora da família coberta as
// funções devolvem a entrada intacta — nunca identidade "quase certa".
#pragma once
#include "symmath/core/api.hpp"

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

/// Reescreve produtos/potências trigonométricos em somas lineares dos mesmos ângulos
/// (análogo de TrigExpand; tan reconhecido via sin/cos pelo motor de identidades).
/// Ex.: `trig_expand(sin(x)*cos(x))` usa identidade de argumento duplo quando coberta.
SYMMATH_API Expression trig_expand(const Expression& expression);
/// Fatoração de combinações trigonométricas (família análoga a Factor para formas trig).
/// Ausência honesta: fora da família, identidade.
SYMMATH_API Expression trig_factor(const Expression& expression);
/// Redução de potências/argumentos duplos na direção inversa de trig_expand
/// (análogo de TrigReduce).
SYMMATH_API Expression trig_reduce(const Expression& expression);

/// Converte formas trigonométricas em exponenciais complexas (análogo de TrigToExp).
/// Ausência honesta: o que não é trig permanece intacto.
SYMMATH_API Expression trig_to_exp(const Expression& expression);
/// Direção inversa: exponenciais de volta a trigonométricas (análogo de ExpToTrig).
SYMMATH_API Expression exp_to_trig(const Expression& expression);

/// STUB FIEL DECLARADO: devolve a própria entrada (contrato de identidade do README).
/// Existe para que chamadas futuras não mudem de assinatura; operation_is_stub(FunctionExpand)
/// reporta o estado real em runtime.
SYMMATH_API Expression function_expand(const Expression& expression);

// power_expand exige hipoteses adequadas ou allow_conditional explicito:
// (x*y)^p -> x^p * y^p nao vale em todo dominio.
SYMMATH_API Expression power_expand(const Expression& expression, const Assumptions& assumptions);
SYMMATH_API Expression power_expand(const Expression& expression, bool allow_conditional = false);

}  // namespace symmath

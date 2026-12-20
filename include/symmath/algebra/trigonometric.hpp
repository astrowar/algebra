// Transformacoes trigonometricas e de potencias REAIS (lote transcendentes):
// trig_expand/trig_reduce/trig_to_exp alimentados pelo motor interno de identidades
// (tan == sin/cos, reduções angulares, valores especiais); function_expand segue fiel
// à identidade por decisão declarada. Ausência honesta: fora da família coberta as
// funções devolvem a entrada intacta — nunca identidade "quase certa".
//
// [B4] CANAL DE RECUSA ESTRUTURADA: apenas `trig_factor_report` nasce nesta familia, por criterio
// registrado (evita superficie sem informacao): suas ausencias internas JA existem como sitios
// nomeaveis (`trig_factor_form` devolve nullopt em cada um), enquanto trig_expand/trig_reduce/
// trig_to_exp/exp_to_trig/function_expand/power_expand so devolvem IDENTIDADE classe-L legitima —
// para eles uma irma report seria sempre `failure == None`, ou seja, ruido. Onde ha recusa real,
// ha report; onde so ha identidade, a face pura ja diz tudo (norma A1 de core/failure.hpp +
// tabula normativa core/failure_matrix.hpp).
#pragma once
#include "symmath/core/api.hpp"

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"

namespace symmath {

/// Reescreve produtos/potências trigonométricos em somas lineares dos mesmos ângulos
/// (análogo de TrigExpand; tan reconhecido via sin/cos pelo motor de identidades).
/// Ex.: `trig_expand(sin(x)*cos(x))` usa identidade de argumento duplo quando coberta.
SYMMATH_API Expression trig_expand(const Expression& expression);
/// Fatoração de combinações trigonométricas (família análoga a Factor para formas trig).
/// Ausência honesta: fora da família, identidade.
SYMMATH_API Expression trig_factor(const Expression& expression);
/// [B4] Canal adjunto de recusa ESTRUTURADA (DES12-F / norma A1). Sitios nomeados — todos ja
/// existem internamente como `std::nullopt` do pipeline; nada novo é calculado:
///   InvalidArgument "outside_trig_family"       — nenhuma superfície trigonométrica na árvore;
///   InvalidArgument "outside_polynomial_domain" — canonicalização falhou ou o polinômio sobre
///                                                 átomos trigonométricos resulta em zero;
///   ResourceLimit   "scan_interrupted_by_budget"— varredura de fatoração cortou pelo orçamento.
/// Sem recusa: `failed() == false` e `.expression` é EXATAMENTE o retorno de `trig_factor` —
/// inclusive quando não há peças a montar (conteúdo unitário => identidade legítima classe-L, None).
SYMMATH_API FrontierReport trig_factor_report(const Expression& expression);
/// Redução de potências/argumentos duplos na direção inversa de trig_expand
/// (análogo de TrigReduce).
SYMMATH_API Expression trig_reduce(const Expression& expression);

/// Converte formas trigonométricas em exponenciais complexas (análogo de TrigToExp).
/// Ausência honesta: o que não é trig permanece intacto.
SYMMATH_API Expression trig_to_exp(const Expression& expression);
/// Direção inversa: exponenciais de volta a trigonométricas (análogo de ExpToTrig).
SYMMATH_API Expression exp_to_trig(const Expression& expression);

/// Expande a superfície trigonométrica (ângulos compostos) e distribui sobre a forma
/// resultante via expand(). Formas sem superfície trigonométrica — e especiais como
/// gamma — permanecem fiéis (identidade). operation_is_stub(FunctionExpand) é diagnóstico
/// de build, não descrição desta face.
SYMMATH_API Expression function_expand(const Expression& expression);

// power_expand exige hipoteses adequadas ou allow_conditional explicito:
// (x*y)^p -> x^p * y^p nao vale em todo dominio.
SYMMATH_API Expression power_expand(const Expression& expression, const Assumptions& assumptions);
// allow_conditional=true reusa a MESMA guarda demonstrável da variante com Assumptions
// (sem hipóteses nenhuma guarda existe, logo hoje não há diferença de comportamento
// entre allow_conditional=true e Assumptions{}; não há canal público de warning).

}  // namespace symmath

// Positividade provada por leitura estrutural — DONO ÚNICO do núcleo comum
// (R3 / SC-45, decisão do dono 2026-12-25).
//
// Contrato forte adotado por AMBOS os consumidores:
//   * racional estrito > 0;
//   * constantes pi/e (positivas por definição);
//   * Pow de base provadamente positiva com expoente RACIONAL qualquer
//     (positivo, negativo ou zero: base > 0 elevada a expoente racional
//     qualquer continua > 0 em R — o contrato conservador antigo de
//     `format` exigia expoente > 0 e recusava 2^(-1), pi^(-1/2), ...);
//   * Mul cujos fatores são todos provadamente positivos.
// Símbolos e funções de sinal desconhecido retornam false (D28: não inventa
// forma). O canal de limite adiciona `exp(u)` sobre este núcleo (ver
// limit_detail.cpp): lá a positividade é usada para auditoria de domínio
// (Log/Pow), não para apresentação. A impressão (`format`) NÃO adiciona
// `exp(u)`: o colapso de `-1` no dump só vale para o núcleo acima, decisão
// de apresentação registrada — a divergência restante é deliberada e
// localizada, não mais duas cópias do mesmo predicado com contratos
// divergentes em silêncio.
#pragma once

#include "internal/ast_args.hpp"
#include "symmath/core/constants.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

/**
 * @details Testa se uma expressão é provadamente positiva por leitura estrutural.
 * @return Verdadeiro para racionais estritamente positivos, π/e, potências racionais de bases provadamente positivas e produtos de fatores provadamente positivos; falso para símbolos e formas de sinal desconhecido.
 */
inline bool provably_positive_core(const Expression& expr) {
  if (const auto rat = expr.try_rational()) return rat->sign() > 0;
  if (expr.type() == identity_of(AtomicNodeType::Constant))
    return is_constant_named(expr, "pi") || is_constant_named(expr, "e");
  if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
    return ast_arg_at(expr, 1).try_rational().has_value() &&
           provably_positive_core(ast_arg_at(expr, 0));
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Mul)) {
    if (ast_arg_count(expr) == 0) return false;
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
      if (!provably_positive_core(ast_arg_at(expr, i))) return false;
    return true;
  }
  return false;
}

}  // namespace symmath

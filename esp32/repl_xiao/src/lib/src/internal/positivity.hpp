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
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expr.type().family) {
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expr.type().subtype)) {
        case AtomicNodeType::Constant:
          return is_constant_named(expr, "pi") || is_constant_named(expr, "e");
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expr.type().subtype)) {
        case AlgebraicNodeType::Pow:
          if (ast_arg_count(expr) == 2)
            return ast_arg_at(expr, 1).try_rational().has_value() &&
                   provably_positive_core(ast_arg_at(expr, 0));
          break;
        case AlgebraicNodeType::Mul: {
          if (ast_arg_count(expr) == 0) return false;
          for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
            if (!provably_positive_core(ast_arg_at(expr, i))) return false;
          return true;
        }
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expr.type().subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Complex:
        case NumericNodeType::Approximate:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expr.type().subtype)) {
        case FunctionalNodeType::Fn:
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expr.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(expr.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(expr.type().subtype)) {
        case CalculusNodeType::Derivative:
        case CalculusNodeType::Integral:
        case CalculusNodeType::Limit:
        case CalculusNodeType::Sum:
        case CalculusNodeType::Product:
        case CalculusNodeType::Series:
        case CalculusNodeType::Count: break;
      }
      break;
    case NodeFamily::LinearAlgebra:
      switch (static_cast<LinearAlgebraNodeType>(expr.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(expr.type().subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  return false;
}

}  // namespace symmath

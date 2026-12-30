// ast_args.cpp — definições extraídas do header correspondente
// (corpos inline movidos para .cpp; o header guarda só declarações).
#include <cstddef>
#include <optional>
#include <vector>
#include "internal/ast_args.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

/**
 * @details Conta os operandos diretos de uma expressão.
 * @return Número de operandos diretos; 0 para uma expressão nula.
 */
/**
 * @details Testa se uma expressão é o literal numérico inteiro indicado.
 * @param value Valor inteiro esperado.
 * @return Verdadeiro quando a expressão é estruturalmente igual a number(value).
 */
bool is_number(const Expression& expr, long long value) {
  return expr_equal(expr, number(value));
}

/**
 * @details Devolve a negação estrutural da expressão.
 * @return Expressão negada (-1·expr).
 */
Expression negated(const Expression& expr) { return -expr; }

/**
 * @details Testa se uma expressão é um termo real finito fechado.
 * @return Verdadeiro para racionais, π/e e combinações Add/Mul/Pow de expoente racional não negativo deles; falso para I, Fn, símbolos e potências negativas.
 */
bool is_finite_real_term(const Expression& expr) {
  if (expr.try_rational()) return true;
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expr.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expr.type().subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Complex:
        case NumericNodeType::Approximate:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:
        case NumericNodeType::Count: break;
      }
      break;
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
        case AlgebraicNodeType::Add: {

    for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
      if (!is_finite_real_term(ast_arg_at(expr, i))) return false;
    return true;
        }
        case AlgebraicNodeType::Mul: {

    for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
      if (!is_finite_real_term(ast_arg_at(expr, i))) return false;
    return true;
        }
        case AlgebraicNodeType::Pow: {

    const auto exp = ast_arg_at(expr, 1).try_rational();
    if (!exp || exp->sign() < 0) return false;
    const Expression base = ast_arg_at(expr, 0);
    if (const auto b = base.try_rational()) {
      if (exp->is_integer()) return !exp->is_zero() || !b->is_zero();  // 0^0 indeterminado
      return !b->is_negative();   // expoente fracionario exige base >= 0 (senão é imaginario)
    }
    if (is_constant_named(base, "pi") || is_constant_named(base, "e")) return true;  // > 0
    if (exp->is_zero()) return false;   // base não-literal ^0: conservador
    // REVIEW(defect)[confirmed]: Pow(Add(pi,-4), 1/2) (base composta negativa, expoente fracionario) -> is_finite_real_term true; expected false (potencia imaginaria, nao real finita).
    return is_finite_real_term(base);
        }
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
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
        case LinearAlgebraNodeType::Tensor:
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
    case NodeFamily::Quantum:
      switch (static_cast<QuantumNodeType>(expr.type().subtype)) {
        case QuantumNodeType::Commutator:
        case QuantumNodeType::AntiCommutator:
        case QuantumNodeType::Adjoint:
        case QuantumNodeType::TensorProduct:
        case QuantumNodeType::Count: break;
      }
      break;
    case NodeFamily::Count: break;
  }
  return false;
}

/**
 * @details Determina o sinal (-1, 0 ou +1) de um termo finito real.
 * @return Sinal do termo, ou std::nullopt quando indeterminável (por exemplo, Add).
 * @note Pré-condição: is_finite_real_term(expr).
 */
std::optional<int> finite_real_sign(const Expression& expr) {
  if (const auto literal = expr.try_rational()) return literal->sign();
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expr.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expr.type().subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Complex:
        case NumericNodeType::Approximate:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expr.type().subtype)) {
        case AtomicNodeType::Constant: return 1;   // pi/e > 0 (is_finite_real_term garantiu)
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expr.type().subtype)) {
        case AlgebraicNodeType::Add: return std::nullopt;   // Add: sinal não decidível localmente
        case AlgebraicNodeType::Mul: {

    int sign = 1;
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const auto s = finite_real_sign(ast_arg_at(expr, i));
      if (!s) return std::nullopt;
      if (*s == 0) return 0;
      sign *= *s;
    }
    return sign;
        }
        case AlgebraicNodeType::Pow: {

    const auto exp = ast_arg_at(expr, 1).try_rational();
    if (!exp) return std::nullopt;
    const Expression base = ast_arg_at(expr, 0);
    if (exp->is_integer()) {
      if (!base.try_rational() && !is_constant_named(base, "pi") && !is_constant_named(base, "e"))
        return std::nullopt;
      const int bs = base.try_rational() ? base.try_rational()->sign() : 1;
      if (bs == 0) return 0;
      if (!exp->numerator().fits_long_long()) return std::nullopt;   // paridade indecidível
      if (exp->numerator().to_long_long() % 2 == 0) return 1;       // par: positivo
      return bs;
    }
    // Expoente fracionario: base >= 0 garantido por is_finite_real_term.
    const auto b = base.try_rational();
    if (b && b->is_zero()) return 0;
    // REVIEW(defect)[confirmed]: Pow(Add(pi,-4), 1/2) (base nao-racional negativa) -> finite_real_sign 1; expected nullopt (premissas acima nao excluem base negativa composta).
    return 1;
        }
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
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
        case LinearAlgebraNodeType::Tensor:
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
    case NodeFamily::Quantum:
      switch (static_cast<QuantumNodeType>(expr.type().subtype)) {
        case QuantumNodeType::Commutator:
        case QuantumNodeType::AntiCommutator:
        case QuantumNodeType::Adjoint:
        case QuantumNodeType::TensorProduct:
        case QuantumNodeType::Count: break;
      }
      break;
    case NodeFamily::Count: break;
  }
  return std::nullopt;   // Add e demais: sinal não decidível localmente
}

/**
 * @details Decide se uma soma de termos já dobrados é um infinito real estendido.
 * @param terms Termos já dobrados.
 * @return ±∞ quando há infinito de um único sinal e todos os demais termos são finitos reais; std::nullopt em caso de ausência de infinito, sinais mistos ou termo não finito.
 */
std::optional<Expression> extended_sum_value(const std::vector<Expression>& terms) {
  bool has_pos = false, has_neg = false;
  for (const Expression& term : terms) {
    if (is_extended(term)) {
      // REVIEW(defect)[confirmed]: extended_sum_value({complex_infinity(), 1}) -> +infinity; expected nullopt/complex_infinity (ComplexInfinity e Indeterminate caem no else como +infinity).
      if (extended_kind_of(term) == ExtendedKind::NegInfinity) has_neg = true;
      else has_pos = true;
      continue;
    }
    if (!is_finite_real_term(term)) return std::nullopt;
  }
  if (has_pos && !has_neg) return positive_infinity();
  if (has_neg && !has_pos) return negative_infinity();
  return std::nullopt;
}

/**
 * @details Decide se um produto de fatores já dobrados é um infinito real estendido.
 * @param factors Fatores já dobrados.
 * @return ±∞ pelo sinal de um fator finito real não nulo combinado à paridade dos fatores -∞; std::nullopt em caso de ausência de infinito, fator zero ou sinal indecidível.
 */
std::optional<Expression> extended_product_value(const std::vector<Expression>& factors) {
  int finite_sign = 1;
  int negative_infinities = 0;
  bool saw_infinity = false;
  for (const Expression& factor : factors) {
    if (is_extended(factor)) {
      saw_infinity = true;
      // REVIEW(defect)[confirmed]: extended_product_value({indeterminate(), 2}) -> +infinity; expected nullopt (ComplexInfinity/Indeterminate tratados como +infinity, so NegInfinity alterna o sinal).
      if (extended_kind_of(factor) == ExtendedKind::NegInfinity) ++negative_infinities;
      continue;
    }
    const auto s = is_finite_real_term(factor) ? finite_real_sign(factor) : std::nullopt;
    if (!s || *s == 0) return std::nullopt;
    finite_sign *= *s;
  }
  if (!saw_infinity) return std::nullopt;
  const bool negative = (finite_sign < 0) != (negative_infinities % 2 == 1);
  return negative ? negative_infinity() : positive_infinity();
}

/**
 * @details Testa se uma expressão contém o alvo em qualquer profundidade.
 * @param needle Alvo buscado por igualdade estrutural em qualquer nó.
 * @return Verdadeiro quando algum nó é estruturalmente igual a `needle`.
 */
bool mentions(const Expression& expr, const Expression& needle) {
  if (expr_equal(expr, needle)) return true;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    if (mentions(ast_arg_at(expr, i), needle)) return true;
  return false;
}

/**
 * @details Testa se uma expressão contém o símbolo indicado em qualquer profundidade.
 * @param symbol Símbolo buscado por identidade.
 * @return Verdadeiro quando algum nó Symbol tem a identidade de `symbol` (constantes não casam).
 */
namespace {
bool identifier_in(const std::vector<Identifier>& ids, const Identifier& id) {
  for (const Identifier& known : ids)
    if (known == id) return true;
  return false;
}
// Binder de Sum/Product/Integral/Series: devolve o símbolo ligado e os
// índices de filhos livres (limites/ponto de expansão). std::nullopt se o
// nó não é binder ou o ligante não é Symbol.
struct BinderInfo {
  Expression binder;
  std::vector<std::size_t> free_slots;
};

std::optional<BinderInfo> binder_of(const Expression& expr) {
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expr.type().family) {
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(expr.type().subtype)) {
        case CalculusNodeType::Sum:
        case CalculusNodeType::Product:
          if (ast_arg_count(expr) == 2 && is_list(ast_arg_at(expr, 1)) &&
              ast_arg_count(ast_arg_at(expr, 1)) == 3) {
            const Expression binder = ast_arg_at(ast_arg_at(expr, 1), 0);
            if (binder.type() != identity_of(AtomicNodeType::Symbol)) return std::nullopt;
            return BinderInfo{binder, {1, 1, 1, 2}};  // slots codificados abaixo por (filho, subslot)
          }
          break;
        case CalculusNodeType::Integral:
          if (ast_arg_count(expr) == 2 || ast_arg_count(expr) == 4) {
            const Expression binder = ast_arg_at(expr, 1);
            if (binder.type() != identity_of(AtomicNodeType::Symbol)) return std::nullopt;
            return BinderInfo{binder, {2, 3}};  // limites (só no definido) são livres; corpo é o slot 0
          }
          break;
        case CalculusNodeType::Series:
          if (ast_arg_count(expr) == 4) {
            const Expression binder = ast_arg_at(expr, 1);
            if (binder.type() != identity_of(AtomicNodeType::Symbol)) return std::nullopt;
            return BinderInfo{binder, {2, 3}};  // ponto de expansão e ordem são livres; corpo é o slot 0
          }
          break;
        case CalculusNodeType::Limit:
          if (ast_arg_count(expr) == 2) {
            const Expression binder = ast_arg_at(expr, 1);
            if (binder.type() != identity_of(AtomicNodeType::Symbol)) return std::nullopt;
            return BinderInfo{binder, {}};  // (corpo, variável): sem filhos livres
          }
          break;
        case CalculusNodeType::Derivative:
        case CalculusNodeType::Count: break;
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
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expr.type().subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant:
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expr.type().subtype)) {
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::Mul:
        case AlgebraicNodeType::Pow:
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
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
  return std::nullopt;
}
bool mentions_symbol_bound(const Expression& expr, const Expression& symbol,
                           const std::vector<Identifier>& bound) {
  if (expr.is_null()) return false;
  if (is_kind(expr.type(), AlgebraicNodeType::RootOf)) return false;  // polinômio opaco (dummy ligada)
  if (expr.type() == identity_of(AtomicNodeType::Symbol))
    return expr.symbol_identity() == symbol.symbol_identity() &&
           !identifier_in(bound, expr.symbol_identity());
  if (is_kind(expr.type(), FunctionalNodeType::Lambda) && ast_arg_count(expr) > 0) {
    std::vector<Identifier> inner = bound;
    for (std::size_t i = 0; i + 1 < ast_arg_count(expr); ++i)
      if (ast_arg_at(expr, i).type() == identity_of(AtomicNodeType::Symbol))
        inner.push_back(ast_arg_at(expr, i).symbol_identity());
    return mentions_symbol_bound(ast_arg_at(expr, ast_arg_count(expr) - 1), symbol, inner);
  }
  if (const auto binding = binder_of(expr); binding) {
    const Expression& binder = binding->binder;
    std::vector<Identifier> inner = bound;
    inner.push_back(binder.symbol_identity());
    if (binder.symbol_identity() == symbol.symbol_identity()) {
      // O alvo é o ligante: só os filhos livres contam.
      if (is_any_of(expr.type(), CalculusNodeType::Sum, CalculusNodeType::Product)) {
        for (std::size_t sub : {1u, 2u})
          if (mentions_symbol_bound(ast_arg_at(ast_arg_at(expr, 1), sub), symbol, bound)) return true;
      } else {
        for (std::size_t slot : binding->free_slots)
          if (slot < ast_arg_count(expr) &&
              mentions_symbol_bound(ast_arg_at(expr, slot), symbol, bound))
            return true;
      }
      return false;
    }
    if (mentions_symbol_bound(ast_arg_at(expr, 0), symbol, inner)) return true;
    if (is_any_of(expr.type(), CalculusNodeType::Sum, CalculusNodeType::Product)) {
      for (std::size_t sub : {1u, 2u})
        if (mentions_symbol_bound(ast_arg_at(ast_arg_at(expr, 1), sub), symbol, bound)) return true;
    } else {
      for (std::size_t slot : binding->free_slots)
        if (slot < ast_arg_count(expr) && mentions_symbol_bound(ast_arg_at(expr, slot), symbol, bound))
          return true;
    }
    return false;
  }
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    if (mentions_symbol_bound(ast_arg_at(expr, i), symbol, bound)) return true;
  return false;
}
bool has_free_symbol_bound(const Expression& expr, const std::vector<Identifier>& bound) {
  if (expr.is_null()) return false;
  if (is_kind(expr.type(), AlgebraicNodeType::RootOf)) return false;  // polinômio opaco (dummy ligada)
  if (expr.type() == identity_of(AtomicNodeType::Symbol))
    return !identifier_in(bound, expr.symbol_identity());
  if (is_kind(expr.type(), FunctionalNodeType::Lambda) && ast_arg_count(expr) > 0) {
    std::vector<Identifier> inner = bound;
    for (std::size_t i = 0; i + 1 < ast_arg_count(expr); ++i)
      if (ast_arg_at(expr, i).type() == identity_of(AtomicNodeType::Symbol))
        inner.push_back(ast_arg_at(expr, i).symbol_identity());
    return has_free_symbol_bound(ast_arg_at(expr, ast_arg_count(expr) - 1), inner);
  }
  if (const auto binding = binder_of(expr); binding) {
    const Expression& binder = binding->binder;
    std::vector<Identifier> inner = bound;
    inner.push_back(binder.symbol_identity());
    if (has_free_symbol_bound(ast_arg_at(expr, 0), inner)) return true;
    if (is_any_of(expr.type(), CalculusNodeType::Sum, CalculusNodeType::Product)) {
      for (std::size_t sub : {1u, 2u})
        if (has_free_symbol_bound(ast_arg_at(ast_arg_at(expr, 1), sub), bound)) return true;
    } else {
      for (std::size_t slot : binding->free_slots)
        if (slot < ast_arg_count(expr) && has_free_symbol_bound(ast_arg_at(expr, slot), bound))
          return true;
    }
    return false;
  }
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    if (has_free_symbol_bound(ast_arg_at(expr, i), bound)) return true;
  return false;
}
}  // namespace

bool mentions_symbol(const Expression& expr, const Expression& symbol) {
  return mentions_symbol_bound(expr, symbol, {});
}

/**
 * @details Testa se uma expressão contém algum símbolo livre.
 * @return Verdadeiro quando algum nó é Symbol, em qualquer profundidade.
 */
bool has_free_symbol(const Expression& expr) { return has_free_symbol_bound(expr, {}); }

/**
 * @details Testa se uma expressão contém algum nó de função, em qualquer profundidade.
 * @return Verdadeiro quando algum nó é Fn.
 */
bool has_fn_node(const Expression& expr) {
  if (expr.type() == identity_of(FunctionalNodeType::Fn)) return true;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    if (has_fn_node(ast_arg_at(expr, i))) return true;
  return false;
}

/**
 * @details Testa se uma expressão contém algum resíduo O(...), em qualquer profundidade.
 * @return Verdadeiro quando algum nó é Fn com FnKind::BigO.
 */
bool contains_residual(const Expression& expr) {
  if (expr.is_null()) return false;
  if (expr.type() == identity_of(FunctionalNodeType::Fn) && expr.fn_kind() == FnKind::BigO) return true;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    if (contains_residual(ast_arg_at(expr, i))) return true;
  return false;
}

}  // namespace symmath

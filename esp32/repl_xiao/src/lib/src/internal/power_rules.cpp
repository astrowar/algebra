// power_rules.cpp — ver power_rules.hpp.
#include "internal/power_rules.hpp"

#include "internal/ast_args.hpp"
#include "internal/special_values.hpp"   // extended_pow_value (tabela única de (±∞)^k)

#include "symmath/core/constants.hpp"

#include <vector>

namespace symmath {
namespace {

/**
 * @details Calcula i elevado a um expoente inteiro pelo ciclo de ordem 4.
 * @param exponent Expoente inteiro (sinal livre).
 * @return i^exponent reduzido a 1, i, -1 ou -i.
 */
Expression power_of_i(long long exponent) {
  long long cycle = exponent % 4;
  if (cycle < 0) cycle += 4;
  
  switch (cycle) {
    case 0: return number(1);
    case 1: return imaginary_unit();
    case 2: return number(-1);
    
    default: return make_mul({number(-1), imaginary_unit()});
  }
}

}  // namespace

/**
 * @details Devolve uma candidata para potências de 1, de i ou produtos com fatores i.
 * @param base Nó Pow ou Mul a avaliar.
 * @return Candidata dobrada, ou std::nullopt fora dessas formas.
 */
std::optional<Expression> power_candidate(const Expression& base) {
  // 1^r -> 1 para qualquer expoente (inclusive simbólico); i^n cíclico (i é unidade
  // imaginária por definição): Pow(i, inteiro) e produtos com fatores i.
  // Switch por família -> subtipo (Pow e Mul), cobrindo todos os itens de cada família.
  switch (base.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(base.type().subtype)) {
        case NumericNodeType::Rational: break;
        case NumericNodeType::Complex: break;
        case NumericNodeType::Approximate: break;
        case NumericNodeType::Extended: break;
        case NumericNodeType::SpecialFunction: break;
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(base.type().subtype)) {
        case AtomicNodeType::Symbol: break;
        case AtomicNodeType::Constant: break;
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(base.type().subtype)) {
        case AlgebraicNodeType::Add: break;
        case AlgebraicNodeType::Mul: {

    std::vector<Expression> factors;
    for (std::size_t i = 0; i < ast_arg_count(base); ++i) {
      const Expression f = ast_arg_at(base, i);
      if (f.type() == identity_of(AlgebraicNodeType::Mul)) {
        for (std::size_t j = 0; j < ast_arg_count(f); ++j) factors.push_back(ast_arg_at(f, j));
      } else {
        factors.push_back(f);
      }
    }
    std::vector<Expression> others;
    long long i_count = 0;
    for (const Expression& factor : factors) {
      if (is_constant_named(factor, "I")) ++i_count;
      else others.push_back(factor);
    }
    // i_count == 1 sem mudança: só vale a pena reconstruir se i_count >= 2.
    if (i_count >= 2) {
      // cycle == 0 (i^4k = 1): nenhum fator — identidade some.
      if (i_count % 4 != 0) others.push_back(power_of_i(i_count));
      if (others.empty()) return number(1);
      return others.size() == 1 ? others.front() : make_mul(others);
    }
        }
          break;
        case AlgebraicNodeType::Pow: {

    // Base estendida: delega à tabela ÚNICA extended_pow_value (mesma de fold_pow).
    if (is_extended(ast_arg_at(base, 0)) && ast_arg_at(base, 1).try_rational())
      return extended_pow_value(extended_kind_of(ast_arg_at(base, 0)),
                                ast_arg_at(base, 1).rational_value());
    // a^0 -> 1 para expoente literal zero e base não-literal-zero (convenção CAS;
    // 0^0 permanece intacto). Base estendida já foi tratada acima.
    if (const auto exp_zero = ast_arg_at(base, 1).try_rational();
        exp_zero && exp_zero->is_zero()) {
      const auto base_rat = ast_arg_at(base, 0).try_rational();
      // Complex(0,0)^0 também é 0^0: try_rational() não enxerga o Complex, logo a
      // guarda só racional publicava 1 — mesmo DEC-13 do 0 racional (complex_expand).
      bool zero_complex = false;
      if (is_complex_number(ast_arg_at(base, 0)) && ast_arg_count(ast_arg_at(base, 0)) == 2) {
        const auto re = ast_arg_at(ast_arg_at(base, 0), 0).try_rational();
        const auto im = ast_arg_at(ast_arg_at(base, 0), 1).try_rational();
        zero_complex = re && im && re->is_zero() && im->is_zero();
      }
      if (!base_rat && !zero_complex) return number(1);
      if (base_rat && !base_rat->is_zero()) return number(1);
    }
    const auto base_rat = ast_arg_at(base, 0).try_rational();
    // [SHC-108/111 / BUG-22] 0^a = 0 para a RACIONAL > 0 (incondicional, qualquer ramo) e
    // para a finito real provavelmente positivo (mesma regra de fold_pow). Expoente racional
    // <= 0 NÃO folda: 0^0 é DEC-13 (recusado em toda parte) e 0^-n segue ausência honesta.
    if (base_rat && base_rat->is_zero()) {
      if (const auto exp_rat = ast_arg_at(base, 1).try_rational()) {
        if (exp_rat->sign() > 0) return number(0);
      } else if (const auto sign = is_finite_real_term(ast_arg_at(base, 1))
                                    ? finite_real_sign(ast_arg_at(base, 1))
                                    : std::nullopt) {
        if (*sign > 0) return number(0);
      }
    }
    if (base_rat && base_rat->is_one()) return number(1);
    if (is_constant_named(ast_arg_at(base, 0), "I") && ast_arg_at(base, 1).try_rational()) {
      const Rational exponent = ast_arg_at(base, 1).rational_value();
      if (exponent.is_integer() && exponent.numerator().fits_long_long())
        return power_of_i(exponent.numerator().to_long_long());
    }
        }
          break;
        case AlgebraicNodeType::RootOf: break;
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(base.type().subtype)) {
        case FunctionalNodeType::Fn: break;
        case FunctionalNodeType::Lambda: break;
        case FunctionalNodeType::Apply: break;
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(base.type().subtype)) {
        case EvaluationNodeType::Hold: break;
        case EvaluationNodeType::Inactive: break;
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(base.type().subtype)) {
        case StructuralNodeType::List: break;
        case StructuralNodeType::Piecewise: break;
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(base.type().subtype)) {
        case CalculusNodeType::Derivative: break;
        case CalculusNodeType::Integral: break;
        case CalculusNodeType::Limit: break;
        case CalculusNodeType::Sum: break;
        case CalculusNodeType::Product: break;
        case CalculusNodeType::Series: break;
        case CalculusNodeType::Count: break;
      }
      break;
    case NodeFamily::LinearAlgebra:
      switch (static_cast<LinearAlgebraNodeType>(base.type().subtype)) {
        case LinearAlgebraNodeType::Matrix: break;
        case LinearAlgebraNodeType::Tensor: break;
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(base.type().subtype)) {
        case LogicNodeType::Boolean: break;
        case LogicNodeType::Relation: break;
        case LogicNodeType::LogicalOp: break;
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:
      switch (static_cast<QuantumNodeType>(base.type().subtype)) {
        case QuantumNodeType::Commutator: break;
        case QuantumNodeType::AntiCommutator: break;
        case QuantumNodeType::Adjoint: break;
        case QuantumNodeType::TensorProduct: break;
        case QuantumNodeType::Count: break;
      }
      break;
    case NodeFamily::Count: break;
  }
  return std::nullopt;
}

}  // namespace symmath

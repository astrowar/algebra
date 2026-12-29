// ESQUELETO: criterios de complexidade como valores. A contagem ja e real; a
// selecao entre candidatas pertence ao Algebra Engine.
//
// Inclui a estimativa de ocupação em bytes usada para orçamento em alvo restrito (D25).
#include "symmath/core/complexity.hpp"

#include "internal/ast_args.hpp"

#include <cstddef>
#include <cstdint>

namespace symmath {

ComplexityFunction node_count_cost() {
  return [](const Expression& expression) -> long long {
    return static_cast<long long>(count_nodes(expression));
  };
}

ComplexityFunction leaf_count_cost() {
  // Sem folha/cabecalho distintos neste estagio: equivale a contar nos.
  return node_count_cost();
}

ComplexityFunction with_penalty(ComplexityFunction base,
                                std::function<long long(const Expression&)> penalty) {
  return [base = std::move(base), penalty = std::move(penalty)](
             const Expression& expression) -> long long {
    const long long total = base(expression) + penalty(expression);
    return total < 0 ? -1 : total;
  };
}

long long evaluate_cost(const ComplexityFunction& cost, const Expression& expression) {
  return cost ? cost(expression) : 0;
}

// O criterio eh usado de verdade: best_candidate (algebra/simplify.cpp) escolhe entre as
// candidatas pelo menor custo, respeitando o orcamento de recursos.

namespace {

// Custo fixo por nó na representação vigente: o struct em si mais o custo de ownership. São
// DECLARAÇÕES sobre a representação — mudam junto com ela, e é essa dependência que torna a
// métrica útil: compactar o nó tem de aparecer aqui.
// [INTRUSIVE-RC] O bloco de controle compartilhado (2*sizeof(void*) = 16 B medidos) saiu: o rc
// intrusivo vive num sidecar [u32 + pad→alignof] ANTES do nó na MESMA alocação — 8 B/nó medidos
// (evidence/intrusive_probe_f1{,b}.cpp; decisão em evidence/intrusive_rc_plan.md).
constexpr std::size_t kNodeBase = sizeof(Node);
constexpr std::size_t kIntrusiveOwnershipOverhead = 8;

/**
 * @details Estima os bytes de um identificador na ocupação.
 * @param id Identificador medido.
 * @return Comprimento mais o terminador.
 */
std::size_t identifier_bytes(const Identifier& id) {
  // Pessimista de propósito: nome longo sai do SSO e vira alocação própria.
  return id.length() + 1;
}

/**
 * @details Estima os bytes excedentes de um Integer além da primeira palavra.
 * @param number Inteiro medido.
 * @return Bytes das palavras excedentes; 0 quando cabe numa palavra.
 */
std::size_t integer_overflow_bytes(const Integer& number) {
  // A primeira palavra cabe dentro do objeto; as excedentes vivem em buffer separado.
  return number.limbs() > 1 ? (number.limbs() - 1) * sizeof(std::uint32_t) : 0u;
}

}  // namespace

std::size_t estimate_footprint(const Expression& expression) {
  if (expression.is_null()) return 0;

  std::size_t bytes = kNodeBase + kIntrusiveOwnershipOverhead;
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
    bytes += estimate_footprint(ast_arg_at(expression, i));   // recursivo hoje: ver D25 (traversal iterativo p/ MCU)

  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expression.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expression.type().subtype)) {
        case NumericNodeType::Rational: {
          const Rational value = expression.rational_value();
          bytes += integer_overflow_bytes(value.numerator()) + integer_overflow_bytes(value.denominator());
          break;
        }
        case NumericNodeType::Approximate: break;
        case NumericNodeType::Complex:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expression.type().subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant: bytes += identifier_bytes(expression.symbol_identity()); break;
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expression.type().subtype)) {
        case AlgebraicNodeType::Add: break;
        case AlgebraicNodeType::Mul:
        case AlgebraicNodeType::Pow:
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expression.type().subtype)) {
        case FunctionalNodeType::Fn: {
          const Identifier identity = custom_function_name(expression);
          if (!identity.empty()) bytes += identifier_bytes(identity);
          break;
        }
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expression.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(expression.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(expression.type().subtype)) {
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
      switch (static_cast<LinearAlgebraNodeType>(expression.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(expression.type().subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  return bytes;
}

}  // namespace symmath
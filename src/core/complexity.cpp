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

  switch (expression.type()) {
    case NodeType::Rational: {
      const Rational value = expression.rational_value();
      bytes += integer_overflow_bytes(value.numerator()) + integer_overflow_bytes(value.denominator());
      break;
    }
    case NodeType::Symbol:
    case NodeType::Constant:
      bytes += identifier_bytes(expression.symbol_identity());
      break;
    case NodeType::Fn: {
      const Identifier identity = custom_function_name(expression);
      if (!identity.empty()) bytes += identifier_bytes(identity);
      break;
    }

    case NodeType::Add:

    case NodeType::Mul:

    case NodeType::Pow:

    case NodeType::Lambda:

    case NodeType::Apply:

    case NodeType::Hold:

    case NodeType::List:

    case NodeType::Derivative:

    case NodeType::Extended:

    case NodeType::Piecewise:

    case NodeType::Inactive:

    case NodeType::RootOf:

    case NodeType::Complex:

    case NodeType::Numeric:
    default:
      break;                              // demais tipos não carregam payload extra
  }
  return bytes;
}

}  // namespace symmath
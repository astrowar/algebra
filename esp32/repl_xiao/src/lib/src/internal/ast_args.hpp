// ast_args.hpp — private read-only access to AST operands without rebuilding a vector.
//
// PRIVATE INTERNAL HEADER (src/internal): not part of the public API. `Expression::args()` builds
// an independent owning vector of child handles on every call; arithmetic-heavy modules call it
// hundreds of times for a single arity test or one child. These helpers read the node's operand
// list directly and avoid that construction.
//
// Contract:
//   * a null Expression has zero arguments; arg_at yields a null Expression;
//   * out-of-range indices yield a null Expression (absence, never a guess); callers still check
//     arity first, exactly as they checked the size of the previous temporary vector;
//   * an operand returned by ast_arg_at shares ownership of its parent node through the returned
//     Expression handle, so it stays alive independently of the receiver;
//   * operand storage is never reinterpreted as another node type; ast_args only ever reads the
//     NodePtr operands already stored in Node::args.
//
// Mutable copies keep using Expression::args().
#pragma once

#include <cstddef>
#include <iterator>
#include <optional>
#include <utility>

#include "symmath/core/constants.hpp"

#include "symmath/core/expression.hpp"

namespace symmath {

/**
 * @details Conta os operandos diretos de uma expressão.
 * @return Número de operandos diretos; 0 para uma expressão nula.
 */
inline std::size_t ast_arg_count(const Expression& expression) {
  const NodePtr& node = expression.node();
  return node ? node->arg_size() : 0;
}

/**
 * @details Devolve o operando direto na posição indicada.
 * @param index Posição do operando entre os operandos diretos.
 * @return Operando na posição `index`, ou uma expressão nula se o receptor ou o índice estiverem ausentes.
 */
inline Expression ast_arg_at(const Expression& expression, std::size_t index) {
  const NodePtr& node = expression.node();
  if (!node || index >= node->arg_size()) return Expression();
  return Expression(node->arg_at(index));
}

// [R2 — additive, zero-copy] Iterator face sobre os operandos diretos: `args_view()`
// devolve uma visão que NÃO materializa `std::vector<Expression>` (o custo que
// `Expression::args()` paga a cada chamada); cada desreferenciação constrói UM handle
// `Expression` a partir do `NodePtr` já armazenado em `Node::args`. A visão guarda
// uma cópia do `NodePtr` do nó (refcount intrusivo), logo mantém o nó vivo por si só
// e pode sobreviver ao `Expression` de origem — diferente de um ponteiro emprestado
// sobre `node()->args`. Nós são imutáveis após a adoção, então a posição do vetor
// nunca se move. `args()` (cópia materializada) segue intacta para chamadores que
// precisam mutar/reter o vetor.
class args_range {
 public:
  class iterator {
   public:
    using iterator_category = std::forward_iterator_tag;
    using value_type = Expression;
    using difference_type = std::ptrdiff_t;
    using pointer = void;
    using reference = Expression;   // por valor: desreferenciação constrói o handle

    iterator() = default;
    iterator(NodePtr node, std::size_t index) : node_(node), index_(index) {}

    Expression operator*() const {
      if (!node_ || index_ >= node_->arg_size()) return Expression();
      return Expression(node_->arg_at(index_));
    }
    iterator& operator++() {
      ++index_;
      return *this;
    }
    iterator operator++(int) {
      const iterator old = *this;
      ++index_;
      return old;
    }
    bool operator==(const iterator& other) const { return node_ == other.node_ && index_ == other.index_; }
    bool operator!=(const iterator& other) const { return !(*this == other); }

   private:
    NodePtr node_;
    std::size_t index_ = 0;
  };

  args_range() = default;
  explicit args_range(const Expression& expression) : node_(expression.node()) {}

  iterator begin() const { return iterator(node_, 0); }
  iterator end() const { return iterator(node_, size()); }
  std::size_t size() const { return node_ ? node_->arg_size() : 0; }
  bool empty() const { return size() == 0; }
  Expression operator[](std::size_t index) const {
    if (!node_ || index >= node_->arg_size()) return Expression();
    return Expression(node_->arg_at(index));
  }

 private:
  NodePtr node_;
};

/**
 * @details Visão zero-copy dos operandos diretos (sem `std::vector<Expression>`).
 * @param expression Expressão cujos operandos serão visitados.
 * @return Visão sobre os operandos, em ordem; vazia para expressão nula.
 * @note A visão mantém o nó vivo via `NodePtr` próprio; desreferenciação fora do
 * domínio devolve expressão nula (ausência, como `ast_arg_at`).
 */
inline args_range args_view(const Expression& expression) { return args_range(expression); }

/**
 * @details Emite cada nó Symbol encontrado, em ordem de travessia.
 * @param emit Chamável invocado com cada nó Symbol encontrado.
 * @note A deduplicação dos símbolos emitidos é responsabilidade do chamador.
 */
template <typename Emit>
void collect_symbol_nodes(const Expression& expr, Emit&& emit) {
  if (expr.is_null()) return;
  if (expr.type() == identity_of(AtomicNodeType::Symbol)) emit(expr);
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    collect_symbol_nodes(ast_arg_at(expr, i), std::forward<Emit>(emit));
}

/**
 * @details Testa se uma expressão é o literal numérico inteiro indicado.
 * @param value Valor inteiro esperado.
 * @return Verdadeiro quando a expressão é estruturalmente igual a number(value).
 */
bool is_number(const Expression& expr, long long value);

/**
 * @details Devolve a negação estrutural da expressão.
 * @return Expressão negada (-1·expr).
 */
Expression negated(const Expression& expr);

/**
 * @details Testa se uma expressão é um termo real finito fechado.
 * @return Verdadeiro para racionais, π/e e combinações Add/Mul/Pow de expoente racional não negativo deles; falso para I, Fn, símbolos e potências negativas.
 */
bool is_finite_real_term(const Expression& expr);

/**
 * @details Determina o sinal (-1, 0 ou +1) de um termo finito real.
 * @return Sinal do termo, ou std::nullopt quando indeterminável (por exemplo, Add).
 * @note Pré-condição: is_finite_real_term(expr).
 */
std::optional<int> finite_real_sign(const Expression& expr);

/**
 * @details Decide se uma soma de termos já dobrados é um infinito real estendido.
 * @param terms Termos já dobrados.
 * @return ±∞ quando há infinito de um único sinal e todos os demais termos são finitos reais; std::nullopt em caso de ausência de infinito, sinais mistos ou termo não finito.
 */
std::optional<Expression> extended_sum_value(const std::vector<Expression>& terms);

/**
 * @details Decide se um produto de fatores já dobrados é um infinito real estendido.
 * @param factors Fatores já dobrados.
 * @return ±∞ pelo sinal de um fator finito real não nulo combinado à paridade dos fatores -∞; std::nullopt em caso de ausência de infinito, fator zero ou sinal indecidível.
 */
std::optional<Expression> extended_product_value(const std::vector<Expression>& factors);

/**
 * @details Testa se uma expressão contém o alvo em qualquer profundidade.
 * @param needle Alvo buscado por igualdade estrutural em qualquer nó.
 * @return Verdadeiro quando algum nó é estruturalmente igual a `needle`.
 */
bool mentions(const Expression& expr, const Expression& needle);
/**
 * @details Testa se uma expressão contém o símbolo indicado em qualquer profundidade.
 * @param symbol Símbolo buscado por identidade.
 * @return Verdadeiro quando algum nó Symbol tem a identidade de `symbol` (constantes não casam).
 */
bool mentions_symbol(const Expression& expr, const Expression& symbol);
/**
 * @details Testa se uma expressão contém algum símbolo livre.
 * @return Verdadeiro quando algum nó é Symbol, em qualquer profundidade.
 */
bool has_free_symbol(const Expression& expr);

/**
 * @details Testa se uma expressão contém algum nó de função, em qualquer profundidade.
 * @return Verdadeiro quando algum nó é Fn.
 */
bool has_fn_node(const Expression& expr);

/**
 * @details Testa se uma expressão contém algum resíduo O(...), em qualquer profundidade.
 * @return Verdadeiro quando algum nó é Fn com FnKind::BigO.
 */
bool contains_residual(const Expression& expr);

}  // namespace symmath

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
#include <optional>
#include <utility>

#include "symmath/core/constants.hpp"

#include "symmath/core/expression.hpp"

namespace symmath {

// Number of direct operands; 0 for a null Expression.
std::size_t ast_arg_count(const Expression& expression);

// Direct operand at `index`; null when the receiver or the index is absent.
Expression ast_arg_at(const Expression& expression, std::size_t index);

// Travessia única de coleta de símbolos: emite cada nó Symbol encontrado, em ordem
// de travessia (deduplicação é responsabilidade do chamador). Dono único (R1/SC-44):
// antes duplicado em numeric/num_detail (saída vector<Identifier>) e
// solver/solve_detail (saída vector<Expression>*).
template <typename Emit>
void collect_symbol_nodes(const Expression& expr, Emit&& emit) {
  if (expr.is_null()) return;
  if (expr.type() == NodeType::Symbol) emit(expr);
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    collect_symbol_nodes(ast_arg_at(expr, i), std::forward<Emit>(emit));
}

// Literal numérico inteiro: igualdade estrutural contra number(value).
// Antes vivia como cópia idêntica em cinco TUs de internal/ (conditional_rules,
// exp_rules, special_values, square_collapse, trig_identities).
bool is_number(const Expression& expr, long long value);

// Negação estrutural (-1·expr): atalho sobre o operador unário único de Expression.
// Antes vivia como cópia idêntica em conditional_rules/square_collapse/trig_identities.
Expression negated(const Expression& expr);

// Termo REAL FINITO fechado: Rational, π/e, ou Add/Mul/Pow (expoente racional ≥ 0)
// deles. ±∞ + termo finito real = ±∞ nos reais estendidos — o fold de Add usa isto.
// I, Fn, símbolos, potências de expoente negativo (1/0, 1/x), 0^0 e estendidos NÃO
// são finitos: recusam. Única definição para fold_sum (arith_fold) e candidate_impl.
bool is_finite_real_term(const Expression& expr);

// Sinal (-1, 0 ou +1) de um termo finito real (nullopt se indeterminável, ex.: Add).
// Pré-condição: is_finite_real_term(expr). Dona-única do sinal usado pelo fold ±∞ * termo.
std::optional<int> finite_real_sign(const Expression& expr);

// Decisão de infinito em soma de termos JÁ dobrados: ±∞ + só termos finitos reais = ±∞
// (reais estendidos). nullopt = sem infinito, sinal misto (∞ − ∞) ou termo não finito
// (símbolo, Fn, I) — o chamador segue o caminho normal. Bloco ÚNICO compartilhado por
// fold_sum (fold_exact) e candidate_impl (simplify): a decisão de sinal vivia duplicada.
std::optional<Expression> extended_sum_value(const std::vector<Expression>& terms);

// Decisão de infinito em produto de fatores JÁ dobrados: c · (±∞)^k com c finito real
// não-nulo = ±∞ pelo produto dos sinais (paridade dos −∞ × sinal de c). nullopt = sem
// infinito, fator 0 (0·∞ indeterminado), fator não finito ou sinal indecidível.
// Bloco ÚNICO compartilhado por fold_product (fold_exact) e candidate_impl (simplify).
std::optional<Expression> extended_product_value(const std::vector<Expression>& factors);

// Varreduras estruturais sobre a AST (única recursão de "ocorrência"): antes viviam como
// 11+ cópias com nomes distintos (mentions/mentions_index/mentions_unknown/occurs/...),
// diferindo só no teste de folha. Três políticas, uma por função:
//   * mentions: folha casa por IGUALDADE ESTRUTURAL contra o alvo (qualquer nó);
//   * mentions_symbol: folha casa só em nós Symbol, por identidade (Constant NÃO casa);
//   * has_free_symbol: qualquer nó Symbol, sem alvo.
// Nenhuma das três trata null de forma especial: ast_arg_count(null)==0 e os testes de
// folha falham naturalmente (mentions(null, null) casa por igualdade estrutural, como as
// cópias anteriores). ode_special::mentions_identity é exceção deliberada (casa também
// Constant via try_symbol_identity) e permanece local.
bool mentions(const Expression& expr, const Expression& needle);
bool mentions_symbol(const Expression& expr, const Expression& symbol);
bool has_free_symbol(const Expression& expr);

// Algum nó Fn em qualquer profundidade (antes: cópias idênticas has_fn_node em
// structural.cpp e contains_fn_node em simplify.cpp).
bool has_fn_node(const Expression& expr);

// Algum resíduo O(...) (FnKind::BigO) em qualquer profundidade (antes: cópias
// idênticas contains_residual em arith_fold.cpp e has_residual_term em series.cpp;
// a face pública has_residual_term delega para cá).
bool contains_residual(const Expression& expr);

}  // namespace symmath
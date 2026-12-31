// Derivacao REAL: regras formais em calculus/diff_detail (privado deste modulo). O contrato
// publica mantem as duas visoes do esqueleto — expressao e operador — com ausencia honesta:
// formas fora do dominio das regras devolvem Expression() nula (contrato de core/failure.hpp),
// ordem negativa continua sendo entrada invalida (reject), e as regras do usuario sao aplicadas
// ANTES da derivacao interna via rewrite() do engine (semantica registrada no relatorio).
#include "internal/ast_args.hpp"
#include "internal/input_guards.hpp"
#include "symmath/core/error.hpp"
#include "symmath/core/trap.hpp"
#include "symmath/calculus/differentiate.hpp"

#include "calculus/diff_detail.hpp"
#include "symmath/algebra/expand.hpp"   // normalizacao por passo em apply_order
#include "symmath/engine/definitions.hpp"   // rewrite(expression, table)

namespace symmath {
// Declaracoes locais (uso so neste TU; removidas do header publico).
bool is_derivative_operator(const Expression& expression);
bool try_derivative_orders(const Expression& expression, std::vector<long long>& orders, FailureKind& failure);


namespace {

/**
 * @details Converte um resultado opcional de derivação em expressão, usando expressão nula quando ausente.
 * @param value resultado opcional.
 * @return Valor presente, ou Expression() quando nullopt.
 */
Expression or_null(const std::optional<Expression>& value) {
  return value ? *value : Expression();
}

/**
 * @details Ordem precisa ser inteiro nao negativo; fracionaria/simbolica exigiria prova de integralidade.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<long long> integral_order(const Expression& order) {
  return int_literal(order);
}

/**
 * @details Aplica a derivação `order` vezes em sequência, parando na primeira derivada ausente.
 * @param expression expressão inicial.
 * @param variable variável de derivação.
 * @param order número de derivadas a aplicar.
 * @param assumptions hipóteses declaradas.
 * @return Derivada de ordem `order`, ou nullopt quando uma etapa fica fora das regras.
 */
std::optional<Expression> apply_order(const Expression& expression, const Expression& variable,
                                      long long order, const Assumptions& assumptions) {
  Expression current = expression;
  for (long long step = 0; step < order; ++step) {
    auto next = diff_core(current, variable, assumptions);
    if (!next) return std::nullopt;   // verificação: fora das regras — ausência, não erro
    // Normaliza SÓ quando a árvore crua estoura o teto: sem isto, cada derivada
    // incorpora a árvore anterior inteira como fator (diff(exp(x^2),x,6) inchava
    // exponencialmente e ordem 10 levava 6s+). expand() distribui e coleta termos
    // semelhantes (identidade de anel, incondicional) sem alterar o valor. Árvores
    // pequenas ficam byte-a-byte na forma crua (pins de caracterização intactos).
    if (count_nodes(*next) > 32) {
      const Expression normalized = expand(*next, assumptions);
      if (normalized.is_null()) return std::nullopt;
      current = normalized;
    } else {
      current = *next;
    }
  }
  return current;
}

// --- helpers do canal componente-a-componente [N4=A] -------------------------------------

/**
 * @details Monta um resultado de derivação vetorial inválido para entrada sem nó List, com falha nomeada em vez de vazio silencioso.
 * @return DerivativeVectorResult com failure InvalidArgument e sem componentes.
 */
DerivativeVectorResult invalid_container() {
  DerivativeVectorResult result;   // entrada sem nó List: motivo nomeado, nunca vazio mudo
  result.failure = FailureKind::InvalidArgument;
  return result;
}

/**
 * @details Marca um resultado de derivação vetorial como bloqueado no índice dado, preservando componentes já calculados.
 * @param result resultados calculados até o bloqueio.
 * @param index índice do primeiro componente bloqueado.
 * @param kind falha estrutural do bloqueio.
 * @return Resultado com blocked_at e failure definidos.
 */
DerivativeVectorResult blocked(DerivativeVectorResult result, std::size_t index,
                               FailureKind kind) {
  result.blocked_at = index;
  result.failure = kind;
  return result;
}

/**
 * @details [BUG-05c] Par (variável, ordem canônica) de uma entrada mista; ausência honesta para variável nula / ordem não-inteira / fora-do-intervalo.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Negativa já foi tratada pelo chamador.
 */
std::optional<Expression> mixed_pair(const DiffVar& entry) {
  if (entry.variable.is_null()) return std::nullopt;
  const auto order = integral_order(entry.order);
  if (!order || *order < 0) return std::nullopt;   // defensiva: chamador rejeita negativo antes
  return list({entry.variable, number(*order)});
}

}  // namespace

Expression differentiate(const Expression& expression, const Expression& variable) {
  return or_null(diff_core(expression, variable, Assumptions{}));
}

Expression differentiate(const Expression& expression, const Expression& variable,
                         const Assumptions& assumptions) {
  // Hipoteses com efeito registrado: |x| so deriva sob nonzero(x)/positive(x) (diff_detail).
  // [DIFF-OP] FunctionOf(raiz,var) é o canal da dependência DECLARADA ('y=function(x)' da
  // ponte sessão→lib): habilita átomos Derivative só-de-ordens e símbolo declarado.
  return or_null(diff_core(expression, variable, assumptions));
}

/**
 * @details [DIFF-OP] Classificador de AUSÊNCIA NOMEADA: espelha a decisão do átomo em diff_detail (leitura das MESMAS formas — nenhuma segunda verdade aritmética; só estrutura e hipótese).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Devolve o literal da failure_matrix para o primeiro Derivative indeterminável encontrado em
 * pré-ordem, ou std::nullopt quando a ausência não tem literal dedicado (domínio geral das regras).
 */
std::optional<FailureDetail> derivative_gap_reason(const Expression& expression,
                                                 const Expression& variable,
                                                 const Assumptions& assumptions) {
  if (expression.is_null()) return std::nullopt;
  if (is_derivative(expression)) {
    if (ast_arg_count(expression) != 2 || !is_list(ast_arg_at(expression, 1)))
      return FailureDetail::DerivativeChainUndetermined;
    const Expression orders_list = ast_arg_at(expression, 1);
    bool pair_form = false;
    const std::size_t orders_count = ast_arg_count(orders_list);
    for (std::size_t ei = 0; ei < orders_count; ++ei) {
      const Expression element = ast_arg_at(orders_list, ei);
      if (!is_list(element)) continue;
      pair_form = true;
      if (ast_arg_count(element) == 2 && expr_equal(ast_arg_at(element, 0), variable))
        return std::nullopt;   // par casado: não é gap
    }
    if (pair_form) return FailureDetail::DerivativeChainUndetermined;   // par wrt outra variável
    // forma só-de-ordens: gap salvo FunctionOf(raiz-da-cadeia, var) declarado + ordens inteiras.
    Expression root = expression;
    bool orders_ok = true;
    while (is_derivative(root) && ast_arg_count(root) == 2 && is_list(ast_arg_at(root, 1))) {
      const Expression chain_orders = ast_arg_at(root, 1);
      const std::size_t chain_count = ast_arg_count(chain_orders);
      for (std::size_t i = 0; i < chain_count; ++i) {
        const auto value = ast_arg_at(chain_orders, i).try_rational();
        if (!value || !value->is_integer() || !value->numerator().fits_long_long())
          orders_ok = false;
      }
      root = ast_arg_at(root, 0);
    }
    if (!orders_ok) return FailureDetail::DerivativeChainUndetermined;
    if (!assumptions.has_function_of(root, variable)) return FailureDetail::DerivativeChainUndetermined;
    return std::nullopt;   // cadeia declarada: este átomo FECHA; eventual null vem de outro lugar
  }
  const std::size_t arg_count = ast_arg_count(expression);
  for (std::size_t i = 0; i < arg_count; ++i) {
    const auto reason = derivative_gap_reason(ast_arg_at(expression, i), variable, assumptions);
    if (reason) return reason;
  }
  return std::nullopt;
}

Expression differentiate_with_reason(const Expression& expression, const Expression& variable,
                                     const Assumptions& assumptions, FailureDetail* reason) {
  if (reason) *reason = FailureDetail::None;   // contrato: sem recusa dedicada o ponteiro sai limpo
  const std::optional<Expression> result = diff_core(expression, variable, assumptions);
  if (!result && reason)
    *reason = derivative_gap_reason(expression, variable, assumptions).value_or(FailureDetail::None);
  return or_null(result);
}

// [ONDA-1/LIB item1] Nomes de diagnóstico do motivo tipado do bloqueio de componente (molde
// hessian_certainty_name: ASCII estável, nunca literal da failure_matrix — OAD-103 intacta).

// §6/E-02: recusas tipadas de differentiate (antes: free-text duplicado nos dois
// overloads Result). O Error carrega o FailureDetail correspondente — enum, nunca
// string; a conversao para texto e da UI (differentiate_refusal_name REMOVIDA).
FailureDetail differentiate_refusal_detail(DifferentiateRefusal refusal) {
  switch (refusal) {
    case DifferentiateRefusal::OutsideRules: return FailureDetail::DifferentiateOutsideRules;
    case DifferentiateRefusal::FractionalOrder: return FailureDetail::DifferentiateFractionalOrder;
    case DifferentiateRefusal::NegativeOrder: return FailureDetail::DifferentiateNegativeOrder;
    case DifferentiateRefusal::ChainUndetermined:
      return FailureDetail::DifferentiateChainUndetermined;
    case DifferentiateRefusal::SignHypothesisUndeclared:
      return FailureDetail::DifferentiateSignHypothesisUndeclared;
  }
  return FailureDetail::DifferentiateOutsideRules;
}

namespace {
// Classifica uma derivação que falhou (apply_order nullopt) em recusa tipada, na ordem
// de especificidade: cadeia indeterminável (derivative_gap_reason) > falta de hipótese de
// sinal (|u|, classify_component_block sob Assumptions{} — mesma régua das faces) > fora
// das regras. Puramente diagnóstico: nunca decide valor.
DifferentiateRefusal classify_differentiation_failure(const Expression& expression,
                                                     const Expression& variable) {
  if (derivative_gap_reason(expression, variable, Assumptions{}).has_value())
    return DifferentiateRefusal::ChainUndetermined;
  if (classify_component_block(expression, variable) == ComponentBlockCause::SignHypothesisUndeclared)
    return DifferentiateRefusal::SignHypothesisUndeclared;
  return DifferentiateRefusal::OutsideRules;
}
Error refusal_error(FailureKind kind, DifferentiateRefusal refusal) {
  return Error{kind, differentiate_refusal_detail(refusal)};
}
}  // namespace

Result<Expression> differentiate(const Expression& expression, const Expression& variable,
                                 long long order) {
  if (order < 0)
    return refusal_error(FailureKind::InvalidArgument, DifferentiateRefusal::NegativeOrder);
  const auto result = apply_order(expression, variable, order, Assumptions{});
  if (!result)
    return refusal_error(FailureKind::NotSupported,
                         classify_differentiation_failure(expression, variable));
  return *result;
}

Result<Expression> differentiate(const Expression& expression, std::initializer_list<DiffVar> variables) {
  // Parciais mistas aplicadas em sequencia; ordens negativas sao erro tipado (como na
  // sobrecarga escalar), fracionarias sao ausencia honesta (nao ha prova aqui).
  Expression current = expression;
  for (const DiffVar& entry : variables) {
    const auto order = integral_order(entry.order);
    if (!order)
      return refusal_error(FailureKind::NotSupported, DifferentiateRefusal::FractionalOrder);
    if (*order < 0)
      return refusal_error(FailureKind::InvalidArgument, DifferentiateRefusal::NegativeOrder);
    auto next = apply_order(current, entry.variable, *order, Assumptions{});
    if (!next)
      return refusal_error(FailureKind::NotSupported,
                           classify_differentiation_failure(current, entry.variable));
    current = *next;
  }
  return current;
}

Expression differentiate(const Expression& expression, const Expression& variable,
                         const RewriteTable& user_rules) {
  // Semantica escolhida: as definicoes do usuario REESCREVEM a funcao antes de derivar
  // (regras de propria forma f[x_] := ... exigiriam padroes de derivada, gap registrado).
  const RewriteOutcome outcome = rewrite(expression, user_rules);
  if (outcome.failed() || outcome.expression.is_null()) return Expression();
  return or_null(diff_core(outcome.expression, variable, Assumptions{}));
}

Result<Expression> differentiate_checked(const Expression& expression, const Expression& variable,
                                         const RewriteTable& user_rules) {
  const RewriteOutcome outcome = rewrite(expression, user_rules);
  if (outcome.failed())
    return Error{outcome.failure, FailureDetail::None};
  if (outcome.expression.is_null())
    return Error{FailureKind::InvalidArgument, FailureDetail::None};
  const auto result = diff_core(outcome.expression, variable, Assumptions{});
  if (!result)
    return refusal_error(FailureKind::NotSupported,
                         classify_differentiation_failure(outcome.expression, variable));
  return *result;
}

Result<Expression> derivative_of(const Expression& function_term, const std::vector<long long>& orders) {
  for (const long long order : orders)
    if (order < 0)
      return Error{FailureKind::InvalidArgument,
                   FailureDetail::DerivativeOfOrdemNegativaNaoSignificaIntegralNesteProjeto};
  return derivative_term(function_term, orders);
}

bool is_derivative_operator(const Expression& expression) { return is_derivative(expression); }

std::vector<long long> derivative_orders(const Expression& expression) {
  std::vector<long long> orders;
  if (!is_derivative(expression)) return orders;
  if (ast_arg_count(expression) < 2 || !is_list(ast_arg_at(expression, 1))) return orders;
  const Expression orders_list = ast_arg_at(expression, 1);
  const std::size_t orders_count = ast_arg_count(orders_list);
  for (std::size_t i = 0; i < orders_count; ++i) {
    const Expression element = ast_arg_at(orders_list, i);
    if (element.type() != identity_of(NumericNodeType::Rational)) continue;
    // Fracionária (denominador != 1): ignorar, como try_derivative_orders recusa —
    // pegar só o numerador truncaria {3/2} para {3} em silêncio.
    // Ordens de derivação são contagens pequenas. Fora do intervalo ignoramos em vez de
    // truncar; copiamos o valor porque rational_value() devolve por valor.
    const auto rational_order = element.rational_value();
    if (rational_order.denominator() != Integer{1}) continue;
    const Integer order_value = rational_order.numerator();
    if (order_value.fits_long_long()) orders.push_back(order_value.to_long_long());
  }
  return orders;
}

long long total_order(const Expression& operator_expression) {
  long long sum = 0;
  for (const long long order : derivative_orders(operator_expression)) sum += order;
  return sum;
}

// [BUG-05b/DEC-24(3)] Canal estruturado: mesma leitura de derivative_orders, mas cada forma que
// lá era descartada em silêncio vira recusa nomeada InvalidArgument (canal antes do valor, A5).
bool try_derivative_orders(const Expression& expression,
                           std::vector<long long>& orders, FailureKind& failure) {
  orders.clear();
  if (!is_derivative(expression)) {   // não-operador: ordens vazias é a resposta exata (paridade)
    failure = FailureKind::None;
    return true;
  }
  if (ast_arg_count(expression) < 2 || !is_list(ast_arg_at(expression, 1))) {
    failure = FailureKind::InvalidArgument;   // Derivative malformado: ilegível, nunca mudo
    return false;
  }
  const Expression orders_list = ast_arg_at(expression, 1);
  const std::size_t orders_count = ast_arg_count(orders_list);
  for (std::size_t i = 0; i < orders_count; ++i) {
    const Expression element = ast_arg_at(orders_list, i);
    // Não-Racional (símbolo 'n' etc.): fora-do-contrato — nunca vira ordem zero fabricated.
    if (element.type() != identity_of(NumericNodeType::Rational)) {
      failure = FailureKind::InvalidArgument;
      return false;
    }
    const auto order_value = element.rational_value();
    // Fracionária (denominador ≠ 1): a API antiga pegava o numerador sem conferir.
    if (order_value.denominator() != Integer{1}) {
      failure = FailureKind::InvalidArgument;
      return false;
    }
    const Integer numerator = order_value.numerator();
    if (!numerator.fits_long_long()) {   // fora do intervalo representável: jamais truncar
      failure = FailureKind::InvalidArgument;
      return false;
    }
    orders.push_back(numerator.to_long_long());
  }
  failure = FailureKind::None;
  return true;
}

ExprFunction operator_form(const Expression& operator_expression) {
  return [operator_expression](const Expression& argument) {
    return apply_function(operator_expression, {argument});
  };
}

// [BUG-05c/COR-06] Canal ADITIVO de parciais mistas como operador: preserva as variáveis em forma
// autodescritiva Derivative[f, {{x,2},{y,1}}] sobre o nó EXISTENTE (rebuild público; DES-01 intocado).
Result<Expression> mixed_partial_of(const Expression& function_term, const std::vector<DiffVar>& entries) {
  std::vector<Expression> pairs;
  bool all_zero = true;
  for (const DiffVar& entry : entries) {
    const auto order = integral_order(entry.order);
    if (!order)
      return Error{FailureKind::NotSupported,
                   FailureDetail::MixedPartialOfOrdemFracionariaSimbolicaForaDoIntervalo};
    if (*order < 0)
      return Error{FailureKind::InvalidArgument,
                   FailureDetail::MixedPartialOfOrdemNegativaUseIntegrate};
    auto pair = mixed_pair(entry);
    if (!pair)
      return Error{FailureKind::NotSupported, FailureDetail::MixedPartialOfParVariavelOrdemIlegivel};
    if (*order != 0) all_zero = false;
    pairs.push_back(*pair);
  }
  if (entries.empty() || all_zero) return function_term;   // identidade por construção
  return rebuild(identity_of(CalculusNodeType::Derivative), {function_term, list(pairs)});
}

// [BUG-05c/COR-06] Leitor nomeado do canal misto: só lê a forma com variáveis declaradas.
// Operador só-de-ordens é recusa InvalidArgument NOMEADA — jamais inventar variável nem ler ordens
// cruas de cima de pares (simetria com try_derivative_orders, que recusa este nó).
bool try_mixed_partial(const Expression& operator_expression,
                       std::vector<DiffVar>& entries, FailureKind& failure) {
  entries.clear();
  failure = FailureKind::None;
  if (!is_derivative(operator_expression)) {
    failure = FailureKind::InvalidArgument;   // sem nó-misto: não há canal de variáveis aqui
    return false;
  }
  if (ast_arg_count(operator_expression) < 2 || !is_list(ast_arg_at(operator_expression, 1))) {
    failure = FailureKind::InvalidArgument;
    return false;
  }
  const Expression orders_list = ast_arg_at(operator_expression, 1);
  const std::size_t orders_count = ast_arg_count(orders_list);
  for (std::size_t i = 0; i < orders_count; ++i) {
    const Expression element = ast_arg_at(orders_list, i);
    if (!is_list(element) || ast_arg_count(element) != 2) {
      failure = FailureKind::InvalidArgument;   // incl. operador só-de-ordens (Rational ≠ par)
      return false;
    }
    const Expression part0 = ast_arg_at(element, 0);
    const Expression part1 = ast_arg_at(element, 1);
    const auto value = part1.try_rational();
    if (part0.is_null() || !value || value->denominator() != Integer{1}) {
      failure = FailureKind::InvalidArgument;
      return false;
    }
    const Integer numerator = value->numerator();
    if (!numerator.fits_long_long() || numerator.to_long_long() < 0) {
      failure = FailureKind::InvalidArgument;
      return false;
    }
    entries.push_back(DiffVar{part0, part1});
  }
  return true;
}

// [N4=A] Canal vetor-like: D[elemento, variable] elemento a elemento, na ordem literal do List.
// O primeiro elemento fora do dominio das regras bloqueia o canal com NotSupported e os
// parciais já obtidos ficam reportáveis em `.derivatives` (prefixo dos indices bem-sucedidos).
DerivativeVectorResult derive_vector(const Expression& vector_expression,
                                     const Expression& variable) {
  if (!is_list(vector_expression)) return invalid_container();
  DerivativeVectorResult result;
  const std::size_t element_count = ast_arg_count(vector_expression);
  for (std::size_t index = 0; index < element_count; ++index) {
    const auto derivative = diff_core(ast_arg_at(vector_expression, index), variable, Assumptions{});
    if (!derivative)
      return blocked(result, index, FailureKind::NotSupported);   // ausencia honesta, sem palpite
    result.derivatives.push_back(*derivative);
  }
  return result;
}

}  // namespace symmath

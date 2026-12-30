// Operacoes estruturais: extracao de partes REAL (contrato escrito em core/index.hpp) e
// substituicao profunda REAL via Replacement. numerator/denominator ganham EXTRACAO REAL de
// fracao (T01/F3b): canon unico (internal/poly_canon + algebra/simplify_detail), denominador
// reduzido por gcd quando ha UM atom compartilhado; fora do dominio racional -> NULL explicito
// (politica registrada, §BUG F3c). n_evaluate agora e
// REAL (T02/COR-03): politicizacao numerica documentada no anonymous namespace abaixo.
#include "internal/ast_args.hpp"
#include "internal/binders.hpp"
#include "internal/free_symbols.hpp"
#include "symmath/algebra/complex.hpp"  // complex_abs: |re+im·I| em Q(i) para n_evaluate
#include "symmath/algebra/structural.hpp"
#include "symmath/core/identifier_generator.hpp"
#include "symmath/algebra/simplify.hpp"

#include "algebra/simplify_detail.hpp"

#include "internal/node_build.hpp"
#include "internal/nonzero_canon.hpp"   // detail::nonzero_item (versão única)
#include "internal/poly_canon.hpp"
#include "numeric/num_detail.hpp"      // num_detail::rational_to_double (versão única)

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace symmath {

namespace {

/**
 * @details Seleciona um intervalo inclusivo de partes.
 * @param parts Partes selecionadas.
 * @param index Índice do intervalo.
 * @return Lista das partes do intervalo; lista vazia quando start > stop; Error para limites fora do alvo.
 */
Result<Expression> span_part(const std::vector<Expression>& parts, const Index& index) {
  const long long size = static_cast<long long>(parts.size());
  if (index.start > index.stop) return list({});
  if (index.start < 1 || index.stop > size)
    return Error{FailureKind::InvalidArgument, FailureDetail::PartSpanForaDeAlcance};
  return list(std::vector<Expression>(parts.begin() + index.start - 1,
                                      parts.begin() + index.stop));
}

/**
 * @details Seleciona uma parte de uma expressão segundo posição, fim, todos ou intervalo.
 * @param expression Expressão cujas partes diretas são selecionadas.
 * @param index Índice da seleção.
 * @return Parte selecionada ou lista de partes; erro InvalidArgument fora de alcance e NotSupported sem partes ou índice desconhecido.
 */
Result<Expression> select_part(const Expression& expression, const Index& index) {
  const auto parts = expression.args();
  const long long size = static_cast<long long>(parts.size());
  switch (index.kind) {
    case IndexKind::Position:
      if (index.start < 1 || index.start > size)
        return Error{FailureKind::InvalidArgument, FailureDetail::PartPosicaoForaDeAlcance};
      return parts[static_cast<std::size_t>(index.start - 1)];
    case IndexKind::FromEnd:
      if (index.start < 1 || index.start > size)
        return Error{FailureKind::InvalidArgument, FailureDetail::PartPosicaoAPartirDoFimForaDeAlcance};
      return parts[static_cast<std::size_t>(size - index.start)];
    case IndexKind::All:
      if (parts.empty())
        return Error{FailureKind::NotSupported, FailureDetail::PartAllRaizAtomicaSemPartes};
      return list(parts);
    case IndexKind::Span:
      return span_part(parts, index);
  }
  return Error{FailureKind::NotSupported, FailureDetail::PartEspecieDeIndiceDesconhecida};
}

/**
 * @details Substitui profundamente os filhos de uma expressão sem avaliação.
 * @param expression Expressão percorrida.
 * @param replacements Pares origem e substituto.
 * @return Expressão reconstruída com os filhos substituídos, preservando os payloads dos nós.
 */
Expression replace_children(const Expression& expression,
                            const std::vector<Replacement>& replacements);

/**
 * @details Substitui profundamente uma ocorrência igual a uma origem por seu substituto sem avaliar.
 * @param expression Expressão percorrida.
 * @param replacements Pares origem e substituto aplicados.
 * @return Substituto quando a própria expressão casa; caso contrário, os filhos substituídos recursivamente.
 */
namespace {
// Substituições cuja origem não é o ligante (ocorrências livres no corpo).
std::vector<Replacement> filter_binder(const std::vector<Replacement>& replacements,
                                       const Expression& binder) {
  std::vector<Replacement> open;
  for (const Replacement& replacement : replacements)
    if (!expr_equal(replacement.from, binder)) open.push_back(replacement);
  return open;
}
}  // namespace

Expression replace_deep(const Expression& expression,
                        const std::vector<Replacement>& replacements) {
  if (expression.is_null()) return expression;
  // Hold/Inactive: substituição estrutural não desce (preservado, como em
  // n_evaluate/term_apply); RootOf é átomo opaco (dummy ligada no polinômio).
  if (is_any_of(expression.type(), EvaluationNodeType::Hold, EvaluationNodeType::Inactive) ||
      is_kind(expression.type(), AlgebraicNodeType::RootOf))
    return expression;
  if (is_kind(expression.type(), FunctionalNodeType::Lambda) && ast_arg_count(expression) > 0) {
    // Parâmetros ligados (filhos menos o corpo): substituição cuja `from` é um
    // deles NÃO desce no corpo — a ocorrência é ligada, não livre.
    std::vector<Replacement> open;
    for (const Replacement& replacement : replacements) {
      bool bound = false;
      if (replacement.from.type() == identity_of(AtomicNodeType::Symbol)) {
        for (std::size_t i = 0; i + 1 < ast_arg_count(expression); ++i)
          if (ast_arg_at(expression, i).type() == identity_of(AtomicNodeType::Symbol) &&
              ast_arg_at(expression, i).symbol_identity() == replacement.from.symbol_identity())
            bound = true;
      }
      if (!bound) open.push_back(replacement);
    }
    if (open.empty()) return expression;
    // Capture-avoiding: se um `to` contém livremente um parâmetro ligado, o
    // parâmetro é renomeado (alfa) antes de aplicar `open` no corpo — ex.:
    // λ(x).x+y com y→x vira λ(x#0).x#0+x, sem capturar o x livre introduzido.
    std::vector<Expression> new_params;
    for (std::size_t i = 0; i + 1 < ast_arg_count(expression); ++i)
      new_params.push_back(ast_arg_at(expression, i));
    Expression body = ast_arg_at(expression, ast_arg_count(expression) - 1);
    for (std::size_t i = 0; i < new_params.size(); ++i) {
      const Expression param = new_params[i];
      if (param.type() != identity_of(AtomicNodeType::Symbol)) continue;
      bool capture = false;
      for (const Replacement& replacement : open)
        if (mentions_symbol(replacement.to, param)) capture = true;
      if (!capture) continue;
      unsigned long long counter = 0;
      Identifier fresh;
      do {
        fresh = IdentifierGenerator(param.symbol_identity(), counter++).generate();
        // REVIEW(defect)[LIKELY]: substitute on Lambda: the fresh name is checked only against free_symbols_of(body), not against the other parameters; expected also exclude new_params (renaming x to x#0 when x#0 is another parameter captures/shadows it).
      } while (internal::id_in(internal::free_symbols_of(body), fresh));
      body = replace_deep(body, {Replacement{param, symbol(fresh)}});
      new_params[i] = symbol(fresh);
    }
    const Expression new_body = replace_deep(body, open);
    if (new_body == body) {
      bool renamed = false;
      for (std::size_t i = 0; i < new_params.size(); ++i)
        renamed = renamed || !(new_params[i] == ast_arg_at(expression, i));
      if (!renamed) return expression;
    }
    std::vector<Expression> rebuilt = new_params;
    rebuilt.push_back(new_body);
    return Expression(rebuild_node(expression, rebuilt, "substitute"));
  }
  for (const Replacement& replacement : replacements)
    if (expr_equal(expression, replacement.from)) return replacement.to;
  // Binders de cálculo (tabela única em binders.hpp): o corpo não recebe
  // substituições do ligante; limites/ponto/ordem são livres. Capture-avoiding:
  // se um `to` contém livremente o ligante, o ligante é renomeado (alfa)
  // antes de aplicar as substituições abertas no corpo.
  BinderInfo binder_info;
  if (calculus_binder(expression, binder_info)) {
    const Expression binder = binder_info.binder;
    const std::vector<Replacement> open = filter_binder(replacements, binder);
    Expression body = ast_arg_at(expression, 0);
    Expression new_binder = binder;
    bool capture = false;
    for (const Replacement& replacement : open)
      if (mentions_symbol(replacement.to, binder)) capture = true;
    if (capture) {
      unsigned long long counter = 0;
      Identifier fresh;
      do {
        fresh = IdentifierGenerator(binder.symbol_identity(), counter++).generate();
      } while (internal::id_in(internal::free_symbols_of(body), fresh));
      body = replace_deep(body, {Replacement{binder, symbol(fresh)}});
      new_binder = symbol(fresh);
    }
    const Expression new_body = replace_deep(body, open);
    if (binder_info.shape == BinderShape::SumProduct) {
      const Expression new_lo = replace_deep(ast_arg_at(ast_arg_at(expression, 1), 1), replacements);
      const Expression new_hi = replace_deep(ast_arg_at(ast_arg_at(expression, 1), 2), replacements);
      if (new_body == ast_arg_at(expression, 0) && new_lo == ast_arg_at(ast_arg_at(expression, 1), 1) &&
          new_hi == ast_arg_at(ast_arg_at(expression, 1), 2) && new_binder == binder)
        return expression;
      return Expression(rebuild_node(expression, {new_body, list({new_binder, new_lo, new_hi})},
                                     "substitute"));
    }
    std::vector<Expression> rebuilt{new_body, new_binder};
    for (const std::size_t slot : binder_free_slots(binder_info))
      if (slot < ast_arg_count(expression))
        rebuilt.push_back(replace_deep(ast_arg_at(expression, slot), replacements));
    bool changed = !(rebuilt[0] == ast_arg_at(expression, 0)) || !(new_binder == binder);
    for (std::size_t i = 2; i < rebuilt.size(); ++i)
      changed = changed || !(rebuilt[i] == ast_arg_at(expression, i));
    if (!changed) return expression;
    return Expression(rebuild_node(expression, rebuilt, "substitute"));
  }
  return replace_children(expression, replacements);
}

/**
 * @details Reconstrói uma expressão substituindo profundamente seus filhos.
 * @param expression Expressão reconstruída.
 * @param replacements Pares origem e substituto aplicados aos filhos.
 * @return Expressão com os filhos substituídos quando houve mudança; entrada preservada caso contrário.
 */
// [C-F11] Casamento de padrão de produto modulo achatamento: um `from` do
// tipo Mul(a, b) é reconhecido como multiconjunto de fatores dentro de um
// Mul plano (ex.: a*b*a*b canônico é Mul(a,a,b,b), sem subnó Mul(a,b)) e
// substituído não-sobreposto, repetindo até esgotar ocorrências.
std::optional<Expression> mul_pattern_replace(const Expression& expression,
                                              const std::vector<Replacement>& replacements) {
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  if (factors.size() < 2) return std::nullopt;
  bool changed = false;
  for (const Replacement& replacement : replacements) {
    if (replacement.from.type() != identity_of(AlgebraicNodeType::Mul) ||
        ast_arg_count(replacement.from) < 2)
      continue;
    std::vector<Expression> wanted;
    canon_flatten(replacement.from, identity_of(AlgebraicNodeType::Mul), wanted);
    if (wanted.size() < 2) continue;
    bool progress = true;
    while (progress) {
      progress = false;
      std::vector<std::size_t> hit;
      std::vector<bool> used(factors.size(), false);
      for (const Expression& factor_wanted : wanted) {
        bool found = false;
        for (std::size_t i = 0; i < factors.size(); ++i)
          if (!used[i] && expr_equal(factors[i], factor_wanted)) {
            used[i] = true;
            hit.push_back(i);
            found = true;
            break;
          }
        if (!found) break;
      }
      if (hit.size() != wanted.size()) continue;
      progress = true;
      changed = true;
      std::vector<Expression> next;
      std::size_t inserted_at = *std::min_element(hit.begin(), hit.end());
      bool inserted = false;
      for (std::size_t i = 0; i < factors.size(); ++i) {
        if (i == inserted_at && !inserted) {
          next.push_back(replacement.to);
          inserted = true;
        }
        if (!used[i]) next.push_back(factors[i]);
      }
      factors = std::move(next);
    }
  }
  if (!changed) return std::nullopt;
  return factors.size() == 1 ? factors.front() : make_mul(factors);
}

Expression replace_children(const Expression& expression,
                            const std::vector<Replacement>& replacements) {
  if (ast_arg_count(expression) == 0) return expression;
  std::vector<Expression> rebuilt;
  bool changed = false;
  rebuilt.reserve(ast_arg_count(expression));
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
    const Expression child = ast_arg_at(expression, i);
    const Expression fresh = replace_deep(child, replacements);
    changed = changed || !(fresh == child);
    rebuilt.push_back(std::move(fresh));
  }
  const Expression result = changed ? Expression(rebuild_node(expression, rebuilt, "substitute"))
                                    : expression;
  if (result.type() == identity_of(AlgebraicNodeType::Mul))
    if (const auto patterned = mul_pattern_replace(result, replacements)) return *patterned;
  return result;
}

// --- [DEC-05 fase 1 / COR-05] Receptáculo de GuardedExpression --------------------
// A condição viaja JUNTO da forma: cada hypothesis passa pelo MESMO reemplazo; se um
// Nonzero colapsa a Nonzero(0), o ponto foi vetado pelo dominio -> ausencia explicita.

constexpr std::size_t kCollapseBudget = 4096;

/**
 * @details Transporta uma hipótese pela mesma substituição aplicada à expressão guardada.
 * @param item Hipótese transportada.
 * @param replacements Substituições aplicadas ao sujeito e aos lados.
 * @return Hipótese com sujeito e lados substituídos.
 */
Assumption push_assumption(const Assumption& item, const std::vector<Replacement>& replacements) {
  Assumption out = item;
  if (!out.subject.is_null()) out.subject = replace_deep(out.subject, replacements);
  if (!out.lhs.is_null()) out.lhs = replace_deep(out.lhs, replacements);
  if (!out.rhs.is_null()) out.rhs = replace_deep(out.rhs, replacements);
  return out;
}

/**
 * @details Testa se uma condição Nonzero colapsa a zero sob canonicalização.
 * @param mapped Condição transportada.
 * @return true somente quando o sujeito é polinômio canônico zero; ausência de prova não implica colapso.
 */
bool condition_collapsed(const Assumption& mapped) {
  if (mapped.kind != PredicateKind::Nonzero || mapped.subject.is_null()) return false;
  CanonBudget budget{kCollapseBudget};
  const auto poly = canon_polynomial(mapped.subject, Assumptions(), budget);
  if (!poly) return false;
  return canon_is_zero(*poly);
}

/**
 * @details Transporta um conjunto de condições pela substituição rejeitando pontos vetados.
 * @param conditions Condições transportadas.
 * @param replacements Substituições aplicadas a cada condição.
 * @return Condições transportadas quando nenhuma Nonzero colapsa a zero; nullopt quando um ponto cai dentro do domínio vetado.
 */
std::optional<Assumptions> pushed_conditions(const Assumptions& conditions,
                                             const std::vector<Replacement>& replacements) {
  Assumptions out;
  for (const Assumption& item : conditions.items()) {
    const Assumption mapped = push_assumption(item, replacements);
    if (condition_collapsed(mapped)) return std::nullopt;   // ponto vetado pelo dominio
    if (item.kind != PredicateKind::Nonzero || !out.has_nonzero(mapped.subject))
      out = out.with(mapped);
  }
  return out;
}

// nonzero_item: versão única em internal/nonzero_canon.hpp (detail::nonzero_item).

/**
 * @details Registra Nonzero dos denominadores novos introduzidos pela substituição.
 * @param conditions Condições existentes.
 * @param result Resultado da substituição.
 * @return Condições acrescidas com Nonzero de denominadores sem condição prévia.
 */
Assumptions cover_result_denominators(const Assumptions& conditions, const Expression& result) {
  std::vector<Expression> denominators;
  algebra_detail::collect_denominators(result, denominators);
  Assumptions out = conditions;
  for (const Expression& denominator : denominators)
    if (!out.has_nonzero(denominator) && !out.has_positive(denominator))
      out = out.with(detail::nonzero_item(denominator));
  return out;
}

/**
 * @details Substitui em uma expressão guardada transportando e completando suas condições de domínio.
 * @param guarded Expressão acompanhada de condições.
 * @param replacements Substituições aplicadas à expressão e às condições.
 * @return GuardedExpression com a substituição e as condições atualizadas; nullopt para entrada nula ou ponto vetado.
 */
std::optional<GuardedExpression> substitute_guarded(const GuardedExpression& guarded,
                                                    const std::vector<Replacement>& replacements) {
  if (guarded.expression.is_null()) return std::nullopt;   // malformado: ausencia honesta
  const auto conditions = pushed_conditions(guarded.conditions, replacements);
  if (!conditions) return std::nullopt;                    // substituicao cai no dominio vetado
  const Expression fresh = replace_deep(guarded.expression, replacements);
  return GuardedExpression{fresh, cover_result_denominators(*conditions, fresh)};
}

}  // namespace

namespace {

constexpr std::size_t kCanonBudget = 4096;

/**
 * @details Separa uma expressão racional em numerador e denominador canônicos.
 * @param expression Expressão decomposta.
 * @return Par numerador e denominador após redução; nullopt fora do domínio racional.
 */
std::optional<std::pair<Expression, Expression>> split_fraction(const Expression& expression) {
  if (expression.is_null() || has_fn_node(expression)) return std::nullopt;
  CanonBudget budget{kCanonBudget};
  auto fn = algebra_detail::rf_from_expr(expression, Assumptions{}, budget);
  if (!fn) return std::nullopt;
  fn = algebra_detail::rf_reduce(*fn, budget);
  CanonBudget atom_budget{kCanonBudget};
  auto atoms = algebra_detail::collect_atoms(expression, atom_budget);
  // Zero/constante nao tem atomos; mapa vazio basta (render_poly recusa Chaves arvoresicas
  // nao registradas -> ausencia honesta, nunca segunda verdade sobre a forma).
  const algebra_detail::AtomMap registry = atoms ? *atoms : algebra_detail::AtomMap{};
  auto num = algebra_detail::render_poly(fn->num, registry);
  auto den = algebra_detail::render_poly(fn->den, registry);
  if (!num || !den) return std::nullopt;
  return std::make_pair(*num, *den);
}

}  // namespace

/**
 * @details Obtém o numerador da fração canônica de uma expressão.
 * @param expression Expressão consultada.
 * @return Numerador quando há fração canônica; Expression nulo caso contrário.
 */
Expression numerator(const Expression& expression) {
  const auto parts = split_fraction(expression);
  return parts ? parts->first : Expression();
}

std::optional<Expression> try_numerator(const Expression& expression) {
  const auto parts = split_fraction(expression);
  return parts ? std::optional<Expression>{parts->first} : std::nullopt;
}

/**
 * @details Obtém o denominador da fração canônica de uma expressão.
 * @param expression Expressão consultada.
 * @return Denominador quando há fração canônica; Expression nulo caso contrário.
 */
Expression denominator(const Expression& expression) {
  const auto parts = split_fraction(expression);
  return parts ? parts->second : Expression();
}

std::optional<Expression> try_denominator(const Expression& expression) {
  const auto parts = split_fraction(expression);
  return parts ? std::optional<Expression>{parts->second} : std::nullopt;
}

/**
 * @details Seleciona uma parte de uma expressão segundo posição, fim, todos ou intervalo.
 * @param expression Expressão cujas partes diretas são selecionadas.
 * @param index Índice da seleção.
 * @return Parte selecionada via select_part.
 */
Result<Expression> part(const Expression& expression, const Index& index) {
  return select_part(expression, index);
}

/**
 * @details Seleciona a primeira parte de uma expressão.
 * @param expression Expressão consultada.
 * @return Primeira parte via part(expression, position(1)).
 */
Result<Expression> first(const Expression& expression) { return part(expression, position(1)); }

/**
 * @details Seleciona a última parte de uma expressão.
 * @param expression Expressão consultada.
 * @return Última parte via part(expression, from_end(1)).
 */
Result<Expression> last(const Expression& expression) {
  return part(expression, from_end(1));
}

/**
 * @details Aplica uma sequência de índices a uma expressão propagando erros.
 * @param expression Expressão inicial.
 * @param indices Índices aplicados em ordem.
 * @return Expressão final após todos os passos; Error do primeiro passo que falhar.
 */
Result<Expression> part_path(const Expression& expression, std::initializer_list<Index> indices) {
  Expression current = expression;
  for (const Index& index : indices) {
    const auto next = part(current, index);
    if (!ok(next)) return error_of(next);   // propaga o Error do passo — nunca descarta
    current = value_of(next);
  }
  return current;
}

/**
 * @details Conta os argumentos diretos de uma expressão.
 * @param e Expressão medida.
 * @return Número de argumentos diretos de ast_arg_count.
 */
long long length(const Expression& e) { return static_cast<long long>(ast_arg_count(e)); }

/**
 * @details Substitui profundamente pares origem e substituto em uma expressão.
 * @param expression Expressão percorrida.
 * @param replacements Pares aplicados.
 * @return Expressão com as substituições aplicadas sem avaliação.
 */
Expression substitute(const Expression& expression,
                      const std::initializer_list<Replacement>& replacements) {
  return replace_deep(expression, std::vector<Replacement>(replacements));
}

/**
 * @details Substitui profundamente pares origem e substituto em uma expressão.
 * @param expression Expressão percorrida.
 * @param replacements Pares aplicados.
 * @return Expressão com as substituições aplicadas sem avaliação.
 */
Expression substitute(const Expression& expression, const std::vector<Replacement>& replacements) {
  return replace_deep(expression, replacements);
}

/**
 * @details Substitui uma origem por um substituto em uma expressão.
 * @param expression Expressão percorrida.
 * @param from Origem substituída.
 * @param to Substituto.
 * @return Expressão com a substituição aplicada.
 */
Expression substitute(const Expression& expression, const Expression& from,
                      const Expression& to) {
  return substitute(expression, {Replacement{from, to}});
}

namespace {
// [C-F12] Troca de cabeça FnKind: recursão local que preserva argumentos e
// respeita Hold/Inactive/RootOf (inércia, como replace_deep).
Expression substitute_kind_tree(const Expression& expression, FnKind from, FnKind to) {
  if (expression.is_null() || from == to) return expression;
  if (is_any_of(expression.type(), EvaluationNodeType::Hold, EvaluationNodeType::Inactive) ||
      is_kind(expression.type(), AlgebraicNodeType::RootOf))
    return expression;
  if (ast_arg_count(expression) == 0) return expression;
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
    const Expression child = ast_arg_at(expression, i);
    const Expression next = substitute_kind_tree(child, from, to);
    changed = changed || next != child;
    children.push_back(next);
  }
  Expression result = changed ? Expression(rebuild_node(expression, children, "substitute"))
                              : expression;
  if (result.type() == identity_of(FunctionalNodeType::Fn) && result.fn_kind() == from &&
      result.fn_kind() != FnKind::None)
    return make_fn(to, children);
  return result;
}
}  // namespace

Expression substitute(const Expression& expression, FnKind from, FnKind to) {
  if (from == FnKind::None || to == FnKind::None) return expression;
  return substitute_kind_tree(expression, from, to);
}

/**
 * @details Avalia um alvo aplicando uma substituição por vez preservando posições.
 * @param target Alvo avaliado.
 * @param replacements Substituições aplicadas uma a uma.
 * @param simplify_results Flag para simplificar cada resultado.
 * @return Um valor por Replacement, na ordem; entrada nula para ausência de substituição.
 */
std::vector<Expression> evaluate_at_replacements(
    const Expression& target, const std::vector<Replacement>& replacements,
    bool simplify_results) {
  std::vector<Expression> values;
  values.reserve(replacements.size());
  for (const Replacement& replacement : replacements) {
    const Expression sub = substitute(target, std::vector<Replacement>{replacement});
    if (sub.is_null()) {
      values.push_back(Expression());
      continue;
    }
    if (!simplify_results) {
      values.push_back(sub);
      continue;
    }
    const Expression simp = simplify(sub);
    values.push_back(simp.is_null() ? sub : simp);
  }
  return values;
}

/**
 * @details Substitui em uma expressão guardada transportando suas condições.
 * @param guarded Expressão guardada.
 * @param replacements Pares aplicados.
 * @return GuardedExpression com o resultado guardado; GuardedExpression nulo e vazio em ausência explícita.
 */
GuardedExpression substitute(const GuardedExpression& guarded,
                             const std::initializer_list<Replacement>& replacements) {
  const auto result = substitute_guarded(guarded, std::vector<Replacement>(replacements));
  return result ? *result : GuardedExpression{};
}

/**
 * @details Substitui em uma expressão guardada transportando suas condições.
 * @param guarded Expressão guardada.
 * @param replacements Pares aplicados.
 * @return GuardedExpression com o resultado guardado; GuardedExpression nulo e vazio em ausência explícita.
 */
GuardedExpression substitute(const GuardedExpression& guarded,
                             const std::vector<Replacement>& replacements) {
  const auto result = substitute_guarded(guarded, replacements);
  return result ? *result : GuardedExpression{};
}

/**
 * @details Substitui uma origem por um substituto em uma expressão guardada.
 * @param guarded Expressão guardada.
 * @param from Origem substituída.
 * @param to Substituto.
 * @return GuardedExpression com a substituição transportada.
 */
GuardedExpression substitute(const GuardedExpression& guarded, const Expression& from,
                             const Expression& to) {
  return substitute(guarded, {Replacement{from, to}});
}

// ---------------------------------------------------------------------------
// T02/COR-03 — POLITICIZAÇÃO NUMÉRICA de n_evaluate (decisão registrada aqui).
//
// O que conta como "literal puro": árvore SEM nenhum átomo Symbol. Qualquer símbolo livre
// curto-circuta para identidade — nunca se inventa valor para o que é simbólico (pins:
// tests/api_shape_test.cpp, tests/usage_scenarios_test.cpp, trig_structural pinam isso).
// Descemos SOMENTE por Add/Mul/Pow/Fn/Complex; formas opacas (Hold, Inactive, Piecewise,
// Lambda, Apply, Derivative, RootOf, List, Extended, funções custom) NUNCA são atravessadas,
// mesmo puras — avaliação não abre involucros de segurança/inércia.
//
// Inteiros/racionais avaliam EXATAMENTE (+,-,*,potência inteira, divisão com denominador
// não-nulo) via canon_rat_* de internal/poly_canon: NUNCA passa por double. Constantes pi/e/i
// são folhas sem valor conhecido no núcleo: permanecem intactas dentro da árvore reconstruída.
//
// Como um valor aproximado é representado: ÚNICO caminho é o nó explícito approximate()
// (ilha opt-in D29). Quando uma operação exige ponto flutuante — função transcendental sobre
// literal, potência fracionária de base positiva, mistura com Numeric já na AST — devolvemos
// approximate(Numeric); JAMAIS fabricamos um Rational falso a partir de um double. A escolha
// conservadora (aproximar só quando unavoidable, com nó de tipo distinto) preserva a fronteira
// exato/aproximado que numeric_value.hpp existe para proteger.
//
// Ausência honesta: pedido malformado (divisão por zero, log(x<=0), arcsin(|x|>1), resultado
// NaN/Inf, expoente gigante fora do teto) devolve Expression() NO MÁXIMO NÍVEL — nunca exceção.
// Subelementos apenas "não dobráveis" (pi, gamma(3), 0^0, exponencial enorme) ficam intactos.
// Gaps adiados e documentados nos testes: aritmética complexa entre dois Complex, Gamma/Erf,
// 0^0, racionais além de long long não sobem para double, derivada/integral numéricas vivem
// no módulo numeric (fora daqui).
// ---------------------------------------------------------------------------

namespace {

// Visão double defensiva: Numeric direto; Rational via num_detail::rational_to_double
// (dona única — trata magnitudes além de long long via decimal, não falha como a cópia
// local anterior, que exigia fits_long_long nos dois lados).
struct DoubleView { bool ok = false; double value = 0.0; };

/**
 * @details Converte um racional em visão double defensiva.
 * @param value Racional convertido.
 * @return DoubleView válida quando a conversão é possível; inválida caso contrário.
 */
DoubleView rational_to_double(const Rational& value) {
  const auto converted = num_detail::rational_to_double(value);
  return converted ? DoubleView{true, *converted} : DoubleView{};
}

/**
 * @details Lê um valor numérico ou racional como visão double defensiva.
 * @param value Expressão lida.
 * @return DoubleView válida para Numeric ou racional convertível; inválida caso contrário.
 */
DoubleView as_approximate_double(const Expression& value) {
  if (value.type() == identity_of(NumericNodeType::Approximate)) return {true, value.numeric_payload()};
  const auto rat = value.try_rational();
  return rat ? rational_to_double(*rat) : DoubleView{};
}

/**
 * @details Acumula um filho numérico em uma soma ou produto exato ou aproximado.
 * @param is_add Flag de soma em vez de produto.
 * @param approx_mode Modo aproximado promovido.
 * @param exact_acc Acumulador racional exato.
 * @param approx_acc Acumulador double aproximado.
 * @param child Filho acumulado.
 * @return false quando o filho não é numérico ou a promoção exata estoura; true após acumular.
 */
bool linear_approximate_step(bool is_add, bool& approx_mode, Rational& exact_acc,
                 double& approx_acc, const Expression& child) {
  if (!approx_mode && child.type() == identity_of(NumericNodeType::Approximate)) {
    const DoubleView promoted = rational_to_double(exact_acc);
    if (!promoted.ok) return false;
    approx_acc = is_add ? approx_acc + promoted.value : approx_acc * promoted.value;
    approx_mode = true;
  }
  if (child.type() == identity_of(NumericNodeType::Approximate)) {
    const double v = child.numeric_payload();
    approx_acc = is_add ? approx_acc + v : approx_acc * v;
    return true;
  }
  const auto rat = child.try_rational();
  if (!rat) return false;
  if (approx_mode) {
    const DoubleView view = rational_to_double(*rat);
    if (!view.ok) return false;
    approx_acc = is_add ? approx_acc + view.value : approx_acc * view.value;
    return true;
  }
  exact_acc = is_add ? canon_rat_add(exact_acc, *rat) : canon_rat_mul(exact_acc, *rat);
  return true;
}

// Tri-estado da dobra numérica: antes, `std::optional<Expression>` com nulo
// engajado (overflow / divisão por zero / domínio) vs nullopt (fora da tabela)
// — distinguível só por quem conhecia a convenção. FoldResult torna os três
// desfechos explícitos; Absent vira ausência honesta na fronteira n_evaluate,
// NotApplicable reconstrói o nó com os filhos avaliados.
struct FoldResult {
  enum class Kind { Value, Absent, NotApplicable } kind;
  Expression value;   // significativo só quando kind == Kind::Value
};

/**
 * @details Dobra uma soma ou produto de filhos já avaliados.
 * @param is_add Flag de soma em vez de produto.
 * @param children Filhos avaliados.
 * @return Value com o dobrado exato ou aproximado; NotApplicable quando nenhum
 * filho dobra; Absent para overflow do double.
 */
FoldResult fold_linear(bool is_add, const std::vector<Expression>& children) {
  if (children.empty()) return {FoldResult::Kind::NotApplicable, Expression()};
  Rational exact_acc{};                 // neutro aditivo/multiplicativo (0 / 1)
  if (!is_add) exact_acc = Rational{Integer{1}};
  double approx_acc = is_add ? 0.0 : 1.0;
  bool approx_mode = false;
  for (const Expression& child : children)
    if (!linear_approximate_step(is_add, approx_mode, exact_acc, approx_acc, child))
      return {FoldResult::Kind::NotApplicable, Expression()};
  if (!approx_mode) return {FoldResult::Kind::Value, canon_rat_expr(exact_acc)};
  if (!std::isfinite(approx_acc)) return {FoldResult::Kind::Absent, Expression()};   // overflow IEEE
  return {FoldResult::Kind::Value, approximate(Numeric{approx_acc})};
}

/**
 * @details Eleva uma base racional a expoente inteiro exato.
 * @param base Base racional.
 * @param expo Expoente inteiro.
 * @return Potência exata; nullopt para 0^0 ou magnitude acima de 8191.
 */
FoldResult fold_rat_int_pow(const Rational& base, const Rational& expo) {
  if (expo.is_zero())
    return base.is_zero() ? FoldResult{FoldResult::Kind::NotApplicable, Expression()}
                          : FoldResult{FoldResult::Kind::Value, number(1)};
  const Integer& magnitude = expo.numerator().abs();
  if (magnitude.bit_length() > 13) return {FoldResult::Kind::NotApplicable, Expression()};  // |n| <= 8191
  const unsigned exp = static_cast<unsigned>(magnitude.to_long_long());
  const Integer num = base.numerator().pow(exp);
  const Integer den = base.denominator().pow(exp);
  if (expo.is_negative()) {
    if (base.is_zero()) return {FoldResult::Kind::Absent, Expression()};   // divisão por zero
    return {FoldResult::Kind::Value, canon_rat_expr(Rational{den, num})};  // (n/d)^-m = d^m/n^m
  }
  return {FoldResult::Kind::Value, canon_rat_expr(Rational{num, den})};
}

/**
 * @details Avalia uma potência pós-avaliação exata ou via double.
 * @param base Base avaliada.
 * @param expo Expoente avaliado.
 * @return Potência exata para base racional e expoente inteiro; aproximada via double em domínio real finito; Expression nula para resultado não finito.
 */
FoldResult fold_pow(const Expression& base, const Expression& expo) {
  const auto integral = expo.try_rational();
  if (integral && integral->is_zero() && !is_extended(base)) {
    // a^0 -> 1 para base não-zero (convenção CAS; 0^0 e bases estendidas
    // seguem os caminhos abaixo / extended_pow_value). Base zero em qualquer
    // representação (racional, aproximada ~0.0 ou complexa 0+0i) NÃO dobra
    // para 1 — a checagem só-racional deixava (0+0i)^0 virar 1.
    const auto is_zero_base = [&]() -> bool {
      if (const auto r = base.try_rational(); r) return r->is_zero();
      if (base.type() == identity_of(NumericNodeType::Approximate)) return base.numeric_payload() == 0.0;
      if (is_complex_number(base)) {
        const auto re = complex_real_part(base);
        const auto im = complex_imaginary_part(base);
        if (!re || !im) return false;
        const auto part_zero = [](const Expression& part) -> bool {
          if (const auto r = part.try_rational(); r) return r->is_zero();
          return part.type() == identity_of(NumericNodeType::Approximate) && part.numeric_payload() == 0.0;
        };
        return part_zero(*re) && part_zero(*im);
      }
      return false;
    };
    if (!is_zero_base()) return {FoldResult::Kind::Value, number(1)};
  }
  if (base.type() == identity_of(NumericNodeType::Rational) && integral && integral->is_integer())
    return fold_rat_int_pow(base.rational_value(), *integral);
  // [SHC-108/111 / BUG-22] 0^(r>0) RACIONAL é EXATO 0 — sem isto caía no double e
  // n_evaluate publicava ~0.000000 (aproximado). Expoente <= 0 segue abaixo: 0^0 é
  // DEC-13 (recusado) e 0^-n vira inf -> ausência honesta.
  if (integral && integral->sign() > 0) {
    bool base_zero = false;
    if (const auto base_rat = base.try_rational())
      base_zero = base_rat->is_zero();
    else if (is_complex_number(base)) {
      // Zero gaussiano (0+0i), mesma representação que o guarda 0^0 acima.
      const auto re = complex_real_part(base);
      const auto im = complex_imaginary_part(base);
      const auto part_zero = [](const Expression& part) {
        if (const auto r = part.try_rational(); r) return r->is_zero();
        return part.type() == identity_of(NumericNodeType::Approximate) &&
               part.numeric_payload() == 0.0;
      };
      base_zero = re && im && part_zero(*re) && part_zero(*im);
    }
    if (base_zero) return {FoldResult::Kind::Value, number(0)};
  }
  const DoubleView b = as_approximate_double(base);
  const DoubleView x = as_approximate_double(expo);
  if (!b.ok || !x.ok) return {FoldResult::Kind::NotApplicable, Expression()};
  if (b.value == 0.0 && x.value == 0.0) return {FoldResult::Kind::NotApplicable, Expression()};   // 0^0 segue a política exata
  const double result = std::pow(b.value, x.value);
  if (!std::isfinite(result)) return {FoldResult::Kind::Absent, Expression()};   // NaN/Inf -> ausência honesta
  return {FoldResult::Kind::Value, approximate(Numeric{result})};
}

/**
 * @details Avalia Sign, Abs ou Floor exatos sobre um racional.
 * @param kind Função avaliada.
 * @param arg Argumento racional.
 * @return Resultado exato; nullopt quando o argumento não é racional ou a espécie não é exata.
 */
std::optional<Expression> fold_fn_exact(FnKind kind, const Expression& arg) {
  const auto rat = arg.try_rational();
  if (!rat) {
    // Abs gaussiano exato (Complex de partes racionais ou Add/Mul em Q(i)):
    // |re+im·I| = sqrt(re²+im²), raiz exata quando quadrado perfeito.
    if (kind == FnKind::Abs) return complex_abs(arg);
    return std::nullopt;
  }
  switch (kind) {
    case FnKind::Sign: return number(rat->sign());
    case FnKind::Abs:
      return canon_rat_expr(rat->is_negative() ? canon_rat_neg(*rat) : *rat);
    case FnKind::Floor: {
      // Truncamento só erra para NEGATIVOS: trunc(-3.5) = -3 mas floor = -4. Para positivos
      // trunc já é piso, então o ajuste só desce (nunca sobe).
      const Integer quotient = rat->numerator() / rat->denominator();   // truncado
      Rational floored{quotient};
      if (floored > *rat) floored = canon_rat_add(floored, Rational{Integer{-1}});
      return canon_rat_expr(floored);
    }
    case FnKind::Ceiling: {
      // Espelho do Floor: trunc(-3.5) = -3 já é teto; para positivos com fração,
      // o teto sobe um (trunc(3.5)=3 -> 4). Sem este caso, n_evaluate(ceiling(r))
      // caía no caminho aproximado em vez do valor exato.
      const Integer quotient = rat->numerator() / rat->denominator();   // truncado
      Rational ceiled{quotient};
      if (ceiled < *rat) ceiled = canon_rat_add(ceiled, Rational{Integer{1}});
      return canon_rat_expr(ceiled);
    }

    case FnKind::None:

    case FnKind::Sin:

    case FnKind::Cos:

    case FnKind::Tan:

    case FnKind::ArcSin:

    case FnKind::ArcCos:

    case FnKind::ArcTan:

    case FnKind::Sinh:

    case FnKind::Cosh:

    case FnKind::Tanh:

    case FnKind::Exp:

    case FnKind::Log:

    case FnKind::Gamma:

    case FnKind::Erf:








    case FnKind::BigO:





    case FnKind::Binomial:

    case FnKind::HarmonicNumber:

    case FnKind::Zeta:

    case FnKind::PolyGamma:

    case FnKind::Beta:

    case FnKind::Si:

    case FnKind::Ei:

    case FnKind::LambertW:

    case FnKind::LambertWm1:

    case FnKind::ZetaDeriv:

    default: return std::nullopt;
  }
}

/**
 * @details Avalia funções transcendentes sobre literal totalmente avaliado via double.
 * @param kind Função avaliada.
 * @param arg Argumento avaliado.
 * @return Aproximação double; Expression nula para domínio violado ou resultado não finito; nullopt para espécie fora da tabela.
 */
FoldResult fold_fn_trans(FnKind kind, const Expression& arg) {
  const DoubleView v = as_approximate_double(arg);
  if (!v.ok) return {FoldResult::Kind::NotApplicable, Expression()};
  const num_detail::FnDigitization digitized = num_detail::digitize_fn(kind, v.value);
  switch (digitized.status) {
    case num_detail::FnDigitization::Status::Value:
      return {FoldResult::Kind::Value, approximate(Numeric{digitized.value})};
    case num_detail::FnDigitization::Status::DomainError:
      return {FoldResult::Kind::Absent, Expression()};
    case num_detail::FnDigitization::Status::Unsupported:
      return {FoldResult::Kind::NotApplicable, Expression()};
  }
  return {FoldResult::Kind::NotApplicable, Expression()};
}

/**
 * @details Declaração antecipada do despachante de avaliação numérica recursiva.
 * @param expression Nó avaliado.
 * @return Nó avaliado para Add, Mul, Pow, Fn e Complex; entrada preservada para os demais tipos.
 */
std::optional<Expression> eval_numeric_node(const Expression& expression);

/**
 * @details Avalia recursivamente os filhos de um nó bottom-up registrando se houve mudança.
 * @param source Nó cujos filhos são avaliados.
 * @return Par com os filhos avaliados e a marca de mudança; nullopt quando um filho é ausência.
 */
std::optional<std::pair<std::vector<Expression>, bool>> eval_children(
    const Expression& source) {
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(source); ++i) {
    const Expression child = ast_arg_at(source, i);
    const auto evaluated = eval_numeric_node(child);
    if (!evaluated) return std::nullopt;
    changed = changed || !(*evaluated == child);
    children.push_back(*evaluated);
  }
  return std::make_pair(std::move(children), changed);
}

/**
 * @details Avalia um nó Add ou Mul dobrando somas e produtos numéricos lineares quando possível.
 * @param source Nó Add ou Mul avaliado.
 * @return Forma dobrada ou nó reconstruído com os filhos avaliados; Expression nula quando um filho é ausência.
 */
std::optional<Expression> eval_add_or_mul(const Expression& source) {
  const auto evaluated = eval_children(source);
  if (!evaluated) return std::nullopt;
  const auto& [children, changed] = *evaluated;
  const FoldResult folded = fold_linear(source.type() == identity_of(AlgebraicNodeType::Add), children);
  if (folded.kind == FoldResult::Kind::Absent) return std::nullopt;
  if (folded.kind == FoldResult::Kind::Value) return folded.value;
  return changed ? std::optional<Expression>{Expression(rebuild_node(source, children, "n_evaluate"))}
                 : std::optional<Expression>{source};
}

/**
 * @details Avalia um nó Pow dobrando a potência numérica de dois argumentos quando possível.
 * @param source Nó Pow avaliado.
 * @return Potência dobrada ou nó reconstruído com os filhos avaliados; Expression nula quando um filho é ausência.
 */
std::optional<Expression> eval_pow_node(const Expression& source) {
  const auto evaluated = eval_children(source);
  if (!evaluated) return std::nullopt;
  const auto& [children, changed] = *evaluated;
  if (children.size() == 2) {
    const FoldResult folded = fold_pow(children[0], children[1]);
    if (folded.kind == FoldResult::Kind::Absent) return std::nullopt;
    if (folded.kind == FoldResult::Kind::Value) return folded.value;
  }
  return changed ? std::optional<Expression>{Expression(rebuild_node(source, children, "n_evaluate"))}
                 : std::optional<Expression>{source};
}

/**
 * @details Avalia um nó de função builtin de um argumento dobrando valores exatos ou transcendentais.
 * @param source Nó Fn avaliado.
 * @return Valor dobrado ou nó reconstruído com os filhos avaliados; Expression nula quando um filho é ausência.
 */
std::optional<Expression> eval_fn_node(const Expression& source) {
  const auto evaluated = eval_children(source);
  if (!evaluated) return std::nullopt;
  const auto& [children, changed] = *evaluated;
  const auto kind = source.try_fn_kind();
  /* [NODE-UNION] identity só existe em nó Fn: o portão por tipo agora é OBRIGATÓRIO (antes a
   * leitura sem guarda tocava bytes alheios na união). Semântica preservada: kind presente
   * implica Fn; fora disso "builtin" é falso e a condição abaixo nem chega em *kind. */
  const bool builtin = kind.has_value() && source.node()->fn_payload_ref().identity.empty();   // fn custom: forma opaca
  if (kind && children.size() == 1 && builtin && *kind != FnKind::None) {
    if (auto folded = fold_fn_exact(*kind, children[0])) return folded;
    const FoldResult trans = fold_fn_trans(*kind, children[0]);
    if (trans.kind == FoldResult::Kind::Absent) return std::nullopt;
    if (trans.kind == FoldResult::Kind::Value) return trans.value;
  }
  return changed ? std::optional<Expression>{Expression(rebuild_node(source, children, "n_evaluate"))}
                 : std::optional<Expression>{source};
}

/**
 * @details Avalia apenas as partes internas de um nó Complex sem aritmética entre complexos.
 * @param source Nó Complex avaliado.
 * @return Nó reconstruído com as partes avaliadas; Expression nula quando uma parte é ausência.
 */
std::optional<Expression> eval_complex_node(const Expression& source) {
  const auto evaluated = eval_children(source);
  if (!evaluated) return std::nullopt;
  const auto& [children, changed] = *evaluated;
  // Sem aritmética ENTRE Complex (gap registrado): só as partes internas dobram.
  return changed ? std::optional<Expression>{Expression(rebuild_node(source, children, "n_evaluate"))}
                 : std::optional<Expression>{source};
}

/**
 * @details Avalia um nó numérico recursivamente despachando por tipo.
 * @param expression Nó avaliado.
 * @return Nó avaliado para Add, Mul, Pow, Fn e Complex; entrada preservada para os demais tipos.
 */
std::optional<Expression> eval_numeric_node(const Expression& expression) {
  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expression.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expression.type().subtype)) {
        case NumericNodeType::Complex:
          return eval_complex_node(expression);
          break;
        case NumericNodeType::Rational:
          return expression;
          break;
        case NumericNodeType::Approximate:
          return expression;
          break;
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expression.type().subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant:
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expression.type().subtype)) {
        case AlgebraicNodeType::Add:
          return eval_add_or_mul(expression);
          break;
        case AlgebraicNodeType::Mul:
          return eval_add_or_mul(expression);
          break;
        case AlgebraicNodeType::Pow:
          return eval_pow_node(expression);
          break;
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expression.type().subtype)) {
        case FunctionalNodeType::Fn:
          return eval_fn_node(expression);
          break;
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
        case LinearAlgebraNodeType::Tensor:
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
    case NodeFamily::Quantum:
      switch (static_cast<QuantumNodeType>(expression.type().subtype)) {
        case QuantumNodeType::Commutator:
        case QuantumNodeType::AntiCommutator:
        case QuantumNodeType::Adjoint:
        case QuantumNodeType::TensorProduct:
        case QuantumNodeType::Count: break;
      }
      break;
    case NodeFamily::Count: break;
  }
  return expression;  // demais tipos: entrada preservada (documentado no doc-comment)
}

}  // namespace

/**
 * @details Avalia numericamente uma árvore literal pura bottom-up.
 * @param expression Expressão avaliada.
 * @return Resultado dobrado; entrada preservada quando há símbolo livre; Expression nulo para ausência honesta.
 */
Expression n_evaluate(const Expression& expression) {
  if (expression.is_null()) return expression;
  // Símbolo livre em qualquer parte => identidade total (pin das suites api_shape/usage/trig).
  if (has_free_symbol(expression)) return expression;
  // Literal puro: dobra bottom-up; Expression() = AUSÊNCIA honesta de resultado numérico
  // (divisão por zero, domínio violado, overflow) — nunca exceção, nunca palpite.
  // Fronteira: nullopt interno vira Expression() nula só aqui, na face pública.
  return eval_numeric_node(expression).value_or(Expression());
}

/**
 * @details Avalia numericamente uma árvore literal pura ignorando hipóteses explicitamente.
 * @param expression Expressão avaliada.
 * @param assumptions Premissas ignoradas pela política atual.
 * @return Mesmo resultado de n_evaluate(expression) sem hipóteses.
 */
Expression n_evaluate(const Expression& expression, const Assumptions&) {
  return n_evaluate(expression);
}

FrontierReport n_evaluate_report(const Expression& expression) {
  if (expression.is_null())
    return FrontierReport{Expression(), FailureKind::InvalidArgument, FailureDetail::NullExpression};
  const Expression value = n_evaluate(expression);
  if (value.is_null())
    return FrontierReport{expression, FailureKind::NotSupported, FailureDetail::None};
  return FrontierReport{value, FailureKind::None, FailureDetail::None};
}

FrontierReport n_evaluate_report(const Expression& expression, const Assumptions& assumptions) {
  if (expression.is_null())
    return FrontierReport{Expression(), FailureKind::InvalidArgument, FailureDetail::NullExpression};
  const Expression value = n_evaluate(expression, assumptions);
  if (value.is_null())
    return FrontierReport{expression, FailureKind::NotSupported, FailureDetail::None};
  return FrontierReport{value, FailureKind::None, FailureDetail::None};
}

}  // namespace symmath
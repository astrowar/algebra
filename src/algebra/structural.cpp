// Operacoes estruturais: extracao de partes REAL (contrato escrito em core/index.hpp) e
// substituicao profunda REAL via Replacement. numerator/denominator ganham EXTRACAO REAL de
// fracao (T01/F3b): canon unico (internal/poly_canon + algebra/simplify_detail), denominador
// reduzido por gcd quando ha UM atom compartilhado; fora do dominio racional -> NULL explicito
// (politica registrada em docs/module_interaction_findings.md F3c). Stub honesto remanescente:
// evaluate_numeric exige politicizacao numerica (T02) — ver docs/TODO.md.
#include "symmath/algebra/structural.hpp"

#include "algebra/simplify_detail.hpp"

#include "internal/node_build.hpp"

#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace symmath {

namespace {

// Span inclusivo: a > b eh selecao VAZIA (nao erro); limites fora do alvo sao ausencia.
Expression span_part(const std::vector<Expression>& parts, const Index& index) {
  const long long size = static_cast<long long>(parts.size());
  if (index.start > index.stop) return list({});
  if (index.start < 1 || index.stop > size) return Expression();
  return list(std::vector<Expression>(parts.begin() + index.start - 1,
                                      parts.begin() + index.stop));
}

Expression select_part(const Expression& expression, const Index& index) {
  const auto parts = expression.args();
  const long long size = static_cast<long long>(parts.size());
  switch (index.kind) {
    case IndexKind::Position:
      return index.start <= size ? parts[static_cast<std::size_t>(index.start - 1)] : Expression();
    case IndexKind::FromEnd:
      return index.start <= size ? parts[static_cast<std::size_t>(size - index.start)]
                                 : Expression();
    case IndexKind::All:
      return parts.empty() ? Expression() : list(parts);
    case IndexKind::Span:
      return span_part(parts, index);
  }
  return Expression();
}

// Substituicao profunda SEM avaliacao: no igual a algum `from` vira `to`; nos restantes
// sao reconstruidos com os filhos trocados, preservando payloads do no (fn_identity,
// extended_kind, numeric_payload). Reescrita tambem nao desce dentro de um no que casou.
Expression replace_children(const Expression& expression,
                            const std::vector<Replacement>& replacements);

Expression replace_deep(const Expression& expression,
                        const std::vector<Replacement>& replacements) {
  if (expression.is_null()) return expression;
  for (const Replacement& replacement : replacements)
    if (expr_equal(expression, replacement.from)) return replacement.to;
  return replace_children(expression, replacements);
}

Expression replace_children(const Expression& expression,
                            const std::vector<Replacement>& replacements) {
  const auto children = expression.args();
  if (children.empty()) return expression;
  std::vector<Expression> rebuilt;
  bool changed = false;
  rebuilt.reserve(children.size());
  for (const Expression& child : children) {
    const Expression fresh = replace_deep(child, replacements);
    changed = changed || !(fresh == child);
    rebuilt.push_back(std::move(fresh));
  }
  if (!changed) return expression;
  // Reconstrução via o helper compartilhado (node_build): payload escalar por cópia do Node.
  return Expression(rebuild_node(expression, rebuilt, "substitute"));
}

}  // namespace

namespace {

constexpr std::size_t kCanonBudget = 4096;

// Aplicacao Fn na arvore torna a expressao nao-racional (transcendental como no P05
// sin(x)+x de polynomial.cpp); mesmo que o canon a trate como atomo, para EXTRAÇÃO de
// fracao a resposta honesta e ausencia — nunca palpite sobre a forma de sin/cos/gamma.
bool has_fn_node(const Expression& expression) {
  if (expression.type() == NodeType::Fn) return true;
  for (const Expression& arg : expression.args())
    if (has_fn_node(arg)) return true;
  return false;
}

// Extracao REAL de fracao via o normalizador UNICO (rf_from_expr/rf_reduce/render_poly).
// Convencao deterministica documentada em docs/API.md / TODO T01: num/den sao CanonPoly
// canonicos; o par passa por rf_reduce (cancelamento exato pelo gcd monico quando ha UM
// atom compartilhado — (x^2-4)/(x-2) canoniza para x+2 com denominator 1; fracao que
// sobrevive, ex. (x+y)/(x+z), devolve os FATORES reais). Fora do dominio rational
// (null, nos Fn, lista, piecewise...) -> nullopt; o chamador devolve NULL explicito.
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

Expression numerator(const Expression& expression) {
  const auto parts = split_fraction(expression);
  return parts ? parts->first : Expression();
}

Expression denominator(const Expression& expression) {
  const auto parts = split_fraction(expression);
  return parts ? parts->second : Expression();
}

Expression part(const Expression& expression, const Index& index) {
  return select_part(expression, index);
}

Expression first(const Expression& expression) { return part(expression, position(1)); }

Expression last(const Expression& expression) {
  return part(expression, from_end(1));
}

Expression part_path(const Expression& expression, std::initializer_list<Index> indices) {
  Expression current = expression;
  for (const Index& index : indices) {
    current = part(current, index);
    if (current.is_null()) return current;   // caminho intermediario ausente -> ausencia
  }
  return current;
}

long long length(const Expression& e) { return static_cast<long long>(e.args().size()); }

Expression substitute(const Expression& expression,
                      const std::initializer_list<Replacement>& replacements) {
  return replace_deep(expression, std::vector<Replacement>(replacements));
}

// Sobrecarga vetorial: SolutionSet::solutions é vector<vector<Replacement>>; esta é a ponte
// direta anunciada no header de solve.hpp (gr-X03 da auditoria cross-domain).
Expression substitute(const Expression& expression, const std::vector<Replacement>& replacements) {
  return replace_deep(expression, replacements);
}

Expression substitute(const Expression& expression, const Expression& from,
                      const Expression& to) {
  return substitute(expression, {Replacement{from, to}});
}

Expression evaluate_numeric(const Expression& expression) { return expression; }

Expression evaluate_numeric(const Expression& expression, const Assumptions&) { return expression; }

// GAP T02 (docs/TODO.md): avaliacao com controle de precision — pendente. A extracao real de
// numerador/denominador (T01/F3b) foi RESOLVIDA acima via canon unico; este stub restante e
// formalizado no relatorio da missao de inter-modulos.

}  // namespace symmath
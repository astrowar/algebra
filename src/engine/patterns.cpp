// ESQUELETO: padroes sao valores imutaveis, mas ainda nao casam nada.
#include "symmath/core/format.hpp"

#include "symmath/engine/patterns.hpp"

#include <algorithm>

namespace symmath {

const char* pattern_kind_name(PatternKind kind) {
  switch (kind) {
    case PatternKind::Any: return "any";
    case PatternKind::OfType: return "of-type";
    case PatternKind::Variable: return "variable";
    case PatternKind::Conditional: return "conditional";
    case PatternKind::Alternative: return "alternative";
    case PatternKind::OptionalPart: return "optional-part";
    case PatternKind::SequenceAny: return "sequence-any";
    case PatternKind::Satisfying: return "satisfying";
  }
  return "?";
}

Pattern any() {
  Pattern pattern;
  pattern.kind = PatternKind::Any;
  return pattern;
}

Pattern of_type(NodeType target) {
  Pattern pattern;
  pattern.kind = PatternKind::OfType;
  pattern.target = target;
  return pattern;
}

Pattern variable(Identifier name) {
  Pattern pattern;
  pattern.kind = PatternKind::Variable;
  pattern.name = std::move(name);
  return pattern;
}

Pattern conditional(Pattern inner, const NamedPredicate& predicate) {
  Pattern pattern;
  pattern.kind = PatternKind::Conditional;
  pattern.parts.push_back(std::move(inner));
  pattern.test = predicate.test;
  pattern.predicate_id = predicate.id;
  return pattern;
}

Pattern alternative(std::initializer_list<Pattern> branches) {
  Pattern pattern;
  pattern.kind = PatternKind::Alternative;
  pattern.parts.assign(branches.begin(), branches.end());
  return pattern;
}

Pattern optional(Pattern inner, Expression fallback) {
  Pattern pattern;
  pattern.kind = PatternKind::OptionalPart;
  pattern.parts.push_back(std::move(inner));
  pattern.fallback = fallback;
  return pattern;
}

Pattern sequence_any() {
  Pattern pattern;
  pattern.kind = PatternKind::SequenceAny;
  return pattern;
}

Pattern satisfying(const NamedPredicate& predicate) {
  Pattern pattern;
  pattern.kind = PatternKind::Satisfying;
  pattern.test = predicate.test;
  pattern.predicate_id = predicate.id;
  return pattern;
}


// Comparacao estrutural: ignora totalmente os predicados (closures nao sao
// comparaveis). Para decidir se dois padroes podem servir como chave, use
// pattern_equality(), que devolve Indeterminate quando falta identidade de predicado.
bool pattern_equal(const Pattern& left, const Pattern& right) {
  if (left.kind != right.kind || left.target != right.target) return false;
  if (!(left.name == right.name)) return false;
  if (left.parts.size() != right.parts.size()) return false;
  for (std::size_t i = 0; i < left.parts.size(); ++i)
    if (!pattern_equal(left.parts[i], right.parts[i])) return false;
  if (!left.fallback.is_null() || !right.fallback.is_null())
    return expr_equal(left.fallback, right.fallback);
  return true;
}

PatternEquality pattern_equality(const Pattern& left, const Pattern& right) {
  const bool anonymous_left = static_cast<bool>(left.test) && left.predicate_id.empty();
  const bool anonymous_right = static_cast<bool>(right.test) && right.predicate_id.empty();
  if (anonymous_left || anonymous_right) return PatternEquality::Indeterminate;
  if (!pattern_equal(left, right)) return PatternEquality::Different;
  // Estruturas iguais e identidades de predicado ausentes/iguais => mesmo padrao.
  if (left.predicate_id.empty() || right.predicate_id.empty())
    return PatternEquality::Equal;
  return left.predicate_id == right.predicate_id ? PatternEquality::Equal
                                                 : PatternEquality::Different;
}

const char* pattern_equality_name(PatternEquality equality) {
  switch (equality) {
    case PatternEquality::Equal: return "equal";
    case PatternEquality::Different: return "different";
    case PatternEquality::Indeterminate: return "indeterminate";
  }
  return "?";
}

// --- Correspondencia --------------------------------------------------------

void MatchResult::bind(Identifier name, Expression value) {
  bindings_.emplace_back(std::move(name), std::move(value));
  matched_ = true;
}

bool MatchResult::has(const Identifier& name) const {
  return std::any_of(bindings_.begin(), bindings_.end(),
                     [&](const std::pair<Identifier, Expression>& entry) {
                       return entry.first == name;
                     });
}

Expression MatchResult::bound(const Identifier& name) const {
  for (const auto& entry : bindings_)
    if (entry.first == name) return entry.second;
  return Expression();
}

bool match(const Expression&, const Pattern&) { return false; }

MatchResult match_with_bindings(const Expression&, const Pattern&) {
  return MatchResult::unmatched();
}

bool match_q(const Expression&, const Pattern&) { return false; }

// --- Reescrita --------------------------------------------------------------

Expression replace_all(const Expression& expression, const std::initializer_list<RewriteRule>&) {
  return expression;
}

Expression replace_part(const Expression& expression, long long, const Expression&) {
  return expression;
}

Expression replace_at_levels(const Expression& expression,
                             const std::initializer_list<RewriteRule>&, LevelSpec) {
  return expression;
}

Expression apply_at_levels(const Expression& function_term, const Expression& expression,
                           LevelSpec) {
  // TODO(Pattern Engine): percorrer conforme LevelSpec e reconstruir os nos alvo com
  // o termo aplicado; depth == 0 troca apenas o cabecalho (rebuild do core).
  (void)function_term;
  return expression;
}

std::string format(const MatchResult& result) {
  // Concatenação direta: nada de ostringstream, para não arrastar iostream ao firmware (ver format.cpp).
  if (!result.matched()) return "<no-match>";
  std::string out = "{";
  const auto bindings = result.bindings();
  for (std::size_t index = 0; index < bindings.size(); ++index) {
    if (index) out += ",";
    out += std::string_view(bindings[index].first.text());
    out += "->";
    out += format(bindings[index].second);
  }
  out += "}";
  return out;
}

// TODO(Pattern Engine):
//  * casamento estrutural recursivo de Pattern contra a AST, com ligacoes de
//    variaveis coerentes (um mesmo nome nao pode vincular duas formas distintas);
//  * OptionalPart/SequenceAny exigem unificacao de listas de argumentos;
//  * Conditional e Satisfying invocam os predicados Fornecidos pelo usuario;
//  * replace_all precisa de percorrida por niveis (LevelSpec) e reconstrucao da AST.

}  // namespace symmath

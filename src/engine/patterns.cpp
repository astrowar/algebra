// ESQUELETO: padroes sao valores imutaveis, mas ainda nao casam nada.
#include "symmath/core/format.hpp"

#include "symmath/engine/patterns.hpp"

#include <algorithm>
#include <sstream>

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


bool pattern_equal(const Pattern& left, const Pattern& right) {
  if (left.kind != right.kind || left.target != right.target) return false;
  if (!(left.name == right.name)) return false;
  if (left.parts.size() != right.parts.size()) return false;
  for (std::size_t i = 0; i < left.parts.size(); ++i)
    if (!pattern_equal(left.parts[i], right.parts[i])) return false;

  // Predicados: so sao iguais quando ambos tem a MESMA identidade explicita. Um
  // predicado anonimo nunca iguala outro — inclusive ele mesmo.
  if (left.test || right.test) {
    if (!left.test || !right.test) return false;
    if (left.predicate_id.empty() || right.predicate_id.empty()) return false;
    if (!(left.predicate_id == right.predicate_id)) return false;
  }
  if (!left.fallback.is_null() || !right.fallback.is_null())
    return expr_equal(left.fallback, right.fallback);
  return true;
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
  std::ostringstream os;
  if (!result.matched()) {
    os << "<no-match>";
    return os.str();
  }
  os << "{";
  for (std::size_t i = 0; i < result.bindings().size(); ++i) {
    if (i) os << ",";
    os << result.bindings()[i].first.debug_text() << "->"
       << format(result.bindings()[i].second);
  }
  os << "}";
  return os.str();
}

// TODO(Pattern Engine):
//  * casamento estrutural recursivo de Pattern contra a AST, com ligacoes de
//    variaveis coerentes (um mesmo nome nao pode vincular duas formas distintas);
//  * OptionalPart/SequenceAny exigem unificacao de listas de argumentos;
//  * Conditional e Satisfying invocam os predicados Fornecidos pelo usuario;
//  * replace_all precisa de percorrida por niveis (LevelSpec) e reconstrucao da AST.

}  // namespace symmath

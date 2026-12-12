// Padroes e regras de transformacao — ESQUELETO (API puramente funcional, sem
// strings na semantica).
//
// traduz o tutorial Patterns and Transformation Rules para valores tipados:
//
//   padrao          Pattern: Any / OfType / Variable / Conditional / Alternative /
//                                  OptionalPart / SequenceAny / Satisfying
//   correspondencia MatchResult: ligacao Identifier -> Expression, imutavel
//   regra           RewriteRule { padrao, construcao do lado direito, atrasada? }
//
// O lado direito nao e texto nem template com substituicao: e uma funcao pura
// (MatchResult) -> Expression. Assim x_ -> x^2 escreve-se como lambda que le a
// ligacao de "x", sem jamais interpretar strings.
//
// Estado atual: padroes sao construtiveis e comparaveis estruturalmente, mas o
// algoritmo de casamento ainda nao existe — match()/match_q() nunca casam e
// replace_all()/replace_part() devolvem a entrada.
#pragma once

#include <functional>
#include <initializer_list>
#include <string>
#include <vector>

#include "symmath/core/expression.hpp"
#include "symmath/core/identifier.hpp"
#include "symmath/engine/rules.hpp"      // RuleId
#include "symmath/engine/traversal.hpp"  // LevelSpec

namespace symmath {

// ---------------------------------------------------------------------------
// Padroes
// ---------------------------------------------------------------------------

enum class PatternKind { Any, OfType, Variable, Conditional, Alternative, OptionalPart, SequenceAny, Satisfying };

const char* pattern_kind_name(PatternKind kind);  // diagnostico

struct Pattern;
using PatternPtr = std::shared_ptr<const Pattern>;

// Predicado sobre a expressao candidata (analogo de ?Positive / ?NumberQ).
using PatternTest = std::function<bool(const Expression&)>;

// Predicados com identidade explicita: closures nao sao comparaveis, seus ids sao.
// pattern_equal usa o id, nunca tentativa de comparar comportamento (ver D9).
struct NamedPredicate {
  Identifier id;
  PatternTest test;
};

struct Pattern {
  PatternKind kind = PatternKind::Any;
  NodeType target = NodeType::Rational;      // quando kind == OfType
  Identifier name;                          // quando kind == Variable / Conditional
  std::vector<Pattern> parts;               // Alternative / OptionalPart / SequenceAny
  PatternTest test;                         // Conditional / Satisfying
  Identifier predicate_id;                  // identidade do predicado (comparacao)
  Expression fallback;                      // OptionalPart
};

// Fabricas de padroes (funcoes puras).
Pattern any();                                        // _
Pattern of_type(NodeType target);                     // _Add, _Rational, ...
Pattern variable(Identifier name);                    // x_
Pattern conditional(Pattern inner, const NamedPredicate& predicate);  // x_ /; teste(x)
Pattern alternative(std::initializer_list<Pattern> branches);   // p1 | p2
Pattern optional(Pattern inner, Expression fallback);          // p__:fallback
Pattern sequence_any();                              // ___
Pattern satisfying(const NamedPredicate& predicate);            // ?Positive
// Nao existe variante anonima (D9): predicado sem identidade expressa-se como
// NamedPredicate{{}, test} e nunca iguala outro padrao.

// Comparacao puramente estrutural: ignora predicados. Retorna true tambem para
// padroes com predicado anonimo iguais entre si, preservando a reflexividade.
bool pattern_equal(const Pattern& left, const Pattern& right);

// Resultado de tres valores para quem precisa decidir se dois padroes podem ser
// usados como chave de cache ou deduplicacao: predicado sem identidade torna a
// comparacao INDETERMINADA, nao "diferente".
enum class PatternEquality { Equal, Different, Indeterminate };

const char* pattern_equality_name(PatternEquality equality);   // diagnostico
PatternEquality pattern_equality(const Pattern& left, const Pattern& right);

// ---------------------------------------------------------------------------
// Correspondencia
// ---------------------------------------------------------------------------

class MatchResult {
 public:
  MatchResult() = default;

  // Resultado neutro usado enquanto nao ha algoritmo de casamento.
  static MatchResult unmatched() { return MatchResult(); }

  bool matched() const { return matched_; }
  // Ligacoes imutaveis: consultavel, nunca editavel por fora.
  bool has(const Identifier& name) const;
  Expression bound(const Identifier& name) const;
  const std::vector<std::pair<Identifier, Expression>>& bindings() const { return bindings_; }

 private:
  void bind(Identifier name, Expression value);

  bool matched_ = false;
  std::vector<std::pair<Identifier, Expression>> bindings_;
};

std::string format(const MatchResult& result);  // borda: formatacao

bool match(const Expression& expression, const Pattern& pattern);        // casou?
MatchResult match_with_bindings(const Expression& expression, const Pattern& pattern);
bool match_q(const Expression& expression, const Pattern& pattern);      // predicado

// ---------------------------------------------------------------------------
// Regras de reescrita
// ---------------------------------------------------------------------------

struct RewriteRule {
  RuleId id = 0;
  Pattern left;                                        // padrao candidato
  std::function<Expression(const MatchResult&)> right;  // nova forma a partir das ligacoes
  bool delayed = false;                                // ":>" avaliacao tardia
};

// Reescreve em profundidade (analoge de /.). TODO: traversa real com niveis.
Expression replace_all(const Expression& expression,
                       const std::initializer_list<RewriteRule>& rules);

// Substituicao posicional (analoge de ReplacePart): indice linear de nivel.
Expression replace_part(const Expression& expression, long long index,
                        const Expression& replacement);

// Especificacao de niveis vem de engine/traversal.hpp (LevelSpec compartilhado).

// Substituicao por nivel de aplicacao (analoge de Apply[f, expr, {2}]).
// Com depth == 0 equivale a trocar o cabecalho do no.
Expression apply_at_levels(const Expression& function_term, const Expression& expression,
                           LevelSpec levels);

Expression replace_at_levels(const Expression& expression,
                             const std::initializer_list<RewriteRule>& rules,
                             LevelSpec levels);

}  // namespace symmath

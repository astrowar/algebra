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
#include "symmath/core/api.hpp"

#include <functional>
#include <initializer_list>
#include <string>
#include <vector>

#include "symmath/core/expression.hpp"
#include "symmath/core/identifier.hpp"
#include "symmath/core/index.hpp"        // Index tipado da face D-index de replace_part [BUG-07]
#include "symmath/engine/rules.hpp"      // RuleId
#include "symmath/engine/traversal.hpp"  // LevelSpec

namespace symmath {

// ---------------------------------------------------------------------------
// Padroes
// ---------------------------------------------------------------------------

enum class PatternKind { Any, OfType, Variable, Conditional, Alternative, OptionalPart, SequenceAny, Satisfying };

SYMMATH_API const char* pattern_kind_name(PatternKind kind);  // diagnostico

struct Pattern;
using PatternPtr = std::shared_ptr<const Pattern>;

// Predicado sobre a expressao candidata (analogo de ?Positive / ?NumberQ).
SYMMATH_API using PatternTest = std::function<bool(const Expression&)>;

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
SYMMATH_API Pattern any();                                        // _
SYMMATH_API Pattern of_type(NodeType target);                     // _Add, _Rational, ...
SYMMATH_API Pattern variable(Identifier name);                    // x_
SYMMATH_API Pattern conditional(Pattern inner, const NamedPredicate& predicate);  // x_ /; teste(x)
SYMMATH_API Pattern alternative(std::initializer_list<Pattern> branches);   // p1 | p2
SYMMATH_API Pattern optional(Pattern inner, Expression fallback);          // p__:fallback
SYMMATH_API Pattern sequence_any();                              // ___
SYMMATH_API Pattern satisfying(const NamedPredicate& predicate);            // ?Positive
// Nao existe variante anonima (D9): predicado sem identidade expressa-se como
// NamedPredicate{{}, test} e nunca iguala outro padrao.

// Comparacao puramente estrutural: ignora predicados. Retorna true tambem para
// padroes com predicado anonimo iguais entre si, preservando a reflexividade.
SYMMATH_API bool pattern_equal(const Pattern& left, const Pattern& right);

// Resultado de tres valores para quem precisa decidir se dois padroes podem ser
// usados como chave de cache ou deduplicacao: predicado sem identidade torna a
// comparacao INDETERMINADA, nao "diferente".
enum class PatternEquality { Equal, Different, Indeterminate };

SYMMATH_API const char* pattern_equality_name(PatternEquality equality);   // diagnostico
SYMMATH_API PatternEquality pattern_equality(const Pattern& left, const Pattern& right);

// ---------------------------------------------------------------------------
// Correspondencia
// ---------------------------------------------------------------------------

class MatchResult {
 public:
  SYMMATH_API MatchResult() = default;

  // Resultado neutro usado enquanto nao ha algoritmo de casamento.
  SYMMATH_API static MatchResult unmatched() { return MatchResult(); }

  // Fábrica do motor de casamento (adição mínima Fase 2a): resultado CASADO (matched=true)
  // com as ligacoes na ordem de captura; padroes sem capturaveis (Any/OfType/Satisfying)
  // usam lista vazia e continuam casados.
  SYMMATH_API static MatchResult made_from(std::vector<std::pair<Identifier, Expression>> bindings);

  SYMMATH_API bool matched() const { return matched_; }
  // Ligacoes imutaveis: consultavel, nunca editavel por fora.
  SYMMATH_API bool has(const Identifier& name) const;
  SYMMATH_API Expression bound(const Identifier& name) const;
  SYMMATH_API const std::vector<std::pair<Identifier, Expression>>& bindings() const { return bindings_; }

 private:
  void bind(Identifier name, Expression value);

  bool matched_ = false;
  std::vector<std::pair<Identifier, Expression>> bindings_;
};

SYMMATH_API std::string format(const MatchResult& result);  // borda: formatacao

SYMMATH_API bool match(const Expression& expression, const Pattern& pattern);        // casou?
SYMMATH_API MatchResult match_with_bindings(const Expression& expression, const Pattern& pattern);
SYMMATH_API bool match_q(const Expression& expression, const Pattern& pattern);      // predicado

// ---------------------------------------------------------------------------
// Regras de reescrita
// ---------------------------------------------------------------------------

struct RewriteRule {
  RuleId id = 0;
  Pattern left;                                        // padrao candidato
  SYMMATH_API std::function<Expression(const MatchResult&)> right;  // nova forma a partir das ligacoes
  bool delayed = false;                                // ":>" avaliacao tardia
};

// Reescreve em profundidade (analoge de /.), traversal real com niveis (internal/walk).
SYMMATH_API Expression replace_all(const Expression& expression,
                       const std::initializer_list<RewriteRule>& rules);

// Substituição posicional (análogo de ReplacePart): índice linear pré-order da árvore INTEIRA
// (posição(1) == raiz) — o MESMO espaço de endereçamento da face legada abaixo, agora com a base
// 1-based canônica da casa.
SYMMATH_API Expression replace_part(const Expression& expression, long long index,
                        const Expression& replacement);

// [BUG-07 (=F9)] Face TIPADA pela política D-index (core/index.hpp — a convenção já estabelecida
// em Matrix::at/part/block, nada de inteiro cru com base implícita):
//   position(n)  → enésima parte DA ÁRVORE EM PRÉ-ORDER, base 1 (position(1) == raiz;
//                  equivale à face legada no índice n−1 — paridade verificável por teste);
//   from_end(n)  → contada do fim (from_end(1) == última parte);
//   all()/span() → seleção múltipla: replace_part é substituição ÚNICA, logo entrada inválida
//                  (recusa nomeada — nunca uma das interpretações caladas);
// fora do alcance ou substituto nulo → entrada inválida (reject), como na face legada.
SYMMATH_API Expression replace_part(const Expression& expression, const Index& index,
                        const Expression& replacement);

// Especificacao de niveis vem de engine/traversal.hpp (LevelSpec compartilhado).

// Substituicao por nivel de aplicacao — ANÁLOGO PARCIAL de Apply[f, expr, {n}] (Wolfram),
// com contraste HONESTO declarado: em CADEIAS o nível aqui NÃO alcança descendentes de um nó
// já trocado — o early-return pós-substituição (src/internal/walk.cpp, rebuild_levels) faz
// ancestrais engolirem filhos, então at_depth(k>=1) colapsa em first-hit e o resultado pode
// diferir do Apply[{k}] wolframiano (medição e golden: engine_rewriting_test ANCESTRAL-BLOCK).
// Com depth == 0 equivale a trocar o cabecalho do no.
SYMMATH_API Expression apply_at_levels(const Expression& function_term, const Expression& expression,
                           LevelSpec levels);

SYMMATH_API Expression replace_at_levels(const Expression& expression,
                             const std::initializer_list<RewriteRule>& rules,
                             LevelSpec levels);

}  // namespace symmath

// Padroes e regras de transformacao REAIS (API puramente funcional, sem
// strings na semantica) desde a Fase 2: casamento com bindings e traversal por níveis.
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
// Estado atual (Fase 2+): match()/match_with_bindings/match_q casam de verdade;
// replace_all()/replace_part()/replace_at_levels()/apply_at_levels() executam traversal
// real com níveis compartilhados (engine/traversal.hpp).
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

/// Fábricas de padrões (funções puras; valores imutáveis, deterministas — C1):
/// cada uma descreve uma espécie de casamento que o motor de match() reconhece.
SYMMATH_API Pattern any();                                        // _
/// Casa apenas nós do NodeType indicado (`_Add`, `_Rational`, ...).
SYMMATH_API Pattern of_type(NodeType target);                     // _Add, _Rational, ...
/// Captura a subárvore sob o nome dado (bindings em ordem de captura via MatchResult).
SYMMATH_API Pattern variable(Identifier name);                    // x_
/// Padrão filtrado por predicado IDENTIFICADO (`x_ /; teste(x)`); identidade dá comparação estrutural.
SYMMATH_API Pattern conditional(Pattern inner, const NamedPredicate& predicate);  // x_ /; teste(x)
/// Alternativa `p1 | p2`: primeira alternativa que casa vence.
SYMMATH_API Pattern alternative(std::initializer_list<Pattern> branches);   // p1 | p2
/// Parte opcional `p__:fallback`: ausência usa `fallback` como valor do binding.
SYMMATH_API Pattern optional(Pattern inner, Expression fallback);          // p__:fallback
/// Sequência zero-ou-mais `___` dentro de listas de argumentos.
SYMMATH_API Pattern sequence_any();                              // ___
/// Predicado solto sobre o nó inteiro (`?Positive`), com identidade explícita (D9).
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

/// Borda diagnóstica: dump estável das ligações (não é semântica).
SYMMATH_API std::string format(const MatchResult& result);  // borda: formatacao

/// Casamento puro: true quando o padrão case na raiz da expressão.
/// Ausência: não-case é false normal — nada lança nem entra em fluxo de exceção.
/// Ex.: `match(symbol("x"), variable(id_x))` case com binding vazio.
SYMMATH_API bool match(const Expression& expression, const Pattern& pattern);        // casou?
/// Variante que devolve as LIGAÇÕES Identifier -> Expression em ordem de captura
/// (`matched()==false` => MatchResult::unmatched(), bindings vazias).
SYMMATH_API MatchResult match_with_bindings(const Expression& expression, const Pattern& pattern);
/// Igual a match(), reservado para padrões com predicado (`?teste`) — legibilidade.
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

/// Reescreve EM PROFUNDIDADE (análogo de `/.`): traversal real com níveis (internal/walk),
/// cada regra avaliada com as ligações do casamento.
/// Ausência: ocorrências não casadas permanecem intactas (identidade legítima nas folhas).
/// Ex.: `replace_all(pow(x,2), {rule_immediate(1, pow(variable(xid), number(2)), number(0))})`
/// substitui os quadrados por 0 onde o padrão casar.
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

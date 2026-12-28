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
#include <memory>   // PatternPtr = shared_ptr (não dependia mais do transitivo por expression.hpp: [INTRUSIVE-RC])
#include <string>
#include <vector>

#include "symmath/core/error.hpp"        // Result<T> (indice fora de alcance / All/Span)
#include "symmath/core/expression.hpp"
#include "symmath/core/identifier.hpp"
#include "symmath/core/index.hpp"        // Index tipado da face D-index de replace_part [BUG-07]
#include "symmath/engine/limits.hpp"     // ResourceLimits (faces por chamada, S-10)
#include "symmath/engine/rules.hpp"      // RuleId
#include "symmath/engine/traversal.hpp"  // LevelSpec

namespace symmath {

// ---------------------------------------------------------------------------
// Padroes
// ---------------------------------------------------------------------------

enum class PatternKind { Any, OfType, Variable, Conditional, Alternative, OptionalPart, SequenceAny, Satisfying,
                         Headed, Literal, Named, Except, Sequence };

/**
 * @details Devolve o nome textual de uma espécie de padrão.
 * @param kind Espécie cuja representação textual é pedida.
 * @return Nome ASCII da espécie ou ? para valor desconhecido.
 */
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
  NodeIdentity target = identity_of(NumericNodeType::Rational);      // quando kind == OfType
  Identifier name;                          // quando kind == Variable / Conditional
  std::vector<Pattern> parts;               // Alternative / OptionalPart / SequenceAny
  PatternTest test;                         // Conditional / Satisfying
  Identifier predicate_id;                  // identidade do predicado (comparacao)
  Expression fallback;                      // OptionalPart | Literal (valor esperado)
  long long min_count = 0;                  // Sequence: repeticoes minimas (literal; sem teto e so no max)
  long long max_count = -1;                 // Sequence: repeticoes maximas (-1 = ilimitado)
  bool longest = true;                      // Sequence: ordem de tentativa (Longest/Shortest)
};

/**
 * @details Cria o padrão curinga que casa qualquer expressão.
 * @return Padrão Any.
 */
SYMMATH_API Pattern any();                                        // _
/**
 * @details Cria um padrão que casa somente nós de um tipo.
 * @param target NodeIdentity exigido.
 * @return Padrão OfType para o tipo indicado.
 */
SYMMATH_API Pattern of_type(NodeIdentity target);                     // _Add, _Rational, ...
/**
 * @details Cria um padrão que captura uma subárvore sob um nome.
 * @param name Nome da ligação capturada.
 * @return Padrão Variable que liga a subárvore casada a name.
 */
SYMMATH_API Pattern variable(Identifier name);                    // x_
/**
 * @details Cria um padrão filtrado por um predicado identificado.
 * @param inner Padrão interno a casar.
 * @param predicate Predicado identificado aplicado ao candidato.
 * @return Padrão Conditional que exige casamento interno e predicado verdadeiro.
 */
SYMMATH_API Pattern conditional(Pattern inner, const NamedPredicate& predicate);  // x_ /; teste(x)
/**
 * @details Cria um padrão alternativo de várias ramificações.
 * @param branches Ramificações tentadas em ordem.
 * @return Padrão Alternative; a primeira ramificação que casa vence.
 */
SYMMATH_API Pattern alternative(std::initializer_list<Pattern> branches);   // p1 | p2
/**
 * @details Cria um padrão de parte opcional com valor de reserva.
 * @param inner Padrão interno.
 * @param fallback Valor ligado quando o interno não casa.
 * @return Padrão OptionalPart com fallback.
 */
SYMMATH_API Pattern optional(Pattern inner, Expression fallback);          // p__:fallback
/**
 * @details Cria o padrão de sequência zero ou mais elementos.
 * @return Padrão SequenceAny.
 */
SYMMATH_API Pattern sequence_any();                              // ___
/**
 * @details Cria um padrão filtrado somente por um predicado identificado.
 * @param predicate Predicado identificado aplicado ao nó inteiro.
 * @return Padrão Satisfying.
 */
SYMMATH_API Pattern satisfying(const NamedPredicate& predicate);            // ?Positive
/**
 * @details Cria um padrão com cabeça e argumentos posicionais.
 * @param head Identidade exigida da cabeça.
 * @param args Padrões dos argumentos, em ordem.
 * @return Padrão Headed que exige a cabeça e casa os argumentos em ordem.
 */
SYMMATH_API Pattern headed(Identifier head, std::initializer_list<Pattern> args);  // f[x_, y_]
// Nota: `headed` casa apenas cabeças com identidade (Symbol/Constant/Fn de
// catálogo ou custom); cabeças estruturais (Add/Mul/Pow/...) não têm Identifier
// e são casadas por `head` (HeadKind), não por `headed`.
/**
 * @details Cria um padrão que casa somente por igualdade estrutural com uma expressão concreta.
 * @param value Expressão concreta esperada.
 * @return Padrão Literal.
 */
SYMMATH_API Pattern literal(Expression value);
/**
 * @details Cria um padrão que casa um padrão interno e liga o candidato inteiro a um nome.
 * @param name Nome da ligação.
 * @param inner Padrão interno a casar.
 * @return Padrão Named.
 */
SYMMATH_API Pattern named(Identifier name, Pattern inner);                  // x : pattern
/**
 * @details Cria um padrão que casa qualquer expressão exceto aquelas que casam com uma exceção.
 * @param exception Padrão excluído.
 * @return Padrão Except sem padrão interno adicional.
 */
SYMMATH_API Pattern except(Pattern exception);
/**
 * @details Cria um padrão que casa um padrão interno exceto quando uma exceção também casa.
 * @param exception Padrão excluído.
 * @param inner Padrão interno a casar.
 * @return Padrão Except que exige o interno e recusa a exceção.
 */
SYMMATH_API Pattern except(Pattern exception, Pattern inner);
/**
 * @details Cria um padrão de sequência com elemento, limites e ligação opcional.
 * @param element Padrão casado em cada elemento consumido.
 * @param min_count Repetições mínimas.
 * @param max_count Repetições máximas; -1 é ilimitado.
 * @param name Nome que liga um List dos elementos consumidos, quando fornecido.
 * @param longest true tenta contagens maiores primeiro; false tenta menores primeiro.
 * @return Padrão Sequence com os limites indicados.
 */
SYMMATH_API Pattern sequence(Pattern element, long long min_count, long long max_count,
                             Identifier name = {}, bool longest = true);
/**
 * @details Cria um padrão de sequência de uma ou mais repetições de um elemento.
 * @param element Padrão casado em cada elemento consumido.
 * @param name Nome que liga um List dos elementos consumidos, quando fornecido.
 * @param longest Ordem de tentativa das contagens.
 * @return Padrão Sequence com mínimo 1 e sem teto.
 */
SYMMATH_API Pattern sequence_one_or_more(Pattern element, Identifier name = {}, bool longest = true);
/**
 * @details Cria um padrão de sequência de zero ou mais repetições de um elemento.
 * @param element Padrão casado em cada elemento consumido.
 * @param name Nome que liga um List dos elementos consumidos, quando fornecido.
 * @param longest Ordem de tentativa das contagens.
 * @return Padrão Sequence com mínimo 0 e sem teto.
 */
SYMMATH_API Pattern sequence_zero_or_more(Pattern element, Identifier name = {}, bool longest = true);
/**
 * @details Cria um padrão que repete um elemento entre limites de contagem.
 * @param element Padrão casado em cada repetição.
 * @param min_count Repetições mínimas.
 * @param max_count Repetições máximas; -1 é ilimitado.
 * @param name Nome que liga um List dos elementos consumidos, quando fornecido.
 * @param longest Ordem de tentativa das contagens.
 * @return Padrão Sequence com os limites indicados.
 */
SYMMATH_API Pattern repeated(Pattern element, long long min_count, long long max_count,
                             Identifier name = {}, bool longest = true);
// Nao existe variante anonima (D9): predicado sem identidade expressa-se como
// NamedPredicate{{}, test} e nunca iguala outro padrao.

/**
 * @details Compara dois padrões puramente por estrutura, ignorando predicados.
 * @param left Primeiro padrão.
 * @param right Segundo padrão.
 * @return true quando as estruturas coincidem; predicados anônimos iguais preservam a reflexividade.
 * @note Para decidir uso como chave de cache ou deduplicação, use pattern_equality(), que marca indeterminado quando falta identidade de predicado.
 */
SYMMATH_API bool pattern_equal(const Pattern& left, const Pattern& right);

// Resultado de tres valores para quem precisa decidir se dois padroes podem ser
// usados como chave de cache ou deduplicacao: predicado sem identidade torna a
// comparacao INDETERMINADA, nao "diferente".
enum class PatternEquality { Equal, Different, Indeterminate };

/**
 * @details Devolve o nome textual de um resultado de comparação de padrões.
 * @param equality Resultado cuja representação textual é pedida.
 * @return Nome ASCII do resultado ou ? para valor desconhecido.
 */
SYMMATH_API const char* pattern_equality_name(PatternEquality equality);   // diagnostico
/**
 * @details Compara dois padrões distinguindo igualdade, diferença e indeterminação por predicado anônimo.
 * @param left Primeiro padrão.
 * @param right Segundo padrão.
 * @return PatternEquality::Equal, Different ou Indeterminate quando um predicado presente carece de identidade.
 */
SYMMATH_API PatternEquality pattern_equality(const Pattern& left, const Pattern& right);

// ---------------------------------------------------------------------------
// Correspondencia
// ---------------------------------------------------------------------------

class MatchResult {
 public:
  /**
   * @details Cria um resultado de casamento vazio e não casado.
   * @return MatchResult com matched falso e sem ligações.
   */
  SYMMATH_API MatchResult() = default;

  /**
   * @details Cria um resultado de casamento com as ligações na ordem de captura.
   * @param bindings Ligações Identifier -> Expression em ordem de captura.
   * @return MatchResult casado; padrões sem capturáveis usam lista vazia e continuam casados.
   */
  SYMMATH_API static MatchResult unmatched() { return MatchResult(); }

  /**
   * @details Cria um resultado de casamento casado com as ligações coletadas.
   * @param bindings Ligações Identifier -> Expression em ordem de captura.
   * @return MatchResult casado com matched verdadeiro.
   */
  SYMMATH_API static MatchResult made_from(std::vector<std::pair<Identifier, Expression>> bindings);

  /**
   * @details Indica se o resultado de casamento foi casado.
   * @return true quando matched_ é verdadeiro.
   */
  SYMMATH_API bool matched() const { return matched_; }
  /**
   * @details Indica se há uma ligação para um nome.
   * @param name Nome consultado.
   * @return true quando name aparece nas ligações.
   */
  SYMMATH_API bool has(const Identifier& name) const;
  /**
   * @details Consulta a expressão ligada a um nome.
   * @param name Nome consultado.
   * @return Expressão ligada quando o nome está presente; nullopt em caso contrário.
   */
  SYMMATH_API std::optional<Expression> bound(const Identifier& name) const;
  /**
   * @details Lista as ligações do resultado em ordem de captura.
   * @return Referência constante às ligações Identifier -> Expression.
   */
  SYMMATH_API const std::vector<std::pair<Identifier, Expression>>& bindings() const { return bindings_; }

 private:
  /**
   * @details Acrescenta uma ligação ao resultado, sem alterar `matched_`.
   * @param name Nome da ligação.
   * @param value Expressão ligada.
   * @note Uso interno do motor de casamento; as ligações são imutáveis por fora. E-03: a
   * marcação de casamento é responsabilidade exclusiva de `made_from` (invariante de
   * construção), nunca um efeito colateral de ligar uma variável.
   */
  void bind(Identifier name, Expression value);

  bool matched_ = false;
  std::vector<std::pair<Identifier, Expression>> bindings_;
};

/**
 * @details Formata um resultado de casamento como texto estável de diagnóstico.
 * @param result Resultado a formatar.
 * @return Texto com as ligações ou <no-match> quando não casado.
 * @note Borda de formatação; o texto não carrega semântica.
 */
SYMMATH_API std::string format(const MatchResult& result);  // borda: formatacao

/**
 * @details Testa se um padrão casa na raiz de uma expressão.
 * @param expression Expressão candidata.
 * @param pattern Padrão a testar.
 * @return true quando o padrão casa; não-casamento é false normal.
 * @note Expressão nula nunca casa.
 * @note [L-FLAT] Casamento estrutural primeiro; só após falha estrutural
 * tenta-se a leitura achatada AC (multiconjunto) de `headed(add|mul)` via
 * `match_with_bindings` — sem flag nova, e sem alterar um acerto estrutural.
 */
SYMMATH_API bool match(const Expression& expression, const Pattern& pattern);        // casou?
/**
 * @details Casa um padrão em uma expressão e devolve as ligações coletadas.
 * @param expression Expressão candidata.
 * @param pattern Padrão a testar.
 * @return MatchResult casado com ligações em ordem de captura, ou unmatched() com ligações vazias.
 * @note L-MATCHER Phase 1: sobre o único `match_impl` interno (status
 * Match/NoMatch/ResourceLimit + orçamento de visitas de nó por chamada);
 * ResourceLimit também se apresenta como unmatched().
 * @note [L-FLAT] Casamento estrutural primeiro; só após falha estrutural
 * tenta-se o modo ACAtom (`match_flat`) do mesmo padrão — acerto
 * estrutural devolve suas ligações posicionais sem consultar o achatado.
 */
SYMMATH_API MatchResult match_with_bindings(const Expression& expression, const Pattern& pattern);
/**
 * @details Testa se um padrão casa, reservado para padrões com predicado.
 * @param expression Expressão candidata.
 * @param pattern Padrão com predicado a testar.
 * @return true quando o padrão casa.
 * @note [L-FLAT] Herda o fallback achatado de `match_with_bindings`
 * (estrutural primeiro, ACAtom só após falha estrutural).
 */
[[deprecated("use match(...) instead")]] SYMMATH_API bool match_q(const Expression& expression, const Pattern& pattern);  // predicado (deprecated: duplicata exata de match)

/**
 * @details Casamento AC (associativo-comutativo) de padrões `headed` sobre
 * `add`/`mul`: as partes do padrão casam como MULTISET contra os argumentos
 * da expressão (permutação com backtracking, bindings consistentes), em
 * vez da ordem estrutural de `match_node`. L-MATCHER: Add/Mul aninhados
 * são achatados dos DOIS lados (parte `headed` de mesmo operador no padrão
 * e filhos do mesmo tipo no sujeito) antes do backtracking AC-atom;
 * aridade exata é exigida DEPOIS do achatamento (fail-closed).
 * `match`/`match_with_bindings`/`match_q` e `replace_list` tentam este
 * fallback achatado apenas quando o casamento estrutural falha na raiz/no
 * nó (ver `match_with_flat_fallback`); `replace_all`/`replace_at_levels`
 * herdam o mesmo fallback via `match_with_bindings`. Devolve
 * nullopt quando o padrão não é `headed(add/mul)` ou a forma foge da fatia.
 * @param expression Expressão candidata (Add ou Mul).
 * @param pattern Padrão `headed("add"|"mul", ...)`. 
 * @return MatchResult casado, ou nullopt fora da fatia / sem casamento AC.
 * @note L-MATCHER Phase 1: adapter ACAtom sobre o mesmo `match_impl`
 * interno de `match` (modo + status + orçamento de visitas); estouro do
 * orçamento também se apresenta como nullopt, sem permutação sem teto.
 */
SYMMATH_API std::optional<MatchResult> match_flat(const Expression& expression,
                                                  const Pattern& pattern);

/**
 * @details Enumera TODOS os casamentos de um padrão na árvore (pré-ordem,
 * incluindo nós aninhados dentro de um casamento), com as ligações de cada
 * um — análogo de `ReplaceList` sobre o motor estrutural vigente.
 * @param expression Expressão percorrida.
 * @param pattern Padrão a casar.
 * @return Casamentos encontrados em ordem pré-ordem (vazio quando nenhum).
 * @note L-MATCHER Phase 1: cada nó usa o mesmo `match_impl` de `match`,
 * com orçamento de visitas renovado por nó.
 * @note [L-FLAT] Por nó, casamento estrutural primeiro; só após falha
 * estrutural tenta-se o modo achatado AC (`match_flat`) do mesmo padrão —
 * acerto estrutural devolve suas ligações posicionais sem consultar o
 * achatado.
 */
SYMMATH_API std::vector<MatchResult> replace_list(const Expression& expression,
                                                  const Pattern& pattern);

// ---------------------------------------------------------------------------
// Regras de reescrita
// ---------------------------------------------------------------------------

struct RewriteRule {
  RuleId id = 0;
  Pattern left;                                        // padrao candidato
  SYMMATH_API std::function<Expression(const MatchResult&)> right;  // nova forma a partir das ligacoes
  bool delayed = false;                                // ":>" avaliacao tardia
};

/**
 * @details Desfecho explícito de uma tentativa de reescrita em um nó (E-03).
 * @field value Forma produzida pela primeira regra que casa e produz forma não nula.
 * @field skipped_null_rhs Ids, em ordem de tentativa, das regras que casaram mas cujo lado
 * direito produziu expressão nula (recusa nomeada: a regra é pulada e a próxima é tentada,
 * mas o salto é registrado em vez de silencioso).
 */
struct FirstRewriteAttempt {
  std::optional<Expression> value;
  std::vector<RuleId> skipped_null_rhs;

  bool produced() const { return value.has_value(); }
  bool refused_null_rhs() const { return !skipped_null_rhs.empty(); }
};

/**
 * @details Tenta as regras em ordem sobre um nó e devolve o desfecho explícito.
 * @param expression Nó candidato.
 * @param rules Regras tentadas em ordem.
 * @return Forma da primeira regra que produz forma não nula, com os ids pulados por RHS nulo.
 * @note Face consultiva de `first_rewrite` (interno): `replace_all`/`replace_at_levels`
 * seguem usando só `value`; esta face expõe os saltos para quem precisa auditá-los.
 */
SYMMATH_API FirstRewriteAttempt first_rewrite_attempt(
    const Expression& expression, const std::initializer_list<RewriteRule>& rules);

/**
 * @details Reescreve uma expressão em profundidade pelas regras dadas, até estabilizar.
 * @param expression Expressão reescrita.
 * @param rules Regras tentadas em ordem.
 * @return Forma estabilizada ou última forma observada antes do teto.
 * @note Ocorrências não casadas permanecem intactas; tetos de iteração e nós são acotados.
 * @note [L-FLAT] Padrões `headed(add|mul)` que só casam por permutação (falha
 * estrutural) são tentados via `match_flat` como fallback (dentro de
 * `match_with_bindings`); todo outro caso preserva a semântica estrutural
 * anterior. `simplify` não usa esta face.
 */
SYMMATH_API Expression replace_all(const Expression& expression,
                       const std::initializer_list<RewriteRule>& rules);

/**
 * @details Reescreve uma expressão em profundidade pelas regras dadas, até estabilizar, sob
 * limites explícitos por chamada (S-10).
 * @param expression Expressão reescrita.
 * @param rules Regras tentadas em ordem.
 * @param limits Limites desta chamada; sem depender do fallback global `default_limits()`.
 * @return Forma estabilizada ou última forma observada antes do teto.
 * @note `recursion_depth`/`time_budget` são lidos no orçamento pré-passo; teto excedido é
 * recusa de overflow nomeada por `LimitExceeded`, como na face sem limites.
 */
SYMMATH_API Expression replace_all(const Expression& expression,
                       const std::initializer_list<RewriteRule>& rules,
                       const ResourceLimits& limits);

/**
 * @details Substitui a parte endereçada por um índice tipado.
 * @param expression Expressão com a parte substituída.
 * @param index Endereço Position ou FromEnd, base 1.
 * @param replacement Substituto não nulo.
 * @return Expressão com a parte substituída, ou erro nomeado para índice fora de alcance, seleção múltipla ou substituto nulo.
 * @note Position conta em pré-ordem, com position(1) igual à raiz; All e Span são seleção múltipla e são recusados.
 */
SYMMATH_API Result<Expression> replace_part(const Expression& expression, const Index& index,
                        const Expression& replacement);

// Especificacao de niveis vem de engine/traversal.hpp (LevelSpec compartilhado).

/**
 * @details Troca a cabeça dos nós nos níveis endereçados, preservando os operandos.
 * @param function_term Termo usado como nova cabeça.
 * @param expression Expressão percorrida.
 * @param levels Níveis onde a troca é aplicada.
 * @return Árvore com as cabeças substituídas nos níveis endereçados.
 * @note Em cadeias, o nível não alcança descendentes de um nó já trocado; depth 0 troca apenas a cabeça do nó.
 */
SYMMATH_API Expression apply_at_levels(const Expression& function_term, const Expression& expression,
                           LevelSpec levels);

/**
 * @details Reescreve uma expressão pelas regras dadas somente nos níveis endereçados.
 * @param expression Expressão reescrita.
 * @param rules Regras tentadas em ordem.
 * @param levels Níveis onde as regras são aplicadas.
 * @return Forma reescrita nos níveis endereçados, estabilizada ou antes do teto.
 */
SYMMATH_API Expression replace_at_levels(const Expression& expression,
                             const std::initializer_list<RewriteRule>& rules,
                             LevelSpec levels);

/**
 * @details Reescreve uma expressão pelas regras dadas somente nos níveis endereçados, sob
 * limites explícitos por chamada (S-10).
 * @param expression Expressão reescrita.
 * @param rules Regras tentadas em ordem.
 * @param levels Níveis onde as regras são aplicadas.
 * @param limits Limites desta chamada; sem depender do fallback global `default_limits()`.
 * @return Forma reescrita nos níveis endereçados, estabilizada ou antes do teto.
 */
SYMMATH_API Expression replace_at_levels(const Expression& expression,
                             const std::initializer_list<RewriteRule>& rules,
                             LevelSpec levels, const ResourceLimits& limits);

}  // namespace symmath

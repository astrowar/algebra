// Definicoes e avaliacao por regras — ESQUELETO (API puramente funcional).
//
// traduz o tutorial Transformation Rules and Definitions:
//
//   lhs -> rhs     regra imediata: o lado direito e calculado agora      -> rule_immediate
//   lhs :> rhs     regra atrasada: o lado direito e calculado a cada par -> rule_delayed
//   definicoes     RewriteTable: tabela imutavel simbolo -> regras ordenadas
//   propria ordem  Rewrite com EvaluationStrategy explicita
//
// Nada aqui depende de string nem de mutacao global: a tabela e um valor, e
// `with_rule` devolve uma tabela nova. A propria distincao entre avaliacao
// numerica (`evaluate`, modulo Numeric futuro) e reescrita simbólica (`rewrite`,
// abaixo) fica explicita nos nomes.
#pragma once
#include "symmath/core/api.hpp"

#include <functional>
#include <initializer_list>
#include <vector>

#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/core/identifier.hpp"
#include "symmath/engine/patterns.hpp"
#include "symmath/engine/rules.hpp"       // RuleId
#include "symmath/engine/traversal.hpp"   // LevelSpec

namespace symmath {

// Ordem em que as regras sao tentadas sobre a AST.
enum class EvaluationStrategy { Sequential, LeftmostOutermost, LeftmostInnermost };

SYMMATH_API const char* evaluation_strategy_name(EvaluationStrategy strategy);  // diagnostico

// ---------------------------------------------------------------------------
// Fabricas de regras
// ---------------------------------------------------------------------------

// lhs -> rhs: a nova forma ja e um valor pronto (avaliado na construcao da regra).
SYMMATH_API RewriteRule rule_immediate(RuleId id, Pattern left, const Expression& replacement);

// lhs :> rhs: a nova forma e produzida quando o padrao casa, a partir das ligacoes.
SYMMATH_API RewriteRule rule_delayed(RuleId id, Pattern left,
                         std::function<Expression(const MatchResult&)> builder);

// ---------------------------------------------------------------------------
// Tabela de definicoes (valor imutavel)
// ---------------------------------------------------------------------------

// Tabela de definicoes — semantica de despacho (item 3.7).
//
// `subject` identifica UMA DEFINICAO associada a um simbolo/cabecalho: as regras entram
// na ordem em que sao acrescentadas e a tabela NAO misturase com transformacoes gerais.
//
//   RewriteTable        definicoes por simbolo (own/down-values), consultavel por head()
//   RuleSet             transformacoes anonimas aplicaveis a qualquer expressao
//
// Ordem de tentativa: insercao, salvo quando RewriteOptions::stop_on_first_match=true
// (a primeira regra que casa vence). Recursao/percorrida NON pertence a tabela: vem do
// LevelSpec passado em rewrite(), separando "quais regras" de "onde aplicar".
class RewriteTable {
 public:
  SYMMATH_API RewriteTable() = default;

  // Devolve uma tabela nova com a regra acrescentada sob `subject`; esta intacta.
  SYMMATH_API RewriteTable with_rule(const Identifier& subject, RewriteRule rule) const;

  // Regras declaradas para um simbolo, em ordem de tentativa (copia imutavel).
  SYMMATH_API std::vector<RewriteRule> rules_for(const Identifier& subject) const;

  SYMMATH_API bool empty() const { return entries_.empty(); }
  SYMMATH_API std::size_t size() const { return entries_.size(); }

 private:
  struct Entry {
    Identifier subject;
    std::vector<RewriteRule> rules;
  };
  std::vector<Entry> entries_;
};

SYMMATH_API RewriteTable definition_table(std::initializer_list<std::pair<const Identifier&, RewriteRule>> initial);

// ---------------------------------------------------------------------------
// Reescrita dirigida por definicoes
// ---------------------------------------------------------------------------

struct RewriteOptions {
  EvaluationStrategy strategy = EvaluationStrategy::Sequential;
  long long max_iterations = 32;
  std::size_t max_nodes = 1024;
  bool stop_on_first_match = false;  // primeira regra que casa vence
};

struct RewriteOutcome {
  Expression expression;
  std::vector<RuleId> applied;
  long long iterations = 0;
  bool stabilized = false;
  FailureKind failure = FailureKind::None;   // item 3.3
  SYMMATH_API bool failed() const { return is_failure(failure); }
};

SYMMATH_API RewriteOutcome rewrite(const Expression& expression, const RewriteTable& table);
SYMMATH_API RewriteOutcome rewrite(const Expression& expression, const RewriteTable& table,
                       const RewriteOptions& options);

// Versao explicita quanto ao percurso: o mesmo motor recebe as regras (tabela) e os
// niveis onde aplicar, sem que a tabela precise saber disso.
SYMMATH_API RewriteOutcome rewrite(const Expression& expression, const RewriteTable& table,
                       const RewriteOptions& options, LevelSpec levels);

}  // namespace symmath

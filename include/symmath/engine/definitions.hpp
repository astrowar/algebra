// Definicoes e reescrita dirigida por tabelas REAL desde a Fase 2 (API puramente funcional).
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
#include "symmath/core/failure_enums.hpp"
#include "symmath/core/identifier.hpp"
#include "symmath/engine/limits.hpp"     // [MEM-BUDGET] kDefaultMemoryBudgetBytes do campo por-operação
#include "symmath/engine/patterns.hpp"
#include "symmath/engine/rules.hpp"       // RuleId
#include "symmath/engine/traversal.hpp"   // LevelSpec

namespace symmath {

// Ordem em que as regras sao tentadas sobre a AST.
enum class EvaluationStrategy { Sequential, LeftmostOutermost, LeftmostInnermost };

  // diagnostico

// ---------------------------------------------------------------------------
// Fabricas de regras
// ---------------------------------------------------------------------------

/**
 * @details Cria uma regra imediata cujo lado direito já é um valor pronto.
 * @param id Identidade opaca da regra.
 * @param left Padrão do lado esquerdo.
 * @param replacement Forma substituída, calculada agora.
 * @return Regra imediata com o lado direito fixo.
 */
SYMMATH_API RewriteRule rule_immediate(RuleId id, Pattern left, const Expression& replacement);

/**
 * @details Cria uma regra atrasada cujo lado direito é construído a cada casamento.
 * @param id Identidade opaca da regra.
 * @param left Padrão do lado esquerdo.
 * @param builder Construtor do lado direito a partir das ligações.
 * @return Regra atrasada com o lado direito diferido.
 */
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
//
// [COR-01/F2b] CONTRATO DE Distinguibilidade do despacho (medido e pinado em
// tests/engine_{matching,rewriting}_test.cpp):
//   1) ORIGEN-SENSÍVEL: Identifier carrega Origin (User/Generated) e operator== o compara;
//      regras registradas sob um token User NUNCA são consultadas por um símbolo/função
//      Generated de MESMO texto (e vice-versa). Duas entradas por texto coexistem isoladas.
//      Evidência: sonda P3/P4/P4b — rules_for(gen)=0 para regra User; rota Generated dispara
//      apenas sua própria regra (id auditável em RewriteOutcome::applied).
//   2) NAMESPACE ÚNICO POR DESIGN (estilo Wolfram): symbol f e função custom f(x) compartilham
//      a entrada 'f' — o lookup por subject descarta o NodeIdentity do nó. Consequência medida
//      (sonda P1): uma definição aridade-agnóstica (padrão sem partes posicionais) alcança
//      tanto a chamada quanto o símbolo pelado e constantes homónimas (pi/e/i). A barreira
//      prática é a ARIDADE estrita dos patterns: definição f(t_) NÃO toca o símbolo de 0 args.
//      Separação real por kind exigiria estado novo em with_rule(Identifier) = decisão DES
//      registrada na fila (não é comportamento acidental nem suporte implícito).
//   3) Funções nativas do catálogo (sin/cos/...) NUNCA despacham definições: fn_identity
//      vazio não tem subject; collisions de nome são recusadas na fábrica custom_function.
class RewriteTable {
 public:
  /**
   * @details Cria uma tabela de definições vazia.
   * @return Tabela sem entradas.
   */
  SYMMATH_API RewriteTable() = default;

  /**
   * @details Devolve uma tabela nova com uma regra acrescentada sob um símbolo.
   * @param subject Símbolo ou identificador da definição.
   * @param rule Regra acrescentada em ordem de tentativa.
   * @return Cópia da tabela com a nova regra; a tabela original permanece intacta.
   */
  SYMMATH_API RewriteTable with_rule(const Identifier& subject, RewriteRule rule) const;

  /**
   * @details Lista as regras declaradas para um símbolo, em ordem de tentativa.
   * @param subject Símbolo ou identificador consultado.
   * @return Cópia das regras declaradas para o assunto, ou vetor vazio quando não há regras.
   */
  SYMMATH_API std::vector<RewriteRule> rules_for(const Identifier& subject) const;

  /**
   * @details Indica se a tabela de definições está vazia.
   * @return true quando não há entradas.
   */
  SYMMATH_API bool empty() const { return entries_.empty(); }
  /**
   * @details Conta as entradas da tabela de definições.
   * @return Número de entradas distintas por assunto.
   */
  SYMMATH_API std::size_t size() const { return entries_.size(); }

 private:
  struct Entry {
    Identifier subject;
    std::vector<RewriteRule> rules;
  };
  std::vector<Entry> entries_;
};

/// Fábrica canônica da tabela: empacota pares (símbolo, regra) já na ordem de tentativa.
/// Valor imutável — adicionar depois passa por `with_rule` (cópia nova, C1).
/// Ex.: `definition_table({{fid, rule_immediate(1, pat, val)}})` despacha sob f.
/**
 * @details Monta uma tabela de definições a partir de pares símbolo-regra, na ordem dada.
 * @param initial Pares símbolo-regra já na ordem de tentativa.
 * @return Tabela com as regras acrescentadas em ordem.
 */
SYMMATH_API RewriteTable definition_table(
    std::initializer_list<std::pair<const Identifier&, RewriteRule>> initial);

// ---------------------------------------------------------------------------
// Reescrita dirigida por definicoes
// ---------------------------------------------------------------------------

struct RewriteOptions {
  EvaluationStrategy strategy = EvaluationStrategy::Sequential;
  long long max_iterations = 32;
  std::size_t max_nodes = 1024;
  bool stop_on_first_match = false;  // primeira regra que casa vence
  // [MEM-BUDGET/R4(3)] Orçamento POR OPERAÇÃO (bytes), cobrado como estimate_footprint ×
  // kFootprintSafetyFactor antes de cada passada; 0 = ilimitado (desligamento explícito).
  std::size_t memory_budget_bytes = kDefaultMemoryBudgetBytes;
};

/// Outcome da reescrita: forma final + trilha AUDITÁVEL de regras aplicadas (RuleId,
/// nunca texto) + iterações consumidas. Precedência D14: quando `failed()`, apenas
/// `failure` é significativo — `.expression` ecoa o recebido, jamais como resultado matemático.
struct RewriteOutcome {
  Expression expression;
  std::vector<RuleId> applied;
  long long iterations = 0;
  bool stabilized = false;
  FailureKind failure = FailureKind::None;   // item 3.3
  /**
   * @details Indica se a reescrita registrou uma falha tipada.
   * @return true quando failure não é None.
   */
  SYMMATH_API bool failed() const { return is_failure(failure); }
};

/**
 * @details Reescreve uma expressão pelas definições de uma tabela com opções padrão.
 * @param expression Expressão reescrita.
 * @param table Tabela de definições por símbolo.
 * @return RewriteOutcome com a forma final, regras aplicadas, iterações, estabilização e falha, se houver.
 * @note Quando failed(), apenas failure é significativo; a expressão ecoa a entrada, jamais um resultado matemático.
 */
SYMMATH_API RewriteOutcome rewrite(const Expression& expression, const RewriteTable& table);
/**
 * @details Reescreve uma expressão pelas definições de uma tabela com opções explícitas.
 * @param expression Expressão reescrita.
 * @param table Tabela de definições por símbolo.
 * @param options Estratégia, tetos e parada em primeira correspondência.
 * @return RewriteOutcome com a forma final, regras aplicadas, iterações, estabilização e falha, se houver.
 */
SYMMATH_API RewriteOutcome rewrite(const Expression& expression, const RewriteTable& table,
                       const RewriteOptions& options);

/**
 * @details Reescreve uma expressão pelas definições de uma tabela em níveis explícitos.
 * @param expression Expressão reescrita.
 * @param table Tabela de definições por símbolo.
 * @param options Estratégia, tetos e parada em primeira correspondência.
 * @param levels Níveis onde as regras são aplicadas.
 * @return RewriteOutcome com a forma final, regras aplicadas, iterações, estabilização e falha, se houver.
 */
SYMMATH_API RewriteOutcome rewrite(const Expression& expression, const RewriteTable& table,
                       const RewriteOptions& options, LevelSpec levels);

}  // namespace symmath

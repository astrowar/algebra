// Avaliacao numerica de equacoes — FORA DO NUCLEO EXATO.
//
// O SymMath é exato por contrato (`limit` e `integrate` recusam aproximações). Em vez de
// contaminar solve()/integrate(), o caminho numérico fica isolado aqui.
//
// Divergência deliberada em relação à Wolfram: não devolvemos ponto flutuante solto, e sim
// intervalos racionais com cota de erro. Incerteza precisa ser explícita no tipo, não implícita
// na escolha do chamador; e mantém a comparação estrutural funcionando.
//
// GAP F10 FECHADO (aditivo): os resultados agora carregam canal tipado de falha/estado
// (FailureKind + NumericStatus) — "não suportado" deixou de colidir com "vazio". As assinaturas
// existentes permanecem intactas; bounded_roots continua sendo a projeção vetorial e
// bounded_roots_outcome é o resultado COM status para quem precisa distinguir os casos.
#pragma once
#include "symmath/core/api.hpp"

#include <vector>

#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/numeric/value.hpp"   // Approximation/BoundKind/NumericStatus (campos aditivos)

namespace symmath {

namespace numeric {

// Resultado aproximado com cota de erro: par de racionais que contêm a raiz.
struct BoundedValue {
  Expression midpoint;    // expressão racional representativa
  Expression lower;       // cota inferior
  Expression upper;       // cota superior
  bool converged = false; // false quando o método não estabilizou a cota

  // ADITIVO (gap F10): canal tipado — distingue NotSupported (operação fora de alcance),
  // ResourceLimit (orçamento) e None (concluído). Default = ausência explícita, nunca sucesso mudo.
  FailureKind failure = FailureKind::NotSupported;
  NumericStatus status = NumericStatus::NotConverged;
  // ADITIVO (gap F10): como a cota foi obtida — bisseção racional => Rigorous; quadratura
  // adaptativa (Simpson) => Estimated. Unknown = nada alegável (default).
  BoundKind bound = BoundKind::Unknown;
};

// NSolve análogo: raízes com intervalo que as contenha.
// Implementado por varredura de sinais + bisseção racional (núcleo de src/numeric/roots.cpp):
// cada equação pareada com seu unknown (unknowns vazios => símbolo livre derivado da própria
// equação) devolve as raízes REAIS amostráveis com cotas RIGOROSAS. Projection honesta: use
// bounded_roots_outcome quando precisar distinguir "não suportado" de "nenhuma raiz real".
SYMMATH_API std::vector<BoundedValue> bounded_roots(const std::vector<Expression>& equations,
                                        const std::vector<Expression>& unknowns);

// FindRoot análogo: uma testemunha junto à estimativa inicial. Expande [est-2^k, est+2^k] até
// achar bracket verificável (Bolzano) e bissecciona — cota RIGOROSA. Estimativa não racional é
// entrada inválida (reject); sem bracket demonstrável perto da estimativa => ausência tipada.
SYMMATH_API BoundedValue bracketed_root(const Expression& equation, const Expression& unknown,
                            const Expression& initial_estimate);

// Integral numérica (ex-NIntegrate): mantém a fronteira entre exato e aproximado explícita.
// Ligada ao Simpson adaptativo de src/numeric/integrate.cpp: value±error do resultado estimado
// viram o intervalo [lower, upper]; singularidades/divergência chegam como status/failure.
SYMMATH_API BoundedValue definite_integral(const Expression& expression, const Expression& variable,
                               const Expression& from, const Expression& to);

// ADITIVO (gap F10): resultado da varredura com canal de falha. roots vazio + failure
// NotSupported = "não suportado"; roots vazio + failure None + status Converged = varredura
// concluída sem raiz REAL amostrável (completude completa/prova de todas as raízes vive em
// nroots de symmath/numeric/roots.hpp — aqui há só testemunhas utilitárias).
struct BoundedRootsOutcome {
  std::vector<BoundedValue> roots;
  NumericStatus status = NumericStatus::NotConverged;
  FailureKind failure = FailureKind::NotSupported;
};

SYMMATH_API BoundedRootsOutcome bounded_roots_outcome(const std::vector<Expression>& equations,
                                          const std::vector<Expression>& unknowns);

// ADITIVO (gap F10 / DEC-07=B): conversor canônico BoundedValue → Approximation. DECISÃO
// registrada em docs/decisiones.md §DEC-07:
//   value = midpoint (somente quando RACIONAL; midpoint/cotas nulos ou não racionais => ausência
//             tipada Approximation{} Unknown — nunca zero mágico);
//   error = (upper − lower) / 2 em aritmética RACIONAL exata (canon_rat_*, sem double no caminho);
//   bound PRESERVADO, jamais promovido: Rigorous→Rigorous; Estimated→Estimated NUNCA vira prova;
//   convergência ausente OU proveniência sem marca => Unknown (ausência honesta).
SYMMATH_API Approximation approximation_of(const BoundedValue& bounded);

// Alias aditivo do conversor acima — mesma função, dois nomes de descoberta: mantém o símbolo
// histórico intacto enquanto `approximation_of` pasa a ser o nome registrado na DEC-07.
SYMMATH_API Approximation to_approximation(const BoundedValue& bounded);

}  // namespace numeric

}  // namespace symmath
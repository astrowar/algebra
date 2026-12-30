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
#include "symmath/core/failure_enums.hpp"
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

/**
 * @details Encontra as raízes reais amostráveis de um sistema de equações, devolvendo para cada uma um intervalo racional que a contém com cota rigorosa.
 * @param equations equações a resolver
 * @param unknowns incógnitas pareadas às equações; vazias derivam o símbolo livre de cada equação
 * @return raízes reais encontradas com cotas; vetor vazio quando nenhuma raiz real amostrável é encontrada ou a entrada não é suportada.
 * @note Para distinguir "não suportado" de "nenhuma raiz real", use bounded_roots_outcome.
 */
SYMMATH_API std::vector<BoundedValue> bounded_roots(const std::vector<Expression>& equations,
                                        const std::vector<Expression>& unknowns);

/**
 * @details Encontra uma raiz real de uma equação junto a uma estimativa inicial, devolvendo uma testemunha com intervalo racional que a contém.
 * @param equation equação a resolver
 * @param unknown incógnita da equação
 * @param initial_estimate estimativa inicial racional a partir da qual se procura um bracket
 * @return testemunha com cota rigorosa; ausência tipada quando a estimativa não é racional ou nenhum bracket demonstrável é encontrado perto dela.
 */
SYMMATH_API BoundedValue bracketed_root(const Expression& equation, const Expression& unknown,
                            const Expression& initial_estimate);

/**
 * @details Aproxima uma integral definida numérica, devolvendo o resultado como intervalo racional [lower, upper] com status e falha tipados.
 * @param expression integrando
 * @param variable variável de integração
 * @param from limite inferior
 * @param to limite superior
 * @return intervalo estimado do valor; singularidades ou divergência chegam como status/failure, não como valor numérico solto.
 */
SYMMATH_API BoundedValue definite_integral(const Expression& expression, const Expression& variable,
                               const Expression& from, const Expression& to);

// ADITIVO (gap F10): resultado da varredura com canal de falha. roots vazio + failure
// NotSupported = "não suportado"; roots vazio + failure None + status Converged = varredura
// concluída sem raiz REAL amostrável (completude completa/prova de todas as raízes vive em
// n_roots de symmath/numeric/roots.hpp — aqui há só testemunhas utilitárias).
struct BoundedRootsOutcome {
  std::vector<BoundedValue> roots;
  NumericStatus status = NumericStatus::NotConverged;
  FailureKind failure = FailureKind::NotSupported;
};

/**
 * @details Varre as raízes reais de um sistema de equações devolvendo as raízes com intervalo que as contém, acompanhadas de status e falha tipados para distinguir ausência de suporte de ausência de raiz.
 * @param equations equações a resolver
 * @param unknowns incógnitas pareadas às equações; vazias derivam o símbolo livre de cada equação
 * @return raízes com status/failure: vazio com NotSupported significa não suportado; vazio com None e Converged significa varredura concluída sem raiz real amostrável.
 */
SYMMATH_API BoundedRootsOutcome bounded_roots_outcome(const std::vector<Expression>& equations,
                                          const std::vector<Expression>& unknowns);

/**
 * @details Converte um BoundedValue numérico num Approximation canônico, preservando o tipo de cota e usando apenas aritmética racional exata para o erro.
 * @param bounded valor limitado com ponto médio e cotas racionais
 * @return aproximação com valor e erro racionais; ausência tipada Unknown quando o ponto médio ou as cotas não são racionais, quando não há convergência ou quando a proveniência está sem marca.
 */
SYMMATH_API Approximation approximation_of(const BoundedValue& bounded);

}  // namespace numeric

}  // namespace symmath
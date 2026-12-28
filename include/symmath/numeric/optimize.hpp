// Otimização numérica — com o ALCANCE declarado no resultado.
//
// FindMinimum acha um mínimo LOCAL e NMinimize "não garante" o global, segundo a própria página. Aqui
// isso não fica na documentação: OptimizationScope diz qual dos dois foi tentado, e n_minimize jamais
// devolve BoundKind::Rigorous — não existe prova de otimalidade por amostragem.
#pragma once

#include <optional>
#include <vector>

#include "symmath/core/api.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/numeric/roots.hpp"   // StartPoint
#include "symmath/numeric/value.hpp"

namespace symmath {

// Veredito do sistema linear de multiplicadores do certificado KKT (fatia
// C-G01, estendido para singular/inconsistente). Append-only: `Unique` é o
// veredito histórico (implícito antes desta extensão); os demais são
// acrescentados ao fim, sem renumerar. Canal TIPADO (enum + kkt_verdict_name),
// não literal em `reason`: o resultado continua Converged, com o ponto e o
// valor publicados — só a unicidade/consistência dos multiplicadores muda.
enum class KktVerdict {
  Unique,       // solução única em Q, resíduo de estacionariedade recomputado zero, mu_i >= 0 em desigualdades
  NonUnique,    // sistema CONSISTENTE com posto < nº de multiplicadores: existe mu, mas não é único
  Inconsistent  // nenhum mu em Q satisfaz a estacionariedade (ex.: gradiente ativo zero com grad f != 0)
};

/**
 * @details Devolve o nome diagnóstico do veredito KKT.
 * @return Nome ASCII do veredito, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* kkt_verdict_name(KktVerdict verdict);

// Certificado KKT EXATO para um resultado restrito convergido (fatia C-G01).
//
// Convenção: cada restrição ativa é reescrita na forma g(x) <= 0 (desigualdades
// `<=`/`<`: g = lhs - rhs; `>=`/`>`: g = rhs - lhs; igualdades: g = lhs - rhs,
// com sinal livre). O certificado publica os índices das restrições ativas
// (g == 0 exato no ponto publicado), os multiplicadores que satisfazem
//   grad f(p) + sum_i mu_i * grad g_i(p) == 0
// exatamente sobre Q, e o resíduo de estacionariedade calculado (vetor zero
// quando publicado). Só existe quando os gradientes (via differentiate) e os
// valores de g avaliam exatamente em Q no ponto e o sistema de multiplicadores
// tem solução ÚNICA com sinal de desigualdade conforme o sentido: mu_i >= 0
// para mínimos e mu_i <= 0 para máximos (mesma forma de estacionariedade;
// o máximo é calculado para -f e traduzido com mu_i = -lambda_i). Ausência = sem
// certificado: OptimizationResult::kkt fica nullopt (nunca multiplicador
// aproximado nem resíduo tolerado).
//
// Veredito (C-G01 estendido): quando o sistema de multiplicadores é singular
// mas CONSISTENTE, o certificado é publicado com verdict = NonUnique e
// determined = true (o ponto é estacionário em Q: algum mu existe), mas
// `multipliers` fica VAZIO — multiplicador não único jamais é publicado.
// Quando é INCONSISTENTE, verdict = Inconsistent e determined = false, também
// sem multiplicadores nem resíduo. Nos dois casos `active_constraint_indices`
// segue exato e `stationarity_residual` fica vazio (não há mu único com o
// qual recomputá-lo). Só Unique publica multipliers/resíduo.
struct KktCertificate {
  KktVerdict verdict = KktVerdict::Unique;  // veredito do sistema de multiplicadores
  // true ⇔ o sistema de multiplicadores ativos é CONSISTENTE em Q (algum mu
  // satisfaz a estacionariedade exata no ponto publicado) — determinação do
  // PONTO, não dos multiplicadores: NonUnique tem determined = true com
  // multipliers vazio; Inconsistent tem determined = false.
  bool determined = false;
  std::vector<std::size_t> active_constraint_indices;  // índices em `constraints`, ordem de entrada
  std::vector<Rational> multipliers;                    // mesmo comprimento/ordem que active_constraint_indices; VAZIO salvo Unique
  std::vector<Rational> stationarity_residual;          // um por variável; todos zero quando Unique (vazio nos demais vereditos)
};

enum class OptimizationScope { Local, GlobalAttempt };

/**
 * @details Devolve o nome diagnóstico do escopo de otimização.
 * @return Nome ASCII do escopo, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* optimization_scope_name(OptimizationScope scope);

struct OptimizationResult {
  Approximation value;
  std::vector<ComplexApproximation> point;
  OptimizationScope scope = OptimizationScope::Local;
  NumericStatus status = NumericStatus::NotConverged;
  FailureKind failure = FailureKind::NotSupported;
  // [B1] Motivo nomeado da ausência quando a recusa é específica (ex.: restrições
  // enviadas a um método que não as implementa). nullptr = ausência sem motivo
  // específico — distinto de "não convergido": a busca nem começou. Additive-only.
  const char* reason = nullptr;
  // [follow-up] avisos viram DADOS (§princípio 4): estimativa sem prova viaja rotulada.
  std::vector<NumericWarning> warnings;
  // [C-G01] Certificado KKT exato, só quando a fatia exata fecha (ver KktCertificate).
  // nullopt = sem certificado (gradientes/ativos não-exatos, sinal de desigualdade
  // violado, busca não convergida ou sem restrições): ausência honesta, nunca
  // palpite. Sistema de multiplicadores singular-consistente ou inconsistente
  // NÃO é mais nullopt: kkt é presente com verdict NonUnique/Inconsistent e
  // multipliers vazio (ver KktCertificate). Additive-only.
  std::optional<KktCertificate> kkt;

  /**
   * @details Verifica se a otimização convergiu sem falha tipada.
   * @return true quando status é Converged e failure é None.
   */
  SYMMATH_API bool converged() const {
    return status == NumericStatus::Converged && failure == FailureKind::None;
  }
};

/**
 * @details Encontra um mínimo local da função objetivo a partir dos pontos iniciais.
 * @param starts pontos iniciais de partida.
 * @return Resultado da otimização com valor, ponto, escopo e status.
 * @note Restrições (nós Logic::Relation: <, <=, >, >=, ==) são avaliadas por
 * amostragem em cada candidato: candidatos inviáveis são rejeitados pelo filtro
 * de viabilidade e a partida é procurada numa varredura determinística de
 * deslocamentos quando o ponto inicial é inviável. Ausências nomeadas em
 * `reason`: "unsupported_constraint_form" (forma fora do escopo), "no_feasible_start"
 * (nenhum candidato da varredura viável) e "constraint_not_evaluable" (restrição
 * não amostrável). O resultado continua Local/Estimated: a viabilidade é
 * verificada por amostragem. Quando a busca converge com restrições, um
 * certificado KKT exato (OptimizationResult::kkt) é tentado: gradientes via
 * differentiate avaliados exatamente em Q no ponto, conjunto ativo por
 * g == 0 exato e multiplicadores únicos; se qualquer passo não fecha
 * exatamente, kkt fica nullopt (sem certificado fabricado). Sistema
 * singular-consistente ou inconsistente publica kkt com verdict
 * NonUnique/Inconsistent e sem multiplicadores (ver KktCertificate).
 */
SYMMATH_API OptimizationResult find_minimum(const Expression& objective,
                                            const std::vector<StartPoint>& starts,
                                            const std::vector<Expression>& constraints = {},
                                            const NumericOptions& options = {});

/**
 * @details Encontra um mínimo local da função objetivo a partir de zero em cada variável.
 * @param variables variáveis de decisão, partidas do zero.
 * @return Resultado da otimização com valor, ponto, escopo e status.
 * @note O escopo é Local; com restrições e busca convergida, tenta o mesmo
 * certificado KKT exato de find_minimum (OptimizationResult::kkt, nullopt se
 * não fechar exatamente; verdict NonUnique/Inconsistent sem multiplicadores
 * quando o sistema de multiplicadores é singular-consistente/inconsistente).
 */
SYMMATH_API OptimizationResult n_minimize(const Expression& objective,
                                          const std::vector<Expression>& variables,
                                          const std::vector<Expression>& constraints = {},
                                          const NumericOptions& options = {});

/**
 * @details Encontra um máximo local da função objetivo a partir dos pontos iniciais.
 * @param starts pontos iniciais de partida.
 * @return Resultado da otimização com valor, ponto, escopo e status.
 * @note O escopo é Local; o valor é Estimated, nunca Rigorous. Com restrições
 * e busca convergida, publica o mesmo certificado KKT exato de find_minimum
 * traduzido para o objetivo original (ver KktCertificate): o certificado de
 * -f é calculado e mu_i = -lambda_i, com resíduo recomputado exatamente sobre
 * f; NonUnique/Inconsistent publicam apenas os índices ativos.
 */
SYMMATH_API OptimizationResult find_maximum(const Expression& objective,
                                            const std::vector<StartPoint>& starts,
                                            const std::vector<Expression>& constraints = {},
                                            const NumericOptions& options = {});

/**
 * @details Encontra um máximo local da função objetivo a partir de zero em cada variável.
 * @param variables variáveis de decisão, partidas do zero.
 * @return Resultado da otimização com valor, ponto, escopo e status.
 * @note O escopo é Local; com restrições e busca convergida, tenta o mesmo
 * certificado KKT exato traduzido de -f para f de find_maximum (ver
 * KktCertificate; nullopt se a recomputação exata não fechar).
 */
SYMMATH_API OptimizationResult n_maximize(const Expression& objective,
                                          const std::vector<Expression>& variables,
                                          const std::vector<Expression>& constraints = {},
                                          const NumericOptions& options = {});

}  // namespace symmath

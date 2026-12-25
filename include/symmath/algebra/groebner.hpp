// Bases de Groebner — infraestrutura exata sobre Q[x1..xn] e GF(p)[x1..xn].
// Implementa docs/GROEBNER_BASIS_IMPLEMENTATION.md: polinomios esparsos ordenados pela ordem
// monomial vigente, divisao multivariada (normal_form), S-polinomios, algoritmo de Buchberger
// com criterio do produto e base reduzida monica deterministica.
//
// CONTRATO:
//   * a saida OK e a base reduzida monica unica (a menos da ordem da lista, aqui fixa: monomios
//     lideres decrescentes); ideal(G) == ideal(F), nunca apenas uma lista de geradores plausivel;
//   * [] = ideal zero (toda atribuicao satisfaz 0=0); [1] = ideal unitario (nenhuma solucao no
//     fecho algebrico). G != [1] NAO garante solucao em Q/R (ex.: x^2+1);
//   * geradores podem ser polinomios ou equacoes cond_equal(lhs, rhs) — interpretadas como
//     lhs-rhs. Racionais nao-polinomiais, funcoes, expoentes negativos/fracionarios, simbolos
//     nao declarados, coeficientes fora do corpo e GF(p) com p nao primo => InvalidInput
//     (limpar denominadores de equacoes racionais introduziria solucoes esporias e nao e feito);
//   * limites estourados => ResourceLimit com a base VAZIA (nunca []/[1] parcial como se fosse
//     resultado); overflow de expoente/coeficiente => Overflow explicito, nunca wraparound;
//   * sem float/epsilon em teste de coeficiente zero: QQ usa Rational exato, GF(p) usa residuos
//     inteiros normalizados. Sem excecoes: todo canal de falha e um status tipado.

#pragma once
#include "symmath/core/api.hpp"

#include <cstddef>
#include <optional>
#include <vector>

#include "symmath/algebra/structural.hpp"  // Replacement (GroebnerSolveResult)
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"  // FailureKind (GroebnerSolveResult)

namespace symmath {

/// Ordem monomial. vars = [x1, ..., xn] estabelece x1 > x2 > ... > xn.
enum class GroebnerOrder { Lex, Grlex, Grevlex };
/**
 * @details Devolve o nome estável da ordem monomial indicada.
 * @param order Ordem monomial cuja designação textual é solicitada.
 * @return Nome ASCII da ordem, nunca nulo.
 */
SYMMATH_API const char* groebner_order_name(GroebnerOrder order);

/// Corpo de coeficientes. QQ por padrao; GF(p) somente para p primo (validado em tempo de
/// execucao — groebner_gf(6) nao lanca, devolve InvalidInput no calculo).
enum class GroebnerDomainKind { QQ, GF };

struct GroebnerDomain {
  GroebnerDomainKind kind = GroebnerDomainKind::QQ;
  long long prime = 0;  // valido somente quando kind == GF
};

/**
 * @details Constrói o domínio de coeficientes sobre os racionais.
 * @return GroebnerDomain com kind QQ.
 */
SYMMATH_API GroebnerDomain groebner_qq();
/**
 * @details Constrói o domínio de coeficientes sobre o corpo finito de característica indicada.
 * @param prime Característica do corpo finito desejado.
 * @return GroebnerDomain com kind GF e a característica indicada.
 * @note A primalidade é validada no cálculo, não nesta construção.
 */
SYMMATH_API GroebnerDomain groebner_gf(long long prime);
/**
 * @details Testa se o valor inteiro é número primo.
 * @param value Inteiro a testar.
 * @return true se value é primo; false em caso contrário, inclusive para valores menores que 2.
 */
SYMMATH_API bool groebner_is_prime(long long value);

/// Limites de recursos: -1 (padrao) = sem teto proprio; 0 e um teto real zero (ex.:
/// max_pairs_processed=0 forca ResourceLimit em qualquer caso que precise de pares,
/// conforme a secao 10.5 da especificacao). Contadores deterministas sao a medida
/// preferida em alvo sem relogio confiavel; timeout_ms e opcional.
struct GroebnerLimits {
  long long max_pairs_processed = -1;
  long long max_reduction_steps = -1;
  long long max_basis_elements = -1;
  long long max_total_terms = -1;
  long long max_degree = -1;
  long long max_coefficient_bits = -1;
  long long timeout_ms = -1;
  bool product_criterion = true;  // criterio do produto de Buchberger (seguro; desligavel p/ teste)
};

enum class GroebnerStatus { Ok, InvalidInput, Unsupported, ResourceLimit, Overflow, Cancelled, InternalError };
/**
 * @details Devolve o nome estável do status de um cálculo de Groebner.
 * @param status Status cuja designação textual é solicitada.
 * @return Nome ASCII do status, nunca nulo.
 */
SYMMATH_API const char* groebner_status_name(GroebnerStatus status);

struct GroebnerStats {
  long long pairs_processed = 0;
  long long pairs_skipped = 0;     // pares descartados pelo criterio do produto
  long long reduction_steps = 0;
  long long max_degree_seen = 0;
  long long max_terms_seen = 0;
  long long max_coefficient_bits_seen = 0;
};

/// Resultado de groebner()/eliminate(). Sob status != Ok, `basis` esta vazia e `reason`
/// nomeia a frente de recusa — nunca interpretar basis vazia sob recusa como ideal zero.
struct GroebnerResult {
  GroebnerStatus status = GroebnerStatus::InternalError;
  std::vector<Expression> basis;  // valida somente quando ok()
  GroebnerStats stats;
  const char* reason = nullptr;
  /**
   * @details Indica se o resultado de GroebnerResult corresponde a uma base válida.
   * @return true somente quando o status é Ok.
   */
  SYMMATH_API bool ok() const { return status == GroebnerStatus::Ok; }
};

/**
 * @details Computa a base reduzida de Groebner de um conjunto de geradores.
 * @param generators Geradores do ideal.
 * @param vars Variáveis do anel, em ordem.
 * @param order Ordem monomial.
 * @param domain Corpo de coeficientes.
 * @param limits Limites de recursos.
 * @return GroebnerResult com a base ordenada por monômio líder decrescente e cada elemento mônico.
 */
SYMMATH_API GroebnerResult groebner(const std::vector<Expression>& generators,
                                    const std::vector<Expression>& vars,
                                    GroebnerOrder order = GroebnerOrder::Lex,
                                    GroebnerDomain domain = GroebnerDomain{},
                                    const GroebnerLimits& limits = GroebnerLimits{});

/// Resto normal de f pela lista `divisors` (ordem da lista decide o divisor; com base de
/// Groebner o resto e independente dessa escolha). Pre-condicao de entrada: todos os
/// polinomios no mesmo anel (vars/order/domain).
struct GroebnerReductionResult {
  GroebnerStatus status = GroebnerStatus::InternalError;
  Expression remainder;  // valido somente quando ok()
  long long reduction_steps = 0;
  const char* reason = nullptr;
  /**
   * @details Indica se o resultado de redução de Groebner corresponde a um resto válido.
   * @return true somente quando o status é Ok.
   */
  SYMMATH_API bool ok() const { return status == GroebnerStatus::Ok; }
};

/**
 * @details Calcula o resto normal de um polinômio pela lista de divisores indicada.
 * @param f Polinômio reduzido.
 * @param divisors Divisores usados na redução.
 * @param vars Variáveis do anel, em ordem.
 * @param order Ordem monomial da divisão.
 * @param domain Corpo de coeficientes.
 * @param limits Limites de recursos do cálculo.
 * @return GroebnerReductionResult com o resto válido somente em status Ok.
 */
SYMMATH_API GroebnerReductionResult polynomial_reduce(const Expression& f,
                                                      const std::vector<Expression>& divisors,
                                                      const std::vector<Expression>& vars,
                                                      GroebnerOrder order = GroebnerOrder::Lex,
                                                      GroebnerDomain domain = GroebnerDomain{},
                                                      const GroebnerLimits& limits = GroebnerLimits{});

/**
 * @details Testa se um conjunto é base de Groebner pelo critério de Buchberger.
 * @param basis Candidato a base de Groebner.
 * @param vars Variáveis do anel, em ordem.
 * @param order Ordem monomial.
 * @param domain Corpo de coeficientes.
 * @param limits Limites de recursos.
 * @return true somente quando todos os S-polinômios dos pares distintos têm resto zero; entrada inválida ou erro de limite devolve false.
 */
SYMMATH_API bool is_groebner(const std::vector<Expression>& basis,
                             const std::vector<Expression>& vars,
                             GroebnerOrder order = GroebnerOrder::Lex,
                             GroebnerDomain domain = GroebnerDomain{},
                             const GroebnerLimits& limits = GroebnerLimits{});

/**
 * @details Testa se um polinômio pertence ao ideal gerado por uma base pelo resto normal.
 * @param basis Base de Groebner do ideal.
 * @param f Polinômio testado.
 * @param vars Variáveis do anel, em ordem.
 * @param order Ordem monomial.
 * @param domain Corpo de coeficientes.
 * @param limits Limites de recursos.
 * @return true quando o resto normal de f pela base é zero; com base de Groebner decide pertinência ao ideal.
 */
SYMMATH_API bool ideal_contains(const std::vector<Expression>& basis, const Expression& f,
                                const std::vector<Expression>& vars,
                                GroebnerOrder order = GroebnerOrder::Lex,
                                GroebnerDomain domain = GroebnerDomain{},
                                const GroebnerLimits& limits = GroebnerLimits{});

/**
 * @details Elimina variáveis de um conjunto de geradores calculando a base de eliminação LEX.
 * @param generators Geradores do ideal.
 * @param vars Variáveis do anel, em ordem.
 * @param eliminated Variáveis eliminadas.
 * @param domain Corpo de coeficientes.
 * @param limits Limites de recursos.
 * @return GroebnerResult com os elementos da base LEX sem nenhuma variável eliminada.
 */
SYMMATH_API GroebnerResult eliminate(const std::vector<Expression>& generators,
                                     const std::vector<Expression>& vars,
                                     const std::vector<Expression>& eliminated,
                                     GroebnerDomain domain = GroebnerDomain{},
                                     const GroebnerLimits& limits = GroebnerLimits{});

// --- Resolucao de sistemas polinomiais nao-lineares (fallback de solve) ------------------
// Limites da rota de resolucao: os defaults preservam os tetos hardcoded do fallback
// historico do REPL (max_pairs_processed=4096, max_reduction_steps=100000). Sao
// mapeados, sem outros campos, para GroebnerLimits de groebner() (LEX/QQ, criterio do
// produto ligado). Um teto 0 e um teto real zero, como em GroebnerLimits.
struct GroebnerSolveLimits {
  long long max_pairs_processed = 4096;
  long long max_reduction_steps = 100000;
};

/// Resultado de groebner_solve_system(). `failure == FailureKind::None` cobre os dois
/// sucessos (solutions nao vazio, ou proven_empty com solutions vazio); sob qualquer
/// outra FailureKind, `solutions` esta vazio e `proven_empty` e falso. `reason` carrega
/// o literal ASCII exato da frente de recusa (ver abaixo) ou nullptr quando nao ha
/// recusa nomeada — nunca inventar literal: a tabela e append-only.
struct GroebnerSolveResult {
  std::vector<std::vector<Replacement>> solutions;  // uma lista de ligações por solução, na ordem de `unknowns`
  bool proven_empty = false;  // somente base [1] (ideal unitário): vazio PROVADO sobre o fecho algébrico
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
  /**
   * @details Indica se o resultado de resolução de sistema de Groebner não sofreu recusa.
   * @return true somente quando failure é FailureKind::None.
   */
  SYMMATH_API bool ok() const { return failure == FailureKind::None; }
};

/**
 * @details Resolve um sistema polinomial não-linear pela base LEX sobre QQ com substituição retroativa.
 * @param equations Equações cond_equal(lhs, rhs) a resolver.
 * @param unknowns Símbolos incógnitas, em ordem x1 > ... > xn.
 * @param limits Limites de pares e passos de redução.
 * @return GroebnerSolveResult com as soluções, proven_empty somente para base [1], ou falha nomeada conforme a tabela de recusas.
 */
SYMMATH_API GroebnerSolveResult groebner_solve_system(const std::vector<Expression>& equations,
                                                      const std::vector<Expression>& unknowns,
                                                      const GroebnerSolveLimits& limits = GroebnerSolveLimits{});

/**
 * @details Compara dois vetores de expoentes segundo uma ordem monomial.
 * @param a Vetor de expoentes comparado.
 * @param b Vetor de expoentes de referência.
 * @param order Ordem monomial do confronto.
 * @return Valor positivo quando a é maior que b, negativo quando menor e zero quando iguais.
 * @note Pré-condição: a e b têm o mesmo tamanho.
 */
SYMMATH_API int groebner_compare_exponents(const std::vector<long long>& a,
                                           const std::vector<long long>& b, GroebnerOrder order);
/**
 * @details Testa se o monômio de expoentes a divide o monômio de expoentes b.
 * @param a Vetor de expoentes do dividendo.
 * @param b Vetor de expoentes do dividendo dividido.
 * @return true se cada expoente de a é menor ou igual ao correspondente de b.
 * @note Pré-condição: a e b têm o mesmo tamanho.
 */
SYMMATH_API bool monomial_divides(const std::vector<long long>& a, const std::vector<long long>& b);
/**
 * @details Calcula o quociente de dois monômios dados por vetores de expoentes.
 * @param b Vetor de expoentes do dividendo.
 * @param a Vetor de expoentes do divisor.
 * @return Vetor de expoentes de b/a quando a divide b; nullopt caso contrário.
 * @note Pré-condição: a e b têm o mesmo tamanho.
 */
SYMMATH_API std::optional<std::vector<long long>> monomial_quotient(const std::vector<long long>& b,
                                                                     const std::vector<long long>& a);
/**
 * @details Calcula o mínimo múltiplo comum de dois monômios dados por vetores de expoentes.
 * @param a Vetor de expoentes do primeiro monômio.
 * @param b Vetor de expoentes do segundo monômio.
 * @return Vetor de expoentes do MMC, com o máximo componente a componente.
 * @note Pré-condição: a e b têm o mesmo tamanho.
 */
SYMMATH_API std::vector<long long> monomial_lcm(const std::vector<long long>& a,
                                                const std::vector<long long>& b);
/**
 * @details Testa se dois monômios dados por vetores de expoentes são coprimos.
 * @param a Vetor de expoentes do primeiro monômio.
 * @param b Vetor de expoentes do segundo monômio.
 * @return true quando nenhum expoente correspondente é positivo nos dois monômios.
 * @note Pré-condição: a e b têm o mesmo tamanho.
 */
SYMMATH_API bool monomials_coprime(const std::vector<long long>& a, const std::vector<long long>& b);

/// Resultado de uma operacao que devolve um polinomio (monic, S-polinomio).
struct GroebnerExpressionResult {
  GroebnerStatus status = GroebnerStatus::InternalError;
  Expression expression;  // valido somente quando ok()
  const char* reason = nullptr;
  /**
   * @details Indica se o resultado de uma operação elementar de Groebner é válido.
   * @return true somente quando o status é Ok.
   */
  SYMMATH_API bool ok() const { return status == GroebnerStatus::Ok; }
};

/**
 * @details Normaliza um polinômio dividindo pelo seu coeficiente líder.
 * @param f Polinômio normalizado.
 * @param vars Variáveis do anel, em ordem.
 * @param domain Corpo de coeficientes.
 * @return GroebnerExpressionResult com f mônico; polinômio zero devolve zero e, em GF(p), o líder é invertido módulo p.
 */
SYMMATH_API GroebnerExpressionResult groebner_monic(const Expression& f,
                                                    const std::vector<Expression>& vars,
                                                    GroebnerDomain domain = GroebnerDomain{});
/**
 * @details Calcula o S-polinômio de dois polinômios conforme a seção 5 do documento.
 * @param p Primeiro polinômio.
 * @param q Segundo polinômio.
 * @param vars Variáveis do anel, em ordem.
 * @param order Ordem monomial.
 * @param domain Corpo de coeficientes.
 * @return GroebnerExpressionResult com o S-polinômio; p ou q zero devolve InvalidInput.
 */
SYMMATH_API GroebnerExpressionResult groebner_s_polynomial(const Expression& p,
                                                           const Expression& q,
                                                           const std::vector<Expression>& vars,
                                                           GroebnerOrder order = GroebnerOrder::Lex,
                                                           GroebnerDomain domain = GroebnerDomain{});

// --- Certificacao independente (secao 11) -----------------------------------------
// Verdict de groebner_verify: alem de monicidade/reducao, S-polinomios e NF(fi,G)==0,
// recomputa a base de F e compara com G (unicidade da base reduzida) — sem isso,
// G=[1] passaria indevidamente nos testes 1-3 para qualquer F satisfativel.
// Nota: NF(fi,G)==0 prova ideal(F) subset ideal(G); a comparacao com a base recomputada
// prova tambem o outro sentido, sem depender de certificados de pertinencia.
enum class GroebnerVerification {
  Valid,
  InvalidInput,
  ResourceLimit,
  Overflow,
  Unsupported,
  ZeroPolynomial,
  NotMonic,
  NotReduced,
  GeneratorNotInIdeal,
  SPolynomialNonzero,
  BasisMismatch
};
/**
 * @details Devolve o nome estável do veredito de verificação de base de Groebner.
 * @param verdict Veredito cuja designação textual é solicitada.
 * @return Nome ASCII do veredito, nunca nulo.
 */
SYMMATH_API const char* groebner_verification_name(GroebnerVerification verdict);

struct GroebnerVerificationResult {
  GroebnerVerification verdict = GroebnerVerification::InvalidInput;
  const char* reason = nullptr;
  /**
   * @details Indica se o veredito de verificação de base de Groebner é de validade.
   * @return true somente quando o veredito é GroebnerVerification::Valid.
   */
  SYMMATH_API bool valid() const { return verdict == GroebnerVerification::Valid; }
};

/**
 * @details Verifica independentemente se um candidato é a base reduzida de Groebner dos geradores dados.
 * @param generators Geradores do ideal cuja base é verificada.
 * @param candidate Candidato a base de Groebner.
 * @param vars Variáveis do anel, em ordem.
 * @param order Ordem monomial da verificação.
 * @param domain Corpo de coeficientes.
 * @param limits Limites de recursos do cálculo.
 * @return GroebnerVerificationResult com o veredito da verificação.
 */
SYMMATH_API GroebnerVerificationResult groebner_verify(const std::vector<Expression>& generators,
                                                       const std::vector<Expression>& candidate,
                                                       const std::vector<Expression>& vars,
                                                       GroebnerOrder order = GroebnerOrder::Lex,
                                                       GroebnerDomain domain = GroebnerDomain{},
                                                       const GroebnerLimits& limits = GroebnerLimits{});

}  // namespace symmath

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

#include "symmath/core/expression.hpp"

namespace symmath {

/// Ordem monomial. vars = [x1, ..., xn] estabelece x1 > x2 > ... > xn.
enum class GroebnerOrder { Lex, Grlex, Grevlex };
SYMMATH_API const char* groebner_order_name(GroebnerOrder order);

/// Corpo de coeficientes. QQ por padrao; GF(p) somente para p primo (validado em tempo de
/// execucao — groebner_gf(6) nao lanca, devolve InvalidInput no calculo).
enum class GroebnerDomainKind { QQ, GF };

struct GroebnerDomain {
  GroebnerDomainKind kind = GroebnerDomainKind::QQ;
  long long prime = 0;  // valido somente quando kind == GF
};

SYMMATH_API GroebnerDomain groebner_qq();
SYMMATH_API GroebnerDomain groebner_gf(long long prime);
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
  SYMMATH_API bool ok() const { return status == GroebnerStatus::Ok; }
};

/// Base reduzida de Groebner de F em `vars`/`order`/`domain`. Saida ordenada por monomio
/// lider decrescente; cada elemento monico e sem termo divisivel pelo lider de outro.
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
  SYMMATH_API bool ok() const { return status == GroebnerStatus::Ok; }
};

SYMMATH_API GroebnerReductionResult polynomial_reduce(const Expression& f,
                                                      const std::vector<Expression>& divisors,
                                                      const std::vector<Expression>& vars,
                                                      GroebnerOrder order = GroebnerOrder::Lex,
                                                      GroebnerDomain domain = GroebnerDomain{},
                                                      const GroebnerLimits& limits = GroebnerLimits{});

/// True somente se todos os S-polinomios dos pares distintos de G tem resto zero por G
/// (criterio de Buchberger). Entrada invalida/erro de limite => false (use
/// groebner_verify para distinguir a causa).
SYMMATH_API bool is_groebner(const std::vector<Expression>& basis,
                             const std::vector<Expression>& vars,
                             GroebnerOrder order = GroebnerOrder::Lex,
                             GroebnerDomain domain = GroebnerDomain{},
                             const GroebnerLimits& limits = GroebnerLimits{});

/// true sse normal_form(f, G) == 0. Se G e base de Groebner, isso decide pertinencia ao
/// ideal; NF==0 prova f in ideal(G) mesmo sem a hipotesa, o converso exige a base.
SYMMATH_API bool ideal_contains(const std::vector<Expression>& basis, const Expression& f,
                                const std::vector<Expression>& vars,
                                GroebnerOrder order = GroebnerOrder::Lex,
                                GroebnerDomain domain = GroebnerDomain{},
                                const GroebnerLimits& limits = GroebnerLimits{});

/// Elimina `eliminated` de F: reordena vars como [eliminated..., restantes...] e calcula a
/// base LEX; devolve os elementos sem nenhuma variavel eliminada (ideal de eliminacao).
/// O ideal de eliminacao descreve o fecho de Zariski da projecao, nao necessariamente a
/// projecao como conjunto (ex.: eliminar x de xy-1 da [], mas y=0 nao levanta solucao).
SYMMATH_API GroebnerResult eliminate(const std::vector<Expression>& generators,
                                     const std::vector<Expression>& vars,
                                     const std::vector<Expression>& eliminated,
                                     GroebnerDomain domain = GroebnerDomain{},
                                     const GroebnerLimits& limits = GroebnerLimits{});

// --- Operacoes elementares (secao 2-3 do documento) -------------------------------
// Vetores de expoentes de mesmo tamanho (pre-condicao); compare > 0 => a maior que b.
SYMMATH_API int groebner_compare_exponents(const std::vector<long long>& a,
                                           const std::vector<long long>& b, GroebnerOrder order);
SYMMATH_API bool monomial_divides(const std::vector<long long>& a, const std::vector<long long>& b);
// b/a quando a divide b; nullopt caso contrario.
SYMMATH_API std::optional<std::vector<long long>> monomial_quotient(const std::vector<long long>& b,
                                                                     const std::vector<long long>& a);
SYMMATH_API std::vector<long long> monomial_lcm(const std::vector<long long>& a,
                                                const std::vector<long long>& b);
SYMMATH_API bool monomials_coprime(const std::vector<long long>& a, const std::vector<long long>& b);

/// Resultado de uma operacao que devolve um polinomio (monic, S-polinomio).
struct GroebnerExpressionResult {
  GroebnerStatus status = GroebnerStatus::InternalError;
  Expression expression;  // valido somente quando ok()
  const char* reason = nullptr;
  SYMMATH_API bool ok() const { return status == GroebnerStatus::Ok; }
};

/// f / LC(f) para f != 0; f zero devolve zero. Em GF(p) o coeficiente lider e invertido mod p.
SYMMATH_API GroebnerExpressionResult groebner_monic(const Expression& f,
                                                    const std::vector<Expression>& vars,
                                                    GroebnerDomain domain = GroebnerDomain{});
/// S(p, q) conforme a secao 5 (o termo do MMC lider cancela exatamente). p ou q zero => InvalidInput.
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
SYMMATH_API const char* groebner_verification_name(GroebnerVerification verdict);

struct GroebnerVerificationResult {
  GroebnerVerification verdict = GroebnerVerification::InvalidInput;
  const char* reason = nullptr;
  SYMMATH_API bool valid() const { return verdict == GroebnerVerification::Valid; }
};

SYMMATH_API GroebnerVerificationResult groebner_verify(const std::vector<Expression>& generators,
                                                       const std::vector<Expression>& candidate,
                                                       const std::vector<Expression>& vars,
                                                       GroebnerOrder order = GroebnerOrder::Lex,
                                                       GroebnerDomain domain = GroebnerDomain{},
                                                       const GroebnerLimits& limits = GroebnerLimits{});

}  // namespace symmath

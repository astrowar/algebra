// algebraic.hpp — Phases A, B and D of docs/symmath_v2_extensoes_algebricas_exatas.md:
// exact arithmetic in Q[t]/m for certified-irreducible m, real root isolation
// with embedded algebraic numbers (irreducible factor + isolating interval),
// polynomials over a field K (divrem/gcd/xgcd/factor, partial factorisation
// reported honestly), and cyclotomic polynomials. Phase C (complex isolation,
// compositum) and Phase E (finite fields) remain explicit Unsupported stubs.
//
// DESIGN (adapted to the inventory, not the spec pseudocode):
//   * No Context/arena/handle system exists in the codebase, so Field and Element
//     are immutable VALUE types: a Field carries its monic modulus; an Element
//     carries its Field. "Same field" = identical monic modulus; operations
//     between different moduli fail with DomainMismatch. Two Fields built from
//     different scalings of the same modulus are the same field after
//     normalization.
//   * Coefficients are the existing symmath::Rational (BigInt Integer pairs,
//     normalized, positive denominator). No second BigInt, no second
//     simplifier: polynomial arithmetic here is a thin dense kernel over
//     Rational; irreducibility/factorization is certified by Eisenstein
//     (plain / translated) and by a complete modular factorization proof
//     (factor mod p, Hensel lift, Mignotte bound) — never by assumption.
//   * QPoly = std::vector<Rational> in ASCENDING order, trimmed; empty == 0.
//   * Phase C/E entry points are present ONLY as stubs returning
//     Unsupported (see the bottom of this header). Nothing simulates them.
//     Phase D entry points below are implemented (factor reports Partial
//     whenever completeness is not proven; root_of_unity stays Unsupported
//     because it needs Phase C complex isolation).
//   * Errors are typed (ErrorCode); Result<T> carries a value or an Error.
//     No exceptions are used (the library is -fno-exceptions).
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "symmath/core/interval.hpp"
#include "symmath/core/rational_value.hpp"

namespace symmath::algebraic {

// Dense polynomial over Q, coefficients ASCENDING (c0 + c1*t + ...).
// Canonical form: trailing zeros trimmed; the zero polynomial is the empty
// vector. A non-empty polynomial's last coefficient is non-zero.
/**
 * @details Polinômio denso sobre Q, coeficientes em ordem CRESCENTE
 *        (c0 + c1*t + ...). Forma canônica: zeros finais removidos; o
 *        polinômio zero é o vetor vazio.
 */
using QPoly = std::vector<Rational>;

// Dense polynomial over Z, coefficients ASCENDING, same trimming convention.
/**
 * @details Polinômio denso sobre Z, coeficientes em ordem crescente,
 *        mesma convenção de remoção de zeros finais (vazio == zero).
 */
using ZPoly = std::vector<Integer>;

/**
 * @details Códigos de erro tipados da API algébrica. Toda operação
 *        pública devolve `Result<T>` com valor ou um destes códigos; nenhum
 *        caminho usa exceções (a biblioteca é compilada com -fno-exceptions).
 */
enum class ErrorCode : std::uint8_t {
  None,
  InvalidPolynomial,      // zero / constant modulus, empty, bad shape
  InvalidIndex,           // rootof index out of range for distinct real roots
  InvalidCertificate,     // interval does not isolate exactly one root
  ReducibleModulus,       // modulus proved reducible over Q (not a field)
  UnknownIrreducibility, // no certificate succeeded / budget exhausted
  DomainMismatch,         // operands belong to different fields
  DivisionByZero,
  NonInvertible,          // non-zero element with no inverse (quotient ring)
  NotAlgebraic,           // (reserved; Phase C)
  NotInField,             // (reserved; Phase C)
  NotReal,                // (reserved; Phase C)
  Unordered,              // (reserved; Phase C)
  Unsupported,            // Phase C/D/E, or cross-field op needing compositum
  BudgetExceeded,
  OutOfMemory,
  InternalInvariant
};

/**
 * @details Erro retornado em `Result<T>` quando `ok == false`.
 *        @note O campo `message` é diagnóstico; o contrato é o `code`.
 */
struct Error {
  ErrorCode code = ErrorCode::None;
  std::string message;
};

/**
 * @details Resultado tipado de uma operação: ou `value` (quando `ok`)
 *        ou `error` (código + mensagem). Substituí o uso de exceções e de
 *        sentinelas/booleans ad hoc na fachada.
 */
template <typename T>
struct Result {
  bool ok = false;
  T value{};
  Error error{};
  static Result make_ok(T v) {
    Result r;
    r.ok = true;
    r.value = std::move(v);
    return r;
  }
  static Result make_err(ErrorCode c, std::string msg = "") {
    Result r;
    r.error.code = c;
    r.error.message = std::move(msg);
    return r;
  }
};

template <typename T>
[[nodiscard]] inline bool ok(const Result<T>& r) { return r.ok; }
template <typename T>
[[nodiscard]] inline const T& value_of(const Result<T>& r) { return r.value; }
template <typename T>
[[nodiscard]] inline const Error& error_of(const Result<T>& r) { return r.error; }

// Work / size budgets. Defaults are desktop-generous; callers on embedded
// targets tighten them. Every public operation checks max_coeff_bits after
// each reduction and counts work units (multiplications, Sturm evaluations,
// bisection steps) against max_work / max_refine_steps.
/**
 * @details Orçamentos de trabalho/tamanho (grau, bits por coeficiente,
 *        passos de refinamento, unidades de trabalho e bytes temporários).
 *        Padrões são generosos para desktop; alvos embarcados apertam os
 *        valores. Operações públicas conferem `max_coeff_bits` após cada
 *        redução e devolvem `BudgetExceeded` em vez de trabalhar sem limite.
 *        @note `use_eisenstein`/`use_translation`/`use_modular_factorization`
 *        desligados fazem módulos sem outro certificado serem recusados
 *        (A15), nunca aceitos por hipótese.
 */
struct Limits {
  std::uint32_t max_degree = 64;
  // Resultant-sized inverses in degree >= 8 fields legitimately exceed
  // 8192 bits; 65536 keeps the generated 80-bit-coefficient corpus exact.
  std::uint32_t max_coeff_bits = 65536;
  std::uint32_t max_refine_steps = 100000;
  std::uint64_t max_work = 1000000;
  std::uint64_t max_temp_bytes = 64ull * 1024 * 1024;
  // Proof controls (A15: disabling all three makes unproven moduli refuse).
  int max_modular_primes = 16;
  bool use_modular_factorization = true;
  bool use_eisenstein = true;
  bool use_translation = true;
  std::uint32_t max_factor_subsets = 4096;
};

// ---------------------------------------------------------------- Phase A ---
// A field Q[t]/m, built ONLY after certified irreducibility of m. The
// stored modulus is always monic (rational) with degree >= 1.
/**
 * @details Corpo Q[t]/m, construído APENAS após prova de
 *        irredutibilidade de m (Eisenstein, translações ou fatoração
 *        modular completa com levantamento de Hensel). O módulo guardado é
 *        sempre mônico sobre Q, grau >= 1. É um tipo de VALOR imutável:
 *        "mesmo corpo" significa mesmo módulo mônico normalizado.
 */
class Field {
 public:
  Field() = default;
  const QPoly& modulus() const { return modulus_; }
  std::uint32_t degree() const {
    return modulus_.empty() ? 0 : static_cast<std::uint32_t>(modulus_.size() - 1);
  }
  const Limits& limits() const { return limits_; }
  bool valid() const { return !modulus_.empty() && degree() >= 1; }

  // Construction state; set only by make_field (factories maintain invariants).
  QPoly modulus_;
  Limits limits_;
  friend Result<Field> make_field(const QPoly& modulus, const Limits& limits);
};

// An element of a field: dense rational coefficients, degree < field degree,
// trailing zeros trimmed (empty == 0).
/**
 * @details Elemento de um corpo: coeficientes racionais densos de grau
 *        menor que o grau do campo (zeros finais removidos; vazio == zero).
 *        Carrega o `Field` de origem; operações binárias entre módulos
 *        diferentes falham com `DomainMismatch`.
 */
class Element {
 public:
  Element() = default;
  const Field& field() const { return field_; }
  const QPoly& coefficients() const { return coeffs_; }
  bool is_zero() const { return coeffs_.empty(); }

  // Construction state; set only by factories (invariants maintained there).
  Field field_;
  QPoly coeffs_;
};

/**
 * @details Constrói Q[t]/m após normalizar para mônico e PROVAR a
 *        irredutibilidade. Módulos redutíveis são recusados com
 *        `ReducibleModulus`; irreducibilidade não demonstrada devolve
 *        `UnknownIrreducibility`/`BudgetExceeded` (nunca é aceito por
 *        hipótese). Polinômios zero/constantes devolvem `InvalidPolynomial`.
 *        @param modulus Polinômio univariado sobre Q (coeficientes exatos).
 *        @param limits Orçamentos e controles de prova.
 *        @return O corpo, ou o erro correspondente.
 */
Result<Field> make_field(const QPoly& modulus, const Limits& limits = {});
/**
 * @details Módulo mônico normalizado do corpo.
 *        @return O módulo, ou `InvalidPolynomial` se `f` for inválida.
 */
Result<QPoly> modulus_of(const Field& f);
/**
 * @details Grau do corpo (grau do módulo).
 *        @return O grau, ou `InvalidPolynomial` se `f` for inválida.
 */
Result<std::uint32_t> degree_of(const Field& f);
/**
 * @details Elemento zero do corpo.
 *        @param f Corpo válido.
 */
Result<Element> zero(const Field& f);
/**
 * @details Elemento um do corpo.
 *        @param f Corpo válido.
 */
Result<Element> one(const Field& f);
/**
 * @details Gerador formal `alpha = t mod m` do corpo.
 *        @param f Corpo válido de grau >= 1.
 */
Result<Element> generator(const Field& f);
/**
 * @details Coerção de um racional exato para o corpo (escalar).
 *        @param f Corpo válido.
 *        @param r Racional exato (nunca float).
 */
Result<Element> from_rational(const Field& f, const Rational& r);
/**
 * @details Constrói um elemento a partir de coeficientes em ordem
 *        crescente, reduzindo por m quando o grau é >= grau(m) e removendo
 *        zeros finais. Entradas de grau arbitrário são aceitas.
 *        @param f Corpo válido.
 *        @param coeffs Coeficientes racionais (ordem crescente).
 *        @param limits Orçamentos (verificação de bits).
 */
Result<Element> from_coefficients(const Field& f, const QPoly& coeffs,
                                  const Limits& limits = {});
/**
 * @details Soma coeficiente a coeficiente no mesmo corpo.
 *        @return A soma, ou `DomainMismatch` se os módulos diferirem.
 */
Result<Element> add(const Element& a, const Element& b);
/**
 * @details Diferença coeficiente a coeficiente no mesmo corpo.
 *        @return A diferença, ou `DomainMismatch` se os módulos diferirem.
 */
Result<Element> sub(const Element& a, const Element& b);
/**
 * @details Oposto do elemento (negativos coeficientes a coeficientes).
 */
Result<Element> neg(const Element& a);
/**
 * @details Produto por convolução seguida de resto por m (redução
 *        inteira em `mul_mod`). O custo é O(n^2) no corpo base.
 *        @return O produto, ou `DomainMismatch`/`BudgetExceeded`.
 */
Result<Element> mul(const Element& a, const Element& b);
/**
 * @details Inverso multiplicativo por Euclides estendido fraction-free
 *        (`bezout_s`). `inv(0)` devolve `DivisionByZero`.
 *        @return O inverso, ou `NonInvertible` se o gcd tiver grau > 0.
 */
Result<Element> inv(const Element& a);
/**
 * @details Divisão exata `a / b` via inverso de `b`.
 *        @return O quociente, ou `DivisionByZero` se `b` for zero.
 */
Result<Element> div(const Element& a, const Element& b);
/**
 * @details Potência inteira por quadrados sucessivos; expoentes
 *        negativos usam o inverso. A magnitude de `INT64_MIN` é tratada com
 *        aritmética sem sinal (sem overflow de sinal).
 *        @param exponent Expoente (pode ser negativo).
 *        @return `a^exponent`, ou `DivisionByZero` para `0^negativo`.
 */
Result<Element> pow(const Element& a, std::int64_t exponent);
/**
 * @details Verdadeiro se o vetor canônico de coeficientes for vazio.
 */
Result<bool> is_zero(const Element& a);
/**
 * @details Igualdade local: mesma origem e coeficientes idênticos.
 *        @return `false` (não erro) quando os módulos diferem.
 */
Result<bool> equal_same_field(const Element& a, const Element& b);
/**
 * @details Norma relativa ao corpo base: determinante da matriz de
 *        multiplicação por `a` (Bareiss fraction-free sobre inteiros).
 *        @note Não é a norma do corpo mínimo do elemento.
 */
Result<Rational> norm(const Element& a);
/**
 * @details Traço relativo ao corpo base: soma da diagonal da matriz
 *        de multiplicação por `a`.
 */
Result<Rational> trace(const Element& a);
/**
 * @details Polinômio mínimo mônico de `a` sobre Q, pela primeira
 *        dependência linear exata entre `1, a, a^2, ..., a^n`.
 *        @note Não confundir com o polinômio característico (que pode ser
 *        uma potência do mínimo).
 */
Result<QPoly> minpoly(const Element& a);
/**
 * @details Avalia o polinômio `p` no elemento `a` por Horner no
 *        próprio corpo (sem isolamento de raiz).
 */
Result<Element> eval(const QPoly& p, const Element& a);
/**
 * @details Devolve o valor racional de `a` quando o vetor tem no
 *        máximo um coeficiente; `nullopt` para elementos genuinamente
 *        algébricos.
 */
Result<std::optional<Rational>> as_rational(const Element& a);

// ------------------------------------------------------------- Phase B ----
// An embedded real algebraic number: an irreducible monic minpoly plus an
// open isolating interval (endpoints are non-roots) or a singleton for a
// rational root, plus coefficients expressing the value as a polynomial in
// the isolated root. Canonical form produced by this API has coefficients
// [0,1] (the value IS the isolated root); arithmetic results are
// re-canonicalized to that form.
/**
 * @details Número algébrico real embutido: polinômio mínimo mônico
 *        irredutível + intervalo isolante aberto (ou singleton para raiz
 *        racional) + coeficientes expressando o valor como polinômio na
 *        raiz isolada. A forma canônica desta API tem coeficientes
 *        `[0, 1]` (o valor É a raiz isolada); resultados de operações são
 *        recanonicalizados. Números complexos exigem Fase C.
 */
// Certified complex box: rational intervals for Re and Im, both open in
// the isolation sense (no root lies on a boundary of a certified box).
/**
 * @details Caixa complexa certificada: intervalos racionais para Re e
 *        Im. Nas caixas certificadas, nenhuma raiz está sobre a fronteira.
 */
struct ComplexBox {
  RationalInterval re;
  RationalInterval im;
};

class Number {
 public:
  Number() = default;
  const QPoly& minpoly() const { return minpoly_; }
  // Real case: the isolating interval. Complex case (has_complex_box()):
  // the Re projection only; use complex_box() for the certified box.
  const RationalInterval& interval() const { return interval_; }
  bool point_exact() const { return point_exact_; }
  const QPoly& coefficients() const { return coeffs_; }
  bool valid() const { return !minpoly_.empty() && !coeffs_.empty(); }
  // Phase C: certified complex box, when produced by root_in_box /
  // roots_complex. Multiplicity is in the ORIGINAL polynomial (1 for
  // Phase B numbers).
  bool has_complex_box() const { return has_box_; }
  const RationalInterval& re_interval() const { return re_interval_; }
  const RationalInterval& im_interval() const { return im_interval_; }
  ComplexBox complex_box() const { return ComplexBox{re_interval_, im_interval_}; }
  std::uint32_t multiplicity() const { return multiplicity_; }

  // Construction state; set only by factories (invariants maintained there).
  QPoly minpoly_;
  RationalInterval interval_;
  bool point_exact_ = false;
  QPoly coeffs_;
  RationalInterval re_interval_;
  RationalInterval im_interval_;
  bool has_box_ = false;
  std::uint32_t multiplicity_ = 1;
};

// rootof(p, k): k-th DISTINCT real root of p, ascending (k zero-based).
// Distinct roots only; multiplicities are reported by roots_real().
/**
 * @details `k`-ésima raiz REAL distinta de `p` (k zero-based, ordem
 *        crescente), isolada por Sturm sobre a parte square-free.
 *        @param distinct_index Índice zero-based entre as raízes distintas.
 *        @return O número embutido, ou `InvalidIndex` fora da faixa,
 *                `InvalidPolynomial` para zero/constante.
 */
Result<Number> rootof(const QPoly& p, std::uint32_t distinct_index,
                     const Limits& limits = {});
// root_in_interval(p, lo, hi): the unique root in the open interval (lo, hi),
// or the singleton rational root when lo == hi. InvalidCertificate when the
// interval contains 0 or >= 2 distinct roots, or an endpoint is a root.
/**
 * @details Raiz única no intervalo aberto `(lo, hi)` (ou o singleton
 *        racional quando `lo == hi`). Exige exatamente uma raiz distinta e
 *        endpoints não-raízes, certificado por contagem de Sturm.
 *        @return O número embutido, ou `InvalidCertificate` se o intervalo
 *                contiver 0 ou >= 2 raízes, ou um endpoint for raiz.
 */
Result<Number> root_in_interval(const QPoly& p, const Rational& lo,
                                const Rational& hi, const Limits& limits = {});
/**
 * @details Constrói o `Number` racional `r` (mínimo `t - r`, intervalo
 *        singleton exato).
 */
Number from_rational_number(const Rational& r);
// minpoly of a Number: its stored irreducible minpoly (canonicalized).
/**
 * @details Polinômio mínimo mônico armazenado do número.
 */
Result<QPoly> minpoly(const Number& a);
/**
 * @details Avalia `p` no número `a` exato; `p(a) == 0` devolve o
 *        racional zero. Não usa resíduos aproximados.
 */
Result<Number> eval_at(const Number& a, const QPoly& p);
/**
 * @details Verdadeiro se `p(a) == 0` exatamente (resto por m).
 */
Result<bool> is_zero_at(const Number& a, const QPoly& p);

enum class Truth : std::uint8_t { False, True, Unknown };
enum class Ordering : std::uint8_t { Less, Equal, Greater, Unordered, Unknown };

/**
 * @details Igualdade ternária exata entre números embutidos:
 *        `True`/`False`/`Unknown` (nunca aproxima `Unknown` para `False`).
 */
Result<Truth> equal(const Number& a, const Number& b);
/**
 * @details Verdadeiro por construção na Fase B: todo `Number` aqui é
 *        uma raiz real isolada.
 */
Result<bool> is_real(const Number& a);
/**
 * @details Ordenação real exata por refinamento de intervalos até
 *        disjunção (ou prova de igualdade via mesmo isolamento).
 *        @return `Less`/`Equal`/`Greater`/`Unknown` (orçamento).
 */
Result<Ordering> compare_real(const Number& a, const Number& b, const Limits& limits = {});
// Exact sign of a real Number: -1, 0 or +1 (by interval refinement).
/**
 * @details Sinal exato de um número real: `-1`, `0` ou `+1`, por
 *        refinamento do intervalo isolante até separar de zero.
 */
Result<int> sign(const Number& a);
// Refine the isolating interval until its width is <= 2^-bits.
/**
 * @details Refina o intervalo isolante até largura `<= 2^-bits`.
 *        @return O intervalo refinado, ou `BudgetExceeded`.
 */
Result<RationalInterval> isolate_real(const Number& a, std::uint32_t bits,
                                     const Limits& limits = {});

// A real root with its multiplicity in the original (possibly non-squarefree)
// polynomial.
/**
 * @details Raiz real distinta com sua multiplicidade no polinômio
 *        original (que pode não ser square-free).
 */
struct RealRoot {
  Number number;
  std::uint32_t multiplicity = 1;
};
// All distinct real roots of p, ascending, with multiplicities. Completeness
// is certified by Sturm over the squarefree part (see implementation).
/**
 * @details Todas as raízes reais distintas de `p`, em ordem crescente,
 *        com multiplicidades. A completude é certificada por Sturm sobre
 *        a parte square-free (ausência de raízes é prova, não ausência de
 *        evidência).
 */
Result<std::vector<RealRoot>> roots_real(const QPoly& p, const Limits& limits = {});

// Versioned text serialization (format version "ALG1"):
//   ALG1;minpoly=c0,c1,...,cn;interval=lo,hi;point=0|1
// where each rational is written as `p` or `p/q` (q > 0). Deserialization
// re-validates irreducibility and the isolating certificate (Sturm count 1,
// non-root endpoints, singleton evaluates to zero).
/**
 * @details Serializa em texto versionado ("ALG1"): mínimo, intervalo e
 *        flag de ponto exato. A desserialização revalida irredutibilidade
 *        e o certificado de isolamento (Sturm == 1).
 */
std::string serialize_number(const Number& a);
/**
 * @details Reconstrói um `Number` de `serialize_number`, validando
 *        formato, irredutibilidade e certificado de isolamento.
 *        @return O número, ou `InvalidPolynomial`/`InvalidCertificate`.
 */
Result<Number> deserialize_number(const std::string& text, const Limits& limits = {});

// Number arithmetic: supported when both operands share the same minpoly and
// isolate the SAME root (same embedding), or when one operand is rational
// (coerced into the other's field). Different minpolys / different embeddings
// require a compositum (Phase C) and return Unsupported.
/**
 * @details Soma de números embutidos no mesmo corpo (mesmo mínimo e
 *        mesmo isolamento) ou com um operando racional coerível.
 *        @return A soma, ou `Unsupported` para compositum (Fase C).
 */
Result<Number> add(const Number& a, const Number& b);
/**
 * @details Diferença de números embutidos (mesma regra de `add`).
 */
Result<Number> sub(const Number& a, const Number& b);
/**
 * @details Oposto de um número embutido.
 */
Result<Number> neg(const Number& a);
/**
 * @details Produto de números embutidos (mesma regra de `add`).
 */
Result<Number> mul(const Number& a, const Number& b);
/**
 * @details Inverso de um número embutido não nulo.
 */
Result<Number> inv(const Number& a);
/**
 * @details Quociente de números embutidos (mesma regra de `add`).
 */
Result<Number> div(const Number& a, const Number& b);
/**
 * @details Potência inteira de um número embutido (bases racionais
 *        tratadas exatamente como racionais).
 */
Result<Number> pow(const Number& a, std::int64_t exponent);

// ------------------------------------------------------------ Phase D ----
// Polynomials over a field K: dense polynomials whose coefficients are
// `Element`s of ONE field (all coefficients of an operand must share the
// same monic modulus; the zero polynomial is the empty vector). All
// arithmetic reuses the Phase A Element operations — no second field
// implementation. `gcd`/`xgcd` return the MONIC gcd; `xgcd` carries a
// Bezout certificate s*a + t*b == gcd. `factor` performs square-free
// decomposition plus recovery of linear factors (roots in K); it reports
// `FactorStatus::Complete` ONLY when every square-free component split
// entirely into linear factors and the reconstruction was verified
// exactly — otherwise `Partial`, with unproved residuals returned as
// factors with `proven_irreducible == false`. A partial result is never
// labelled Complete (Trager's full algorithm is out of scope).
/**
 * @details Polinômio denso sobre um corpo `K`: coeficientes são
 *        `Element`s de um único corpo (módulo mônico idêntico); zeros
 *        finais são removidos e o polinômio zero é o vetor vazio.
 */
using KPoly = std::vector<Element>;
/**
 * @details Divisão euclidiana em `K[x]`: `a == quotient*b + remainder`
 *        com `degree(remainder) < degree(b)` ou resto zero.
 */
struct DivRem {
  KPoly quotient;
  KPoly remainder;
};
/**
 * @details MDC estendido em `K[x]`: `gcd` mônico e certificado de
 *        Bézout `s*a + t*b == gcd` (verificação exata, sem tolerância).
 */
struct Xgcd {
  KPoly gcd;
  KPoly s;
  KPoly t;
};
/**
 * @details Status honesto de uma fatoração em `K[x]`: `Complete` só
 *        quando cada componente square-free se decompôs inteiramente em
 *        fatores lineares e a reconstrução foi verificada; `Partial`
 *        quando resta um resíduo de grau >= 2 sem prova de irredutibilidade.
 */
enum class FactorStatus : std::uint8_t { Complete, Partial };
/**
 * @details Fator mônico de `K[x]` com multiplicidade. `proven_irreducible`
 *        é `true` apenas para fatores de grau 1 (irredutíveis por
 *        definição sobre um corpo); resíduos de grau >= 2 devolvidos
 *        em fatorações `Partial` têm `proven_irreducible == false`.
 */
struct Factor {
  KPoly poly;  // monic
  std::uint32_t multiplicity = 1;
  bool proven_irreducible = false;
};
/**
 * @details Fatoração em `K[x]`: `unit * prod(poly^multiplicity)` reconstrói
 *        a entrada exatamente (verificado antes de devolver). `unit` é o
 *        coeficiente líder da entrada.
 */
struct Factorization {
  Element unit;
  std::vector<Factor> factors;
  FactorStatus status = FactorStatus::Partial;
};
/**
 * @details Divisão euclidiana `a = quotient*b + remainder` sobre `K[x]`
 *        (coeficientes `Element` do mesmo corpo). `DivisionByZero` se `b`
 *        for zero; `DomainMismatch` se os coeficientes misturarem corpos.
 */
Result<DivRem> divrem(const KPoly& a, const KPoly& b, const Limits& limits = {});
/**
 * @details MDC mônico de `a` e `b` sobre `K[x]` por Euclides. `gcd(0,0)`
 *        é `InvalidPolynomial`; `gcd(0,b)` é o monico de `b`.
 */
Result<KPoly> gcd(const KPoly& a, const KPoly& b, const Limits& limits = {});
/**
 * @details MDC estendido: devolve o `gcd` mônico com certificado de
 *        Bézout `s*a + t*b == gcd` (testável por multiplicação exata).
 */
Result<Xgcd> xgcd(const KPoly& a, const KPoly& b, const Limits& limits = {});
/**
 * @details Fatoração parcial sobre `K[x]`: decomposição square-free
 *        (Yun) seguida da recuperação de fatores lineares (raízes em `K`)
 *        em cada componente. `Complete` só se tudo se decompôs em
 *        lineares e a reconstrução verificou; senão `Partial` com
 *        resíduos honestos. Polinômio zero é `InvalidPolynomial`.
 */
Result<Factorization> factor(const KPoly& a, const Limits& limits = {});
/**
 * @details Polinômio ciclotômico mônico `Phi_n(t)` sobre `Z` (devolvido
 *        como `QPoly` de coeficientes inteiros), construído por
 *        `t^n - 1 = prod_{d|n} Phi_d(t)` com divisão inteira exata.
 *        `n == 0` é `InvalidPolynomial`; grau `phi(n)` acima de
 *        `limits.max_degree` é `BudgetExceeded`.
 */
Result<QPoly> cyclotomic(std::uint32_t n);
Result<QPoly> cyclotomic(std::uint32_t n, const Limits& limits);
/**
 * @details Stub de Fase D: raízes da unidade ainda não implementadas.
 *        Precisam de isolamento complexo certificado (Fase C,
 *        `root_in_box`/`roots_complex`), ainda não implementado; sempre
 *        devolve `Unsupported` — nada é simulado.
 */
Result<Number> root_of_unity(std::uint32_t n, std::int64_t k);

// ------------------------------------------------- Phases C/E: stubs ----
// Explicitly NOT implemented in this delivery. Each returns Unsupported;
// none simulates support.
/**
 * @details Stub de Fase C: sempre vazio nesta entrega (nada é
 *        simulado).
 */
struct Compositum {
  Field target;  // always empty in this delivery
};
/**
 * @details Raiz única na caixa aberta `(re) x (im)`, certificada pelo
 *        princípio do argumento com aritmética intervalar racional
 *        exata (ver `src/algebra/algebraic_complex.cpp`).
 *        `InvalidCertificate` quando há 0 ou >= 2 raízes distintas, ou
 *        uma raiz sobre a fronteira. O `Number` retornado carrega a
 *        caixa certificada (`complex_box()`) e a multiplicidade na
 *        entrada original.
 */
Result<Number> root_in_box(const QPoly& p, const RationalInterval& re,
                          const RationalInterval& im,
                          const Limits& limits = {});
/**
 * @details Todas as raízes distintas de `p` (reais e complexas), em
 *        ordem certificada por Re e depois Im (comparações apenas por
 *        disjunção de intervalos racionais — nunca por float), com
 *        multiplicidades na entrada original. Completude certificada:
 *        o número de raízes distintas iguala o grau da parte
 *        square-free, obtido por subdivisão recursiva de caixas com
 *        contagem pelo princípio do argumento.
 */
Result<std::vector<Number>> roots_complex(const QPoly& p, const Limits& limits = {});
/**
 * @details Stub de Fase C: composição de corpos ainda não implementada.
 *        Sempre devolve `Unsupported`.
 */
Result<Compositum> compose_fields(const Field& a, const Field& b);
/**
 * @details Stub de Fase E: corpos finitos ainda não implementados.
 *        Sempre devolve `Unsupported`.
 */
Result<Field> make_prime_field(std::uint64_t p);
// Expression-level solve/at/numv integration is NOT performed by this
// delivery (see report); this predicate reports that honestly.
inline bool expression_integration_supported() { return false; }

}  // namespace symmath::algebraic

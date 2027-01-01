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

#include "symmath/core/expression.hpp"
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
// ------------------------------------------------- Trager (Priority 4) ----
// Complete factorisation over K = Q(theta) by norms (Trager-style), built
// on top of the Phase D kernel above but with its own norm computation:
// `trager_norm` computes N(f)(x) = Res_theta(m(theta), f(x, theta)) over
// Q[x] by a Bareiss determinant of the Sylvester matrix, independently of
// the linear-factor path of `factor`. `factor_trager` factorises the
// square-free decomposition of its input by (i) gcd extraction against the
// irreducible factors over Q of the norm, (ii) a shift x -> x + theta when
// the unshifted norm does not split (this makes Q-coefficient inputs,
// whose norm is a power of the input, split), and (iii) an exact root
// search in K for degree 2 and 3 components, which proves irreducibility
// by absence of a root. `Complete` is returned only when every factor is
// proven irreducible and `unit * prod(factor^multiplicity)` is verified
// exactly; otherwise the result is `Partial` with unproven residuals
// (never claimed irreducible). Composita are not used: every step stays
// inside the single field K.
/**
 * @details Norma de `f` em `K[x]` sobre o corpo base Q: o polinômio
 *        `N(f)(x) = Res_theta(m(theta), f(x, theta))` em `Q[x]`
 *        (coeficientes em ordem crescente), calculado pelo determinante
 *        de Bareiss da matriz de Sylvester sobre `Q[x]`. O sinal segue
 *        a ordem de linhas (m primeiro, depois f) dessa matriz; para
 *        `f` com coeficientes racionais, `N(f) = f^degree(K)`. Polinômio
 *        zero é `InvalidPolynomial`.
 */
Result<QPoly> trager_norm(const KPoly& a, const Limits& limits = {});
/**
 * @details Fatoração completa estilo Trager em `K[x]`: decomposição
 *        square-free seguida de extração por MDC com os fatores
 *        irredutíveis sobre Q da norma (com deslocamento `x -> x + theta`
 *        quando a norma não deslocada não separa) e busca exata de raízes
 *        em K para componentes de grau 2 e 3. `Complete` somente se todo
 *        fator for provado irredutível e a reconstrução exata verificar;
 *        senão `Partial` com resíduos não provados (honesto). Polinômio
 *        zero é `InvalidPolynomial`.
 */
Result<Factorization> factor_trager(const KPoly& a, const Limits& limits = {});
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

// ---------------------------------------------------------- Compositum ----
// Compositum of two fields F1 = Q[t]/(m1) and F2 = Q[t]/(m2), computed in
// the tensor algebra A = Q[x,y]/(m1(x), m2(y)) with exact rational
// arithmetic only. For c = 0, 1, 2, ... the element theta = alpha + c*beta
// is tested: its annihilator is found by the first linear dependence of
// 1, theta, theta^2, ... in A, alpha and beta must each be verified to be
// polynomials in theta (linear systems in A), and the resulting field
// must have its irreducibility PROVED (directly, or through an
// irreducible factor of the annihilator when the tensor algebra is not
// itself a field). The compositum degree is never assumed to be d1*d2:
// shared subfields give a smaller degree. See
// `src/algebra/algebraic_compositum.cpp`.
/**
 * @details Compositum de dois corpos: o corpo-alvo `target` (gerado por
 *        um elemento primitivo `theta`), os corpos de origem `source1` e
 *        `source2`, e os polinômios de embutimento `emb1`/`emb2` em
 *        ordem crescente de `theta`: `emb1(theta)` é a imagem de
 *        `alpha` (o gerador de `source1`) e `emb2(theta)` é a imagem de
 *        `beta` (o gerador de `source2`) em `target`. `emb1` e `emb2`
 *        têm grau menor que o grau de `target`.
 */
struct Compositum {
  Field target;   // Q[theta], with theta's (proved irreducible) minpoly
  Field source1;  // first operand field (alpha)
  Field source2;  // second operand field (beta)
  QPoly emb1;     // alpha as a polynomial in theta (ascending)
  QPoly emb2;     // beta as a polynomial in theta (ascending)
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
 * @details Compositum de `a` e `b` por elemento primitivo `theta =
 *        alpha + c*beta` no tensor `Q[x,y]/(m1(x), m2(y))`. O grau do
 *        resultado é o grau do elemento primitivo aceito (nunca é
 *        assumido igual a `degree(a) * degree(b)`). Corpos inválidos
 *        devolvem `InvalidPolynomial`; esgotamento da busca em `c`
 *        (até `d1*d2 + 2`) ou de `limits` devolve `BudgetExceeded`.
 *        @param a Primeiro corpo (gerador `alpha`).
 *        @param b Segundo corpo (gerador `beta`).
 *        @param limits Orçamentos de grau/bits/trabalho.
 *        @return O compositum com `emb1`/`emb2`, ou o erro correspondente.
 */
Result<Compositum> compose_fields(const Field& a, const Field& b,
                                   const Limits& limits = {});
/**
 * @details Mínimo (módulo mônico) do elemento primitivo do compositum.
 *        @return O módulo de `comp.target`, ou `InvalidPolynomial` se
 *                `comp` for inválida.
 */
Result<QPoly> compositum_minpoly(const Compositum& comp);
/**
 * @details O elemento primitivo `theta` em si: o gerador formal de
 *        `comp.target`.
 */
Result<Element> primitive_element(const Compositum& comp);
/**
 * @details Embute um elemento de `comp.source1` em `comp.target`,
 *        substituindo seu vetor de coeficientes no polinômio de
 *        embutimento `emb1` (composição de polinômios e redução por
 *        o módulo do alvo). O módulo do elemento deve coincidir com o
 *        de `source1`; caso contrário devolve `DomainMismatch`.
 */
Result<Element> embed_first(const Compositum& comp, const Element& x);
/**
 * @details Embute um elemento de `comp.source2` em `comp.target`, via
 *        `emb2` (análogo a `embed_first`).
 */
Result<Element> embed_second(const Compositum& comp, const Element& x);
/**
 * @details Embute um elemento em `comp.target`, escolhendo `emb1` ou
 *        `emb2` pelo módulo do elemento. Se os dois corpos de origem
 *        tiverem o mesmo módulo (embutimentos ambíguos), devolve
 *        `DomainMismatch` — use `embed_first`/`embed_second`.
 */
Result<Element> embed(const Compositum& comp, const Element& x);
// ------------------------------------------------- Embedded compositum ----
// Embedding-aware compositum (src/algebra/algebraic_compositum.cpp).
// `compose_fields` above is the ABSTRACT version: a `Field` carries only
// a monic modulus, so it cannot tell +sqrt(2) from -sqrt(2) (or i from
// -i, or one root of t^3-2 from another) and may return an embedding
// pair with equal instead of opposite signs. This layer carries the
// missing data: an `EmbeddedField` pairs a `Field` with a `Number`
// isolating ONE root of its modulus. The `Number` itself is the root
// selector: its isolating interval (real) or certified complex box is
// the certified selector, and refining that interval/box never changes
// which root it isolates. `compose_embedded` uses the same tensor
// algebra, first linear dependence, factor selection and modulus
// verification as `compose_fields`, plus certified interval/box
// compatibility of the reduced image polynomials with the two input
// selectors; candidates that cannot be uniquely certified are
// rejected (next c / next factor), never guessed. Shortcuts: same
// field + same embedding (identity) and rational fields. No floating
// point is used in any decision.
/**
 * @details Corpo embutido: um `Field` (módulo mônico) acompanhado de
 *        um `Number` `root` que isola UMA raiz do módulo. O próprio
 *        `Number` é o seletor de raiz (`RootSelector`): seu intervalo
 *        isolante real ou sua caixa complexa certificada é o seletor
 *        certificado; refinar esse intervalo/caixa nunca muda a
 *        identidade da raiz isolada. `root.minpoly()` deve coincidir
 *        com `field.modulus()` (forma canônica devolvida por
 *        `rootof`/`root_in_box`/`roots_complex`/`roots_real`).
 */
struct EmbeddedField {
  Field field;
  Number root;
};
/**
 * @details Resultado de um compositum embutido: `target` é o corpo-alvo
 *        embutido (seu `root` isola `theta` no alvo), `image_first` e
 *        `image_second` são os elementos de `target.field` que são as
 *        imagens dos geradores das fontes sob os embutimentos
 *        selecionados (polinômios em `theta` reduzidos módulo o
 *        módulo do alvo). Diferente de `Compositum`, aqui as imagens
 *        distinguem raízes conjugadas: compor `+sqrt(2)` com
 *        `-sqrt(2)` dá `image_first + image_second == 0`.
 */
struct EmbeddedCompositum {
  EmbeddedField target;
  Element image_first;
  Element image_second;
};
/**
 * @details Lado de origem para `embed(const Number&, ...)`: primeira
 *        ou segunda fonte do `EmbeddedCompositum`.
 */
enum class InputSide : std::uint8_t { First, Second };
/**
 * @details Compositum embutido de `a` e `b`: corpo-alvo gerado por
 *        `theta = alpha + c*beta` no tensor `Q[x,y]/(m1,m2)`, para
 *        `c` em ordem determinística `1, -1, 2, -2, ...`, com
 *        verificações de `m1(image_first) == 0`,
 *        `m2(image_second) == 0`, `theta == image_first + c*image_second`
 *        e compatibilidade certificada por intervalo/caixa das
 *        imagens reduzidas com os seletores `a.root`/`b.root`
 *        (refinando o isolamento em vez de decidir na fronteira).
 *        Grau nunca é assumido `d1*d2`. Sem candidato unicamente
 *        certificado devolve `BudgetExceeded`/`UnknownIrreducibility`.
 *        Atalhos: mesmo campo + mesma raiz (identidade) e campos
 *        racionais. Mínimo igual NÃO implica mesma raiz.
 *        @param a Primeira fonte embutida (corpo + raiz isolada).
 *        @param b Segunda fonte embutida.
 *        @param limits Orçamentos de grau/bits/trabalho.
 */
Result<EmbeddedCompositum> compose_embedded(const EmbeddedField& a,
                                            const EmbeddedField& b,
                                            const Limits& limits = {});
/**
 * @details Embute um `Number` da primeira ou segunda fonte de
 *        `comp` no campo-alvo: compõe os coeficientes do número no
 *        polinômio de imagem correspondente (`image_first`/
 *        `image_second`), reduz módulo o módulo do alvo e
 *        recanonicaliza para um `Number` isolando a mesma raiz
 *        usando o intervalo/caixa do `Number` de origem como
 *        seletor (por `root_in_interval`/`root_in_box` sobre o
 *        mínimo do elemento embutido). Se o mínimo do número não
 *        for o módulo da fonte, ele é primeiro expresso como
 *        polinômio no gerador da fonte via compositum intermediário
 *        embutido; se o número não pertencer ao campo da fonte,
 *        devolve `DomainMismatch`. Diferente de
 *        `embed(const Compositum&, const Element&)` (versão abstrata,
 *        por módulo), esta versão distingue embutimentos conjugados.
 *        @param a Número da fonte indicada por `side`.
 *        @param comp Compositum embutido de destino.
 *        @param side `InputSide::First` ou `InputSide::Second`.
 */
Result<Number> embed(const Number& a, const EmbeddedCompositum& comp, InputSide side);
/**
 * @details Stub de Fase E: corpos finitos ainda não implementados.
 *        Sempre devolve `Unsupported`.
 */
Result<Field> make_prime_field(std::uint64_t p);
// Expression-level solve/at/numv integration is NOT performed by this
// delivery (see report); this predicate reports that honestly.
inline bool expression_integration_supported() { return false; }

// ------------------------------------------------- Priority 2: expression ---
// Expression <-> algebraic number conversion (src/algebra/
// algebraic_expression.cpp). Self-contained: it builds its own tensor
// ring over prime L-th roots (plus I) and certifies the embedding by
// root isolation; it does not depend on `compose_fields`.
//
// Accepted by `to_algebraic`: variable-free expressions built from
// rational constants, `sqrt(n)` for rational `n`, `n^(1/k)` (and, by
// the same leaf rule, rational powers `b^(p/q)` of rational constants)
// for integer/rational `b`, the imaginary unit `I`, and sums, products,
// inverses (negative integer powers / division) of those. A
// `RootOf(poly, k)` whose polynomial is a rational-coefficient
// univariate polynomial in one dummy symbol is converted with the
// existing real-root isolation (`rootof`); rational functions of a
// single such `RootOf` atom (Add/Mul/integer Pow) are reduced modulo
// its minpoly and evaluated, so non-radical minima need no radical
// form. Real radical towers `sqrt(a + b*sqrt(...))` (affine steps
// only) and `sqrt((F^m)^(1/2))` for even `m` are handled as fallbacks
// when the tensor ring refuses. Negative bases with odd denominators
// use the engine real-root convention (DEC-02), not the principal
// complex root. Everything else is refused with a typed error:
// symbols, floating-point nodes, transcendental functions, rational
// powers of non-constant algebraic bases outside those fallbacks,
// negative radicands with even denominator other than 2, and bases
// whose prime factorisation is not certified by the bounded sieve +
// Miller-Rabin check. No floating point is used in any decision.
/**
 * @details Converte uma expressao livre de variaveis para um `Number`
 *        exato (mínimo irredutível + isolamento certificado). Aceita
 *        constantes racionais, `sqrt(n)` com `n` racional,
 *        `n^(1/k)` e potências racionais de constantes racionais, a
 *        unidade imaginária `I`, somas, produtos e inversos, e
 *        `RootOf` de polinômio racional univariado. Elementos fora
 *        desse escopo devolvem erro tipado (`Unsupported`),
 *        `DivisionByZero` ou `BudgetExceeded` — nunca um palpite.
 *        @param expr Expressao a converter.
 *        @param limits Orçamentos de grau/trabalho.
 */
Result<Number> to_algebraic(const Expression& expr, const Limits& limits = {});
/**
 * @details Converte um `Number` de volta para uma `Expression`:
 *        racional exato para racionais; forma radical simples
 *        (`r + sqrt(s)` / `pow(b, 1/k)`) para mínimos quadráticos e
 *        binomiais; `RootOf` (ordem das raízes reais distintas, como
 *        em `rootof`) para outros mínimos reais; `r + I*sqrt(s)` para
 *        mínimos quadráticos complexos. Mínimos complexos de grau
 *        >= 3 devolvem `Unsupported`: o índice de `RootOf` deste
 *        motor é a ordenação real e não há índice complexo
 *        certificado para reutilizá-lo sem risco.
 *        @param a Numero embutido a converter.
 *        @param limits Orçamentos (ex.: busca do índice de `RootOf`).
 */
Result<Expression> from_algebraic(const Number& a, const Limits& limits = {});
/**
 * @details Redução algébrica exata: `from_algebraic(to_algebraic(expr))`.
 *        Não aplica `simplify()` — a forma devolvida já é a forma
 *        canônica da conversão (radical simples ou `RootOf`).
 *        Erros de `to_algebraic`/`from_algebraic` são propagados.
 *        @param expr Expressao a reduzir.
 *        @param limits Orçamentos.
 */
Result<Expression> algebraic_reduce(const Expression& expr, const Limits& limits = {});
/**
 * @details Decisão ternária de algebraicidade: `True` somente quando
 *        `to_algebraic` constrói o número, ou para `sin`/`cos`/`tan`
 *        de múltiplo racional de `pi` (e `exp(r*I*pi)`); `False`
 *        somente para constantes transcendentes prováveis (`pi`, `e`)
 *        e para `sin`/`cos`/`tan`/`exp`/`log` de argumento algébrico
 *        não-nulo (Lindemann–Weierstrass) ou potências `alpha^beta`
 *        com `alpha` algébrico fora de {0, 1, -1} e `beta` algébrico
 *        irracional (Gelfond–Schneider); `Unknown` em todos os
 *        demais casos — nunca adivinha.
 *        @param expr Expressao examinada.
 *        @param limits Orçamentos.
 */
Result<Truth> is_algebraic(const Expression& expr, const Limits& limits = {});
/**
 * @details Igualdade exata de duas expressões algébricas via seus
 *        `Number`s (`equal`). `Unknown` quando `to_algebraic` falha
 *        em qualquer lado; `True`/`False` somente com ambos
 *        convertidos (e igualdade decidida).
 *        @param a Primeira expressao.
 *        @param b Segunda expressao.
 *        @param limits Orçamentos.
 */
Result<Truth> algebraic_equal(const Expression& a, const Expression& b,
                              const Limits& limits = {});

// -------------------------------------------- Priority 3: assumptions ----
// Algebraic part of the assumptions integration, at QPoly level only
// (src/algebra/algebraic_assumptions.cpp). There is no algebraic-relation
// predicate in `symmath::Assumptions` (its PredicateKind vocabulary is
// sign/real/integer/equality of Expressions) and no engine/solver hook
// consumes polynomial relations, so this layer takes the relation itself
// as an explicit `QPoly` argument instead of pretending to read it from
// an `Assumptions` collection. Wiring these reductions into the
// Expression engine / `Assumptions` is future work, documented as such.
//
// Honesty rules, shared by every entry point below:
//   * Polynomial reduction is quotient-ring reduction Q[t]/(relation):
//     the remainder is unique for ANY nonzero relation of degree >= 1,
//     irreducible or not. Irreducibility is a requirement for a FIELD
//     (`make_field` / `Field` arithmetic), not for a remainder. So
//     `x^2 - 1` reduces `a^4 -> 1`, `(a-1)(a+1) -> 0`, and `1/a -> a`
//     because `gcd(t, x^2-1) == 1` makes `t` a unit modulo `x^2-1`.
//     Inverses / negative powers are computed by the extended gcd and
//     refused (`NonInvertible`, or `DivisionByZero` when the generator
//     itself is zero modulo the relation) when `gcd(t, relation) != 1`
//     -- e.g. `1/a` under `a^2 == 0`, where `a` is a zero divisor.
//     Nothing claims a reducible quotient ring is a field.
//   * Rational-function cancellation is NOT performed: `(a^2-1)/(a-1)`
//     is not reduced to `a+1` (the denominator can be zero). Inverting
//     an arbitrary element (`inverse_element_mod_relation`) is refused
//     when `gcd(element, relation) != 1`, so `a-1` has no inverse
//     modulo `a^2-1` and the quotient cannot be formed in the quotient
//     ring; cancelling a factor is the caller's responsibility under
//     an explicit `a != 1`-style assumption. Documented gap: there is
//     still no QPoly-level rational-function entry point.
//   * Sign selection uses `roots_real`, whose completeness is certified
//     by Sturm over a proved factorization, and exact `sign()` on each
//     root. It needs no irreducibility (a reducible relation may still
//     have exactly one real root of the requested sign), but if the
//     root enumeration itself fails, the error propagates instead of
//     being downgraded to `Unknown`.
//   * Non-uniqueness is a first-class outcome (`Truth::Unknown` with the
//     exact `matching_count`), never a guess: with no sign, `t^2 - 2`
//     does not determine `t`.
//   * Consistency / implication queries are three-valued and do not
//     explode: under inconsistent assumptions the implication queries
//     return `Truth::Unknown` (not `True` by vacuity); only
//     `check_consistency` / `check_chain_consistency` report `False`.
//     Univariate consistency is exact over C for the polynomial part
//     (common root iff the gcd of the relations has degree >= 1) and
//     over R only when a sign condition asserts a real variable.
//   * No floating point is used in any decision: all arithmetic is over
//     the existing `Rational` / `detail` kernels.
/**
 * @details Polinômio bivariado denso sobre Q: índice externo é o
 *        expoente da primeira variável (`a`), o interno (`QPoly`) é
 *        o expoente da segunda variável (`b`). Forma canônica:
 *        linhas e colunas de zero removidas; vetor vazio == zero.
 */
using BiPoly = std::vector<QPoly>;
/**
 * @details Condição de sinal sobre a variável: `None` aceita qualquer
 *        raiz real, `Positive` exige `t > 0`, `Negative` exige `t < 0`.
 */
enum class SignCondition : std::uint8_t { None, Positive, Negative };
/**
 * @details Resultado da seleção de raiz por sinal: `determination`
 *        é `True` somente quando exatamente uma raiz real distinta
 *        satisfaz a condição (então `root` é válida); é `Unknown`
 *        quando há zero ou duas ou mais raízes coincidentes — nunca
 *        é `False` e nunca adivinha. `matching_count` é a contagem
 *        exata de raízes distintas coincidentes (0 ou >= 2
 *        distinguem "nenhuma" de "ambíguas").
 */
struct SignRootResult {
  Truth determination = Truth::Unknown;
  Number root;  // válida somente quando determination == True
  std::uint32_t matching_count = 0;
};
/**
 * @details Resto de `p` módulo a relação `relation`, no anel de
 *        quociente Q[t]/(relation): o resto é único para qualquer
 *        relação não nula de grau >= 1, irredutível ou não (entrada
 *        não mônica é normalizada para a forma mônica). Relação
 *        nula ou constante devolve `InvalidPolynomial`; grau acima
 *        de `limits.max_degree` devolve `BudgetExceeded`. Nenhuma
 *        prova de irredutibilidade é exigida -- irreducibilidade
 *        é propriedade de campo, não de resto.
 */
Result<QPoly> reduce_mod_relation(const QPoly& p, const QPoly& relation,
                                  const Limits& limits = {});
/**
 * @details Inverso de `t` módulo `relation` (o elemento `1/t` em
 *        Q[t]/(relation)), calculado por MDC estendido. Existe
 *        exatamente quando `gcd(t, relation) == 1` (ex.: `a^2 == 1`
 *        dá `1/a == a`); quando `gcd != 1` devolve `NonInvertible`
 *        (ex.: `a^2 == 0`, onde `a` é divisor de zero), e
 *        `DivisionByZero` se a relação é `t` (gerador zero).
 */
Result<QPoly> inverse_mod_relation(const QPoly& relation,
                                   const Limits& limits = {});
/**
 * @details Inverso de um elemento arbitrário `element` módulo
 *        `relation` (o elemento `1/element` em Q[t]/(relation)),
 *        calculado por MDC estendido de `element` e da relação
 *        mônica normalizada. Existe exatamente quando
 *        `gcd(element, relation) == 1`; quando `gcd != 1` devolve
 *        `NonInvertible` (ex.: `t-1` módulo `t^2-1`, onde
 *        `gcd(t-1, t^2-1) = t-1` e `t-1` é divisor de zero), e
 *        `DivisionByZero` quando `element` se reduz a 0 módulo a
 *        relação. Generaliza `inverse_mod_relation` (o caso
 *        `element = t`) para elementos não geradores, sem exigir
 *        irredutibilidade da relação.
 */
Result<QPoly> inverse_element_mod_relation(const QPoly& element,
                                           const QPoly& relation,
                                           const Limits& limits = {});
/**
 * @details Potência `t^exponent` módulo `relation` no anel de
 *        quociente (expoentes negativos usam o inverso por MDC
 *        estendido, com as mesmas recusas de `inverse_mod_relation`).
 *        Expoentes positivos não exigem irredutibilidade.
 */
Result<QPoly> pow_mod_relation(const QPoly& relation, std::int64_t exponent,
                               const Limits& limits = {});
/**
 * @details Seleciona a raiz real de `relation` determinada por
 *        `condition`, quando há exatamente uma. Devolve
 *        `determination == Truth::Unknown` (sem raiz) quando há
 *        zero ou >= 2 raízes distintas do sinal pedido, inclusive
 *        sem condição de sinal. Falhas da enumeração certificada
 *        de raízes propagam como erro.
 */
Result<SignRootResult> select_root_by_sign(const QPoly& relation,
                                           SignCondition condition,
                                           const Limits& limits = {});
/**
 * @details Elimina a segunda variável: dada `relation_second(b) = 0`
 *        e `b = second_as_poly_in_first(a)`, devolve a relação
 *        mônica em `a`, `relation_second(second_as_poly_in_first(a))`.
 *        A composição é uma identidade polinomial: vale para
 *        relações redutíveis também (ex.: `b - 1` com `b = a^2`
 *        devolve `a^2 - 1`). Composição nula ou constante não nula
 *        devolve `InvalidPolynomial` (a constante não nula é um
 *        sistema inconsistente; a nula é degenerada). Ex.:
 *        `b^2 - 2` com `b = a^2` devolve `a^4 - 2`.
 */
Result<QPoly> eliminate_second(const QPoly& relation_second,
                               const QPoly& second_as_poly_in_first,
                               const Limits& limits = {});
/**
 * @details Reduz `p_first(a)` módulo a relação derivada por
 *        `eliminate_second` (mesma semântica e recusas).
 *        Ex.: `a^4` sob `a^2 = b`, `b^2 = 2` devolve `2`.
 */
Result<QPoly> reduce_with_chain(const QPoly& relation_second,
                                const QPoly& second_as_poly_in_first,
                                const QPoly& p_first,
                                const Limits& limits = {});
/**
 * @details Reduz `p(a, b)` módulo o ideal separável
 *        `<relation_first(a), relation_second(b)>`, reduzindo em
 *        `b` por linha e depois em `a` sobre coeficientes em `b`.
 *        Vale para relações não nulas de grau >= 1, irredutíveis
 *        ou não; relações não separáveis (ex. `a^2 - b`) estão
 *        fora deste escopo — use `reduce_with_chain`.
 *        Ex.: `(a + b)^2` sob `a^2 - 2`, `b^2 - 3` devolve `5 + 2ab`.
 */
Result<BiPoly> reduce_bivariate(const BiPoly& p, const QPoly& relation_first,
                                const QPoly& relation_second,
                                const Limits& limits = {});

// --- Assumption sets and three-valued queries (QPoly level only) ---
// These are deliberately small, exact fragments of an assumption
// system -- not a full logic. The variable is the single dummy `t`
// of a `QPoly` (univariate) or the pair `(a, b)` of a `BiPoly`
// (rows = powers of `a`, inner `QPoly` = powers of `b`). There is no
// Expression / symbol layer here and no general solver: queries
// that need more than the rules documented per function return
// `Truth::Unknown`, and bivariate consistency for genuinely mixed
// systems is a documented gap returning `Unknown`.
/**
 * @details Conjunto de hipóteses sobre uma única variável `t`:
 *        relações polinomiais `relations[i](t) == 0` (polinômio
 *        zero é ignorado), condições de sinal `signs` (`Positive`:
 *        `t > 0`, `Negative`: `t < 0`, `None` sem efeito) e
 *        hipótese opcional `assume_nonzero` (`t != 0`). Múltiplas
 *        condições de sinal são mantidas como lista justamente
 *        para detectar contradições (`Positive` + `Negative`).
 */
struct UnivariateAssumptions {
  std::vector<QPoly> relations;
  std::vector<SignCondition> signs;
  bool assume_nonzero = false;
};
/**
 * @details Consistência de um `UnivariateAssumptions`: `False`
 *        somente quando provada inconsistente -- relação constante
 *        não nula; MDC das relações de grau 0 (sem raiz comum em
 *        C); `Positive` e `Negative` juntos; sinal sem raiz real
 *        de `sign` do MDC (variável real); ou `assume_nonzero`
 *        com o MDC sendo potência de `t`. Caso contrário `True`
 *        (raiz comum em C do MDC, e raiz real de sinal quando um
 *        sinal é imposto). Erros de enumeração de raízes propagam.
 */
Result<Truth> check_consistency(const UnivariateAssumptions& assumptions,
                                const Limits& limits = {});
/**
 * @details `True`/`False`/`Unknown` para `t != 0` sob as hipóteses:
 *        `True` por `assume_nonzero`, por sinal positivo/negativo,
 *        ou quando `gcd(t, MDC) == 1` (0 não é raiz); `False` quando
 *        o MDC é potência de `t` (t é forçado a 0); senão `Unknown`.
 *        Hipóteses inconsistentes dão `Unknown` (sem explosão).
 */
Result<Truth> implies_nonzero(const UnivariateAssumptions& assumptions,
                              const Limits& limits = {});
/**
 * @details `t == c` (c racional) sob as hipóteses: `True` quando
 *        o MDC é potência de `(t - c)` (sem sinal) ou a única raiz
 *        real de sinal é `c`; `False` quando `c` viola um sinal, ou
 *        `MDC(c) != 0` (sem sinal), ou nenhuma raiz de sinal é `c`;
 *        senão `Unknown` (c é raiz, mas há outras). Hipóteses
 *        inconsistentes dão `Unknown`.
 */
Result<Truth> implies_equals_constant(const UnivariateAssumptions& assumptions,
                                      const Rational& c, const Limits& limits = {});
/**
 * @details Raiz real única de `t` sob as hipóteses: usa o MDC das
 *        relações (raízes comuns) filtrado pelo sinal efetivo e por
 *        `assume_nonzero`. `determination == True` somente com
 *        exatamente uma raiz distinta coincidente (então `root`
 *        é válida); senão `Unknown` com `matching_count` exata.
 *        Hipóteses inconsistentes dão `Unknown` aqui -- use
 *        `check_consistency` para distinguir inconsistência de
 *        ambiguidade.
 */
Result<SignRootResult> determine_root(const UnivariateAssumptions& assumptions,
                                      const Limits& limits = {});
/**
 * @details Elimina uma cadeia de definições: `steps[i]` é a
 *        próxima variável como polinômio na anterior
 *        (`steps[0]`: v1 em v0, `steps[1]`: v2 em v1, ...),
 *        `final_relation` é a relação da última variável. Devolve
 *        a relação mônica composta na primeira variável, pela
 *        composição iterada de trás para frente. Ex.:
 *        `steps = {t^2, t^2}`, `final = t^2 - 2` devolve `t^8 - 2`
 *        (a^2=b, b^2=c, c^2=2). Composição constante não nula
 *        devolve `InvalidPolynomial` (inconsistente); composição
 *        nula devolve o polinômio zero (nenhuma restrição na
 *        primeira variável).
 */
Result<QPoly> eliminate_chain(const std::vector<QPoly>& steps,
                              const QPoly& final_relation,
                              const Limits& limits = {});
/**
 * @details Consistência de uma cadeia (`eliminate_chain`): `False`
 *        quando a composição é constante não nula; `True` quando
 *        a composição é calculável (grau >= 1 ou nula). Erros de
 *        entrada propagam.
 */
Result<Truth> check_chain_consistency(const std::vector<QPoly>& steps,
                                      const QPoly& final_relation,
                                      const Limits& limits = {});
/**
 * @details `t == c` na primeira variável de uma cadeia: derivada
 *        via `eliminate_chain` + `implies_equals_constant`.
 *        Cadeia inconsistente dá `Unknown`.
 */
Result<Truth> chain_implies_equals_constant(const std::vector<QPoly>& steps,
                                            const QPoly& final_relation,
                                            const Rational& c,
                                            const Limits& limits = {});
/**
 * @details `t^exponent == c` na primeira variável de uma cadeia:
 *        `True` quando `t^exponent` reduz para a constante `c`
 *        módulo a relação derivada; `False` quando reduz para
 *        outra constante; senão `Unknown`. Cadeia inconsistente
 *        dá `Unknown`. Ex.: a^2=b, b^2=c, c^2=2 dá `t^8 == 2`.
 */
Result<Truth> chain_implies_power_equals(const std::vector<QPoly>& steps,
                                         const QPoly& final_relation,
                                         std::uint32_t exponent,
                                         const Rational& c,
                                         const Limits& limits = {});
/**
 * @details Hipóteses bivariadas em `(a, b)` (`BiPoly`: linhas =
 *        potências de `a`, interno = potências de `b`): relações
 *        polinomiais `== 0` e hipóteses opcionais `a != 0` /
 *        `b != 0`. É um fragmento, não um solver geral.
 */
struct BivariateAssumptions {
  std::vector<BiPoly> relations;
  bool first_nonzero = false;
  bool second_nonzero = false;
  // Real-domain flags: `false` (the default) means the variable is
  // over C; `true` asserts it denotes a real number. Only rules
  // that are valid over R use them (e.g. a positive-coefficient
  // sum of even single-variable powers `c1*a^2 + c2*b^2 == 0`
  // forces `a == 0` and `b == 0` when both variables are real,
  // but not over C, where `(i, -i)` is a solution). Without the
  // flags such queries stay `Truth::Unknown`, never guessed.
  bool first_real = false;
  bool second_real = false;
};
/** @details Variável de uma consulta bivariada: primeira (`a`) ou segunda (`b`). */
enum class BiVariable : std::uint8_t { First, Second };
/**
 * @details Consistência bivariada, fragmento exato: `False` para
 *        relação constante não nula, ou quando todas as relações
 *        são univariadas na mesma variável (ou separadas em
 *        a-only / b-only) e o MDC correspondente tem grau 0.
 *        Sistemas genuinamente mistos (ex.: `a*b == 1`) devolvem
 *        `Unknown`: decidir consistência geral exige Groebner /
 *        resultantes, fora deste escopo (gap documentado).
 */
Result<Truth> check_consistency(const BivariateAssumptions& assumptions,
                                const Limits& limits = {});
/**
 * @details `var == 0` sob hipóteses bivariadas, por regras exatas
 *        limitadas: hipótese de não nulo (`False`), relações
 *        univariadas na variável (MDC potência de `t`), monômios
 *        puros e produtos `var^i * other^j == 0` (com o outro
 *        variável assumido não nulo), e — somente quando as
 *        variáveis envolvidas têm `*_real` — somas de potências
 *        pares de variável única com coeficientes positivos
 *        (`c1*a^2 + c2*b^2 == 0` com `a, b` reais força `a == 0`;
 *        sobre C devolve `Unknown`). Senão `Unknown`. Hipóteses
 *        provadas inconsistentes dão `Unknown`.
 */
Result<Truth> implies_zero(const BivariateAssumptions& assumptions, BiVariable var,
                           const Limits& limits = {});
/**
 * @details `var != 0` sob hipóteses bivariadas, por regras exatas
 *        limitadas: hipótese de não nulo, relações univariadas na
 *        variável com `gcd(t, rel) == 1`, e produtos
 *        `var^i * other^j == c` com `c != 0`. Senão `Unknown`.
 *        Hipóteses provadas inconsistentes dão `Unknown`.
 */
Result<Truth> implies_nonzero(const BivariateAssumptions& assumptions, BiVariable var,
                              const Limits& limits = {});

// ----------------------------------------- Priority 5: function fields ----
// General function fields K = Q(x)[y] / (m(x,y)), where m is monic in y
// of arbitrary degree n >= 1 and its coefficients are in Q(x). The
// legacy `make_function_field(f)` builds the special case m = y^2 - f.
// Q(x) elements are reduced pairs of Q[x] polynomials: gcd-reduced
// with `detail::p_gcd_monic` and stored with a monic denominator
// (zero is `({}, {1})`). A function-field element is
// a_0(x) + a_1(x)*y + ... + a_{n-1}(x)*y^{n-1} with a_i in Q(x),
// reduced modulo m via y^n = -sum_{i<n} c_i(x) y^i. Products reduce
// the same way; inverses are obtained from the determinant of the
// multiplication matrix over Q(x) (equivalently, by solving that
// matrix against e_0), so `norm(a)` is that determinant.
// Irreducibility over Q(x) is only ever accepted on a proof: the
// quadratic discriminant, the pure-power (Capelli) criterion for
// y^n - f, Eisenstein at a prime p(x) of Q[x] (valuation in Q(x)),
// integer Eisenstein after clearing denominators, a repeated-factor
// (gcd with dm/dy) detection for refusals, and rational
// specialization (irreducibility of m(a, y) over Q for one rational a
// implies irreducibility over Q(x) for a monic m). Anything else is
// refused with `UnknownIrreducibility` -- never accepted unproven.
// Differentiation is generic implicit differentiation:
// dy/dx = -(dm/dx) / (dm/dy), evaluated in the field, and
// derivative(sum a_i y^i) = sum a_i' y^i + (sum i a_i y^{i-1}) dy/dx.
// See `src/algebra/algebraic_function_field.cpp`.
/**
 * @details Funcao racional em `Q(x)`: par reduzido `(num, den)` de
 *        polinomios sobre Q (coeficientes crescentes, aparados).
 *        Invariantes mantidos pelas fabricas: `den` nao vazio e
 *        mônico, `gcd(num, den) == 1`, zero representado por
 *        `({}, {1})`. Elementos construidos manualmente fora das
 *        fabricas devem respeitar os invariantes (as fabricas
 *        renormalizam entradas via `make_rational_function`).
 */
struct RationalFunction {
  QPoly num;
  QPoly den;
  bool is_zero() const { return num.empty(); }
  bool is_one() const {
    return num == QPoly{Rational{1}} && den == QPoly{Rational{1}};
  }
};
/**
 * @details Fabrica uma funcao racional reduzida `num/den` sobre Q(x):
 *        divide numerador e denominador pelo MDC mônico (via
 *        `detail::p_gcd_monic`) e deixa o denominador mônico.
 *        Denominador zero devolve `DivisionByZero`; grau/bits da
 *        forma reduzida acima de `limits` devolvem `BudgetExceeded`.
 */
Result<RationalFunction> make_rational_function(const QPoly& num, const QPoly& den,
                                                const Limits& limits = {});
/**
 * @details Coercao de um polinomio Q[x] para Q(x) (denominador 1).
 */
Result<RationalFunction> rational_function_from_poly(const QPoly& p,
                                                     const Limits& limits = {});
/**
 * @details Coercao de um racional exato para Q(x) (constante).
 */
Result<RationalFunction> rational_function_from_rational(const Rational& r,
                                                         const Limits& limits = {});
/**
 * @details Soma de funcoes racionais em Q(x), com reducao por MDC.
 *        @return A soma, ou `BudgetExceeded`.
 */
Result<RationalFunction> add(const RationalFunction& a, const RationalFunction& b,
                             const Limits& limits = {});
/**
 * @details Diferenca de funcoes racionais em Q(x), com reducao por MDC.
 */
Result<RationalFunction> sub(const RationalFunction& a, const RationalFunction& b,
                             const Limits& limits = {});
/**
 * @details Oposto de uma funcao racional em Q(x).
 */
Result<RationalFunction> neg(const RationalFunction& a, const Limits& limits = {});
/**
 * @details Produto de funcoes racionais em Q(x), com reducao por MDC.
 */
Result<RationalFunction> mul(const RationalFunction& a, const RationalFunction& b,
                             const Limits& limits = {});
/**
 * @details Inverso multiplicativo em Q(x) (`den/num`).
 *        @return O inverso, ou `DivisionByZero` para o zero.
 */
Result<RationalFunction> inv(const RationalFunction& a, const Limits& limits = {});
/**
 * @details Quociente em Q(x) via inverso. `DivisionByZero` se `b` for zero.
 */
Result<RationalFunction> div(const RationalFunction& a, const RationalFunction& b,
                             const Limits& limits = {});
/**
 * @details Potencia inteira em Q(x) por quadrados sucessivos;
 *        expoentes negativos usam o inverso. `0` a expoente negativo
 *        devolve `DivisionByZero`.
 */
Result<RationalFunction> pow(const RationalFunction& a, std::int64_t exponent,
                             const Limits& limits = {});
/**
 * @details Verdadeiro se a funcao racional for o zero canônico.
 */
Result<bool> is_zero(const RationalFunction& a);
/**
 * @details Derivada formal de uma funcao racional em Q(x):
 *        `(num'*den - num*den')/den^2`, reduzida por MDC.
 */
Result<RationalFunction> derivative(const RationalFunction& a,
                                    const Limits& limits = {});
/**
 * @details Testa se `f` e um quadrado em Q(x): decomposicao square-free
 *        de `f` com todas as multiplicidades pares e coeficiente
 *        lider quadrado racional (verificado por reconstrucao exata
 *        da raiz candidata). Zero devolve `true` (0 = 0^2).
 *        @return `true`/`false`, ou `BudgetExceeded`.
 */
Result<bool> is_square_in_qx(const QPoly& f, const Limits& limits = {});
/**
 * @details Corpo de funcoes `Q(x)[y]/(m)`, com `m` mônico em `y` de
 *        grau `degree() >= 1` e coeficientes em `Q(x)` guardados em
 *        ordem crescente `coeffs()[0..n]` (o ultimo e `1`). `f()`
 *        e legado: so e preenchido quando `m = y^2 - f(x)` com
 *        `f` polinomio em `x` (caso `make_function_field(f)`); em
 *        campos gerais fica vazio. Construidos apenas pelas
 *        fabricas, apos prova de irreducibilidade de `m` sobre
 *        `Q(x)` (ver comentario da secao). "Mesmo campo" significa
 *        mesmos coeficientes normalizados.
 */
class FunctionField {
 public:
  FunctionField() = default;
  // Legacy: `f` of `y^2 = f(x)`; empty for general moduli.
  const QPoly& f() const { return f_; }
  const Limits& limits() const { return limits_; }
  bool valid() const { return degree_ >= 1 && coeffs_.size() == degree_ + 1; }
  std::uint32_t degree() const { return degree_; }
  const std::vector<RationalFunction>& coeffs() const { return coeffs_; }
  const RationalFunction& coeff(std::size_t i) const { return coeffs_.at(i); }
  bool is_pure_quadratic() const {
    return degree_ == 2 && coeffs_.size() == 3 && coeffs_[1].is_zero();
  }

  // Construction state; set only by the factories.
  QPoly f_;
  Limits limits_;
  std::vector<RationalFunction> coeffs_;
  std::uint32_t degree_ = 0;
  friend Result<FunctionField> make_function_field(const QPoly& f, const Limits& limits);
  friend Result<FunctionField> make_function_field_from_modulus(
      const std::vector<RationalFunction>& coeffs, const Limits& limits);
  friend Result<FunctionField> make_function_field_from_poly_coeffs(
      const std::vector<QPoly>& coeffs, const Limits& limits);
};
/**
 * @details Construi o corpo de funcoes legado `y^2 = f(x)` (equival.
 *        `m = y^2 - f`, coeficientes em `Q(x)`). Refusa com
 *        `InvalidPolynomial` para `f` zero, com `ReducibleModulus`
 *        quando `f` e um quadrado em Q(x) (`y^2 - f` redutivel) e
 *        com `BudgetExceeded` para grau/bits acima de `limits`.
 */
Result<FunctionField> make_function_field(const QPoly& f, const Limits& limits = {});
/**
 * @details Construi `Q(x)[y]/(m)` a partir dos coeficientes de `m`
 *        em `y`, em ordem crescente, cada um em `Q(x)`. O coeficiente
 *        lider e normalizado para `1` (os demais sao divididos por
 *        ele); coeficientes finais nulos sao aparados. Aceita
 *        somente apos prova de irreducibilidade de `m` sobre `Q(x)`
 *        (discriminante quadratico / criterio de potencia pura /
 *        Eisenstein em `p(x)` ou inteiro / especializacao racional);
 *        redutibilidade provada devolve `ReducibleModulus`, falta
 *        de prova devolve `UnknownIrreducibility`.
 */
Result<FunctionField> make_function_field_from_modulus(
    const std::vector<RationalFunction>& coeffs, const Limits& limits = {});
/**
 * @details Como `make_function_field_from_modulus`, mas com os
 *        coeficientes dados como polinomios em `x` (coeridos para
 *        `Q(x)` com denominador `1`).
 */
Result<FunctionField> make_function_field_from_poly_coeffs(
    const std::vector<QPoly>& coeffs, const Limits& limits = {});
/**
 * @details Elemento de um corpo de funcoes: `sum_{i<n} a_i(x) y^i`
 *        com `a_i` em Q(x) na forma reduzida (guardados em
 *        `coeffs()`, de tamanho `field().degree()`). `a()` e `b()`
 *        sao os atalhos legados para os coeficientes de `y^0` e
 *        `y^1` (zero quando o grau e menor). Construidos apenas
 *        por fabricas (`zero`/`one`/`generator`/`from_*`);
 *        operacoes entre campos diferentes falham com
 *        `DomainMismatch`.
 */
class FFElement {
 public:
  FFElement() = default;
  const FunctionField& field() const { return field_; }
  const std::vector<RationalFunction>& coeffs() const { return coeffs_; }
  const RationalFunction& coeff(std::size_t i) const {
    return i < coeffs_.size() ? coeffs_[i] : zero_ref();
  }
  const RationalFunction& a() const { return coeff(0); }
  const RationalFunction& b() const { return coeff(1); }
  bool is_zero() const {
    for (const RationalFunction& c : coeffs_)
      if (!c.is_zero()) return false;
    return true;
  }

  // Construction state; set only by factories (invariants maintained there).
  FunctionField field_;
  std::vector<RationalFunction> coeffs_;

 private:
  static const RationalFunction& zero_ref() {
    static const RationalFunction z = [] {
      RationalFunction r;
      r.num = {};
      r.den = {Rational{1}};
      return r;
    }();
    return z;
  }
};
/**
 * @details Elemento zero do corpo de funcoes.
 */
Result<FFElement> zero(const FunctionField& field);
/**
 * @details Elemento um do corpo de funcoes.
 */
Result<FFElement> one(const FunctionField& field);
/**
 * @details Gerador formal `y` do corpo de funcoes (reduzido modulo
 *        `m` quando o grau e `1`, em que `y` vale `-c_0(x)`).
 */
Result<FFElement> generator(const FunctionField& field);
/**
 * @details Coercao de um racional exato para o corpo de funcoes.
 */
Result<FFElement> from_rational(const FunctionField& field, const Rational& r);
/**
 * @details Coercao de um polinomio em `x` para o corpo de funcoes
 *        (elemento com `b = 0`).
 */
Result<FFElement> from_polynomial(const FunctionField& field, const QPoly& p);
/**
 * @details Coercao de uma funcao racional em `x` para o corpo de
 *        funcoes (elemento com `b = 0`).
 */
Result<FFElement> from_rational_function(const FunctionField& field,
                                         const RationalFunction& r);
/**
 * @details Construi `a(x) + b(x)*y` a partir das partes em Q(x),
 *        renormalizando cada parte via `make_rational_function`
 *        e reduzindo modulo `m` (no grau `1`, `y` e substituido
 *        por `-c_0(x)`).
 */
Result<FFElement> from_ab(const FunctionField& field, const RationalFunction& a,
                          const RationalFunction& b);
/**
 * @details Construi um elemento a partir dos coeficientes
 *        `a_0..a_k` em Q(x) (ordem crescente), renormalizando
 *        cada um e reduzindo modulo `m` quando `k >= grau(m)`;
 *        coeficientes omisso apos o ultimo dado valem zero.
 */
Result<FFElement> from_coefficients(const FunctionField& field,
                                    const std::vector<RationalFunction>& coeffs);
/**
 * @details Soma de elementos do mesmo campo.
 *        @return A soma, ou `DomainMismatch` se os campos diferirem.
 */
Result<FFElement> add(const FFElement& a, const FFElement& b);
/**
 * @details Diferenca de elementos do mesmo corpo de funcoes.
 */
Result<FFElement> sub(const FFElement& a, const FFElement& b);
/**
 * @details Oposto de um elemento de corpo de funcoes.
 */
Result<FFElement> neg(const FFElement& a);
/**
 * @details Produto em `Q(x)[y]/(m)`: convolucao em `y` seguida
 *        de reducao `y^n = -sum_{i<n} c_i y^i`.
 *        @return O produto, ou `DomainMismatch`/`BudgetExceeded`.
 */
Result<FFElement> mul(const FFElement& a, const FFElement& b);
/**
 * @details Inverso via a matriz de multiplicacao sobre `Q(x)`:
 *        resolve `M_a * v = e_0` (o determinante de `M_a` e a
 *        norma). `inv(0)` devolve `DivisionByZero`; matriz singular
 *        para elemento nao nulo devolve `NonInvertible`
 *        (defensivo: nao ocorre em campos validos).
 */
Result<FFElement> inv(const FFElement& a);
/**
 * @details Divisao `a / b` via inverso de `b`. `DivisionByZero` se `b` for zero.
 */
Result<FFElement> div(const FFElement& a, const FFElement& b);
/**
 * @details Potencia inteira por quadrados sucessivos; expoentes
 *        negativos usam o inverso. `0` a expoente negativo devolve
 *        `DivisionByZero`.
 */
Result<FFElement> pow(const FFElement& a, std::int64_t exponent);
/**
 * @details Verdadeiro se o elemento for o zero (ambas as partes nulas).
 */
Result<bool> is_zero(const FFElement& a);
/**
 * @details Igualdade no mesmo campo: mesmo modulo normalizado e
 *        coeficientes reduzidos identicos. `DomainMismatch` se os
 *        campos diferirem.
 */
Result<bool> equal_same_field(const FFElement& a, const FFElement& b);
/**
 * @details Conjugado galoisiano `a - b*y` -- somente para
 *        `m = y^2 - f(x)` puro quadratico (a outra raiz e `-y`).
 *        Em outros graus devolve `Unsupported` (conjugacao nao
 *        e necessaria nem geral sem especificar o automorfismo).
 */
Result<FFElement> conjugate(const FFElement& a);
/**
 * @details Norma relativa a Q(x): determinante da matriz de
 *        multiplicacao por `a` sobre `Q(x)`. Nao e zero para
 *        `a` nao nulo em campo valido.
 */
Result<RationalFunction> norm(const FFElement& a);
/**
 * @details Derivada implicita `dy/dx = -(dm/dx)/(dm/dy)`, avaliada
 *        exatamente no campo (quociente dos elementos `dm/dx` e
 *        `dm/dy`). Satisfaz `dm/dx + (dm/dy)*(dy/dx) == 0`.
 */
Result<FFElement> dy_dx(const FunctionField& field);
/**
 * @details Derivada em relacao a `x` de `sum a_i(x) y^i`, tratando
 *        `y` como funcao de `x`: `sum a_i' y^i +
 *        (sum i a_i y^{i-1}) * (dy/dx)`.
 */
Result<FFElement> derivative(const FFElement& a);

// ------------------------------------- Rational powers (branch policies) ----
// Number-level rational powers (src/algebra/algebraic_nthroot.cpp).
// This region is additive: the existing `pow(const Number&, std::int64_t)`
// is untouched (including its `0^0 == 1` convention). The new entry points
// below are the ONLY rational-power API for `Number`.
//
// Algorithm (general, no per-case rules): for `a` with minpoly `m_a`, any
// `n`-th root `b` satisfies `m_a(b^n) == 0`, so `m_a(t^n)` is an
// annihilator. `m_a(t^n)` is factored into certified irreducible factors
// (the existing rational factorization machinery), and for each factor a
// root is selected by policy. Every returned result is certified by
// `b^n == a` exactly: the enclosure of `b^n` (interval/box arithmetic on
// `b`'s isolating interval/box) is refined until it fits inside a
// certified isolating box/interval of the specific root `a` of `m_a`
// (obtained from `roots_complex(m_a)`), which together with the exact
// polynomial identity `f | m_a(t^n)` proves `b^n` is that root. Budget
// exhaustion returns `BudgetExceeded`, never the nearest root. No floating
// point is used in any decision.
/**
 * @details Politica de ramo para raizes/potencias racionais de
 *          `Number`. `RealRoot`: somente raizes reais (denominador par
 *          exige `a >= 0`; raiz par nao-negativa, raiz impar preserva
 *          o sinal). `PrincipalComplex`: ramo principal, argumento de
 *          `a` em `(-pi, pi]` (eixo real negativo = `+pi`); a raiz tem
 *          argumento `arg(a)/n` em `(-pi/n, pi/n]`, com o caso de
 *          fronteira `arg = +/-pi/n` tomando o lado `+pi/n`. A
 *          selecao usa apenas sinais de determinantes racionais
 *          contra os raios ciclotomicos `exp(+/-i*pi/n)` (nunca
 *          `atan2(double)`). `ExplicitRoot`: a raiz e' escolhida pela
 *          compatibilidade do seu intervalo/caixa isolante com o
 *          `Number` seletor passado explicitamente.
 */
enum class BranchPolicy : std::uint8_t { RealRoot, PrincipalComplex, ExplicitRoot };
/**
 * @details Raiz `n`-esima de `a` sob a politica de ramo.
 *          `n == 0` devolve erro de argumento (`InvalidPolynomial`).
 *          `a == 0` devolve o zero para `RealRoot`/`PrincipalComplex`.
 *          Com `RealRoot`, `a` nao real ou `n` par com `a < 0`
 *          devolve `NotReal` (erro de dominio: sem raiz real).
 *          Todo resultado satisfaz `b^n == a` exatamente, certificado
 *          como descrito na secao; esgotamento de orcamento devolve
 *          `BudgetExceeded`. A politica padrao nao e' implicita:
 *          o chamador escolhe explicitamente (nao ha sobrecarga sem
 *          politica), e `pow(Number, int64_t)` pre-existente segue
 *          inalterado.
 *          @param a Base.
 *          @param n Indice da raiz (>= 1).
 *          @param policy Politica de ramo.
 *          @param limits Orcamentos de grau/bits/refinamentos.
 */
Result<Number> nth_root(const Number& a, std::uint32_t n, BranchPolicy policy,
                        const Limits& limits = {});
/**
 * @details Raiz `n`-esima de `a` com politica `ExplicitRoot`: o
 *          argumento `selector` e' um `Number` cuja raiz isolada
 *          (intervalo/caixa) deve coincidir com a raiz escolhida;
 *          candidatos incompatíveis sao rejeitados e, se nenhum for
 *          compativel, devolve `InvalidCertificate`. `n == 0`
 *          devolve erro de argumento. Todo resultado satisfaz
 *          `b^n == a` exatamente (mesma certificacao de
 *          `nth_root` acima).
 *          @param selector `Number` da raiz desejada (mesmo minimo e
 *                      isolamento compativel com a raiz devolvida).
 */
Result<Number> nth_root(const Number& a, std::uint32_t n, const Number& selector,
                        const Limits& limits = {});
/**
 * @details Potencia racional `a^(p/q)` com `q > 0` e fracao reduzida
 *          (garantido pela normalizacao de `Rational`). Calcula
 *          primeiro a raiz `q`-esima sob `policy` e depois eleva a
 *          potencia inteira `p` (nunca calcula `a^p` primeiro).
 *          `p < 0` exige `a != 0` (`DivisionByZero` caso contrario).
 *          `q == 1` delega a potencia inteira (com o caminho de
 *          caixa para bases complexas). Expoente `0`: devolve `1`
 *          para `a != 0` e erro (`DivisionByZero`) para `a == 0` --
 *          diferenca deliberada em relacao a `pow(Number, int64_t)`,
 *          que mantem a convencao pre-existente `0^0 == 1`. Numerador
 *          fora de `int64_t` devolve `BudgetExceeded` (honesto, sem
 *          truncamento).
 */
Result<Number> pow(const Number& a, const Rational& exponent, BranchPolicy policy,
                   const Limits& limits = {});

}  // namespace symmath::algebraic

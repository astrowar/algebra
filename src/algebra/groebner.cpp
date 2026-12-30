// Implementacao de docs/GROEBNER_BASIS_IMPLEMENTATION.md (secoes 2-9): polinomios
// esparsos ordenados pela ordem monomial, normal_form, S-polinomios, Buchberger com
// criterio do produto e base reduzida. Sem excecoes: todo erro vira status no Ctx.
#include "symmath/algebra/groebner.hpp"

#include <algorithm>
#include <chrono>
#include <climits>
#include <cstdint>
#include <optional>
#include <utility>

#include "internal/ast_args.hpp"
#include "symmath/algebra/expand.hpp"     // groebner_solve_system: expand/substituicao retroativa
#include "symmath/algebra/polynomial.hpp"  // groebner_solve_system: polynomial_gcd univariado
#include "symmath/algebra/simplify.hpp"    // groebner_solve_system: limpeza dos valores publicados
#include "symmath/core/symbol.hpp"
#include "symmath/solver/solve.hpp"  // groebner_solve_system: solve_one por nivel

namespace symmath {
namespace {

// ---------------------------------------------------------------- coeficientes ---
struct Coeff {
  bool gf = false;
  long long prime = 0;  // somente GF(p)
  long long mod = 0;    // somente GF(p): residuo em [0, p)
  Rational rat{};       // somente QQ

  /**
   * @details Constrói um coeficiente sobre os racionais a partir de um Rational.
   * @param value Valor racional.
   * @return Coeff com kind QQ e o racional indicado.
   */
  static Coeff qq(Rational value) {
    Coeff c;
    c.rat = value;
    return c;
  }
  /**
   * @details Constrói um coeficiente sobre GF(p) reduzindo o valor módulo o primo.
   * @param value Inteiro a reduzir.
   * @param prime Primo do corpo finito.
   * @return Coeff com kind GF e resíduo em [0, p).
   */
  static Coeff gf_value(long long value, long long prime) {
    Coeff c;
    c.gf = true;
    c.prime = prime;
    c.mod = value % prime;
    if (c.mod < 0) c.mod += prime;
    return c;
  }
  /**
   * @details Testa se o coeficiente é zero no corpo de coeficientes dele.
   * @return true somente quando o resíduo GF(p) é 0 ou o Rational é zero.
   */
  bool is_zero() const { return gf ? mod == 0 : rat.is_zero(); }
  /**
   * @details Testa se o coeficiente é um no corpo de coeficientes dele.
   * @return true somente quando o resíduo GF(p) é 1 ou o Rational é um.
   */
  bool is_one() const { return gf ? mod == 1 : rat.is_one(); }
  /**
   * @details Obtém o número de bits significativos do coeficiente.
   * @return Número de bits do resíduo em GF(p) ou dos numerador/denominador em QQ, no mínimo 1.
   */
  int bits() const {
    if (gf) {
      int b = 0;
      for (long long v = mod; v != 0; v >>= 1) ++b;
      return std::max(1, b);
    }
    return std::max(1, std::max(rat.numerator().bit_length(), rat.denominator().bit_length()));
  }
};

/**
 * @details Soma dois coeficientes no corpo vigente de cada um.
 * @param a Primeiro coeficiente.
 * @param b Segundo coeficiente.
 * @return Soma com redução módulo p em GF(p) ou soma racional em QQ.
 */
Coeff coeff_add(const Coeff& a, const Coeff& b) {
  if (a.gf) {
    Coeff r = Coeff::gf_value(0, a.prime);
    r.mod = a.mod + b.mod;
    if (r.mod >= a.prime) r.mod -= a.prime;
    return r;
  }
  return Coeff::qq(Rational(a.rat.numerator() * b.rat.denominator() +
                              b.rat.numerator() * a.rat.denominator(),
                            a.rat.denominator() * b.rat.denominator()));
}

/**
 * @details Nega um coeficiente no corpo vigente.
 * @param a Coeficiente negado.
 * @return Negativo módulo p em GF(p) ou Rational de sinal invertido em QQ.
 */
Coeff coeff_neg(const Coeff& a) {
  if (a.gf) {
    Coeff r = Coeff::gf_value(0, a.prime);
    r.mod = a.mod == 0 ? 0 : a.prime - a.mod;
    return r;
  }
  return Coeff::qq(Rational(-a.rat.numerator(), a.rat.denominator()));
}

/**
 * @details Multiplica dois coeficientes no corpo vigente.
 * @param a Primeiro fator.
 * @param b Segundo fator.
 * @return Produto com multiplicação binária módulo p em GF(p) ou produto racional em QQ.
 */
Coeff coeff_mul(const Coeff& a, const Coeff& b) {
  if (a.gf) {
    // Multiplicacao binaria com soma-modulo em unsigned long long (a,b < p <= LLONG_MAX,
    // logo a+b < 2^64): sem __int128 e sem overflow assinado para qualquer primo long long.
    auto add_mod = [&](long long x, long long y) {
      unsigned long long sum = static_cast<unsigned long long>(x) + static_cast<unsigned long long>(y);
      if (sum >= static_cast<unsigned long long>(a.prime)) sum -= static_cast<unsigned long long>(a.prime);
      return static_cast<long long>(sum);
    };
    long long result = 0, multiplicand = a.mod, exponent = b.mod;
    while (exponent != 0) {
      if ((exponent & 1LL) != 0) result = add_mod(result, multiplicand);
      exponent >>= 1;
      if (exponent != 0) multiplicand = add_mod(multiplicand, multiplicand);
    }
    Coeff r = Coeff::gf_value(0, a.prime);
    r.mod = result;
    return r;
  }
  return Coeff::qq(Rational(a.rat.numerator() * b.rat.numerator(),
                            a.rat.denominator() * b.rat.denominator()));
}

/**
 * @details Calcula o inverso de um coeficiente no corpo vigente.
 * @param a Coeficiente invertido.
 * @return Inverso modular por Euclides estendido em GF(p) ou inverso racional em QQ.
 */
Coeff coeff_inv(const Coeff& a) {
  if (a.gf) {
    long long old_r = a.mod, r = a.prime, old_s = 1, s = 0;
    while (r != 0) {
      const long long q = old_r / r;
      const long long t = r;
      r = old_r - q * r;
      old_r = t;
      const long long u = s;
      s = old_s - q * s;
      old_s = u;
    }
    Coeff out = Coeff::gf_value(old_s, a.prime);
    return out;
  }
  return Coeff::qq(Rational(a.rat.denominator(), a.rat.numerator()));
}

/**
 * @details Divide dois coeficientes multiplicando pelo inverso do divisor.
 * @param a Dividendo.
 * @param b Divisor.
 * @return Quociente a vezes o inverso de b.
 */
Coeff coeff_div(const Coeff& a, const Coeff& b) { return coeff_mul(a, coeff_inv(b)); }
/**
 * @details Testa se dois coeficientes são iguais no corpo vigente.
 * @param a Primeiro coeficiente.
 * @param b Segundo coeficiente.
 * @return true somente quando os resíduos coincidem em GF(p) ou os Rationals são iguais.
 */
bool coeff_equal(const Coeff& a, const Coeff& b) {
  return a.gf ? a.mod == b.mod : a.rat == b.rat;
}

// ------------------------------------------------------------------ polinomios ---
using ExpVec = std::vector<long long>;

struct Term {
  Coeff coeff;
  ExpVec exp;
};
using Poly = std::vector<Term>;  // invariante: ordenada decrescente pela ordem vigente

struct Ctx {
  GroebnerOrder order = GroebnerOrder::Lex;
  GroebnerDomain domain{};
  GroebnerLimits limits;
  std::vector<Expression> vars;
  std::vector<Identifier> var_ids;
  std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
  GroebnerStatus error = GroebnerStatus::Ok;
  FailureDetail reason = FailureDetail::None;
  GroebnerStats stats;

  /**
   * @details Registra o primeiro erro de um contexto de Groebner preservando o erro anterior.
   * @param status Status de erro a registrar.
   * @param why Motivo nomeado do erro.
   * @return Sempre false, para encadeamento de recusa.
   */
  bool fail(GroebnerStatus status, FailureDetail why) {
    if (error == GroebnerStatus::Ok) {
      error = status;
      reason = why;
    }
    return false;
  }
  /**
   * @details Verifica o limite de tempo do contexto de Groebner.
   * @return true quando o tempo decorrido está dentro do limite ou sem limite; registra ResourceLimit e devolve false ao estourar.
   */
  bool check_timeout() {
    if (limits.timeout_ms < 0) return true;
    const auto elapsed =
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() -
                                                              start)
            .count();
    return elapsed <= limits.timeout_ms || fail(GroebnerStatus::ResourceLimit, FailureDetail::Timeout);
  }
  /**
   * @details Atualiza a telemetria de um polinômio e aplica os tetos de grau, termos e bits.
   * @param poly Polinômio verificado.
   * @return true dentro dos limites; false com erro registrado ao estourar um teto.
   */
  bool check_poly(const Poly& poly) {
    if (static_cast<long long>(poly.size()) > stats.max_terms_seen)
      stats.max_terms_seen = static_cast<long long>(poly.size());
    for (const Term& t : poly) {
      long long degree = 0;
      for (long long e : t.exp) degree += e;
      if (degree > stats.max_degree_seen) stats.max_degree_seen = degree;
      if (t.coeff.bits() > stats.max_coefficient_bits_seen)
        stats.max_coefficient_bits_seen = t.coeff.bits();
      if (limits.max_degree >= 0 && degree > limits.max_degree)
        return fail(GroebnerStatus::ResourceLimit, FailureDetail::MaxDegree);
      if (limits.max_coefficient_bits >= 0 && t.coeff.bits() > limits.max_coefficient_bits)
        return fail(GroebnerStatus::ResourceLimit, FailureDetail::MaxCoefficientBits);
    }
    if (limits.max_total_terms >= 0 && static_cast<long long>(poly.size()) > limits.max_total_terms)
      return fail(GroebnerStatus::ResourceLimit, FailureDetail::MaxTotalTerms);
    return true;
  }
};

/**
 * @details Soma dois vetores de expoentes verificando overflow.
 * @param a Primeiro vetor de expoentes.
 * @param b Segundo vetor de expoentes.
 * @return Vetor soma quando nenhuma componente estoura; nullopt em overflow.
 */
std::optional<ExpVec> exp_add_checked(const ExpVec& a, const ExpVec& b) {
  ExpVec out(a.size(), 0);
  for (std::size_t i = 0; i < a.size(); ++i) {
    if (a[i] > LLONG_MAX - b[i]) return std::nullopt;
    out[i] = a[i] + b[i];
  }
  return out;
}

/**
 * @details Testa se um vetor de expoentes divide outro componente a componente.
 * @param a Vetor de expoentes do dividendo.
 * @param b Vetor de expoentes do dividendo dividido.
 * @return true somente quando cada componente de a é menor ou igual à correspondente de b.
 */
bool exp_divides(const ExpVec& a, const ExpVec& b) {
  for (std::size_t i = 0; i < a.size(); ++i)
    if (a[i] > b[i]) return false;
  return true;
}

/**
 * @details Calcula o quociente componente a componente de dois vetores de expoentes.
 * @param b Vetor de expoentes do dividendo.
 * @param a Vetor de expoentes do divisor.
 * @return Vetor com as diferenças b[i] − a[i].
 */
ExpVec exp_quotient(const ExpVec& b, const ExpVec& a) {
  ExpVec out(a.size());
  for (std::size_t i = 0; i < a.size(); ++i) out[i] = b[i] - a[i];
  return out;
}

/**
 * @details Calcula o mínimo múltiplo comum componente a componente de dois vetores de expoentes.
 * @param a Primeiro vetor de expoentes.
 * @param b Segundo vetor de expoentes.
 * @return Vetor com o máximo componente a componente.
 */
ExpVec exp_lcm(const ExpVec& a, const ExpVec& b) {
  ExpVec out(a.size());
  for (std::size_t i = 0; i < a.size(); ++i) out[i] = std::max(a[i], b[i]);
  return out;
}

/**
 * @details Testa se dois vetores de expoentes são iguais.
 * @return true somente quando os vetores são idênticos.
 */
bool exp_equal(const ExpVec& a, const ExpVec& b) { return a == b; }

/**
 * @details Soma dois polinômios internos cancelando termos de mesmo expoente e mantendo a ordem.
 * @param ctx Contexto de ordem e limites.
 * @param left Primeiro polinômio.
 * @param right Segundo polinômio.
 * @return Polinômio soma quando os limites passam; nullopt sob recusa de limite.
 */
std::optional<Poly> add_poly(Ctx& ctx, const Poly& left, const Poly& right) {
  Poly out;
  out.reserve(left.size() + right.size());
  std::size_t i = 0, j = 0;
  while (i < left.size() && j < right.size()) {
    const int cmp = groebner_compare_exponents(left[i].exp, right[j].exp, ctx.order);
    if (cmp > 0) {
      out.push_back(left[i++]);
    } else if (cmp < 0) {
      out.push_back(right[j++]);
    } else {
      Coeff combined = coeff_add(left[i].coeff, right[j].coeff);
      if (!combined.is_zero()) out.push_back({combined, left[i].exp});
      ++i;
      ++j;
    }
  }
  while (i < left.size()) out.push_back(left[i++]);
  while (j < right.size()) out.push_back(right[j++]);
  if (!ctx.check_poly(out)) return std::nullopt;
  return out;
}

/**
 * @details Subtrai dois polinômios internos negando os coeficientes do segundo.
 * @param ctx Contexto de ordem e limites.
 * @param left Minuendo.
 * @param right Subtraendo.
 * @return Polinômio diferença quando os limites passam; nullopt sob recusa de limite.
 */
std::optional<Poly> sub_poly(Ctx& ctx, const Poly& left, const Poly& right) {
  Poly negated = right;
  for (Term& t : negated) t.coeff = coeff_neg(t.coeff);
  return add_poly(ctx, left, negated);
}

/**
 * @details Multiplica um polinômio interno por um coeficiente e desloca todos os expoentes.
 * @param ctx Contexto de limites.
 * @param poly Polinômio multiplicado.
 * @param coeff Coeficiente aplicado.
 * @param shift Deslocamento de expoentes.
 * @return Polinômio escalado e deslocado; polinômio vazio para entrada vazia ou coeficiente nulo, nullopt em overflow ou limite.
 */
std::optional<Poly> mul_term(Ctx& ctx, const Poly& poly, const Coeff& coeff, const ExpVec& shift) {
  if (poly.empty() || coeff.is_zero()) return Poly{};
  Poly out;
  out.reserve(poly.size());
  for (const Term& t : poly) {
    auto next = exp_add_checked(t.exp, shift);
    if (!next)
      return ctx.fail(GroebnerStatus::Overflow, FailureDetail::ExponentOverflow), std::nullopt;
    out.push_back({coeff_mul(coeff, t.coeff), *next});
  }
  if (!ctx.check_poly(out)) return std::nullopt;
  return out;  // deslocamento preserva a ordem (ordens monomials sao invariantes por translacao)
}

/**
 * @details Multiplica dois polinômios internos termo a termo somando os produtos parciais.
 * @param ctx Contexto de limites.
 * @param left Primeiro fator.
 * @param right Segundo fator.
 * @return Polinômio produto quando os limites passam; nullopt sob recusa de limite.
 */
std::optional<Poly> mul_poly(Ctx& ctx, const Poly& left, const Poly& right) {
  if (left.empty() || right.empty()) return Poly{};
  Poly acc;
  for (const Term& t : left) {
    auto part = mul_term(ctx, right, t.coeff, t.exp);
    if (!part) return std::nullopt;
    auto next_acc = add_poly(ctx, acc, *part);
    if (!next_acc) return std::nullopt;
    acc = *next_acc;
  }
  return acc;
}

/**
 * @details Normaliza um polinômio interno dividindo todos os coeficientes pelo líder.
 * @param ctx Contexto de limites.
 * @param poly Polinômio normalizado.
 * @return Polinômio mônico quando os limites passam; nullopt sob recusa de limite.
 */
std::optional<Poly> monic_poly(Ctx& ctx, const Poly& poly) {
  if (poly.empty()) return Poly{};
  const Coeff inverse = coeff_inv(poly.front().coeff);
  Poly out = poly;
  for (Term& t : out) t.coeff = coeff_mul(t.coeff, inverse);
  if (!ctx.check_poly(out)) return std::nullopt;
  return out;
}

/**
 * @details Testa se dois polinômios internos têm os mesmos termos e coeficientes na ordem dada.
 * @param a Primeiro polinômio.
 * @param b Segundo polinômio.
 * @return true somente quando tamanho, expoentes e coeficientes coincidem.
 */
bool poly_equal(const Poly& a, const Poly& b) {
  if (a.size() != b.size()) return false;
  for (std::size_t i = 0; i < a.size(); ++i)
    if (!exp_equal(a[i].exp, b[i].exp) || !coeff_equal(a[i].coeff, b[i].coeff)) return false;
  return true;
}

/**
 * @details Reduz um polinômio interno pelos divisores pela ordem da lista até o resto normal.
 * @param ctx Contexto de ordem e limites.
 * @param input Polinômio reduzido.
 * @param divisors Divisores usados na redução.
 * @return Resto normal quando os limites passam; nullopt sob recusa de limite ou tempo.
 */
std::optional<Poly> normal_form(Ctx& ctx, const Poly& input, const std::vector<Poly>& divisors) {
  Poly h = input;
  Poly remainder;
  while (!h.empty()) {
    if (!ctx.check_timeout()) return std::nullopt;
    ++ctx.stats.reduction_steps;
    if (ctx.limits.max_reduction_steps >= 0 &&
        ctx.stats.reduction_steps > ctx.limits.max_reduction_steps)
      return ctx.fail(GroebnerStatus::ResourceLimit, FailureDetail::MaxReductionSteps), std::nullopt;
    bool reduced = false;
    for (const Poly& g : divisors) {
      if (g.empty()) continue;
      if (!exp_divides(g.front().exp, h.front().exp)) continue;
      const ExpVec shift = exp_quotient(h.front().exp, g.front().exp);
      const Coeff scale = coeff_div(h.front().coeff, g.front().coeff);
      auto term = mul_term(ctx, g, scale, shift);
      if (!term) return std::nullopt;
      auto next_h = sub_poly(ctx, h, *term);
      if (!next_h) return std::nullopt;
      h = *next_h;
      reduced = true;
      break;
    }
    if (!reduced) {
      auto moved = add_poly(ctx, remainder, Poly{h.front()});
      if (!moved) return std::nullopt;
      remainder = *moved;
      h.erase(h.begin());
    }
  }
  return remainder;
}

/**
 * @details Constrói o S-polinômio de dois polinômios internos pelo MMC dos monômios líderes.
 * @param ctx Contexto de limites.
 * @param p Primeiro polinômio.
 * @param q Segundo polinômio.
 * @return S-polinômio quando os limites passam; nullopt sob recusa de limite.
 */
std::optional<Poly> s_polynomial(Ctx& ctx, const Poly& p, const Poly& q) {
  const ExpVec m = exp_lcm(p.front().exp, q.front().exp);
  auto tp = mul_term(ctx, p, coeff_inv(p.front().coeff), exp_quotient(m, p.front().exp));
  if (!tp) return std::nullopt;
  auto tq = mul_term(ctx, q, coeff_inv(q.front().coeff), exp_quotient(m, q.front().exp));
  if (!tq) return std::nullopt;
  return sub_poly(ctx, *tp, *tq);
}

/**
 * @details Testa se um polinômio interno é uma constante não nula.
 * @param poly Polinômio consultado.
 * @return true somente para um único termo de expoentes nulos e coeficiente não nulo.
 */
bool is_nonzero_constant(const Poly& poly) {
  if (poly.size() != 1) return false;
  for (long long e : poly.front().exp)
    if (e != 0) return false;
  return !poly.front().coeff.is_zero();
}

/**
 * @details Converte um Rational em coeficiente do domínio do contexto.
 * @param ctx Contexto de domínio e limites.
 * @param value Rational convertido.
 * @return Coeff em QQ ou resíduo em GF(p); nullopt com motivo registrado para coeficiente fora do campo ou overflow.
 */
std::optional<Coeff> coeff_from_rational(Ctx& ctx, const Rational& value) {
  if (ctx.domain.kind == GroebnerDomainKind::GF) {
    if (!value.is_integer())
      return ctx.fail(GroebnerStatus::InvalidInput, FailureDetail::CoefficientNotInField), std::nullopt;
    const IntegerDivision div = value.numerator().divmod(Integer{ctx.domain.prime});
    if (!div.remainder.fits_long_long())
      return ctx.fail(GroebnerStatus::Overflow, FailureDetail::CoefficientOverflow), std::nullopt;
    return Coeff::gf_value(div.remainder.to_long_long(), ctx.domain.prime);
  }
  return Coeff::qq(value);
}

/**
 * @details Declara a conversão de uma expressão em polinômio interno.
 * @param ctx Contexto de variáveis, domínio e limites.
 * @param expr Expressão convertida.
 * @param depth Profundidade atual do parsing.
 * @return Polinômio interno quando a forma é aceita; nullopt com o motivo registrado em ctx.
 */
std::optional<Poly> parse_poly(Ctx& ctx, const Expression& expr, int depth);

/**
 * @details Converte uma potência de expoente inteiro não negativo em polinômio interno por exponenciação binária.
 * @param ctx Contexto de domínio e limites.
 * @param base_expr Expressão da base.
 * @param exp_expr Expressão do expoente.
 * @param depth Profundidade atual do parsing.
 * @return Polinômio da potência quando o expoente é inteiro não negativo dentro dos limites; nullopt com o motivo registrado em ctx.
 */
std::optional<Poly> parse_pow(Ctx& ctx, const Expression& base_expr, const Expression& exp_expr,
                              int depth) {
  if (exp_expr.is_null() || exp_expr.type() != identity_of(NumericNodeType::Rational))
    return ctx.fail(GroebnerStatus::InvalidInput, FailureDetail::ExponentNotInteger), std::nullopt;
  const Rational exponent = exp_expr.rational_value();
  if (!exponent.is_integer() || exponent.is_negative())
    return ctx.fail(GroebnerStatus::InvalidInput, FailureDetail::ExponentNotNonnegativeInteger),
           std::nullopt;
  if (!exponent.numerator().fits_long_long())
    return ctx.fail(GroebnerStatus::Overflow, FailureDetail::ExponentOverflow), std::nullopt;
  const long long n = exponent.numerator().to_long_long();
  if (n > 100000)
    return ctx.fail(GroebnerStatus::Overflow, FailureDetail::ExponentTooLarge), std::nullopt;
  auto base = parse_poly(ctx, base_expr, depth + 1);  // base validada mesmo com expoente 0
  if (!base) return std::nullopt;
  if (n == 0) {
    Poly one;
    one.push_back({Coeff::qq(Rational{1}), ExpVec(ctx.vars.size(), 0)});
    if (ctx.domain.kind == GroebnerDomainKind::GF)
      one.front().coeff = Coeff::gf_value(1, ctx.domain.prime);
    return one;
  }
  Poly result;
  result.push_back({Coeff::qq(Rational{1}), ExpVec(ctx.vars.size(), 0)});
  if (ctx.domain.kind == GroebnerDomainKind::GF)
    result.front().coeff = Coeff::gf_value(1, ctx.domain.prime);
  Poly factor = *base;
  long long remaining = n;
  while (remaining > 0) {
    if (!ctx.check_timeout()) return std::nullopt;
    if ((remaining & 1LL) != 0) {
      auto next_result = mul_poly(ctx, result, factor);
      if (!next_result) return std::nullopt;
      result = *next_result;
    }
    remaining >>= 1;
    if (remaining > 0) {
      auto next_factor = mul_poly(ctx, factor, factor);
      if (!next_factor) return std::nullopt;
      factor = *next_factor;
    }
  }
  return result;
}

/**
 * @details Converte uma expressão polinomial em polinômio interno nas variáveis do contexto.
 * @param ctx Contexto de variáveis, domínio e limites.
 * @param expr Expressão convertida.
 * @param depth Profundidade atual do parsing.
 * @return Polinômio interno quando a forma é racional, símbolo declarado, soma, produto ou potência válida; nullopt com o motivo registrado em ctx.
 */
std::optional<Poly> parse_poly(Ctx& ctx, const Expression& expr, int depth) {
  if (expr.is_null())
    return ctx.fail(GroebnerStatus::InvalidInput, FailureDetail::NullExpression), std::nullopt;
  if (depth > 256)
    return ctx.fail(GroebnerStatus::ResourceLimit, FailureDetail::ParseDepth), std::nullopt;
  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expr.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expr.type().subtype)) {
        case NumericNodeType::Rational: {
          auto coeff = coeff_from_rational(ctx, expr.rational_value());
          if (!coeff) return std::nullopt;
          if (coeff->is_zero()) return Poly{};
          Poly out;
          out.push_back({*coeff, ExpVec(ctx.vars.size(), 0)});
          if (!ctx.check_poly(out)) return std::nullopt;
          return out;
        }
        case NumericNodeType::Approximate:
          return ctx.fail(GroebnerStatus::InvalidInput, FailureDetail::NonPolynomialExpression), std::nullopt;
        case NumericNodeType::Complex:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expr.type().subtype)) {
        case AtomicNodeType::Symbol: {
          const Identifier id = expr.symbol_identity();
          for (std::size_t i = 0; i < ctx.var_ids.size(); ++i) {
            if (id == ctx.var_ids[i]) {
              ExpVec exp(ctx.vars.size(), 0);
              exp[i] = 1;
              Coeff coeff = ctx.domain.kind == GroebnerDomainKind::GF
                                ? Coeff::gf_value(1, ctx.domain.prime)
                                : Coeff::qq(Rational{1});
              return Poly{{coeff, exp}};
            }
          }
          return ctx.fail(GroebnerStatus::InvalidInput, FailureDetail::UndeclaredVariable), std::nullopt;
        }
        case AtomicNodeType::Constant:
          return ctx.fail(GroebnerStatus::InvalidInput, FailureDetail::NonPolynomialExpression), std::nullopt;
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expr.type().subtype)) {
        case AlgebraicNodeType::Add: {
          Poly acc;
          for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expr); ++ast_arg_i) {
            auto part = parse_poly(ctx, ast_arg_at(expr, ast_arg_i), depth + 1);
            if (!part) return std::nullopt;
            auto next_acc = add_poly(ctx, acc, *part);
            if (!next_acc) return std::nullopt;
            acc = *next_acc;
          }
          return acc;
        }
        case AlgebraicNodeType::Mul: {
          Poly acc;
          acc.push_back({ctx.domain.kind == GroebnerDomainKind::GF
                             ? Coeff::gf_value(1, ctx.domain.prime)
                             : Coeff::qq(Rational{1}),
                         ExpVec(ctx.vars.size(), 0)});
          for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expr); ++ast_arg_i) {
            auto part = parse_poly(ctx, ast_arg_at(expr, ast_arg_i), depth + 1);
            if (!part) return std::nullopt;
            auto next_acc = mul_poly(ctx, acc, *part);
            if (!next_acc) return std::nullopt;
            acc = *next_acc;
          }
          return acc;
        }
        case AlgebraicNodeType::Pow: {
          if (ast_arg_count(expr) != 2)
            return ctx.fail(GroebnerStatus::InvalidInput, FailureDetail::MalformedPow), std::nullopt;
          return parse_pow(ctx, ast_arg_at(expr, 0), ast_arg_at(expr, 1), depth);
        }
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expr.type().subtype)) {
        case FunctionalNodeType::Fn:
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expr.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(expr.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(expr.type().subtype)) {
        case CalculusNodeType::Derivative:
        case CalculusNodeType::Integral:
        case CalculusNodeType::Limit:
        case CalculusNodeType::Sum:
        case CalculusNodeType::Product:
        case CalculusNodeType::Series:
        case CalculusNodeType::Count: break;
      }
      break;
    case NodeFamily::LinearAlgebra:
      switch (static_cast<LinearAlgebraNodeType>(expr.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(expr.type().subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  return ctx.fail(GroebnerStatus::InvalidInput, FailureDetail::NonPolynomialExpression), std::nullopt;
}

/**
 * @details Converte um gerador em polinômio interno interpretando igualdade como diferença dos lados.
 * @param ctx Contexto de variáveis, domínio e limites.
 * @param generator Gerador a converter.
 * @return Polinômio do gerador ou da diferença lhs − rhs quando a forma é aceita; nullopt com o motivo registrado em ctx.
 */
std::optional<Poly> parse_generator(Ctx& ctx, const Expression& generator) {
  if (!generator.is_null() && relation_kind_of(generator) == RelationKind::Equal) {
    if (ast_arg_count(generator) != 2)
      return ctx.fail(GroebnerStatus::InvalidInput, FailureDetail::MalformedEquation), std::nullopt;
    auto lhs = parse_poly(ctx, ast_arg_at(generator, 0), 0);
    if (!lhs) return std::nullopt;
    auto rhs = parse_poly(ctx, ast_arg_at(generator, 1), 0);
    if (!rhs) return std::nullopt;
    return sub_poly(ctx, *lhs, *rhs);
  }
  return parse_poly(ctx, generator, 0);
}

/**
 * @details Renderiza um coeficiente interno como expressão.
 * @param coeff Coeficiente renderizado.
 * @return Número do resíduo em GF(p), número inteiro ou racional em QQ.
 */
Expression coeff_to_expression(const Coeff& coeff) {
  if (coeff.gf) return number(coeff.mod);
  if (coeff.rat.is_integer()) return number(coeff.rat.numerator());
  return rational(coeff.rat.numerator(), coeff.rat.denominator());
}

/**
 * @details Renderiza um termo interno como expressão usando as variáveis do contexto.
 * @param ctx Contexto com as variáveis.
 * @param term Termo renderizado.
 * @return Constante, variável, potência ou produto coeficiente vezes variáveis.
 */
Expression render_term(const Ctx& ctx, const Term& term) {
  bool constant = true;
  for (long long e : term.exp)
    if (e != 0) constant = false;
  if (constant) return coeff_to_expression(term.coeff);
  std::vector<Expression> factors;
  if (!coeff_equal(term.coeff, Coeff::qq(Rational{1})) &&
      !(term.coeff.gf && term.coeff.mod == 1))
    factors.push_back(coeff_to_expression(term.coeff));
  for (std::size_t i = 0; i < term.exp.size(); ++i)
    if (term.exp[i] != 0)
      factors.push_back(term.exp[i] == 1 ? ctx.vars[i]
                                         : make_pow(ctx.vars[i], number(term.exp[i])));
  if (factors.size() == 1) return factors.front();
  return make_mul(factors);
}

/**
 * @details Renderiza um polinômio interno como soma de seus termos.
 * @param ctx Contexto com as variáveis.
 * @param poly Polinômio renderizado.
 * @return Expressão renderizada; número 0 para polinômio vazio.
 */
Expression render_poly(const Ctx& ctx, const Poly& poly) {
  if (poly.empty()) return number(0);
  if (poly.size() == 1) return render_term(ctx, poly.front());
  std::vector<Expression> terms;
  for (const Term& t : poly) terms.push_back(render_term(ctx, t));
  return make_add(terms);
}

/**
 * @details Decide se um polinômio mônico deve ser acrescentado à base, descartando duplicatas exatas.
 * @param ctx Contexto de limites.
 * @param basis Base atual, apenas consultada.
 * @param poly Polinômio candidato.
 * @return Resultado com ok() false somente ao falhar a monicização ou ao estourar
 *         max_basis_elements (motivo registrado em ctx); duplicate indica candidato já
 *         presente (ok, sem acréscimo); caso contrário poly é o polinômio mônico a acrescentar.
 */
struct BasisAppendResult {
  bool succeeded = false;
  bool duplicate = false;
  Poly poly;
  bool ok() const { return succeeded; }
};

BasisAppendResult append_basis_candidate(Ctx& ctx, const std::vector<Poly>& basis,
                                         const Poly& poly) {
  auto monic = monic_poly(ctx, poly);
  if (!monic) return {};
  for (const Poly& existing : basis)
    if (poly_equal(existing, *monic)) return {true, true, {}};  // duplicata exata: sem novo par
  if (ctx.limits.max_basis_elements >= 0 &&
      static_cast<long long>(basis.size()) >= ctx.limits.max_basis_elements) {
    ctx.fail(GroebnerStatus::ResourceLimit, FailureDetail::MaxBasisElements);
    return {};
  }
  BasisAppendResult result;
  result.succeeded = true;
  result.poly = std::move(*monic);
  return result;
}

// Devolve {status, basis} em polys internos; status != Ok => basis vazia.
struct BasisOutcome {
  GroebnerStatus status = GroebnerStatus::InternalError;
  FailureDetail reason_ = FailureDetail::None;
  std::vector<Poly> basis;
};

/**
 * @details Computa a base de Groebner reduzida mônica dos polinômios internos dados pelo algoritmo de Buchberger.
 * @param ctx Contexto de ordem, domínio e limites.
 * @param inputs Polinômios de entrada.
 * @return BasisOutcome com a base quando o cálculo conclui dentro dos limites; status de erro e basis vazia em caso contrário.
 */
BasisOutcome compute_basis(Ctx& ctx, const std::vector<Poly>& inputs) {
  BasisOutcome outcome;
  std::vector<Poly> basis;
  for (const Poly& input : inputs) {
    if (!ctx.check_timeout()) {
      outcome.status = ctx.error;
      return outcome;
    }
    if (input.empty()) continue;
    auto reduced = normal_form(ctx, input, basis);
    if (!reduced) {
      outcome.status = ctx.error;
      return outcome;
    }
    if (reduced->empty()) continue;
    if (is_nonzero_constant(*reduced)) {
      Poly one;
      one.push_back({ctx.domain.kind == GroebnerDomainKind::GF
                         ? Coeff::gf_value(1, ctx.domain.prime)
                         : Coeff::qq(Rational{1}),
                     ExpVec(ctx.vars.size(), 0)});
      outcome.status = GroebnerStatus::Ok;
      outcome.basis = {one};
      return outcome;
    }
    auto append = append_basis_candidate(ctx, basis, *reduced);
    if (!append.ok()) {
      outcome.status = ctx.error;
      return outcome;
    }
    if (!append.duplicate) basis.push_back(std::move(append.poly));
  }
  std::size_t j = 1;
  while (j < basis.size()) {
    if (!ctx.check_timeout()) {
      outcome.status = ctx.error;
      return outcome;
    }
    for (std::size_t i = 0; i < j; ++i) {
      ++ctx.stats.pairs_processed;
      if (ctx.limits.max_pairs_processed >= 0 &&
          ctx.stats.pairs_processed > ctx.limits.max_pairs_processed) {
        ctx.fail(GroebnerStatus::ResourceLimit, FailureDetail::MaxPairsProcessed);
        outcome.status = ctx.error;
        return outcome;
      }
      if (ctx.limits.product_criterion &&
          monomials_coprime(basis[i].front().exp, basis[j].front().exp)) {
        ++ctx.stats.pairs_skipped;
        continue;
      }
      auto s = s_polynomial(ctx, basis[i], basis[j]);
      if (!s) {
        outcome.status = ctx.error;
        return outcome;
      }
      auto reduced = normal_form(ctx, *s, basis);
      if (!reduced) {
        outcome.status = ctx.error;
        return outcome;
      }
      if (reduced->empty()) continue;
      if (is_nonzero_constant(*reduced)) {
        Poly one;
        one.push_back({ctx.domain.kind == GroebnerDomainKind::GF
                           ? Coeff::gf_value(1, ctx.domain.prime)
                           : Coeff::qq(Rational{1}),
                       ExpVec(ctx.vars.size(), 0)});
        outcome.status = GroebnerStatus::Ok;
        outcome.basis = {one};
        return outcome;
      }
      auto append = append_basis_candidate(ctx, basis, *reduced);
      if (!append.ok()) {
        outcome.status = ctx.error;
        return outcome;
      }
      if (!append.duplicate) basis.push_back(std::move(append.poly));
    }
    ++j;
  }
  // Base reduzida (secao 7).
  std::vector<Poly> monics;
  for (const Poly& g : basis) {
    auto m = monic_poly(ctx, g);
    if (!m) {
      outcome.status = ctx.error;
      return outcome;
    }
    if (!m->empty()) monics.push_back(*m);
  }
  if (!monics.empty() && is_nonzero_constant(monics.front())) {
    outcome.status = GroebnerStatus::Ok;
    outcome.basis = {monics.front()};
    return outcome;
  }
  std::stable_sort(monics.begin(), monics.end(), [&](const Poly& a, const Poly& b) {
    return groebner_compare_exponents(a.front().exp, b.front().exp, ctx.order) < 0;
  });
  std::vector<Poly> minimal;
  for (const Poly& g : monics) {
    bool divisible = false;
    for (const Poly& h : minimal)
      if (exp_divides(h.front().exp, g.front().exp)) {
        divisible = true;
        break;
      }
    if (!divisible) minimal.push_back(g);
  }
  std::vector<Poly> reduced_basis;
  for (std::size_t i = 0; i < minimal.size(); ++i) {
    std::vector<Poly> others;
    for (std::size_t k = 0; k < minimal.size(); ++k)
      if (k != i) others.push_back(minimal[k]);
    auto reduced = normal_form(ctx, minimal[i], others);
    if (!reduced || reduced->empty()) {
      outcome.status = GroebnerStatus::InternalError;
      outcome.reason_ = FailureDetail::ReducedBasisEmpty;
      return outcome;
    }
    auto m = monic_poly(ctx, *reduced);
    if (!m) {
      outcome.status = ctx.error;
      return outcome;
    }
    reduced_basis.push_back(*m);
  }
  std::stable_sort(reduced_basis.begin(), reduced_basis.end(), [&](const Poly& a, const Poly& b) {
    return groebner_compare_exponents(a.front().exp, b.front().exp, ctx.order) > 0;
  });
  outcome.status = GroebnerStatus::Ok;
  outcome.basis = std::move(reduced_basis);
  return outcome;
}

/**
 * @details Valida o domínio de coeficientes de um cálculo de Groebner.
 * @param domain Domínio validado.
 * @param status Destino do status de erro.
 * @param reason Destino do motivo nomeado.
 * @return true para QQ ou GF(p) com p primo; false com InvalidInput "non_prime_modulus" caso contrário.
 */
std::optional<FailureDetail> validate_domain(const GroebnerDomain& domain) {
  if (domain.kind == GroebnerDomainKind::GF &&
      (domain.prime <= 1 || !groebner_is_prime(domain.prime)))
    return FailureDetail::NonPrimeModulus;
  return std::nullopt;   // nullopt = domínio válido
}

/** @details Variáveis validadas de um cálculo de Groebner, com seus identificadores. */
struct SymbolVars {
  std::vector<Expression> vars;
  std::vector<Identifier> var_ids;
};

/**
 * @details Valida as variáveis simbólicas distintas de um cálculo de Groebner.
 * @param vars Variáveis a validar.
 * @param ctx Contexto, usado somente para registrar o motivo em caso de recusa.
 * @return SymbolVars validadas; nullopt com o motivo registrado em ctx caso contrário.
 */
std::optional<SymbolVars> validate_symbol_vars(const std::vector<Expression>& vars, Ctx& ctx) {
  SymbolVars validated;
  validated.vars = vars;
  for (const Expression& v : vars) {
    if (v.is_null() || v.type() != identity_of(AtomicNodeType::Symbol)) {
      ctx.fail(GroebnerStatus::InvalidInput, FailureDetail::VariableNotSymbol);
      return std::nullopt;
    }
    const Identifier id = v.symbol_identity();
    for (const Identifier& seen : validated.var_ids)
      if (id == seen) {
        ctx.fail(GroebnerStatus::InvalidInput, FailureDetail::DuplicateVariable);
        return std::nullopt;
      }
    validated.var_ids.push_back(id);
  }
  return validated;
}

/**
 * @details Constrói o contexto interno de um cálculo de Groebner a partir de ordem, domínio e limites.
 * @param order Ordem monomial.
 * @param domain Corpo de coeficientes.
 * @param limits Limites de recursos.
 * @return Ctx inicializado com a ordem, o domínio e os limites indicados.
 */
Ctx make_ctx(const std::vector<Expression>& /*vars*/, GroebnerOrder order,
             const GroebnerDomain& domain, const GroebnerLimits& limits) {
  Ctx ctx;
  ctx.order = order;
  ctx.domain = domain;
  ctx.limits = limits;
  return ctx;
}

/**
 * @details Executa o cálculo de base sobre polinômios já convertidos e renderiza o resultado.
 * @param ctx Contexto do cálculo.
 * @param inputs Polinômios de entrada convertidos.
 * @return GroebnerResult com a base renderizada em status Ok ou o status de erro sem basis.
 */
GroebnerResult run_with_parsed(Ctx& ctx, const std::vector<Poly>& inputs) {
  GroebnerResult result;
  result.stats = ctx.stats;
  BasisOutcome outcome = compute_basis(ctx, inputs);
  result.stats = ctx.stats;
  if (outcome.status != GroebnerStatus::Ok) {
    result.status = outcome.status;
    result.reason = ctx.reason != FailureDetail::None ? ctx.reason : outcome.reason_;
    return result;
  }
  for (const Poly& g : outcome.basis) result.basis.push_back(render_poly(ctx, g));
  result.status = GroebnerStatus::Ok;
  return result;
}

}  // namespace

/**
 * @details Devolve o nome estável da ordem monomial indicada.
 * @param order Ordem monomial.
 * @return Nome ASCII da ordem, ou "unknown".
 */

/**
 * @details Constrói o domínio de coeficientes sobre os racionais.
 * @return GroebnerDomain com kind QQ.
 */
GroebnerDomain groebner_qq() { return GroebnerDomain{}; }

/**
 * @details Constrói o domínio de coeficientes sobre o corpo finito de característica indicada.
 * @param prime Característica do corpo finito.
 * @return GroebnerDomain com kind GF e a característica indicada.
 * @note A primalidade é validada no cálculo, não nesta construção.
 */
GroebnerDomain groebner_gf(long long prime) {
  GroebnerDomain domain;
  domain.kind = GroebnerDomainKind::GF;
  domain.prime = prime;
  return domain;
}

/**
 * @details Testa se um valor inteiro é primo.
 * @param value Inteiro testado.
 * @return true somente para primos; false para valores menores que 2 ou compostos.
 */
bool groebner_is_prime(long long value) {
  if (value < 2) return false;
  if (value % 2 == 0) return value == 2;
  for (long long d = 3; d <= value / d; d += 2)
    if (value % d == 0) return false;
  return true;
}

/**
 * @details Devolve o nome estável do status de um cálculo de Groebner.
 * @param status Status cuja designação é solicitada.
 * @return Nome ASCII do status, ou "unknown".
 */

/**
 * @details Computa a base reduzida de Groebner de um conjunto de geradores.
 * @param generators Geradores do ideal.
 * @param vars Variáveis do anel, em ordem.
 * @param order Ordem monomial.
 * @param domain Corpo de coeficientes.
 * @param limits Limites de recursos.
 * @return GroebnerResult com a base em status Ok ou o status de erro sem basis.
 */
GroebnerResult groebner(const std::vector<Expression>& generators,
                        const std::vector<Expression>& vars, GroebnerOrder order,
                        GroebnerDomain domain, const GroebnerLimits& limits) {
  if (const auto domain_refusal = validate_domain(domain)) {
    GroebnerResult result;
    result.status = GroebnerStatus::InvalidInput;
    result.reason = *domain_refusal;
    return result;
  }
  Ctx ctx = make_ctx(vars, order, domain, limits);
  auto validated_vars = validate_symbol_vars(vars, ctx);
  if (!validated_vars) {
    GroebnerResult result;
    result.status = ctx.error;
    result.reason = ctx.reason;
    return result;
  }
  ctx.vars = validated_vars->vars;
  ctx.var_ids = validated_vars->var_ids;
  std::vector<Poly> inputs;
  for (const Expression& generator : generators) {
    auto parsed = parse_generator(ctx, generator);
    if (!parsed) {
      GroebnerResult result;
      result.status = ctx.error;
      result.reason = ctx.reason;
      result.stats = ctx.stats;
      return result;
    }
    inputs.push_back(*parsed);
  }
  return run_with_parsed(ctx, inputs);
}

/**
 * @details Calcula o resto normal de um polinômio pela lista de divisores.
 * @param f Polinômio reduzido.
 * @param divisors Divisores usados na redução.
 * @param vars Variáveis do anel, em ordem.
 * @param order Ordem monomial.
 * @param domain Corpo de coeficientes.
 * @param limits Limites de recursos.
 * @return GroebnerReductionResult com o resto válido somente em status Ok.
 */
GroebnerReductionResult polynomial_reduce(const Expression& f,
                                          const std::vector<Expression>& divisors,
                                          const std::vector<Expression>& vars, GroebnerOrder order,
                                          GroebnerDomain domain, const GroebnerLimits& limits) {
  GroebnerReductionResult result;
  if (const auto domain_refusal = validate_domain(domain)) {
    result.status = GroebnerStatus::InvalidInput;
    result.reason = *domain_refusal;
    return result;
  }
  Ctx ctx = make_ctx(vars, order, domain, limits);
  auto validated_vars = validate_symbol_vars(vars, ctx);
  if (!validated_vars) {
    result.status = ctx.error;
    result.reason = ctx.reason;
    return result;
  }
  ctx.vars = validated_vars->vars;
  ctx.var_ids = validated_vars->var_ids;
  auto input = parse_poly(ctx, f, 0);
  if (!input) {
    result.status = ctx.error;
    result.reason = ctx.reason;
    return result;
  }
  std::vector<Poly> divisor_polys;
  for (const Expression& divisor : divisors) {
    auto parsed = parse_generator(ctx, divisor);
    if (!parsed) {
      result.status = ctx.error;
      result.reason = ctx.reason;
      return result;
    }
    divisor_polys.push_back(*parsed);
  }
  auto remainder = normal_form(ctx, *input, divisor_polys);
  if (!remainder) {
    result.status = ctx.error;
    result.reason = ctx.reason;
    return result;
  }
  result.status = GroebnerStatus::Ok;
  result.remainder = render_poly(ctx, *remainder);
  result.reduction_steps = ctx.stats.reduction_steps;
  return result;
}

/**
 * @details Testa se um conjunto é base de Groebner pelo critério de Buchberger.
 * @param basis Candidato a base.
 * @param vars Variáveis do anel, em ordem.
 * @param order Ordem monomial.
 * @param domain Corpo de coeficientes.
 * @param limits Limites de recursos.
 * @return true somente quando todos os S-polinômios têm resto zero; false para entrada inválida ou erro de limite.
 */
bool is_groebner(const std::vector<Expression>& basis, const std::vector<Expression>& vars,
                 GroebnerOrder order, GroebnerDomain domain, const GroebnerLimits& limits) {
  if (validate_domain(domain)) return false;   // recusa nomeada: non_prime_modulus
  Ctx ctx = make_ctx(vars, order, domain, limits);
  auto validated_vars = validate_symbol_vars(vars, ctx);
  if (!validated_vars) return false;
  ctx.vars = validated_vars->vars;
  ctx.var_ids = validated_vars->var_ids;
  std::vector<Poly> polys;
  for (const Expression& g : basis) {
    auto parsed = parse_generator(ctx, g);
    if (!parsed || parsed->empty()) return false;
    polys.push_back(*parsed);
  }
  for (std::size_t i = 0; i < polys.size(); ++i)
    for (std::size_t j = i + 1; j < polys.size(); ++j) {
      auto s = s_polynomial(ctx, polys[i], polys[j]);
      if (!s) return false;
      auto remainder = normal_form(ctx, *s, polys);
      if (!remainder || !remainder->empty()) return false;
    }
  return true;
}

/**
 * @details Testa se um polinômio pertence ao ideal pelo resto normal pela base.
 * @param basis Base de Groebner.
 * @param f Polinômio testado.
 * @param vars Variáveis do anel, em ordem.
 * @param order Ordem monomial.
 * @param domain Corpo de coeficientes.
 * @param limits Limites de recursos.
 * @return true somente quando o resto normal de f é igual ao resto de zero.
 */
bool ideal_contains(const std::vector<Expression>& basis, const Expression& f,
                    const std::vector<Expression>& vars, GroebnerOrder order,
                    GroebnerDomain domain, const GroebnerLimits& limits) {
  GroebnerReductionResult reduction = polynomial_reduce(f, basis, vars, order, domain, limits);
  if (!reduction.ok()) return false;
  auto zero = polynomial_reduce(number(0), basis, vars, order, domain, limits);
  return zero.ok() && expr_equal(reduction.remainder, zero.remainder);
}

/**
 * @details Elimina variáveis calculando a base LEX sem as variáveis eliminadas.
 * @param generators Geradores do ideal.
 * @param vars Variáveis do anel, em ordem.
 * @param eliminated Variáveis eliminadas.
 * @param domain Corpo de coeficientes.
 * @param limits Limites de recursos.
 * @return GroebnerResult com a base de eliminação em status Ok ou o status de erro.
 */
GroebnerResult eliminate(const std::vector<Expression>& generators,
                         const std::vector<Expression>& vars,
                         const std::vector<Expression>& eliminated, GroebnerDomain domain,
                         const GroebnerLimits& limits) {
  if (const auto domain_refusal = validate_domain(domain)) {
    GroebnerResult result;
    result.status = GroebnerStatus::InvalidInput;
    result.reason = *domain_refusal;
    return result;
  }
  // Reordena: eliminadas primeiro (na ordem dada), restantes na ordem original.
  std::vector<Expression> reordered;
  for (const Expression& e : eliminated) {
    bool found = false;
    for (const Expression& v : vars)
      if (!v.is_null() && !e.is_null() && v.type() == identity_of(AtomicNodeType::Symbol) &&
          e.type() == identity_of(AtomicNodeType::Symbol) && e.symbol_identity() == v.symbol_identity()) {
        found = true;
        break;
      }
    if (!found) {
      GroebnerResult result;
      result.status = GroebnerStatus::InvalidInput;
      result.reason = FailureDetail::EliminatedVariableNotDeclared;
      return result;
    }
    reordered.push_back(e);
  }
  for (const Expression& v : vars) {
    bool is_eliminated = false;
    for (const Expression& e : eliminated)
      if (!v.is_null() && !e.is_null() && e.type() == identity_of(AtomicNodeType::Symbol) &&
          e.symbol_identity() == v.symbol_identity()) {
        is_eliminated = true;
        break;
      }
    if (!is_eliminated) reordered.push_back(v);
  }
  Ctx ctx = make_ctx(reordered, GroebnerOrder::Lex, domain, limits);
  auto validated_vars = validate_symbol_vars(reordered, ctx);
  if (!validated_vars) {
    GroebnerResult result;
    result.status = ctx.error;
    result.reason = ctx.reason;
    return result;
  }
  ctx.vars = validated_vars->vars;
  ctx.var_ids = validated_vars->var_ids;
  std::vector<Poly> inputs;
  for (const Expression& generator : generators) {
    auto parsed = parse_generator(ctx, generator);
    if (!parsed) {
      GroebnerResult result;
      result.status = ctx.error;
      result.reason = ctx.reason;
      result.stats = ctx.stats;
      return result;
    }
    inputs.push_back(*parsed);
  }
  GroebnerResult full = run_with_parsed(ctx, inputs);
  if (!full.ok()) return full;
  // Filtra os polinomios internos sem variavel eliminada (primeiras k coordenadas).
  // Recomputa a partir da base renderizada seria perda de informacao: refaz a filtragem
  // sobre polys internos recalculando via parse da base (mesmo anel reordenado).
  std::vector<Expression> kept;
  for (const Expression& g : full.basis) {
    auto parsed = parse_poly(ctx, g, 0);
    if (!parsed) {
      GroebnerResult result;
      result.status = ctx.error;
      result.reason = ctx.reason;
      return result;
    }
    bool uses_eliminated = false;
    for (const Term& t : *parsed)
      for (std::size_t k = 0; k < eliminated.size() && k < t.exp.size(); ++k)
        if (t.exp[k] != 0) uses_eliminated = true;
    if (!uses_eliminated) kept.push_back(g);
  }
  GroebnerResult result;
  result.status = GroebnerStatus::Ok;
  result.basis = kept;
  result.stats = ctx.stats;
  return result;
}

/**
 * @details Compara dois vetores de expoentes segundo uma ordem monomial.
 * @param a Vetor de expoentes comparado.
 * @param b Vetor de expoentes de referência.
 * @param order Ordem monomial.
 * @return Positivo quando a é maior que b, negativo quando menor e zero quando iguais.
 * @note Pré-condição: a e b têm o mesmo tamanho.
 */
int groebner_compare_exponents(const std::vector<long long>& a, const std::vector<long long>& b,
                               GroebnerOrder order) {
  // REVIEW(contract)[LIKELY]: groebner_compare_exponents with different-sized vectors -> 0 (equal); expected a guard/refusal (the header states a same-size precondition, but a public caller passing mismatched monomials gets a misleading equality).
  if (a.size() != b.size() || a == b) return 0;
  if (order == GroebnerOrder::Grlex || order == GroebnerOrder::Grevlex) {
    long long sum_a = 0, sum_b = 0;
    for (long long e : a) sum_a += e;
    for (long long e : b) sum_b += e;
    if (sum_a != sum_b) return sum_a > sum_b ? 1 : -1;
  }
  if (order == GroebnerOrder::Lex || order == GroebnerOrder::Grlex) {
    for (std::size_t i = 0; i < a.size(); ++i)
      if (a[i] != b[i]) return a[i] > b[i] ? 1 : -1;
  } else {
    for (std::size_t i = a.size(); i-- > 0;)
      if (a[i] != b[i]) return a[i] < b[i] ? 1 : -1;
  }
  return 0;
}

/**
 * @details Testa se um monômio de expoentes divide outro.
 * @param a Vetor de expoentes do dividendo.
 * @param b Vetor de expoentes do dividendo dividido.
 * @return true somente quando os tamanhos coincidem e cada componente de a é menor ou igual à de b.
 */
bool monomial_divides(const std::vector<long long>& a, const std::vector<long long>& b) {
  if (a.size() != b.size()) return false;
  return exp_divides(a, b);
}

/**
 * @details Calcula o quociente de dois monômios dados por vetores de expoentes.
 * @param b Vetor de expoentes do dividendo.
 * @param a Vetor de expoentes do divisor.
 * @return Vetor de expoentes de b/a quando a divide b; nullopt caso contrário.
 */
std::optional<std::vector<long long>> monomial_quotient(const std::vector<long long>& b,
                                                        const std::vector<long long>& a) {
  if (!monomial_divides(a, b)) return std::nullopt;
  return exp_quotient(b, a);
}

/**
 * @details Calcula o mínimo múltiplo comum de dois monômios por vetores de expoentes.
 * @param a Primeiro vetor de expoentes.
 * @param b Segundo vetor de expoentes.
 * @return Vetor com o máximo componente a componente; vetor vazio para tamanhos distintos.
 */
std::vector<long long> monomial_lcm(const std::vector<long long>& a, const std::vector<long long>& b) {
  if (a.size() != b.size()) return {};
  return exp_lcm(a, b);
}

/**
 * @details Testa se dois monômios por vetores de expoentes são coprimos.
 * @param a Primeiro vetor de expoentes.
 * @param b Segundo vetor de expoentes.
 * @return true quando nenhum expoente correspondente é positivo nos dois monômios.
 */
bool monomials_coprime(const std::vector<long long>& a, const std::vector<long long>& b) {
  if (a.size() != b.size()) return false;
  for (std::size_t i = 0; i < a.size(); ++i)
    if (std::min(a[i], b[i]) != 0) return false;
  return true;
}

/**
 * @details Normaliza um polinômio dividindo pelo coeficiente líder.
 * @param f Polinômio normalizado.
 * @param vars Variáveis do anel, em ordem.
 * @param domain Corpo de coeficientes.
 * @return GroebnerExpressionResult com f mônico; polinômio zero devolve zero.
 */
GroebnerExpressionResult groebner_monic(const Expression& f, const std::vector<Expression>& vars,
                                        GroebnerDomain domain) {
  GroebnerExpressionResult result;
  if (const auto domain_refusal = validate_domain(domain)) {
    result.status = GroebnerStatus::InvalidInput;
    result.reason = *domain_refusal;
    return result;
  }
  Ctx ctx = make_ctx(vars, GroebnerOrder::Lex, domain, GroebnerLimits{});
  auto validated_vars = validate_symbol_vars(vars, ctx);
  if (!validated_vars) {
    result.status = ctx.error;
    result.reason = ctx.reason;
    return result;
  }
  ctx.vars = validated_vars->vars;
  ctx.var_ids = validated_vars->var_ids;
  auto parsed = parse_poly(ctx, f, 0);
  if (!parsed) {
    result.status = ctx.error;
    result.reason = ctx.reason;
    return result;
  }
  auto monic = monic_poly(ctx, *parsed);
  if (!monic) {
    result.status = ctx.error;
    result.reason = ctx.reason;
    return result;
  }
  result.status = GroebnerStatus::Ok;
  result.expression = render_poly(ctx, *monic);
  return result;
}

/**
 * @details Calcula o S-polinômio de dois polinômios.
 * @param p Primeiro polinômio.
 * @param q Segundo polinômio.
 * @param vars Variáveis do anel, em ordem.
 * @param order Ordem monomial.
 * @param domain Corpo de coeficientes.
 * @return GroebnerExpressionResult com o S-polinômio; p ou q zero devolve InvalidInput.
 */
GroebnerExpressionResult groebner_s_polynomial(const Expression& p, const Expression& q,
                                               const std::vector<Expression>& vars,
                                               GroebnerOrder order, GroebnerDomain domain) {
  GroebnerExpressionResult result;
  if (const auto domain_refusal = validate_domain(domain)) {
    result.status = GroebnerStatus::InvalidInput;
    result.reason = *domain_refusal;
    return result;
  }
  Ctx ctx = make_ctx(vars, order, domain, GroebnerLimits{});
  auto validated_vars = validate_symbol_vars(vars, ctx);
  if (!validated_vars) {
    result.status = ctx.error;
    result.reason = ctx.reason;
    return result;
  }
  ctx.vars = validated_vars->vars;
  ctx.var_ids = validated_vars->var_ids;
  auto parsed_p = parse_poly(ctx, p, 0);
  if (!parsed_p) {
    result.status = ctx.error;
    result.reason = ctx.reason;
    return result;
  }
  auto parsed_q = parse_poly(ctx, q, 0);
  if (!parsed_q) {
    result.status = ctx.error;
    result.reason = ctx.reason;
    return result;
  }
  if (parsed_p->empty() || parsed_q->empty()) {
    result.status = GroebnerStatus::InvalidInput;
    result.reason = FailureDetail::ZeroPolynomialInSPolynomial;
    return result;
  }
  auto s = s_polynomial(ctx, *parsed_p, *parsed_q);
  if (!s) {
    result.status = ctx.error;
    result.reason = ctx.reason;
    return result;
  }
  result.status = GroebnerStatus::Ok;
  result.expression = render_poly(ctx, *s);
  return result;
}

/**
 * @details Devolve o nome estável do veredito de verificação de base de Groebner.
 * @param verdict Veredito cuja designação é solicitada.
 * @return Nome ASCII do veredito, ou "unknown".
 */

/**
 * @details Verifica independentemente se um candidato é a base reduzida de Groebner dos geradores.
 * @param generators Geradores do ideal.
 * @param candidate Candidato a base.
 * @param vars Variáveis do anel, em ordem.
 * @param order Ordem monomial.
 * @param domain Corpo de coeficientes.
 * @param limits Limites de recursos.
 * @return GroebnerVerificationResult com o veredito da verificação.
 */
GroebnerVerificationResult groebner_verify(const std::vector<Expression>& generators,
                                           const std::vector<Expression>& candidate,
                                           const std::vector<Expression>& vars, GroebnerOrder order,
                                           GroebnerDomain domain, const GroebnerLimits& limits) {
  GroebnerVerificationResult result;
  if (const auto domain_refusal = validate_domain(domain)) {
    result.verdict = GroebnerVerification::InvalidInput;
    result.reason = *domain_refusal;
    return result;
  }
  Ctx ctx = make_ctx(vars, order, domain, limits);
  auto validated_vars = validate_symbol_vars(vars, ctx);
  if (!validated_vars) {
    result.verdict = GroebnerVerification::InvalidInput;
    result.reason = ctx.reason;
    return result;
  }
  ctx.vars = validated_vars->vars;
  ctx.var_ids = validated_vars->var_ids;
  std::vector<Poly> input_polys;
  for (const Expression& generator : generators) {
    auto parsed = parse_generator(ctx, generator);
    if (!parsed) {
      result.verdict = ctx.error == GroebnerStatus::ResourceLimit
                           ? GroebnerVerification::ResourceLimit
                           : ctx.error == GroebnerStatus::Overflow
                               ? GroebnerVerification::Overflow
                               : ctx.error == GroebnerStatus::Unsupported
                                   ? GroebnerVerification::Unsupported
                                   : GroebnerVerification::InvalidInput;
      result.reason = ctx.reason;
      return result;
    }
    input_polys.push_back(*parsed);
  }
  std::vector<Poly> candidate_polys;
  for (const Expression& g : candidate) {
    auto parsed = parse_generator(ctx, g);
    if (!parsed) {
      result.verdict = GroebnerVerification::InvalidInput;
      result.reason = ctx.reason;
      return result;
    }
    if (parsed->empty()) {
      result.verdict = GroebnerVerification::ZeroPolynomial;
      result.reason = FailureDetail::CandidateContainsZero;
      return result;
    }
    candidate_polys.push_back(*parsed);
  }
  for (const Poly& g : candidate_polys) {
    if (!coeff_equal(g.front().coeff, Coeff::qq(Rational{1})) &&
        !(g.front().coeff.gf && g.front().coeff.mod == 1)) {
      result.verdict = GroebnerVerification::NotMonic;
      result.reason = FailureDetail::CandidateNotMonic;
      return result;
    }
  }
  for (std::size_t i = 0; i < candidate_polys.size(); ++i)
    for (std::size_t j = 0; j < candidate_polys.size(); ++j) {
      if (i == j) continue;
      for (const Term& t : candidate_polys[i])
        if (exp_divides(candidate_polys[j].front().exp, t.exp)) {
          result.verdict = GroebnerVerification::NotReduced;
          result.reason = FailureDetail::TermDivisibleByOtherLeading;
          return result;
        }
    }
  for (const Poly& input : input_polys) {
    auto remainder = normal_form(ctx, input, candidate_polys);
    if (!remainder) {
      result.verdict = GroebnerVerification::ResourceLimit;
      result.reason = ctx.reason;
      return result;
    }
    if (!remainder->empty()) {
      result.verdict = GroebnerVerification::GeneratorNotInIdeal;
      result.reason = FailureDetail::GeneratorRemainderNonzero;
      return result;
    }
  }
  for (std::size_t i = 0; i < candidate_polys.size(); ++i)
    for (std::size_t j = i + 1; j < candidate_polys.size(); ++j) {
      auto s = s_polynomial(ctx, candidate_polys[i], candidate_polys[j]);
      if (!s) {
        result.verdict = GroebnerVerification::ResourceLimit;
        result.reason = ctx.reason;
        return result;
      }
      auto remainder = normal_form(ctx, *s, candidate_polys);
      if (!remainder) {
        result.verdict = GroebnerVerification::ResourceLimit;
        result.reason = ctx.reason;
        return result;
      }
      if (!remainder->empty()) {
        result.verdict = GroebnerVerification::SPolynomialNonzero;
        result.reason = FailureDetail::SPolynomialRemainderNonzero;
        return result;
      }
    }
  // Unicidade da base reduzida: compara com a base recomputada de F (fecha o sentido
  // G subset ideal(F) que os testes acima nao provam).
  BasisOutcome expected = compute_basis(ctx, input_polys);
  if (expected.status != GroebnerStatus::Ok) {
    result.verdict = expected.status == GroebnerStatus::ResourceLimit
                         ? GroebnerVerification::ResourceLimit
                         : expected.status == GroebnerStatus::Overflow
                             ? GroebnerVerification::Overflow
                             : expected.status == GroebnerStatus::Unsupported
                                 ? GroebnerVerification::Unsupported
                                 : GroebnerVerification::InvalidInput;
    result.reason = ctx.reason != FailureDetail::None ? ctx.reason : expected.reason_;
    return result;
  }
  if (expected.basis.size() != candidate_polys.size()) {
    result.verdict = GroebnerVerification::BasisMismatch;
    result.reason = FailureDetail::BasisSizeMismatch;
    return result;
  }
  for (std::size_t i = 0; i < expected.basis.size(); ++i)
    if (!poly_equal(expected.basis[i], candidate_polys[i])) {
      result.verdict = GroebnerVerification::BasisMismatch;
      result.reason = FailureDetail::BasisPolyMismatch;
      return result;
    }
  result.verdict = GroebnerVerification::Valid;
  return result;
}

// --- groebner_solve_system: base LEX + substituicao retroativa --------------------------
// Movido do fallback historico do REPL (ui/adapter/adapter_groebner.cpp), verbatim na
// logica: helpers de posicao de variavel, extract_level (gcd univariado + solve_one por
// nivel) e o simplify de limpeza dos valores publicados. Soundness: cada nivel resolve o
// gcd de TODOS os polinomios que restam univariados apos as substituicoes ja fixadas, logo
// toda raiz publicada zera a base inteira (e as equacoes originais). Sem float/epsilon.
namespace {

// mentions_var: versão única mentions_symbol() em internal/ast_args.hpp.

/**
 * @details Obtém a posição de um símbolo entre as incógnitas declaradas.
 * @param unknowns Incógnitas na ordem declarada.
 * @param expr Expressão consultada.
 * @return Índice da incógnita quando é um símbolo declarado; -1 caso contrário.
 */
int symbol_position(const std::vector<Expression>& unknowns, const Expression& expr) {
  if (expr.type() != identity_of(AtomicNodeType::Symbol)) return -1;
  for (std::size_t i = 0; i < unknowns.size(); ++i)
    if (expr.symbol_identity() == unknowns[i].symbol_identity()) return static_cast<int>(i);
  return -1;
}

/**
 * @details Obtém a maior posição de variável declarada em qualquer folha de uma expressão.
 * @param expr Expressão percorrida.
 * @param unknowns Incógnitas na ordem declarada.
 * @return Maior índice encontrado; -1 quando nenhuma incógnita aparece.
 */
int max_symbol_position(const Expression& expr, const std::vector<Expression>& unknowns) {
  int best = -1;
  if (expr.type() == identity_of(AtomicNodeType::Symbol)) return symbol_position(unknowns, expr);
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expr); ++ast_arg_i) {
    best = std::max(best, max_symbol_position(ast_arg_at(expr, ast_arg_i), unknowns));
  }
  return best;
}
/**
 * @details Obtém a menor posição de variável declarada em qualquer folha de uma expressão.
 * @param expr Expressão percorrida.
 * @param unknowns Incógnitas na ordem declarada.
 * @return Menor índice encontrado; -1 quando nenhuma incógnita aparece.
 */
int min_symbol_position(const Expression& expr, const std::vector<Expression>& unknowns) {
  int best = -1;
  if (expr.type() == identity_of(AtomicNodeType::Symbol)) return symbol_position(unknowns, expr);
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expr); ++ast_arg_i) {
    const int child_min = min_symbol_position(ast_arg_at(expr, ast_arg_i), unknowns);
    if (child_min >= 0 && (best < 0 || child_min < best)) best = child_min;
  }
  return best;
}

/** Resultado de extract_level: sucesso sem solução é válido (ramos mortos). */
struct ExtractOutcome {
  bool succeeded = false;
  FailureDetail refusal = FailureDetail::None;
  std::vector<std::vector<Replacement>> solutions;
  bool ok() const { return succeeded; }
};

/**
 * @details Extrai soluções descendo de idx = n-1 para 0 por gcd univariado.
 * @param idx Nível atual, da menor variável para a primeira.
 * @param partial Ligações parciais já fixadas.
 * @param basis Base de Groebner.
 * @param unknowns Incógnitas na ordem declarada.
 * @return ExtractOutcome com as soluções completas quando ok(); refusal nomeada
 *         somente em recusa estrutural. Ramos mortos são sucesso sem solução.
 */
ExtractOutcome extract_level(int idx, const std::vector<Replacement>& partial,
                             const std::vector<Expression>& basis,
                             const std::vector<Expression>& unknowns) {
  auto refused = [](FailureDetail why) {
    ExtractOutcome outcome;
    outcome.refusal = why;
    return outcome;
  };
  auto succeeded = [] {
    ExtractOutcome outcome;
    outcome.succeeded = true;
    return outcome;
  };
  if (idx < 0) {
    ExtractOutcome outcome;
    std::vector<Replacement> ordered;
    for (const Expression& var : unknowns)
      for (const Replacement& rep : partial)
        if (rep.from.symbol_identity() == var.symbol_identity()) ordered.push_back(rep);
    if (ordered.size() == unknowns.size()) outcome.solutions.push_back(ordered);
    outcome.succeeded = true;
    return outcome;
  }
  const Expression var = unknowns[static_cast<std::size_t>(idx)];
  std::vector<Expression> univariates;
  for (const Expression& poly : basis) {
    Expression substituted;
    /* Sem excecoes o callee faz trap (canal documentado do perfil); o catch e' rede de host. */
    substituted = expand(substitute(poly, partial));
    if (min_symbol_position(substituted, unknowns) < 0) {
      /* constante apos substituicao: nao nula mata o ramo; nula e trivial. */
      if (const auto rat = substituted.try_rational(); rat.has_value() && !rat->is_zero()) return succeeded();
      continue;
    }
    if (min_symbol_position(substituted, unknowns) < idx) continue;  /* menciona variavel anterior */
    if (max_symbol_position(substituted, unknowns) > idx) {
      return refused(FailureDetail::GroebnerNotZeroDimensional);
    }
    if (!mentions_symbol(substituted, var)) {
      return refused(FailureDetail::GroebnerNotZeroDimensional);
    }
    univariates.push_back(substituted);
  }
  if (univariates.empty()) {
    return refused(FailureDetail::GroebnerNotZeroDimensional);
  }
  Expression gcd_poly = univariates.front();
  for (std::size_t k = 1; k < univariates.size(); ++k) {
    gcd_poly = polynomial_gcd(gcd_poly, univariates[k]);
    if (gcd_poly.is_null()) {
      return refused(FailureDetail::GroebnerUnivariateUnsolved);
    }
  }
  if (const auto rat = expand(gcd_poly).try_rational(); rat.has_value()) {
    /* gcd constante: nao ha raiz comum — ramo morto (ou polinomio constante nao nulo). */
    return succeeded();
  }
  SolutionSet roots;
  roots = solve_one({cond_equal(gcd_poly, number(0))}, var, Assumptions(), SolveOptions());
  if (roots.failure != FailureKind::None || (roots.solutions.empty() && !roots.proven_empty())) {
    return refused(FailureDetail::GroebnerUnivariateUnsolved);
  }
  ExtractOutcome outcome;
  outcome.succeeded = true;
  for (const auto& assignment : roots.solutions) {
    if (assignment.size() != 1u ||
        assignment.front().from.symbol_identity() != var.symbol_identity()) {
      return refused(FailureDetail::GroebnerUnivariateUnsolved);
    }
    std::vector<Replacement> next = partial;
    next.push_back(assignment.front());
    auto child = extract_level(idx - 1, next, basis, unknowns);
    if (!child.ok()) return child;
    for (auto& solution : child.solutions) outcome.solutions.push_back(std::move(solution));
  }
  return outcome;
}

}  // namespace

/**
 * @details Resolve um sistema polinomial não-linear pela base LEX sobre QQ com substituição retroativa.
 * @param equations Equações cond_equal(lhs, rhs).
 * @param unknowns Símbolos incógnitas, em ordem x1 > ... > xn.
 * @param limits Limites de pares e passos de redução.
 * @return GroebnerSolveResult com soluções, proven_empty somente para base [1], ou falha nomeada.
 */
GroebnerSolveResult groebner_solve_system(const std::vector<Expression>& equations,
                                          const std::vector<Expression>& unknowns,
                                          const GroebnerSolveLimits& limits) {
  GroebnerSolveResult result;
  if (unknowns.empty()) {
    result.failure = FailureKind::InvalidArgument;
    return result;
  }
  for (const Expression& var : unknowns) {
    if (var.is_null() || var.type() != identity_of(AtomicNodeType::Symbol)) {
      result.failure = FailureKind::InvalidArgument;
      return result;
    }
  }
  std::vector<Expression> generators;
  for (const Expression& eq : equations) {
    if (eq.is_null() || relation_kind_of(eq) != RelationKind::Equal ||
        ast_arg_count(eq) != 2u) {
      result.failure = FailureKind::InvalidArgument;
      return result;
    }
    generators.push_back(ast_arg_at(eq, 0) - ast_arg_at(eq, 1));
  }
  GroebnerLimits groebner_limits;
  groebner_limits.max_pairs_processed = limits.max_pairs_processed;
  groebner_limits.max_reduction_steps = limits.max_reduction_steps;
  const GroebnerResult groebner_result =
      groebner(generators, unknowns, GroebnerOrder::Lex, groebner_qq(), groebner_limits);
  if (!groebner_result.ok()) {
    switch (groebner_result.status) {
      case GroebnerStatus::ResourceLimit:
        result.failure = FailureKind::ResourceLimit;
        result.reason = FailureDetail::GroebnerResourceLimit;
        break;
      case GroebnerStatus::Overflow:
        // FailureKind nao tem canal Overflow: ResourceLimit e a categoria de limite
        // computacional; o literal preserva a distincao exata do fallback historico.
        result.failure = FailureKind::ResourceLimit;
        result.reason = FailureDetail::GroebnerOverflow;
        break;
      case GroebnerStatus::InvalidInput:
        result.failure = FailureKind::InvalidArgument;
        break;

      case GroebnerStatus::Unsupported:
        result.failure = FailureKind::NotSupported;
        break;
      case GroebnerStatus::Cancelled:
        result.failure = FailureKind::BudgetExhausted;
        break;
      case GroebnerStatus::InternalError:
        // Sem FailureKind dedicado: NotSupported preserva a recusa (failure != None
        // é o contrato — antes caía em break e ok() devolvia true com solutions vazias).
        result.failure = FailureKind::NotSupported;
        break;
      case GroebnerStatus::Ok:
        break;  // inalcançável: o guarda !groebner_result.ok() acima
      default:
        result.failure = FailureKind::NotSupported;
        break;
    }
    return result;
  }
  if (groebner_result.basis.size() == 1u) {
    if (const auto rat = expand(groebner_result.basis.front()).try_rational();
        rat.has_value() && rat->is_one()) {
      result.proven_empty = true;
      return result;
    }
  }
  auto extracted = extract_level(static_cast<int>(unknowns.size()) - 1, {}, groebner_result.basis,
                                 unknowns);
  if (!extracted.ok()) {
    result.failure = FailureKind::NotSupported;
    result.reason = extracted.refusal != FailureDetail::None
                        ? extracted.refusal
                        : FailureDetail::GroebnerNotZeroDimensional;
    return result;
  }
  std::vector<std::vector<Replacement>> solutions = std::move(extracted.solutions);
  if (solutions.empty()) {
    // DECISAO PRESERVADA (ver header): sucesso sem solucao de extract_level nao e prova
    // de vazio — ramos mortos sao indistinguiveis de extracao inconclusiva aqui.
    result.failure = FailureKind::NotSupported;
    result.reason = FailureDetail::GroebnerNotZeroDimensional;
    return result;
  }
  // Publicacao limpa: os valores crus de solve_one (ex.: mul(-1, add(...))) passam por
  // simplify antes de sair — medido: solve([x*y==1,x+y==1],[x,y]) publicava formas
  // aninhadas em vez de (1 ± i√3)/2.
  for (auto& solution : solutions)
    for (auto& binding : solution)
      if (const Expression cleaned = simplify(binding.to); !cleaned.is_null())
        binding.to = cleaned;
  result.solutions = std::move(solutions);
  return result;
}

}  // namespace symmath

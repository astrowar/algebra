// ESQUELETO: hipoteses sao comparadas por igualdade estrutural. A impressao vive
// no formatador (core/format.hpp), nunca aqui.
#include "internal/ast_args.hpp"
#include "internal/poly_canon.hpp"   // canon_rat_* — unica aritmetica racional canonica
#include "internal/unreachable.hpp"
#include "symmath/core/assumptions.hpp"
#include "core/assumptions_detail.hpp"
#include "symmath/core/constants.hpp"

#include "symmath/algebra/expand.hpp"  // completing-the-square: expand (x+y)^2 etc. before parsing

#include <algorithm>
#include <array>
#include <functional>
#include <map>
#include <vector>

namespace symmath {

const char* predicate_kind_name(PredicateKind kind) {
  switch (kind) {
    case PredicateKind::Real: return "real";
    case PredicateKind::Integer: return "integer";
    case PredicateKind::Positive: return "positive";
    case PredicateKind::Nonzero: return "nonzero";
    case PredicateKind::Greater: return "greater";
    case PredicateKind::Less: return "less";
    case PredicateKind::Equal: return "equal";
    case PredicateKind::Even: return "even";
    case PredicateKind::Odd: return "odd";
    case PredicateKind::Periodic: return "periodic";
    // [DEC-33 O1] Append-only: nomes seguem a convenção dos existentes.
    case PredicateKind::Injective: return "injective";
    case PredicateKind::Increasing: return "increasing";
    case PredicateKind::Decreasing: return "decreasing";
    // [DIFF-OP] append-only no fim do enum (valores estáveis bit-a-bit).
    case PredicateKind::FunctionOf: return "function_of";
    case PredicateKind::Complex: return "complex";
    case PredicateKind::Imaginary: return "imaginary";
    case PredicateKind::Negative: return "negative";
    case PredicateKind::Nonnegative: return "nonnegative";
  }
  // [ABSTRACT-S2F P3] Enumerador novo sem nome aqui dispara -Wswitch/-Wreturn-type em TODOS
  // os modos da casa (fail-loud) e só é alcançável num bug — nunca uma impressao silenciosa '?'.
  SYMMATH_UNREACHABLE("assumption_predicate_name");
}

Assumptions Assumptions::with(const Assumption& item) const {
  std::vector<Assumption> merged = items_;
  merged.push_back(item);
  return Assumptions(std::move(merged));
}

bool Assumptions::has_real(const Expression& x) const {
  // Literal racional é real por aritmética (sem declaração) — sem isto, log(exp(2))
  // não dobrava: a regra de composição exigia has_real(2).
  if (x.try_rational()) return true;
  return std::any_of(items_.begin(), items_.end(), [&](const Assumption& a) {
    return a.kind == PredicateKind::Real && expr_equal(a.subject, x);
  });
}

bool Assumptions::has_integer(const Expression& n) const {
  return std::any_of(items_.begin(), items_.end(), [&](const Assumption& a) {
    return a.kind == PredicateKind::Integer && expr_equal(a.subject, n);
  });
}

// COR-07: inferencia Sound e trivial embutida na consulta — greater(x, c) com c racional
// nao-negativo prova x > 0, logo has_positive responde por declaracao OU por essa unica regra.
// Literal racional positivo é positivo por aritmética (abs(1) -> 1, sqrt(2^2) -> 2).
AssumptionVerdict Assumptions::positive_verdict(const Expression& x) const {
  if (const auto literal = x.try_rational()) {
    if (literal->sign() > 0) return {true, AssumptionRule::RationalLiteral, nullptr};
    return {};  // literal nao positivo: has_positive original devolvia false sem varrer itens
  }
  for (const Assumption& a : items_) {
    if (a.kind == PredicateKind::Positive && expr_equal(a.subject, x))
      return {true, AssumptionRule::DirectDeclaration, &a};
    if (a.kind != PredicateKind::Greater || !expr_equal(a.lhs, x)) continue;
    const auto bound = a.rhs.try_rational();
    if (bound && !bound->is_negative())  // x > c >= 0 => x > 0; c < 0 nada prova
      return {true, AssumptionRule::GreaterNonNegativeBound, &a};
  }
  return {};
}

bool Assumptions::has_positive(const Expression& x) const { return positive_verdict(x).found; }

bool Assumptions::has_negative(const Expression& x) const {
  // Semântica EXATA do scan local que este método substitui (T11/SC-03): somente a
  // declaração explícita x < 0 (item Less com rhs zero). x < c com c < 0 NÃO conta
  // (DI-INTEG/BUG-C: sinal negativo não declarado explicitamente fica INDETERMINADO,
  // nunca nomeado). Literais racionais também ficam fora: os chamadores passam
  // parâmetros simbólicos e a generalização mudaria o veredito publicado.
  // [PRED-SIMPL] A fábrica negative(x) (kind Negative) é a MESMA declaração x < 0.
  const Expression zero = number(0);
  return std::any_of(items_.begin(), items_.end(), [&](const Assumption& a) {
    if (a.kind == PredicateKind::Negative && !a.subject.is_null() && expr_equal(a.subject, x))
      return true;
    return a.kind == PredicateKind::Less && !a.lhs.is_null() && expr_equal(a.lhs, x) &&
           !a.rhs.is_null() && expr_equal(a.rhs, zero);
  });
}

bool Assumptions::has_nonnegative(const Expression& x) const {
  if (const auto literal = x.try_rational()) return !literal->is_negative();
  if (has_positive(x)) return true;
  return std::any_of(items_.begin(), items_.end(), [&](const Assumption& a) {
    if (a.kind == PredicateKind::Nonnegative && !a.subject.is_null() && expr_equal(a.subject, x))
      return true;
    if (a.kind != PredicateKind::Greater || !expr_equal(a.lhs, x)) return false;
    const auto bound = a.rhs.try_rational();
    return bound && !bound->is_negative();  // x > c >= 0 => x >= 0 (e x > 0); c < 0 nada prova
  });
}

bool Assumptions::has_nonzero(const Expression& x) const {
  // Só declaração: literal racional é decidido pelo ramo exato dos chamadores
  // (ex.: sign_from_hypotheses -> Rational), e responder true aqui desviaria
  // sign(-3) de Negative para NonZero (medido em inequalities_test).
  return std::any_of(items_.begin(), items_.end(), [&](const Assumption& a) {
    return a.kind == PredicateKind::Nonzero && expr_equal(a.subject, x);
  });
}

/**
 * @details Retorna o token de identidade de uma função custom, ou Identifier() vazio.
 * @param e Expressão examinada.
 * @return Nome da função custom quando aplicável; vazio caso contrário.
 * @note Símbolos comuns e funções nativas não produzem token.
 */
Identifier function_token_of(const Expression& e) {
  if (is_custom_function(e)) return custom_function_name(e);
  return Identifier();
}

/**
 * @details Testa se um item casa com a espécie de paridade procurada por token ou igualdade estrutural.
 * @param a Item examinado.
 * @param kind Espécie procurada.
 * @param f Função consultada.
 * @return true quando a espécie coincide e o sujeito casa.
 */
bool parity_item_matches(const Assumption& a, PredicateKind kind, const Expression& f) {
  if (a.kind != kind) return false;
  if (expr_equal(a.subject, f)) return true;
  const Identifier declared = function_token_of(a.subject);
  return !declared.empty() && declared == function_token_of(f);
}

bool Assumptions::has_even(const Expression& f) const {
  return std::any_of(items_.begin(), items_.end(),
                     [&](const Assumption& a) { return parity_item_matches(a, PredicateKind::Even, f); });
}

bool Assumptions::has_odd(const Expression& f) const {
  return std::any_of(items_.begin(), items_.end(),
                     [&](const Assumption& a) { return parity_item_matches(a, PredicateKind::Odd, f); });
}

// [DEC-33 O1] Consultas no MESMO padrão de has_even/has_odd (matching por token fn_identity ou
// igualdade estrutural via parity_item_matches): puras, imutáveis, sem inferência.
bool Assumptions::has_injective(const Expression& f) const {
  return std::any_of(items_.begin(), items_.end(),
                     [&](const Assumption& a) { return parity_item_matches(a, PredicateKind::Injective, f); });
}

bool Assumptions::has_increasing(const Expression& f) const {
  return std::any_of(items_.begin(), items_.end(),
                     [&](const Assumption& a) { return parity_item_matches(a, PredicateKind::Increasing, f); });
}

bool Assumptions::has_decreasing(const Expression& f) const {
  return std::any_of(items_.begin(), items_.end(),
                     [&](const Assumption& a) { return parity_item_matches(a, PredicateKind::Decreasing, f); });
}

// [DIFF-OP] Canal de dependência DECLARADA ('y=function(x)' da ponte sessão→lib cai aqui via
// function_of). Matching espelho das irmãs: sujeito por token fn OU igualdade estrutural;
// variável exige igualdade estrutural (é um símbolo/lvalue concreto, não identidade abstrata).
bool Assumptions::has_function_of(const Expression& f, const Expression& variable) const {
  if (variable.is_null()) return false;   // consulta sem variável declarada nunca casa
  return std::any_of(items_.begin(), items_.end(), [&](const Assumption& a) {
    if (a.kind != PredicateKind::FunctionOf || !expr_equal(a.lhs, variable)) return false;
    if (expr_equal(a.subject, f)) return true;
    const Identifier declared = function_token_of(a.subject);
    return !declared.empty() && declared == function_token_of(f);
  });
}

// [C-F05] Reticulado sound: Integer ⇒ Real ⇒ Complex; Positive ⇒ Real; x<0 ⇒ Real.
// Declaração direta tem precedência; has_real/has_integer/has_positive já cobrem
// literais racionais. Complex não implica Real — nenhuma consulta reversa aqui.
bool Assumptions::has_complex(const Expression& x) const {
  if (is_complex_number(x)) return true;
  if (std::any_of(items_.begin(), items_.end(), [&](const Assumption& a) {
        return a.kind == PredicateKind::Complex && expr_equal(a.subject, x);
      }))
    return true;
  return has_real(x) || has_integer(x) || has_positive(x) || has_negative(x);
}

bool Assumptions::has_imaginary(const Expression& x) const {
  if (std::any_of(items_.begin(), items_.end(), [&](const Assumption& a) {
        return a.kind == PredicateKind::Imaginary && expr_equal(a.subject, x);
      }))
    return true;
  if (is_complex_number(x))
    if (const auto imag = complex_imaginary_part(x))
      if (const auto literal = imag->try_rational()) return !literal->is_zero();
  return false;
}

// Sem motor generalizado: apenas declaracao direta + a unica regra sound de COR-07.
bool Assumptions::implies_positive(const Expression& x) const { return has_positive(x); }

// --- prove(): motor conservador de propriedades -------------------------------------------
namespace {

struct Interval {
  std::optional<Rational> lo;   // nullopt = sem cota inferior provada
  std::optional<Rational> hi;   // nullopt = sem cota superior provada
  bool lo_strict = false;       // lo presente: valor > lo (nao >=)
  bool hi_strict = false;       // hi presente: valor < hi (nao <=)
};

bool rat_pos(const Rational& r) { return r.sign() > 0; }
bool rat_neg(const Rational& r) { return r.sign() < 0; }

std::optional<Rational> rat_pow_int(const Rational& base, long long n) {
  if (n < -64 || n > 64) return std::nullopt;   // teto defensivo: expoente gigante nao prova nada aqui
  if (n == 0) return Rational{1};
  if (n < 0) {
    if (base.is_zero()) return std::nullopt;
    const auto inv = canon_rat_div(Rational{1}, base);
    if (!inv) return std::nullopt;
    Rational acc{1};
    for (long long i = 0; i < -n; ++i) acc = canon_rat_mul(acc, *inv);
    return acc;
  }
  Rational acc{1};
  for (long long i = 0; i < n; ++i) acc = canon_rat_mul(acc, base);
  return acc;
}

bool interval_includes_zero(const Interval& iv) {
  if (!iv.lo || !iv.hi) return false;   // cota ausente: nao decidimos inclusao
  return !rat_pos(*iv.lo) && !rat_neg(*iv.hi);
}
bool interval_above_zero(const Interval& iv) {
  return iv.lo && (rat_pos(*iv.lo) || (*iv.lo == Rational{0} && iv.lo_strict));
}
bool interval_below_zero(const Interval& iv) {
  return iv.hi && (rat_neg(*iv.hi) || (*iv.hi == Rational{0} && iv.hi_strict));
}

// Coeficientes [C, B, A] de um polinomio de grau <= 2 num unico simbolo (formas
// canonicas: Add/Mul/Pow de expoente 1/2, x*x, coeficiente racional). nullopt
// fora dessa forma — a prova por discriminante so dispara nela.
std::optional<std::array<Rational, 3>> quadratic_coeffs(const Expression& expr) {
  std::array<Rational, 3> coeffs{Rational{0}, Rational{0}, Rational{0}};
  std::optional<Expression> base_symbol;
  auto accumulate = [&](const Expression& /*term*/, int degree, Rational coeff) -> bool {
    if (degree < 0 || degree > 2) return false;
    coeffs[static_cast<std::size_t>(degree)] = canon_rat_add(coeffs[static_cast<std::size_t>(degree)], coeff);
    return true;
  };
  // Retorna (grau, coeficiente) de um monomio; false se nao-mononomio.
  std::function<bool(const Expression&, int&, Rational&)> read_mono =
      [&](const Expression& term, int& degree, Rational& coeff) -> bool {
    if (const auto r = term.try_rational()) { degree = 0; coeff = *r; return true; }
    if (term.type() == identity_of(AtomicNodeType::Symbol)) {
      if (base_symbol && !expr_equal(*base_symbol, term)) return false;
      base_symbol = term; degree = 1; coeff = Rational{1}; return true;
    }
    if (term.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(term) == 2) {
      const auto e = ast_arg_at(term, 1).try_rational();
      if (!e || !e->is_integer() || !e->numerator().fits_long_long()) return false;
      const long long n = e->numerator().to_long_long();
      if (n != 1 && n != 2) return false;
      const Expression base = ast_arg_at(term, 0);
      if (base.type() != identity_of(AtomicNodeType::Symbol)) return false;
      if (base_symbol && !expr_equal(*base_symbol, base)) return false;
      base_symbol = base; degree = static_cast<int>(n); coeff = Rational{1}; return true;
    }
    if (term.type() == identity_of(AlgebraicNodeType::Mul)) {
      Rational c{1}; int deg = 0;
      for (std::size_t i = 0; i < ast_arg_count(term); ++i) {
        const Expression factor = ast_arg_at(term, i);
        if (const auto r = factor.try_rational()) { c = canon_rat_mul(c, *r); continue; }
        int fd = 0; Rational fc{1};
        if (!read_mono(factor, fd, fc)) return false;   // fc e 1 para simbolo/potencia
        if (fd == 0) { c = canon_rat_mul(c, fc); continue; }
        deg += fd; c = canon_rat_mul(c, fc);
      }
      if (deg > 2) return false;
      degree = deg; coeff = c; return true;
    }
    return false;
  };
  std::function<bool(const Expression&)> visit = [&](const Expression& term) -> bool {
    if (term.type() == identity_of(AlgebraicNodeType::Add)) {
      for (std::size_t i = 0; i < ast_arg_count(term); ++i) if (!visit(ast_arg_at(term, i))) return false;
      return true;
    }
    int degree = 0; Rational coeff{1};
    if (!read_mono(term, degree, coeff)) return false;
    return accumulate(term, degree, coeff);
  };
  if (!visit(expr) || !base_symbol) return std::nullopt;
  return coeffs;
}

bool is_square_of(const Expression& term, FnKind kind, Expression& arg_out) {
  if (term.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(term) != 2) return false;
  const auto e = ast_arg_at(term, 1).try_rational();
  if (!e || *e != Rational{2}) return false;
  const Expression base = ast_arg_at(term, 0);
  if (base.type() != identity_of(FunctionalNodeType::Fn) || base.fn_kind() != kind || ast_arg_count(base) != 1)
    return false;
  arg_out = ast_arg_at(base, 0); return true;
}

// Quadrant bounds for sin/cos from a rational interval for the argument,
// using only 3 < pi < 4 (the interval_of(pi) bounds, strict in reality).
// lo_above_pi_multiple(m): interval lo provably > m*pi. For m > 0 it
// suffices lo > 4m (m*pi < 4m); for m < 0, lo > 3m (m*pi < 3m); for m == 0,
// lo > 0. hi_below_pi_multiple is dual: hi < 3m (m > 0), hi < 4m (m < 0),
// hi < 0 (m == 0). The non-strict variants use >= / <= with the same
// thresholds, giving a closed containment (sin/cos may vanish at endpoints).
bool lo_above_pi_multiple(const Interval& iv, long long m) {
  if (!iv.lo) return false;
  if (m == 0) return iv.lo->sign() > 0 || (iv.lo->is_zero() && iv.lo_strict);
  if (m > 0) return *iv.lo > Rational{4 * m};
  return *iv.lo > Rational{3 * m};
}
bool hi_below_pi_multiple(const Interval& iv, long long m) {
  if (!iv.hi) return false;
  if (m == 0) return iv.hi->sign() < 0 || (iv.hi->is_zero() && iv.hi_strict);
  if (m > 0) return *iv.hi < Rational{3 * m};
  return *iv.hi < Rational{4 * m};
}
bool lo_at_least_pi_multiple(const Interval& iv, long long m) {
  if (!iv.lo) return false;
  if (m == 0) return !iv.lo->is_negative();
  if (m > 0) return *iv.lo >= Rational{4 * m};
  return *iv.lo >= Rational{3 * m};
}
bool hi_at_most_pi_multiple(const Interval& iv, long long m) {
  if (!iv.hi) return false;
  if (m == 0) return iv.hi->sign() <= 0;
  if (m > 0) return *iv.hi <= Rational{3 * m};
  return *iv.hi <= Rational{4 * m};
}
// Half-multiples: lo > m*pi/2 for odd m: lo > 2m (m > 0) or lo > 3m/2 (m < 0);
// hi < n*pi/2: hi < 3n/2 (n > 0) or hi < 2n (n < 0). Dual non-strict forms.
bool lo_above_half_pi(const Interval& iv, long long m) {
  if (!iv.lo) return false;
  if (m > 0) return *iv.lo > Rational{2 * m};
  return *iv.lo > Rational{3 * m, 2};
}
bool hi_below_half_pi(const Interval& iv, long long n) {
  if (!iv.hi) return false;
  if (n > 0) return *iv.hi < Rational{3 * n, 2};
  return *iv.hi < Rational{2 * n};
}
bool lo_at_least_half_pi(const Interval& iv, long long m) {
  if (!iv.lo) return false;
  if (m > 0) return *iv.lo >= Rational{2 * m};
  return *iv.lo >= Rational{3 * m, 2};
}
bool hi_at_most_half_pi(const Interval& iv, long long n) {
  if (!iv.hi) return false;
  if (n > 0) return *iv.hi <= Rational{3 * n, 2};
  return *iv.hi <= Rational{2 * n};
}
// sin/cos quadrant of the argument interval: (k*pi, (k+1)*pi) has sin
// > 0 for even k and < 0 for odd k; ((2k-1)*pi/2, (2k+1)*pi/2) has cos > 0
// for even k and < 0 for odd k. Returns a one-sided interval (0 strict /
// non-strict) when containment is proved, else std::nullopt.
std::optional<Interval> trig_quadrant_interval(FnKind kind, const Interval& arg) {
  if (kind == FnKind::Sin) {
    for (long long k = -2; k <= 2; ++k) {
      if (lo_above_pi_multiple(arg, k) && hi_below_pi_multiple(arg, k + 1))
        return (k % 2 == 0) ? Interval{Rational{0}, std::nullopt, true, false}
                            : Interval{std::nullopt, Rational{0}, false, true};
    }
    for (long long k = -2; k <= 2; ++k) {
      if (lo_at_least_pi_multiple(arg, k) && hi_at_most_pi_multiple(arg, k + 1))
        return (k % 2 == 0) ? Interval{Rational{0}, std::nullopt, false, false}
                            : Interval{std::nullopt, Rational{0}, false, false};
    }
    return std::nullopt;
  }
  if (kind == FnKind::Cos) {
    for (long long k = -2; k <= 2; ++k) {
      if (lo_above_half_pi(arg, 2 * k - 1) && hi_below_half_pi(arg, 2 * k + 1))
        return (k % 2 == 0) ? Interval{Rational{0}, std::nullopt, true, false}
                            : Interval{std::nullopt, Rational{0}, false, true};
    }
    for (long long k = -2; k <= 2; ++k) {
      if (lo_at_least_half_pi(arg, 2 * k - 1) && hi_at_most_half_pi(arg, 2 * k + 1))
        return (k % 2 == 0) ? Interval{Rational{0}, std::nullopt, false, false}
                            : Interval{std::nullopt, Rational{0}, false, false};
    }
    return std::nullopt;
  }
  return std::nullopt;
}

Interval interval_of(const Expression& expr, const Assumptions& assumptions);

Interval interval_of(const Expression& expr, const Assumptions& assumptions) {
  if (expr.is_null()) return Interval{};
  if (const auto r = expr.try_rational()) return Interval{r, r, false, false};
  if (expr.type() == identity_of(AtomicNodeType::Constant)) {
    if (is_constant_named(expr, "pi")) return Interval{Rational{3}, Rational{4}};
    if (is_constant_named(expr, "e")) return Interval{Rational{2}, Rational{3}};
    return Interval{};
  }
  if (expr.type() == identity_of(AtomicNodeType::Symbol)) {
    Interval iv;
    if (assumptions.has_positive(expr)) { iv.lo = Rational{0}; iv.lo_strict = true; }
    if (assumptions.has_negative(expr)) { iv.hi = Rational{0}; iv.hi_strict = true; }
    // nonnegative(x) (direct, or via has_positive above) gives a non-strict lo=0;
    // only fill it when no sharper bound is already present.
    if (!iv.lo && assumptions.has_nonnegative(expr)) iv.lo = Rational{0};
    for (const auto& a : assumptions.items()) {
      if (a.lhs.is_null()) continue;
      if (!expr_equal(a.lhs, expr)) continue;
      const auto bound = a.rhs.try_rational();
      if (!bound) continue;
      if (a.kind == PredicateKind::Greater && (!iv.lo || *bound > *iv.lo)) { iv.lo = *bound; iv.lo_strict = true; }
      if (a.kind == PredicateKind::Less && (!iv.hi || *bound < *iv.hi)) { iv.hi = *bound; iv.hi_strict = true; }
    }
    return iv;
  }
  // sin^2(u) + cos^2(u) = 1 (identidade, qualquer ordem)
  if (expr.type() == identity_of(AlgebraicNodeType::Add) && ast_arg_count(expr) == 2) {
    Expression s_arg, c_arg;
    if ((is_square_of(ast_arg_at(expr, 0), FnKind::Sin, s_arg) &&
         is_square_of(ast_arg_at(expr, 1), FnKind::Cos, c_arg)) ||
        (is_square_of(ast_arg_at(expr, 0), FnKind::Cos, c_arg) &&
         is_square_of(ast_arg_at(expr, 1), FnKind::Sin, s_arg))) {
      if (expr_equal(s_arg, c_arg)) return Interval{Rational{1}, Rational{1}};
    }
  }
  // Quadratica de discriminante < 0: sinal fixo (minimo/maximo racional).
  if (auto qc = quadratic_coeffs(expr)) {
    const Rational& C = (*qc)[0]; const Rational& B = (*qc)[1]; const Rational& A = (*qc)[2];
    if (!A.is_zero()) {
      const auto disc = canon_rat_sub(canon_rat_mul(B, B), canon_rat_mul(Rational{4}, canon_rat_mul(A, C)));
      if (disc.sign() < 0) {
        const auto denom = canon_rat_mul(Rational{4}, A);
        const auto shifted = canon_rat_div(canon_rat_mul(B, B), denom);
        if (shifted) {
          const Rational extremum = canon_rat_sub(C, *shifted);
          return A.sign() > 0 ? Interval{extremum, std::nullopt} : Interval{std::nullopt, extremum};
        }
      }
      if (disc.is_zero()) return A.sign() > 0 ? Interval{Rational{0}, std::nullopt} : Interval{std::nullopt, Rational{0}};
    }
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Add)) {
    Interval out;
    bool have_lo = true, have_hi = true;
    Rational lo_sum{0}, hi_sum{0};
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const Interval child = interval_of(ast_arg_at(expr, i), assumptions);
      if (child.lo) { if (have_lo) lo_sum = canon_rat_add(lo_sum, *child.lo); else have_lo = false; }
      else have_lo = false;
      if (!have_lo) { /* lo continua desconhecido */ }
      if (child.lo && child.lo_strict) out.lo_strict = true;
      if (child.hi) { if (have_hi) hi_sum = canon_rat_add(hi_sum, *child.hi); }
      else have_hi = false;
      if (child.hi && child.hi_strict) out.hi_strict = true;
    }
    if (have_lo) out.lo = lo_sum;
    if (have_hi) out.hi = hi_sum;
    return out;
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Mul)) {
    if (ast_arg_count(expr) == 2) {
      if (const auto rc = ast_arg_at(expr, 0).try_rational()) {
        const Interval other = interval_of(ast_arg_at(expr, 1), assumptions);
        if (rc->sign() > 0) return Interval{other.lo ? std::optional<Rational>{canon_rat_mul(*rc, *other.lo)} : std::nullopt,
                                            other.hi ? std::optional<Rational>{canon_rat_mul(*rc, *other.hi)} : std::nullopt,
                                            other.lo_strict, other.hi_strict};
        if (rc->sign() < 0) return Interval{other.hi ? std::optional<Rational>{canon_rat_mul(*rc, *other.hi)} : std::nullopt,
                                            other.lo ? std::optional<Rational>{canon_rat_mul(*rc, *other.lo)} : std::nullopt,
                                            other.hi_strict, other.lo_strict};
        return Interval{Rational{0}, Rational{0}};
      }
      if (const auto rc = ast_arg_at(expr, 1).try_rational()) {
        const Interval other = interval_of(ast_arg_at(expr, 0), assumptions);
        if (rc->sign() > 0) return Interval{other.lo ? std::optional<Rational>{canon_rat_mul(*rc, *other.lo)} : std::nullopt,
                                            other.hi ? std::optional<Rational>{canon_rat_mul(*rc, *other.hi)} : std::nullopt,
                                            other.lo_strict, other.hi_strict};
        if (rc->sign() < 0) return Interval{other.hi ? std::optional<Rational>{canon_rat_mul(*rc, *other.hi)} : std::nullopt,
                                            other.lo ? std::optional<Rational>{canon_rat_mul(*rc, *other.lo)} : std::nullopt,
                                            other.hi_strict, other.lo_strict};
        return Interval{Rational{0}, Rational{0}};
      }
    }
    // Produto geral: so quando todos os fatores sao limitados nos dois lados.
    std::vector<Interval> parts;
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const Interval child = interval_of(ast_arg_at(expr, i), assumptions);
      if (!child.lo || !child.hi) return Interval{};
      parts.push_back(child);
    }
    if (parts.empty()) return Interval{};
    Rational lo = parts[0].lo.value();
    Rational hi = parts[0].hi.value();
    // strict conservador no produto geral: extremo pode vir de qualquer fator.
    const bool lo_strict = false;
    const bool hi_strict = false;
    // min/max dos produtos dos extremos (intervalo de produtos, teto pequeno).
    std::vector<Rational> vals{*parts[0].lo, *parts[0].hi};
    for (std::size_t pi = 1; pi < parts.size(); ++pi) {
      std::vector<Rational> next;
      for (const Rational& v : vals) {
        next.push_back(canon_rat_mul(v, *parts[pi].lo));
        next.push_back(canon_rat_mul(v, *parts[pi].hi));
      }
      vals = std::move(next);
    }
    for (const Rational& v : vals) { if (v < lo) lo = v; if (v > hi) hi = v; }
    return Interval{lo, hi, lo_strict, hi_strict};   // strict conservador: mantido do 1o fator
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
    const auto e = ast_arg_at(expr, 1).try_rational();
    if (!e) return Interval{};
    const Interval base = interval_of(ast_arg_at(expr, 0), assumptions);
    // REVIEW(defect)[confirmed]: interval_of(x^0) for base interval including 0 but not exactly [0,0] (e.g. x > -1) returns [1,1]; expected no interval (0^0 undefined at 0), as prove(x^0, Positive) under x > -1 currently returns True.
    if (e->is_zero()) {
      // 0^0 is undefined (DEC-13): a base proved exactly 0 gives no interval;
      // any other base (symbol, unbounded interval) yields 1.
      if (base.lo && base.hi && base.lo->is_zero() && base.hi->is_zero()) return Interval{};
      return Interval{Rational{1}, Rational{1}};
    }
    if (!e->is_integer() || !e->numerator().fits_long_long()) return Interval{};
    const long long n = e->numerator().to_long_long();
    if (n > 0) {
      if (n % 2 == 0) {
        if (base.lo && rat_pos(*base.lo)) return Interval{rat_pow_int(*base.lo, n), base.hi ? rat_pow_int(*base.hi, n) : std::nullopt, base.lo_strict, base.hi_strict};
        if (base.hi && rat_neg(*base.hi)) return Interval{rat_pow_int(*base.hi, n), base.lo ? rat_pow_int(*base.lo, n) : std::nullopt, base.hi_strict, base.lo_strict};
        if (base.lo && base.hi && interval_includes_zero(base)) {
          const auto lo_p = rat_pow_int(*base.lo, n); const auto hi_p = rat_pow_int(*base.hi, n);
          if (lo_p && hi_p) return Interval{Rational{0}, std::max(*lo_p, *hi_p)};
          return Interval{};
        }
        return Interval{};
      }
      return Interval{base.lo ? rat_pow_int(*base.lo, n) : std::nullopt,
                      base.hi ? rat_pow_int(*base.hi, n) : std::nullopt, base.lo_strict, base.hi_strict};
    }
    // expoente negativo: exige base afastada de zero nos dois lados.
    if (!base.lo || !base.hi) return Interval{};
    if (interval_includes_zero(base)) return Interval{};
    const auto lo_p = rat_pow_int(*base.lo, n); const auto hi_p = rat_pow_int(*base.hi, n);
    if (!lo_p || !hi_p) return Interval{};
    return Interval{std::min(*lo_p, *hi_p), std::max(*lo_p, *hi_p), base.lo_strict, base.hi_strict};
  }
  if (expr.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(expr) == 1) {
    switch (expr.fn_kind()) {
      case FnKind::Sin: case FnKind::Cos: {
        // Affine (or any bounded) argument inside one quadrant: a one-sided
        // 0-bound from monotonicity. Falls back to [-1, 1] otherwise.
        if (const auto quadrant =
                trig_quadrant_interval(expr.fn_kind(), interval_of(ast_arg_at(expr, 0), assumptions)))
          return *quadrant;
        return Interval{Rational{-1}, Rational{1}};
      }
      case FnKind::ArcSin: case FnKind::ArcCos:
        return Interval{Rational{-1}, Rational{1}};
      case FnKind::Exp: return Interval{Rational{0}, std::nullopt, true, false};
      case FnKind::Cosh: return Interval{Rational{1}, std::nullopt};
      case FnKind::Tanh: return Interval{Rational{-1}, Rational{1}, true, true};
      case FnKind::ArcTan: return Interval{Rational{-2}, Rational{2}};
      case FnKind::Abs: {
        const Interval arg = interval_of(ast_arg_at(expr, 0), assumptions);
        if (!arg.lo || !arg.hi) return Interval{Rational{0}, std::nullopt};
        const Rational alo = rat_neg(*arg.lo) ? canon_rat_neg(*arg.lo) : *arg.lo;
        const Rational ahi = rat_neg(*arg.hi) ? canon_rat_neg(*arg.hi) : *arg.hi;
        if (interval_includes_zero(arg)) return Interval{Rational{0}, std::max(alo, ahi)};
        return Interval{std::min(alo, ahi), std::max(alo, ahi)};
      }
      default: break;
    }
  }
  return Interval{};
}

bool has_nonpositive_assumption(const Expression& expr, const Assumptions& assumptions) {
  if (assumptions.has_negative(expr)) return true;
  for (const auto& a : assumptions.items()) {
    if (a.kind != PredicateKind::Less || !expr_equal(a.lhs, expr)) continue;
    const auto bound = a.rhs.try_rational();
    if (bound && !rat_pos(*bound)) return true;
  }
  return false;
}

bool is_zero_proved(const Expression& expr, const Assumptions& assumptions) {
  if (const auto r = expr.try_rational()) return r->is_zero();
  const Interval iv = interval_of(expr, assumptions);
  return iv.lo && iv.hi && iv.lo->is_zero() && iv.hi->is_zero();
}

// --- prove(): Pow / Mul sign rules (quotients, even/odd exponents) -----------------
// pow_sign: sign of base^n for rational n, from proved signs of the base.
// Only True/False verdicts are returned; anything else is Unknown so the
// caller falls through to interval_of / SOS etc. 0^0 stays Unknown (DEC-13).
TruthValue pow_sign(const Expression& expr, Property prop, const Assumptions& assumptions) {
  if (expr.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(expr) != 2) return TruthValue::Unknown;
  const auto e = ast_arg_at(expr, 1).try_rational();
  if (!e || !e->numerator().fits_long_long() || !e->denominator().fits_long_long()) return TruthValue::Unknown;
  const Expression base = ast_arg_at(expr, 0);
  if (is_zero_proved(base, assumptions) && e->is_zero()) return TruthValue::Unknown;  // 0^0 (DEC-13)
  const bool base_pos = prove(base, Property::Positive, assumptions) == TruthValue::True;
  const bool base_neg = prove(base, Property::Negative, assumptions) == TruthValue::True;
  const bool base_nn = prove(base, Property::NonNegative, assumptions) == TruthValue::True;
  const bool base_np = prove(base, Property::NonPositive, assumptions) == TruthValue::True;
  const bool base_nz = prove(base, Property::NonZero, assumptions) == TruthValue::True;
  auto sign_of_base = [&](bool positive_side) -> TruthValue {
    // The value has the base's sign (odd exponent / odd denominator):
    // Positive iff base positive, Negative iff base negative, etc.
    switch (prop) {
      case Property::Positive: return base_pos ? TruthValue::True : (base_neg ? TruthValue::False : TruthValue::Unknown);
      case Property::Negative: return base_neg ? TruthValue::True : (base_pos ? TruthValue::False : TruthValue::Unknown);
      case Property::NonNegative: return base_pos || base_nn ? TruthValue::True : (base_neg ? TruthValue::False : TruthValue::Unknown);
      case Property::NonPositive: return base_neg || base_np ? TruthValue::True : (base_pos ? TruthValue::False : TruthValue::Unknown);
      case Property::NonZero: return base_nz || base_pos || base_neg ? TruthValue::True : TruthValue::Unknown;
      default: return TruthValue::Unknown;
    }
    (void)positive_side;
  };
  auto positive_value = [&]() -> TruthValue {
    switch (prop) {
      case Property::Positive: return TruthValue::True;
      case Property::Negative: return TruthValue::False;
      case Property::NonNegative: return TruthValue::True;
      case Property::NonPositive: return TruthValue::False;
      case Property::NonZero: return TruthValue::True;
      default: return TruthValue::Unknown;
    }
  };
  if (e->is_zero()) {
    if (!base_nz) return TruthValue::Unknown;  // base 0 handled above (Unknown); else interval gives 1
    return positive_value();
  }
  if (e->is_integer()) {
    const long long n = e->numerator().to_long_long();
    if (n > 0 && n % 2 == 0) {
      if (base_nz) return positive_value();
      switch (prop) {
        case Property::Negative: return TruthValue::False;
        case Property::NonNegative: return TruthValue::True;
        default: return TruthValue::Unknown;
      }
    }
    if (n < 0 && n % 2 == 0) {
      if (base_nz || base_pos || base_neg) return positive_value();  // 1/(nonzero^even) > 0
      return TruthValue::Unknown;
    }
    // Odd integer exponent: sign follows base, but through a negative
    // exponent a weak (>=0 / <=0) base sign does not transfer (0 is a pole).
    if (n < 0 && !base_pos && !base_neg && !base_nz) return TruthValue::Unknown;
    return sign_of_base(true);  // odd integer exponent: sign follows base
  }
  const long long p = e->numerator().to_long_long();
  const long long q = e->denominator().to_long_long();
  const bool exp_positive = e->sign() > 0;
  if (q % 2 == 1) {  // odd denominator: real root, sign preserved
    if (p % 2 == 0) {
      if (exp_positive) {
        if (base_nz) return positive_value();
        switch (prop) {
          case Property::Negative: return TruthValue::False;
          case Property::NonNegative: return TruthValue::True;
          default: return TruthValue::Unknown;
        }
      }
      if (base_nz || base_pos || base_neg) return positive_value();
      return TruthValue::Unknown;
    }
    // p odd, odd denominator: sign follows base; weak base sign does not
    // transfer through a negative exponent (pole at 0).
    if (!exp_positive && !base_pos && !base_neg && !base_nz) return TruthValue::Unknown;
    return sign_of_base(true);
  }
  // Even denominator: principal branch, defined for base >= 0 only.
  if (base_pos) return positive_value();
  if (base_neg) return TruthValue::Unknown;  // undefined in R (conservative, never Negative)
  if (p % 2 == 0 && exp_positive) {
    switch (prop) {
      case Property::Negative: return TruthValue::False;
      case Property::NonNegative: return TruthValue::True;
      default: return TruthValue::Unknown;
    }
  }
  return TruthValue::Unknown;
}

enum class FactorSign { Positive, Negative, NonNegative, NonPositive, Zero, NonZero, Unknown };
FactorSign factor_sign(const Expression& factor, const Assumptions& assumptions) {
  if (prove(factor, Property::Positive, assumptions) == TruthValue::True) return FactorSign::Positive;
  if (prove(factor, Property::Negative, assumptions) == TruthValue::True) return FactorSign::Negative;
  if (is_zero_proved(factor, assumptions)) return FactorSign::Zero;
  if (prove(factor, Property::NonNegative, assumptions) == TruthValue::True) return FactorSign::NonNegative;
  if (prove(factor, Property::NonPositive, assumptions) == TruthValue::True) return FactorSign::NonPositive;
  if (prove(factor, Property::NonZero, assumptions) == TruthValue::True) return FactorSign::NonZero;
  return FactorSign::Unknown;
}
// mul_sign: parity of negative-side factors over proved factor signs.
// All-strict factors decide Positive/Negative; weak (>=0 / <=0) factors
// decide only the weak side (a weak factor may be zero, so strictness is
// never inherited from a strict sibling); a NonZero factor of unknown
// direction keeps only NonZero when every factor is nonzero.
TruthValue mul_sign(const Expression& expr, Property prop, const Assumptions& assumptions) {
  if (expr.type() != identity_of(AlgebraicNodeType::Mul) || ast_arg_count(expr) == 0) return TruthValue::Unknown;
  bool any_unknown = false, any_zero = false, any_weak = false;
  bool all_strict = true, all_sign_known = true, all_nonzero = true;
  int negative_side = 0;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    const FactorSign s = factor_sign(ast_arg_at(expr, i), assumptions);
    switch (s) {
      case FactorSign::Positive: break;
      case FactorSign::Negative: ++negative_side; break;
      case FactorSign::NonNegative: any_weak = true; all_strict = false; break;
      case FactorSign::NonPositive: any_weak = true; ++negative_side; all_strict = false; break;
      case FactorSign::Zero: any_zero = true; all_strict = false; all_sign_known = false; all_nonzero = false; break;
      case FactorSign::NonZero: all_strict = false; all_sign_known = false; break;
      case FactorSign::Unknown: any_unknown = true; all_strict = false; all_sign_known = false; all_nonzero = false; break;
    }
  }
  if (any_unknown) return TruthValue::Unknown;
  if (any_zero) {
    switch (prop) {
      case Property::Positive: case Property::Negative: case Property::NonZero: return TruthValue::False;
      case Property::NonNegative: case Property::NonPositive: return TruthValue::True;
      default: return TruthValue::Unknown;
    }
  }
  if (all_strict) {
    const bool negative = (negative_side % 2 != 0);
    switch (prop) {
      case Property::Positive: return negative ? TruthValue::False : TruthValue::True;
      case Property::Negative: return negative ? TruthValue::True : TruthValue::False;
      case Property::NonNegative: return negative ? TruthValue::False : TruthValue::True;
      case Property::NonPositive: return negative ? TruthValue::True : TruthValue::False;
      case Property::NonZero: return TruthValue::True;
      default: return TruthValue::Unknown;
    }
  }
  if (all_sign_known) {  // weak factors present: weak side only
    const bool negative_side_parity = (negative_side % 2 != 0);
    switch (prop) {
      case Property::NonNegative: return negative_side_parity ? TruthValue::Unknown : TruthValue::True;
      case Property::NonPositive: return negative_side_parity ? TruthValue::True : TruthValue::Unknown;
      case Property::Positive: return negative_side_parity ? TruthValue::False : TruthValue::Unknown;
      case Property::Negative: return negative_side_parity ? TruthValue::Unknown : TruthValue::False;
      default: return TruthValue::Unknown;
    }
  }
  if (all_nonzero) return prop == Property::NonZero ? TruthValue::True : TruthValue::Unknown;
  return TruthValue::Unknown;
}

}  // namespace

// Forward declaration: the memoized wrapper below is the public entry;
// recursive calls inside prove_impl bind to it.
TruthValue prove(const Expression& expr, Property prop, const Assumptions& assumptions);

TruthValue prove_impl(const Expression& expr, Property prop, const Assumptions& assumptions) {
  if (expr.is_null()) return prop == Property::Defined ? TruthValue::False : TruthValue::Unknown;
  if (const auto r = expr.try_rational()) {
    switch (prop) {
      case Property::Positive: return r->sign() > 0 ? TruthValue::True : (r->sign() <= 0 ? TruthValue::False : TruthValue::Unknown);
      case Property::Negative: return r->sign() < 0 ? TruthValue::True : TruthValue::False;
      case Property::NonNegative: return !r->is_negative() ? TruthValue::True : TruthValue::False;
      case Property::NonPositive: return !rat_pos(*r) ? TruthValue::True : TruthValue::False;
      case Property::NonZero: return r->is_zero() ? TruthValue::False : TruthValue::True;
      case Property::Real: return TruthValue::True;
      case Property::Integer: return r->is_integer() ? TruthValue::True : TruthValue::False;
      case Property::Defined: return TruthValue::True;
    }
  }
  if (expr.type() == identity_of(AtomicNodeType::Constant)) {
    if (is_constant_named(expr, "pi") || is_constant_named(expr, "e")) {
      switch (prop) {
        case Property::Positive: case Property::NonNegative: case Property::NonZero: case Property::Real: case Property::Defined: return TruthValue::True;
        case Property::Negative: case Property::NonPositive: case Property::Integer: return TruthValue::False;
      }
    }
    if (prop == Property::Real || prop == Property::Integer) return TruthValue::Unknown;
  }
  if (is_complex_number(expr) && (prop == Property::Real || prop == Property::Integer))
    return TruthValue::False;
  switch (prop) {
    case Property::Positive: {
      if (assumptions.has_positive(expr)) return TruthValue::True;
      if (const TruthValue v = pow_sign(expr, prop, assumptions); v != TruthValue::Unknown) return v;
      if (const TruthValue v = mul_sign(expr, prop, assumptions); v != TruthValue::Unknown) return v;
      if (expr.type() == identity_of(AlgebraicNodeType::Mul)) {
        bool all_pos = ast_arg_count(expr) > 0;
        for (std::size_t i = 0; i < ast_arg_count(expr) && all_pos; ++i)
          all_pos = prove(ast_arg_at(expr, i), Property::Positive, assumptions) == TruthValue::True;
        if (all_pos) return TruthValue::True;
      }
      if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
        const auto e = ast_arg_at(expr, 1).try_rational();
        if (e && e->is_integer() && e->numerator().fits_long_long()) {
          const long long n = e->numerator().to_long_long();
          if (n > 0 && n % 2 == 0 && prove(ast_arg_at(expr, 0), Property::NonZero, assumptions) == TruthValue::True)
            return TruthValue::True;
          if (n > 0 && prove(ast_arg_at(expr, 0), Property::Positive, assumptions) == TruthValue::True)
            return TruthValue::True;
        }
      }
      if (expr.type() == identity_of(FunctionalNodeType::Fn) && expr.fn_kind() == FnKind::Abs && ast_arg_count(expr) == 1 &&
          prove(ast_arg_at(expr, 0), Property::NonZero, assumptions) == TruthValue::True)
        return TruthValue::True;
      // Sum: every term NonNegative and at least one term Positive. Covers
      // SOS + strict term (x^2+y^2+1) via the termwise rules below.
      if (expr.type() == identity_of(AlgebraicNodeType::Add) && ast_arg_count(expr) > 0) {
        bool all_nn = true; bool any_pos = false;
        for (std::size_t i = 0; i < ast_arg_count(expr) && all_nn; ++i) {
          if (prove(ast_arg_at(expr, i), Property::NonNegative, assumptions) != TruthValue::True) { all_nn = false; break; }
          if (prove(ast_arg_at(expr, i), Property::Positive, assumptions) == TruthValue::True) any_pos = true;
        }
        if (all_nn && any_pos) return TruthValue::True;
      }
      // linear + sqrt(quad): quad - linear^2 constante > 0 => sqrt(quad) > |linear|.
      if (expr.type() == identity_of(AlgebraicNodeType::Add) && ast_arg_count(expr) == 2) {
        for (int order = 0; order < 2; ++order) {
          const Expression& pow_term = ast_arg_at(expr, static_cast<std::size_t>(order));
          const Expression& lin_term = ast_arg_at(expr, static_cast<std::size_t>(1 - order));
          if (pow_term.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(pow_term) != 2) continue;
          const auto half = ast_arg_at(pow_term, 1).try_rational();
          if (!half || *half != Rational{1, 2}) continue;
          const auto qc = quadratic_coeffs(ast_arg_at(pow_term, 0));
          const auto lc = quadratic_coeffs(lin_term);
          if (!qc || !lc || !(*lc)[2].is_zero()) continue;   // linear: A == 0
          const Rational diff_a = canon_rat_sub((*qc)[2], canon_rat_mul((*lc)[1], (*lc)[1]));
          const Rational diff_b = canon_rat_sub((*qc)[1], canon_rat_mul(Rational{2}, canon_rat_mul((*lc)[0], (*lc)[1])));
          const Rational diff_c = canon_rat_sub((*qc)[0], canon_rat_mul((*lc)[0], (*lc)[0]));
          if (diff_a.is_zero() && diff_b.is_zero() && diff_c.sign() > 0) return TruthValue::True;
        }
      }
      if (quad_completion(expr) == QuadCompletion::Positive) return TruthValue::True;
      // General SOS (univariate degree <= 12, multivariate <= 4, quinary/senary/septenary/octonary/nonary/decary/undecary/duodecary/tredecimary/tetradecimary/pentadecimary/hexadecimary/heptadecimary/octodecimary/nonadecimary/vicenesimal/unvicenesimal/enneadecimary/icosaedric/unicosaedric/vicosaedric/unvicosaedric/heptavigesimal/octavigesimal <= 2): a positive-definite Gram
      // matrix proves strict positivity (v contains 1). This is the fallback
      // after quad_completion above, now including the trivariate case.
      if (gram_sos_nonnegative(expr, true)) return TruthValue::True;
      const Interval iv = interval_of(expr, assumptions);
      if (interval_above_zero(iv)) return TruthValue::True;
      if (iv.hi && (rat_neg(*iv.hi) || iv.hi->is_zero())) return TruthValue::False;
      return TruthValue::Unknown;
    }
    case Property::Negative: {
      if (assumptions.has_negative(expr)) return TruthValue::True;
      if (const TruthValue v = pow_sign(expr, prop, assumptions); v != TruthValue::Unknown) return v;
      if (const TruthValue v = mul_sign(expr, prop, assumptions); v != TruthValue::Unknown) return v;
      // Sum: every term NonPositive and at least one term Negative (dual of Positive).
      if (expr.type() == identity_of(AlgebraicNodeType::Add) && ast_arg_count(expr) > 0) {
        bool all_np = true; bool any_neg = false;
        for (std::size_t i = 0; i < ast_arg_count(expr) && all_np; ++i) {
          if (prove(ast_arg_at(expr, i), Property::NonPositive, assumptions) != TruthValue::True) { all_np = false; break; }
          if (prove(ast_arg_at(expr, i), Property::Negative, assumptions) == TruthValue::True) any_neg = true;
        }
        if (all_np && any_neg) return TruthValue::True;
      }
      if (expr.type() == identity_of(AlgebraicNodeType::Mul)) {
        int negs = 0; bool rest_pos = ast_arg_count(expr) > 0;
        for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
          const auto v = prove(ast_arg_at(expr, i), Property::Negative, assumptions);
          if (v == TruthValue::True) ++negs;
          else if (prove(ast_arg_at(expr, i), Property::Positive, assumptions) != TruthValue::True) rest_pos = false;
        }
        if (negs == 1 && rest_pos) return TruthValue::True;
      }
      const Interval iv = interval_of(expr, assumptions);
      if (interval_below_zero(iv)) return TruthValue::True;
      if (iv.lo && rat_pos(*iv.lo)) return TruthValue::False;
      return TruthValue::Unknown;
    }
    case Property::NonNegative: {
      // Declared predicates first: nonnegative(x) (and positive(x), which
      // has_nonnegative already covers) prove NonNegative directly.
      if (assumptions.has_nonnegative(expr)) return TruthValue::True;
      if (const TruthValue v = pow_sign(expr, prop, assumptions); v != TruthValue::Unknown) return v;
      if (const TruthValue v = mul_sign(expr, prop, assumptions); v != TruthValue::Unknown) return v;
      // SOS certificate: squares of polynomials, scaled squares, and Add
      // of such terms (x^2+y^2, (x+y)^2+1). x^2-y^2 is refused here.
      if (is_sos_nonnegative(expr)) return TruthValue::True;
      // Completing the square: expanded squares (x^2+2xy+y^2) and general
      // univariate/bivariate quadratics with non-negative remainder.
      if (quad_completion(expr) != QuadCompletion::None) return TruthValue::True;
      // General SOS (univariate degree <= 12, multivariate <= 4, quinary/senary/septenary/octonary/nonary/decary/undecary/duodecary/tredecimary/tetradecimary/pentadecimary/hexadecimary/heptadecimary/octodecimary/nonadecimary/vicenesimal/unvicenesimal/enneadecimary/icosaedric/unicosaedric/vicosaedric/unvicosaedric/heptavigesimal/octavigesimal <= 2): a PSD Gram matrix proves
      // NonNegative when the decomposition closes. Fallback after is_sos /
      // quad_completion above, now including the trivariate case.
      if (gram_sos_nonnegative(expr, false)) return TruthValue::True;
      // Sum of NonNegative terms (generalises SOS to exp/abs/sin^2 terms).
      if (expr.type() == identity_of(AlgebraicNodeType::Add) && ast_arg_count(expr) > 0) {
        bool all_nn = true;
        for (std::size_t i = 0; i < ast_arg_count(expr) && all_nn; ++i)
          all_nn = prove(ast_arg_at(expr, i), Property::NonNegative, assumptions) == TruthValue::True;
        if (all_nn) return TruthValue::True;
      }
      if (expr.type() == identity_of(AlgebraicNodeType::Mul)) {
        bool all_nn = ast_arg_count(expr) > 0;
        for (std::size_t i = 0; i < ast_arg_count(expr) && all_nn; ++i)
          all_nn = prove(ast_arg_at(expr, i), Property::NonNegative, assumptions) == TruthValue::True;
        if (all_nn) return TruthValue::True;
        int negs = 0; bool rest_np = ast_arg_count(expr) > 0;
        for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
          if (prove(ast_arg_at(expr, i), Property::Negative, assumptions) == TruthValue::True) ++negs;
          else if (prove(ast_arg_at(expr, i), Property::NonPositive, assumptions) != TruthValue::True) rest_np = false;
        }
        if (negs == 1 && rest_np) return TruthValue::True;
      }
      if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
        const auto e = ast_arg_at(expr, 1).try_rational();
        if (e && e->is_integer() && e->numerator().fits_long_long()) {
          const long long n = e->numerator().to_long_long();
          if (n > 0 && n % 2 == 0) return TruthValue::True;
        }
        // Racional positivo p/q: p par => (x^(1/q))^2 >= 0; q == 2 => raiz
        // principal (pow(x,1/2), pow(x,3/2), ...), ramo nao-negativo em R.
        if (e && e->sign() > 0 && e->numerator().fits_long_long() && e->denominator().fits_long_long()) {
          if (e->numerator().to_long_long() % 2 == 0) return TruthValue::True;
          // REVIEW(defect)[confirmed]: Pow(-1, 1/2) (denominator 2, negative base) -> NonNegative True; expected Unknown (principal sqrt is i, not real >= 0).
          if (e->denominator().to_long_long() == 2) return TruthValue::True;
        }
      }
      const Interval iv = interval_of(expr, assumptions);
      if (iv.lo && !rat_neg(*iv.lo)) return TruthValue::True;
      if (iv.hi && (rat_neg(*iv.hi) || (iv.hi->is_zero() && iv.hi_strict))) return TruthValue::False;
      return TruthValue::Unknown;
    }
    case Property::NonPositive: {
      // Declared predicates: negative(x) / less(x, c<=0) prove NonPositive.
      if (has_nonpositive_assumption(expr, assumptions)) return TruthValue::True;
      if (const TruthValue v = pow_sign(expr, prop, assumptions); v != TruthValue::Unknown) return v;
      if (const TruthValue v = mul_sign(expr, prop, assumptions); v != TruthValue::Unknown) return v;
      // Sum of NonPositive terms (dual of NonNegative).
      if (expr.type() == identity_of(AlgebraicNodeType::Add) && ast_arg_count(expr) > 0) {
        bool all_np = true;
        for (std::size_t i = 0; i < ast_arg_count(expr) && all_np; ++i)
          all_np = prove(ast_arg_at(expr, i), Property::NonPositive, assumptions) == TruthValue::True;
        if (all_np) return TruthValue::True;
      }
      if (expr.type() == identity_of(AlgebraicNodeType::Mul)) {
        bool all_np = ast_arg_count(expr) > 0;
        for (std::size_t i = 0; i < ast_arg_count(expr) && all_np; ++i)
          all_np = prove(ast_arg_at(expr, i), Property::NonPositive, assumptions) == TruthValue::True;
        if (all_np) return TruthValue::True;
        int negs = 0; bool rest_nn = ast_arg_count(expr) > 0;
        for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
          if (prove(ast_arg_at(expr, i), Property::Negative, assumptions) == TruthValue::True) ++negs;
          else if (prove(ast_arg_at(expr, i), Property::NonNegative, assumptions) != TruthValue::True) rest_nn = false;
        }
        if (negs == 1 && rest_nn) return TruthValue::True;
      }
      const Interval iv = interval_of(expr, assumptions);
      if (iv.hi && !rat_pos(*iv.hi)) return TruthValue::True;
      if (iv.lo && rat_pos(*iv.lo)) return TruthValue::False;
      return TruthValue::Unknown;
    }
    case Property::NonZero: {
      if (assumptions.has_nonzero(expr)) return TruthValue::True;
      if (prove(expr, Property::Positive, assumptions) == TruthValue::True ||
          prove(expr, Property::Negative, assumptions) == TruthValue::True) return TruthValue::True;
      if (expr.type() == identity_of(AlgebraicNodeType::Mul)) {
        bool all_nz = ast_arg_count(expr) > 0;
        for (std::size_t i = 0; i < ast_arg_count(expr) && all_nz; ++i)
          all_nz = prove(ast_arg_at(expr, i), Property::NonZero, assumptions) == TruthValue::True;
        if (all_nz) return TruthValue::True;
        for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
          if (is_zero_proved(ast_arg_at(expr, i), assumptions)) return TruthValue::False;
      }
      if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
        if (ast_arg_at(expr, 1).try_rational() &&
            prove(ast_arg_at(expr, 0), Property::NonZero, assumptions) == TruthValue::True) return TruthValue::True;
      }
      // REVIEW(defect)[confirmed]: prove(cosh(I*pi/2), NonZero) -> True; expected Unknown (cosh(i*pi/2) = 0, Cosh has complex zeros).
      if (expr.type() == identity_of(FunctionalNodeType::Fn) &&
          (expr.fn_kind() == FnKind::Exp || expr.fn_kind() == FnKind::Cosh)) return TruthValue::True;
      if (is_zero_proved(expr, assumptions)) return TruthValue::False;
      return TruthValue::Unknown;
    }
    case Property::Real: {
      if (assumptions.has_real(expr) || assumptions.has_integer(expr) || assumptions.has_positive(expr) ||
          assumptions.has_negative(expr) || assumptions.has_nonnegative(expr)) return TruthValue::True;
      if (expr.type() == identity_of(AlgebraicNodeType::Add) || expr.type() == identity_of(AlgebraicNodeType::Mul)) {
        bool all = ast_arg_count(expr) > 0; bool any_false = false;
        for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
          const auto v = prove(ast_arg_at(expr, i), Property::Real, assumptions);
          if (v != TruthValue::True) all = false;
          if (v == TruthValue::False) any_false = true;
        }
        // REVIEW(defect)[confirmed]: Add/Mul Real: one child False -> whole False, but i + (-1)*i is real; expected Unknown (cancellation across children).
        return all ? TruthValue::True : (any_false ? TruthValue::False : TruthValue::Unknown);
      }
      if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
        const auto e = ast_arg_at(expr, 1).try_rational();
        if (e && e->is_integer() && prove(ast_arg_at(expr, 0), Property::Real, assumptions) == TruthValue::True)
          return TruthValue::True;
        if (e && prove(ast_arg_at(expr, 0), Property::Positive, assumptions) == TruthValue::True)
          return TruthValue::True;
        return TruthValue::Unknown;
      }
      if (expr.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(expr) == 1) {
        const auto arg = ast_arg_at(expr, 0);
        switch (expr.fn_kind()) {
          case FnKind::Sin: case FnKind::Cos: case FnKind::Tan: case FnKind::Exp: case FnKind::Sinh:
          case FnKind::Cosh: case FnKind::Tanh: case FnKind::ArcSin: case FnKind::ArcCos: case FnKind::ArcTan:
          case FnKind::Abs: case FnKind::Sign:
            return prove(arg, Property::Real, assumptions);
          case FnKind::Log:
            return prove(arg, Property::Positive, assumptions) == TruthValue::True ? TruthValue::True : TruthValue::Unknown;
          default: break;
        }
      }
      return TruthValue::Unknown;
    }
    case Property::Integer: {
      if (assumptions.has_integer(expr)) return TruthValue::True;
      if (expr.type() == identity_of(AlgebraicNodeType::Add) || expr.type() == identity_of(AlgebraicNodeType::Mul)) {
        bool all = ast_arg_count(expr) > 0; bool any_false = false;
        for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
          const auto v = prove(ast_arg_at(expr, i), Property::Integer, assumptions);
          if (v != TruthValue::True) all = false;
          if (v == TruthValue::False) any_false = true;
        }
        // REVIEW(defect)[confirmed]: Add/Mul Integer: one child False -> whole False, but 1/2+1/2 and (1/2)*2 are integers; expected True (or Unknown without compensating analysis).
        return all ? TruthValue::True : (any_false ? TruthValue::False : TruthValue::Unknown);
      }
      if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
        const auto e = ast_arg_at(expr, 1).try_rational();
        if (e && e->is_integer() && prove(ast_arg_at(expr, 0), Property::Integer, assumptions) == TruthValue::True)
          return TruthValue::True;
      }
      return TruthValue::Unknown;
    }
    case Property::Defined: {
      if (expr.type() == identity_of(AtomicNodeType::Symbol) || expr.type() == identity_of(AtomicNodeType::Constant))
        return TruthValue::True;
      if (expr.type() == identity_of(AlgebraicNodeType::Add) || expr.type() == identity_of(AlgebraicNodeType::Mul)) {
        bool all = ast_arg_count(expr) > 0;
        for (std::size_t i = 0; i < ast_arg_count(expr) && all; ++i)
          all = prove(ast_arg_at(expr, i), Property::Defined, assumptions) == TruthValue::True;
        return all ? TruthValue::True : TruthValue::Unknown;
      }
      if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
        const auto e = ast_arg_at(expr, 1).try_rational();
        const auto base = ast_arg_at(expr, 0);
        if (e && e->is_negative() && prove(base, Property::NonZero, assumptions) == TruthValue::True) return TruthValue::True;
        if (e && e->is_negative() && is_zero_proved(base, assumptions)) return TruthValue::False;
        if (e && !e->is_negative() && !e->is_zero() && prove(base, Property::Defined, assumptions) == TruthValue::True) return TruthValue::True;
        if (e && e->is_zero() && is_zero_proved(base, assumptions)) return TruthValue::False;  // 0^0
        return TruthValue::Unknown;
      }
      if (expr.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(expr) == 1) {
        const auto arg = ast_arg_at(expr, 0);
        if (prove(arg, Property::Defined, assumptions) != TruthValue::True) return TruthValue::Unknown;
        switch (expr.fn_kind()) {
          case FnKind::Log:
            if (prove(arg, Property::Positive, assumptions) == TruthValue::True) return TruthValue::True;
            if (prove(arg, Property::Negative, assumptions) == TruthValue::True || is_zero_proved(arg, assumptions)) return TruthValue::False;
            return TruthValue::Unknown;
          case FnKind::Sin: case FnKind::Cos: case FnKind::Tan: case FnKind::Exp: case FnKind::Sinh:
          case FnKind::Cosh: case FnKind::Tanh: case FnKind::Abs: case FnKind::ArcSin: case FnKind::ArcCos:
          case FnKind::ArcTan: case FnKind::Sign:
            return TruthValue::True;
          default: break;
        }
      }
      return TruthValue::Unknown;
    }
  }
  return TruthValue::Unknown;
}

// Memoized wrapper for prove(): pure function of (expr, prop, assumptions).
// The heavy cost in the inequalities suite is the same subexpressions
// (x^2, x^4, constants, small monomials) being re-proven by every
// check's prove/decide/sign_of cascade. Cache only the assumptions-free
// case (the dominant one in tests); non-empty assumptions fall through
// to prove_impl directly. Thread-local, capped, most-recent-first.
TruthValue prove(const Expression& expr, Property prop, const Assumptions& assumptions) {
  if (!assumptions.items().empty()) return prove_impl(expr, prop, assumptions);
  struct Entry { Expression key; Property prop; TruthValue result; };
  static thread_local std::vector<Entry> cache;
  for (auto it = cache.rbegin(); it != cache.rend(); ++it)
    if (it->prop == prop && expr_equal(it->key, expr)) return it->result;
  const TruthValue result = prove_impl(expr, prop, assumptions);
  if (cache.size() >= 128u) cache.erase(cache.begin());
  cache.push_back(Entry{expr, prop, result});
  return result;
}

bool Assumptions::has_equal(const Expression& lhs, const Expression& rhs) const {
  return std::any_of(items_.begin(), items_.end(), [&](const Assumption& a) {
    return a.kind == PredicateKind::Equal && expr_equal(a.lhs, lhs) &&
           expr_equal(a.rhs, rhs);
  });
}

Assumptions conjunction(const Assumptions& a, const Assumptions& b) {
  std::vector<Assumption> merged = a.items();
  merged.insert(merged.end(), b.items().begin(), b.items().end());
  return Assumptions(std::move(merged));
}

Assumptions operator&&(const Assumptions& a, const Assumptions& b) {
  return conjunction(a, b);
}

#define SYMMATH_PREDICATE(fname, k)   \
  Assumption fname(const Expression& x) { \
    Assumption a;                      \
    a.kind = k;                        \
    a.subject = x;                     \
    return a;                          \
  }

SYMMATH_PREDICATE(real, PredicateKind::Real)
SYMMATH_PREDICATE(complex, PredicateKind::Complex)
SYMMATH_PREDICATE(imaginary, PredicateKind::Imaginary)
SYMMATH_PREDICATE(integer, PredicateKind::Integer)
SYMMATH_PREDICATE(positive, PredicateKind::Positive)
SYMMATH_PREDICATE(nonzero, PredicateKind::Nonzero)
SYMMATH_PREDICATE(negative, PredicateKind::Negative)
SYMMATH_PREDICATE(nonnegative, PredicateKind::Nonnegative)
/**
 * @details Fabrica uma hipótese de paridade para uma função abstrata.
 * @param kind Even ou Odd.
 * @param f Função declarada.
 * @return A hipótese em sucesso; erro InvalidArgument quando f não é função abstrata.
 */
Result<Assumption> make_function_parity(PredicateKind kind, const Expression& f) {
  // [ABSTRACT-S2F P1/P4] Só função ABSTRATA é sujeito legítimo de paridade: fn_identity
  // presente. Símbolo comum fica FORA ("n par" de INTEIRO é outra propriedade — sem canal
  // próprio hoje, recusado com motivo nomeado em vez deAmbiguidade silenciosa); função do
  // catálogo tem identidade CONHECIDA pelo motor (sin ímpar etc.) e um predicado que a
  // contradiz nunca entra calado — mesma classe do bug collapse_hit, barrada na entrada.
  if (!is_custom_function(f))
    return Error{FailureKind::InvalidArgument,
                 FailureDetail::EvenOddSujeitoPrecisaSerFuncaoAbstrataFnComIdentidade};
  Assumption a;
  a.kind = kind;
  a.subject = f;
  return a;
}

Result<Assumption> even(const Expression& f) { return make_function_parity(PredicateKind::Even, f); }
Result<Assumption> odd(const Expression& f) { return make_function_parity(PredicateKind::Odd, f); }

// [DEC-33 O1] Escopo OBRIGATÓRIO validado na fábrica: sujeito e escopo nulos => reject() nomeado
// (canal da casa; nunca exceção, nunca valor silencioso). Claim global sem escopo é S1 esperando
// acontecer — sin não é injetora em R, exp não é injetora em C — logo o escopo é condição de
// existência do item. Sujeito NATIVO é permitido AQUI (ao contrário da paridade): propriedade com
// escopo declarado é axioma legítimo do usuário (sin é injetora em qualquer intervalo monótono).
Result<Assumption> injective(const Expression& f, const Expression& domain) {
  if (f.is_null()) return Error{FailureKind::InvalidArgument, FailureDetail::InjectiveSujeitoNulo};
  if (domain.is_null())
    return Error{FailureKind::InvalidArgument,
                 FailureDetail::InjectiveDominioExplicitoObrigatorioClaimGlobalSemEscopoRecusada};
  Assumption a;
  a.kind = PredicateKind::Injective;
  a.subject = f;
  a.lhs = domain;   // escopo no campo lhs existente — zero mudança de struct (padrão periodic)
  return a;
}

/**
 * @details Fabrica uma hipótese de monotonicidade exigindo os dois limites.
 * @param kind Increasing ou Decreasing.
 * @param nome Nome usado nos motivos de recusa.
 * @param f Função declarada.
 * @param lo Limite inferior.
 * @param hi Limite superior.
 * @return A hipótese em sucesso; erro InvalidArgument quando sujeito ou limites são nulos.
 */
Result<Assumption> make_monotone(PredicateKind kind, const char* /*nome*/, const Expression& f,
                         const Expression& lo, const Expression& hi) {
  // FailureDetail distingue as duas fábricas (enum, não literal).
  const bool increasing = kind == PredicateKind::Increasing;
  if (f.is_null())
    return Error{FailureKind::InvalidArgument,
                 increasing ? FailureDetail::IncreasingOnSujeitoNulo
                            : FailureDetail::DecreasingOnSujeitoNulo};
  if (lo.is_null() || hi.is_null())
    return Error{FailureKind::InvalidArgument,
                 increasing ? FailureDetail::IncreasingOnIntervaloExigeOsDoisLimitesNaoNulos
                            : FailureDetail::DecreasingOnIntervaloExigeOsDoisLimitesNaoNulos};
  Assumption a;
  a.kind = kind;
  a.subject = f;
  a.lhs = lo;
  a.rhs = hi;
  return a;
}

Result<Assumption> increasing_on(const Expression& f, const Expression& lo, const Expression& hi) {
  return make_monotone(PredicateKind::Increasing, "increasing", f, lo, hi);
}
Result<Assumption> decreasing_on(const Expression& f, const Expression& lo, const Expression& hi) {
  return make_monotone(PredicateKind::Decreasing, "decreasing", f, lo, hi);
}

// [DIFF-OP] Fábrica da dependência declarada: escopo OBRIGATÓRIO validado na fábrica (mesma
// disciplina de injective — claim de dependência sem sujeito/variável é recusa NOMEADA,
// jamais item silencioso). Variável viaja em lhs (campo existente; padrão periodic/injective).
Result<Assumption> function_of(const Expression& f, const Expression& variable) {
  if (f.is_null()) return Error{FailureKind::InvalidArgument, FailureDetail::FunctionOfSujeitoNulo};
  if (variable.is_null())
    return Error{FailureKind::InvalidArgument,
                 FailureDetail::FunctionOfVariavelObrigatoriaDependenciaSemAlvoEhClaimVazio};
  Assumption a;
  a.kind = PredicateKind::FunctionOf;
  a.subject = f;
  a.lhs = variable;
  return a;
}

#undef SYMMATH_PREDICATE

// [ABSTRACT] QV2-8: período no campo lhs existente — zero mudança na struct pública.
// [ABSTRACT-S2F P2] T racional precisa ser POSITIVO (período <=0 não é período; T=0 colapsaria
// todo argumento). T Simbólico (pi etc.) é permitido sem prova aqui — o consumidor futuro valida.
Result<Assumption> periodic(const Expression& f, const Expression& period) {
  if (!is_custom_function(f))
    return Error{FailureKind::InvalidArgument,
                 FailureDetail::PeriodicSujeitoPrecisaSerFuncaoAbstrataFnComIdentidade};
  if (const auto t = period.try_rational())
    if (t->is_negative() || t->is_zero())
      return Error{FailureKind::InvalidArgument, FailureDetail::PeriodicPeriodoRacionalPrecisaSerPositivo};
  Assumption a;
  a.kind = PredicateKind::Periodic;
  a.subject = f;
  a.lhs = period;
  return a;
}

Assumption greater(const Expression& lhs, const Expression& rhs) {
  Assumption a;
  a.kind = PredicateKind::Greater;
  a.lhs = lhs;
  a.rhs = rhs;
  return a;
}

Assumption less(const Expression& lhs, const Expression& rhs) {
  Assumption a;
  a.kind = PredicateKind::Less;
  a.lhs = lhs;
  a.rhs = rhs;
  return a;
}

Assumption equal(const Expression& lhs, const Expression& rhs) {
  Assumption a;
  a.kind = PredicateKind::Equal;
  a.lhs = lhs;
  a.rhs = rhs;
  return a;
}

namespace {

// Fabrica validada compartilhada por greater/less/equal_checked (T-13): termino
// nulo e recusa InvalidArgument nomeada, como injective()/function_of().
Result<Assumption> checked_comparison(PredicateKind kind, FailureDetail detail,
                                      const Expression& lhs, const Expression& rhs) {
  if (lhs.is_null()) return Error{FailureKind::InvalidArgument, detail};
  if (rhs.is_null()) return Error{FailureKind::InvalidArgument, detail};
  Assumption a;
  a.kind = kind;
  a.lhs = lhs;
  a.rhs = rhs;
  return a;
}

}  // namespace

Result<Assumption> greater_checked(const Expression& lhs, const Expression& rhs) {
  return checked_comparison(PredicateKind::Greater, FailureDetail::GreaterCheckedNullTerm, lhs, rhs);
}

Result<Assumption> less_checked(const Expression& lhs, const Expression& rhs) {
  return checked_comparison(PredicateKind::Less, FailureDetail::LessCheckedNullTerm, lhs, rhs);
}

Result<Assumption> equal_checked(const Expression& lhs, const Expression& rhs) {
  return checked_comparison(PredicateKind::Equal, FailureDetail::EqualCheckedNullTerm, lhs, rhs);
}

Assumptions assumptions(std::initializer_list<Assumption> items) { return Assumptions(items); }

// ===== Simplificador genérico de predicados [PRED-SIMPL] ===================================
// Implementação de simplify_conditions(). Convenções: "true" = item omitido;
// "false" = SimplifiedConditions::unsatisfiable (a coleção original é preservada
// pelos sítios de publicação — ver integrate.cpp/ode_exact.cpp). Só equivalências
// reais; sujeito nulo ou fora das formas volta verbatim (fail-closed).
namespace {

bool is_fn_of(const Expression& e, FnKind kind, std::size_t arity) {
  return !e.is_null() && e.type() == identity_of(FunctionalNodeType::Fn) &&
         e.fn_kind() == kind && e.args().size() == arity;
}
bool is_pow_of(const Expression& e, Expression* base, Expression* exponent) {
  if (e.is_null() || e.type() != identity_of(AlgebraicNodeType::Pow)) return false;
  const auto args = e.args();
  if (args.size() != 2u) return false;
  if (base) *base = args[0];
  if (exponent) *exponent = args[1];
  return true;
}
bool is_positive_even_integer(const Rational& r) {
  if (!r.is_integer() || r.sign() <= 0) return false;
  const auto numerator = r.numerator();
  return numerator.fits_long_long() && (numerator.to_long_long() % 2LL == 0LL);
}
bool same_assumption(const Assumption& a, const Assumption& b) {
  return a.kind == b.kind && expr_equal(a.subject, b.subject) && expr_equal(a.lhs, b.lhs) &&
         expr_equal(a.rhs, b.rhs);
}

struct ItemRewrite {
  bool unsatisfiable = false;
  std::vector<Assumption> items;  // vazia quando a regra prova "true"
};

// Reescreve UM item; recursão apenas sobre sujeitos estritamente menores
// (base de Abs/Pow, fatores de Mul), logo termina. Itens decidíveis em
// racionais são avaliados: true sai, false é unsatisfiable.
ItemRewrite expand_item(const Assumption& item) {
  using Kind = PredicateKind;
  auto keep = [&]() { return ItemRewrite{false, {item}}; };
  auto drop_true = [&]() { return ItemRewrite{false, {}}; };
  switch (item.kind) {
    case Kind::Positive:
    case Kind::Nonnegative:
    case Kind::Negative:
    case Kind::Nonzero: {
      const Expression subject = item.subject;
      if (subject.is_null()) return keep();
      if (const auto literal = subject.try_rational()) {
        bool value = false;
        switch (item.kind) {
          case Kind::Positive: value = literal->sign() > 0; break;
          case Kind::Nonnegative: value = !literal->is_negative(); break;
          case Kind::Negative: value = literal->is_negative(); break;
          case Kind::Nonzero: value = !literal->is_zero(); break;
          default: break;
        }
        return ItemRewrite{!value, {}};  // true => drop; false => unsatisfiable
      }
      if (item.kind == Kind::Nonzero) {
        Expression inner, exponent;
        if (is_fn_of(subject, FnKind::Exp, 1u)) return drop_true();
        if (is_fn_of(subject, FnKind::Abs, 1u)) return expand_item(nonzero(subject.args().front()));
        if (is_pow_of(subject, &inner, &exponent)) {
          if (const auto exp = exponent.try_rational(); exp && !exp->is_zero())
            return expand_item(nonzero(inner));
        }
        if (subject.type() == identity_of(AlgebraicNodeType::Mul)) {
          ItemRewrite out;
          for (const Expression& factor : subject.args()) {
            const ItemRewrite part = expand_item(nonzero(factor));
            if (part.unsatisfiable) return ItemRewrite{true, {}};
            out.items.insert(out.items.end(), part.items.begin(), part.items.end());
          }
          return out;
        }
        return keep();
      }
      if (item.kind == Kind::Positive) {
        if (is_fn_of(subject, FnKind::Abs, 1u)) return expand_item(nonzero(subject.args().front()));
        if (is_fn_of(subject, FnKind::Exp, 1u)) return drop_true();
        Expression base, exponent;
        if (is_pow_of(subject, &base, &exponent)) {
          if (const auto exp = exponent.try_rational(); exp && is_positive_even_integer(*exp))
            return expand_item(nonzero(base));
        }
        return keep();
      }
      if (item.kind == Kind::Nonnegative) {
        if (is_fn_of(subject, FnKind::Abs, 1u) || is_fn_of(subject, FnKind::Exp, 1u)) return drop_true();
        Expression base, exponent;
        if (is_pow_of(subject, &base, &exponent)) {
          if (const auto exp = exponent.try_rational(); exp && is_positive_even_integer(*exp))
            return drop_true();
        }
        return keep();
      }
      return keep();  // Negative: sem regra estrutural na tabela
    }
    case Kind::Greater:
    case Kind::Less:
    case Kind::Equal: {
      const auto lhs = item.lhs.try_rational();
      const auto rhs = item.rhs.try_rational();
      if (lhs && rhs) {
        bool value = false;
        if (item.kind == Kind::Greater) value = *lhs > *rhs;
        else if (item.kind == Kind::Less) value = *lhs < *rhs;
        else value = *lhs == *rhs;
        return ItemRewrite{!value, {}};
      }
      return keep();
    }
    default:
      return keep();
  }
}

bool is_positive_like(const Assumption& a, const Expression& subject) {
  if (a.kind == PredicateKind::Positive && !a.subject.is_null() && expr_equal(a.subject, subject))
    return true;
  if (a.kind == PredicateKind::Greater && !a.lhs.is_null() && expr_equal(a.lhs, subject))
    if (const auto bound = a.rhs.try_rational()) return bound->is_zero();
  return false;
}
bool is_negative_like(const Assumption& a, const Expression& subject) {
  if (a.kind == PredicateKind::Negative && !a.subject.is_null() && expr_equal(a.subject, subject))
    return true;
  if (a.kind == PredicateKind::Less && !a.lhs.is_null() && expr_equal(a.lhs, subject))
    if (const auto bound = a.rhs.try_rational()) return bound->is_zero();
  return false;
}
}  // namespace

SimplifiedConditions simplify_conditions(const Assumptions& conditions) {
  std::vector<Assumption> items;
  for (const Assumption& item : conditions.items()) {
    const ItemRewrite rewritten = expand_item(item);
    if (rewritten.unsatisfiable) return SimplifiedConditions{true, Assumptions{}};
    items.insert(items.end(), rewritten.items.begin(), rewritten.items.end());
  }
  // Contradição de sinal no mesmo sujeito: positive && negative (incl. encodings
  // greater/less com 0). Conjunção falsa — reportada, nunca reescrita em vazio.
  for (const Assumption& candidate : items) {
    if (candidate.subject.is_null() && candidate.lhs.is_null()) continue;
    const Expression subject = !candidate.subject.is_null() ? candidate.subject : candidate.lhs;
    bool has_positive = false, has_negative = false;
    for (const Assumption& other : items) {
      has_positive = has_positive || is_positive_like(other, subject);
      has_negative = has_negative || is_negative_like(other, subject);
    }
    if (has_positive && has_negative) return SimplifiedConditions{true, Assumptions{}};
  }
  // nonnegative(x) && nonzero(x) -> positive(x) (antes de positive&&nonzero:
  // a promoção cria o positivo que depois remove o nonzero).
  {
    std::vector<Assumption> promoted;
    for (const Assumption& item : items) {
      if (item.kind != PredicateKind::Nonnegative || item.subject.is_null()) {
        promoted.push_back(item);
        continue;
      }
      bool has_nonzero = false;
      for (const Assumption& other : items)
        if (other.kind == PredicateKind::Nonzero && expr_equal(other.subject, item.subject))
          has_nonzero = true;
      if (has_nonzero) {
        Assumption upgraded = item;
        upgraded.kind = PredicateKind::Positive;
        promoted.push_back(upgraded);
      } else {
        promoted.push_back(item);
      }
    }
    items = std::move(promoted);
  }
  // positive(x) cobre nonzero(x) e nonnegative(x) no mesmo sujeito; dedup.
  std::vector<Assumption> kept;
  for (const Assumption& item : items) {
    if (item.kind == PredicateKind::Nonzero && !item.subject.is_null()) {
      bool covered = false;
      for (const Assumption& other : items)
        if (is_positive_like(other, item.subject)) covered = true;
      if (covered) continue;
    }
    if (item.kind == PredicateKind::Nonnegative && !item.subject.is_null()) {
      bool covered = false;
      for (const Assumption& other : items)
        if (other.kind == PredicateKind::Positive && expr_equal(other.subject, item.subject))
          covered = true;
      if (covered) continue;
    }
    bool duplicate = false;
    for (const Assumption& seen : kept)
      if (same_assumption(seen, item)) duplicate = true;
    if (!duplicate) kept.push_back(item);
  }
  return SimplifiedConditions{false, Assumptions(std::move(kept))};
}

// --- construtores inline extraídos do header (declarações ficam no .hpp) ---
Assumptions::Assumptions(std::vector<Assumption> items) : items_(std::move(items)) {}

Assumptions::Assumptions(std::initializer_list<Assumption> items) : items_(items) {}

}  // namespace symmath

template class std::vector<symmath::Assumption>;

// ESQUELETO: hipoteses sao comparadas por igualdade estrutural. A impressao vive
// no formatador (core/format.hpp), nunca aqui.
#include "internal/ast_args.hpp"
#include "internal/poly_canon.hpp"   // canon_rat_* — unica aritmetica racional canonica
#include "internal/unreachable.hpp"
#include "symmath/core/assumptions.hpp"
#include "symmath/core/constants.hpp"

#include "symmath/algebra/expand.hpp"  // completing-the-square: expand (x+y)^2 etc. before parsing
#include "symmath/core/trap.hpp"   // [ABSTRACT-S2F] reject() nas fabricas de paridade/periodicidade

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

// --- SOS (sum of squares) certificate helpers [L-INEQ residual] ---------------------
// A square term is: a Pow with a positive even integer exponent (any base,
// including a polynomial base such as (x+y)^2), a Mul with a positive rational
// coefficient whose non-rational factors pair up identically (x*x, (x+y)*(x+y),
// 2*x^2), or a single square factor scaled by a positive rational. An SOS
// expression is a rational constant >= 0, one square term, or an Add whose
// every term is SOS. A negative coefficient or an unpaired factor refuses:
// x^2-y^2 is NOT SOS (the -y^2 term is a negative square).
bool is_square_term(const Expression& term) {
  if (term.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(term) == 2) {
    const auto e = ast_arg_at(term, 1).try_rational();
    if (e && e->is_integer() && e->numerator().fits_long_long()) {
      const long long n = e->numerator().to_long_long();
      return n > 0 && n % 2 == 0;
    }
    return false;
  }
  if (term.type() != identity_of(AlgebraicNodeType::Mul)) return false;
  std::vector<Expression> factors;
  canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
  Rational coeff(1);
  std::vector<Expression> rest;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) coeff = canon_rat_mul(coeff, *literal);
    else rest.push_back(factor);
  }
  if (coeff.sign() <= 0 || rest.empty()) return false;
  if (rest.size() == 1u) return is_square_term(rest.front());
  // Remaining factors must pair up identically: each factor occurs an even
  // number of times (x*x, (x+y)*(x+y), x*x*y*y).
  std::vector<Expression> unmatched;
  for (const Expression& factor : rest) {
    bool paired = false;
    for (std::size_t i = 0; i < unmatched.size(); ++i) {
      if (expr_equal(unmatched[i], factor)) { unmatched.erase(unmatched.begin() + static_cast<long>(i)); paired = true; break; }
    }
    if (!paired) unmatched.push_back(factor);
  }
  return unmatched.empty();
}

bool is_sos_nonnegative(const Expression& expr) {
  if (const auto literal = expr.try_rational()) return !literal->is_negative();
  if (is_square_term(expr)) return true;
  if (expr.type() == identity_of(AlgebraicNodeType::Add)) {
    std::vector<Expression> terms;
    canon_flatten(expr, identity_of(AlgebraicNodeType::Add), terms);
    if (terms.empty()) return false;
    for (const Expression& term : terms) if (!is_sos_nonnegative(term)) return false;
    return true;
  }
  return false;
}

// --- Completing-the-square for univariate / bivariate quadratics [L-INEQ residual] ---
// is_sos_nonnegative above is syntactic: x^2+2*x*y+y^2+1 is NOT an Add of
// square terms. A quadratic a*x^2+b*x*y+c*y^2+d*x+e*y+f is recognised by
// sequential completion: pivot on x (when a>0) to a*(x+(b*y+d)/2a)^2 plus a
// quadratic in y alone, then complete that too. The final remainder is
// rational and exact: >0 => the form is a sum of squares plus a positive
// constant (Positive), >=0 => NonNegative. A negative Schur complement or
// remainder, a zero pivot with a surviving linear term, or a non-quadratic /
// >2-variable form returns None (conservative Unknown upstream, never a
// guessed sign). The symmetric y-pivot is used when a==0 and c>0.
enum class QuadCompletion { None, NonNegative, Positive };

QuadCompletion quad_completion(const Expression& expr) {
  const Expression expanded = expand(expr);
  if (expanded.is_null()) return QuadCompletion::None;
  struct QuadCoeffs {
    std::vector<Expression> symbols;  // at most 2, in first-seen order
    Rational a{Rational{0}};  // x^2
    Rational b{Rational{0}};  // x*y
    Rational c{Rational{0}};  // y^2
    Rational d{Rational{0}};  // x
    Rational e{Rational{0}};  // y
    Rational f{Rational{0}};  // constant
    std::optional<std::size_t> register_symbol(const Expression& sym) {
      for (std::size_t i = 0; i < symbols.size(); ++i)
        if (expr_equal(symbols[i], sym)) return i;
      if (symbols.size() >= 2u) return std::nullopt;
      symbols.push_back(sym);
      return symbols.size() - 1;
    }
  };
  QuadCoeffs qc;
  std::function<bool(const Expression&)> parse_term = [&](const Expression& term) -> bool {
    if (const auto lit = term.try_rational()) {
      qc.f = canon_rat_add(qc.f, *lit);
      return true;
    }
    if (term.type() == identity_of(AtomicNodeType::Symbol)) {
      const auto idx = qc.register_symbol(term);
      if (!idx) return false;
      if (*idx == 0u) qc.d = canon_rat_add(qc.d, Rational{1});
      else qc.e = canon_rat_add(qc.e, Rational{1});
      return true;
    }
    if (term.type() == identity_of(AlgebraicNodeType::Add)) {
      for (std::size_t i = 0; i < ast_arg_count(term); ++i)
        if (!parse_term(ast_arg_at(term, i))) return false;
      return true;
    }
    if (term.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(term) == 2) {
      const auto exp = ast_arg_at(term, 1).try_rational();
      const Expression base = ast_arg_at(term, 0);
      if (!exp || !exp->is_integer() || !exp->numerator().fits_long_long() ||
          base.type() != identity_of(AtomicNodeType::Symbol)) return false;
      const long long n = exp->numerator().to_long_long();
      const auto idx = qc.register_symbol(base);
      if (!idx) return false;
      if (n == 1) {
        if (*idx == 0u) qc.d = canon_rat_add(qc.d, Rational{1});
        else qc.e = canon_rat_add(qc.e, Rational{1});
      } else if (n == 2) {
        if (*idx == 0u) qc.a = canon_rat_add(qc.a, Rational{1});
        else qc.c = canon_rat_add(qc.c, Rational{1});
      } else return false;
      return true;
    }
    if (term.type() == identity_of(AlgebraicNodeType::Mul)) {
      std::vector<Expression> factors;
      canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
      Rational coeff{1};
      std::array<long long, 2> exps{0, 0};
      for (const Expression& factor : factors) {
        if (const auto lit = factor.try_rational()) {
          coeff = canon_rat_mul(coeff, *lit);
          continue;
        }
        if (factor.type() == identity_of(AtomicNodeType::Symbol)) {
          const auto idx = qc.register_symbol(factor);
          if (!idx) return false;
          exps[*idx] += 1;
          continue;
        }
        if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
          const auto exp = ast_arg_at(factor, 1).try_rational();
          const Expression base = ast_arg_at(factor, 0);
          if (!exp || !exp->is_integer() || !exp->numerator().fits_long_long() ||
              base.type() != identity_of(AtomicNodeType::Symbol)) return false;
          const auto idx = qc.register_symbol(base);
          if (!idx) return false;
          exps[*idx] += exp->numerator().to_long_long();
          continue;
        }
        return false;
      }
      if (exps[0] > 2 || exps[1] > 2 || exps[0] + exps[1] > 2) return false;
      if (exps[0] == 0 && exps[1] == 0) qc.f = canon_rat_add(qc.f, coeff);
      else if (exps[0] == 1 && exps[1] == 0) qc.d = canon_rat_add(qc.d, coeff);
      else if (exps[0] == 0 && exps[1] == 1) qc.e = canon_rat_add(qc.e, coeff);
      else if (exps[0] == 2 && exps[1] == 0) qc.a = canon_rat_add(qc.a, coeff);
      else if (exps[0] == 0 && exps[1] == 2) qc.c = canon_rat_add(qc.c, coeff);
      else if (exps[0] == 1 && exps[1] == 1) qc.b = canon_rat_add(qc.b, coeff);
      else return false;
      return true;
    }
    return false;
  };
  if (!parse_term(expanded)) return QuadCompletion::None;
  if (qc.symbols.empty())
    return qc.f.sign() > 0 ? QuadCompletion::Positive
                           : (!qc.f.is_negative() ? QuadCompletion::NonNegative : QuadCompletion::None);
  // Helper for the final one-variable completion: given leading coeff L>0,
  // linear coeff M and constant N (already shifted by the first pivot), the
  // remainder after completing L*t^2+M*t+N is N - M^2/(4L).
  auto finish_one_var = [](const Rational& leading, const Rational& linear,
                           const Rational& constant) -> QuadCompletion {
    if (leading.is_zero())
      return (linear.is_zero() && !constant.is_negative())
                 ? (constant.sign() > 0 ? QuadCompletion::Positive : QuadCompletion::NonNegative)
                 : QuadCompletion::None;
    if (leading.sign() < 0) return QuadCompletion::None;  // indefinite / unbounded below
    const Rational four_l = canon_rat_mul(Rational{4}, leading);
    const auto shift = canon_rat_div(canon_rat_mul(linear, linear), four_l);
    if (!shift) return QuadCompletion::None;
    const Rational remainder = canon_rat_sub(constant, *shift);
    return remainder.sign() > 0 ? QuadCompletion::Positive
                                : (!remainder.is_negative() ? QuadCompletion::NonNegative : QuadCompletion::None);
  };
  if (qc.symbols.size() == 1u) {
    if (qc.a.is_zero()) return finish_one_var(Rational{0}, qc.d, qc.f);  // linear only
    if (qc.a.sign() < 0) return QuadCompletion::None;
    return finish_one_var(qc.a, qc.d, qc.f);
  }
  // Bivariate: pivot on x when a>0, else on y when c>0.
  if (qc.a.sign() > 0) {
    const Rational four_a = canon_rat_mul(Rational{4}, qc.a);
    const Rational two_a = canon_rat_mul(Rational{2}, qc.a);
    // c' = c - b^2/(4a) = (4a*c - b^2)/(4a); e' = e - b*d/(2a); f' = f - d^2/(4a)
    const auto c_prime = canon_rat_div(canon_rat_sub(canon_rat_mul(four_a, qc.c), canon_rat_mul(qc.b, qc.b)), four_a);
    const auto be = canon_rat_div(canon_rat_mul(qc.b, qc.d), two_a);
    const auto dd = canon_rat_div(canon_rat_mul(qc.d, qc.d), four_a);
    if (!c_prime || !be || !dd) return QuadCompletion::None;
    const Rational e_prime = canon_rat_sub(qc.e, *be);
    const Rational f_prime = canon_rat_sub(qc.f, *dd);
    return finish_one_var(*c_prime, e_prime, f_prime);
  }
  if (qc.c.sign() > 0) {
    const Rational four_c = canon_rat_mul(Rational{4}, qc.c);
    const Rational two_c = canon_rat_mul(Rational{2}, qc.c);
    // Symmetric y-pivot: a' = a - b^2/(4c); d' = d - b*e/(2c); f' = f - e^2/(4c)
    const auto a_prime = canon_rat_div(canon_rat_sub(canon_rat_mul(four_c, qc.a), canon_rat_mul(qc.b, qc.b)), four_c);
    const auto be = canon_rat_div(canon_rat_mul(qc.b, qc.e), two_c);
    const auto ee = canon_rat_div(canon_rat_mul(qc.e, qc.e), four_c);
    if (!a_prime || !be || !ee) return QuadCompletion::None;
    const Rational d_prime = canon_rat_sub(qc.d, *be);
    const Rational f_prime = canon_rat_sub(qc.f, *ee);
    return finish_one_var(*a_prime, d_prime, f_prime);
  }
  return QuadCompletion::None;  // a,c <= 0: no positive pivot (b*x*y alone is unbounded below)
}

// --- General SOS via the Gram matrix [L-INEQ residual] ---
// Univariate degree <= 12 (basis [1, x, ..., x^m], m = degree/2), bivariate
// total degree <= 4 (basis [1, x, y, x^2, xy, y^2] for degree 4, [1, x, y]
// for degree 2), trivariate total degree <= 4 (basis
// [1, x, y, z, x^2, xy, xz, y^2, yz, z^2] for degree 4, [1, x, y, z] for
// degree 2), quadrivariate total degree <= 4 (basis
// [1, x, y, z, w, x^2, xy, xz, xw, y^2, yz, yw, z^2, zw, w^2] (15) for
// degree 4, [1, x, y, z, w] for degree 2), quinary total degree <= 2
// (basis [1, x, y, z, w, v], degree <= 1, for degree 2 only), senary
// total degree <= 2 (basis [1, x, y, z, w, v, u], degree <= 1, for
// degree 2 only), septenary total degree <= 2 (basis
// [1, x, y, z, w, v, u, t], degree <= 1, for degree 2 only), octonary
// total degree <= 2 (basis [1, x, y, z, w, v, u, t, s],
// degree <= 1, for degree 2 only) and nonary total degree <= 2
// (basis [1, x, y, z, w, v, u, t, s, r], degree <= 1, for
// degree 2 only) and decary total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q], degree <= 1, for
// degree 2 only) and undecary total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p], degree <= 1, for
// degree 2 only) and duodecary total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o], degree <= 1, for
// degree 2 only) and tredecimary total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n], degree <= 1, for
// degree 2 only) and tetradecimary total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m], degree <= 1, for
// degree 2 only) and pentadecimary total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l], degree <= 1, for
// degree 2 only) and hexadecimary total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k], degree <= 1, for
// degree 2 only) and heptadecimary total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j], degree <= 1, for
// degree 2 only) and octodecimary total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i], degree <= 1, for
// degree 2 only) and nonadecimary total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h], degree <= 1,
// for degree 2 only) and vicenesimal total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g], degree <= 1,
// for degree 2 only) and unvicenesimal total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g, f], degree <= 1,
// for degree 2 only) and enneadecimary total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g, f, e], degree <= 1,
// for degree 2 only) and icosaedric total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g, f, e, d], degree <= 1,
// for degree 2 only) and unicosaedric total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g, f, e, d, c], degree <= 1,
// for degree 2 only) and vicosaedric total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g, f, e, d, c, b], degree <= 1,
// for degree 2 only) and unvicosaedric total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g, f, e, d, c, b, a], degree <= 1,
// for degree 2 only) and 27-variable total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g, f, e, d, c, b, a, z], degree <= 1,
// for degree 2 only) and octavigesimal total degree <= 2 (basis
// [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g, f, e, d, c, b, a, z, y2], degree <= 1,
// for degree 2 only; symbols in first-seen order).
// The quinary degree-2 Gram
// has 21 symmetric variables and 21 equations, so its free dimension is
// 0 and no descent is needed; PSD is tested by exact rational symmetric
// elimination (see is_psd_elim below), never by enumerating the
// 2^21-1 principal minors. The senary degree-2 Gram is the same shape
// with 28 symmetric variables and 28 equations (the 21 degree-2
// monomials are row exponents, not basis functions), free dimension 0.
// The septenary degree-2 Gram is the same shape with 36 symmetric
// variables and 36 equations (28 of them degree-2 row monomials),
// free dimension 0, tested by the same O(n^3) elimination PSD test
// and, for Positive, the kernel test -- never by enumerating the
// 2^36-1 principal minors. The octonary degree-2 Gram is the same
// shape with 45 symmetric variables and 45 equations (36 of them
// degree-2 row monomials), Gram 9x9, free dimension 0, tested by
// the same O(n^3) elimination PSD test and, for Positive, the kernel
// test -- never by enumerating the 2^45-1 principal minors. The
// nonary degree-2 Gram is the same shape with 55 symmetric variables
// and 55 equations (45 of them degree-2 row monomials), Gram 10x10,
// free dimension 0, tested by the same O(n^3) elimination PSD test
// and, for Positive, the kernel test -- never by enumerating the
// principal minors. The decary degree-2 Gram is the same shape
// with 66 symmetric variables and 66 equations (55 of them
// degree-2 row monomials), Gram 11x11, free dimension 0, tested
// by the same O(n^3) elimination PSD test and, for Positive, the
// kernel test -- never by enumerating the principal minors. The
// undecary degree-2 Gram is the same shape with 78 symmetric
// variables and 78 equations (66 of them degree-2 row monomials),
// Gram 12x12, free dimension 0, tested by the same O(n^3)
// elimination PSD test and, for Positive, the kernel test --
// never by enumerating the principal minors. The duodecary
// degree-2 Gram is the same shape with 91 symmetric variables
// and 91 equations (78 of them degree-2 row monomials),
// Gram 13x13, free dimension 0, tested by the same O(n^3)
// elimination PSD test and, for Positive, the kernel test --
// never by enumerating the principal minors. The tredecimary
// degree-2 Gram is the same shape with 105 symmetric variables
// and 105 equations (91 of them degree-2 row monomials),
// Gram 14x14, free dimension 0, tested by the same O(n^3)
// elimination PSD test and, for Positive, the kernel test --
// never by enumerating the principal minors. The tetradecimary
// degree-2 Gram is the same shape with 120 symmetric variables
// and 120 equations (105 of them degree-2 row monomials),
// Gram 15x15, free dimension 0, tested by the same O(n^3)
// elimination PSD test and, for Positive, the kernel test --
// never by enumerating the principal minors. (The basis is
// degree <= 1, h = 1, not the 105 degree-2 monomials: those
// are row exponents of the Gram system, not basis functions.)
// The pentadecimary degree-2 Gram is the same shape with 136
// symmetric variables and 136 equations (120 of them degree-2
// row monomials), Gram 16x16, free dimension 0, tested by the
// same O(n^3) elimination PSD test and, for Positive, the
// kernel test -- never by enumerating the principal minors.
// (The basis is degree <= 1, h = 1, not the 120 degree-2
// monomials: those are row exponents of the Gram system, not
// basis functions.)
// The hexadecimary degree-2 Gram is the same shape with 153
// symmetric variables and 153 equations (136 of them degree-2
// row monomials), Gram 17x17, free dimension 0, tested by the
// same O(n^3) elimination PSD test and, for Positive, the
// kernel test -- never by enumerating the principal minors.
// (The basis is degree <= 1, h = 1, not the 136 degree-2
// monomials: those are row exponents of the Gram system, not
// basis functions.)
// The heptadecimary degree-2 Gram is the same shape with 171
// symmetric variables and 171 equations (153 of them degree-2
// row monomials), Gram 18x18, free dimension 0, tested by the
// same O(n^3) elimination PSD test and, for Positive, the
// kernel test -- never by enumerating the principal minors.
// (The basis is degree <= 1, h = 1, not the 153 degree-2
// monomials: those are row exponents of the Gram system, not
// basis functions.)
// The octodecimary degree-2 Gram is the same shape with 190
// symmetric variables and 190 equations (171 of them degree-2
// row monomials), Gram 19x19, free dimension 0, tested by the
// same O(n^3) elimination PSD test and, for Positive, the
// kernel test -- never by enumerating the principal minors.
// (The basis is degree <= 1, h = 1, not the 171 degree-2
// monomials: those are row exponents of the Gram system, not
// basis functions.)
// The nonadecimary degree-2 Gram is the same shape with 210
// symmetric variables and 210 equations (190 of them degree-2
// row monomials), Gram 20x20, free dimension 0, tested by the
// same O(n^3) elimination PSD test and, for Positive, the
// kernel test -- never by enumerating the principal minors.
// (The basis is degree <= 1, h = 1, not the 190 degree-2
// monomials: those are row exponents of the Gram system, not
// basis functions.)
// The vicenesimal degree-2 Gram is the same shape with 231
// symmetric variables and 231 equations (210 of them degree-2
// row monomials: 20 squares and 190 unit pairs), Gram 21x21,
// free dimension 0, tested by the same O(n^3) elimination PSD
// test and, for Positive, the kernel test -- never by
// enumerating the principal minors. (The basis is degree <= 1,
// h = 1, not the 210 degree-2 monomials: those are row
// exponents of the Gram system, not basis functions.)
// The unvicenesimal degree-2 Gram is the same shape with 253
// symmetric variables and 253 equations (231 of them degree-2
// row monomials: 21 squares and 210 unit pairs), Gram 22x22,
// free dimension 0, tested by the same O(n^3) elimination PSD
// test and, for Positive, the kernel test -- never by
// enumerating the principal minors. (The basis is degree <= 1,
// h = 1, not the 231 degree-2 monomials: those are row
// exponents of the Gram system, not basis functions.)
// The enneadecimary degree-2 Gram is the same shape with 275
// symmetric variables and 275 equations (253 of them degree-2
// row monomials: 22 squares and 231 unit pairs), Gram 23x23,
// free dimension 0, tested by the same O(n^3) elimination PSD
// test and, for Positive, the kernel test -- never by
// enumerating the principal minors. (The basis is degree <= 1,
// h = 1, not the 253 degree-2 monomials: those are row
// exponents of the Gram system, not basis functions.)
// The icosaedric degree-2 Gram is the same shape with 300
// symmetric variables and 300 equations (276 of them degree-2
// row monomials: 23 squares and 253 unit pairs), Gram 24x24,
// free dimension 0, tested by the same O(n^3) elimination PSD
// test and, for Positive, the kernel test -- never by
// enumerating the principal minors. (The basis is degree <= 1,
// h = 1, not the 276 degree-2 monomials: those are row
// exponents of the Gram system, not basis functions.)
// The unicosaedric degree-2 Gram is the same shape with 325
// symmetric variables and 325 equations (300 of them degree-2
// row monomials: 24 squares and 276 unit pairs), Gram 25x25,
// free dimension 0, tested by the same O(n^3) elimination PSD
// test and, for Positive, the kernel test -- never by
// enumerating the principal minors. (The basis is degree <= 1,
// h = 1, not the 300 degree-2 monomials: those are row
// exponents of the Gram system, not basis functions.)
// The vicosaedric degree-2 Gram is the same shape with 350
// symmetric variables and 350 equations (325 of them degree-2
// row monomials: 25 squares and 300 unit pairs), Gram 26x26,
// free dimension 0, tested by the same O(n^3) elimination PSD
// test and, for Positive, the kernel test -- never by
// enumerating the principal minors. (The basis is degree <= 1,
// h = 1, not the 325 degree-2 monomials: those are row
// exponents of the Gram system, not basis functions.)
// The unvicosaedric degree-2 Gram is the same shape with 378
// symmetric variables and 378 equations (351 of them degree-2
// row monomials: 26 squares and 325 unit pairs), Gram 27x27,
// free dimension 0, tested by the same O(n^3) elimination PSD
// test and, for Positive, the kernel test -- never by
// enumerating the principal minors. (The basis is degree <= 1,
// h = 1, not the 351 degree-2 monomials: those are row
// exponents of the Gram system, not basis functions.)
// The 27-variable degree-2 Gram is the same shape with 406
// symmetric variables and 406 equations (378 of them degree-2
// row monomials: 27 squares and 351 unit pairs), Gram 28x28,
// free dimension 0, tested by the same O(n^3) elimination PSD
// test and, for Positive, the kernel test -- never by
// enumerating the principal minors. (The basis is degree <= 1,
// h = 1, not the 378 degree-2 monomials: those are row
// exponents of the Gram system, not basis functions.)
// The octavigesimal degree-2 Gram is the same shape with 435
// symmetric variables and 435 equations (406 of them degree-2
// row monomials: 28 squares and 378 unit pairs), Gram 29x29,
// free dimension 0, tested by the same O(n^3) elimination PSD
// test and, for Positive, the kernel test -- never by
// enumerating the principal minors. (The basis is degree <= 1,
// h = 1, not the 406 degree-2 monomials: those are row
// exponents of the Gram system, not basis functions.)
// As with the quinary and senary cases, no descent is needed:
// the only candidate is the particular Gram.
// The degree-4 quadrivariate Gram (n=15) cannot
// use all principal minors per evaluation (2^15-1 determinants); PSD there
// is tested by exact rational symmetric elimination, which is equivalent
// to all principal minors >= 0. A polynomial p is a sum of squares
// iff p = v^T Q v for a symmetric PSD Gram matrix Q over the basis v. The
// coefficient equations sum_{i+j=k} Q_ij = c_k (Q_ij counted twice for i != j)
// are linear in Q; they are solved exactly over Q by Gauss-Jordan (particular
// solution + nullspace basis). The remaining freedom is searched over a
// deterministic bounded rational grid, simplest values first (0, +-1, +-1/2,
// ...); a candidate is accepted only when ALL principal minors are >= 0
// (PSD). For Property::Positive the basis starts with 1, so PSD is not
// enough: strict positivity is exactly PSD plus a kernel with no vector
// of nonzero first component (a kernel vector with first component 1
// would be v(x) at a zero of p; conversely v^T Q v = 0 with Q PSD forces
// Qv = 0). A positive-definite Gram satisfies this but is not necessary:
// (x+y+z)^2+1 has the singular PSD Gram diag(1, J_3). Partial assignments prune the search with the
// principal minors of the Q entries already determined by the assigned free
// variables. Principal-minor testing is the exact rational analogue of an
// LDL/Cholesky decomposition: singular PSD Grams (e.g. Q02 = -1/2 for
// x^4 - x^2 + 1) are accepted without square roots. No candidate closing
// returns false (conservative Unknown upstream).
// PSD is tested by exact symmetric elimination in pivot order: a
// positive pivot is eliminated (its Schur complement is PSD iff the
// matrix is), a zero pivot forces a zero row/column, and a negative
// diagonal or a zero pivot with a nonzero row refutes PSD. This is
// equivalent to all principal minors >= 0, in O(n^3) instead of 2^n.
bool gram_sos_nonnegative_impl(const Expression& expr, bool require_positive_definite) {
  const Expression expanded = expand(expr);
  if (expanded.is_null()) return false;
  // Cheap shape gate: prove() reaches this fallback for every subterm,
  // including bare symbols, rationals and odd powers, where a Gram
  // matrix can never apply (degree < 2, odd, or non-polynomial). Reject
  // before the std::map parse -- these calls dominated the profile
  // (45k univariate calls vs ~900 genuine Gram candidates).
  if (expanded.type() == identity_of(AtomicNodeType::Symbol) ||
      expanded.type() == identity_of(AtomicNodeType::Constant) ||
      expanded.try_rational().has_value())
    return false;
  if (expanded.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expanded) == 2) {
    const auto e = ast_arg_at(expanded, 1).try_rational();
    const Expression base = ast_arg_at(expanded, 0);
    if (!e || !e->is_integer() || !e->numerator().fits_long_long() ||
        base.type() != identity_of(AtomicNodeType::Symbol))
      return false;
    const long long n = e->numerator().to_long_long();
    if (n < 2 || n > 12 || n % 2 != 0) return false;
  } else if (expanded.type() != identity_of(AlgebraicNodeType::Add) &&
             expanded.type() != identity_of(AlgebraicNodeType::Mul) &&
             expanded.type() != identity_of(AlgebraicNodeType::Pow))
    return false;
  std::vector<Expression> symbols;
  std::map<std::array<int, 28>, Rational> coeffs;
  const auto register_symbol = [&](const Expression& sym) -> std::optional<std::size_t> {
    for (std::size_t i = 0; i < symbols.size(); ++i)
      if (expr_equal(symbols[i], sym)) return i;
    if (symbols.size() >= 28u) return std::nullopt;
    symbols.push_back(sym);
    return symbols.size() - 1;
  };
  std::function<bool(const Expression&)> parse_term = [&](const Expression& term) -> bool {
    if (const auto lit = term.try_rational()) {
      coeffs[{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}] = canon_rat_add(coeffs[{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}], *lit);
      return true;
    }
    if (term.type() == identity_of(AtomicNodeType::Symbol)) {
      const auto idx = register_symbol(term);
      if (!idx) return false;
      std::array<int, 28> exps{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
      exps[*idx] = 1;
      coeffs[exps] = canon_rat_add(coeffs[exps], Rational{1});
      return true;
    }
    if (term.type() == identity_of(AlgebraicNodeType::Add)) {
      for (std::size_t i = 0; i < ast_arg_count(term); ++i) if (!parse_term(ast_arg_at(term, i))) return false;
      return true;
    }
    if (term.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(term) == 2) {
      const auto exp = ast_arg_at(term, 1).try_rational();
      const Expression base = ast_arg_at(term, 0);
      if (!exp || !exp->is_integer() || !exp->numerator().fits_long_long() ||
          base.type() != identity_of(AtomicNodeType::Symbol)) return false;
      const long long n = exp->numerator().to_long_long();
      if (n < 0 || n > 12) return false;
      const auto idx = register_symbol(base);
      if (!idx) return false;
      std::array<int, 28> exps{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
      exps[*idx] = static_cast<int>(n);
      coeffs[exps] = canon_rat_add(coeffs[exps], Rational{1});
      return true;
    }
    if (term.type() == identity_of(AlgebraicNodeType::Mul)) {
      std::vector<Expression> factors;
      canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
      Rational coeff{1};
      std::array<int, 28> exps{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
      for (const Expression& factor : factors) {
        if (const auto lit = factor.try_rational()) { coeff = canon_rat_mul(coeff, *lit); continue; }
        if (factor.type() == identity_of(AtomicNodeType::Symbol)) {
          const auto idx = register_symbol(factor);
          if (!idx) return false;
          exps[*idx] += 1;
          continue;
        }
        if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
          const auto exp = ast_arg_at(factor, 1).try_rational();
          const Expression base = ast_arg_at(factor, 0);
          if (!exp || !exp->is_integer() || !exp->numerator().fits_long_long() ||
              base.type() != identity_of(AtomicNodeType::Symbol)) return false;
          const long long n = exp->numerator().to_long_long();
          if (n < 0 || n > 12) return false;
          const auto idx = register_symbol(base);
          if (!idx) return false;
          exps[*idx] += static_cast<int>(n);
          continue;
        }
        return false;
      }
      if (exps[0] + exps[1] + exps[2] + exps[3] + exps[4] + exps[5] + exps[6] + exps[7] + exps[8] + exps[9] + exps[10] + exps[11] + exps[12] + exps[13] + exps[14] + exps[15] + exps[16] + exps[17] + exps[18] + exps[19] + exps[20] + exps[21] + exps[22] + exps[23] + exps[24] + exps[25] + exps[26] + exps[27] > 12) return false;
      coeffs[exps] = canon_rat_add(coeffs[exps], coeff);
      return true;
    }
    return false;
  };
  if (!parse_term(expanded) || symbols.empty() || symbols.size() > 28u) return false;
  int degree = -1;
  for (const auto& [exps, coeff] : coeffs)
    if (!coeff.is_zero()) degree = std::max(degree, exps[0] + exps[1] + exps[2] + exps[3] + exps[4] + exps[5] + exps[6] + exps[7] + exps[8] + exps[9] + exps[10] + exps[11] + exps[12] + exps[13] + exps[14] + exps[15] + exps[16] + exps[17] + exps[18] + exps[19] + exps[20] + exps[21] + exps[22] + exps[23] + exps[24] + exps[25] + exps[26] + exps[27]);
  if (degree < 2 || degree % 2 != 0) return false;
  if (symbols.size() == 1u && degree > 12) return false;
  if (symbols.size() >= 2u && symbols.size() <= 4u && degree > 4) return false;  // bivariate, trivariate and quadrivariate: degree <= 4
  if (symbols.size() == 5u && degree > 2) return false;  // quinary: degree <= 2 only (h = 1)
  if (symbols.size() == 6u && degree > 2) return false;  // senary: degree <= 2 only (h = 1)
  if (symbols.size() == 7u && degree > 2) return false;  // septenary: degree <= 2 only (h = 1)
  if (symbols.size() == 8u && degree > 2) return false;  // octonary: degree <= 2 only (h = 1)
  if (symbols.size() == 9u && degree > 2) return false;  // nonary: degree <= 2 only (h = 1)
  if (symbols.size() == 10u && degree > 2) return false;  // decary: degree <= 2 only (h = 1)
  if (symbols.size() == 11u && degree > 2) return false;  // undecary: degree <= 2 only (h = 1)
  if (symbols.size() == 12u && degree > 2) return false;  // duodecary: degree <= 2 only (h = 1)
  if (symbols.size() == 13u && degree > 2) return false;  // tredecimary: degree <= 2 only (h = 1)
  if (symbols.size() == 14u && degree > 2) return false;  // tetradecimary: degree <= 2 only (h = 1)
  if (symbols.size() == 15u && degree > 2) return false;  // pentadecimary: degree <= 2 only (h = 1)
  if (symbols.size() == 16u && degree > 2) return false;  // hexadecimary: degree <= 2 only (h = 1)
  if (symbols.size() == 17u && degree > 2) return false;  // heptadecimary: degree <= 2 only (h = 1)
  if (symbols.size() == 18u && degree > 2) return false;  // octodecimary: degree <= 2 only (h = 1)
  if (symbols.size() == 19u && degree > 2) return false;  // nonadecimary: degree <= 2 only (h = 1)
  if (symbols.size() == 20u && degree > 2) return false;  // vicenesimal: degree <= 2 only (h = 1)
  if (symbols.size() == 21u && degree > 2) return false;  // unvicenesimal: degree <= 2 only (h = 1)
  if (symbols.size() == 22u && degree > 2) return false;  // enneadecimary: degree <= 2 only (h = 1)
  if (symbols.size() == 23u && degree > 2) return false;  // icosaedric: degree <= 2 only (h = 1)
  if (symbols.size() == 24u && degree > 2) return false;  // unicosaedric: degree <= 2 only (h = 1)
  if (symbols.size() == 25u && degree > 2) return false;  // vicosaedric: degree <= 2 only (h = 1)
  if (symbols.size() == 26u && degree > 2) return false;  // unvicosaedric: degree <= 2 only (h = 1)
  if (symbols.size() == 27u && degree > 2) return false;  // heptavigesimal: degree <= 2 only (h = 1)
  if (symbols.size() == 28u && degree > 2) return false;  // octavigesimal: degree <= 2 only (h = 1)
  if (const auto it = coeffs.find({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}); it != coeffs.end() && it->second.is_negative()) return false;
  if (symbols.size() == 1u) {
    const auto it = coeffs.find({degree, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
    if (it == coeffs.end() || it->second.sign() <= 0) return false;
  }
  const int h = degree / 2;
  std::vector<std::array<int, 28>> basis;
  if (symbols.size() == 1u) {
    for (int d = 0; d <= h; ++d) basis.push_back({d, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
  } else if (symbols.size() == 2u) {
    for (int total = 0; total <= h; ++total)
      for (int first = total; first >= 0; --first) basis.push_back({first, total - first, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
  } else if (symbols.size() == 3u) {
    // Three symbols, by total degree, first exponent descending, then
    // second: for h=2 this is [1, x, y, z, x^2, xy, xz, y^2, yz, z^2];
    // degree-2 inputs stop at h=1 ([1, x, y, z]).
    for (int total = 0; total <= h; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          basis.push_back({first, second, total - first - second, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
  } else if (symbols.size() == 4u) {
    // Four symbols, by total degree, exponents descending: for h=2 this
    // is [1, x, y, z, w, x^2, xy, xz, xw, y^2, yz, yw, z^2, zw, w^2] (15);
    // degree-2 inputs stop at h=1 ([1, x, y, z, w]).
    for (int total = 0; total <= h; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          for (int third = total - first - second; third >= 0; --third)
            basis.push_back({first, second, third, total - first - second - third, 0, 0, 0, 0, 0, 0, 0, 0, 0});
  } else if (symbols.size() == 28u) {
    // Twenty-eight symbols; the degree gate above forces h = 1, so the
    // basis is [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g, f, e, d, c, b, a, z, y2]
    // (29 basis functions, Gram 29x29, 435 symmetric Gram variables),
    // generated as the zero vector plus the 28 unit vectors in
    // first-seen order -- the same order a total-degree composition
    // loop would give for h = 1, without a 28-deep nested loop.
    std::array<int, 28> zero{};
    basis.push_back(zero);
    for (int idx = 0; idx < 28; ++idx) {
      std::array<int, 28> unit{};
      unit[static_cast<std::size_t>(idx)] = 1;
      basis.push_back(unit);
    }
  } else if (symbols.size() == 27u) {
    // Twenty-seven symbols; the degree gate above forces h = 1, so the
    // basis is [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g, f, e, d, c, b, a, z]
    // (28 basis functions, Gram 28x28, 406 symmetric Gram variables),
    // generated as the zero vector plus the 27 unit vectors in
    // first-seen order -- the same order a total-degree composition
    // loop would give for h = 1, without a 27-deep nested loop.
    std::array<int, 28> zero{};
    basis.push_back(zero);
    for (int idx = 0; idx < 27; ++idx) {
      std::array<int, 28> unit{};
      unit[static_cast<std::size_t>(idx)] = 1;
      basis.push_back(unit);
    }
  } else if (symbols.size() == 26u) {
    // Twenty-six symbols; the degree gate above forces h = 1, so the
    // basis is [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g, f, e, d, c, b, a]
    // (27 basis functions, Gram 27x27, 378 symmetric Gram variables),
    // generated as the zero vector plus the 26 unit vectors in
    // first-seen order -- the same order a total-degree composition
    // loop would give for h = 1, without a 26-deep nested loop.
    std::array<int, 28> zero{};
    basis.push_back(zero);
    for (int idx = 0; idx < 26; ++idx) {
      std::array<int, 28> unit{};
      unit[static_cast<std::size_t>(idx)] = 1;
      basis.push_back(unit);
    }
  } else if (symbols.size() == 25u) {
    // Twenty-five symbols; the degree gate above forces h = 1, so the
    // basis is [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g, f, e, d, c, b]
    // (26 basis functions, Gram 26x26, 350 symmetric Gram variables),
    // generated as the zero vector plus the 25 unit vectors in
    // first-seen order -- the same order a total-degree composition
    // loop would give for h = 1, without a 25-deep nested loop.
    std::array<int, 28> zero{};
    basis.push_back(zero);
    for (int idx = 0; idx < 25; ++idx) {
      std::array<int, 28> unit{};
      unit[static_cast<std::size_t>(idx)] = 1;
      basis.push_back(unit);
    }
  } else if (symbols.size() == 24u) {
    // Twenty-four symbols; the degree gate above forces h = 1, so the
    // basis is [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g, f, e, d, c]
    // (25 basis functions, Gram 25x25, 325 symmetric Gram variables),
    // generated as the zero vector plus the 24 unit vectors in
    // first-seen order -- the same order a total-degree composition
    // loop would give for h = 1, without a 24-deep nested loop.
    std::array<int, 28> zero{};
    basis.push_back(zero);
    for (int idx = 0; idx < 24; ++idx) {
      std::array<int, 28> unit{};
      unit[static_cast<std::size_t>(idx)] = 1;
      basis.push_back(unit);
    }
  } else if (symbols.size() == 23u) {
    // Twenty-three symbols; the degree gate above forces h = 1, so the
    // basis is [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g, f, e, d]
    // (24 basis functions, Gram 24x24, 300 symmetric Gram variables),
    // generated as the zero vector plus the 23 unit vectors in
    // first-seen order -- the same order a total-degree composition
    // loop would give for h = 1, without a 23-deep nested loop.
    std::array<int, 28> zero{};
    basis.push_back(zero);
    for (int idx = 0; idx < 23; ++idx) {
      std::array<int, 28> unit{};
      unit[static_cast<std::size_t>(idx)] = 1;
      basis.push_back(unit);
    }
  } else if (symbols.size() == 22u) {
    // Twenty-two symbols; the degree gate above forces h = 1, so the
    // basis is [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g, f, e]
    // (23 basis functions, Gram 23x23, 275 symmetric Gram variables),
    // generated as the zero vector plus the 22 unit vectors in
    // first-seen order -- the same order a total-degree composition
    // loop would give for h = 1, without a 22-deep nested loop.
    std::array<int, 28> zero{};
    basis.push_back(zero);
    for (int idx = 0; idx < 22; ++idx) {
      std::array<int, 28> unit{};
      unit[static_cast<std::size_t>(idx)] = 1;
      basis.push_back(unit);
    }
  } else if (symbols.size() == 21u) {
    // Twenty-one symbols; the degree gate above forces h = 1, so the
    // basis is [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g, f]
    // (22 basis functions, Gram 22x22, 253 symmetric Gram variables),
    // generated as the zero vector plus the 21 unit vectors in
    // first-seen order -- the same order a total-degree composition
    // loop would give for h = 1, without a 21-deep nested loop.
    std::array<int, 28> zero{};
    basis.push_back(zero);
    for (int idx = 0; idx < 21; ++idx) {
      std::array<int, 28> unit{};
      unit[static_cast<std::size_t>(idx)] = 1;
      basis.push_back(unit);
    }
  } else if (symbols.size() == 20u) {
    // Twenty symbols; the degree gate above forces h = 1, so the
    // basis is [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g]
    // (21 basis functions, Gram 21x21, 231 symmetric Gram variables),
    // generated as the zero vector plus the 20 unit vectors in
    // first-seen order -- the same order a total-degree composition
    // loop would give for h = 1, without a 20-deep nested loop.
    std::array<int, 28> zero{};
    basis.push_back(zero);
    for (int idx = 0; idx < 20; ++idx) {
      std::array<int, 28> unit{};
      unit[static_cast<std::size_t>(idx)] = 1;
      basis.push_back(unit);
    }
  } else if (symbols.size() == 19u) {
    // Nineteen symbols; the degree gate above forces h = 1, so the
    // basis is [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h]
    // (20 basis functions, Gram 20x20, 210 symmetric Gram variables),
    // generated as the zero vector plus the 19 unit vectors in
    // first-seen order -- the same order a total-degree composition
    // loop would give for h = 1, without a 19-deep nested loop.
    std::array<int, 28> zero{};
    basis.push_back(zero);
    for (int idx = 0; idx < 19; ++idx) {
      std::array<int, 28> unit{};
      unit[static_cast<std::size_t>(idx)] = 1;
      basis.push_back(unit);
    }
  } else if (symbols.size() == 18u) {
    // Eighteen symbols; the degree gate above forces h = 1, so the
    // basis is [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i]
    // (19 basis functions, Gram 19x19, 190 symmetric Gram variables),
    // generated as the zero vector plus the 18 unit vectors in
    // first-seen order -- the same order a total-degree composition
    // loop would give for h = 1, without an 18-deep nested loop.
    std::array<int, 28> zero{};
    basis.push_back(zero);
    for (int idx = 0; idx < 18; ++idx) {
      std::array<int, 28> unit{};
      unit[static_cast<std::size_t>(idx)] = 1;
      basis.push_back(unit);
    }
  } else if (symbols.size() == 17u) {
    // Seventeen symbols; the degree gate above forces h = 1, so the
    // basis is [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j]
    // (18 basis functions, Gram 18x18, 171 symmetric Gram variables),
    // generated as the zero vector plus the 17 unit vectors in
    // first-seen order -- the same order a total-degree composition
    // loop would give for h = 1, without a 17-deep nested loop.
    std::array<int, 28> zero{};
    basis.push_back(zero);
    for (int idx = 0; idx < 17; ++idx) {
      std::array<int, 28> unit{};
      unit[static_cast<std::size_t>(idx)] = 1;
      basis.push_back(unit);
    }
  } else if (symbols.size() == 16u) {
    // Sixteen symbols, by total degree, exponents descending; the
    // degree gate above forces h = 1, so this is [1, x, y, z, w, v,
    // u, t, s, r, q, p, o, n, m, l, k] (17 basis functions, Gram 17x17,
    // 153 symmetric Gram variables).
    for (int total = 0; total <= h; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          for (int third = total - first - second; third >= 0; --third)
            for (int fourth = total - first - second - third; fourth >= 0; --fourth)
              for (int fifth = total - first - second - third - fourth; fifth >= 0; --fifth)
                for (int sixth = total - first - second - third - fourth - fifth; sixth >= 0; --sixth)
                  for (int seventh = total - first - second - third - fourth - fifth - sixth; seventh >= 0; --seventh)
                    for (int eighth = total - first - second - third - fourth - fifth - sixth - seventh; eighth >= 0; --eighth)
                      for (int ninth = total - first - second - third - fourth - fifth - sixth - seventh - eighth; ninth >= 0; --ninth)
                        for (int tenth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth; tenth >= 0; --tenth)
                          for (int eleventh = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth; eleventh >= 0; --eleventh)
                            for (int twelfth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh; twelfth >= 0; --twelfth)
                              for (int thirteenth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh - twelfth; thirteenth >= 0; --thirteenth)
                                for (int fourteenth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh - twelfth - thirteenth; fourteenth >= 0; --fourteenth)
                                  for (int fifteenth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh - twelfth - thirteenth - fourteenth; fifteenth >= 0; --fifteenth)
                                    basis.push_back({first, second, third, fourth, fifth, sixth, seventh, eighth, ninth, tenth, eleventh, twelfth, thirteenth, fourteenth, fifteenth,
                                      total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh - twelfth - thirteenth - fourteenth - fifteenth});
  } else if (symbols.size() == 15u) {
    // Fifteen symbols, by total degree, exponents descending; the
    // degree gate above forces h = 1, so this is [1, x, y, z, w, v,
    // u, t, s, r, q, p, o, n, m, l] (16 basis functions, Gram 16x16,
    // 136 symmetric Gram variables).
    for (int total = 0; total <= h; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          for (int third = total - first - second; third >= 0; --third)
            for (int fourth = total - first - second - third; fourth >= 0; --fourth)
              for (int fifth = total - first - second - third - fourth; fifth >= 0; --fifth)
                for (int sixth = total - first - second - third - fourth - fifth; sixth >= 0; --sixth)
                  for (int seventh = total - first - second - third - fourth - fifth - sixth; seventh >= 0; --seventh)
                    for (int eighth = total - first - second - third - fourth - fifth - sixth - seventh; eighth >= 0; --eighth)
                      for (int ninth = total - first - second - third - fourth - fifth - sixth - seventh - eighth; ninth >= 0; --ninth)
                        for (int tenth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth; tenth >= 0; --tenth)
                          for (int eleventh = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth; eleventh >= 0; --eleventh)
                            for (int twelfth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh; twelfth >= 0; --twelfth)
                              for (int thirteenth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh - twelfth; thirteenth >= 0; --thirteenth)
                                for (int fourteenth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh - twelfth - thirteenth; fourteenth >= 0; --fourteenth)
                                  basis.push_back({first, second, third, fourth, fifth, sixth, seventh, eighth, ninth, tenth, eleventh, twelfth, thirteenth, fourteenth,
                                    total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh - twelfth - thirteenth - fourteenth});
  } else if (symbols.size() == 14u) {
    // Fourteen symbols, by total degree, exponents descending; the
    // degree gate above forces h = 1, so this is [1, x, y, z, w, v,
    // u, t, s, r, q, p, o, n, m] (15 basis functions, Gram 15x15, 120
    // symmetric Gram variables).
    for (int total = 0; total <= h; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          for (int third = total - first - second; third >= 0; --third)
            for (int fourth = total - first - second - third; fourth >= 0; --fourth)
              for (int fifth = total - first - second - third - fourth; fifth >= 0; --fifth)
                for (int sixth = total - first - second - third - fourth - fifth; sixth >= 0; --sixth)
                  for (int seventh = total - first - second - third - fourth - fifth - sixth; seventh >= 0; --seventh)
                    for (int eighth = total - first - second - third - fourth - fifth - sixth - seventh; eighth >= 0; --eighth)
                      for (int ninth = total - first - second - third - fourth - fifth - sixth - seventh - eighth; ninth >= 0; --ninth)
                        for (int tenth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth; tenth >= 0; --tenth)
                          for (int eleventh = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth; eleventh >= 0; --eleventh)
                            for (int twelfth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh; twelfth >= 0; --twelfth)
                              for (int thirteenth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh - twelfth; thirteenth >= 0; --thirteenth)
                                basis.push_back({first, second, third, fourth, fifth, sixth, seventh, eighth, ninth, tenth, eleventh, twelfth, thirteenth,
                                  total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh - twelfth - thirteenth});
  } else if (symbols.size() == 13u) {
    // Thirteen symbols, by total degree, exponents descending; the
    // degree gate above forces h = 1, so this is [1, x, y, z, w, v,
    // u, t, s, r, q, p, o, n] (14 basis functions, Gram 14x14, 105
    // symmetric Gram variables).
    for (int total = 0; total <= h; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          for (int third = total - first - second; third >= 0; --third)
            for (int fourth = total - first - second - third; fourth >= 0; --fourth)
              for (int fifth = total - first - second - third - fourth; fifth >= 0; --fifth)
                for (int sixth = total - first - second - third - fourth - fifth; sixth >= 0; --sixth)
                  for (int seventh = total - first - second - third - fourth - fifth - sixth; seventh >= 0; --seventh)
                    for (int eighth = total - first - second - third - fourth - fifth - sixth - seventh; eighth >= 0; --eighth)
                      for (int ninth = total - first - second - third - fourth - fifth - sixth - seventh - eighth; ninth >= 0; --ninth)
                        for (int tenth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth; tenth >= 0; --tenth)
                          for (int eleventh = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth; eleventh >= 0; --eleventh)
                            for (int twelfth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh; twelfth >= 0; --twelfth)
                              basis.push_back({first, second, third, fourth, fifth, sixth, seventh, eighth, ninth, tenth, eleventh, twelfth,
                                total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh - twelfth, 0});
  } else if (symbols.size() == 12u) {
    // Twelve symbols, by total degree, exponents descending; the
    // degree gate above forces h = 1, so this is [1, x, y, z, w, v,
    // u, t, s, r, q, p, o] (13 basis functions, Gram 13x13, 91
    // symmetric Gram variables).
    for (int total = 0; total <= h; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          for (int third = total - first - second; third >= 0; --third)
            for (int fourth = total - first - second - third; fourth >= 0; --fourth)
              for (int fifth = total - first - second - third - fourth; fifth >= 0; --fifth)
                for (int sixth = total - first - second - third - fourth - fifth; sixth >= 0; --sixth)
                  for (int seventh = total - first - second - third - fourth - fifth - sixth; seventh >= 0; --seventh)
                    for (int eighth = total - first - second - third - fourth - fifth - sixth - seventh; eighth >= 0; --eighth)
                      for (int ninth = total - first - second - third - fourth - fifth - sixth - seventh - eighth; ninth >= 0; --ninth)
                        for (int tenth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth; tenth >= 0; --tenth)
                          for (int eleventh = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth; eleventh >= 0; --eleventh)
                            basis.push_back({first, second, third, fourth, fifth, sixth, seventh, eighth, ninth, tenth, eleventh,
                                           total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh, 0, 0});
  } else if (symbols.size() == 11u) {
    // Eleven symbols, by total degree, exponents descending; the
    // degree gate above forces h = 1, so this is [1, x, y, z, w, v,
    // u, t, s, r, q, p] (12 basis functions, Gram 12x12, 78 symmetric
    // Gram variables).
    for (int total = 0; total <= h; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          for (int third = total - first - second; third >= 0; --third)
            for (int fourth = total - first - second - third; fourth >= 0; --fourth)
              for (int fifth = total - first - second - third - fourth; fifth >= 0; --fifth)
                for (int sixth = total - first - second - third - fourth - fifth; sixth >= 0; --sixth)
                  for (int seventh = total - first - second - third - fourth - fifth - sixth; seventh >= 0; --seventh)
                    for (int eighth = total - first - second - third - fourth - fifth - sixth - seventh; eighth >= 0; --eighth)
                      for (int ninth = total - first - second - third - fourth - fifth - sixth - seventh - eighth; ninth >= 0; --ninth)
                        for (int tenth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth; tenth >= 0; --tenth)
                          basis.push_back({first, second, third, fourth, fifth, sixth, seventh, eighth, ninth, tenth,
                                         total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth, 0, 0, 0});
  } else if (symbols.size() == 10u) {
    // Ten symbols, by total degree, exponents descending; the degree
    // gate above forces h = 1, so this is [1, x, y, z, w, v, u, t, s, r, q]
    // (11 basis functions, Gram 11x11, 66 symmetric Gram variables).
    for (int total = 0; total <= h; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          for (int third = total - first - second; third >= 0; --third)
            for (int fourth = total - first - second - third; fourth >= 0; --fourth)
              for (int fifth = total - first - second - third - fourth; fifth >= 0; --fifth)
                for (int sixth = total - first - second - third - fourth - fifth; sixth >= 0; --sixth)
                  for (int seventh = total - first - second - third - fourth - fifth - sixth; seventh >= 0; --seventh)
                    for (int eighth = total - first - second - third - fourth - fifth - sixth - seventh; eighth >= 0; --eighth)
                      for (int ninth = total - first - second - third - fourth - fifth - sixth - seventh - eighth; ninth >= 0; --ninth)
                        basis.push_back({first, second, third, fourth, fifth, sixth, seventh, eighth, ninth,
                                         total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth, 0, 0, 0});
  } else if (symbols.size() == 9u) {
    // Nine symbols, by total degree, exponents descending; the degree
    // gate above forces h = 1, so this is [1, x, y, z, w, v, u, t, s, r]
    // (10 basis functions, Gram 10x10, 55 symmetric Gram variables).
    for (int total = 0; total <= h; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          for (int third = total - first - second; third >= 0; --third)
            for (int fourth = total - first - second - third; fourth >= 0; --fourth)
              for (int fifth = total - first - second - third - fourth; fifth >= 0; --fifth)
                for (int sixth = total - first - second - third - fourth - fifth; sixth >= 0; --sixth)
                  for (int seventh = total - first - second - third - fourth - fifth - sixth; seventh >= 0; --seventh)
                    for (int eighth = total - first - second - third - fourth - fifth - sixth - seventh; eighth >= 0; --eighth)
                      basis.push_back({first, second, third, fourth, fifth, sixth, seventh, eighth,
                                       total - first - second - third - fourth - fifth - sixth - seventh - eighth, 0, 0, 0});
  } else if (symbols.size() == 8u) {
    // Eight symbols, by total degree, exponents descending; the degree
    // gate above forces h = 1, so this is [1, x, y, z, w, v, u, t, s]
    // (9 basis functions, Gram 9x9, 45 symmetric Gram variables).
    for (int total = 0; total <= h; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          for (int third = total - first - second; third >= 0; --third)
            for (int fourth = total - first - second - third; fourth >= 0; --fourth)
              for (int fifth = total - first - second - third - fourth; fifth >= 0; --fifth)
                for (int sixth = total - first - second - third - fourth - fifth; sixth >= 0; --sixth)
                  for (int seventh = total - first - second - third - fourth - fifth - sixth; seventh >= 0; --seventh)
                    basis.push_back({first, second, third, fourth, fifth, sixth, seventh,
                                     total - first - second - third - fourth - fifth - sixth - seventh, 0, 0, 0});
  } else if (symbols.size() == 7u) {
    // Seven symbols, by total degree, exponents descending; the degree
    // gate above forces h = 1, so this is [1, x, y, z, w, v, u, t] (8
    // basis functions, Gram 8x8, 36 symmetric Gram variables).
    for (int total = 0; total <= h; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          for (int third = total - first - second; third >= 0; --third)
            for (int fourth = total - first - second - third; fourth >= 0; --fourth)
              for (int fifth = total - first - second - third - fourth; fifth >= 0; --fifth)
                for (int sixth = total - first - second - third - fourth - fifth; sixth >= 0; --sixth)
                  basis.push_back({first, second, third, fourth, fifth, sixth,
                                   total - first - second - third - fourth - fifth - sixth, 0, 0, 0, 0, 0, 0});
  } else if (symbols.size() == 6u) {
    // Six symbols, by total degree, exponents descending; the degree
    // gate above forces h = 1, so this is [1, x, y, z, w, v, u] (7
    // basis functions, Gram 7x7, 28 symmetric Gram variables).
    for (int total = 0; total <= h; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          for (int third = total - first - second; third >= 0; --third)
            for (int fourth = total - first - second - third; fourth >= 0; --fourth)
              for (int fifth = total - first - second - third - fourth; fifth >= 0; --fifth)
                basis.push_back({first, second, third, fourth, fifth,
                                 total - first - second - third - fourth - fifth, 0, 0, 0, 0, 0, 0, 0});
  } else {
    // Five symbols, by total degree, exponents descending; the degree
    // gate above forces h = 1, so this is [1, x, y, z, w, v] (6 basis
    // functions, Gram 6x6, 21 symmetric Gram variables).
    for (int total = 0; total <= h; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          for (int third = total - first - second; third >= 0; --third)
            for (int fourth = total - first - second - third; fourth >= 0; --fourth)
              basis.push_back({first, second, third, fourth, total - first - second - third - fourth, 0, 0, 0, 0, 0, 0, 0, 0});
  }
  // Row exponents: every sum of two basis exponents, in the same order.
  std::vector<std::array<int, 28>> row_exps;
  const int max_total = 2 * h;
  if (symbols.size() == 1u) {
    for (int d = 0; d <= max_total; ++d) row_exps.push_back({d, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
  } else if (symbols.size() == 2u) {
    for (int total = 0; total <= max_total; ++total)
      for (int first = total; first >= 0; --first) row_exps.push_back({first, total - first, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
  } else if (symbols.size() == 3u) {
    for (int total = 0; total <= max_total; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          row_exps.push_back({first, second, total - first - second, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
  } else if (symbols.size() == 4u) {
    for (int total = 0; total <= max_total; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          for (int third = total - first - second; third >= 0; --third)
            row_exps.push_back({first, second, third, total - first - second - third, 0, 0, 0, 0, 0, 0, 0, 0, 0});
  } else if (symbols.size() == 28u) {
    // Twenty-eight symbols, degree gate forces h = 1 (max_total = 2):
    // all 435 exponent vectors of total degree <= 2 (406 of them
    // degree 2), as the zero vector, the 28 unit vectors, the 28
    // doubled unit vectors and the 378 unit pairs. Order is
    // immaterial: augmented rows are matched by exponent equality.
    std::array<int, 28> zero{};
    row_exps.push_back(zero);
    for (int a = 0; a < 28; ++a) {
      std::array<int, 28> unit{};
      unit[static_cast<std::size_t>(a)] = 1;
      row_exps.push_back(unit);
    }
    for (int a = 0; a < 28; ++a) {
      std::array<int, 28> doubled{};
      doubled[static_cast<std::size_t>(a)] = 2;
      row_exps.push_back(doubled);
    }
    for (int a = 0; a < 28; ++a)
      for (int b = a + 1; b < 28; ++b) {
        std::array<int, 28> pair{};
        pair[static_cast<std::size_t>(a)] = 1;
        pair[static_cast<std::size_t>(b)] = 1;
        row_exps.push_back(pair);
      }
  } else if (symbols.size() == 27u) {
    // Twenty-seven symbols, degree gate forces h = 1 (max_total = 2):
    // all 406 exponent vectors of total degree <= 2 (378 of them
    // degree 2), as the zero vector, the 27 unit vectors, the 27
    // doubled unit vectors and the 351 unit pairs. Order is
    // immaterial: augmented rows are matched by exponent equality.
    std::array<int, 28> zero{};
    row_exps.push_back(zero);
    for (int a = 0; a < 27; ++a) {
      std::array<int, 28> unit{};
      unit[static_cast<std::size_t>(a)] = 1;
      row_exps.push_back(unit);
    }
    for (int a = 0; a < 27; ++a) {
      std::array<int, 28> doubled{};
      doubled[static_cast<std::size_t>(a)] = 2;
      row_exps.push_back(doubled);
    }
    for (int a = 0; a < 27; ++a)
      for (int b = a + 1; b < 27; ++b) {
        std::array<int, 28> pair{};
        pair[static_cast<std::size_t>(a)] = 1;
        pair[static_cast<std::size_t>(b)] = 1;
        row_exps.push_back(pair);
      }
  } else if (symbols.size() == 26u) {
    // Twenty-six symbols, degree gate forces h = 1 (max_total = 2):
    // all 378 exponent vectors of total degree <= 2 (351 of them
    // degree 2), as the zero vector, the 26 unit vectors, the 26
    // doubled unit vectors and the 325 unit pairs. Order is
    // immaterial: augmented rows are matched by exponent equality.
    std::array<int, 28> zero{};
    row_exps.push_back(zero);
    for (int a = 0; a < 26; ++a) {
      std::array<int, 28> unit{};
      unit[static_cast<std::size_t>(a)] = 1;
      row_exps.push_back(unit);
    }
    for (int a = 0; a < 26; ++a) {
      std::array<int, 28> doubled{};
      doubled[static_cast<std::size_t>(a)] = 2;
      row_exps.push_back(doubled);
    }
    for (int a = 0; a < 26; ++a)
      for (int b = a + 1; b < 26; ++b) {
        std::array<int, 28> pair{};
        pair[static_cast<std::size_t>(a)] = 1;
        pair[static_cast<std::size_t>(b)] = 1;
        row_exps.push_back(pair);
      }
  } else if (symbols.size() == 25u) {
    // Twenty-five symbols, degree gate forces h = 1 (max_total = 2):
    // all 350 exponent vectors of total degree <= 2 (325 of them
    // degree 2), as the zero vector, the 25 unit vectors, the 25
    // doubled unit vectors and the 300 unit pairs. Order is
    // immaterial: augmented rows are matched by exponent equality.
    std::array<int, 28> zero{};
    row_exps.push_back(zero);
    for (int a = 0; a < 25; ++a) {
      std::array<int, 28> unit{};
      unit[static_cast<std::size_t>(a)] = 1;
      row_exps.push_back(unit);
    }
    for (int a = 0; a < 25; ++a) {
      std::array<int, 28> doubled{};
      doubled[static_cast<std::size_t>(a)] = 2;
      row_exps.push_back(doubled);
    }
    for (int a = 0; a < 25; ++a)
      for (int b = a + 1; b < 25; ++b) {
        std::array<int, 28> pair{};
        pair[static_cast<std::size_t>(a)] = 1;
        pair[static_cast<std::size_t>(b)] = 1;
        row_exps.push_back(pair);
      }
  } else if (symbols.size() == 24u) {
    // Twenty-four symbols, degree gate forces h = 1 (max_total = 2):
    // all 325 exponent vectors of total degree <= 2 (300 of them
    // degree 2), as the zero vector, the 24 unit vectors, the 24
    // doubled unit vectors and the 276 unit pairs. Order is
    // immaterial: augmented rows are matched by exponent equality.
    std::array<int, 28> zero{};
    row_exps.push_back(zero);
    for (int a = 0; a < 24; ++a) {
      std::array<int, 28> unit{};
      unit[static_cast<std::size_t>(a)] = 1;
      row_exps.push_back(unit);
    }
    for (int a = 0; a < 24; ++a) {
      std::array<int, 28> doubled{};
      doubled[static_cast<std::size_t>(a)] = 2;
      row_exps.push_back(doubled);
    }
    for (int a = 0; a < 24; ++a)
      for (int b = a + 1; b < 24; ++b) {
        std::array<int, 28> pair{};
        pair[static_cast<std::size_t>(a)] = 1;
        pair[static_cast<std::size_t>(b)] = 1;
        row_exps.push_back(pair);
      }
  } else if (symbols.size() == 23u) {
    // Twenty-three symbols, degree gate forces h = 1 (max_total = 2):
    // all 300 exponent vectors of total degree <= 2 (276 of them
    // degree 2), as the zero vector, the 23 unit vectors, the 23
    // doubled unit vectors and the 253 unit pairs. Order is
    // immaterial: augmented rows are matched by exponent equality.
    std::array<int, 28> zero{};
    row_exps.push_back(zero);
    for (int a = 0; a < 23; ++a) {
      std::array<int, 28> unit{};
      unit[static_cast<std::size_t>(a)] = 1;
      row_exps.push_back(unit);
    }
    for (int a = 0; a < 23; ++a) {
      std::array<int, 28> doubled{};
      doubled[static_cast<std::size_t>(a)] = 2;
      row_exps.push_back(doubled);
    }
    for (int a = 0; a < 23; ++a)
      for (int b = a + 1; b < 23; ++b) {
        std::array<int, 28> pair{};
        pair[static_cast<std::size_t>(a)] = 1;
        pair[static_cast<std::size_t>(b)] = 1;
        row_exps.push_back(pair);
      }
  } else if (symbols.size() == 22u) {
    // Twenty-two symbols, degree gate forces h = 1 (max_total = 2):
    // all 275 exponent vectors of total degree <= 2 (253 of them
    // degree 2), as the zero vector, the 22 unit vectors, the 22
    // doubled unit vectors and the 231 unit pairs. Order is
    // immaterial: augmented rows are matched by exponent equality.
    std::array<int, 28> zero{};
    row_exps.push_back(zero);
    for (int a = 0; a < 22; ++a) {
      std::array<int, 28> unit{};
      unit[static_cast<std::size_t>(a)] = 1;
      row_exps.push_back(unit);
    }
    for (int a = 0; a < 22; ++a) {
      std::array<int, 28> doubled{};
      doubled[static_cast<std::size_t>(a)] = 2;
      row_exps.push_back(doubled);
    }
    for (int a = 0; a < 22; ++a)
      for (int b = a + 1; b < 22; ++b) {
        std::array<int, 28> pair{};
        pair[static_cast<std::size_t>(a)] = 1;
        pair[static_cast<std::size_t>(b)] = 1;
        row_exps.push_back(pair);
      }
  } else if (symbols.size() == 21u) {
    // Twenty-one symbols, degree gate forces h = 1 (max_total = 2):
    // all 253 exponent vectors of total degree <= 2 (231 of them
    // degree 2), as the zero vector, the 21 unit vectors, the 21
    // doubled unit vectors and the 210 unit pairs. Order is
    // immaterial: augmented rows are matched by exponent equality.
    std::array<int, 28> zero{};
    row_exps.push_back(zero);
    for (int a = 0; a < 21; ++a) {
      std::array<int, 28> unit{};
      unit[static_cast<std::size_t>(a)] = 1;
      row_exps.push_back(unit);
    }
    for (int a = 0; a < 21; ++a) {
      std::array<int, 28> doubled{};
      doubled[static_cast<std::size_t>(a)] = 2;
      row_exps.push_back(doubled);
    }
    for (int a = 0; a < 21; ++a)
      for (int b = a + 1; b < 21; ++b) {
        std::array<int, 28> pair{};
        pair[static_cast<std::size_t>(a)] = 1;
        pair[static_cast<std::size_t>(b)] = 1;
        row_exps.push_back(pair);
      }
  } else if (symbols.size() == 20u) {
    // Twenty symbols, degree gate forces h = 1 (max_total = 2):
    // all 231 exponent vectors of total degree <= 2 (210 of them
    // degree 2), as the zero vector, the 20 unit vectors, the 20
    // doubled unit vectors and the 190 unit pairs. Order is
    // immaterial: augmented rows are matched by exponent equality.
    std::array<int, 28> zero{};
    row_exps.push_back(zero);
    for (int a = 0; a < 20; ++a) {
      std::array<int, 28> unit{};
      unit[static_cast<std::size_t>(a)] = 1;
      row_exps.push_back(unit);
    }
    for (int a = 0; a < 20; ++a) {
      std::array<int, 28> doubled{};
      doubled[static_cast<std::size_t>(a)] = 2;
      row_exps.push_back(doubled);
    }
    for (int a = 0; a < 20; ++a)
      for (int b = a + 1; b < 20; ++b) {
        std::array<int, 28> pair{};
        pair[static_cast<std::size_t>(a)] = 1;
        pair[static_cast<std::size_t>(b)] = 1;
        row_exps.push_back(pair);
      }
  } else if (symbols.size() == 19u) {
    // Nineteen symbols, degree gate forces h = 1 (max_total = 2):
    // all 210 exponent vectors of total degree <= 2 (190 of them
    // degree 2), as the zero vector, the 19 unit vectors, the 19
    // doubled unit vectors and the 171 unit pairs. Order is
    // immaterial: augmented rows are matched by exponent equality.
    std::array<int, 28> zero{};
    row_exps.push_back(zero);
    for (int a = 0; a < 19; ++a) {
      std::array<int, 28> unit{};
      unit[static_cast<std::size_t>(a)] = 1;
      row_exps.push_back(unit);
    }
    for (int a = 0; a < 19; ++a) {
      std::array<int, 28> doubled{};
      doubled[static_cast<std::size_t>(a)] = 2;
      row_exps.push_back(doubled);
    }
    for (int a = 0; a < 19; ++a)
      for (int b = a + 1; b < 19; ++b) {
        std::array<int, 28> pair{};
        pair[static_cast<std::size_t>(a)] = 1;
        pair[static_cast<std::size_t>(b)] = 1;
        row_exps.push_back(pair);
      }
  } else if (symbols.size() == 18u) {
    // Eighteen symbols, degree gate forces h = 1 (max_total = 2):
    // all 190 exponent vectors of total degree <= 2 (171 of them
    // degree 2), as the zero vector, the 18 unit vectors, the 18
    // doubled unit vectors and the 153 unit pairs. Order is
    // immaterial: augmented rows are matched by exponent equality.
    std::array<int, 28> zero{};
    row_exps.push_back(zero);
    for (int a = 0; a < 18; ++a) {
      std::array<int, 28> unit{};
      unit[static_cast<std::size_t>(a)] = 1;
      row_exps.push_back(unit);
    }
    for (int a = 0; a < 18; ++a) {
      std::array<int, 28> doubled{};
      doubled[static_cast<std::size_t>(a)] = 2;
      row_exps.push_back(doubled);
    }
    for (int a = 0; a < 18; ++a)
      for (int b = a + 1; b < 18; ++b) {
        std::array<int, 28> pair{};
        pair[static_cast<std::size_t>(a)] = 1;
        pair[static_cast<std::size_t>(b)] = 1;
        row_exps.push_back(pair);
      }
  } else if (symbols.size() == 17u) {
    // Seventeen symbols, degree gate forces h = 1 (max_total = 2):
    // all 171 exponent vectors of total degree <= 2 (153 of them
    // degree 2), as the zero vector, the 17 unit vectors, the 17
    // doubled unit vectors and the 136 unit pairs. Order is
    // immaterial: augmented rows are matched by exponent equality.
    std::array<int, 28> zero{};
    row_exps.push_back(zero);
    for (int a = 0; a < 17; ++a) {
      std::array<int, 28> unit{};
      unit[static_cast<std::size_t>(a)] = 1;
      row_exps.push_back(unit);
    }
    for (int a = 0; a < 17; ++a) {
      std::array<int, 28> doubled{};
      doubled[static_cast<std::size_t>(a)] = 2;
      row_exps.push_back(doubled);
    }
    for (int a = 0; a < 17; ++a)
      for (int b = a + 1; b < 17; ++b) {
        std::array<int, 28> pair{};
        pair[static_cast<std::size_t>(a)] = 1;
        pair[static_cast<std::size_t>(b)] = 1;
        row_exps.push_back(pair);
      }
  } else if (symbols.size() == 16u) {
    // Sixteen symbols, degree gate forces h = 1 (max_total = 2): all
    // 153 exponent vectors of total degree <= 2 (136 of them degree 2).
    for (int total = 0; total <= max_total; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          for (int third = total - first - second; third >= 0; --third)
            for (int fourth = total - first - second - third; fourth >= 0; --fourth)
              for (int fifth = total - first - second - third - fourth; fifth >= 0; --fifth)
                for (int sixth = total - first - second - third - fourth - fifth; sixth >= 0; --sixth)
                  for (int seventh = total - first - second - third - fourth - fifth - sixth; seventh >= 0; --seventh)
                    for (int eighth = total - first - second - third - fourth - fifth - sixth - seventh; eighth >= 0; --eighth)
                      for (int ninth = total - first - second - third - fourth - fifth - sixth - seventh - eighth; ninth >= 0; --ninth)
                        for (int tenth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth; tenth >= 0; --tenth)
                          for (int eleventh = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth; eleventh >= 0; --eleventh)
                            for (int twelfth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh; twelfth >= 0; --twelfth)
                              for (int thirteenth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh - twelfth; thirteenth >= 0; --thirteenth)
                                for (int fourteenth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh - twelfth - thirteenth; fourteenth >= 0; --fourteenth)
                                  for (int fifteenth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh - twelfth - thirteenth - fourteenth; fifteenth >= 0; --fifteenth)
                                    row_exps.push_back({first, second, third, fourth, fifth, sixth, seventh, eighth, ninth, tenth, eleventh, twelfth, thirteenth, fourteenth, fifteenth,
                                      total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh - twelfth - thirteenth - fourteenth - fifteenth});
  } else if (symbols.size() == 15u) {
    // Fifteen symbols, degree gate forces h = 1 (max_total = 2): all
    // 136 exponent vectors of total degree <= 2 (120 of them degree 2).
    for (int total = 0; total <= max_total; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          for (int third = total - first - second; third >= 0; --third)
            for (int fourth = total - first - second - third; fourth >= 0; --fourth)
              for (int fifth = total - first - second - third - fourth; fifth >= 0; --fifth)
                for (int sixth = total - first - second - third - fourth - fifth; sixth >= 0; --sixth)
                  for (int seventh = total - first - second - third - fourth - fifth - sixth; seventh >= 0; --seventh)
                    for (int eighth = total - first - second - third - fourth - fifth - sixth - seventh; eighth >= 0; --eighth)
                      for (int ninth = total - first - second - third - fourth - fifth - sixth - seventh - eighth; ninth >= 0; --ninth)
                        for (int tenth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth; tenth >= 0; --tenth)
                          for (int eleventh = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth; eleventh >= 0; --eleventh)
                            for (int twelfth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh; twelfth >= 0; --twelfth)
                              for (int thirteenth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh - twelfth; thirteenth >= 0; --thirteenth)
                                for (int fourteenth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh - twelfth - thirteenth; fourteenth >= 0; --fourteenth)
                                  row_exps.push_back({first, second, third, fourth, fifth, sixth, seventh, eighth, ninth, tenth, eleventh, twelfth, thirteenth, fourteenth,
                                    total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh - twelfth - thirteenth - fourteenth});
  } else if (symbols.size() == 14u) {
    // Fourteen symbols, degree gate forces h = 1 (max_total = 2): all
    // 120 exponent vectors of total degree <= 2 (105 of them degree 2).
    for (int total = 0; total <= max_total; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          for (int third = total - first - second; third >= 0; --third)
            for (int fourth = total - first - second - third; fourth >= 0; --fourth)
              for (int fifth = total - first - second - third - fourth; fifth >= 0; --fifth)
                for (int sixth = total - first - second - third - fourth - fifth; sixth >= 0; --sixth)
                  for (int seventh = total - first - second - third - fourth - fifth - sixth; seventh >= 0; --seventh)
                    for (int eighth = total - first - second - third - fourth - fifth - sixth - seventh; eighth >= 0; --eighth)
                      for (int ninth = total - first - second - third - fourth - fifth - sixth - seventh - eighth; ninth >= 0; --ninth)
                        for (int tenth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth; tenth >= 0; --tenth)
                          for (int eleventh = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth; eleventh >= 0; --eleventh)
                            for (int twelfth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh; twelfth >= 0; --twelfth)
                              for (int thirteenth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh - twelfth; thirteenth >= 0; --thirteenth)
                                row_exps.push_back({first, second, third, fourth, fifth, sixth, seventh, eighth, ninth, tenth, eleventh, twelfth, thirteenth,
                                  total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh - twelfth - thirteenth});
  } else if (symbols.size() == 13u) {
    // Thirteen symbols, degree gate forces h = 1 (max_total = 2): all
    // 105 exponent vectors of total degree <= 2 (91 of them degree 2).
    for (int total = 0; total <= max_total; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          for (int third = total - first - second; third >= 0; --third)
            for (int fourth = total - first - second - third; fourth >= 0; --fourth)
              for (int fifth = total - first - second - third - fourth; fifth >= 0; --fifth)
                for (int sixth = total - first - second - third - fourth - fifth; sixth >= 0; --sixth)
                  for (int seventh = total - first - second - third - fourth - fifth - sixth; seventh >= 0; --seventh)
                    for (int eighth = total - first - second - third - fourth - fifth - sixth - seventh; eighth >= 0; --eighth)
                      for (int ninth = total - first - second - third - fourth - fifth - sixth - seventh - eighth; ninth >= 0; --ninth)
                        for (int tenth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth; tenth >= 0; --tenth)
                          for (int eleventh = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth; eleventh >= 0; --eleventh)
                            for (int twelfth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh; twelfth >= 0; --twelfth)
                              row_exps.push_back({first, second, third, fourth, fifth, sixth, seventh, eighth, ninth, tenth, eleventh, twelfth,
                                total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh - twelfth, 0});
  } else if (symbols.size() == 12u) {
    // Twelve symbols, degree gate forces h = 1 (max_total = 2): all 91
    // exponent vectors of total degree <= 2 (78 of them degree 2).
    for (int total = 0; total <= max_total; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          for (int third = total - first - second; third >= 0; --third)
            for (int fourth = total - first - second - third; fourth >= 0; --fourth)
              for (int fifth = total - first - second - third - fourth; fifth >= 0; --fifth)
                for (int sixth = total - first - second - third - fourth - fifth; sixth >= 0; --sixth)
                  for (int seventh = total - first - second - third - fourth - fifth - sixth; seventh >= 0; --seventh)
                    for (int eighth = total - first - second - third - fourth - fifth - sixth - seventh; eighth >= 0; --eighth)
                      for (int ninth = total - first - second - third - fourth - fifth - sixth - seventh - eighth; ninth >= 0; --ninth)
                        for (int tenth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth; tenth >= 0; --tenth)
                          for (int eleventh = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth; eleventh >= 0; --eleventh)
                            row_exps.push_back({first, second, third, fourth, fifth, sixth, seventh, eighth, ninth, tenth, eleventh,
                                              total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth - eleventh, 0, 0});
  } else if (symbols.size() == 11u) {
    // Eleven symbols, degree gate forces h = 1 (max_total = 2): all 78
    // exponent vectors of total degree <= 2 (66 of them degree 2).
    for (int total = 0; total <= max_total; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          for (int third = total - first - second; third >= 0; --third)
            for (int fourth = total - first - second - third; fourth >= 0; --fourth)
              for (int fifth = total - first - second - third - fourth; fifth >= 0; --fifth)
                for (int sixth = total - first - second - third - fourth - fifth; sixth >= 0; --sixth)
                  for (int seventh = total - first - second - third - fourth - fifth - sixth; seventh >= 0; --seventh)
                    for (int eighth = total - first - second - third - fourth - fifth - sixth - seventh; eighth >= 0; --eighth)
                      for (int ninth = total - first - second - third - fourth - fifth - sixth - seventh - eighth; ninth >= 0; --ninth)
                        for (int tenth = total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth; tenth >= 0; --tenth)
                          row_exps.push_back({first, second, third, fourth, fifth, sixth, seventh, eighth, ninth, tenth,
                                            total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth - tenth, 0, 0, 0});
  } else if (symbols.size() == 10u) {
    // Ten symbols, degree gate forces h = 1 (max_total = 2): all 66
    // exponent vectors of total degree <= 2 (55 of them degree 2).
    for (int total = 0; total <= max_total; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          for (int third = total - first - second; third >= 0; --third)
            for (int fourth = total - first - second - third; fourth >= 0; --fourth)
              for (int fifth = total - first - second - third - fourth; fifth >= 0; --fifth)
                for (int sixth = total - first - second - third - fourth - fifth; sixth >= 0; --sixth)
                  for (int seventh = total - first - second - third - fourth - fifth - sixth; seventh >= 0; --seventh)
                    for (int eighth = total - first - second - third - fourth - fifth - sixth - seventh; eighth >= 0; --eighth)
                      for (int ninth = total - first - second - third - fourth - fifth - sixth - seventh - eighth; ninth >= 0; --ninth)
                        row_exps.push_back({first, second, third, fourth, fifth, sixth, seventh, eighth, ninth,
                                            total - first - second - third - fourth - fifth - sixth - seventh - eighth - ninth, 0, 0, 0});
  } else if (symbols.size() == 9u) {
    // Nine symbols, degree gate forces h = 1 (max_total = 2): all 55
    // exponent vectors of total degree <= 2 (45 of them degree 2).
    for (int total = 0; total <= max_total; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          for (int third = total - first - second; third >= 0; --third)
            for (int fourth = total - first - second - third; fourth >= 0; --fourth)
              for (int fifth = total - first - second - third - fourth; fifth >= 0; --fifth)
                for (int sixth = total - first - second - third - fourth - fifth; sixth >= 0; --sixth)
                  for (int seventh = total - first - second - third - fourth - fifth - sixth; seventh >= 0; --seventh)
                    for (int eighth = total - first - second - third - fourth - fifth - sixth - seventh; eighth >= 0; --eighth)
                      row_exps.push_back({first, second, third, fourth, fifth, sixth, seventh, eighth,
                                          total - first - second - third - fourth - fifth - sixth - seventh - eighth, 0, 0, 0});
  } else if (symbols.size() == 8u) {
    // Eight symbols, degree gate forces h = 1 (max_total = 2): all 45
    // exponent vectors of total degree <= 2 (36 of them degree 2).
    for (int total = 0; total <= max_total; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          for (int third = total - first - second; third >= 0; --third)
            for (int fourth = total - first - second - third; fourth >= 0; --fourth)
              for (int fifth = total - first - second - third - fourth; fifth >= 0; --fifth)
                for (int sixth = total - first - second - third - fourth - fifth; sixth >= 0; --sixth)
                  for (int seventh = total - first - second - third - fourth - fifth - sixth; seventh >= 0; --seventh)
                    row_exps.push_back({first, second, third, fourth, fifth, sixth, seventh,
                                        total - first - second - third - fourth - fifth - sixth - seventh, 0, 0, 0});
  } else if (symbols.size() == 7u) {
    // Seven symbols, degree gate forces h = 1 (max_total = 2): all 36
    // exponent vectors of total degree <= 2 (28 of them degree 2).
    for (int total = 0; total <= max_total; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          for (int third = total - first - second; third >= 0; --third)
            for (int fourth = total - first - second - third; fourth >= 0; --fourth)
              for (int fifth = total - first - second - third - fourth; fifth >= 0; --fifth)
                for (int sixth = total - first - second - third - fourth - fifth; sixth >= 0; --sixth)
                  row_exps.push_back({first, second, third, fourth, fifth, sixth,
                                      total - first - second - third - fourth - fifth - sixth, 0, 0, 0, 0, 0, 0});
  } else if (symbols.size() == 6u) {
    // Six symbols, degree gate forces h = 1 (max_total = 2): all 28
    // exponent vectors of total degree <= 2 (21 of them degree 2).
    for (int total = 0; total <= max_total; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          for (int third = total - first - second; third >= 0; --third)
            for (int fourth = total - first - second - third; fourth >= 0; --fourth)
              for (int fifth = total - first - second - third - fourth; fifth >= 0; --fifth)
                row_exps.push_back({first, second, third, fourth, fifth,
                                    total - first - second - third - fourth - fifth, 0, 0, 0, 0, 0, 0, 0});
  } else {
    // Five symbols, degree gate forces h = 1 (max_total = 2): all 21
    // exponent vectors of total degree <= 2.
    for (int total = 0; total <= max_total; ++total)
      for (int first = total; first >= 0; --first)
        for (int second = total - first; second >= 0; --second)
          for (int third = total - first - second; third >= 0; --third)
            for (int fourth = total - first - second - third; fourth >= 0; --fourth)
              row_exps.push_back({first, second, third, fourth, total - first - second - third - fourth, 0, 0, 0, 0, 0, 0, 0, 0});
  }
  const int n = static_cast<int>(basis.size());
  std::vector<std::pair<int, int>> var_pairs;
  std::vector<std::vector<int>> var_index(static_cast<std::size_t>(n),
                                          std::vector<int>(static_cast<std::size_t>(n), -1));
  for (int i = 0; i < n; ++i) for (int j = i; j < n; ++j) {
    var_index[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] = static_cast<int>(var_pairs.size());
    var_pairs.emplace_back(i, j);
  }
  const int nvars = static_cast<int>(var_pairs.size());
  std::vector<Rational> particular(static_cast<std::size_t>(nvars), Rational{0});
  std::vector<int> free_cols;
  // Compact RREF store replacing the dense null_basis (free_cols x nvars
  // Rationals: 288 KB for the quadrivariate degree-4 Gram, alive
  // alongside `aug`). Each pivot row of the RREF system is 1 at its pivot
  // column and nonzero only at free columns, so store ONLY those free
  // entries: pivot_cols.size() x free_cols.size() Rationals. `aug` dies
  // at the end of the else block; descent then works from this store.
  std::vector<int> pivot_cols;
  std::vector<Rational> rref_free;  // row-major: pivot ordinal x free ordinal
  if (h == 1) {
    // Fast path (degree 2): basis is {1} + unit vectors, so each Gram
    // variable Q[i][j] is determined by exactly one coefficient:
    // Q[i][j] = coeff(basis[i] + basis[j]) / (i == j ? 1 : 2).
    // No Gauss-Jordan over the (n(n+1)/2)^2 augmented matrix -- the
    // general path below is O(n^6) rational operations at n=29.
    // free_cols stays empty, so the caller falls through to
    // acceptable(build_matrix(vars_for({}))) exactly as before.
    for (const auto& [i, j] : var_pairs) {
      std::array<int, 28> sum{};
      for (int k = 0; k < 28; ++k)
        sum[static_cast<std::size_t>(k)] = basis[static_cast<std::size_t>(i)][static_cast<std::size_t>(k)] +
                                           basis[static_cast<std::size_t>(j)][static_cast<std::size_t>(k)];
      const auto it = coeffs.find(sum);
      if (it == coeffs.end()) continue;  // coefficient 0
      Rational value = it->second;
      if (i != j) {
        const auto halved = canon_rat_div(value, Rational{2});
        if (!halved) return false;
        value = *halved;
      }
      particular[static_cast<std::size_t>(var_index[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)])] = value;
    }
  } else {
    const int nrows = static_cast<int>(row_exps.size());
    const std::size_t aug_width = static_cast<std::size_t>(nvars) + 1;
    // Flat augmented matrix: ONE allocation instead of nrows+1 (row
    // vectors + per-row Rational{0} copies). Peak heap drops by the
    // per-row vector overhead/fragmentation; access via AT(r, c).
    std::vector<Rational> aug(static_cast<std::size_t>(nrows) * aug_width);
    const auto AT = [&](int r, int c) -> Rational& {
      return aug[static_cast<std::size_t>(r) * aug_width + static_cast<std::size_t>(c)];
    };
    const auto ATc = [&](int r, int c) -> const Rational& {
      return aug[static_cast<std::size_t>(r) * aug_width + static_cast<std::size_t>(c)];
    };
    for (int r = 0; r < nrows; ++r) {
      for (const auto& [i, j] : var_pairs) {
        const std::array<int, 28> sum{basis[static_cast<std::size_t>(i)][0] + basis[static_cast<std::size_t>(j)][0],
                                     basis[static_cast<std::size_t>(i)][1] + basis[static_cast<std::size_t>(j)][1],
                                     basis[static_cast<std::size_t>(i)][2] + basis[static_cast<std::size_t>(j)][2],
                                     basis[static_cast<std::size_t>(i)][3] + basis[static_cast<std::size_t>(j)][3],
                                     basis[static_cast<std::size_t>(i)][4] + basis[static_cast<std::size_t>(j)][4],
                                     basis[static_cast<std::size_t>(i)][5] + basis[static_cast<std::size_t>(j)][5],
                                     basis[static_cast<std::size_t>(i)][6] + basis[static_cast<std::size_t>(j)][6],
                                     basis[static_cast<std::size_t>(i)][7] + basis[static_cast<std::size_t>(j)][7],
                                     basis[static_cast<std::size_t>(i)][8] + basis[static_cast<std::size_t>(j)][8],
                                     basis[static_cast<std::size_t>(i)][9] + basis[static_cast<std::size_t>(j)][9],
                                     basis[static_cast<std::size_t>(i)][10] + basis[static_cast<std::size_t>(j)][10],
                                     basis[static_cast<std::size_t>(i)][11] + basis[static_cast<std::size_t>(j)][11],
                                     basis[static_cast<std::size_t>(i)][12] + basis[static_cast<std::size_t>(j)][12],
                                     basis[static_cast<std::size_t>(i)][13] + basis[static_cast<std::size_t>(j)][13],
                                     basis[static_cast<std::size_t>(i)][14] + basis[static_cast<std::size_t>(j)][14],
                                     basis[static_cast<std::size_t>(i)][15] + basis[static_cast<std::size_t>(j)][15],
                                     basis[static_cast<std::size_t>(i)][16] + basis[static_cast<std::size_t>(j)][16],
                                     basis[static_cast<std::size_t>(i)][17] + basis[static_cast<std::size_t>(j)][17],
                                     basis[static_cast<std::size_t>(i)][18] + basis[static_cast<std::size_t>(j)][18],
                                     basis[static_cast<std::size_t>(i)][19] + basis[static_cast<std::size_t>(j)][19],
                                     basis[static_cast<std::size_t>(i)][20] + basis[static_cast<std::size_t>(j)][20],
                                     basis[static_cast<std::size_t>(i)][21] + basis[static_cast<std::size_t>(j)][21],
                                     basis[static_cast<std::size_t>(i)][22] + basis[static_cast<std::size_t>(j)][22],
                                     basis[static_cast<std::size_t>(i)][23] + basis[static_cast<std::size_t>(j)][23],
                                     basis[static_cast<std::size_t>(i)][24] + basis[static_cast<std::size_t>(j)][24],
                                     basis[static_cast<std::size_t>(i)][25] + basis[static_cast<std::size_t>(j)][25],
                                     basis[static_cast<std::size_t>(i)][26] + basis[static_cast<std::size_t>(j)][26],
                                     basis[static_cast<std::size_t>(i)][27] + basis[static_cast<std::size_t>(j)][27]};
        if (sum == row_exps[static_cast<std::size_t>(r)])
          AT(r, var_index[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)]) = 
              Rational{i == j ? 1 : 2};
      }
      const auto it = coeffs.find(row_exps[static_cast<std::size_t>(r)]);
      if (it != coeffs.end()) AT(r, nvars) = it->second;
    }
    std::vector<int> pivot_row_for_col(static_cast<std::size_t>(nvars), -1);
    int row = 0;
    for (int col = 0; col < nvars && row < nrows; ++col) {
      int pivot = -1;
      for (int r = row; r < nrows; ++r) if (!ATc(r, col).is_zero()) { pivot = r; break; }
      if (pivot < 0) continue;
      for (std::size_t c = 0; c < aug_width; ++c)
        std::swap(AT(row, static_cast<int>(c)), AT(pivot, static_cast<int>(c)));
      const Rational piv = AT(row, col);
      for (int c = col; c <= nvars; ++c) {
        const auto scaled = canon_rat_div(AT(row, c), piv);
        if (!scaled) return false;
        AT(row, c) = *scaled;
      }
      for (int r = 0; r < nrows; ++r) {
        if (r == row || AT(r, col).is_zero()) continue;
        const Rational factor = AT(r, col);
        for (int c = col; c <= nvars; ++c) {
          const Rational sub = canon_rat_mul(factor, AT(row, c));
          AT(r, c) = canon_rat_sub(AT(r, c), sub);
        }
      }
      pivot_row_for_col[static_cast<std::size_t>(col)] = row; ++row;
    }
    for (int r = 0; r < nrows; ++r) {
      bool all_zero = true;
      for (int c = 0; c < nvars; ++c) if (!ATc(r, c).is_zero()) { all_zero = false; break; }
      if (all_zero && !AT(r, nvars).is_zero()) return false;
    }
    for (int col = 0; col < nvars; ++col) {
      if (pivot_row_for_col[static_cast<std::size_t>(col)] >= 0)
        particular[static_cast<std::size_t>(col)] = AT(pivot_row_for_col[static_cast<std::size_t>(col)], nvars);
      else free_cols.push_back(col);
    }
    for (int col = 0; col < nvars; ++col)
      if (pivot_row_for_col[static_cast<std::size_t>(col)] >= 0) pivot_cols.push_back(col);
    // Exact reserve: push_back growth would double past the 70x50 store
    // (6144 slots, 295 KB) and the overshoot would sit next to `aug`.
    rref_free.reserve(pivot_cols.size() * free_cols.size());
    for (int col : pivot_cols)
      for (int f : free_cols) rref_free.push_back(AT(pivot_row_for_col[static_cast<std::size_t>(col)], f));  }
  auto principal_det = [&](const std::vector<std::vector<Rational>>& mat, const std::vector<int>& idx) -> Rational {
    const int k = static_cast<int>(idx.size());
    std::vector<std::vector<Rational>> a(static_cast<std::size_t>(k), std::vector<Rational>(static_cast<std::size_t>(k), Rational{0}));
    for (int r = 0; r < k; ++r) for (int c = 0; c < k; ++c)
      a[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] = mat[static_cast<std::size_t>(idx[static_cast<std::size_t>(r)])][static_cast<std::size_t>(idx[static_cast<std::size_t>(c)])];
    Rational det{1}; int sign = 1;
    for (int col = 0; col < k; ++col) {
      int pivot = -1;
      for (int r = col; r < k; ++r) if (!a[static_cast<std::size_t>(r)][static_cast<std::size_t>(col)].is_zero()) { pivot = r; break; }
      if (pivot < 0) return Rational{0};
      if (pivot != col) { std::swap(a[static_cast<std::size_t>(col)], a[static_cast<std::size_t>(pivot)]); sign = -sign; }
      const Rational piv = a[static_cast<std::size_t>(col)][static_cast<std::size_t>(col)];
      det = canon_rat_mul(det, piv);
      for (int r = col + 1; r < k; ++r) {
        if (a[static_cast<std::size_t>(r)][static_cast<std::size_t>(col)].is_zero()) continue;
        const auto factor = canon_rat_div(a[static_cast<std::size_t>(r)][static_cast<std::size_t>(col)], piv);
        if (!factor) return Rational{0};
        for (int c = col; c < k; ++c) {
          const Rational sub = canon_rat_mul(*factor, a[static_cast<std::size_t>(col)][static_cast<std::size_t>(c)]);
          a[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] = canon_rat_sub(a[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)], sub);
        }
      }
    }
    return sign < 0 ? canon_rat_neg(det) : det;
  };
  // Kernel test for the strict (Property::Positive) variant: exact
  // Gauss-Jordan RREF of Q; every nullspace basis vector must have first
  // component 0. Sound and complete for a PSD Q on the hyperplane v_0 = 1
  // (see the header comment). Returns false on a non-pivotable column,
  // which cannot happen for a pivot chosen from a nonzero entry.
  const auto kernel_first_component_zero = [&](const std::vector<std::vector<Rational>>& mat) -> bool {
    std::vector<std::vector<Rational>> a = mat;
    std::vector<int> pivot_col_for_row;
    std::vector<bool> is_pivot(static_cast<std::size_t>(n), false);
    int row = 0;
    for (int col = 0; col < n && row < n; ++col) {
      int pivot = -1;
      for (int r = row; r < n; ++r)
        if (!a[static_cast<std::size_t>(r)][static_cast<std::size_t>(col)].is_zero()) { pivot = r; break; }
      if (pivot < 0) continue;
      std::swap(a[static_cast<std::size_t>(row)], a[static_cast<std::size_t>(pivot)]);
      const Rational piv = a[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)];
      for (int c = col; c < n; ++c) {
        const auto scaled = canon_rat_div(a[static_cast<std::size_t>(row)][static_cast<std::size_t>(c)], piv);
        if (!scaled) return false;
        a[static_cast<std::size_t>(row)][static_cast<std::size_t>(c)] = *scaled;
      }
      for (int r = 0; r < n; ++r) {
        if (r == row || a[static_cast<std::size_t>(r)][static_cast<std::size_t>(col)].is_zero()) continue;
        const Rational factor = a[static_cast<std::size_t>(r)][static_cast<std::size_t>(col)];
        for (int c = col; c < n; ++c) {
          const Rational sub = canon_rat_mul(factor, a[static_cast<std::size_t>(row)][static_cast<std::size_t>(c)]);
          a[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] =
              canon_rat_sub(a[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)], sub);
        }
      }
      pivot_col_for_row.push_back(col);
      is_pivot[static_cast<std::size_t>(col)] = true;
      ++row;
    }
    for (int free_col = 0; free_col < n; ++free_col) {
      if (is_pivot[static_cast<std::size_t>(free_col)]) continue;
      // Nullspace basis vector for this free variable: 1 at free_col,
      // -RREF[row][free_col] at each pivot column, 0 elsewhere. Only its
      // first component matters here.
      Rational first_component = free_col == 0 ? Rational{1} : Rational{0};
      for (std::size_t r = 0; r < pivot_col_for_row.size(); ++r)
        if (pivot_col_for_row[r] == 0)
          first_component = canon_rat_neg(a[r][static_cast<std::size_t>(free_col)]);
      if (!first_component.is_zero()) return false;
    }
    return true;
  };
  const auto build_matrix = [&](const std::vector<Rational>& vars) {
    std::vector<std::vector<Rational>> mat(static_cast<std::size_t>(n), std::vector<Rational>(static_cast<std::size_t>(n), Rational{0}));
    for (const auto& [i, j] : var_pairs) {
      mat[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] = vars[static_cast<std::size_t>(var_index[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)])];
      mat[static_cast<std::size_t>(j)][static_cast<std::size_t>(i)] = mat[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
    }
    return mat;
  };
  // Exact PSD test by symmetric elimination in pivot order (see the
  // header comment): a positive pivot is eliminated, a zero pivot forces
  // a zero row/column, a negative diagonal or a zero pivot with a nonzero
  // row refutes PSD. Equivalent to all principal minors >= 0, in O(k^3)
  // instead of 2^k determinants -- essential at n=15.
  const auto is_psd_elim = [](const std::vector<std::vector<Rational>>& mat_in) -> bool {
    std::vector<std::vector<Rational>> a = mat_in;
    const int k = static_cast<int>(a.size());
    std::vector<char> alive(static_cast<std::size_t>(k), 1);
    for (int p = 0; p < k; ++p) {
      if (!alive[static_cast<std::size_t>(p)]) continue;
      const Rational pivot = a[static_cast<std::size_t>(p)][static_cast<std::size_t>(p)];
      if (pivot.sign() < 0) return false;
      if (pivot.is_zero()) {
        for (int q = 0; q < k; ++q)
          if (alive[static_cast<std::size_t>(q)] && q != p &&
              !a[static_cast<std::size_t>(p)][static_cast<std::size_t>(q)].is_zero())
            return false;
        alive[static_cast<std::size_t>(p)] = 0;
        continue;
      }
      // Scaled pivot row once per pivot: a[q][p] * a[p][r] / pivot becomes
      // a[q][p] * (a[p][r] / pivot) -- one division per row entry instead
      // of a multiply+divide per matrix entry.
      std::vector<Rational> prow(static_cast<std::size_t>(k), Rational{0});
      for (int r = 0; r < k; ++r) {
        if (!alive[static_cast<std::size_t>(r)] || r == p) continue;
        const auto scaled = canon_rat_div(a[static_cast<std::size_t>(p)][static_cast<std::size_t>(r)], pivot);
        if (!scaled) return false;
        prow[static_cast<std::size_t>(r)] = *scaled;
      }
      for (int q = 0; q < k; ++q) {
        if (!alive[static_cast<std::size_t>(q)] || q == p) continue;
        for (int r = 0; r < k; ++r) {
          if (!alive[static_cast<std::size_t>(r)] || r == p) continue;
          a[static_cast<std::size_t>(q)][static_cast<std::size_t>(r)] =
              canon_rat_sub(a[static_cast<std::size_t>(q)][static_cast<std::size_t>(r)],
                            canon_rat_mul(a[static_cast<std::size_t>(q)][static_cast<std::size_t>(p)],
                                          prow[static_cast<std::size_t>(r)]));
        }
      }
      alive[static_cast<std::size_t>(p)] = 0;
    }
    return true;
  };
  // Violation score for the large-n descent (n > 10): same elimination,
  // counting negative pivots / zero pivots with nonzero rows and their
  // magnitude. Score 0 iff PSD (same argument as is_psd_elim), so
  // descent acceptance on score 0 stays exact; only the gradient is a
  // heuristic. Eliminating through a negative pivot keeps the score
  // informative instead of stopping at the first violation.
  const auto psd_score_elim = [&](const std::vector<std::vector<Rational>>& mat_in,
                                  long long count_limit) -> std::pair<long long, Rational> {
    std::vector<std::vector<Rational>> a = mat_in;
    const int k = static_cast<int>(a.size());
    std::vector<char> alive(static_cast<std::size_t>(k), 1);
    long long count = 0;
    Rational magnitude{0};
    for (int p = 0; p < k; ++p) {
      if (!alive[static_cast<std::size_t>(p)]) continue;
      const Rational pivot = a[static_cast<std::size_t>(p)][static_cast<std::size_t>(p)];
      if (pivot.sign() < 0) {
        ++count;
        magnitude = canon_rat_add(magnitude, canon_rat_neg(pivot));
        if (count > count_limit) return {count, magnitude};
      } else if (pivot.is_zero()) {
        bool bad = false;
        for (int q = 0; q < k; ++q) {
          if (!alive[static_cast<std::size_t>(q)] || q == p) continue;
          const Rational v = a[static_cast<std::size_t>(p)][static_cast<std::size_t>(q)];
          if (!v.is_zero()) {
            bad = true;
            magnitude = canon_rat_add(magnitude, v.sign() < 0 ? canon_rat_neg(v) : v);
          }
        }
        if (bad) {
          ++count;
          if (count > count_limit) return {count, magnitude};
        }
        alive[static_cast<std::size_t>(p)] = 0;
        continue;
      }
      std::vector<Rational> prow(static_cast<std::size_t>(k), Rational{0});
      for (int r = 0; r < k; ++r) {
        if (!alive[static_cast<std::size_t>(r)] || r == p) continue;
        const auto scaled = canon_rat_div(a[static_cast<std::size_t>(p)][static_cast<std::size_t>(r)], pivot);
        if (!scaled) return {count + 1, magnitude};
        prow[static_cast<std::size_t>(r)] = *scaled;
      }
      for (int q = 0; q < k; ++q) {
        if (!alive[static_cast<std::size_t>(q)] || q == p) continue;
        for (int r = 0; r < k; ++r) {
          if (!alive[static_cast<std::size_t>(r)] || r == p) continue;
          a[static_cast<std::size_t>(q)][static_cast<std::size_t>(r)] =
              canon_rat_sub(a[static_cast<std::size_t>(q)][static_cast<std::size_t>(r)],
                            canon_rat_mul(a[static_cast<std::size_t>(q)][static_cast<std::size_t>(p)],
                                          prow[static_cast<std::size_t>(r)]));
        }
      }
      alive[static_cast<std::size_t>(p)] = 0;
    }
    return {count, magnitude};
  };
  // PSD on the given index list; entries outside `allowed` (partial
  // search) are not checked. PSD only (>= 0): strictness for
  // Property::Positive is layered on top by the kernel test in
  // `acceptable`, not by requiring every minor > 0.
  const auto psd_on_allowed = [&](const std::vector<std::vector<Rational>>& mat,
                                  const std::vector<int>& allowed) -> bool {
    // Identity subset: no submatrix copy -- is_psd_elim copies once internally.
    if (allowed.size() == mat.size()) {
      bool identity = true;
      for (std::size_t i = 0; i < allowed.size(); ++i)
        if (allowed[i] != static_cast<int>(i)) { identity = false; break; }
      if (identity) return is_psd_elim(mat);
    }
    std::vector<std::vector<Rational>> sub(allowed.size());
    for (std::size_t r = 0; r < allowed.size(); ++r) {
      sub[r].resize(allowed.size());
      for (std::size_t c = 0; c < allowed.size(); ++c)
        sub[r][c] = mat[static_cast<std::size_t>(allowed[r])][static_cast<std::size_t>(allowed[c])];
    }
    return is_psd_elim(sub);
  };
  const auto all_indices = [&] {
    std::vector<int> idx;
    for (int i = 0; i < n; ++i) idx.push_back(i);
    return idx;
  };
  // Apply the first `count` free-variable assignments onto `vars`
  // (starting from a `particular` copy): free vars take the assignment,
  // pivot vars take -sum_t assignment[t] * RREF[pivot][t].
  auto apply_assignment = [&](std::vector<Rational>& vars,
                              const std::vector<Rational>& assignment, std::size_t count) {
    const std::size_t fc = free_cols.size();
    for (std::size_t t = 0; t < count; ++t)
      vars[static_cast<std::size_t>(free_cols[t])] = canon_rat_add(vars[static_cast<std::size_t>(free_cols[t])], assignment[t]);
    for (std::size_t p = 0; p < pivot_cols.size(); ++p) {
      Rational acc = vars[static_cast<std::size_t>(pivot_cols[p])];
      for (std::size_t t = 0; t < count; ++t) {
        const Rational& entry = rref_free[p * fc + t];
        if (!assignment[t].is_zero() && !entry.is_zero())
          acc = canon_rat_sub(acc, canon_rat_mul(assignment[t], entry));
      }
      vars[static_cast<std::size_t>(pivot_cols[p])] = acc;
    }
  };
  auto vars_for = [&](const std::vector<Rational>& assignment) {
    std::vector<Rational> vars = particular;
    apply_assignment(vars, assignment, assignment.size());
    return vars;
  };  // Full-matrix acceptance: PSD, and for the strict variant the kernel
  // test. Partial (allowed-subset) checks use psd_on_allowed alone,
  // which is a necessary condition for PSD and therefore a safe prune.
  const auto acceptable = [&](const std::vector<std::vector<Rational>>& mat) -> bool {
    if (!psd_on_allowed(mat, all_indices())) return false;
    return !require_positive_definite || kernel_first_component_zero(mat);
  };
  if (free_cols.empty()) return acceptable(build_matrix(vars_for({})));
  if (acceptable(build_matrix(vars_for(std::vector<Rational>(free_cols.size(), Rational{0}))))) return true;
  // Bounded rational grid, simplest values first, bounded by coefficient
  // size (capped at 8). Missing the grid is a refusal, not a disproof.
  long long bound = 2;
  for (const auto& [exps, c] : coeffs) {
    (void)exps;
    const Rational mag = c.sign() < 0 ? canon_rat_neg(c) : c;
    while (bound < 8 && mag > Rational{bound}) ++bound;
  }
  // last_affecting[v]: last free-variable position influencing Q entry v.
  std::vector<int> last_affecting(static_cast<std::size_t>(nvars), -1);
  for (std::size_t t = 0; t < free_cols.size(); ++t)
    last_affecting[static_cast<std::size_t>(free_cols[t])] = static_cast<int>(t);
  for (std::size_t p = 0; p < pivot_cols.size(); ++p)
    for (std::size_t t = 0; t < free_cols.size(); ++t)
      if (!rref_free[p * free_cols.size() + t].is_zero())
        last_affecting[static_cast<std::size_t>(pivot_cols[p])] = static_cast<int>(t);
  // Fixed-diagonal impossibility: a diagonal Q entry untouched by every free
  // variable must already be >= 0 (PSD). For the strict variant only the
  // first entry is additionally required > 0: Q00 = p(0), so Q00 fixed at
  // 0 rejects e.g. (x^2+y^2)^2 in O(1). A fixed 0 on a later diagonal
  // (e.g. the xy entry of x^4+y^4+z^4+1) is not an impossibility under
  // the kernel criterion, so it is left to the search.
  for (int i = 0; i < n; ++i) {
    const int v = var_index[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)];
    if (v >= 0 && last_affecting[static_cast<std::size_t>(v)] < 0) {
      const int s = particular[static_cast<std::size_t>(v)].sign();
      if (s < 0 || (require_positive_definite && i == 0 && s == 0)) return false;
    }
  }
  // Fixed-submatrix impossibility: every entry with last_affecting < 0 is
  // the same in every candidate, so a principal submatrix built only from
  // fixed entries must be PSD in every candidate. A negative minor here
  // rejects in O(2^n) instead of exhausting the descent budget (e.g. a
  // degree-4 trivariate form whose degree-2 block is fixed and indefinite).
  // Skipped for n > 10 (quadrivariate n=15, quinary n=21): the 2^n enumeration is the
  // cost being avoided there; the fixed-diagonal check above still runs.
  if (n <= 10) {
    const std::vector<std::vector<Rational>> fixed_mat = build_matrix(particular);
    for (int mask = 1; mask < (1 << n); ++mask) {
      std::vector<int> idx;
      bool all_fixed = true;
      for (int t = 0; t < n && all_fixed; ++t) {
        if ((mask & (1 << t)) == 0) continue;
        idx.push_back(t);
        for (int u : idx) {
          const int vi = var_index[static_cast<std::size_t>(t)][static_cast<std::size_t>(u)];
          const int v = vi >= 0 ? vi : var_index[static_cast<std::size_t>(u)][static_cast<std::size_t>(t)];
          if (v >= 0 && last_affecting[static_cast<std::size_t>(v)] >= 0) { all_fixed = false; break; }
        }
      }
      if (all_fixed && !idx.empty() && principal_det(fixed_mat, idx).sign() < 0) return false;
    }
  }
  const auto make_candidates = [&](std::vector<long long> dens) {
    std::vector<Rational> cands;
    for (long long den : dens)
      for (long long num = -bound * den; num <= bound * den; ++num) {
        const Rational cand(num, den);
        if (std::find(cands.begin(), cands.end(), cand) == cands.end()) cands.push_back(cand);
      }
    std::sort(cands.begin(), cands.end(), [](const Rational& a, const Rational& b) {
      const Rational aa = a.sign() < 0 ? canon_rat_neg(a) : a;
      const Rational bb = b.sign() < 0 ? canon_rat_neg(b) : b;
      if (aa != bb) return aa < bb;
      return a.denominator() < b.denominator();
    });
    return cands;
  };
  if (free_cols.size() <= 3u) {
    // Exact (within the bounded grid) depth-first search for low free
    // dimension; partial minors prune subtrees as soon as they fail.
    const std::vector<Rational> candidates = make_candidates({1LL, 2LL, 3LL, 4LL, 6LL, 8LL});
    std::vector<Rational> assignment(free_cols.size(), Rational{0});
    std::function<bool(std::size_t)> search = [&](std::size_t pos) -> bool {
      {
        std::vector<Rational> prefix_vars = particular;
        apply_assignment(prefix_vars, assignment, pos);        std::vector<int> allowed;
        for (int i = 0; i < n; ++i) {
          bool determined = true;
          for (int j = 0; j < n; ++j) {
            const int vi = var_index[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
            const int vj = var_index[static_cast<std::size_t>(j)][static_cast<std::size_t>(i)];
            const int v = vi >= 0 ? vi : vj;
            if (v >= 0 && last_affecting[static_cast<std::size_t>(v)] >= static_cast<int>(pos)) { determined = false; break; }
          }
          if (determined) allowed.push_back(i);
        }
        if (!allowed.empty() && !psd_on_allowed(build_matrix(prefix_vars), allowed)) return false;
      }
      if (pos == free_cols.size()) return acceptable(build_matrix(vars_for(assignment)));
      for (const Rational& cand : candidates) {
        assignment[pos] = cand;
        if (search(pos + 1)) return true;
      }
      return false;
    };
    return search(0);
  }
  // Free dimension >= 4 (degree-12 univariate, degree-4 bivariate,
  // trivariate and quadrivariate): an exhaustive grid is exponential
  // (~200^6) and must NOT be attempted. Use a hard-budgeted coordinate
  // descent over the bounded grid instead: only a fully PSD/PD candidate
  // (elimination PSD check + kernel test) is accepted, so the heuristic
  // affects speed only, never soundness. Evaluation budget caps the
  // worst case regardless of the input. The trivariate degree-4 Gram has
  // n=10 (1023 principal minors per evaluation vs 63 for n<=6), so its
  // budget is reduced to keep the wall-time cap comparable; the
  // quadrivariate Gram (n=15, ~50 free variables) scores with the O(n^3)
  // elimination score instead of enumerating minors. Missing the budget
  // is a refusal, not a disproof, exactly as with the grid bound.
  long long eval_budget = n > 6 ? 1500 : 12000;
  bool budget_exhausted = false;
  // Score: (number of violations, total violation magnitude), always
  // from the O(n^3) symmetric-elimination score (psd_score_elim):
  // score 0 iff PSD, same argument as is_psd_elim. The previous
  // principal-minor enumeration (2^n determinants per evaluation) for
  // n <= 10 was only a heuristic gradient and cost orders of magnitude
  // more; acceptance still requires score 0 plus the kernel test.
  // count_limit: stop as soon as the count exceeds it (candidate worse
  // than the incumbent by count alone).
  const auto evaluate = [&](const std::vector<Rational>& assignment, long long count_limit) {
    if (budget_exhausted) return std::pair<long long, Rational>{-1, Rational{0}};
    if (--eval_budget < 0) { budget_exhausted = true; return std::pair<long long, Rational>{-1, Rational{0}}; }
    return psd_score_elim(build_matrix(vars_for(assignment)), count_limit);
  };
  const auto is_accepted = [&](const std::vector<Rational>& assignment) -> bool {
    return !require_positive_definite || kernel_first_component_zero(build_matrix(vars_for(assignment)));
  };
  const auto descent = [&](std::vector<Rational> assignment,
                           const std::vector<Rational>& candidates) -> bool {
    auto current = evaluate(assignment, (1LL << 60));
    if (current.first == 0) return is_accepted(assignment);
    for (int step = 0; step < 60 && !budget_exhausted; ++step) {
      auto best = current;
      std::size_t best_pos = free_cols.size();
      Rational best_cand;
      for (std::size_t t = 0; t < assignment.size(); ++t) {
        for (const Rational& cand : candidates) {
          if (cand == assignment[t]) continue;
          std::vector<Rational> trial = assignment;
          trial[t] = cand;
          const auto score = evaluate(trial, best.first);
          if (score.first >= 0 && score < best) { best = score; best_pos = t; best_cand = cand; }
          if (budget_exhausted) break;
        }
        if (budget_exhausted) break;
      }
      if (best_pos == assignment.size() || budget_exhausted) return false;
      assignment[best_pos] = best_cand;
      current = best;
      if (current.first == 0) return is_accepted(assignment);
    }
    return current.first == 0 && is_accepted(assignment);
  };
  std::vector<Rational> zero_assignment(free_cols.size(), Rational{0});
  if (descent(zero_assignment, make_candidates({1LL, 2LL}))) return true;
  if (budget_exhausted) return false;
  if (descent(zero_assignment, make_candidates({1LL, 2LL, 3LL, 4LL, 6LL, 8LL}))) return true;
  return false;
}

// NonPositive via declared predicates: negative(x) (kind or less(x,0)) implies
// Memoized wrapper: gram_sos is a pure function of (expr, flag) -- no
// Assumptions input -- and prove()/decide()/sign_of() re-ask it on the
// same expression dozens of times per test. Thread-local, small, and
// checked before any work; expr_equal is structural, so distinct but
// equal expressions share entries and no verdict is ever shared across
// different inputs.
bool gram_sos_nonnegative(const Expression& expr, bool require_positive_definite) {
  struct Entry { Expression key; bool flag; bool result; };
  static thread_local std::vector<Entry> cache;
  for (auto it = cache.rbegin(); it != cache.rend(); ++it)
    if (it->flag == require_positive_definite && expr_equal(it->key, expr))
      return it->result;
  const bool result = gram_sos_nonnegative_impl(expr, require_positive_definite);
  if (cache.size() >= 16u) cache.erase(cache.begin());
  cache.push_back(Entry{expr, require_positive_definite, result});
  return result;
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

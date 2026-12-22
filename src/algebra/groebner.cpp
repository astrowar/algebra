// Implementacao de docs/GROEBNER_BASIS_IMPLEMENTATION.md (secoes 2-9): polinomios
// esparsos ordenados pela ordem monomial, normal_form, S-polinomios, Buchberger com
// criterio do produto e base reduzida. Sem excecoes: todo erro vira status no Ctx.
#include "symmath/algebra/groebner.hpp"

#include <algorithm>
#include <chrono>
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

  static Coeff qq(Rational value) {
    Coeff c;
    c.rat = value;
    return c;
  }
  static Coeff gf_value(long long value, long long prime) {
    Coeff c;
    c.gf = true;
    c.prime = prime;
    c.mod = value % prime;
    if (c.mod < 0) c.mod += prime;
    return c;
  }
  bool is_zero() const { return gf ? mod == 0 : rat.is_zero(); }
  bool is_one() const { return gf ? mod == 1 : rat.is_one(); }
  int bits() const {
    if (gf) {
      int b = 0;
      for (long long v = mod; v != 0; v >>= 1) ++b;
      return std::max(1, b);
    }
    return std::max(1, std::max(rat.numerator().bit_length(), rat.denominator().bit_length()));
  }
};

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

Coeff coeff_neg(const Coeff& a) {
  if (a.gf) {
    Coeff r = Coeff::gf_value(0, a.prime);
    r.mod = a.mod == 0 ? 0 : a.prime - a.mod;
    return r;
  }
  return Coeff::qq(Rational(-a.rat.numerator(), a.rat.denominator()));
}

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

// Inverso modular por Euclides estendido (p primo => existe para a != 0).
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

Coeff coeff_div(const Coeff& a, const Coeff& b) { return coeff_mul(a, coeff_inv(b)); }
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
  const char* reason = nullptr;
  GroebnerStats stats;

  bool fail(GroebnerStatus status, const char* why) {
    if (error == GroebnerStatus::Ok) {
      error = status;
      reason = why;
    }
    return false;
  }
  bool check_timeout() {
    if (limits.timeout_ms < 0) return true;
    const auto elapsed =
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() -
                                                              start)
            .count();
    return elapsed <= limits.timeout_ms || fail(GroebnerStatus::ResourceLimit, "timeout");
  }
  // Atualiza telemetria e aplica tetos de grau/termos/bits. Falso => erro ja registrado.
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
        return fail(GroebnerStatus::ResourceLimit, "max_degree");
      if (limits.max_coefficient_bits >= 0 && t.coeff.bits() > limits.max_coefficient_bits)
        return fail(GroebnerStatus::ResourceLimit, "max_coefficient_bits");
    }
    if (limits.max_total_terms >= 0 && static_cast<long long>(poly.size()) > limits.max_total_terms)
      return fail(GroebnerStatus::ResourceLimit, "max_total_terms");
    return true;
  }
};

bool exp_add_checked(const ExpVec& a, const ExpVec& b, ExpVec& out) {
  out.assign(a.size(), 0);
  for (std::size_t i = 0; i < a.size(); ++i) {
    if (a[i] > LLONG_MAX - b[i]) return false;
    out[i] = a[i] + b[i];
  }
  return true;
}

bool exp_divides(const ExpVec& a, const ExpVec& b) {
  for (std::size_t i = 0; i < a.size(); ++i)
    if (a[i] > b[i]) return false;
  return true;
}

ExpVec exp_quotient(const ExpVec& b, const ExpVec& a) {
  ExpVec out(a.size());
  for (std::size_t i = 0; i < a.size(); ++i) out[i] = b[i] - a[i];
  return out;
}

ExpVec exp_lcm(const ExpVec& a, const ExpVec& b) {
  ExpVec out(a.size());
  for (std::size_t i = 0; i < a.size(); ++i) out[i] = std::max(a[i], b[i]);
  return out;
}

bool exp_equal(const ExpVec& a, const ExpVec& b) { return a == b; }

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

std::optional<Poly> sub_poly(Ctx& ctx, const Poly& left, const Poly& right) {
  Poly negated = right;
  for (Term& t : negated) t.coeff = coeff_neg(t.coeff);
  return add_poly(ctx, left, negated);
}

std::optional<Poly> mul_term(Ctx& ctx, const Poly& poly, const Coeff& coeff, const ExpVec& shift) {
  if (poly.empty() || coeff.is_zero()) return Poly{};
  Poly out;
  out.reserve(poly.size());
  for (const Term& t : poly) {
    ExpVec next;
    if (!exp_add_checked(t.exp, shift, next))
      return ctx.fail(GroebnerStatus::Overflow, "exponent_overflow"), std::nullopt;
    out.push_back({coeff_mul(coeff, t.coeff), next});
  }
  if (!ctx.check_poly(out)) return std::nullopt;
  return out;  // deslocamento preserva a ordem (ordens monomials sao invariantes por translacao)
}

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

std::optional<Poly> monic_poly(Ctx& ctx, const Poly& poly) {
  if (poly.empty()) return Poly{};
  const Coeff inverse = coeff_inv(poly.front().coeff);
  Poly out = poly;
  for (Term& t : out) t.coeff = coeff_mul(t.coeff, inverse);
  if (!ctx.check_poly(out)) return std::nullopt;
  return out;
}

bool poly_equal(const Poly& a, const Poly& b) {
  if (a.size() != b.size()) return false;
  for (std::size_t i = 0; i < a.size(); ++i)
    if (!exp_equal(a[i].exp, b[i].exp) || !coeff_equal(a[i].coeff, b[i].coeff)) return false;
  return true;
}

std::optional<Poly> normal_form(Ctx& ctx, const Poly& input, const std::vector<Poly>& divisors) {
  Poly h = input;
  Poly remainder;
  while (!h.empty()) {
    if (!ctx.check_timeout()) return std::nullopt;
    ++ctx.stats.reduction_steps;
    if (ctx.limits.max_reduction_steps >= 0 &&
        ctx.stats.reduction_steps > ctx.limits.max_reduction_steps)
      return ctx.fail(GroebnerStatus::ResourceLimit, "max_reduction_steps"), std::nullopt;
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

std::optional<Poly> s_polynomial(Ctx& ctx, const Poly& p, const Poly& q) {
  const ExpVec m = exp_lcm(p.front().exp, q.front().exp);
  auto tp = mul_term(ctx, p, coeff_inv(p.front().coeff), exp_quotient(m, p.front().exp));
  if (!tp) return std::nullopt;
  auto tq = mul_term(ctx, q, coeff_inv(q.front().coeff), exp_quotient(m, q.front().exp));
  if (!tq) return std::nullopt;
  return sub_poly(ctx, *tp, *tq);
}

bool is_nonzero_constant(const Poly& poly) {
  if (poly.size() != 1) return false;
  for (long long e : poly.front().exp)
    if (e != 0) return false;
  return !poly.front().coeff.is_zero();
}

// -------------------------------------------------------------------- parsing ---
std::optional<Coeff> coeff_from_rational(Ctx& ctx, const Rational& value) {
  if (ctx.domain.kind == GroebnerDomainKind::GF) {
    if (!value.is_integer())
      return ctx.fail(GroebnerStatus::InvalidInput, "coefficient_not_in_field"), std::nullopt;
    const IntegerDivision div = value.numerator().divmod(Integer{ctx.domain.prime});
    if (!div.remainder.fits_long_long())
      return ctx.fail(GroebnerStatus::Overflow, "coefficient_overflow"), std::nullopt;
    return Coeff::gf_value(div.remainder.to_long_long(), ctx.domain.prime);
  }
  return Coeff::qq(value);
}

std::optional<Poly> parse_poly(Ctx& ctx, const Expression& expr, int depth);

std::optional<Poly> parse_pow(Ctx& ctx, const Expression& base_expr, const Expression& exp_expr,
                              int depth) {
  if (exp_expr.is_null() || exp_expr.type() != NodeType::Rational)
    return ctx.fail(GroebnerStatus::InvalidInput, "exponent_not_integer"), std::nullopt;
  const Rational exponent = exp_expr.rational_value();
  if (!exponent.is_integer() || exponent.is_negative())
    return ctx.fail(GroebnerStatus::InvalidInput, "exponent_not_nonnegative_integer"),
           std::nullopt;
  if (!exponent.numerator().fits_long_long())
    return ctx.fail(GroebnerStatus::Overflow, "exponent_overflow"), std::nullopt;
  const long long n = exponent.numerator().to_long_long();
  if (n > 100000)
    return ctx.fail(GroebnerStatus::Overflow, "exponent_too_large"), std::nullopt;
  if (n == 0) {
    Poly one;
    one.push_back({Coeff::qq(Rational{1}), ExpVec(ctx.vars.size(), 0)});
    if (ctx.domain.kind == GroebnerDomainKind::GF)
      one.front().coeff = Coeff::gf_value(1, ctx.domain.prime);
    return one;
  }
  auto base = parse_poly(ctx, base_expr, depth + 1);
  if (!base) return std::nullopt;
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

std::optional<Poly> parse_poly(Ctx& ctx, const Expression& expr, int depth) {
  if (expr.is_null())
    return ctx.fail(GroebnerStatus::InvalidInput, "null_expression"), std::nullopt;
  if (depth > 256)
    return ctx.fail(GroebnerStatus::ResourceLimit, "parse_depth"), std::nullopt;
  switch (expr.type()) {
    case NodeType::Rational: {
      auto coeff = coeff_from_rational(ctx, expr.rational_value());
      if (!coeff) return std::nullopt;
      if (coeff->is_zero()) return Poly{};
      Poly out;
      out.push_back({*coeff, ExpVec(ctx.vars.size(), 0)});
      if (!ctx.check_poly(out)) return std::nullopt;
      return out;
    }
    case NodeType::Symbol: {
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
      return ctx.fail(GroebnerStatus::InvalidInput, "undeclared_variable"), std::nullopt;
    }
    case NodeType::Add: {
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
    case NodeType::Mul: {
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
    case NodeType::Pow: {
      if (ast_arg_count(expr) != 2)
        return ctx.fail(GroebnerStatus::InvalidInput, "malformed_pow"), std::nullopt;
      return parse_pow(ctx, ast_arg_at(expr, 0), ast_arg_at(expr, 1), depth);
    }
    default:
      return ctx.fail(GroebnerStatus::InvalidInput, "non_polynomial_expression"), std::nullopt;
  }
}

std::optional<Poly> parse_generator(Ctx& ctx, const Expression& generator) {
  if (!generator.is_null() && generator.type() == NodeType::Fn &&
      generator.fn_kind() == FnKind::EvEqual) {
    if (ast_arg_count(generator) != 2)
      return ctx.fail(GroebnerStatus::InvalidInput, "malformed_equation"), std::nullopt;
    auto lhs = parse_poly(ctx, ast_arg_at(generator, 0), 0);
    if (!lhs) return std::nullopt;
    auto rhs = parse_poly(ctx, ast_arg_at(generator, 1), 0);
    if (!rhs) return std::nullopt;
    return sub_poly(ctx, *lhs, *rhs);
  }
  return parse_poly(ctx, generator, 0);
}

// ------------------------------------------------------------------- rendering ---
Expression coeff_to_expression(const Coeff& coeff) {
  if (coeff.gf) return number(coeff.mod);
  if (coeff.rat.is_integer()) return number(coeff.rat.numerator());
  return rational(coeff.rat.numerator(), coeff.rat.denominator());
}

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

Expression render_poly(const Ctx& ctx, const Poly& poly) {
  if (poly.empty()) return number(0);
  if (poly.size() == 1) return render_term(ctx, poly.front());
  std::vector<Expression> terms;
  for (const Term& t : poly) terms.push_back(render_term(ctx, t));
  return make_add(terms);
}

// ------------------------------------------------------------------ Buchberger ---
bool append_basis(Ctx& ctx, std::vector<Poly>& basis, Poly poly) {
  auto monic = monic_poly(ctx, poly);
  if (!monic) return false;
  for (const Poly& existing : basis)
    if (poly_equal(existing, *monic)) return true;  // duplicata exata: sem novo par
  if (ctx.limits.max_basis_elements >= 0 &&
      static_cast<long long>(basis.size()) >= ctx.limits.max_basis_elements)
    return ctx.fail(GroebnerStatus::ResourceLimit, "max_basis_elements");
  basis.push_back(std::move(*monic));
  return true;
}

// Devolve {status, basis} em polys internos; status != Ok => basis vazia.
struct BasisOutcome {
  GroebnerStatus status = GroebnerStatus::InternalError;
  const char* reason_ = nullptr;
  std::vector<Poly> basis;
};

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
    if (!append_basis(ctx, basis, *reduced)) {
      outcome.status = ctx.error;
      return outcome;
    }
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
        ctx.fail(GroebnerStatus::ResourceLimit, "max_pairs_processed");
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
      if (!append_basis(ctx, basis, *reduced)) {
        outcome.status = ctx.error;
        return outcome;
      }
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
      outcome.reason_ = "reduced_basis_empty";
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

// ------------------------------------------------------------------ validacao ---
bool validate_domain(const GroebnerDomain& domain, GroebnerStatus& status, const char*& reason) {
  if (domain.kind == GroebnerDomainKind::GF) {
    if (domain.prime <= 1 || !groebner_is_prime(domain.prime)) {
      status = GroebnerStatus::InvalidInput;
      reason = "non_prime_modulus";
      return false;
    }
  }
  return true;
}

bool validate_vars(const std::vector<Expression>& vars, Ctx& ctx) {
  ctx.vars = vars;
  for (const Expression& v : vars) {
    if (v.is_null() || v.type() != NodeType::Symbol)
      return ctx.fail(GroebnerStatus::InvalidInput, "variable_not_symbol"), false;
    const Identifier id = v.symbol_identity();
    for (const Identifier& seen : ctx.var_ids)
      if (id == seen) return ctx.fail(GroebnerStatus::InvalidInput, "duplicate_variable"), false;
    ctx.var_ids.push_back(id);
  }
  return true;
}

Ctx make_ctx(const std::vector<Expression>& /*vars*/, GroebnerOrder order,
             const GroebnerDomain& domain, const GroebnerLimits& limits) {
  Ctx ctx;
  ctx.order = order;
  ctx.domain = domain;
  ctx.limits = limits;
  return ctx;
}

GroebnerResult run_with_parsed(Ctx& ctx, const std::vector<Poly>& inputs) {
  GroebnerResult result;
  result.stats = ctx.stats;
  BasisOutcome outcome = compute_basis(ctx, inputs);
  result.stats = ctx.stats;
  if (outcome.status != GroebnerStatus::Ok) {
    result.status = outcome.status;
    result.reason = ctx.reason != nullptr ? ctx.reason : outcome.reason_;
    return result;
  }
  for (const Poly& g : outcome.basis) result.basis.push_back(render_poly(ctx, g));
  result.status = GroebnerStatus::Ok;
  return result;
}

}  // namespace

const char* groebner_order_name(GroebnerOrder order) {
  switch (order) {
    case GroebnerOrder::Lex: return "lex";
    case GroebnerOrder::Grlex: return "grlex";
    case GroebnerOrder::Grevlex: return "grevlex";
  }
  return "unknown";
}

GroebnerDomain groebner_qq() { return GroebnerDomain{}; }

GroebnerDomain groebner_gf(long long prime) {
  GroebnerDomain domain;
  domain.kind = GroebnerDomainKind::GF;
  domain.prime = prime;
  return domain;
}

bool groebner_is_prime(long long value) {
  if (value < 2) return false;
  if (value % 2 == 0) return value == 2;
  for (long long d = 3; d <= value / d; d += 2)
    if (value % d == 0) return false;
  return true;
}

const char* groebner_status_name(GroebnerStatus status) {
  switch (status) {
    case GroebnerStatus::Ok: return "ok";
    case GroebnerStatus::InvalidInput: return "invalid_input";
    case GroebnerStatus::Unsupported: return "unsupported";
    case GroebnerStatus::ResourceLimit: return "resource_limit";
    case GroebnerStatus::Overflow: return "overflow";
    case GroebnerStatus::Cancelled: return "cancelled";
    case GroebnerStatus::InternalError: return "internal_error";
  }
  return "unknown";
}

GroebnerResult groebner(const std::vector<Expression>& generators,
                        const std::vector<Expression>& vars, GroebnerOrder order,
                        GroebnerDomain domain, const GroebnerLimits& limits) {
  GroebnerStatus status;
  const char* reason = nullptr;
  if (!validate_domain(domain, status, reason)) {
    GroebnerResult result;
    result.status = status;
    result.reason = reason;
    return result;
  }
  Ctx ctx = make_ctx(vars, order, domain, limits);
  if (!validate_vars(vars, ctx)) {
    GroebnerResult result;
    result.status = ctx.error;
    result.reason = ctx.reason;
    return result;
  }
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

GroebnerReductionResult polynomial_reduce(const Expression& f,
                                          const std::vector<Expression>& divisors,
                                          const std::vector<Expression>& vars, GroebnerOrder order,
                                          GroebnerDomain domain, const GroebnerLimits& limits) {
  GroebnerReductionResult result;
  GroebnerStatus status;
  const char* reason = nullptr;
  if (!validate_domain(domain, status, reason)) {
    result.status = status;
    result.reason = reason;
    return result;
  }
  Ctx ctx = make_ctx(vars, order, domain, limits);
  if (!validate_vars(vars, ctx)) {
    result.status = ctx.error;
    result.reason = ctx.reason;
    return result;
  }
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

bool is_groebner(const std::vector<Expression>& basis, const std::vector<Expression>& vars,
                 GroebnerOrder order, GroebnerDomain domain, const GroebnerLimits& limits) {
  GroebnerStatus status;
  const char* reason = nullptr;
  if (!validate_domain(domain, status, reason)) return false;
  Ctx ctx = make_ctx(vars, order, domain, limits);
  if (!validate_vars(vars, ctx)) return false;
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

bool ideal_contains(const std::vector<Expression>& basis, const Expression& f,
                    const std::vector<Expression>& vars, GroebnerOrder order,
                    GroebnerDomain domain, const GroebnerLimits& limits) {
  GroebnerReductionResult reduction = polynomial_reduce(f, basis, vars, order, domain, limits);
  if (!reduction.ok()) return false;
  auto zero = polynomial_reduce(number(0), basis, vars, order, domain, limits);
  return zero.ok() && expr_equal(reduction.remainder, zero.remainder);
}

GroebnerResult eliminate(const std::vector<Expression>& generators,
                         const std::vector<Expression>& vars,
                         const std::vector<Expression>& eliminated, GroebnerDomain domain,
                         const GroebnerLimits& limits) {
  GroebnerStatus status;
  const char* reason = nullptr;
  if (!validate_domain(domain, status, reason)) {
    GroebnerResult result;
    result.status = status;
    result.reason = reason;
    return result;
  }
  // Reordena: eliminadas primeiro (na ordem dada), restantes na ordem original.
  std::vector<Expression> reordered;
  for (const Expression& e : eliminated) {
    bool found = false;
    for (const Expression& v : vars)
      if (!v.is_null() && !e.is_null() && v.type() == NodeType::Symbol &&
          e.type() == NodeType::Symbol && e.symbol_identity() == v.symbol_identity()) {
        found = true;
        break;
      }
    if (!found) {
      GroebnerResult result;
      result.status = GroebnerStatus::InvalidInput;
      result.reason = "eliminated_variable_not_declared";
      return result;
    }
    reordered.push_back(e);
  }
  for (const Expression& v : vars) {
    bool is_eliminated = false;
    for (const Expression& e : eliminated)
      if (!v.is_null() && !e.is_null() && e.type() == NodeType::Symbol &&
          e.symbol_identity() == v.symbol_identity()) {
        is_eliminated = true;
        break;
      }
    if (!is_eliminated) reordered.push_back(v);
  }
  Ctx ctx = make_ctx(reordered, GroebnerOrder::Lex, domain, limits);
  if (!validate_vars(reordered, ctx)) {
    GroebnerResult result;
    result.status = ctx.error;
    result.reason = ctx.reason;
    return result;
  }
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

int groebner_compare_exponents(const std::vector<long long>& a, const std::vector<long long>& b,
                               GroebnerOrder order) {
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

bool monomial_divides(const std::vector<long long>& a, const std::vector<long long>& b) {
  if (a.size() != b.size()) return false;
  return exp_divides(a, b);
}

std::optional<std::vector<long long>> monomial_quotient(const std::vector<long long>& b,
                                                        const std::vector<long long>& a) {
  if (!monomial_divides(a, b)) return std::nullopt;
  return exp_quotient(b, a);
}

std::vector<long long> monomial_lcm(const std::vector<long long>& a, const std::vector<long long>& b) {
  if (a.size() != b.size()) return {};
  return exp_lcm(a, b);
}

bool monomials_coprime(const std::vector<long long>& a, const std::vector<long long>& b) {
  if (a.size() != b.size()) return false;
  for (std::size_t i = 0; i < a.size(); ++i)
    if (std::min(a[i], b[i]) != 0) return false;
  return true;
}

GroebnerExpressionResult groebner_monic(const Expression& f, const std::vector<Expression>& vars,
                                        GroebnerDomain domain) {
  GroebnerExpressionResult result;
  GroebnerStatus status;
  const char* reason = nullptr;
  if (!validate_domain(domain, status, reason)) {
    result.status = status;
    result.reason = reason;
    return result;
  }
  Ctx ctx = make_ctx(vars, GroebnerOrder::Lex, domain, GroebnerLimits{});
  if (!validate_vars(vars, ctx)) {
    result.status = ctx.error;
    result.reason = ctx.reason;
    return result;
  }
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

GroebnerExpressionResult groebner_s_polynomial(const Expression& p, const Expression& q,
                                               const std::vector<Expression>& vars,
                                               GroebnerOrder order, GroebnerDomain domain) {
  GroebnerExpressionResult result;
  GroebnerStatus status;
  const char* reason = nullptr;
  if (!validate_domain(domain, status, reason)) {
    result.status = status;
    result.reason = reason;
    return result;
  }
  Ctx ctx = make_ctx(vars, order, domain, GroebnerLimits{});
  if (!validate_vars(vars, ctx)) {
    result.status = ctx.error;
    result.reason = ctx.reason;
    return result;
  }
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
    result.reason = "zero_polynomial_in_s_polynomial";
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

const char* groebner_verification_name(GroebnerVerification verdict) {
  switch (verdict) {
    case GroebnerVerification::Valid: return "valid";
    case GroebnerVerification::InvalidInput: return "invalid_input";
    case GroebnerVerification::ResourceLimit: return "resource_limit";
    case GroebnerVerification::Overflow: return "overflow";
    case GroebnerVerification::Unsupported: return "unsupported";
    case GroebnerVerification::ZeroPolynomial: return "zero_polynomial";
    case GroebnerVerification::NotMonic: return "not_monic";
    case GroebnerVerification::NotReduced: return "not_reduced";
    case GroebnerVerification::GeneratorNotInIdeal: return "generator_not_in_ideal";
    case GroebnerVerification::SPolynomialNonzero: return "s_polynomial_nonzero";
    case GroebnerVerification::BasisMismatch: return "basis_mismatch";
  }
  return "unknown";
}

GroebnerVerificationResult groebner_verify(const std::vector<Expression>& generators,
                                           const std::vector<Expression>& candidate,
                                           const std::vector<Expression>& vars, GroebnerOrder order,
                                           GroebnerDomain domain, const GroebnerLimits& limits) {
  GroebnerVerificationResult result;
  GroebnerStatus status;
  const char* reason = nullptr;
  if (!validate_domain(domain, status, reason)) {
    result.verdict = GroebnerVerification::InvalidInput;
    result.reason = reason;
    return result;
  }
  Ctx ctx = make_ctx(vars, order, domain, limits);
  if (!validate_vars(vars, ctx)) {
    result.verdict = GroebnerVerification::InvalidInput;
    result.reason = ctx.reason;
    return result;
  }
  std::vector<Poly> input_polys;
  for (const Expression& generator : generators) {
    auto parsed = parse_generator(ctx, generator);
    if (!parsed) {
      result.verdict = ctx.error == GroebnerStatus::ResourceLimit
                           ? GroebnerVerification::ResourceLimit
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
      result.reason = "candidate_contains_zero";
      return result;
    }
    candidate_polys.push_back(*parsed);
  }
  for (const Poly& g : candidate_polys) {
    if (!coeff_equal(g.front().coeff, Coeff::qq(Rational{1})) &&
        !(g.front().coeff.gf && g.front().coeff.mod == 1)) {
      result.verdict = GroebnerVerification::NotMonic;
      result.reason = "candidate_not_monic";
      return result;
    }
  }
  for (std::size_t i = 0; i < candidate_polys.size(); ++i)
    for (std::size_t j = 0; j < candidate_polys.size(); ++j) {
      if (i == j) continue;
      for (const Term& t : candidate_polys[i])
        if (exp_divides(candidate_polys[j].front().exp, t.exp)) {
          result.verdict = GroebnerVerification::NotReduced;
          result.reason = "term_divisible_by_other_leading";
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
      result.reason = "generator_remainder_nonzero";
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
        result.reason = "s_polynomial_remainder_nonzero";
        return result;
      }
    }
  // Unicidade da base reduzida: compara com a base recomputada de F (fecha o sentido
  // G subset ideal(F) que os testes acima nao provam).
  BasisOutcome expected = compute_basis(ctx, input_polys);
  if (expected.status != GroebnerStatus::Ok) {
    result.verdict = expected.status == GroebnerStatus::ResourceLimit
                         ? GroebnerVerification::ResourceLimit
                         : GroebnerVerification::InvalidInput;
    result.reason = ctx.reason != nullptr ? ctx.reason : expected.reason_;
    return result;
  }
  if (expected.basis.size() != candidate_polys.size()) {
    result.verdict = GroebnerVerification::BasisMismatch;
    result.reason = "basis_size_mismatch";
    return result;
  }
  for (std::size_t i = 0; i < expected.basis.size(); ++i)
    if (!poly_equal(expected.basis[i], candidate_polys[i])) {
      result.verdict = GroebnerVerification::BasisMismatch;
      result.reason = "basis_poly_mismatch";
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

bool mentions_var(const Expression& expr, const Expression& var) {
  if (expr.is_null()) return false;
  if (expr.type() == NodeType::Symbol) return expr.symbol_identity() == var.symbol_identity();
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expr); ++ast_arg_i) {
    if (mentions_var(ast_arg_at(expr, ast_arg_i), var)) return true;
  }
  return false;
}

int var_position(const std::vector<Expression>& unknowns, const Expression& expr) {
  if (expr.type() != NodeType::Symbol) return -1;
  for (std::size_t i = 0; i < unknowns.size(); ++i)
    if (expr.symbol_identity() == unknowns[i].symbol_identity()) return static_cast<int>(i);
  return -1;
}

/* Maior/menor posicao de variavel em expr; -1 se expr nao menciona variavel alguma. */
int max_var_position(const Expression& expr, const std::vector<Expression>& unknowns) {
  int best = -1;
  if (expr.type() == NodeType::Symbol) return var_position(unknowns, expr);
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expr); ++ast_arg_i) {
    best = std::max(best, max_var_position(ast_arg_at(expr, ast_arg_i), unknowns));
  }
  return best;
}
int min_var_position(const Expression& expr, const std::vector<Expression>& unknowns) {
  int best = -1;
  if (expr.type() == NodeType::Symbol) return var_position(unknowns, expr);
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expr); ++ast_arg_i) {
    const int child_min = min_var_position(ast_arg_at(expr, ast_arg_i), unknowns);
    if (child_min >= 0 && (best < 0 || child_min < best)) best = child_min;
  }
  return best;
}

/* Extrai solucoes descendo de idx = n-1 (menor variavel) para 0. Devolve false
 * somente com recusa estrutural nomeada; ramos mortos (constante nao nula apos
 * substituicao) sao sucesso sem solucao. */
bool extract_level(int idx, const std::vector<Replacement>& partial,
                   const std::vector<Expression>& basis,
                   const std::vector<Expression>& unknowns,
                   std::vector<std::vector<Replacement>>* out, const char** refusal) {
  if (idx < 0) {
    std::vector<Replacement> ordered;
    for (const Expression& var : unknowns)
      for (const Replacement& rep : partial)
        if (rep.from.symbol_identity() == var.symbol_identity()) ordered.push_back(rep);
    if (ordered.size() == unknowns.size()) out->push_back(ordered);
    return true;
  }
  const Expression var = unknowns[static_cast<std::size_t>(idx)];
  std::vector<Expression> univariates;
  for (const Expression& poly : basis) {
    Expression substituted;
#ifndef SYMMATH_NO_EXCEPTIONS
    try {
      substituted = expand(substitute(poly, partial));
    } catch (...) {
      *refusal = "groebner_substitution_failed";
      return false;
    }
#else
    /* Sem excecoes o callee faz trap (canal documentado do perfil); o catch e' rede de host. */
    substituted = expand(substitute(poly, partial));
#endif
    if (min_var_position(substituted, unknowns) < 0) {
      /* constante apos substituicao: nao nula mata o ramo; nula e trivial. */
      if (const auto rat = substituted.try_rational(); rat.has_value() && !rat->is_zero()) return true;
      continue;
    }
    if (min_var_position(substituted, unknowns) < idx) continue;  /* menciona variavel anterior */
    if (max_var_position(substituted, unknowns) > idx) {
      *refusal = "groebner_not_zero_dimensional";
      return false;
    }
    if (!mentions_var(substituted, var)) {
      *refusal = "groebner_not_zero_dimensional";
      return false;
    }
    univariates.push_back(substituted);
  }
  if (univariates.empty()) {
    *refusal = "groebner_not_zero_dimensional";
    return false;
  }
  Expression gcd_poly = univariates.front();
  for (std::size_t k = 1; k < univariates.size(); ++k) {
#ifndef SYMMATH_NO_EXCEPTIONS
    try {
      gcd_poly = polynomial_gcd(gcd_poly, univariates[k]);
    } catch (...) {
      gcd_poly = Expression();
    }
#else
    gcd_poly = polynomial_gcd(gcd_poly, univariates[k]);
#endif
    if (gcd_poly.is_null()) {
      *refusal = "groebner_univariate_unsolved";
      return false;
    }
  }
  if (const auto rat = expand(gcd_poly).try_rational(); rat.has_value()) {
    /* gcd constante: nao ha raiz comum — ramo morto (ou polinomio constante nao nulo). */
    return true;
  }
  SolutionSet roots;
#ifndef SYMMATH_NO_EXCEPTIONS
  try {
    roots = solve_one({cond_equal(gcd_poly, number(0))}, var, Assumptions(), SolveOptions());
  } catch (...) {
    *refusal = "groebner_univariate_unsolved";
    return false;
  }
#else
  roots = solve_one({cond_equal(gcd_poly, number(0))}, var, Assumptions(), SolveOptions());
#endif
  if (roots.failure != FailureKind::None || (roots.solutions.empty() && !roots.proven_empty())) {
    *refusal = "groebner_univariate_unsolved";
    return false;
  }
  for (const auto& assignment : roots.solutions) {
    if (assignment.size() != 1u ||
        assignment.front().from.symbol_identity() != var.symbol_identity()) {
      *refusal = "groebner_univariate_unsolved";
      return false;
    }
    std::vector<Replacement> next = partial;
    next.push_back(assignment.front());
    if (!extract_level(idx - 1, next, basis, unknowns, out, refusal)) return false;
  }
  return true;
}

}  // namespace

GroebnerSolveResult groebner_solve_system(const std::vector<Expression>& equations,
                                          const std::vector<Expression>& unknowns,
                                          const GroebnerSolveLimits& limits) {
  GroebnerSolveResult result;
  if (unknowns.empty()) {
    result.failure = FailureKind::InvalidArgument;
    return result;
  }
  for (const Expression& var : unknowns) {
    if (var.is_null() || var.type() != NodeType::Symbol) {
      result.failure = FailureKind::InvalidArgument;
      return result;
    }
  }
  std::vector<Expression> generators;
  for (const Expression& eq : equations) {
    if (eq.is_null() || eq.type() != NodeType::Fn || eq.fn_kind() != FnKind::EvEqual ||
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
        result.reason = "groebner_resource_limit";
        break;
      case GroebnerStatus::Overflow:
        // FailureKind nao tem canal Overflow: ResourceLimit e a categoria de limite
        // computacional; o literal preserva a distincao exata do fallback historico.
        result.failure = FailureKind::ResourceLimit;
        result.reason = "groebner_overflow";
        break;
      case GroebnerStatus::InvalidInput:
        result.failure = FailureKind::InvalidArgument;
        break;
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
  std::vector<std::vector<Replacement>> solutions;
  const char* extract_refusal = nullptr;
  if (!extract_level(static_cast<int>(unknowns.size()) - 1, {}, groebner_result.basis, unknowns,
                     &solutions, &extract_refusal)) {
    result.failure = FailureKind::NotSupported;
    result.reason = extract_refusal != nullptr ? extract_refusal : "groebner_not_zero_dimensional";
    return result;
  }
  if (solutions.empty()) {
    // DECISAO PRESERVADA (ver header): sucesso sem solucao de extract_level nao e prova
    // de vazio — ramos mortos sao indistinguiveis de extracao inconclusiva aqui.
    result.failure = FailureKind::NotSupported;
    result.reason = "groebner_not_zero_dimensional";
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

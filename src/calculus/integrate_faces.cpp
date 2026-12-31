// integrate_faces.cpp — faces publicas de integracao (extraidas de integrate.cpp):
// integrate_over_rectangle e laplace_transform (+ helpers anonimos de Laplace).
// Dependencias: apenas API publica + headers internos (sem helpers de integrate.cpp).

#include "symmath/calculus/integrate.hpp"

#include "internal/ast_args.hpp"   // mentions_symbol
#include "internal/poly_canon.hpp"   // canon_rat_mul

#include "symmath/algebra/expand.hpp"
#include "symmath/algebra/simplify.hpp"
#include "symmath/algebra/structural.hpp"   // substitute (verificacao por integral em laplace_transform)
#include "symmath/core/equivalence.hpp"     // equivalent (verificacao por integral em laplace_transform)
#include "symmath/calculus/differentiate.hpp"


namespace symmath {

// ===== IntegrateOverRegion: retangulo (produto de dois intervalos) ==========================
// Integracao ITERADA em dois estagios pela face definida do motor integrate(): primeiro em
// x (interno), depois em y (externo) sobre o resultado do primeiro. Cada estagio e um
// integrate_definite completo (primitiva verificada pelo oraculo + F(b)-F(a)); sem
// primitiva verificada o estagio devolve valor nulo e a recusa aqui e nomeada POR ESTAGIO,
// em vez de propagar um generico NotSupported sem dizer qual integral falhou.

IntegrateOverRectangleResult integrate_over_rectangle(
    const Expression& expression,
    const Expression& x, const Expression& x_lower, const Expression& x_upper,
    const Expression& y, const Expression& y_lower, const Expression& y_upper,
    const Assumptions& assumptions, const IntegrateOptions& options) {
  IntegrateOverRectangleResult result;
  if (expression.is_null() || x.is_null() || x_lower.is_null() || x_upper.is_null() ||
      y.is_null() || y_lower.is_null() || y_upper.is_null() || expr_equal(x, y)) {
    result.failure = FailureKind::InvalidArgument;
    result.refusal = RectangleIntegrationRefusal::InvalidInput;
    return result;
  }
  // Retangulo = PRODUTO de intervalos: nenhuma borda pode mencionar x ou y. Uma borda
  // dependente (ex.: y in [0, x]) e uma regiao dependente — fora desta face minima.
  for (const Expression& bound : {x_lower, x_upper, y_lower, y_upper}) {
    if (mentions_symbol(bound, x) || mentions_symbol(bound, y)) {
      result.failure = FailureKind::InvalidArgument;
      result.refusal = RectangleIntegrationRefusal::BoundDependsOnVariable;
      return result;
    }
  }
  const IntegrationResult inner = integrate_definite(expression, IteratedRange{x, x_lower, x_upper}, assumptions, options);
  if (!inner.resolved()) {
    result.status = inner.status;
    result.failure = inner.failure != FailureKind::None ? inner.failure : FailureKind::NotSupported;
    result.refusal = RectangleIntegrationRefusal::InnerIntegralFailed;
    result.conditions = inner.conditions;
    return result;
  }
  const IntegrationResult outer = integrate_definite(inner.value, IteratedRange{y, y_lower, y_upper}, assumptions, options);
  if (!outer.resolved()) {
    result.status = outer.status;
    result.failure = outer.failure != FailureKind::None ? outer.failure : FailureKind::NotSupported;
    result.refusal = RectangleIntegrationRefusal::OuterIntegralFailed;
    result.conditions = outer.conditions;
    return result;
  }
  result.value = outer.value;
  result.status = outer.status;
  result.failure = FailureKind::None;
  result.refusal = RectangleIntegrationRefusal::None;
  result.conditions = conjunction(inner.conditions, outer.conditions);
  return result;
}

// ===== Transformada de Laplace (C-F18) =======================================================
namespace {

/// True quando var ocorre em algum lugar da árvore de e.
bool laplace_mentions(const Expression& e, const Expression& var) {
  if (e.is_null()) return false;
  if (expr_equal(e, var)) return true;
  for (const Expression& child : e.args())
    if (laplace_mentions(child, var)) return true;
  return false;
}
/// True quando e não contém var (negação de laplace_mentions).
bool laplace_free_of(const Expression& e, const Expression& var) {
  return !laplace_mentions(e, var);
}
/// Fatores de e quando e é nó de cabeça head; caso contrário, lista unitária com e.
std::vector<Expression> laplace_flatten(const Expression& e, NodeIdentity head) {
  if (e.type() == head) return e.args();
  return std::vector<Expression>{e};
}

struct LinearArg { bool ok = false; Expression coeff; Expression constant; };
// arg = coeff*var + constant, com coeff/constant livres de var; caso contrario ok=false.
LinearArg parse_linear_arg(const Expression& arg, const Expression& var) {
  LinearArg out;
  if (expr_equal(arg, var)) { out.ok = true; out.coeff = number(1); out.constant = number(0); return out; }
  if (laplace_free_of(arg, var)) { out.ok = true; out.coeff = number(0); out.constant = arg; return out; }
  if (arg.type() == identity_of(AlgebraicNodeType::Mul)) {
    bool saw_var = false;
    for (const Expression& f : laplace_flatten(arg, identity_of(AlgebraicNodeType::Mul))) {
      if (expr_equal(f, var)) {
        if (saw_var) return LinearArg{};  // var duplicado: nao afim
        saw_var = true;
        out.coeff = out.ok ? out.coeff : number(1);
        out.ok = true;
      } else if (laplace_free_of(f, var)) {
        out.coeff = out.ok ? out.coeff * f : f;
        out.ok = true;
      } else return LinearArg{};
    }
    if (!saw_var) return LinearArg{};
    out.constant = number(0);
    return out;
  }
  if (arg.type() == identity_of(AlgebraicNodeType::Add)) {
    Expression constant_part = number(0);
    bool saw_var = false;
    for (const Expression& term : laplace_flatten(arg, identity_of(AlgebraicNodeType::Add))) {
      if (laplace_free_of(term, var)) { constant_part = constant_part + term; continue; }
      if (saw_var) return LinearArg{};  // dois termos em var: nao afim
      saw_var = true;
      if (expr_equal(term, var)) { out.coeff = number(1); }
      else if (term.type() == identity_of(AlgebraicNodeType::Mul)) {
        Expression coeff = number(1); bool has_var = false;
        for (const Expression& f : laplace_flatten(term, identity_of(AlgebraicNodeType::Mul))) {
          if (expr_equal(f, var)) { if (has_var) return LinearArg{}; has_var = true; }
          else if (laplace_free_of(f, var)) coeff = coeff * f;
          else return LinearArg{};
        }
        if (!has_var) return LinearArg{};
        out.coeff = coeff;
      } else return LinearArg{};
    }
    if (!saw_var) return LinearArg{};
    out.ok = true; out.constant = constant_part;
    return out;
  }
  return LinearArg{};
}

constexpr long long kLaplaceMaxPower = 32;
/// Fatorial n! como Expression (Integer exato).
Expression laplace_factorial(long long n) {
  Integer fact(1);
  for (long long k = 2; k <= n; ++k) fact = fact * Integer(k);
  return number(fact);
}

struct LaplaceTerm {
  Expression coeff = number(1);
  long long power = 0;
  bool has_exp = false; Expression exp_a; Expression exp_const_factor = number(1);
  bool has_trig = false; FnKind trig_kind = FnKind::None; Expression trig_b;
  bool zero_term = false;  // sin(0*t): termo identicamente nulo
  LaplaceRefusal refusal = LaplaceRefusal::None;
};

/// Decompõe um termo de Laplace em coeficiente × var^power × exp/trig, com recusa tipada fora da tabela.
LaplaceTerm parse_laplace_term(const Expression& term, const Expression& var) {
  LaplaceTerm parsed;
  for (const Expression& factor : laplace_flatten(term, identity_of(AlgebraicNodeType::Mul))) {
    if (laplace_free_of(factor, var)) { parsed.coeff = parsed.coeff * factor; continue; }
    if (expr_equal(factor, var)) { parsed.power += 1; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && factor.args().size() == 2u &&
        expr_equal(factor.args()[0], var)) {
      const auto exp_rat = factor.args()[1].try_rational();
      if (!exp_rat || !exp_rat->is_integer()) { parsed.refusal = LaplaceRefusal::NonIntegerPower; return parsed; }
      if (!exp_rat->numerator().fits_long_long()) { parsed.refusal = LaplaceRefusal::PowerTooLarge; return parsed; }
      const long long n = exp_rat->numerator().to_long_long();
      if (n < 0) { parsed.refusal = LaplaceRefusal::NegativePower; return parsed; }
      if (n > kLaplaceMaxPower) { parsed.refusal = LaplaceRefusal::PowerTooLarge; return parsed; }
      parsed.power += n; continue;
    }
    if (factor.type() == identity_of(FunctionalNodeType::Fn) && factor.fn_kind() == FnKind::Exp &&
        factor.args().size() == 1u) {
      if (parsed.has_exp) { parsed.refusal = LaplaceRefusal::OutOfTable; return parsed; }
      const LinearArg lin = parse_linear_arg(factor.args()[0], var);
      if (!lin.ok) { parsed.refusal = LaplaceRefusal::ExpArgumentNotLinear; return parsed; }
      const auto coeff_rat = lin.coeff.try_rational();
      if (coeff_rat && coeff_rat->is_zero()) {  // exp(constante): vira coeficiente
        parsed.coeff = parsed.coeff * factor; continue;
      }
      parsed.has_exp = true; parsed.exp_a = lin.coeff;
      if (!(lin.constant.try_rational() && lin.constant.try_rational()->is_zero()))
        parsed.exp_const_factor = exp(lin.constant);
      continue;
    }
    if (factor.type() == identity_of(FunctionalNodeType::Fn) &&
        (factor.fn_kind() == FnKind::Sin || factor.fn_kind() == FnKind::Cos) &&
        factor.args().size() == 1u) {
      if (parsed.has_trig) { parsed.refusal = LaplaceRefusal::OutOfTable; return parsed; }
      const LinearArg lin = parse_linear_arg(factor.args()[0], var);
      if (!lin.ok) { parsed.refusal = LaplaceRefusal::TrigArgumentNotLinear; return parsed; }
      if (!(lin.constant.try_rational() && lin.constant.try_rational()->is_zero())) {
        parsed.refusal = LaplaceRefusal::TrigPhaseUnsupported; return parsed;  // fase nao nula: sin(b*t+c) nao e sin(b*t)
      }
      const auto coeff_rat = lin.coeff.try_rational();
      if (coeff_rat && coeff_rat->is_zero()) {  // sin(0)=0 / cos(0)=1
        if (factor.fn_kind() == FnKind::Sin) parsed.zero_term = true;
        continue;
      }
      parsed.has_trig = true; parsed.trig_kind = factor.fn_kind(); parsed.trig_b = lin.coeff;
      continue;
    }
    parsed.refusal = LaplaceRefusal::OutOfTable; return parsed;
  }
  return parsed;
}

/// Produto de fatores omitindo fatores 1 (Mul(1, …) não dobra no simplify).
Expression laplace_mul_nonunit(std::vector<Expression> factors) {
  std::vector<Expression> kept;
  for (const Expression& f : factors) {
    const auto r = f.try_rational();
    if (r && r->is_one()) continue;  // fator 1 nao entra no Mul (simplify nao dobrava Mul(1, ...))
    kept.push_back(f);
  }
  if (kept.empty()) return number(1);
  if (kept.size() == 1u) return kept.front();
  return make_mul(kept);
}
/// True quando e é o racional 1.
bool laplace_is_unit(const Expression& e) {
  const auto r = e.try_rational();
  return r && r->is_one();
}

/// Candidato da tabela de Laplace para o termo decomposto (trig via derivação em s, exp via shift).
struct LaplaceTermCandidate {
  std::optional<Expression> value;
  LaplaceRefusal refusal = LaplaceRefusal::None;
  bool ok() const { return value.has_value(); }
};
LaplaceTermCandidate laplace_term_candidate(const LaplaceTerm& parsed, const Expression& s) {
  if (parsed.zero_term) return LaplaceTermCandidate{number(0)};
  const Expression u = parsed.has_exp ? (s - parsed.exp_a) : s;
  if (parsed.has_trig) {
    const Expression denom_inv = make_pow(make_add({pow(u, 2), pow(parsed.trig_b, 2)}), number(-1));
    const Expression base = laplace_is_unit(parsed.trig_kind == FnKind::Sin ? parsed.trig_b : u)
        ? denom_inv
        : make_mul({parsed.trig_kind == FnKind::Sin ? parsed.trig_b : u, denom_inv});
    if (parsed.power == 0) {
      const Expression numerator = laplace_mul_nonunit({parsed.coeff, parsed.exp_const_factor});
      return LaplaceTermCandidate{laplace_is_unit(numerator) ? base : make_mul({numerator, base})};
    }
    const auto deriv = differentiate(base, s, parsed.power);
    if (!ok(deriv)) return LaplaceTermCandidate{std::nullopt, LaplaceRefusal::DifferentiateFailed};
    // L{t^n g} = (-1)^n G^(n)(s): o -1 entra na MESMA lista de make_mul, que achata e dobra -1*-1.
    std::vector<Expression> scaled_factors{parsed.coeff, parsed.exp_const_factor};
    if (parsed.power % 2 != 0) scaled_factors.push_back(number(-1));
    scaled_factors.push_back(value_of(deriv));
    return LaplaceTermCandidate{laplace_mul_nonunit(scaled_factors)};
  }
  const Expression numerator = laplace_mul_nonunit(
      {parsed.coeff, parsed.exp_const_factor, laplace_factorial(parsed.power)});
  const Expression inv = make_pow(u, number(-(parsed.power + 1)));
  return LaplaceTermCandidate{laplace_is_unit(numerator) ? inv : make_mul({numerator, inv})};
}

/// Compara integral e candidato por simplify/full_simplify/expand (exatamente, sem tolerância).
bool laplace_matches_integral(const Expression& from_integral, const Expression& candidate) {
  if (equivalent(simplify(from_integral), simplify(candidate))) return true;
  if (equivalent(full_simplify(from_integral), full_simplify(candidate))) return true;
  if (equivalent(expand(from_integral), expand(candidate))) return true;
  const auto diff = simplify(expand(from_integral - candidate)).try_rational();
  return diff.has_value() && diff->is_zero();
}

// Dobra os coeficientes racionais de uma arvore Mul (aninhada) num unico Rational:
// make_mul/simplify nao dobram Mul(-1, Mul(-1, ...)) vindo de differentiate().
Expression laplace_fold_rational_mul(const Expression& e) {
  if (e.type() != identity_of(AlgebraicNodeType::Mul)) return e;
  std::vector<Expression> non_rational;
  Rational coeff(1);
  const auto collect = [&](const Expression& node, auto&& self) -> void {
    if (node.type() == identity_of(AlgebraicNodeType::Mul)) {
      for (const Expression& child : node.args()) self(child, self);
    } else if (const auto r = node.try_rational()) {
      coeff = canon_rat_mul(coeff, *r);
    } else {
      non_rational.push_back(node);
    }
  };
  collect(e, collect);
  if (coeff.is_zero()) return number(0);
  if (non_rational.empty()) return canon_rat_expr(coeff);
  if (coeff.is_one()) {
    if (non_rational.size() == 1u) return non_rational.front();
    return make_mul(non_rational);
  }
  std::vector<Expression> factors{canon_rat_expr(coeff)};
  factors.insert(factors.end(), non_rational.begin(), non_rational.end());
  return make_mul(factors);
}

/// Confere o candidato por integral: primitiva de e^(-s·var)·f(var) em 0, com fallback por especialização racional.
bool laplace_verified_by_integral(const Expression& f, const Expression& var,
                                  const Expression& s, const Expression& candidate,
                                  const Assumptions& assumptions) {
  IntegrateOptions opts;
  opts.constants = ConstantPolicy::None;
  // (1) Integral direta: primitiva de exp(-s*t)*f(t) de integrate(), avaliada em 0.
  //     Fecha p/ constantes e exp puro; kernel*trig/polinomio com s simbolico nao fecha
  //     no motor (declive simbolico), por isso o passo (2) abaixo.
  const Expression kernel = exp(make_mul({number(-1), s, var}));
  const IntegrationResult prim = integrate(make_mul({kernel, f}), var, assumptions, opts);
  if (prim.resolved() && !prim.value.is_null()) {
    const Expression at_zero = substitute(prim.value, var, number(0));
    if (!at_zero.is_null() && laplace_matches_integral(-at_zero, candidate)) return true;
  }
  // (2) Verificacao por especializacao racional: s -> s0 inteiro e cada simbolo livre
  //     de f -> 1 (instancia concreta na meia-plano de convergencia). Se a integral
  //     definida/indefinida da instancia bate com o candidato especializado, a tabela
  //     e conferida por integral num ponto; flag so registra que a conferencia ocorreu.
  std::vector<Expression> free_symbols;
  const auto collect = [&](const Expression& e, auto&& self) -> void {
    if (e.is_null()) return;
    if (e.type() == identity_of(AtomicNodeType::Symbol) && !expr_equal(e, var) &&
        !expr_equal(e, s) &&
        std::find(free_symbols.begin(), free_symbols.end(), e) == free_symbols.end())
      free_symbols.push_back(e);
    for (const Expression& child : e.args()) self(child, self);
  };
  collect(f, collect);
  for (const long long s0 : {2LL, 3LL, 4LL, 5LL, 6LL}) {
    std::vector<Replacement> reps;
    reps.push_back(Replacement{s, number(s0)});
    for (const Expression& sym : free_symbols) reps.push_back(Replacement{sym, number(1)});
    const Expression f_spec = substitute(f, reps);
    const Expression cand_spec = substitute(candidate, reps);
    const Expression kernel_spec = exp(make_mul({number(-1), number(s0), var}));
    const Expression integrand_spec = make_mul({kernel_spec, f_spec});
    // Integral definida primeiro (cauda provada pelo motor para declive racional).
    const IntegrationResult def = integrate_definite(
        integrand_spec, IteratedRange{var, number(0), positive_infinity()}, assumptions, opts);
    if (def.resolved() && !def.value.is_null() && laplace_matches_integral(def.value, cand_spec))
      return true;
    const IntegrationResult prim_spec = integrate(integrand_spec, var, assumptions, opts);
    if (prim_spec.resolved() && !prim_spec.value.is_null()) {
      const Expression at_zero = substitute(prim_spec.value, var, number(0));
      if (!at_zero.is_null() && laplace_matches_integral(-at_zero, cand_spec)) return true;
    }
  }
  return false;
}

}  // namespace

LaplaceResult laplace_transform(const Expression& expression, const Expression& variable,
                                const Expression& transform_variable,
                                const Assumptions& assumptions) {
  LaplaceResult result;
  if (expression.is_null() || variable.is_null() || transform_variable.is_null()) {
    result.failure = FailureKind::InvalidArgument;
    result.refusal = LaplaceRefusal::InvalidInput;
    return result;
  }
  if (expr_equal(variable, transform_variable)) {
    result.failure = FailureKind::InvalidArgument;
    result.refusal = LaplaceRefusal::InvalidInput;
    return result;
  }
  std::vector<Expression> candidates;
  Assumptions conditions;
  for (const Expression& term : laplace_flatten(expression, identity_of(AlgebraicNodeType::Add))) {
    const LaplaceTerm parsed = parse_laplace_term(term, variable);
    if (parsed.refusal != LaplaceRefusal::None) {
      result.failure = FailureKind::NotSupported;
      result.refusal = parsed.refusal;
      return result;
    }
    const LaplaceTermCandidate candidate = laplace_term_candidate(parsed, transform_variable);
    if (!candidate.ok()) {
      result.failure = FailureKind::NotSupported;
      result.refusal = candidate.refusal;
      return result;
    }
    candidates.push_back(*candidate.value);
    const Assumption bound = greater(transform_variable,
                                     parsed.has_exp ? parsed.exp_a : number(0));
    bool seen = false;
    for (const Assumption& existing : conditions.items())
      if (existing.kind == bound.kind && expr_equal(existing.lhs, bound.lhs) &&
          expr_equal(existing.rhs, bound.rhs)) seen = true;
    if (!seen) conditions = conditions.with(bound);
  }
  Expression total = candidates.empty() ? number(0)
                     : (candidates.size() == 1u ? candidates.front() : make_add(candidates));
  const Expression simplified = simplify(total);
  result.value = simplified.is_null() ? laplace_fold_rational_mul(total)
                                      : laplace_fold_rational_mul(simplified);
  result.failure = FailureKind::None;
  result.refusal = LaplaceRefusal::None;
  result.conditions = conditions;
  // [PRED-SIMPL] Publicação simplificada (greater(s, deslocamento) intacta:
  // nenhum item da tabela reescreve Greater; unsatisfiable preserva o original).
  const SimplifiedConditions simplified_conditions = simplify_conditions(result.conditions);
  if (!simplified_conditions.unsatisfiable) result.conditions = simplified_conditions.conditions;
  result.verified_by_integral = laplace_verified_by_integral(expression, variable, transform_variable,
                                                             result.value, assumptions);
  return result;
}



}  // namespace symmath

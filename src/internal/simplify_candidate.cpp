// simplify_candidate.cpp — ver simplify_candidate.hpp.
#include "internal/simplify_candidate.hpp"

#include "internal/ast_args.hpp"
#include "internal/complex_rules.hpp"
#include "internal/fn_catalog.hpp"
#include "internal/special_values.hpp"
#include "internal/conditional_rules.hpp"
#include "internal/exp_rules.hpp"
#include "internal/node_build.hpp"
#include "internal/power_rules.hpp"
#include "internal/square_collapse.hpp"

#include "symmath/algebra/expand.hpp"
#include "symmath/core/constants.hpp"
#include "symmath/core/equivalence.hpp"

namespace symmath {
namespace {

bool covered_kind(FnKind kind) {
  return internal::fn_in_family(kind, internal::kIdentitySurface);
}

// flatten_add: versão única em poly_canon.hpp (via exp_rules.hpp).

std::optional<Expression> candidate_impl(const Expression& expr, CanonBudget& budget) {
  if (expr.is_null() || !canon_budget_spend(budget, 1)) return std::nullopt;
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    const Expression arg = ast_arg_at(expr, i);
    const auto next = candidate_impl(arg, budget);
    if (next && *next != arg) {
      changed = true;
      children.push_back(*next);
    } else {
      children.push_back(arg);
    }
  }
  Expression base = changed ? Expression(rebuild_node(expr, children, "candidate_impl")) : expr;
  // Fold de argumento CONSTANTE canônico: -0*x, 2-2, sin(0)*x... dobram para um Rational
  // via a camada canônica única (Fn viram átomos; polinômio vazio = zero). Sem isso,
  // expand() não desce em Fn e log(-sin(0)*x) ficava log(-0 * x) em vez de log(0).
  if (base.type() == NodeType::Fn && covered_kind(base.fn_kind()) && ast_arg_count(base) == 1) {
    CanonBudget fold_budget{256};
    const auto arg_poly = canon_polynomial(ast_arg_at(base, 0), Assumptions{}, fold_budget);
    if (arg_poly) {
      std::optional<Rational> constant;
      if (arg_poly->empty())
        constant = Rational{0};
      else if (arg_poly->size() == 1 && arg_poly->begin()->first.empty())
        constant = arg_poly->begin()->second;
      if (constant && !expr_equal(ast_arg_at(base, 0), canon_rat_expr(*constant))) {
        base = Expression(rebuild_node(base, {canon_rat_expr(*constant)}, "candidate_impl"));
        changed = true;
      }
    }
  }
  // c · (±∞)^k com c finito real não-nulo e SEM outros fatores: canoniciza para o literal
  // ±∞ (mesma disciplina de calc_detail::fold_product). Sem isto, Mul(-1, +∞) ficava assim
  // e eval(exp(-x)) com x=inf devolvia exp(mul(-1,+infinity)) em vez de 0.
  if (base.type() == NodeType::Mul) {
    int infinite_count = 0;
    int negative_count = 0;
    int finite_sign = 1;
    bool all_finite_or_infinity = true;
    for (std::size_t i = 0; i < ast_arg_count(base); ++i) {
      const Expression f = ast_arg_at(base, i);
      if (is_extended(f)) {
        ++infinite_count;
        if (extended_kind_of(f) == ExtendedKind::NegInfinity) ++negative_count;
        continue;
      }
      const auto s = is_finite_real_term(f) ? finite_real_sign(f) : std::nullopt;
      if (!s || *s == 0) { all_finite_or_infinity = false; break; }   // 0·∞ indeterminado
      finite_sign *= *s;
    }
    if (infinite_count >= 1 && all_finite_or_infinity)
      return std::optional<Expression>(finite_sign < 0 != (negative_count % 2 == 1)
                                           ? negative_infinity()
                                           : positive_infinity());
  }
  // ±∞ + termo finito real = ±∞ (reais estendidos); ±∞ + (∓∞) fica intacto (indeterminado,
  // ∞ − ∞). Sem isto, z = inf + 1 ficava add(+infinity,1) e eval(erf(exp(-z/2))) não dobrava.
  if (base.type() == NodeType::Add) {
    int infinite_count = 0;
    int negative_count = 0;
    bool all_finite_or_infinity = true;
    for (std::size_t i = 0; i < ast_arg_count(base); ++i) {
      const Expression f = ast_arg_at(base, i);
      if (is_extended(f)) {
        ++infinite_count;
        if (extended_kind_of(f) == ExtendedKind::NegInfinity) ++negative_count;
        continue;
      }
      if (is_finite_real_term(f)) continue;
      all_finite_or_infinity = false;
      break;
    }
    if (all_finite_or_infinity && infinite_count >= 1) {
      if (negative_count == 0) return std::optional<Expression>(positive_infinity());
      if (negative_count == infinite_count) return std::optional<Expression>(negative_infinity());
    }
  }
  // Regras de Complex (escalar×Complex, Add com Complex): módulo próprio
  // (complex_rules.cpp) — não são trigonométricas.
  if (auto hit = complex_candidate(base)) return hit;
  // Regras de produto/potência de exp (também em trig_id_node_rule): antes só viviam
  // no caminho de equivalência — simplify(exp(x)*exp(-x)) ficava intacto (medido).
  if (auto hit = exp_product_rule(base, budget)) return hit;
  if (auto hit = exp_power_rule(base, Assumptions{}, budget)) return hit;
  // Regras de potência/i (1^r, i^n cíclico): módulo próprio (power_rules.cpp).
  if (auto hit = power_candidate(base)) return hit;
  // Só regras REDUTORAS aqui: a piragórica/tan-expansivo CRESCEMos o nó e são domínio da
  // prova de equivalência, não da candidata-menor (o colapso abaixo trata os quadrados).
  if (base.type() == NodeType::Fn) {
    if (auto hit = special_value_rule(base)) return hit;
    if (auto hit = pi_special_value_rule(base)) return hit;   // TRG-03: caminho do simplify
    if (auto hit = extended_value_rule(base)) return hit;     // exp/log(±infinito)
    if (auto hit = inverse_value_rule(base)) return hit;      // inversas trigonométricas notáveis
    if (auto hit = inverse_rule(base)) return hit;
    // Composição log(exp u)=u / exp(log u)=u sob Assumptions{}: dispara só para u literal
    // racional (has_real/has_positive literais em core/assumptions.cpp); u simbólico exige
    // declaração e fica com o caminho refine. Antes só trig_id_node_rule chamava isto.
    if (auto hit = conditional_rule(base, Assumptions{})) return hit;
    // abs de literal racional: |r| por aritmética (abs(3)->3, abs(-1)->1). absolute_rule
    // só roda sob refine; ±∞ já cai em extended_value_rule.
    if (base.fn_kind() == FnKind::Abs && ast_arg_count(base) == 1) {
      if (const auto lit = ast_arg_at(base, 0).try_rational())
        return lit->sign() < 0 ? make_mul({number(-1), ast_arg_at(base, 0)})
                                : ast_arg_at(base, 0);
    }
  }
  if (base.type() != NodeType::Add) {
    /* Propaga a reconstrucao quando um filho foi reduzido: medido — descartava-se a forma
     * reconstruida de Mul/Pow, logo simplify(exp(-sin(0)*x)) nunca via o fold aninhado
     * (special_value_rule so chegava ao topo se o topo fosse Fn/Add). Re-expande a forma
     * reconstruida para compor folds (1^(-1)*cos(pi) -> 1^(-1)*(-1) -> -1): simplify e
     * single-pass, sem segunda passada o fold do filho nunca encontra o fold aritmetico. */
    if (!changed) return std::nullopt;
    const Expression reexpanded = expand(base);
    return std::optional<Expression>(reexpanded != base ? reexpanded : base);
  }
  const auto collapsed = collapse_terms(flatten_add(base), budget);
  if (!collapsed || collapsed->size() == ast_arg_count(base))
    return changed ? std::optional<Expression>(base) : std::nullopt;
  if (collapsed->size() == 1) return (*collapsed)[0];
  return make_add(*collapsed);
}

}  // namespace

std::optional<Expression> trig_id_candidate(const Expression& expression, CanonBudget& budget) {
  return candidate_impl(expression, budget);
}

}  // namespace symmath

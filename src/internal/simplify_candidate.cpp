// simplify_candidate.cpp — ver simplify_candidate.hpp.
#include "internal/simplify_candidate.hpp"

#include "internal/ast_args.hpp"
#include "internal/complex_rules.hpp"
#include "internal/hold_scope.hpp"
#include "internal/fn_catalog.hpp"
#include "internal/special_values.hpp"
#include "internal/conditional_rules.hpp"
#include "internal/exp_rules.hpp"
#include "internal/node_build.hpp"
#include "internal/power_rules.hpp"
#include "internal/square_collapse.hpp"

#include "symmath/algebra/complex.hpp"  // complex_abs: |re+im·I| = sqrt(re²+im²) em Q(i)
#include "symmath/algebra/expand.hpp"
#include "symmath/core/constants.hpp"
#include "symmath/core/equivalence.hpp"

namespace symmath {
namespace {


// flatten_add: versão única em poly_canon.hpp (via exp_rules.hpp).

/**
 * @details Produz a candidata menor para simplificação por recursão bottom-up e despacho ordenado por família de regra.
 * @param expr Expressão a avaliar.
 * @param budget Orçamento consumido pela recursão e pelas regras.
 * @return Candidata reescrita, ou std::nullopt quando nenhuma regra se aplica.
 */
std::optional<Expression> candidate_impl(const Expression& expr, CanonBudget& budget) {
  if (expr.is_null() || !canon_budget_spend(budget, 1)) return std::nullopt;
  if (is_kind(expr.type(), EvaluationNodeType::Inactive)) return std::nullopt;
  // Hold: desce só nas posições avaliadas (First/Rest); All/None ficam intactos
  // (rebuilt abaixo é no-op quando nada muda; as regras de topo não casam Hold).
  const bool is_hold = is_kind(expr.type(), EvaluationNodeType::Hold);
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    const Expression arg = ast_arg_at(expr, i);
    const auto next = (!is_hold || hold_child_evaluated(expr, i)) ? candidate_impl(arg, budget)
                                                                    : std::nullopt;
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
  if (base.type() == identity_of(FunctionalNodeType::Fn) && internal::covered_kind(base.fn_kind()) && ast_arg_count(base) == 1) {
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
  // Decisões de infinito delegadas aos blocos ÚNICOS extended_product_value /
  // extended_sum_value (mesmos de fold_product/fold_sum): c · (±∞)^k e ±∞ + finito real
  // canonicizam para o literal; 0·∞ e ∞ − ∞ ficam intactos (indeterminado).
  if (base.type() == identity_of(AlgebraicNodeType::Mul) || base.type() == identity_of(AlgebraicNodeType::Add)) {
    std::vector<Expression> children;
    for (std::size_t i = 0; i < ast_arg_count(base); ++i) children.push_back(ast_arg_at(base, i));
    if (const auto infinity = base.type() == identity_of(AlgebraicNodeType::Mul) ? extended_product_value(children)
                                                           : extended_sum_value(children))
      return std::optional<Expression>(*infinity);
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
  if (base.type() == identity_of(FunctionalNodeType::Fn)) {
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
    // só roda sob refine; ±∞ já cai em extended_value_rule. Argumento gaussiano
    // exato (Complex de partes racionais ou Add/Mul de literais em Q(i), ex.
    // 3+4*I) usa o módulo canônico complex_abs: sqrt(re²+im²) com raiz exata
    // quando é quadrado perfeito (3+4I -> 5); fora de Q(i) fica intacto.
    if (base.fn_kind() == FnKind::Abs && ast_arg_count(base) == 1) {
      if (const auto lit = ast_arg_at(base, 0).try_rational())
        return lit->sign() < 0 ? make_mul({number(-1), ast_arg_at(base, 0)})
                                : ast_arg_at(base, 0);
      if (const auto magnitude = complex_abs(ast_arg_at(base, 0))) return *magnitude;
    }
    // floor/sign de literal racional: mesma disciplina (só literal; domínio estendido
    // já cai em extended_value_rule). floor truncando: ajuste -1 só p/ negativos.
    if (ast_arg_count(base) == 1) {
      if (const auto lit = ast_arg_at(base, 0).try_rational()) {
        if (base.fn_kind() == FnKind::Sign) return number(lit->sign());
        if (base.fn_kind() == FnKind::Floor) {
          const Integer quotient = lit->numerator() / lit->denominator();  // truncado
          Rational floored{quotient};
          if (floored > *lit) floored = canon_rat_add(floored, Rational{Integer{-1}});
          return canon_rat_expr(floored);
        }
        if (base.fn_kind() == FnKind::Ceiling) {
          // [C-F14] Teto: truncação em direção a 0, +1 quando há fração (lit > trunc).
          const Integer quotient = lit->numerator() / lit->denominator();  // truncado
          Rational ceiled{quotient};
          if (*lit > ceiled) ceiled = canon_rat_add(ceiled, Rational{Integer{1}});
          return canon_rat_expr(ceiled);
        }
      }
    }
  }
  if (base.type() != identity_of(AlgebraicNodeType::Add)) {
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

/**
 * @details Devolve a candidata menor para simplificação de uma expressão, ou std::nullopt quando nenhuma regra redutora se aplica.
 * @param expression Expressão a avaliar.
 * @param budget Orçamento consumido pela recursão e pelas regras.
 */
std::optional<Expression> trig_id_candidate(const Expression& expression, CanonBudget& budget) {
  return candidate_impl(expression, budget);
}

}  // namespace symmath

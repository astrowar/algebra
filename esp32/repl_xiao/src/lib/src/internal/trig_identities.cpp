// trig_identities.cpp — implementação do motor de identidades (ver .hpp para o contrato).
// Estrutura: (1) regras por nó; (2) driver bottom-up; (3) normalização racional exata;
// (4) candidata menor para simplify. Toda aritmética usa Rational exato via poly_canon.
#include "internal/ast_args.hpp"
#include "internal/complex_rules.hpp"
#include "internal/node_build.hpp"
#include "internal/trig_identities.hpp"
#include "internal/fn_catalog.hpp"
#include "internal/exp_rules.hpp"
#include "internal/power_rules.hpp"
#include "internal/conditional_rules.hpp"
#include "internal/notable_angles.hpp"
#include "internal/rat_z.hpp"
#include "internal/special_values.hpp"

#include "symmath/core/constants.hpp"
#include "symmath/core/equivalence.hpp"
#include "symmath/algebra/expand.hpp"   /* re-expansao da forma reconstruida em candidate_impl */

#include <algorithm>
#include <climits>
#include <string>
#include <utility>
#include <vector>
#include "internal/small_sort.hpp"

namespace symmath {

namespace {

// is_number: versão única em ast_args.hpp.



// flatten_add/flatten_mul: versões únicas em poly_canon.hpp.

// --- regras incondicionais -----------------------------------------------------

/**
 * @details Reescreve sinh, cosh e tanh por suas definições exponenciais (e^t ± e^−t)/2.
 * @return Forma exponencial equivalente, ou std::nullopt fora de Sinh/Cosh/Tanh de um argumento.
 */
std::optional<Expression> hyperbolic_exp_rule(const Expression& node) {
  const FnKind kind = node.fn_kind();
  if (ast_arg_count(node) != 1) return std::nullopt;
  if (kind != FnKind::Sinh && kind != FnKind::Cosh && kind != FnKind::Tanh) return std::nullopt;
  const Expression pos = make_fn(FnKind::Exp, {ast_arg_at(node, 0)});
  const Expression back = make_fn(FnKind::Exp, {negated(ast_arg_at(node, 0))});
  const Expression difference = add({pos, negated(back)});   // e^t − e^(−t)
  const Expression sum = add({pos, back});                   // e^t + e^(−t)
  if (kind == FnKind::Sinh) return mul({rational(1, 2), difference});
  if (kind == FnKind::Cosh) return mul({rational(1, 2), sum});
  return mul({difference, pow(sum, number(-1))});
}

// Piragórica: cos²t → 1 − sin²t ; cosh²t → 1 + sinh²t (ambas valem para TODO argumento t;
// direção determinística consistente nos dois lados de qualquer comparação; só expoente
// LITERAL 2 sobre base Fn simples — sem isso a ausência é honesta).
// [DEC-06=B] Extensão a formas COM RECÍPROCO (açúcar estrutural, sem enum novo):
//   tanh²t = sinh²t/cosh²t = (cosh²t − 1)/cosh²t = 1 − cosh(t)^{−2}
// derivada da identidade hiperbólica já presente (cosh²−sinh²=1) dividida por cosh²; vale em
// todo R (cosh nunca anula). O recíproco vive como Pow — matching por kind NÃO distingue
// sec/csc/sech/csch (gap aceito por decisão do usuário; ver core/expression.hpp).
// [R2-TRG-1] Single parameterized core: the three rules differ only in (source kind, partner
// kind, exponent, sign of the partner term). A coefficient/sign table replaces the three
// near-identical blocks without changing any constructed node: exponent −2 keeps the explicit
// multiplication by −1 through negated(), and Cosh keeps add() without a +1 factor —
// byte-identical output shapes (pins unchanged).
namespace {
struct PythagoreanRow {
  FnKind source;
  FnKind partner;
  long long exponent;
  int sign;   // <0: partner term enters negated; >0: enters directly
};
constexpr PythagoreanRow k_pythagorean_table[] = {
    {FnKind::Cos, FnKind::Sin, 2, -1},     // cos^2 t -> 1 - sin^2 t
    {FnKind::Cosh, FnKind::Sinh, 2, +1},   // cosh^2 t -> 1 + sinh^2 t
    {FnKind::Tanh, FnKind::Cosh, -2, -1},  // tanh^2 t -> 1 - cosh(t)^(-2)
};
}  // namespace

/**
 * @details Reescreve cos²t → 1 − sin²t, cosh²t → 1 + sinh²t e tanh²t → 1 − cosh^{−2}t.
 * @return Forma piragráfica equivalente, ou std::nullopt fora dessas potências de expoente 2.
 */
std::optional<Expression> pythagorean_rule(const Expression& node) {
  if (node.type() != identity_of(AlgebraicNodeType::Pow)) return std::nullopt;
  if (ast_arg_count(node) != 2 || ast_arg_at(node, 0).type() != identity_of(FunctionalNodeType::Fn) ||
      ast_arg_count(ast_arg_at(node, 0)) != 1)
    return std::nullopt;
  if (!is_number(ast_arg_at(node, 1), 2)) return std::nullopt;
  const Expression angle = ast_arg_at(ast_arg_at(node, 0), 0);
  const auto kind = ast_arg_at(node, 0).fn_kind();
  for (const PythagoreanRow& row : k_pythagorean_table) {
    if (row.source != kind) continue;
    const Expression partner = pow(make_fn(row.partner, {angle}), number(row.exponent));
    return add({number(1), row.sign < 0 ? negated(partner) : partner});
  }
  return std::nullopt;
}

/**
 * @details Reescreve tan(x) como sin(x)/cos(x).
 * @return Quociente sin/cos, ou std::nullopt quando o nó não é tan de um argumento.
 */
std::optional<Expression> tangent_quotient_rule(const Expression& node) {
  if (node.fn_kind() != FnKind::Tan || ast_arg_count(node) != 1) return std::nullopt;
  const Expression angle = ast_arg_at(node, 0);
  return mul({make_fn(FnKind::Sin, {angle}),
              pow(make_fn(FnKind::Cos, {angle}), number(-1))});
}

}  // namespace

/**
 * @details Testa se alguma folha da expressão é uma função transcendental coberta pelo motor de identidades.
 * @return Verdadeiro quando há um nó Fn de uma família coberta, em qualquer profundidade.
 */
bool has_identity_surface(const Expression& expression) {
  if (expression.is_null()) return false;
  if (expression.type() == identity_of(FunctionalNodeType::Fn) && internal::covered_kind(expression.fn_kind())) return true;
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
    if (has_identity_surface(ast_arg_at(expression, i))) return true;
  return false;
}

/**
 * @details Aplica a tabela de identidades a um único nó, sem recursão nos filhos.
 * @param assumptions Hipóteses sob as quais as regras condicionais disparam.
 * @param budget Orçamento consumido pela aplicação.
 * @return Candidata reescrita, ou std::nullopt quando nenhuma regra se aplica ao nó.
 */
std::optional<Expression> trig_id_node_rule(const Expression& node, const Assumptions& assumptions,
                                            CanonBudget& budget) {
  if (node.is_null() || !canon_budget_spend(budget, 2)) return std::nullopt;
  if (auto hit = pythagorean_rule(node)) return hit;   // casa em nós Pow
  if (auto hit = exp_power_rule(node, assumptions, budget)) return hit;
  if (auto hit = exp_product_rule(node, budget)) return hit;   // casa em nós Mul
  if (node.type() != identity_of(FunctionalNodeType::Fn)) return std::nullopt;
  /* ζ/ζ′/Γ/β/ψ/H não têm família (kFamilyNone), mas têm regra própria em
   * special_value_rule (Bernoulli/fatorial/digamma): consultar ANTES do gate. */
  if (node.fn_kind() == FnKind::Zeta || node.fn_kind() == FnKind::ZetaDeriv ||
      node.fn_kind() == FnKind::Gamma || node.fn_kind() == FnKind::Beta ||
      node.fn_kind() == FnKind::PolyGamma || node.fn_kind() == FnKind::HarmonicNumber) {
    if (auto hit = special_value_rule(node)) return hit;
    return std::nullopt;
  }
  if (!internal::covered_kind(node.fn_kind())) return std::nullopt;
  if (auto hit = special_value_rule(node)) return hit;
  if (auto hit = pi_special_value_rule(node)) return hit;   // TRG-03: antes da Quociente de tan
  if (auto hit = extended_value_rule(node)) return hit;     // exp/log(±infinito)
  if (auto hit = inverse_value_rule(node)) return hit;      // inversas trigonométricas notáveis
  if (auto hit = inverse_rule(node)) return hit;
  if (node.fn_kind() == FnKind::Log && ast_arg_count(node) == 1 &&
      (ast_arg_at(node, 0).type() == identity_of(AlgebraicNodeType::Mul) || ast_arg_at(node, 0).type() == identity_of(AlgebraicNodeType::Pow)))
    return log_decomposition(ast_arg_at(node, 0), assumptions, budget);
  if (auto hit = tangent_quotient_rule(node)) return hit;
  if (auto hit = hyperbolic_exp_rule(node)) return hit;
  return conditional_rule(node, assumptions);
}

/**
 * @details Reescreve um nó e seus descendentes pelas identidades incondicionais e, sob hipóteses, pelas condicionais.
 * @param assumptions Hipóteses sob as quais as regras condicionais disparam.
 * @param budget Orçamento consumido por visita; esgotado devolve a entrada intacta.
 * @return Expressão reescrita.
 */
Expression trig_id_rewrite(const Expression& expression, const Assumptions& assumptions,
                           CanonBudget& budget) {
  if (expression.is_null() || !canon_budget_spend(budget, 1)) return expression;
  // A piragórica PRECISA ver a forma nua Pow(Cos|Cosh t, 2): a descida dos filhos primeiro
  // desdobraria sinh/cosh pelas definições exponenciais (hyperbolic_exp_rule) e destruíria o
  // padrão. O resultado é renormalizado pela própria recursão; termina porque as bases
  // parceiras (sin/sinh) não carregam regra quadrática nesta tabela.
  if (auto hit = pythagorean_rule(expression))
    return trig_id_rewrite(*hit, assumptions, budget);
  // [DEC-04=B] Composições função∘inversa precisam ver a forma NUA: descer nos filhos
  // primeiro desdobraria tan(x) em sin/cos (tangent_quotient_rule) e destruiria o padrão
  // arcTan∘tan — mesma racionalidade do pre-check piragráfico acima.
  if (!expression.is_null() && expression.type() == identity_of(FunctionalNodeType::Fn))
    if (const auto hit = inverse_composition_rule(expression, assumptions))
      return trig_id_rewrite(*hit, assumptions, budget);
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
    const Expression arg = ast_arg_at(expression, i);
    const auto next = trig_id_rewrite(arg, assumptions, budget);
    changed = changed || next != arg;
    children.push_back(next);
  }
  const Expression rebuilt = changed ? Expression(rebuild_node(expression, children, "trig_id")) : expression;
  if (auto hit = trig_id_node_rule(rebuilt, assumptions, budget)) return *hit;
  return rebuilt;
}

/**
 * @details Prova a equivalência de duas expressões por normalização racional exata sobre átomos reescritos.
 * @param assumptions Hipóteses sob as quais as regras condicionais disparam.
 * @param budget Orçamento consumido pela prova.
 * @return Verdadeiro quando a diferença normalizada é identicamente nula; falso quando não provado (nunca um palpite).
 */
bool trig_id_equal(const Expression& left, const Expression& right, const Assumptions& assumptions,
                   CanonBudget& budget) {
  const auto lhs = rat_of(trig_id_rewrite(left, assumptions, budget), budget);
  const auto rhs = rat_of(trig_id_rewrite(right, assumptions, budget), budget);
  if (!lhs && !rhs) return false;
  if (lhs && rhs && rational_difference_zero(*lhs, *rhs, budget)) return true;
  // Segunda tentativa: colapso estrutural piragráfico nos dois lados (cosh²−sinh²=1 exige a
  // relação hiperbólica como IDENTIDADE de padrão — Álgebra de monômios não a derivaria).
  const auto collapsed_left = trig_id_candidate(left, budget);
  const auto collapsed_right = trig_id_candidate(right, budget);
  const Expression& left_form = collapsed_left ? *collapsed_left : left;
  const Expression& right_form = collapsed_right ? *collapsed_right : right;
  return expr_equal(left_form, right_form);
}

// =====================================================================
}  // namespace symmath

// conditional_rules.cpp — ver conditional_rules.hpp.
#include "internal/conditional_rules.hpp"

#include "internal/ast_args.hpp"
#include "internal/fn_catalog.hpp"
#include "internal/notable_angles.hpp"
#include "internal/poly_canon.hpp"

#include "symmath/core/constants.hpp"

namespace symmath {

bool is_number(const Expression& expr, long long value) {
  return expr_equal(expr, number(value));
}

Expression negated(const Expression& expr) { return mul({number(-1), expr}); }

// --- regras sob hypotheses ------------------------------------------------------

// −1 < x < 1 declarado via Greater/Less explícitos (não há desigualdade não-estrita na API;
// o subintervalo aberto é sound; endpoints ficam como gap documentado).
bool bounded_by(const Expression& x, const Expression& lo, const Expression& hi,
                const Assumptions& assumptions) {
  bool lower = false;
  bool upper = false;
  for (const Assumption& item : assumptions.items()) {
    if (item.kind == PredicateKind::Greater && expr_equal(item.lhs, x) &&
        expr_equal(item.rhs, lo)) lower = true;
    if (item.kind == PredicateKind::Less && expr_equal(item.lhs, x) &&
        expr_equal(item.rhs, hi)) upper = true;
  }
  return lower && upper;
}

bool bound_between(const Expression& x, const Assumptions& assumptions) {
  return bounded_by(x, number(-1), number(1), assumptions);
}

// log(a^r) = r·log a exige positive(a); senão {multiplicador, base} ausente.
std::optional<std::pair<Rational, Expression>> log_factor(const Expression& factor,
                                                          const Assumptions& assumptions) {
  // Racional literal positivo é POSITIVO por aritmética exata — não exige hypothesis.
  if (const auto literal = factor.try_rational()) {
    if (literal->sign() > 0) return std::make_pair(Rational(1), factor);
    return std::nullopt;
  }
  if (factor.type() == NodeType::Pow) {
    if (ast_arg_count(factor) == 2 && ast_arg_at(factor, 1).try_rational() &&
        assumptions.has_positive(ast_arg_at(factor, 0)))
      return std::make_pair(ast_arg_at(factor, 1).rational_value(), ast_arg_at(factor, 0));
    return std::nullopt;
  }
  if (!assumptions.has_positive(factor)) return std::nullopt;
  return std::make_pair(Rational(1), factor);
}

// log(a*b…) = Σ log(fator) (n-ário) e log(a^r) = r·log a: exige positive nas bases; um único
// fator sem domínio corta a decomposição inteira (ausência honesta, forma preservada).
std::optional<Expression> log_decomposition(const Expression& argument,
                                            const Assumptions& assumptions,
                                            CanonBudget& budget) {
  const bool power_argument = argument.type() == NodeType::Pow;   // log(a^r): caso unitário
  std::vector<Expression> factors;
  if (power_argument || argument.type() == NodeType::Mul) canon_flatten(argument, NodeType::Mul, factors);
  else factors.push_back(argument);
  std::vector<Expression> terms;
  for (const Expression& factor : factors) {
    if (!canon_budget_spend(budget, 1)) return std::nullopt;
    const auto part = log_factor(factor, assumptions);
    if (!part) return std::nullopt;
    const Expression term = make_fn(FnKind::Log, {part->second});
    terms.push_back(part->first.is_one() ? term : mul({canon_rat_expr(part->first), term}));
  }
  if (!power_argument && terms.size() < 2) return std::nullopt;   // nada a decompor
  return terms.size() == 1 ? terms[0] : make_add(terms);
}

// [DEC-04=B] Composições função∘inversa no RAMO PRINCIPAL: só provadas quando hypotheses
// Greater/Less delimitam o intervalo principal ABERTO (endpoints fora: arccos vale em [0,π],
// mas a API não tem desigualdade não-estrita — gap documentado). π entra como átomo opaco:
// matching estrutural contra os MESMES terminais canônicos que o usuário constrói com pi().
Expression pi_half() { return mul({rational(1, 2), pi()}); }

// [R2-TRG-2] Single parameterized core: the three inverse compositions differ only in the
// matching inner kind and in which open interval delimits the principal branch. The table
// replaces the three near-identical switch arms; matching order and bounds are unchanged.
namespace {
struct InverseCompositionRow {
  FnKind outer;
  FnKind inner;
  bool half_pi_interval;   // true: (-pi/2, pi/2); false: (0, pi)
};
constexpr InverseCompositionRow k_inverse_composition_table[] = {
    {FnKind::ArcSin, FnKind::Sin, true},    // arcsin(sin x)=x under -pi/2<x<pi/2 (TRG-02)
    {FnKind::ArcCos, FnKind::Cos, false},   // arccos(cos x)=x under 0<x<pi [repin SHC-086/DEC-58]
    {FnKind::ArcTan, FnKind::Tan, true},    // arctan(tan x)=x under -pi/2<x<pi/2 (poles excluded)
};
}  // namespace

std::optional<Expression> inverse_composition_rule(const Expression& node,
                                                   const Assumptions& assumptions) {
  if (ast_arg_count(node) != 1 || ast_arg_at(node, 0).type() != NodeType::Fn ||
      ast_arg_count(ast_arg_at(node, 0)) != 1)
    return std::nullopt;
  const Expression inner_fn = ast_arg_at(node, 0);
  const Expression angle = ast_arg_at(inner_fn, 0);
  const Expression half_pi = pi_half();
  for (const InverseCompositionRow& row : k_inverse_composition_table) {
    if (row.outer != node.fn_kind()) continue;
    if (inner_fn.fn_kind() == row.inner &&
        bounded_by(angle, row.half_pi_interval ? negated(half_pi) : number(0),
                   row.half_pi_interval ? half_pi : pi(), assumptions))
      return angle;
    break;
  }
  return std::nullopt;
}

std::optional<Expression> conditional_rule(const Expression& node, const Assumptions& assumptions) {
  if (ast_arg_count(node) == 0) return std::nullopt;
  switch (node.fn_kind()) {
    case FnKind::Log:
      if (ast_arg_count(node) == 1 && ast_arg_at(node, 0).type() == NodeType::Fn &&
          ast_arg_at(node, 0).fn_kind() == FnKind::Exp &&
          ast_arg_count(ast_arg_at(node, 0)) == 1 &&
          assumptions.has_real(ast_arg_at(ast_arg_at(node, 0), 0)))
        return ast_arg_at(ast_arg_at(node, 0), 0);          // log(exp x) = x, x real
      return std::nullopt;
    case FnKind::Exp:
      if (ast_arg_count(node) == 1 && ast_arg_at(node, 0).type() == NodeType::Fn &&
          ast_arg_at(node, 0).fn_kind() == FnKind::Log &&
          ast_arg_count(ast_arg_at(node, 0)) == 1 &&
          assumptions.has_positive(ast_arg_at(ast_arg_at(node, 0), 0)))
        return ast_arg_at(ast_arg_at(node, 0), 0);          // exp(log x) = x, x > 0
      return std::nullopt;
    case FnKind::Sin:
    case FnKind::Cos: {
      // [R2-TRG-3] Merged duplicate arms: sin(arcsin x)=x and cos(arccos x)=x share the exact
      // same shape, differing only in the matched inverse kind; the bound predicate is identical.
      const FnKind inner = node.fn_kind() == FnKind::Sin ? FnKind::ArcSin : FnKind::ArcCos;
      if (ast_arg_count(node) == 1 && ast_arg_at(node, 0).fn_kind() == inner &&
          ast_arg_count(ast_arg_at(node, 0)) == 1 &&
          bound_between(ast_arg_at(ast_arg_at(node, 0), 0), assumptions))
        return ast_arg_at(ast_arg_at(node, 0), 0);
      return std::nullopt;
    }
    default:
      return inverse_composition_rule(node, assumptions);   // DEC-04=B: ramos principais
  }
}

// =====================================================================
// (3) Normalização racional exata: l ≡ r ⟺ num_l·den_r − num_r·den_l ≡ 0.
// Um MONÔMIO é vetor ordenado de pares (chave-átomo, expoente inteiro ≠ 0); expoentes
// negativos vivem só dentro da prova (multiplicação cruzada em Qátomos). Chaves são
// injetivas DENTRO desta unidade; Numeric/Extended/Lambda/... ficam fora do domínio.
// =====================================================================

}  // namespace symmath

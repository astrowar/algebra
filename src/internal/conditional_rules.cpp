// conditional_rules.cpp — ver conditional_rules.hpp.
#include "internal/conditional_rules.hpp"

#include "internal/ast_args.hpp"
#include "internal/fn_catalog.hpp"
#include "internal/notable_angles.hpp"
#include "internal/poly_canon.hpp"

#include "symmath/core/constants.hpp"

namespace symmath {

// is_number: versão única em ast_args.hpp.


// --- regras sob hypotheses ------------------------------------------------------

/**
 * @details Testa se hipóteses declaram uma variável estritamente entre dois limites.
 * @param x Variável delimitada.
 * @param lo Limite inferior estrito.
 * @param hi Limite superior estrito.
 * @return Verdadeiro quando há hipóteses Greater(x, lo) e Less(x, hi).
 */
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

/**
 * @details Testa se hipóteses declaram uma variável estritamente entre -1 e 1.
 * @return Verdadeiro quando há hipóteses Greater(x, -1) e Less(x, 1).
 */
bool bound_between(const Expression& x, const Assumptions& assumptions) {
  return bounded_by(x, number(-1), number(1), assumptions);
}

/**
 * @details Extrai o fator de um logaritmo quando sua base é declarada positiva.
 * @param factor Fator do produto (ou base da potência) do logaritmo.
 * @param assumptions Hipóteses de positividade.
 * @return Par (multiplicador racional, base) para o logaritmo do fator, ou std::nullopt quando a positividade não está declarada.
 */
std::optional<std::pair<Rational, Expression>> log_pow_factor(const Expression& factor,
                                                          const Assumptions& assumptions) {
  // Racional literal positivo é POSITIVO por aritmética exata — não exige hypothesis.
  if (const auto literal = factor.try_rational()) {
    if (literal->sign() > 0) return std::make_pair(Rational(1), factor);
    return std::nullopt;
  }
  if (factor.type() == identity_of(AlgebraicNodeType::Pow)) {
    if (ast_arg_count(factor) == 2 && ast_arg_at(factor, 1).try_rational() &&
        assumptions.has_positive(ast_arg_at(factor, 0)))
      return std::make_pair(ast_arg_at(factor, 1).rational_value(), ast_arg_at(factor, 0));
    return std::nullopt;
  }
  if (!assumptions.has_positive(factor)) return std::nullopt;
  return std::make_pair(Rational(1), factor);
}

/**
 * @details Decompõe um logaritmo em fatores, usando apenas bases declaradas positivas.
 * @param argument Argumento do logaritmo.
 * @param assumptions Hipóteses sob as quais decompor.
 * @param budget Orçamento consumido a cada fator decomposto.
 * @return Logaritmo decomposto, ou std::nullopt quando alguma base carece de hipótese de positividade ou o orçamento se esgota.
 */
std::optional<Expression> log_decomposition(const Expression& argument,
                                            const Assumptions& assumptions,
                                            CanonBudget& budget) {
  const bool power_argument = argument.type() == identity_of(AlgebraicNodeType::Pow);   // log(a^r): caso unitário
  std::vector<Expression> factors;
  if (power_argument || argument.type() == identity_of(AlgebraicNodeType::Mul)) canon_flatten(argument, identity_of(AlgebraicNodeType::Mul), factors);
  else factors.push_back(argument);
  std::vector<Expression> terms;
  for (const Expression& factor : factors) {
    if (!canon_budget_spend(budget, 1)) return std::nullopt;
    const auto part = log_pow_factor(factor, assumptions);
    if (!part) return std::nullopt;
    const Expression term = make_fn(FnKind::Log, {part->second});
    terms.push_back(part->first.is_one() ? term : mul({canon_rat_expr(part->first), term}));
  }
  if (!power_argument && terms.size() < 2) return std::nullopt;   // nada a decompor
  return terms.size() == 1 ? terms[0] : make_add(terms);
}

/**
 * @details Constrói o valor π/2 na forma canônica da casa.
 * @return Expressão π/2.
 */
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

/**
 * @details Avalia composições função∘inversa no ramo principal, sob hipóteses de faixa.
 * @param node Nó função∘inversa a avaliar.
 * @param assumptions Hipóteses de faixa (Greater/Less) delimitando o ramo principal.
 * @return Ângulo interno quando a composição colapsa, ou std::nullopt fora das formas cobertas.
 */
std::optional<Expression> inverse_composition_rule(const Expression& node,
                                                   const Assumptions& assumptions) {
  if (ast_arg_count(node) != 1 || ast_arg_at(node, 0).type() != identity_of(FunctionalNodeType::Fn) ||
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

/**
 * @details Despacha regras sob hipóteses para logaritmos e composições função∘inversa.
 * @param node Nó a avaliar.
 * @param assumptions Hipóteses sob as quais aplicar as regras.
 * @return Candidata reescrita, ou std::nullopt quando nenhuma regra sob hipóteses se aplica.
 */
std::optional<Expression> conditional_rule(const Expression& node, const Assumptions& assumptions) {
  if (ast_arg_count(node) == 0) return std::nullopt;
  
  switch (node.fn_kind()) {
    case FnKind::Log:
      if (ast_arg_count(node) == 1 && ast_arg_at(node, 0).type() == identity_of(FunctionalNodeType::Fn) &&
          ast_arg_at(node, 0).fn_kind() == FnKind::Exp &&
          ast_arg_count(ast_arg_at(node, 0)) == 1 &&
          assumptions.has_real(ast_arg_at(ast_arg_at(node, 0), 0)))
        return ast_arg_at(ast_arg_at(node, 0), 0);          // log(exp x) = x, x real
      return std::nullopt;
    case FnKind::Exp:
      if (ast_arg_count(node) == 1 && ast_arg_at(node, 0).type() == identity_of(FunctionalNodeType::Fn) &&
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
      // [C-F10] sin(atan x) = x/√(1+x²) — identidade global (sem faixa/bound).
      if (node.fn_kind() == FnKind::Sin && ast_arg_count(node) == 1 &&
          ast_arg_at(node, 0).fn_kind() == FnKind::ArcTan &&
          ast_arg_count(ast_arg_at(node, 0)) == 1) {
        const Expression arg = ast_arg_at(ast_arg_at(node, 0), 0);
        return make_mul({arg, make_pow(make_add({number(1), make_pow(arg, number(2))}), rational(-1, 2))});
      }
      return std::nullopt;
    }

    case FnKind::None:

    case FnKind::Tan:

    case FnKind::ArcSin:

    case FnKind::ArcCos:

    case FnKind::ArcTan:

    case FnKind::Sinh:

    case FnKind::Cosh:

    case FnKind::Tanh:

    case FnKind::Gamma:

    case FnKind::Abs:

    case FnKind::Erf:

    case FnKind::Floor:

    case FnKind::Sign:








    case FnKind::BigO:





    case FnKind::Binomial:

    case FnKind::HarmonicNumber:

    case FnKind::Zeta:

    case FnKind::PolyGamma:

    case FnKind::Beta:

    case FnKind::Si:

    case FnKind::Ei:

    case FnKind::LambertW:

    case FnKind::LambertWm1:

    case FnKind::ZetaDeriv:

    
    default: return inverse_composition_rule(node, assumptions);   // DEC-04=B: ramos principais
  }
}

// =====================================================================
// (3) Normalização racional exata: l ≡ r ⟺ num_l·den_r − num_r·den_l ≡ 0.
// Um MONÔMIO é vetor ordenado de pares (chave-átomo, expoente inteiro ≠ 0); expoentes
// negativos vivem só dentro da prova (multiplicação cruzada em Qátomos). Chaves são
// injetivas DENTRO desta unidade; Numeric/Extended/Lambda/... ficam fora do domínio.
// =====================================================================

}  // namespace symmath

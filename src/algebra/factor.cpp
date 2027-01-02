// Factor / FactorTerms / FactorList / FactorComplete / FactorContentAndPrimitive — fatoração sobre Q.
//
// Pipeline (tudo via internal/poly_canon + helpers privados de expand_factor_detail):
//   normaliza -> conteúdo de Gauss -> try-division por raízes racionais exatas (univariado,
//   teorema da raiz racional) -> diferença de quadrados a²−b² (multivariado) -> irreducível.
// Honestidade: o que não fatora sobre Q devolve a forma irredutível remanescente; formas fora do
// domínio polinomial voltam intactas. Ausência ≠ palpite.
#include "symmath/algebra/factor.hpp"
#include "algebra/factor_detail.hpp"

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "symmath/algebra/expand.hpp"      /* expand: verificação por recomposição */
#include "symmath/algebra/polynomial.hpp"  /* polynomial_gcd / polynomial_quotient */
#include "symmath/algebra/rational.hpp"    /* together */
#include "symmath/algebra/structural.hpp"  /* numerator / denominator */

#include "algebra/expand_factor_detail.hpp"
#include "internal/ast_args.hpp"     /* ast_arg_at/ast_arg_count */
#include "internal/node_build.hpp"   /* rebuild_node: reescrita exp(k*u) -> exp(u)^k */

namespace symmath {

namespace {

/**
 * @details Monta o produto final de fatores fatorados.
 * @param factors Fatores do produto.
 * @return Número 1 para lista vazia, fator único para um fator, ou produto make_mul caso contrário.
 */
Expression assemble(const std::vector<Expression>& factors) {   // [CONSTREF] só lê os fatores
  if (factors.empty()) return number(1);
  if (factors.size() == 1) return factors[0];
  return make_mul(factors);
}

/**
 * @details Constrói a expressão racional de um conteúdo de Gauss.
 * @param content Racional de conteúdo.
 * @return Expressão racional com numerador e denominador do conteúdo.
 */
Expression content_expression(const Rational& content) {
  return rational(content.numerator(), content.denominator());
}

/**
 * @details Monta o produto final de um resultado de fatoração com conteúdo e peças.
 * @param factored Resultado de fatoração.
 * @param atoms Registro de átomos para reconstrução.
 * @return Produto com conteúdo não unitário e peças reconstruídas com multiplicidades.
 */
Expression assemble_pieces(const ef::FactorResult& factored, const CanonAtoms& atoms) {
  std::vector<Expression> factors;
  if (!(factored.content == Rational(static_cast<long long>(1))))
    factors.push_back(content_expression(factored.content));
  for (const auto& piece : factored.pieces) {
    const auto base = ef::rebuild(piece.poly, atoms);
    // REVIEW(defect)[LIKELY]: assemble_pieces: an ef::rebuild failure silently drops a FactorPiece from the product; expected fall back to identity/refusal instead of publishing an incomplete product.
    if (!base || *base == number(1)) continue;   // unit: never appears in the product
    factors.push_back(piece.exponent > 1 ? make_pow(*base, number(piece.exponent)) : *base);
  }
  return assemble(factors);
}

// Resolução tipada de uma fatoração: `value` presente somente em busca COMPLETA
// (zero vira número 0); em recusa, `failure`+`reason` significam e o chamador
// ecoa a entrada (D14). Substitui o antigo FactorFail + `const char**` — a
// distinção domínio/orçamento/parcial agora viaja como valor em ef::FactorOutcome.
struct FactorCall {
  std::optional<Expression> value;
  FailureKind failure = FailureKind::None;
  FailureDetail reason = FailureDetail::None;
};

/**
 * @details Fatora um polinômio sobre Q via o canal tipado ef::factorize_outcome.
 * @param expression Expressão a fatorar.
 * @param assumptions Hipóteses usadas na normalização.
 * @return FactorCall com value somente em busca completa (ou zero); recusa com
 * failure/reason nomeados — BudgetExhausted em corte de orçamento, Incomplete em
 * parcial de domínio, InvalidArgument "outside_polynomial_domain" fora do domínio.
 * @note Partial (complete == false) NÃO é publicado como fatoração: a face pura
 * cai na identidade fiel e o report ecoa a entrada, como no corte por orçamento.
 */
/* exp(k*u) com k inteiro >= 2 vira exp(u)^k, para o canon ver um unico
 * atomo exponencial: exp(2*s) + 2*exp(s) + 1 fatora como (exp(s)+1)^2,
 * como exp(s)^2 ja fatorava. Identidade valida em C para k inteiro;
 * expoentes racionais/negativos seguem intactos. */
Expression exp_integer_power_form(const Expression& expr) {
  if (expr.is_null()) return expr;
  std::vector<Expression> kids;
  bool changed = false;
  for (const Expression& child : expr.args()) {
    Expression rewritten = exp_integer_power_form(child);
    if (!expr_equal(rewritten, child)) changed = true;
    kids.push_back(rewritten);
  }
  Expression node = changed ? Expression(rebuild_node(expr, kids, "factor/exp_integer_power")) : expr;
  if (node.type() == identity_of(FunctionalNodeType::Fn) && node.fn_kind() == FnKind::Exp &&
      ast_arg_count(node) == 1) {
    const Expression arg = ast_arg_at(node, 0);
    if (arg.type() == identity_of(AlgebraicNodeType::Mul)) {
      const auto factors = arg.args();
      if (factors.size() >= 2) {
        std::optional<Rational> k;
        std::vector<Expression> rest;
        for (const Expression& factor : factors) {
          const auto r = factor.try_rational();
          if (r && r->is_integer() && r->sign() > 0 && !r->is_one()) {
            if (k) return node;  // dois coeficientes inteiros: forma ambigua, intacta
            k = r;
          } else if (r && r->is_one()) {
            continue;  // fator 1: nao altera o argumento
          } else {
            rest.push_back(factor);
          }
        }
        if (k && rest.size() == 1) {
          return make_pow(make_fn(FnKind::Exp, {rest.front()}), canon_rat_expr(*k));
        }
      }
    }
  }
  return node;
}

FactorCall factor_polynomial(const Expression& expression, const Assumptions& assumptions);

/* A² − B² na forma de expressão: Add(Pow(A,2), −Pow(B,2)) ou Add(Pow(A,2), −c)
 * com c quadrado perfeito racional. O canon expande A²−B² em monômios e a
 * detecção de dois termos perde o padrão (ex.: (u+sin(u))² − 1 vira
 * u²+sin(u)²+2·u·sin(u)−1); aqui fatora-se (A−B)(A+B) recursivamente.
 * A decomposição (A, B, A−B, A+B) é partilhada por factor() e factor_list():
 * sem ela, factor_list normalizava primeiro e perdia o padrão que factor() vê. */
struct DiffSquaresDecomposition {
  Expression base;   // A
  Expression other;  // B
  Expression minus;  // A − B
  Expression plus;   // A + B
};

std::optional<DiffSquaresDecomposition> diff_squares_decompose(const Expression& expression) {
  if (expression.is_null() ||
      expression.type() != identity_of(AlgebraicNodeType::Add) ||
      expression.args().size() != 2) {
    return std::nullopt;
  }
  const Expression sides[2] = {ast_arg_at(expression, 0), ast_arg_at(expression, 1)};
  const Expression* square_side = nullptr;
  const Expression* other_side = nullptr;
  for (int i = 0; i < 2; ++i) {
    const Expression& side = sides[i];
    if (side.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(side) == 2 &&
        side.args()[1].try_rational() && *side.args()[1].try_rational() == Rational(2)) {
      if (square_side) return std::nullopt;
      square_side = &side;
      other_side = &sides[1 - i];
    }
  }
  if (!square_side || !other_side) return std::nullopt;
  const Expression base = ast_arg_at(*square_side, 0);
  Expression other_base;
  if (other_side->type() == identity_of(AlgebraicNodeType::Mul)) {
    // −Pow(B,2) chega como Mul(−1, Pow(B,2)).
    const auto factors = other_side->args();
    if (factors.size() == 2 && factors[0].try_rational() &&
        *factors[0].try_rational() == Rational(-1) &&
        factors[1].type() == identity_of(AlgebraicNodeType::Pow) &&
        ast_arg_count(factors[1]) == 2 && factors[1].args()[1].try_rational() &&
        *factors[1].args()[1].try_rational() == Rational(2)) {
      other_base = ast_arg_at(factors[1], 0);
    } else {
      return std::nullopt;
    }
  } else if (const auto c = other_side->try_rational()) {
    if (!c->is_negative()) return std::nullopt;
    const auto root = exact_sqrt(canon_rat_neg(*c));
    if (!root) return std::nullopt;
    other_base = canon_rat_expr(*root);
  } else {
    return std::nullopt;
  }
  return DiffSquaresDecomposition{base, other_base, base - other_base, base + other_base};
}

std::optional<Expression> diff_squares_expression(const Expression& expression,
                                                  const Assumptions& assumptions) {
  const auto decomp = diff_squares_decompose(expression);
  if (!decomp) return std::nullopt;
  if (expr_equal(decomp->base, decomp->other)) return number(0);
  const FactorCall minus = factor_polynomial(decomp->minus, assumptions);
  const FactorCall plus = factor_polynomial(decomp->plus, assumptions);
  if (!minus.value || !plus.value) return std::nullopt;
  return assemble({*minus.value, *plus.value});
}

std::optional<Expression> factor_rational(const Expression& expression,
                                          const Assumptions& assumptions);

FactorCall factor_polynomial(const Expression& expression, const Assumptions& assumptions) {
  // Potência de base composta já é a forma fatorada: (x+y)^3, (x^2+1)^2.
  // A normalização expandiria e a varredura univariada/multivariada não
  // refatora de volta; devolver a expressão intacta preserva a potência.
  if (expression.type() == identity_of(AlgebraicNodeType::Pow) &&
      ast_arg_count(expression) == 2) {
    const auto exponent = ast_arg_at(expression, 1).try_rational();
    const Expression& base = ast_arg_at(expression, 0);
    if (exponent && exponent->is_integer() && exponent->sign() > 0 && !exponent->is_one() &&
        (base.type() == identity_of(AlgebraicNodeType::Add) ||
         base.type() == identity_of(AlgebraicNodeType::Mul))) {
      return FactorCall{expression, FailureKind::None, FailureDetail::None};
    }
  }
  /* Produto: fatora cada fator recursivamente e recompoe. Expandir
   * (x-a)(x-b)(x-c) no canon perde a forma fatorada (coeficientes
   * paramétricos em a,b,c bloqueiam as rotas univariadas); fatorar
   * por componente preserva os fatores lineares, e cada componente
   * irreduzível devolve-se intacta. */
  if (expression.type() == identity_of(AlgebraicNodeType::Mul) &&
      ast_arg_count(expression) >= 2) {
    std::vector<Expression> factors;
    for (const Expression& factor : expression.args()) {
      const FactorCall call = factor_polynomial(factor, assumptions);
      if (!call.value) return call;
      factors.push_back(*call.value);
    }
    return FactorCall{assemble(factors), FailureKind::None, FailureDetail::None};
  }
  if (const auto diff_squares = diff_squares_expression(expression, assumptions))
    return FactorCall{*diff_squares, FailureKind::None, FailureDetail::None};
  // Operadores lógicos (And/Or/Not vivem em LogicalOp, não em Relation):
  // fatora cada operando e reconstrói. Encadeado `1 < M < 2` é And de dois
  // Less — o meio é fatorado nos dois lados.
  if (const auto logic = logic_op_of(expression)) {
    if (*logic == RelationKind::And || *logic == RelationKind::Or) {
      Expression combined;
      for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
        const FactorCall call = factor_polynomial(ast_arg_at(expression, i), assumptions);
        if (!call.value) return call;
        combined = combined.is_null()
                       ? *call.value
                       : (*logic == RelationKind::And ? cond_and({combined, *call.value})
                                                      : cond_or({combined, *call.value}));
      }
      return combined.is_null() ? FactorCall{expression, FailureKind::None, FailureDetail::None}
                                : FactorCall{combined, FailureKind::None, FailureDetail::None};
    }
    if (*logic == RelationKind::Not) {
      const FactorCall inner = factor_polynomial(ast_arg_at(expression, 0), assumptions);
      if (!inner.value) return inner;
      return FactorCall{cond_not(*inner.value), FailureKind::None, FailureDetail::None};
    }
  }
  // Relações binárias: fatora cada lado e reconstrói a relação.
  if (const auto kind = relation_kind_of(expression)) {
    const auto rebuild = [](RelationKind k, const Expression& left, const Expression& right) {
      switch (k) {
        case RelationKind::Equal: return cond_equal(left, right);
        case RelationKind::NotEqual: return cond_not_equal(left, right);
        case RelationKind::Less: return cond_less(left, right);
        case RelationKind::Greater: return cond_greater(left, right);
        case RelationKind::LessEq: return cond_leq(left, right);
        case RelationKind::GreaterEq: return cond_geq(left, right);
        default: return Expression();
      }
    };
    if (ast_arg_count(expression) == 2) {
      const FactorCall left = factor_polynomial(ast_arg_at(expression, 0), assumptions);
      if (!left.value) return left;
      const FactorCall right = factor_polynomial(ast_arg_at(expression, 1), assumptions);
      if (!right.value) return right;
      const Expression rebuilt = rebuild(*kind, *left.value, *right.value);
      if (!rebuilt.is_null()) return FactorCall{rebuilt, FailureKind::None, FailureDetail::None};
    }
  }
  const auto normalized = ef::normalize(exp_integer_power_form(expression), assumptions);
  if (!normalized) {
    // Racionais: junta sobre denominador comum, cancela o mdc e fatora
    // numerador e denominador (ex.: (x^3+2x^2)/(x^2-4y^2) - (x+2)/(x^2-4y^2)).
    if (const auto rational = factor_rational(expression, assumptions))
      return FactorCall{*rational, FailureKind::None, FailureDetail::None};
    // fora do domínio: entrada é a resposta (precedente DES12-F/collect_report)
    return FactorCall{std::nullopt, FailureKind::InvalidArgument, FailureDetail::OutsidePolynomialDomain};
  }
  if (canon_is_zero(normalized->poly)) return FactorCall{number(0), FailureKind::None, FailureDetail::None};
  CanonBudget budget{ef::kDefaultBudget};
  const ef::FactorOutcome outcome = ef::factorize_outcome(normalized->poly, budget);
  if (!outcome.complete) {
    // BudgetExhausted sem motivo nomeado (corte puro por canon_budget_spend) sintetiza
    // o literal canônico; parcial de domínio carrega seu motivo real (outcome.reason).
    return FactorCall{std::nullopt, outcome.failure,
                      outcome.reason != FailureDetail::None ? outcome.reason : FailureDetail::ScanInterruptedByBudget};
  }
  return FactorCall{assemble_pieces(*outcome.result, normalized->atoms), FailureKind::None, FailureDetail::None};
}

/* Fatoração de expressão racional: together -> cancela o mdc (polynomial_gcd)
 * -> fatora numerador e denominador. Só publica quando houve cancelamento ou
 * fatoração real; caso contrário devolve ausência e o chamador devolve a
 * entrada intacta (mesma disciplina de factor()). */
std::optional<Expression> factor_rational(const Expression& expression,
                                          const Assumptions& assumptions) {
  const Expression combined = together(expression);
  if (combined.is_null()) return std::nullopt;
  const Expression num = numerator(combined);
  const Expression den = denominator(combined);
  if (num.is_null() || den.is_null()) return std::nullopt;
  if (expr_equal(den, number(1))) {
    // numerator()/denominator() já cancelaram o mdc: o denominador virou 1 e
    // `num` é o polinômio cancelado (ex.: (x^2-1)/(x-1) -> x+1). Publica-se
    // a fatoração de num quando houve cancelamento ou fatoração real.
    const FactorCall fn = factor_polynomial(num, assumptions);
    if (!fn.value) return std::nullopt;
    if (expr_equal(num, expression) && expr_equal(*fn.value, num)) return std::nullopt;
    return fn.value;
  }
  std::vector<Expression> candidates;
  std::function<void(const Expression&)> collect = [&](const Expression& e) {
    if (e.type() == identity_of(AtomicNodeType::Symbol)) {
      bool seen = false;
      for (const Expression& candidate : candidates)
        if (expr_equal(candidate, e)) seen = true;
      if (!seen) candidates.push_back(e);
    }
    for (const Expression& child : e.args()) collect(child);
  };
  collect(num);
  collect(den);
  Expression num_q = num;
  Expression den_q = den;
  bool cancelled = false;
  const Expression g = polynomial_gcd(num, den);
  if (!g.is_null() && !expr_equal(g, number(1))) {
    for (const Expression& variable : candidates) {
      const Expression qn = polynomial_quotient(num, g, variable);
      const Expression qd = polynomial_quotient(den, g, variable);
      if (!qn.is_null() && !qd.is_null()) {
        num_q = qn;
        den_q = qd;
        cancelled = true;
        break;
      }
    }
  }
  const FactorCall fn = factor_polynomial(num_q, assumptions);
  const FactorCall fd = factor_polynomial(den_q, assumptions);
  if (!fn.value || !fd.value) return std::nullopt;
  if (!cancelled && expr_equal(*fn.value, num_q) && expr_equal(*fd.value, den_q))
    return std::nullopt;
  if (expr_equal(*fd.value, number(1))) return fn.value;
  if (expr_equal(*fn.value, number(1))) return pow(*fd.value, number(-1));
  return mul({*fn.value, pow(*fd.value, number(-1))});
}

/* Fatoração parcial com cofator residual: classifica as peças de
 * factorize_outcome em fatores (lineares, potências puras de átomo e
 * univariados de grau 2/3 — busca de raízes completa prova irredutibilidade)
 * e cofator residual (grau >= 4 univariado ou multivariado). O resto de
 * divisão é só validação interna do motor (divide_linear exato); o cofator
 * residual nunca é confundido com um resto: é um fator multiplicativo não
 * resolvido. `verified` é a recomposição expand(factored) == expand(entrada). */
FactorizationDetails factor_details_impl(const Expression& expression,
                                         const Assumptions& assumptions) {
  FactorizationDetails result;
  if (expression.is_null()) {
    result.status = FactorStatus::Unsupported;
    result.factored = expression;
    result.residual = expression;
    return result;
  }
  // Potência de base composta já fatorada: (x+y)^3 é um único fator.
  if (expression.type() == identity_of(AlgebraicNodeType::Pow) &&
      ast_arg_count(expression) == 2) {
    const auto exponent = ast_arg_at(expression, 1).try_rational();
    const Expression& base = ast_arg_at(expression, 0);
    if (exponent && exponent->is_integer() && exponent->sign() > 0 && !exponent->is_one() &&
        (base.type() == identity_of(AlgebraicNodeType::Add) ||
         base.type() == identity_of(AlgebraicNodeType::Mul))) {
      result.factored = expression;
      result.factors.push_back(
          FactorizationFactor{base, exponent->numerator().to_long_long()});
      result.residual = number(1);
      result.status = FactorStatus::Complete;
      result.verified = expand(result.factored) == expand(expression);
      return result;
    }
  }
  // Produto: combina os detalhes de cada fator recursivamente.
  if (expression.type() == identity_of(AlgebraicNodeType::Mul) &&
      ast_arg_count(expression) >= 2) {
    std::vector<Expression> parts;
    FactorizationDetails combined;
    combined.residual = number(1);
    combined.status = FactorStatus::Complete;
    combined.verified = true;
    for (const Expression& factor_expr : expression.args()) {
      const FactorizationDetails child = factor_details_impl(factor_expr, assumptions);
      if (child.status == FactorStatus::Unsupported ||
          child.status == FactorStatus::ResourceLimit) {
        result.status = child.status;
        result.factored = expression;
        result.residual = expression;
        result.verified = false;
        return result;
      }
      for (const auto& entry : child.factors) combined.factors.push_back(entry);
      if (!expr_equal(child.residual, number(1)) && !child.residual.is_null())
        parts.push_back(child.residual);
      combined.verified = combined.verified && child.verified;
      if (child.status == FactorStatus::Partial) combined.status = FactorStatus::Partial;
      else if (child.status == FactorStatus::Unknown &&
               combined.status != FactorStatus::Partial)
        combined.status = FactorStatus::Unknown;
    }
    combined.residual = parts.empty() ? number(1) : assemble(parts);
    std::vector<Expression> all;
    for (const auto& entry : combined.factors)
      all.push_back(entry.exponent > 1 ? make_pow(entry.base, number(entry.exponent)) : entry.base);
    if (!expr_equal(combined.residual, number(1))) all.push_back(combined.residual);
    combined.factored = assemble(all);
    combined.verified = combined.verified && expand(combined.factored) == expand(expression);
    if (!combined.verified) {
      result.status = FactorStatus::Unsupported;
      result.factored = expression;
      result.residual = expression;
      return result;
    }
    return combined;
  }
  // Diferença de quadrados A^2 - B^2: combina os detalhes de A-B e A+B.
  if (const auto decomp = diff_squares_decompose(expression)) {
    if (expr_equal(decomp->base, decomp->other)) {
      result.factored = number(0);
      result.residual = number(0);
      result.status = FactorStatus::Complete;
      result.verified = true;
      return result;
    }
    const FactorizationDetails minus = factor_details_impl(decomp->minus, assumptions);
    const FactorizationDetails plus = factor_details_impl(decomp->plus, assumptions);
    if (minus.status == FactorStatus::Unsupported || minus.status == FactorStatus::ResourceLimit ||
        plus.status == FactorStatus::Unsupported || plus.status == FactorStatus::ResourceLimit) {
      result.status = minus.status == FactorStatus::Unsupported ||
                             minus.status == FactorStatus::ResourceLimit
                          ? minus.status
                          : plus.status;
      result.factored = expression;
      result.residual = expression;
      return result;
    }
    FactorizationDetails combined;
    combined.factors = minus.factors;
    combined.factors.insert(combined.factors.end(), plus.factors.begin(), plus.factors.end());
    std::vector<Expression> residual_parts;
    if (!expr_equal(minus.residual, number(1))) residual_parts.push_back(minus.residual);
    if (!expr_equal(plus.residual, number(1))) residual_parts.push_back(plus.residual);
    combined.residual = residual_parts.empty() ? number(1) : assemble(residual_parts);
    std::vector<Expression> all;
    for (const auto& entry : combined.factors)
      all.push_back(entry.exponent > 1 ? make_pow(entry.base, number(entry.exponent)) : entry.base);
    if (!expr_equal(combined.residual, number(1))) all.push_back(combined.residual);
    combined.factored = assemble(all);
    combined.verified = minus.verified && plus.verified &&
                         expand(combined.factored) == expand(expression);
    combined.status = (minus.status == FactorStatus::Partial || plus.status == FactorStatus::Partial)
                          ? FactorStatus::Partial
                          : (minus.status == FactorStatus::Unknown || plus.status == FactorStatus::Unknown)
                                ? FactorStatus::Unknown
                                : FactorStatus::Complete;
    if (!combined.verified) {
      result.status = FactorStatus::Unsupported;
      result.factored = expression;
      result.residual = expression;
      return result;
    }
    return combined;
  }
  // Relações/lógicas e não-polínomios: a face detalhada não decompõe; devolve
  // factor() (que trata relações/racionais) como Unsupported, sem fingir
  // fatores nem cofator residual.
  const auto normalized = ef::normalize(exp_integer_power_form(expression), assumptions);
  if (!normalized) {
    result.status = FactorStatus::Unsupported;
    result.factored = factor(expression, assumptions);
    result.residual = expression;
    return result;
  }
  if (canon_is_zero(normalized->poly)) {
    result.factored = number(0);
    result.residual = number(0);
    result.status = FactorStatus::Complete;
    result.verified = true;
    return result;
  }
  CanonBudget budget{ef::kDefaultBudget};
  const ef::FactorOutcome outcome = ef::factorize_outcome(normalized->poly, budget);
  if (!outcome.result) {   // BudgetExhausted: nada publicado como fatoração.
    result.status = FactorStatus::ResourceLimit;
    result.factored = expression;
    result.residual = expression;
    return result;
  }
  const auto piece_degree = [](const CanonPoly& poly) {
    long long degree = 0;
    for (const auto& entry : poly) {
      long long total = 0;
      for (const auto& pair : entry.first) total += static_cast<long long>(pair.second);
      if (total > degree) degree = total;
    }
    return degree;
  };
  const auto piece_single_atom = [](const CanonPoly& poly) {
    std::optional<AtomId> atom;
    for (const auto& entry : poly) {
      if (entry.first.empty()) continue;   // termo constante: não é átomo
      if (entry.first.size() != 1) return false;
      if (!atom) atom = entry.first.front().first;
      else if (*atom != entry.first.front().first) return false;
    }
    return atom.has_value();
  };
  const auto piece_pure_power = [](const CanonPoly& poly) {
    return poly.size() == 1 && poly.begin()->first.size() == 1;
  };
  std::vector<FactorizationFactor> factors;
  if (!(outcome.result->content == Rational(static_cast<long long>(1))))
    factors.push_back({content_expression(outcome.result->content), 1});
  std::vector<Expression> residual_parts;
  bool single_irreducible = false;
  for (const auto& piece : outcome.result->pieces) {
    const auto rebuilt = ef::rebuild(piece.poly, normalized->atoms);
    if (!rebuilt || *rebuilt == number(1)) {
      result.status = FactorStatus::Unsupported;
      result.factored = expression;
      result.residual = expression;
      return result;
    }
    const bool pure_power = piece_pure_power(piece.poly);
    const bool single_atom = piece_single_atom(piece.poly);
    const long long degree = piece_degree(piece.poly);
    const bool irreducible_factor =
        single_atom && (degree == 2 || degree == 3);
    if (pure_power || degree == 1 || irreducible_factor) {
      // Peça única grau 2/3 sem conteúdo: irreducível, não fator.
      if (outcome.result->pieces.size() == 1 &&
          factors.empty() && irreducible_factor) {
        single_irreducible = true;
        residual_parts.push_back(piece.exponent > 1 ? make_pow(*rebuilt, number(piece.exponent))
                                                    : *rebuilt);
      } else {
        factors.push_back({*rebuilt, piece.exponent});
      }
    } else {
      residual_parts.push_back(piece.exponent > 1 ? make_pow(*rebuilt, number(piece.exponent))
                                                  : *rebuilt);
    }
  }
  result.residual = residual_parts.empty() ? number(1) : assemble(residual_parts);
  std::vector<Expression> all;
  for (const auto& entry : factors)
    all.push_back(entry.exponent > 1 ? make_pow(entry.base, number(entry.exponent)) : entry.base);
  if (!expr_equal(result.residual, number(1))) all.push_back(result.residual);
  result.factored = assemble(all);
  result.factors = std::move(factors);
  result.verified = expand(result.factored) == expand(expression);
  if (!result.verified) {
    result.status = FactorStatus::Unsupported;
    result.factored = expression;
    result.residual = expression;
    result.factors.clear();
    return result;
  }
  if (!outcome.complete) {   // DomainLimit: parcial nomeado, nunca completo.
    result.status = result.factors.empty() ? FactorStatus::Unknown : FactorStatus::Partial;
  } else if (!residual_parts.empty()) {
    result.status = single_irreducible ? FactorStatus::Irreducible
                      : !result.factors.empty() ? FactorStatus::Partial
                                                : FactorStatus::Unknown;
  } else {
    result.status = FactorStatus::Complete;
  }
  return result;
}

/* Fatoração sobre Q(i): fatora sobre Q e abre, em Q(i), os fatores restantes
 * de grau 2 (discriminante negativo quadrado racional) e biquadrados pares
 * x^4 + p x^2 + q. Grau 3 irredutível sobre Q continua irredutível sobre
 * Q(i) (uma raiz em Q(i) teria polinômio mínimo de grau <= 2 sobre Q);
 * graus >= 5 e multivariados ficam como peças de Q. Invariante verificada
 * por recomposição: falha devolve factor() (Q puro), nunca palpite. */
Expression gaussian_literal(const Rational& re, const Rational& im) {
  // Forma aritmética com a constante I (não o nó Complex): expande certo
  // e o render do REPL imprime (x + 2*I), não o dump 0+2I do nó Complex.
  if (im == Rational(static_cast<long long>(0))) return canon_rat_expr(re);
  const Expression imag = im == Rational(static_cast<long long>(1))
                              ? constant("I")
                              : mul({canon_rat_expr(im), constant("I")});
  if (re == Rational(static_cast<long long>(0))) return imag;
  return add({canon_rat_expr(re), imag});
}

std::optional<std::pair<Rational, Rational>> gaussian_sqrt_rational(const Rational& d) {
  if (const auto r = exact_sqrt(d)) return std::pair{Rational(*r), Rational(static_cast<long long>(0))};
  if (const auto r = exact_sqrt(canon_rat_neg(d)))
    return std::pair{Rational(static_cast<long long>(0)), Rational(*r)};
  return std::nullopt;
}

std::optional<std::pair<Rational, Rational>> gaussian_sqrt_pair(const Rational& re,
                                                                const Rational& im) {
  const Rational magnitude = canon_rat_add(canon_rat_mul(re, re), canon_rat_mul(im, im));
  const auto root = exact_sqrt(magnitude);
  if (!root) return std::nullopt;
  const auto u2 = canon_rat_div(canon_rat_add(*root, re), Rational(static_cast<long long>(2)));
  const auto v2 = canon_rat_div(canon_rat_sub(*root, re), Rational(static_cast<long long>(2)));
  if (!u2 || !v2) return std::nullopt;
  const auto u = exact_sqrt(*u2);
  const auto v = exact_sqrt(*v2);
  if (!u || !v) return std::nullopt;
  // Ajusta o sinal de v para 2*u*v == im.
  Rational vv = *v;
  if (canon_rat_mul(Rational(static_cast<long long>(2)), canon_rat_mul(*u, vv)) != im) vv = canon_rat_neg(vv);
  return std::pair{Rational(*u), vv};
}

std::optional<std::vector<Rational>> dense_over_atom(const CanonPoly& poly, AtomId atom) {
  std::vector<Rational> dense;
  for (const auto& entry : poly) {
    std::size_t degree = 0;
    if (!entry.first.empty()) {
      if (entry.first.size() != 1 || entry.first.front().first != atom) return std::nullopt;
      degree = entry.first.front().second;
    }
    if (dense.size() <= degree) dense.resize(degree + 1, Rational(static_cast<long long>(0)));
    dense[degree] = entry.second;
  }
  while (!dense.empty() && dense.back().is_zero()) dense.pop_back();
  return dense;
}

std::optional<AtomId> single_atom_of(const CanonPoly& poly) {
  std::optional<AtomId> atom;
  for (const auto& entry : poly) {
    if (entry.first.empty()) continue;
    if (entry.first.size() != 1) return std::nullopt;
    if (!atom) atom = entry.first.front().first;
    else if (*atom != entry.first.front().first) return std::nullopt;
  }
  return atom;
}

// Divide um fator quadrático ax^2+bx+c (a != 0) em Q(i): só quando o
// discriminante é negativo e -d é quadrado racional (raízes em Q(i)).
std::optional<std::vector<Expression>> split_quadratic(const std::vector<Rational>& dense,
                                                       const Expression& atom_expr) {
  if (dense.size() != 3 || dense.back().is_zero()) return std::nullopt;
  const Rational a = dense[2], b = dense[1], c = dense[0];
  const Rational disc = canon_rat_sub(canon_rat_mul(b, b), canon_rat_mul(Rational(static_cast<long long>(4)), canon_rat_mul(a, c)));
  const auto root = gaussian_sqrt_rational(disc);
  if (!root || root->first != Rational(static_cast<long long>(0))) return std::nullopt;
  // Raízes (-b ± i*im) / (2a): fatores (x - r1) * (x - r2); o coeficiente
  // líder `a` é devolvido pelo chamador como escala, não como fator.
  const auto half = Rational(static_cast<long long>(2));
  std::vector<Expression> factors;
  for (const int sign : {1, -1}) {
    const auto re = canon_rat_div(canon_rat_neg(b), canon_rat_mul(half, a));
    const auto im = canon_rat_div(canon_rat_mul(Rational(sign), root->second),
                                  canon_rat_mul(half, a));
    if (!re || !im) return std::nullopt;
    factors.push_back(add({atom_expr, gaussian_literal(canon_rat_neg(*re), canon_rat_neg(*im))}));
  }
  return factors;
}

// Divide um biquadrático par a*x^4 + b*x^2 + c em Q(i) como dois quadráticos.
std::optional<std::vector<Expression>> split_biquadratic(const std::vector<Rational>& dense,
                                                        const Expression& atom_expr) {
  if (dense.size() != 5 || !dense[1].is_zero() || !dense[3].is_zero() || dense.back().is_zero())
    return std::nullopt;
  const Rational a = dense[4];
  const auto p = canon_rat_div(dense[2], a);
  const auto q = canon_rat_div(dense[0], a);
  if (!p || !q) return std::nullopt;
  const auto square = [&](const Rational& re, const Rational& im) {
    return add({pow(atom_expr, 2), gaussian_literal(re, im)});
  };
  std::vector<Expression> factors;
  // Caso u = 0: (x^2+v)(x^2+w), v+w = p, v*w = q (discriminante p^2-4q em Q(i)).
  const Rational delta = canon_rat_sub(canon_rat_mul(*p, *p),
                                       canon_rat_mul(Rational(static_cast<long long>(4)), *q));
  if (const auto sqrt_delta = gaussian_sqrt_rational(delta)) {
    const Rational half = Rational(static_cast<long long>(2));
    const auto v_re = canon_rat_div(canon_rat_add(*p, sqrt_delta->first), half);
    const auto v_im = canon_rat_div(sqrt_delta->second, half);
    const auto w_re = canon_rat_div(canon_rat_sub(*p, sqrt_delta->first), half);
    const auto w_im = canon_rat_div(canon_rat_neg(sqrt_delta->second), half);
    if (v_re && v_im && w_re && w_im) {
      factors.push_back(square(*v_re, *v_im));
      factors.push_back(square(*w_re, *w_im));
      return factors;
    }
  }
  // Caso u != 0: (x^2+u*x+v)(x^2-u*x+v), v^2 = q e u^2 = 2v-p.
  if (const auto v = gaussian_sqrt_rational(*q)) {
    const Rational u2_re = canon_rat_sub(canon_rat_mul(Rational(static_cast<long long>(2)), v->first), *p);
    const Rational u2_im = canon_rat_mul(Rational(static_cast<long long>(2)), v->second);
    if (const auto u = gaussian_sqrt_pair(u2_re, u2_im)) {
      factors.push_back(add({pow(atom_expr, 2),
                             mul({gaussian_literal(u->first, u->second), atom_expr}),
                             gaussian_literal(v->first, v->second)}));
      factors.push_back(add({pow(atom_expr, 2),
                             mul({gaussian_literal(canon_rat_neg(u->first), canon_rat_neg(u->second)),
                                  atom_expr}),
                             gaussian_literal(v->first, v->second)}));
      return factors;
    }
  }
  return std::nullopt;
}

Expression factor_complex_impl(const Expression& expression, const Assumptions& assumptions) {
  const auto normalized = ef::normalize(exp_integer_power_form(expression), assumptions);
  if (!normalized || canon_is_zero(normalized->poly)) return factor(expression, assumptions);
  CanonBudget budget{ef::kDefaultBudget};
  const ef::FactorOutcome outcome = ef::factorize_outcome(normalized->poly, budget);
  if (!outcome.result) return factor(expression, assumptions);
  std::vector<Expression> factors;
  Rational scale = outcome.result->content;
  for (const auto& piece : outcome.result->pieces) {
    const auto rebuilt = ef::rebuild(piece.poly, normalized->atoms);
    if (!rebuilt || *rebuilt == number(1)) return factor(expression, assumptions);
    std::optional<std::vector<Expression>> split;
    Rational split_scale = Rational(static_cast<long long>(1));
    if (const auto atom = single_atom_of(piece.poly)) {
      const auto atom_it = normalized->atoms.find(*atom);
      if (atom_it != normalized->atoms.end()) {
        if (const auto dense = dense_over_atom(piece.poly, *atom)) {
          if (dense->size() == 3) {
            split = split_quadratic(*dense, atom_it->second);
            split_scale = dense->back();
          }
          if (dense->size() == 5) {
            split = split_biquadratic(*dense, atom_it->second);
            split_scale = dense->back();
          }
        }
      }
    }
    if (split) {
      for (long long i = 0; i < piece.exponent; ++i) scale = canon_rat_mul(scale, split_scale);
      for (const Expression& part : *split)
        factors.push_back(piece.exponent > 1 ? make_pow(part, number(piece.exponent)) : part);
    } else {
      factors.push_back(piece.exponent > 1 ? make_pow(*rebuilt, number(piece.exponent)) : *rebuilt);
    }
  }
  if (!(scale == Rational(static_cast<long long>(1))))
    factors.insert(factors.begin(), content_expression(scale));
  const Expression factored = assemble(factors);
  if (expand(factored) != expand(expression)) return factor(expression, assumptions);
  return factored;
}

/**
 * @details Relata a fatoração delegando a factor_polynomial (uma única execução).
 * @param expression Expressão fatorada.
 * @param assumptions Hipóteses da fatoração.
 * @return FrontierReport com a forma fatorada em sucesso (failure None); sob recusa,
 * .expression ecoa a entrada recebida com failure/reason nomeados.
 */
FrontierReport factor_report_impl(const Expression& expression, const Assumptions& assumptions) {
  const FactorCall call = factor_polynomial(expression, assumptions);
  if (is_failure(call.failure)) return FrontierReport{expression, call.failure, call.reason};
  // Completed scan: the assembled form (possibly an honest identity — class-L, failure None).
  return FrontierReport{*call.value, FailureKind::None, FailureDetail::None};
}

/**
 * @details Obtém o átomo puro de uma variável para factor_terms.
 * @param variable Variável consultada.
 * @param assumptions Hipóteses da normalização.
 * @return AtomId quando a variável normaliza a um átomo puro de expoente 1 e coeficiente 1; nullopt caso contrário.
 */
std::optional<AtomId> variable_atom(const Expression& variable,
                                    const Assumptions& assumptions) {
  CanonAtoms registry;
  CanonBudget budget{ef::kDefaultBudget};
  const auto poly = canon_polynomial(variable, assumptions, budget, &registry);
  if (!poly || poly->size() != 1) return std::nullopt;
  const auto& entry = *poly->begin();
  // Átomo puro: expoente 1 também (x^2 não é variável atômica para factor_terms).
  if (entry.first.size() != 1 || entry.first.front().second != 1 ||
      entry.second != Rational(static_cast<long long>(1)))
    return std::nullopt;
  // [POLÍTICA-STRINGS docs/politica_strings.md] o AtomId VIVE na chave canônica: devolvido direto,
  // sem round-trip texto→texto (a tabela inversa deixa este caminho quente).
  return entry.first.front().first;
}

/**
 * @details Obtém o menor expoente de um átomo nos monômios de um polinômio canônico.
 * @param poly Polinômio canônico consultado.
 * @param atom Átomo cuja ocorrência é medida.
 * @return Menor expoente presente; 0 quando o átomo é ausente ou o polinômio está vazio.
 */
long long min_exponent_of(const CanonPoly& poly, AtomId atom) {
  long long minimum = -1;
  for (const auto& entry : poly) {
    long long exponent = 0;
    for (const auto& pair : entry.first)
      // [POLÍTICA-STRINGS] comparação por ID internado (igualdade unívoca na tabela).
      if (pair.first == atom) exponent = pair.second;
    if (minimum < 0 || exponent < minimum) minimum = exponent;
  }
  return minimum < 0 ? 0 : minimum;
}

/**
 * @details Remove conteúdo e potência mínima de uma variável de um polinômio canônico.
 * @param poly Polinômio ajustado.
 * @param atom Átomo da variável.
 * @param power Potência mínima removida.
 * @param content Conteúdo removido.
 * @return Polinômio com coeficientes divididos pelo conteúdo e expoentes da variável reduzidos.
 */
CanonPoly strip_var_power(const CanonPoly& poly, AtomId atom, long long power,
                          const Rational& content) {
  const Rational inverse = ef::reciprocal(content);
  CanonPoly rest;
  for (const auto& entry : poly) {
    MonoKey mono;
    for (const auto& pair : entry.first) {
      // [POLÍTICA-STRINGS] decisão por ID; expoente vira u32 na chave (forma canônica R1).
      const long long exponent = pair.first == atom ? static_cast<long long>(pair.second) - power
                                                    : pair.second;
      if (exponent != 0)
        mono.emplace_back(pair.first, static_cast<std::uint32_t>(exponent));
    }
    rest.emplace(mono, ef::scale_coefficient(entry.second, inverse));
  }
  return rest;
}

/**
 * @details Extrai conteúdo e potência mínima de uma variável da forma fatorada de um polinômio.
 * @param expression Expressão a fatorar por termos.
 * @param variable Variável cuja potência mínima é extraída.
 * @param assumptions Hipóteses usadas na normalização.
 * @return Entrada intacta fora do domínio ou sem variável atômica; caso contrário, conteúdo, potência da variável e resto fatorados.
 */
Expression factor_terms_impl(const Expression& expression, const Expression& variable,
                             const Assumptions& assumptions) {
  const auto normalized = ef::normalize(expression, assumptions);
  if (!normalized || canon_is_zero(normalized->poly)) return expression;
  const auto atom = variable_atom(variable, assumptions);
  if (!atom) return expression;
  const long long power = min_exponent_of(normalized->poly, *atom);
  const Rational content = ef::content_of(normalized->poly);
  std::vector<Expression> factors;
  if (!(content == Rational(static_cast<long long>(1)))) factors.push_back(content_expression(content));
  if (power > 0) {
    CanonPoly var_mono;
    var_mono.emplace(MonoKey{{*atom, static_cast<std::uint32_t>(power)}},
                     Rational(static_cast<long long>(1)));   // [POLÍTICA-STRINGS] id direto
    const auto var_factor = ef::rebuild(var_mono, normalized->atoms);
    if (!var_factor) return expression;   // sem reconstrução: entrada intacta, como nas demais recusas
    factors.push_back(*var_factor);
  }
  const CanonPoly rest = strip_var_power(normalized->poly, *atom, power, content);
  if (!rest.empty()) {
    const auto rest_expr = ef::rebuild(rest, normalized->atoms);
    if (!rest_expr || *rest_expr == number(1)) return assemble(factors);
    factors.push_back(*rest_expr);
  }
  return assemble(factors);
}

}  // namespace

/**
 * @details Fatora um polinômio sobre Q sob hipóteses.
 * @param expression Expressão fatorada.
 * @param assumptions Hipóteses da fatoração.
 * @return Forma fatorada; entrada intacta quando a fatoração falha ou é interrompida.
 */
Expression factor(const Expression& expression, const Assumptions& assumptions) {
  const FactorCall call = factor_polynomial(expression, assumptions);
  // Identidade fiel em qualquer recusa (domínio, orçamento ou parcial): nunca
  // publica fatoração incompleta como completa.
  return call.value ? *call.value : expression;
}

/**
 * @details Fatora um polinômio sobre Q com hipóteses vazias.
 * @param expression Expressão fatorada.
 * @return Resultado de factor(expression, Assumptions{}).
 */
Expression factor(const Expression& expression) { return factor(expression, Assumptions{}); }

/**
 * @details Relata a fatoração sobre Q sob hipóteses.
 * @param expression Expressão fatorada.
 * @param assumptions Hipóteses da fatoração.
 * @return FrontierReport com a forma fatorada em sucesso ou motivo nomeado de recusa.
 */
FrontierReport factor_report(const Expression& expression, const Assumptions& assumptions) {
  return factor_report_impl(expression, assumptions);
}

/**
 * @details Relata a fatoração sobre Q com hipóteses vazias.
 * @param expression Expressão fatorada.
 * @return Resultado de factor_report(expression, Assumptions{}).
 */
FrontierReport factor_report(const Expression& expression) {
  return factor_report(expression, Assumptions{});
}

/**
 * @details Fatora sobre Q devolvendo fatores, cofator residual e estado.
 * @param expression Expressão fatorada.
 * @param assumptions Hipóteses da fatoração.
 * @return Fatoração parcial; entrada intacta quando não há fatoração.
 */
FactorizationDetails factor_details(const Expression& expression, const Assumptions& assumptions) {
  return factor_details_impl(expression, assumptions);
}

/**
 * @details Fatora sobre Q devolvendo fatores, cofator residual e estado.
 * @param expression Expressão fatorada.
 * @return Resultado de factor_details(expression, Assumptions{}).
 */
FactorizationDetails factor_details(const Expression& expression) {
  return factor_details(expression, Assumptions{});
}

/**
 * @details Fatora sobre Q(i) sob hipóteses.
 * @param expression Expressão fatorada.
 * @param assumptions Hipóteses da fatoração sobre Q.
 * @return Forma fatorada sobre Q(i); não-polínomio devolve factor() (identidade honesta).
 */
Expression factor_complex(const Expression& expression, const Assumptions& assumptions) {
  return factor_complex_impl(expression, assumptions);
}

// Despacho unico por dominio: Q => factor(), Q(i) => factor_complex().
Expression factor_call(const Expression& expression, FactorDomain domain,
                       const Assumptions& assumptions) {
  return domain == FactorDomain::Complex ? factor_complex(expression, assumptions)
                                         : factor(expression, assumptions);
}

/**
 * @details Fatora sobre Q(i) com hipóteses vazias.
 * @param expression Expressão fatorada.
 * @return Resultado de factor_complex(expression, Assumptions{}).
 */
Expression factor_complex(const Expression& expression) {
  return factor_complex(expression, Assumptions{});
}

/**
 * @details Fatora completamente um polinômio sobre Q sob hipóteses.
 * @param expression Expressão fatorada.
 * @param assumptions Hipóteses da fatoração.
 * @return Forma completa sobre Q; delega a factor() sem alargar o domínio para extensões radicais.
 */
Expression factor_complete(const Expression& expression, const Assumptions& assumptions) {
  // Fatoração completa SOBRE Q. GAP documentado: extensões algébricas radicais (ex. x²−2 como
  // (x−√2)(x+√2)) exigiriam construir radicais nos fatores — fora do escopo 3a; devolve-se a
  // forma completa-over-Q, honesta sob as hipóteses dadas à normalização.
  return factor(expression, assumptions);
}

/**
 * @details Fatora completamente um polinômio sobre Q com hipóteses vazias.
 * @param expression Expressão fatorada.
 * @return Resultado de factor_complete(expression, Assumptions{}).
 */
Expression factor_complete(const Expression& expression) {
  return factor_complete(expression, Assumptions{});
}

/**
 * @details Extrai os fatores que não dependem da variável indicada.
 * @param expression Expressão fatorada por termos.
 * @param variable Variável cuja dependência é separada.
 * @return Forma com conteúdo, potência da variável e resto; entrada intacta fora do domínio.
 */
Expression factor_terms(const Expression& expression, const Expression& variable) {
  return factor_terms_impl(expression, variable, Assumptions{});
}

/**
 * @details Lista os fatores de um polinômio sobre Q com multiplicidade, nomeando a recusa.
 * @param expression Expressão fatorada.
 * @return FactorListReport via as fábricas ok/refused/incomplete: sucesso com entradas
 * (failure None, reason nullptr); recusa total com entradas vazias — InvalidArgument
 * "outside_polynomial_domain", InvalidArgument "zero_polynomial_has_no_factors" ou
 * BudgetExhausted com o motivo nomeado de corte de orçamento; parcial de domínio com
 * entradas preservadas e failure Incomplete + motivo real. Único caminho de
 * implementação: factor_list() delega aqui.
 */
FactorListReport factor_list_report(const Expression& expression) {
  // Mesmas rotas pré-normalização de factor_polynomial: A²−B² decomposto
  // recursivamente e exp(k·z) reescrito como exp(z)^k. Sem elas, factor_list
  // via normalize direto devolvia um único fator expandido onde factor()
  // já devolvia os fatores (ex.: (u+cos(u+1))²−1, exp(2(u+1))+2exp(u+1)+1).
  if (const auto decomp = diff_squares_decompose(expression)) {
    if (!expr_equal(decomp->base, decomp->other)) {
      const FactorListReport minus = factor_list_report(decomp->minus);
      const FactorListReport plus = factor_list_report(decomp->plus);
      if (minus.failure == FailureKind::None && plus.failure == FailureKind::None) {
        std::vector<FactorEntry> merged;
        for (const FactorEntry& entry : minus.entries) merged.push_back(entry);
        for (const FactorEntry& entry : plus.entries) {
          bool seen = false;
          for (FactorEntry& existing : merged)
            if (expr_equal(existing.base, entry.base)) {
              existing.exponent += entry.exponent;
              seen = true;
              break;
            }
          if (!seen) merged.push_back(entry);
        }
        return FactorListReport::ok(std::move(merged));
      }
      // Lado recusado: cai no caminho de normalize abaixo (ausência honesta).
    }
  }
  const auto normalized = ef::normalize(exp_integer_power_form(expression), Assumptions{});
  if (!normalized) {   // fora do domínio polinomial (nulo, x^x, 1/x, ...)
    return FactorListReport::refused(FailureKind::InvalidArgument, FailureDetail::OutsidePolynomialDomain);
  }
  if (canon_is_zero(normalized->poly)) {
    // [D-06] Decisão explícita: zero é RECUSA nomeada, não sucesso-vazio. A lista vazia não
    // representa 0 (o produto vazio vale 1); factor_list() preserva o vetor vazio via
    // delegação, mas o report distingue zero de polinômio não nulo fatorado.
    return FactorListReport::refused(FailureKind::InvalidArgument, FailureDetail::ZeroPolynomialHasNoFactors);
  }
  CanonBudget budget{ef::kDefaultBudget};
  const ef::FactorOutcome outcome = ef::factorize_outcome(normalized->poly, budget);
  if (!outcome.result) {   // corte de orçamento (COR-02): nunca publicar parcial
    return FactorListReport::refused(
        FailureKind::BudgetExhausted,
        outcome.reason != FailureDetail::None ? outcome.reason : FailureDetail::ScanInterruptedByBudget);
  }
  std::vector<FactorEntry> entries;
  if (!(outcome.result->content == Rational(static_cast<long long>(1))))
    entries.push_back({content_expression(outcome.result->content), 1});
  for (const auto& piece : outcome.result->pieces) {
    const auto base = ef::rebuild(piece.poly, normalized->atoms);
    if (!base || *base == number(1)) continue;
    entries.push_back({*base, piece.exponent});
  }
  if (!outcome.complete)
    // Parcial de domínio: factorize_outcome publicou a forma remanescente como
    // irredutível — as entradas são exatamente as do factor_list() legado (bit-a-bit),
    // mas a completude não estabelecida agora viaja como Incomplete + motivo real,
    // em vez de ser mascarada como sucesso.
    return FactorListReport::incomplete(std::move(entries), outcome.reason);
  return FactorListReport::ok(std::move(entries));
}

/**
 * @details Lista os fatores de um polinômio sobre Q com multiplicidade.
 * @param expression Expressão fatorada.
 * @return FactorEntry por fator com multiplicidade; vetor vazio para entrada zero ou não polinomial.
 * @note Delegação pura a factor_list_report(): comportamento bit-idêntico ao pré-D-06.
 */
std::vector<FactorEntry> factor_list(const Expression& expression) {
  return factor_list_report(expression).entries;
}

/**
 * @details Separa o conteúdo de Gauss de um polinômio e sua parte primitiva.
 * @param expression Expressão separada.
 * @return FactorTermsResult com conteúdo positivo e parte primitiva; campos nulos fora do domínio.
 */
FactorTermsResult factor_content_and_primitive(const Expression& expression) {
  FactorTermsResult result;   // ausências explícitas por padrão
  const auto normalized = ef::normalize(expression, Assumptions{});
  if (!normalized || canon_is_zero(normalized->poly)) return result;
  // Divisão sem convenção de sinal: conteúdo positivo de Gauss; o sinal vive na parte primitiva.
  const Rational content = ef::content_of(normalized->poly);
  result.content = content_expression(content);
  const auto primitive = ef::rebuild(ef::scale_poly(normalized->poly, ef::reciprocal(content)),
                                     normalized->atoms);
  result.primitive_part = primitive.value_or(Expression());
  if (!primitive) result = FactorTermsResult{};
  return result;
}

/**
 * @details Divide `dividend` por `divisor` em `variable` e fatora o quociente.
 * @param dividend Dividendo.
 * @param divisor Divisor.
 * @param variable Átomo univariado da divisão (Symbol ou Fn: cos(u+1) é átomo
 * para o canon, ao contrário do gate de has_elementary_fn de polynomial_quotient).
 * @return Fatoração do quociente e resto; campos nulos fora do domínio
 * (não-univariado em `variable`, divisor zero ou líder não racional).
 */
FactorWithRemainderResult factor_with_remainder(const Expression& dividend,
                                                const Expression& divisor,
                                                const Expression& variable) {
  FactorWithRemainderResult result;   // ausências explícitas por padrão
  if (dividend.is_null() || divisor.is_null() || variable.is_null()) return result;
  // `variable` deve normalizar a um átomo puro de expoente 1 e coeficiente 1.
  const auto var_norm = ef::normalize(variable, Assumptions{});
  if (!var_norm || var_norm->poly.size() != 1) return result;
  const auto& var_entry = *var_norm->poly.begin();
  if (var_entry.first.size() != 1 || var_entry.first.front().second != 1 ||
      var_entry.second != Rational(static_cast<long long>(1)))
    return result;
  const AtomId atom = var_entry.first.front().first;
  const auto num_norm = ef::normalize(dividend, Assumptions{});
  const auto den_norm = ef::normalize(divisor, Assumptions{});
  if (!num_norm || !den_norm || canon_is_zero(den_norm->poly)) return result;
  // Projeção densa sobre o átomo: qualquer monômio com outro átomo ou com
  // expoente fora de `atom` é fora do domínio univariado (ausência honesta).
  const auto project = [&atom](const CanonPoly& poly) -> std::optional<std::vector<Rational>> {
    std::vector<Rational> dense;
    for (const auto& [mono, coeff] : poly) {
      std::size_t degree = 0;
      if (!mono.empty()) {
        if (mono.size() != 1 || mono.front().first != atom) return std::nullopt;
        degree = mono.front().second;
      }
      if (dense.size() <= degree) dense.resize(degree + 1, Rational(static_cast<long long>(0)));
      dense[degree] = coeff;
    }
    while (!dense.empty() && dense.back().is_zero()) dense.pop_back();
    return dense;
  };
  const auto num_dense = project(num_norm->poly);
  const auto den_dense = project(den_norm->poly);
  if (!num_dense || !den_dense || den_dense->empty()) return result;   // divisor zero já barrado
  // Divisão longa densa (coeficientes ascendentes), líder do divisor racional.
  std::vector<Rational> rem = *num_dense;
  std::vector<Rational> quot(rem.empty() || rem.size() < den_dense->size()
                                 ? std::size_t{0}
                                 : rem.size() - den_dense->size() + 1,
                             Rational(static_cast<long long>(0)));
  while (!rem.empty() && rem.size() >= den_dense->size()) {
    const std::size_t k = rem.size() - den_dense->size();
    const auto step = canon_rat_div(rem.back(), den_dense->back());
    if (!step) return result;
    if (k >= quot.size()) quot.resize(k + 1, Rational(static_cast<long long>(0)));
    quot[k] = *step;
    for (std::size_t j = 0; j < den_dense->size(); ++j)
      rem[k + j] = canon_rat_sub(rem[k + j], canon_rat_mul(*step, (*den_dense)[j]));
    while (!rem.empty() && rem.back().is_zero()) rem.pop_back();
  }
  // Registro de átomos unido (dividend ∪ divisor) para reconstruir quociente/resto.
  CanonAtoms atoms = num_norm->atoms;
  for (const auto& [key, expr] : den_norm->atoms)
    if (!atoms.contains(key)) atoms.insert(std::pair<AtomId, Expression>(key, expr));
  const auto render = [&atom, &atoms](const std::vector<Rational>& dense)
      -> std::optional<Expression> {
    CanonPoly poly;
    for (std::size_t degree = 0; degree < dense.size(); ++degree) {
      if (dense[degree].is_zero()) continue;
      MonoKey mono;
      if (degree > 0) mono.emplace_back(atom, static_cast<std::uint32_t>(degree));
      poly.emplace(mono, dense[degree]);
    }
    return ef::rebuild(poly, atoms);
  };
  const auto quotient_expr = render(quot);
  const auto remainder_expr = render(rem);
  if (!quotient_expr || !remainder_expr) return result;
  result.factorization = factor(*quotient_expr);
  result.remainder = *remainder_expr;
  return result;
}

}  // namespace symmath
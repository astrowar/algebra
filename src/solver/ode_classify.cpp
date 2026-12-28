// Classificacao de EDO por EQUACAO (migrada do adaptador: classify_deq_equation +
// helpers de monomio/Leibniz — P0/ode). Ver include/symmath/solver/ode_exact.hpp.
//
// Escopo: formas lineares ligadas por sintaxe (direct, constcoef, Cauchy-Euler,
// Hermite, Airy/SpecialODE, Airy parametrico, ParametricCoefficients, FirstOrderLinear)
// mais, como FALLBACK quando a coleta linear falha, primeira ordem estruturada:
// separavel (f(x)*g(y)), linear por slope (y'=a(x)*y+b(x)), Bernoulli
// (y'+P*y=Q*y^n) e homogenea (y'=F(y/x)) por testes provados por canonicalizacao,
// e exata M*dx+N*dy=0 quando dM/dy == dN/dx e provado por derivacao. Nada aqui
// publica familia: so rotula com OdeSpec pronto; a prova de residuo da lib decide.
//
// Convenções de publicacao absorvidas pela lib (antes free_side_of/deq_nonzero_or_null
// no adaptador): o spec devolvido ja esta PRONTO para ode_solve_exact — o lado livre
// da equacao (soma + free_part = 0) entra NEGADO (fx/qx), e nas classes homogeneas
// (constcoef/Euler/Hermite/Special/parametric) um qx nulo-de-fato vira AUSENCIA
// (Expression nula), nunca number(0). FirstOrderLinear NAO faz essa conversao: seu
// qx segue o lado livre negado mesmo quando zero (precedente do adaptador).
// `cond_nonzero` (lider simbolico constante-em-x da rota direct) viaja no resultado
// e o adaptador o injeta em result.conditions como nonzero(...), como antes.
#include "internal/ast_args.hpp"
#include "internal/node_build.hpp"
#include "internal/poly_canon.hpp"  // canon_rat_mul/div: extração de t em potências perfeitas
#include "symmath/solver/ode_exact.hpp"

#include <climits>
#include <vector>

#include "symmath/algebra/expand.hpp"
#include "symmath/algebra/rational.hpp"  // cancel: dobrar (x+1)*(x+1)^(-1) -> 1
#include "symmath/algebra/simplify.hpp"
#include "symmath/algebra/structural.hpp"  // substitute (valor de a_k em x=2)
#include "symmath/calculus/differentiate.hpp"
#include "symmath/core/integer.hpp"
#include "solver/ode_common.hpp"  // residual_zero_basic: prova de zero por canonicalizacao
#include "solver/solve_detail.hpp"  // solver_detail::univariate_coeffs: forcante polinomial da fatia Euler não-homogênea

namespace symmath {

const char* ode_classification_reason_name(OdeClassificationReason reason) {
  switch (reason) {
    case OdeClassificationReason::Direct: return "direct";
    case OdeClassificationReason::ConstantCoefficients: return "constcoef";
    case OdeClassificationReason::CauchyEuler: return "cauchy-euler";
    case OdeClassificationReason::HermiteEigenfunction: return "hermite-eigenfunction";
    case OdeClassificationReason::SpecialODE: return "special-ode";
    case OdeClassificationReason::AiryParametric: return "airy-parametric";
    case OdeClassificationReason::ParametricCoefficients: return "parametric-coefficients";
    case OdeClassificationReason::FirstOrderLinear: return "linear";
    case OdeClassificationReason::Separable: return "separable";
    case OdeClassificationReason::HomogeneousFirstOrder: return "homogeneous";
    case OdeClassificationReason::Bernoulli: return "bernoulli";
    case OdeClassificationReason::ExactDifferential: return "exact";
    case OdeClassificationReason::NonconstantFactorUnderDerivative:
      return "nonconstant_factor_under_derivative";
    case OdeClassificationReason::NoDerivativeTerms: return "no_derivative_terms";
    case OdeClassificationReason::NonlinearDependentTerm: return "nonlinear_dependent_term";
    case OdeClassificationReason::OrderOrTermUnsupported: return "order_or_term_unsupported";
    case OdeClassificationReason::CoefficientUnsupportedForm: return "coefficient_unsupported_form";
  }
  return "?";
}

namespace {

struct OdeClassifyTerm {
  bool is_derivative = false;   /* false => o proprio y (grau 0 da familia) */
  long long order = 0;
  Expression coefficient;
};

// ode_classify_contains_symbol: versão única mentions_symbol() em internal/ast_args.hpp.

/**
 * @details Constrói o lado livre negado tal como as classes de EDO o consomem, expandindo o produto por −1 e tratando entrada nula como zero.
 * @param free_part parcela livre de eq, onde eq é a parte com dependente mais a parcela livre igual a zero
 * @return negativo expandido da parcela livre.
 */
Expression ode_classify_negated_free_side(const Expression& free_part) {
  if (free_part.is_null()) return number(0);
  return expand(make_mul({number(-1), free_part}));
}

/**
 * @details Converte zero normalizado em ausência declarada, devolvendo expressão nula em vez de number(0) para que a especificação distinga homogênea de não homogênea.
 * @param value valor a normalizar
 * @return expressão nula quando o valor é zero; o próprio valor caso contrário.
 */
Expression ode_classify_nonzero_or_null(const Expression& value) {
  if (value.is_null()) return Expression();
  const auto rat = expand(value).try_rational();
  if (rat && rat->is_zero()) return Expression();
  return value;
}

/**
 * @details Expande uma expressão, preservando entrada nula como nula.
 * @param e expressão a expandir
 * @return expansão de e, ou nulo quando e é nulo.
 */
Expression ode_classify_fold(const Expression& e) {
  return e.is_null() ? Expression() : expand(e);
}

/**
 * @details Soma duas expressões tratando entrada nula como ausência do termo, expandindo o resultado.
 * @param a primeiro termo
 * @param b segundo termo
 * @return soma expandida, ou o único termo presente quando um deles é nulo.
 */
Expression ode_classify_add(const Expression& a, const Expression& b) {
  if (a.is_null()) return b;
  if (b.is_null()) return a;
  return ode_classify_fold(make_add({a, b}));
}

/**
 * @details Indica se uma expressão é exatamente o símbolo dependente dado, por identidade de símbolo.
 * @param e expressão a testar
 * @param dependent símbolo dependente
 * @return true somente para o símbolo dependente.
 */
bool ode_classify_is_symbol_dependent(const Expression& e, const Expression& dependent) {
  return e.type() == identity_of(AtomicNodeType::Symbol) && dependent.type() == identity_of(AtomicNodeType::Symbol) &&
         e.symbol_identity() == dependent.symbol_identity();
}

/**
 * @details Achata recursivamente produtos aninhados em uma lista de fatores, por associação.
 * @param node nó a achatar
 * @return fatores do produto; lista unitária para nó que não é produto; vazio para nulo.
 */
std::vector<Expression> ode_classify_collect_mul_factors(const Expression& node) {
  if (node.is_null()) return {};
  if (node.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> out;
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
      auto sub = ode_classify_collect_mul_factors(ast_arg_at(node, ast_arg_i));
      out.insert(out.end(), sub.begin(), sub.end());
    }
    return out;
  }
  return {node};
}

/**
 * @details Reconhece estruturalmente um monômio c·y^m, incluindo cadeias de derivadas aninhadas e coeficientes dobrados nas bases, com modo estrito que exige coeficiente constante sob derivadas.
 * @param node nó a reconhecer
 * @param dependent símbolo dependente
 * @param variable variável independente
 * @param constants_only se coeficientes sob derivadas devem ser constantes na independente
 * @return par (coeficiente, ordem total), ou nullopt para base não monômial, ordem negativa ou overflow.
 */
std::optional<std::pair<Expression, long long>> ode_classify_monomial(
    const Expression& node, const Expression& dependent, const Expression& variable,
    bool constants_only) {
  if (node.is_null()) return std::nullopt;
  if (!mentions_symbol(node, dependent)) {
    if (constants_only && mentions_symbol(node, variable)) return std::nullopt;
    return std::make_pair(node, 0);
  }
  if (node.type() == identity_of(AtomicNodeType::Symbol)) { /* == dependente */
    return std::make_pair(number(1), 0);
  }
  if (is_derivative(node)) {
    if (ast_arg_count(node) != 2u) return std::nullopt;
    const Expression orders = ast_arg_at(node, 1);
    if (!is_list(orders) || ast_arg_count(orders) == 0) return std::nullopt;
    const auto k = ast_arg_at(orders, 0).try_rational();
    if (!k || !k->is_integer() || !k->numerator().fits_long_long()) return std::nullopt;
    const long long kk = k->numerator().to_long_long();
    if (kk < 0) return std::nullopt;
    const auto head = ode_classify_monomial(ast_arg_at(node, 0), dependent, variable, constants_only);
    if (!head) return std::nullopt;
    if (head->second > LLONG_MAX - kk) return std::nullopt; /* overflow adversarial ⇒ recusa nomeada */
    return std::make_pair(head->first, head->second + kk);
  }
  if (node.type() == identity_of(AlgebraicNodeType::Mul)) {
    const auto factors = ode_classify_collect_mul_factors(node);
    Expression acc;
    long long total = 0;
    int cores = 0;
    for (const Expression& factor : factors) {
      const auto part = ode_classify_monomial(factor, dependent, variable, constants_only);
      if (!part) return std::nullopt;
      const Expression& fc = part->first;
      const long long fo = part->second;
      const bool touches = fo > 0 ||
                           (factor.type() == identity_of(AtomicNodeType::Symbol) &&
                            factor.symbol_identity() == dependent.symbol_identity());
      if (touches) ++cores;
      total += fo;
      if (!fc.is_null()) acc = acc.is_null() ? fc : ode_classify_fold(make_mul({acc, fc}));
    }
    if (cores != 1) return std::nullopt; /* y², sin(y)·y'…: não-monomial em y ⇒ recusa */
    return std::make_pair(acc.is_null() ? number(1) : acc, total);
  }
  return std::nullopt;
}

/**
 * @details Reconhece um termo derivado cujo nó topo é uma derivada e cuja base é reconhecida em modo estrito.
 * @param term termo a reconhecer
 * @param dependent símbolo dependente
 * @param variable variável independente
 * @return par (coeficiente, ordem), ou nullopt quando o topo não é derivada ou a base não fecha no modo estrito.
 */
std::optional<std::pair<Expression, long long>> ode_classify_derivative_term(
    const Expression& term, const Expression& dependent, const Expression& variable) {
  if (!is_derivative(term)) return std::nullopt;
  return ode_classify_monomial(term, dependent, variable, true);
}

/* [DECL-FIRST/cadeia] CONSTRUÇÃO formal de d^extra/dx^extra sobre expressões compostas. */

/**
 * @details Calcula o coeficiente binomial C(n, k) por recorrência multiplicativa exata, para n até 64.
 * @param n inteiro maior ou igual a zero
 * @param k índice do coeficiente
 * @return C(n, k); zero quando k está fora de [0, n].
 */
long long ode_classify_binomial_small(long long n, long long k) {
  /* C(n,k) por recorrência multiplicativa exata (cada prefixo divide inteiro); n ≤ 64 garantido
   * pelo chamador — sem overflow medida (C(64,32) < 2^63). */
  if (k < 0 || k > n) return 0;
  long long r = 1;
  for (long long i = 1; i <= k; ++i) {
    r = r * (n - k + i) / i;
  }
  return r;
}

/**
 * @details Expande a derivada de ordem k de uma base pela regra de Leibniz generalizada, decompondo-a em fatores suaves livres da dependente vezes a cadeia de derivação.
 * @param base base da derivada
 * @param k ordem da derivada
 * @param dependent símbolo dependente
 * @param variable variável de diferenciação
 * @return expansão como soma de termos binomiais, ou nullopt quando não há decomposição legítima.
 */
std::optional<Expression> ode_classify_expand_from_base(const Expression& base, long long k,
                                                       const Expression& dependent,
                                                       const Expression& variable) {
  const auto factors = ode_classify_collect_mul_factors(base);
  Expression core;
  std::vector<Expression> smooth;
  for (const Expression& f : factors) {
    if (mentions_symbol(f, dependent)) {
      if (!core.is_null()) return std::nullopt; /* dois núcleos: fora do desenho */
      core = f;
    } else {
      smooth.push_back(f);
    }
  }
  if (core.is_null()) return std::nullopt;
  /* Peel da cadeia: cur desce até o símbolo dependente; ordens somam (m = altura do núcleo,
   * possivelmente 0 quando o núcleo É o próprio símbolo). */
  Expression cur = core;
  long long m = 0;
  while (is_derivative(cur)) {
    if (ast_arg_count(cur) != 2u || !is_list(ast_arg_at(cur, 1)) ||
        ast_arg_count(ast_arg_at(cur, 1)) == 0)
      return std::nullopt;
    const auto ki = ast_arg_at(ast_arg_at(cur, 1), 0).try_rational();
    if (!ki || !ki->is_integer() || !ki->numerator().fits_long_long()) return std::nullopt;
    const long long vi = ki->numerator().to_long_long();
    if (vi < 0 || m > LLONG_MAX - vi) return std::nullopt;
    m += vi;
    cur = ast_arg_at(cur, 0);
  }
  if (!(cur.type() == identity_of(AtomicNodeType::Symbol) &&
        cur.symbol_identity() == dependent.symbol_identity())) {
    return std::nullopt; /* núcleo não cala no símbolo dependente (sin(y), y²…) */
  }
  Expression c;
  for (const Expression& f : smooth) {
    c = c.is_null() ? f : ode_classify_fold(make_mul({c, f}));
  }
  if (c.is_null()) c = number(1);
  /* Leibniz: Σ_j C(k,j)·(d^j c)·y^(m+k−j); cada d^j pela face pública differentiate. */
  std::vector<Expression> terms;
  for (long long j = 0; j <= k; ++j) {
    Expression dc = c;
    for (long long t = 0; t < j; ++t) {
      dc = full_simplify(differentiate(dc, variable));
      if (dc.is_null()) return std::nullopt; /* ausência tipada: aborta e mantém a recusa antiga */
    }
    const long long binom = ode_classify_binomial_small(k, j);
    Expression ypart = derivative_term(cur, {m + k - j}); /* ordem 0 cai no próprio cur */
    terms.push_back(ode_classify_fold(make_mul({number(binom), dc, ypart})));
  }
  return ode_classify_fold(make_add(terms));
}

/**
 * @details Tenta expandir um único nó de derivada que falha no modo estrito, distribuindo pela linearidade quando a base é soma e por Leibniz quando é produto.
 * @param node nó de derivada a expandir
 * @param dependent símbolo dependente
 * @param variable variável de diferenciação
 * @return expansão do nó, ou nullopt quando a ordem está fora de [1, 64] ou não há decomposição legítima.
 */
std::optional<Expression> ode_classify_expand_deriv_node(const Expression& node,
                                                        const Expression& dependent,
                                                        const Expression& variable) {
  if (!is_derivative(node)) return std::nullopt;
  if (ast_arg_count(node) != 2u) return std::nullopt;
  const Expression orders = ast_arg_at(node, 1);
  if (!is_list(orders) || ast_arg_count(orders) == 0) return std::nullopt;
  const auto ko = ast_arg_at(orders, 0).try_rational();
  if (!ko || !ko->is_integer() || !ko->numerator().fits_long_long()) return std::nullopt;
  const long long k = ko->numerator().to_long_long();
  if (k < 1 || k > 64) return std::nullopt;
  /* Gate cirúrgico: nó que JÁ classifica limpo nunca é tocado (goldens byte-a-byte por construção). */
  if (ode_classify_monomial(node, dependent, variable, true)) return std::nullopt;
  const Expression base = ast_arg_at(node, 0);
  if (base.type() == identity_of(AlgebraicNodeType::Add)) {
    /* distributividade: cada parcela expansível individualmente; qualquer uma irrecuperável
     * aborta tudo (ausência ≠ meio-caminho publicado). */
    std::vector<Expression> pieces;
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(base); ++ast_arg_i) {
      const auto p = ode_classify_expand_from_base(ast_arg_at(base, ast_arg_i), k, dependent, variable);
      if (!p) return std::nullopt;
      pieces.push_back(*p);
    }
    return ode_classify_fold(make_add(pieces));
  }
  return ode_classify_expand_from_base(base, k, dependent, variable);
}

/**
 * @details Percorre uma árvore reescrevendo de baixo para cima os nós de derivada expansíveis dentro de somas e produtos, deixando formas fora disso intactas.
 * @param in árvore a percorrer
 * @param dependent símbolo dependente
 * @param variable variável independente
 * @return árvore reescrita e flag indicando se alguma expansão ocorreu.
 */
std::pair<Expression, bool> ode_classify_preexpand_tree(const Expression& in,
                                                       const Expression& dependent,
                                                       const Expression& variable) {
  if (in.is_null()) return std::make_pair(in, false);
  switch (in.type().family) {
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(in.type().subtype)) {
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::Mul: {
          bool changed = false;
          std::vector<Expression> kids;
          for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(in); ++ast_arg_i) {
            const auto [c, kid_changed] =
                ode_classify_preexpand_tree(ast_arg_at(in, ast_arg_i), dependent, variable);
            changed = changed || kid_changed;
            kids.push_back(c);
          }
          return std::make_pair((in.type() == identity_of(AlgebraicNodeType::Add)) ? make_add(kids)
                                                                                   : make_mul(kids),
                                changed);
        }
        case AlgebraicNodeType::Pow:
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(in.type().subtype)) {
        case CalculusNodeType::Derivative: {
          /* BOTTOM-UP primeiro: filhos são processados ANTES da tentativa de expansão deste nó —
           * medido no triplamente-aninhado: o filho interno expandido vira SOMA no base do externo,
           * que então distribui pela linearidade (ode_classify_expand_deriv_node, ramo Add). */
          if (ast_arg_count(in) != 2u || !is_list(ast_arg_at(in, 1)))
            return std::make_pair(in, false);
          const auto [head, head_changed] =
              ode_classify_preexpand_tree(ast_arg_at(in, 0), dependent, variable);
          bool changed = head_changed;
          std::vector<long long> orders;
          const Expression order_list = ast_arg_at(in, 1);
          for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(order_list); ++ast_arg_i) {
            const Expression o = ast_arg_at(order_list, ast_arg_i);
            const auto q = o.try_rational();
            if (!q || !q->is_integer() || !q->numerator().fits_long_long())
              return std::make_pair(in, changed);
            orders.push_back(q->numerator().to_long_long());
          }
          const Expression cand = derivative_term(head, orders);
          if (const auto expanded = ode_classify_expand_deriv_node(cand, dependent, variable))
            return std::make_pair(*expanded, true);
          return std::make_pair(cand, changed);
        }
        case CalculusNodeType::Integral:
        case CalculusNodeType::Limit:
        case CalculusNodeType::Sum:
        case CalculusNodeType::Product:
        case CalculusNodeType::Series:
        case CalculusNodeType::Count: break;
      }
      break;
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(in.type().subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Approximate: return std::make_pair(in, false);
        case NumericNodeType::Complex:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
    case NodeFamily::Functional:
    case NodeFamily::Evaluation:
    case NodeFamily::Structural:
    case NodeFamily::LinearAlgebra:
    case NodeFamily::Logic:
    case NodeFamily::Quantum:
    case NodeFamily::Count: break;
  }
  return std::make_pair(in, false);
}

/**
 * @details Indica se uma árvore contém ilhas do mundo aproximado ou estendido (nós Numeric ou Extended).
 * @param node árvore a inspecionar
 * @return true quando há nó Numeric ou Extended em qualquer profundidade.
 */
bool ode_classify_contains_approximation(const Expression& node) {
  if (!node) return false;
  if (node.type() == identity_of(NumericNodeType::Approximate) || node.type() == identity_of(NumericNodeType::Extended)) return true;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
    if (ode_classify_contains_approximation(ast_arg_at(node, ast_arg_i))) return true;
  }
  return false;
}

/**
 * @details Indica se uma subárvore contém algum nó de derivada.
 * @param e expressão a inspecionar
 * @return true quando há derivada em qualquer profundidade.
 */
bool ode_classify_subtree_has_derivative(const Expression& e) {
  if (e.is_null()) return false;
  if (is_derivative(e)) return true;
  for (std::size_t i = 0; i < ast_arg_count(e); ++i)
    if (ode_classify_subtree_has_derivative(ast_arg_at(e, i))) return true;
  return false;
}

/**
 * @details Indica se dois fatores são recíprocos: A e A⁻¹, ou potências A^k e A^(−k) de expoentes racionais opostos.
 * @param a primeiro fator
 * @param b segundo fator
 * @return true somente para par recíproco.
 */
bool ode_classify_reciprocal_pow_pair(const Expression& a, const Expression& b) {
  auto as_pow = [](const Expression& e, Expression* base, Rational* exp) -> bool {
    if (e.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(e) != 2u) return false;
    const auto r = ast_arg_at(e, 1).try_rational();
    if (!r) return false;
    *base = ast_arg_at(e, 0);
    *exp = *r;
    return true;
  };
  Expression ba;
  Expression bb;
  Rational ea{0};
  Rational eb{0};
  const bool pa = as_pow(a, &ba, &ea);
  const bool pb = as_pow(b, &bb, &eb);
  if (pa && pb)
    return expr_equal(ba, bb) &&
           ea.numerator() * eb.denominator() == -eb.numerator() * ea.denominator();
  if (pa && !pb) return expr_equal(ba, b) && ea == Rational{-1};
  if (pb && !pa) return expr_equal(bb, a) && eb == Rational{-1};
  return false;
}

/**
 * @details Cancela pares recíprocos de uma lista achatada de fatores, sem tocar fatores que contêm derivadas.
 * @param factors fatores achatados
 * @param kept saída com os fatores sobreviventes
 * @return true somente quando pelo menos um par cancelou; kept intacto quando não há cancelamento.
 */
bool ode_classify_mul_pair_cancel(const std::vector<Expression>& factors,
                                  std::vector<Expression>* kept) {
  std::vector<bool> drop(factors.size(), false);
  bool any = false;
  for (std::size_t i = 0; i < factors.size(); ++i) {
    if (drop[i] || ode_classify_subtree_has_derivative(factors[i])) continue;
    for (std::size_t j = i + 1; j < factors.size(); ++j) {
      if (drop[j] || ode_classify_subtree_has_derivative(factors[j])) continue;
      if (ode_classify_reciprocal_pow_pair(factors[i], factors[j])) {
        drop[i] = drop[j] = true;
        any = true;
        break;
      }
    }
  }
  if (!any) return false;
  kept->clear();
  for (std::size_t i = 0; i < factors.size(); ++i)
    if (!drop[i]) kept->push_back(factors[i]);
  return true;
}

/**
 * @details Dobra disfarces algébricos de subexpressões livres da dependente — simplificação, cancelamento e pares recíprocos — sem tocar nós de derivada nem topos que mencionam a dependente.
 * @param e expressão a dobrar
 * @param dependent símbolo dependente
 * @return expressão com disfarces livres dobrados.
 */
Expression ode_classify_fold_disguises(const Expression& e, const Expression& dependent) {
  if (e.is_null() || is_derivative(e)) return e;  /* D: pré-expansão já tratou; não tocar */
  if (ast_arg_count(e) == 0) return e;            /* Symbol/número: folha */
  std::vector<Expression> rebuilt;
  for (std::size_t i = 0; i < ast_arg_count(e); ++i)
    rebuilt.push_back(ode_classify_fold_disguises(ast_arg_at(e, i), dependent));
  if (e.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> flat;
    for (const Expression& child : rebuilt) {
      if (child.type() == identity_of(AlgebraicNodeType::Mul)) {
        for (std::size_t j = 0; j < ast_arg_count(child); ++j) flat.push_back(ast_arg_at(child, j));
      } else {
        flat.push_back(child);
      }
    }
    std::vector<Expression> kept;
    if (ode_classify_mul_pair_cancel(flat, &kept)) {
      if (kept.empty()) return number(1);
      if (kept.size() == 1u) return kept.front();
      return make_mul(kept);
    }
    rebuilt = flat;
  }
  Expression node;
  switch (e.type().family) {
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(e.type().subtype)) {
        case AlgebraicNodeType::Add: node = make_add(rebuilt); break;
        case AlgebraicNodeType::Mul: node = make_mul(rebuilt); break;
        case AlgebraicNodeType::Pow:
          if (rebuilt.size() != 2u) return e;
          node = make_pow(rebuilt[0], rebuilt[1]);
          break;
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(e.type().subtype)) {
        case FunctionalNodeType::Fn:
          if (is_custom_function(e)) return custom_function(custom_function_name(e), rebuilt);
          node = make_fn(e.fn_kind(), rebuilt);
          break;
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(e.type().subtype)) {
        case StructuralNodeType::List: node = list(rebuilt); break;
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(e.type().subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Approximate: return e;  /* formas fora do vocabulário algébrico: intactas */
        case NumericNodeType::Complex:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
    case NodeFamily::Evaluation:
    case NodeFamily::Calculus:
    case NodeFamily::LinearAlgebra:
    case NodeFamily::Logic:
    case NodeFamily::Quantum:
    case NodeFamily::Count: break;
  }
  if (node.is_null()) return Expression(rebuild_node(e, rebuilt, "ode_classify_fold_disguises"));  /* tipo fora do vocabulário: reconstruir com filhos dobrados, nunca propagar nulo */
  if (mentions_symbol(node, dependent) || ode_classify_subtree_has_derivative(node))
    return node;  /* topo não dobra; filhos livres já dobraram individualmente */
  const Expression folded = cancel(full_simplify(node));
  return folded.is_null() ? node : folded;
}

/**
 * @details Distribui produtos sobre somas por identidade algébrica, sem tocar dentro de nós de derivada.
 * @param e expressão a distribuir
 * @return expressão distribuída; potências de soma não são expandidas.
 */
Expression ode_classify_distribute(const Expression& e) {
  if (e.is_null() || is_derivative(e)) return e;
  if (e.type() == identity_of(AlgebraicNodeType::Add)) {
    std::vector<Expression> kids;
    for (std::size_t i = 0; i < ast_arg_count(e); ++i)
      kids.push_back(ode_classify_distribute(ast_arg_at(e, i)));
    return make_add(kids);
  }
  if (e.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors;
    for (std::size_t i = 0; i < ast_arg_count(e); ++i) {
      const Expression d = ode_classify_distribute(ast_arg_at(e, i));
      if (d.type() == identity_of(AlgebraicNodeType::Mul)) {
        for (std::size_t j = 0; j < ast_arg_count(d); ++j) factors.push_back(ast_arg_at(d, j));
      } else {
        factors.push_back(d);
      }
    }
    for (std::size_t idx = 0; idx < factors.size(); ++idx) {
      if (factors[idx].type() != identity_of(AlgebraicNodeType::Add)) continue;
      std::vector<Expression> out_terms;
      for (std::size_t s = 0; s < ast_arg_count(factors[idx]); ++s) {
        std::vector<Expression> new_factors;
        for (std::size_t j = 0; j < factors.size(); ++j)
          if (j != idx) new_factors.push_back(factors[j]);
        new_factors.push_back(ast_arg_at(factors[idx], s));
        const Expression term = new_factors.size() == 1u ? new_factors.front()
                                                         : make_mul(new_factors);
        /* Recursão: um produto com DOIS fatores Add (h(x)·(Σ termos)) precisa
         * distribuir o segundo fator também — sem isto o termo residual ainda
         * carrega um Add com derivadas e a coleta o descarta (no_derivative_terms
         * medido em h=x^2+1 / (x+1)/(x-1) raw). Cada expansão reduz o número
         * de fatores Add do produto, logo a recursão termina. */
        out_terms.push_back(ode_classify_distribute(term));
      }
      return make_add(out_terms);
    }
    return make_mul(factors);
  }
  if (ast_arg_count(e) == 0) return e;
  std::vector<Expression> args;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(e); ++i) {
    const Expression d = ode_classify_distribute(ast_arg_at(e, i));
    changed = changed || !expr_equal(d, ast_arg_at(e, i));
    args.push_back(d);
  }
  if (!changed) return e;
  switch (e.type().family) {
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(e.type().subtype)) {
        case AlgebraicNodeType::Pow: return make_pow(args[0], args[1]);
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::Mul:
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(e.type().subtype)) {
        case FunctionalNodeType::Fn:
          if (is_custom_function(e)) return custom_function(custom_function_name(e), args);
          return make_fn(e.fn_kind(), args);
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(e.type().subtype)) {
        case StructuralNodeType::List: return list(args);
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(e.type().subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Approximate: return e;
        case NumericNodeType::Complex:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
    case NodeFamily::Evaluation:
    case NodeFamily::Calculus:
    case NodeFamily::LinearAlgebra:
    case NodeFamily::Logic:
    case NodeFamily::Quantum:
    case NodeFamily::Count: break;
  }
  return e;  /* tipo fora do vocabulário: preservar (nunca retornar valor indeterminado) */
}

}  // namespace

/* Classificação das classes ligadas por sintaxe. NÃO é detecção universal: fora daqui devolve
 * ok=false com motivo tipado (OdeClassificationReason), em vez de chutar classe e publicar família errada.
 * 'variable' é a independente da Equação: entra só para a detecção Cauchy-Euler (coeficientes a_k·x^k). */
struct OdeTermCollection {
  std::vector<OdeClassifyTerm> terms;
  Expression free_part;
  bool unrecognized = false;
  bool product_rule_gap = false;
};

/**
 * @details Coleta os termos de uma equação de EDO: pré-expande derivadas pela regra do produto, dobra disfarces livres, distribui e registra derivados, dependente e parcela livre, podando termos de coeficiente zero.
 * @param eq equação como soma igual a zero
 * @param dependent símbolo dependente
 * @param variable variável independente
 * @return coleta de termos com sinalizadores de forma não reconhecida e de lacuna da regra do produto.
 */
OdeTermCollection collect_ode_terms(const Expression& eq, const Expression& dependent,
                                    const Expression& variable) {
  OdeTermCollection collection;
  /* [DSOLVE/PRE-EXPANSAO] regra do produto sob D ANTES de classificar (lote 188–190 do dono):
   * 'D(D(y,x)*x,x)' vira x·y''+y' structuralmente; o que NÃO expande segue na recusa antiga —
   * equações já limpas são reescritas IDENTICAS por construção (goldens byte-a-byte).
   * Depois: fold de disfarces livres da dependente (cos(0*x)->1,
   * (x+1)/(x+cos(0*x))->1) ANTES da distribuição Mul-sobre-Add (lado direito com
   * soma): distribuir primeiro quebraria o fator (x+1) em x+1 e o par recíproco
   * (x+1)*(x+1)^(-1) nunca se cancelaria. */
  const Expression eq_norm = ode_classify_distribute(ode_classify_fold_disguises(
      ode_classify_preexpand_tree(eq, dependent, variable).first, dependent));
    std::vector<Expression> stack;
    std::vector<Expression> flat;
    stack.push_back(eq_norm.is_null() ? eq : eq_norm);
    while (!stack.empty()) {
      const Expression node = stack.back();
      stack.pop_back();
      if (node.is_null()) continue;
      if (node.type() == identity_of(AlgebraicNodeType::Add)) {
        for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i)
          stack.push_back(ast_arg_at(node, ast_arg_i));
        continue;
      }
      flat.push_back(node);
    }

  
  
  
    collection.product_rule_gap = false; /* termo derivado com fator NÃO-constante sob D: recusa nomeada própria */

    for (const Expression& term : flat) {
      if (const auto part = ode_classify_derivative_term(term, dependent, variable)) {
        collection.terms.push_back(OdeClassifyTerm{true, part->second,
                                        part->first.is_null() ? number(1) : part->first});
        continue;
      }
      if (ode_classify_is_symbol_dependent(term, dependent)) {
        collection.terms.push_back(OdeClassifyTerm{false, -1, number(1)});
        continue;
      }
      if (term.type() == identity_of(AlgebraicNodeType::Mul)) {
        const auto factors = ode_classify_collect_mul_factors(term);
        Expression coefficient;
        bool kind_set = false;
        long long factor_order = 0;
        bool factor_is_y = false;
        bool factor_ok = true;
        Expression deriv_coeff; /* coeficiente que viajava DENTRO do fator derivado (lote 180–185) */
        for (const Expression& factor : factors) {
          if (const auto part = ode_classify_derivative_term(factor, dependent, variable)) {
            if (kind_set) { factor_ok = false; break; }
            kind_set = true; factor_order = part->second; factor_is_y = false;
            deriv_coeff = part->first;
            continue;
          }
          if (ode_classify_is_symbol_dependent(factor, dependent)) {
            if (kind_set) { factor_ok = false; break; }
            kind_set = true; factor_order = -1; factor_is_y = true;
            continue;
          }
          if (mentions_symbol(factor, dependent)) { factor_ok = false; break; }
          coefficient = coefficient.is_null() ? factor : ode_classify_fold(make_mul({coefficient, factor}));
        }
        if (factor_ok && kind_set) {
          OdeClassifyTerm t;
          t.is_derivative = !factor_is_y;
          t.order = factor_order;
          t.coefficient = coefficient.is_null() ? number(1) : coefficient;
          /* COEFICIENTE DO FATOR DERIVADO entra no líder: 'D(1.1*y,x)*3' é 3.3·y', não y'.
           * Unidade exata é no-op por construção (goldens das formas sem coef intactas). */
          if (!deriv_coeff.is_null()) {
            const auto rr = full_simplify(deriv_coeff).try_rational();
            const bool unit = rr.has_value() && *rr == Rational{1};
            if (!unit) {
              t.coefficient =
                  t.coefficient.is_null() ? deriv_coeff : ode_classify_fold(make_mul({t.coefficient, deriv_coeff}));
            }
          }
          collection.terms.push_back(t);
          continue;
        }
        if (factor_ok) {                 /* produto sem dependente: parcela livre */
          collection.free_part = ode_classify_add(collection.free_part, term);
          continue;
        }
        collection.unrecognized = true;
        continue;
      }
      if (mentions_symbol(term, dependent)) {
        /* [DSOLVE/D-COEF/RECUSA] distinguindo a CAUSA: um termo derivado que SERIA monômio solto
         * (reconhecido no modo permissivo) mas falha no modo estrito carrega fator NÃO-constante sob D —
         * a regra do produto não está expandida; dizer 'nonlinear' ali seria FALSO (é linear!). */
        if (is_derivative(term) &&
            ode_classify_monomial(term, dependent, variable, false)) {
          collection.product_rule_gap = true;
        }
        collection.unrecognized = true;             /* dependente fora de forma linear reconhecida (sin(y), y^2…) */
        continue;
      }
      collection.free_part = ode_classify_add(collection.free_part, term);
    }

    /* [DSOLVE-FOLD-ZERO/CLASSIFICAÇÃO — item (a) do dono, precedente EDO-2A] Descarte de termos de
     * coeficiente ZERO ANTES da classificação: y''+0·x·y==0 É y''==0 — um termo multiplicado por zero
     * não contribui nada (identidade algébrica; a verificação usa expand+full_simplify com try_rational,
     * aritmética canon existente e o MESMO zero como segunda verdade). Medido antes: os degenerados
     * '+0*x*y', '+0*y' e '+0*x·D(y,x,1)' caíam em <constcoef> publicando o ruído exp(0*x)*C;
     * após a poda chegam à rota <direct> como y''=0 ⇒ C1 + C2*x (a MESMA família já provada de
     * 'dsolve(D(y,x,2)==0,y)', corpus 38/113). Sem termos remanescentes a ausência segue nomeada
     * (no_derivative_terms — equação sem derivada não tem família de y). */
    {
      std::vector<OdeClassifyTerm> kept;
      for (const OdeClassifyTerm& term : collection.terms) {
        const Expression simplified = full_simplify(term.coefficient);
        const auto rat = simplified.try_rational();
        if (rat.has_value() && rat->is_zero()) continue;   // parcela nula: identidade removível
        kept.push_back(term);
      }
      collection.terms.swap(kept);
    }
  return collection;
}

/**
 * @details Decide a classe de uma EDO a partir dos termos coletados, na ordem registrada Direct, ConstantCoefficients, Cauchy-Euler, Hermite/Airy/paramétrico e FirstOrderLinear, com recusas nomeadas para as demais formas.
 * @param out resultado a preencher
 * @param collection termos coletados
 * @param variable variável independente
 */
/* Detector DIRECT: y^(n) = f(x) com um único termo derivado (integração direta).
 * Preferido sobre ConstantCoefficients MEDIDO: 'dsolve(D(y,x,2)==sin(x), y)' pela rota de
 * coeficientes publicava família com termos exp(0*x) e '+x' espúrios, enquanto a integração
 * direta dá −sin(x)+C1·x+C2. */
bool decide_ode_class_direct(OdeClassificationResult& out, const OdeTermCollection& collection,
                            const Expression& variable) {
    /* y^(n) = f(x): um único termo derivado e nenhuma parcela com a dependente. Preferido sobre
     * ConstantCoefficients MEDIDO: 'dsolve(D(y,x,2)==sin(x), y)' pela rota de coeficientes publicava uma
     * família com termos exp(0*x) e '+x' espúrios, enquanto a integração direta dá −sin(x)+C1·x+C2 — a
     * mesma resposta com o ruído que a linha não precisa carregar. */
    if (collection.terms.size() == 1u && collection.terms.front().is_derivative) {
      /* [DSOLVE/DIRECT-LÍDER] Medido no lote 185: a rota integrava fx SEM dividir pelo líder —
       * '2*D(y,x,2)==4' publicava a família de y''=4 (2x²) e 'k*D(y,x,2)+1==0' a de y''=-1 SEM
       * nonzero(k): dois silêncios errados sob [exato]. Correção:
       *  • líder RACIONAL ≠0: divisão exata por racional ≠0 é identidade do corpo (precedente já
       *    citado neste arquivo: "Coeficiente monizado P = c0/a — divisão por racional ≠ 0 é exata"
       *    no detector Hermite); c·y^(n)=f ⟺ y^(n)=f/c, líder 1 segue no-op (goldens intactos);
       *  • líder NÃO-racional (simbólico k…): fora da rota honesta de integração direta — cai nos
       *    detectores seguintes (paramétrico/homogêneo com condição nonzero ou recusa nomeada).
       *    Jamais descartar o coeficiente em silêncio. */
      const Expression lead = ode_classify_fold(collection.terms.front().coefficient);
      const auto lead_rat = lead.try_rational();
      if (lead_rat.has_value() && !lead_rat->is_zero()) {
        out.ok = true;
        out.reason = OdeClassificationReason::Direct;
        out.spec.kind = OdeClass::DirectIntegrate;
        out.spec.order = collection.terms.front().order;
        Expression rhs = collection.free_part.is_null() ? number(0) : collection.free_part;
        if (*lead_rat != Rational{1}) {
          rhs = ode_classify_fold(make_mul({rhs, make_pow(lead, number(-1))}));
        }
        out.spec.fx = ode_classify_negated_free_side(rhs);
        return true;
      }
      /* [DSOLVE/D-COEF-SIMBOLICO — lote 188 do dono] Líder SIMBÓLICO provadamente CONSTANTE EM X:
       * k·y''+f=0 ⟺ y''=−f/k com a condição nonzero(k) VIAGEM VISÍVEL com a família (canal
       * condicoes:, precedente airy-parametric caso 112). A constância-em-x é PROVADA por derivação
       * (d/dk... isto é d/dx(lead)==0), jamais assumida — MESMA técnica dos detectores Euler e
       * paramétrico deste arquivo. Medido de viabilidade: o motor já integra símbolo livre
       * ('dsolve(D(y,x,2)==-1/k,y)' → '-1/2*k^(-1)*x^2 + C1+C2*x'). Ilhas aproximadas ficam FORA
       * (promotion proibida); líder não-constante (ex.: x) continua na recusa antiga. */
      if (!lead.is_null() && !ode_classify_contains_approximation(lead)) {
        const Expression lead_deriv = full_simplify(differentiate(lead, variable));
        const auto lz = lead_deriv.try_rational();
        if (lz.has_value() && lz->is_zero()) {
          out.ok = true;
          out.reason = OdeClassificationReason::Direct;
          out.spec.kind = OdeClass::DirectIntegrate;
          out.spec.order = collection.terms.front().order;
          Expression rhs = collection.free_part.is_null() ? number(0) : collection.free_part;
          out.spec.fx = ode_classify_negated_free_side(
              ode_classify_fold(make_mul({rhs, make_pow(lead, number(-1))})));
          out.cond_nonzero = lead;
          return true;
        }
      }
      /* líder simbólico não-constante/aproximado: segue adiante (recusa nomeada honesta) */
    }
  return false;  // nenhum detector direto fechou: segue na cadeia (constcoef, Euler, ...)
}

/* Detector Cauchy-Euler generalizado: Σ p_k·y^(k) = q, p_k/p_n · U^(n−k)
 * constante para cada k (critério a_k compartilhado, ode_common), U=x ou
 * U=α·x+β. O forçante NORMALIZADO q·U^n/p_n deve ser polinômio em x
 * (grau ≤ 64); sem isto, recusa nomeada (coefficient_unsupported_form). */
Expression euler_affine_base(const Rational& alpha, const Rational& beta,
                             const Expression& variable) {
  Expression slope = alpha.is_one() ? variable
                                    : make_mul({rational(alpha.numerator(), alpha.denominator()),
                                                variable});
  if (beta.is_zero()) return slope;
  return make_add({slope, rational(beta.numerator(), beta.denominator())});
}

bool euler_is_rational_zero_expr(const Expression& e) {
  if (e.is_null()) return false;
  const auto rat = full_simplify(e).try_rational();
  return rat.has_value() && rat->is_zero();
}

bool euler_try_candidate(OdeClassificationResult& out,
                         const OdeTermCollection& collection,
                         const std::vector<Expression>& coeff_by_order,
                         long long max_order, const Expression& variable,
                         const Expression& base) {
  if (max_order < 1 || base.is_null()) return false;
  const auto norm = try_normalize_euler_coeffs(coeff_by_order, max_order, base, variable);
  if (!norm.ok) return false;
  const Expression lead =
      coeff_by_order[static_cast<std::size_t>(max_order)].is_null()
          ? Expression()
          : ode_classify_fold(coeff_by_order[static_cast<std::size_t>(max_order)]);
  if (lead.is_null() || euler_is_rational_zero_expr(lead)) return false;
  const Expression rhs = ode_classify_negated_free_side(collection.free_part);
  Expression q_norm;
  if (rhs.is_null() || euler_is_rational_zero_expr(rhs)) {
    q_norm = number(0);
  } else {
    Expression raw = expand(make_mul({rhs, make_pow(base, number(max_order)),
                                      make_pow(lead, number(-1))}));
    if (raw.is_null()) return false;
    Expression simplified = cancel(full_simplify(raw));
    q_norm = simplified.is_null() ? raw : simplified;
  }
  const bool forcing_polynomial =
      euler_is_rational_zero_expr(q_norm) ||
      solver_detail::univariate_coeffs(q_norm, variable, Assumptions{}, 64).has_value();
  if (!forcing_polynomial) return false;
  out.ok = true;
  out.reason = OdeClassificationReason::CauchyEuler;
  out.spec.kind = OdeClass::CauchyEuler;
  out.spec.order = max_order;
  out.spec.coeffs = norm.coeffs;
  out.spec.qx = ode_classify_nonzero_or_null(q_norm);
  if (!expr_equal(base, variable)) out.spec.euler_base = base;
  return true;
}

/* Candidatos deslocados U=α·x+β, em ordem de preferência: (1) potência
 * perfeita C·(x+t)^d em p_n ou em p_n/p_k — dá a base natural (x−2, não
 * 2−x); (2) razão adjacente p_{k+1}/p_k, afim proporcional a U (qualquer
 * h(x) cancela). Cada candidato é testado pelo critério a_k; ordem aqui
 * só afeta a apresentação, nunca a correção. */
std::vector<Expression> euler_shift_candidates(
    const std::vector<Expression>& coeff_by_order, long long max_order,
    const Expression& variable) {
  std::vector<Expression> candidates;
  auto add_unique = [&](const Expression& candidate) {
    if (candidate.is_null() || expr_equal(candidate, variable)) return;
    for (const Expression& seen : candidates)
      if (expr_equal(seen, candidate)) return;
    candidates.push_back(candidate);
  };
  auto affine_from_poly = [&](const std::vector<Rational>& poly) -> std::optional<Expression> {
    if (poly.size() != 2u || poly[1].is_zero()) return std::nullopt;
    return euler_affine_base(poly[1], poly[0], variable);
  };
  auto try_ratio_poly = [&](const Expression& ratio, std::size_t expected_degree) {
    const auto poly = solver_detail::univariate_coeffs(ratio, variable, Assumptions{}, 64);
    if (!poly || poly->size() != expected_degree + 1u) return;
    const Rational& lead = (*poly).back();
    if (lead.is_zero()) return;
    const auto denom = canon_rat_mul(lead, Rational{static_cast<long long>(expected_degree), 1});
    const auto t = canon_rat_div((*poly)[expected_degree - 1], denom);
    if (!t) return;
    add_unique(euler_affine_base(Rational{1}, *t, variable));
  };
  const Expression lead = ode_classify_fold(coeff_by_order[static_cast<std::size_t>(max_order)]);
  if (!lead.is_null()) try_ratio_poly(lead, static_cast<std::size_t>(max_order));
  for (long long k = 0; k < max_order; ++k) {
    const Expression pk = ode_classify_fold(coeff_by_order[static_cast<std::size_t>(k)]);
    if (pk.is_null() || euler_is_rational_zero_expr(pk) ||
        euler_is_rational_zero_expr(lead))
      continue;
    Expression ratio = cancel(full_simplify(
        expand(make_mul({lead, make_pow(pk, number(-1))}))));
    if (!ratio.is_null())
      try_ratio_poly(ratio, static_cast<std::size_t>(max_order - k));
  }
  for (long long k = 0; k < max_order; ++k) {
    const Expression pk = ode_classify_fold(coeff_by_order[static_cast<std::size_t>(k)]);
    const Expression pk1 = ode_classify_fold(coeff_by_order[static_cast<std::size_t>(k + 1)]);
    if (pk.is_null() || pk1.is_null() || euler_is_rational_zero_expr(pk) ||
        euler_is_rational_zero_expr(pk1))
      continue;
    Expression ratio = cancel(full_simplify(
        expand(make_mul({pk1, make_pow(pk, number(-1))}))));
    if (ratio.is_null()) continue;
    const auto poly = solver_detail::univariate_coeffs(ratio, variable, Assumptions{}, 64);
    if (poly) {
      if (const auto base = affine_from_poly(*poly); base) add_unique(*base);
    }
  }
  return candidates;
}

bool decide_ode_class_cauchy_euler(OdeClassificationResult& out,
                                   const OdeTermCollection& collection,
                                   const std::vector<Expression>& coeff_by_order,
                                   long long max_order, const Expression& variable) {
  if (max_order < 1) return false;
  if (euler_try_candidate(out, collection, coeff_by_order, max_order, variable, variable))
    return true;
  for (const Expression& base : euler_shift_candidates(coeff_by_order, max_order, variable))
    if (euler_try_candidate(out, collection, coeff_by_order, max_order, variable, base))
      return true;
  return false;
}

void decide_ode_class(OdeClassificationResult& out, const OdeTermCollection& collection,
                      const Expression& variable) {
    if (collection.product_rule_gap) {
      /* Recusa nomeada PRÓPRIA (apêndice do vocabulário): d/dx(c(x)·y^(n)) exige a regra do produto,
       * que esta camada não expande — ausência ≠ palpite; publicar x·y^(n) aqui publicaria a família
       * da equação ERRADA (medido no lote 184). ANTES de collection.terms.empty(): o termo problemático não vira
       * OdeClassifyTerm, então esvazia terms e mascararia a causa verdadeira (medido: saía no_derivative_terms). */
      out.reason = OdeClassificationReason::NonconstantFactorUnderDerivative;
      return;
    }
    if (collection.terms.empty()) {
      out.reason = OdeClassificationReason::NoDerivativeTerms;
      return;
    }
    if (collection.unrecognized) {
      out.reason = OdeClassificationReason::NonlinearDependentTerm;
      return;
    }

    long long max_order = 0;
    for (const OdeClassifyTerm& t : collection.terms) {
      const long long o = t.is_derivative ? t.order : 0;
      if (o > max_order) max_order = o;
    }

    /* Coeficientes acumulados EM ESPAÇO DE EXPRESSÃO: Rational não expõe aritmética pública (só
     * comparações), então a soma passa pela camada de normalização e o resultado é conferido como
     * racional antes de virar dado da classe. */
    bool all_rational = true;
    std::vector<Expression> coeff_by_order(static_cast<size_t>(max_order) + 1u, number(0));
    for (const OdeClassifyTerm& t : collection.terms) {
      const long long o = t.is_derivative ? t.order : 0;
      const Expression folded = ode_classify_fold(t.coefficient);
      coeff_by_order[static_cast<size_t>(o)] = ode_classify_add(coeff_by_order[static_cast<size_t>(o)], folded);
      if (!ode_classify_fold(coeff_by_order[static_cast<size_t>(o)]).try_rational()) all_rational = false;
    }

    if (decide_ode_class_direct(out, collection, variable)) return;
    if (all_rational) {
      out.ok = true;
      out.reason = OdeClassificationReason::ConstantCoefficients;
      out.spec.kind = OdeClass::ConstantCoefficients;
      out.spec.order = max_order;
      out.spec.coeffs.assign(coeff_by_order.begin(), coeff_by_order.end());
      out.spec.qx = ode_classify_nonzero_or_null(ode_classify_negated_free_side(collection.free_part));
      return;
    }

    /* HOMOGÊNEA mede ZERO TAMBÉM: '...==0' chega como parcela livre NULA-DE-FATO (nó 0 da
     * normalização), não como ausência — o mesmo nó zero que constcoef já aceita e a lib exige nulo
     * para qx (ode_classify_nonzero_or_null na rota faz essa conversão). */
    bool homogeneous = collection.free_part.is_null();
    if (!homogeneous) {
      const auto fr = ode_classify_fold(collection.free_part).try_rational();
      homogeneous = fr.has_value() && fr->is_zero();
    }
    /* O detector Euler avalia o forcante por conta própria (zero ou polinomial);
     * `homogeneous` abaixo segue só para os detectores Hermite/Airy/paramétrico. */
    if (decide_ode_class_cauchy_euler(out, collection, coeff_by_order, max_order, variable))
      return;
    /* [QUÂNTICO-1D/CLASSIFICAÇÃO] Segunda ordem HOMOGÊNEA com coeficientes NÃO racionais. Três
     * detector estruturais disjuntos (o de x-dependência separa uns dos outros por construção):
     *   HermiteEigenfunction : P ≡ A−x² com A=2n+1, n∈[0,64] — autoestados do oscilador quântico;
     *   SpecialODE (Airy)    : P ≡ ±x — base AiryAi/AiryBi sem parâmetro ν;
     *   ParametricCoefficients: P constante em x PROVADA por derivação (parâmetro livre: k², sin(k),
     *     2k+1). O mundo aproximado (Numeric/Extended) fica FORA por construção — promotion
     *     silenciosa entre mundos é proibida; esses casos seguem a recusa antiga.
     * Cada detector SÓ rotula: a PUBLICação continua gateada pela prova de resíduo da lib sobre os
     * coeficientes ORIGINAIS; classificador errado vira recusa nomeada, jamais família espúria. */
    if (homogeneous && max_order == 2 && coeff_by_order.size() >= 3u) {
      const Expression middle = ode_classify_fold(coeff_by_order[1]);
      const auto middle_zero = full_simplify(middle).try_rational();
      const auto lead_value = ode_classify_fold(coeff_by_order[2]).try_rational();
      const bool ok_lead = lead_value.has_value() && !lead_value->is_zero();
      const bool ok_middle = middle_zero.has_value() && middle_zero->is_zero();
      /* BESSEL (canonica): P ≡ 1/x e Q ≡ 1 - nu^2/x^2 (monic). Extrai nu de
       * (Q-1)*x^2 ≡ -nu^2: quadrado perfeito racional, ou Pow(base,2) com
       * resto racional -1. O casamento completo Q ≡ 1 - nu^2/x^2 e P*x ≡ 1
       * e REPROVADO uma vez por canonicalizacao; a publicacao continua
       * gateada pela prova de residuo em solve_special_ode. nu nao-quadrado
       * racional (ex.: Q = 1-2/x^2) fica fora: recusa preservada. */
      if (!ok_middle && ok_lead && !ode_classify_contains_approximation(middle) &&
          !ode_classify_contains_approximation(coeff_by_order[0])) {
        const Expression c0_bessel = ode_classify_fold(coeff_by_order[0]);
        const Expression monic_middle =
            expand(make_mul({middle, make_pow(coeff_by_order[2], number(-1))}));
        const auto middle_times_x =
            full_simplify(make_mul({monic_middle, variable})).try_rational();
        const Expression monic_c0 =
            expand(make_mul({c0_bessel, make_pow(coeff_by_order[2], number(-1))}));
        const Expression scaled_neg_nu_sq = full_simplify(make_mul({
            full_simplify(make_add({monic_c0, number(-1)})), make_pow(variable, number(2))}));
        Expression nu_candidate;
        bool have_candidate = false;
        if (const auto scaled_rat = scaled_neg_nu_sq.try_rational()) {
          if (scaled_rat->sign() <= 0) {
            if (const auto root = solver_detail::exact_sqrt(canon_rat_neg(*scaled_rat))) {
              nu_candidate = canon_rat_expr(*root);
              have_candidate = true;
            }
          }
        } else {
          const std::vector<Expression> factors =
              ode_classify_collect_mul_factors(scaled_neg_nu_sq);
          Expression rest_product;
          bool saw_pow = false;
          for (const Expression& factor : factors) {
            if (!saw_pow && factor.type() == identity_of(AlgebraicNodeType::Pow) &&
                ast_arg_count(factor) == 2) {
              const auto exp = ast_arg_at(factor, 1).try_rational();
              if (exp && *exp == Rational(2)) {
                nu_candidate = ast_arg_at(factor, 0);
                saw_pow = true;
                continue;
              }
            }
            rest_product = rest_product.is_null()
                               ? factor
                               : expand(make_mul({rest_product, factor}));
          }
          if (saw_pow) {
            const auto rest_rat = rest_product.is_null()
                                      ? std::optional<Rational>{Rational(1)}
                                      : rest_product.try_rational();
            if (rest_rat && *rest_rat == Rational(-1)) have_candidate = true;
          }
        }
        if (have_candidate && middle_times_x && *middle_times_x == Rational(1)) {
          const Expression target = make_add(
              {number(1), make_mul({number(-1), make_pow(nu_candidate, number(2)),
                                    make_pow(variable, number(-2))})});
          const Expression difference =
              full_simplify(make_add({monic_c0, make_mul({number(-1), target})}));
          const auto zero_check = difference.try_rational();
          if (zero_check && zero_check->is_zero()) {
            out.ok = true;
            out.reason = OdeClassificationReason::SpecialODE;
            out.spec.kind = OdeClass::SpecialODE;
            out.spec.order = max_order;
            out.spec.variable = variable;
            out.spec.parameter = nu_candidate;
            out.spec.coeffs.assign(coeff_by_order.begin(), coeff_by_order.end());
            out.spec.qx = ode_classify_nonzero_or_null(
                ode_classify_negated_free_side(collection.free_part));
            return;
          }
        }
      }
      if (ok_lead && ok_middle) {
        const Expression c0 = ode_classify_fold(coeff_by_order[0]);
        // Coeficiente monizado P = c0/a (divisão por racional ≠ 0 é exata; o resíduo final é provado
        // sobre os coeficientes originais — isto é só proposta de classe).
        const Expression monic = expand(make_mul({c0, make_pow(coeff_by_order[2], number(-1))}));
        /* HERMITE: P + x² ≡ A ∈ Q ⇒ candidato A−x²; n=(A−1)/2 inteiro em [0, teto] e a identidade
         * completa P ≡ (2n+1)−x² é REPROVADA uma única vez (canonicalização da diferença — não
         * basta casamento pontual). */
        const Expression hermite_a_expr = full_simplify(make_add({monic, make_pow(variable, number(2))}));
        const auto hermite_a = hermite_a_expr.try_rational();
        if (hermite_a.has_value()) {
          const Integer numerator = hermite_a->numerator() - hermite_a->denominator();
          const Integer denominator_2 = hermite_a->denominator() * Integer{2};
          const bool divides = (numerator % denominator_2).is_zero() && numerator.fits_long_long();
          if (divides) {
            const long long order_n = (numerator / denominator_2).to_long_long();
            if (order_n >= 0 && order_n <= 64) {
              const Expression target =
                  make_add({number(2 * order_n + 1),
                            make_mul({number(-1), make_pow(variable, number(2))})});
              const Expression difference =
                  full_simplify(make_add({monic, make_mul({number(-1), target})}));
              const auto zero_check = difference.try_rational();
              if (zero_check.has_value() && zero_check->is_zero()) {
                out.ok = true;
                out.reason = OdeClassificationReason::HermiteEigenfunction;
                out.spec.kind = OdeClass::HermiteEigenfunction;
                out.spec.order = max_order;
                out.spec.coeffs.assign(coeff_by_order.begin(), coeff_by_order.end());
                out.spec.qx = ode_classify_nonzero_or_null(ode_classify_negated_free_side(collection.free_part));
                return;
              }
            }
          }
        }
        /* AIRY: P ≡ −x (y''−xy=0 ⇒ Ai(x),Bi(x)) ou P ≡ +x (y''+xy=0 ⇒ Ai(−x),Bi(−x)). Sem
         * parâmetro ν: a lib tenta a camada Airy e, fora da forma, mantém o contrato antigo. */
        const Expression airy_negative = full_simplify(make_add({monic, variable}));
        const Expression airy_positive =
            full_simplify(make_add({monic, make_mul({number(-1), variable})}));
        const auto airy_negative_zero = airy_negative.try_rational();
        const auto airy_positive_zero = airy_positive.try_rational();
        const bool is_airy = (airy_negative_zero.has_value() && airy_negative_zero->is_zero()) ||
                             (airy_positive_zero.has_value() && airy_positive_zero->is_zero());
        if (is_airy) {
          out.ok = true;
          out.reason = OdeClassificationReason::SpecialODE;
          out.spec.kind = OdeClass::SpecialODE;
          out.spec.order = max_order;
          out.spec.coeffs.assign(coeff_by_order.begin(), coeff_by_order.end());
          out.spec.qx = ode_classify_nonzero_or_null(ode_classify_negated_free_side(collection.free_part));
          return;
        }
        /* L-QUANTICO: P ≡ nu + 1/2 - x^2/4 com nu inteiro >= 0 (D_nu). Rotula SOMENTE:
         * a publicação continua gateada pela prova de resíduo em solve_special_ode, e o
         * parâmetro nu viaja no spec. nu não inteiro (ex.: P = 1 - x^2/4) segue a recusa
         * anterior — este detector só casa o padrão completo, com diferença provada zero. */
        {
          const Expression shifted = full_simplify(make_add(
              {monic, make_mul({rational(1, 4), make_pow(variable, number(2))})}));
          const auto constant = shifted.try_rational();
          bool parabolic_ok = false;
          long long parabolic_nu = 0;
          if (constant && !ode_classify_contains_approximation(c0)) {
            const Rational nu_rat = canon_rat_add(*constant, Rational(-1, 2));
            if (nu_rat.is_integer() && !nu_rat.is_negative() &&
                nu_rat.numerator().fits_long_long()) {
              parabolic_nu = nu_rat.numerator().to_long_long();
              const Expression target = make_add({
                  number(parabolic_nu), rational(1, 2),
                  make_mul({rational(-1, 4), make_pow(variable, number(2))})});
              const Expression difference =
                  full_simplify(make_add({monic, make_mul({number(-1), target})}));
              const auto zero_check = difference.try_rational();
              parabolic_ok = zero_check.has_value() && zero_check->is_zero();
            }
          }
          if (parabolic_ok) {
            out.ok = true;
            out.reason = OdeClassificationReason::SpecialODE;
            out.spec.kind = OdeClass::SpecialODE;
            out.spec.order = max_order;
            out.spec.variable = variable;
            out.spec.parameter = number(parabolic_nu);
            out.spec.coeffs.assign(coeff_by_order.begin(), coeff_by_order.end());
            out.spec.qx = ode_classify_nonzero_or_null(ode_classify_negated_free_side(collection.free_part));
            return;
          }
        }
        /* AIRY-PARAMETRICO (roadmap passo 4 — aprovação do dono): P ≡ K·x com K SIMBÓLICO constante
         * em x PROVADA por derivação (mesma técnica do detector ParametricCoefficients; as formas
         * literais ±x já foram capturadas acima pela rota Airy). Rotula SOMENTE: a publicação continua
         * gateada pela prova de resíduo da lib sobre os coeficientes ORIGINAIS, e a condição
         * nonzero(K) append-only viaja com ela. Mundo aproximado fica FORA por construção (promotion
         * proibida — esses casos seguem a recusa antiga). */
        const auto c0_scaling_rat = full_simplify(c0).try_rational();
        const bool scaling_symbolic =
            !c0.try_rational().has_value() && !c0_scaling_rat.has_value();
        if (scaling_symbolic && !ode_classify_contains_approximation(c0)) {
          // P/x: se a derivada é PROVADAMENTE nula, P é proporcional a x com fator constante em x.
          const Expression scaling_ratio =
              expand(make_mul({monic, make_pow(variable, number(-1))}));
          const Expression scaling_derivative =
              full_simplify(differentiate(scaling_ratio, variable));
          const auto scaling_zero = scaling_derivative.try_rational();
          if (scaling_zero.has_value() && scaling_zero->is_zero()) {
            out.ok = true;
            out.reason = OdeClassificationReason::AiryParametric;
            out.spec.kind = OdeClass::SpecialODE;
            out.spec.order = max_order;
            out.spec.coeffs.assign(coeff_by_order.begin(), coeff_by_order.end());
            out.spec.qx = ode_classify_nonzero_or_null(ode_classify_negated_free_side(collection.free_part));
            return;
          }
        }
        /* PARAMÉTRICO: P constante em x PROVADA por derivação (derivada identicamente nula ⇔
         * constante no domínio conectado — mesma técnica da detecção Cauchy-Euler acima); simbólico
         * (não racional) e sem ilhas aproximadas Numeric/Extended (promotion proibida — esses casos
         * seguem a recusa antiga <coefficient_unsupported_form>). */
        const auto c0_rational = full_simplify(c0).try_rational();
        const bool symbolic_coefficient =
            !c0.try_rational().has_value() && !c0_rational.has_value();
        const Expression derivative = full_simplify(differentiate(c0, variable));
        const auto derivative_zero = derivative.try_rational();
        if (symbolic_coefficient && derivative_zero.has_value() && derivative_zero->is_zero() &&
            !ode_classify_contains_approximation(c0)) {
          out.ok = true;
          out.reason = OdeClassificationReason::ParametricCoefficients;
          out.spec.kind = OdeClass::ParametricCoefficients;
          out.spec.order = max_order;
          out.spec.coeffs.assign(coeff_by_order.begin(), coeff_by_order.end());
          out.spec.qx = ode_classify_nonzero_or_null(ode_classify_negated_free_side(collection.free_part));
          return;
        }
      }
    }

    /* y' + p(x)*y = q(x): ordem máxima 1, coeficiente de y' unitário racional e p(x) não-racional. */
    bool lead_unit = false;
    Expression px;
    for (const OdeClassifyTerm& t : collection.terms) {
      const auto rat = ode_classify_fold(t.coefficient).try_rational();
      if (t.is_derivative && t.order == 1) {
        if (rat && *rat == Rational{1}) lead_unit = true;
      } else if (!t.is_derivative) {
        px = t.coefficient;
      }
    }
    if (max_order == 1 && lead_unit && !px.is_null()) {
      out.ok = true;
      out.reason = OdeClassificationReason::FirstOrderLinear;
      out.spec.kind = OdeClass::FirstOrderLinear;
      out.spec.px = px;
      out.spec.qx = ode_classify_negated_free_side(collection.free_part);
      return;
    }

    out.reason = all_rational ? OdeClassificationReason::OrderOrTermUnsupported
                              : OdeClassificationReason::CoefficientUnsupportedForm;
    return;
}

/**
 * @details Remove cadeias de derivadas aninhadas até o símbolo dependente, somando as ordens, para confirmar que um nó é uma derivada pura da dependente.
 * @param node cadeia de derivadas a descascar
 * @param dependent símbolo dependente
 * @param order_out saída com a ordem total
 * @return true somente quando a cadeia termina no símbolo dependente com ordens inteiras não negativas.
 */
bool ode_classify_peel_first_order_chain(const Expression& node, const Expression& dependent,
                                         long long* order_out) {
  Expression cur = node;
  long long total = 0;
  while (is_derivative(cur)) {
    if (ast_arg_count(cur) != 2u || !is_list(ast_arg_at(cur, 1)) ||
        ast_arg_count(ast_arg_at(cur, 1)) == 0)
      return false;
    for (std::size_t i = 0; i < ast_arg_count(ast_arg_at(cur, 1)); ++i) {
      const auto k = ast_arg_at(ast_arg_at(cur, 1), i).try_rational();
      if (!k || !k->is_integer() || !k->numerator().fits_long_long()) return false;
      const long long ki = k->numerator().to_long_long();
      if (ki < 0 || total > LLONG_MAX - ki) return false;
      total += ki;
    }
    cur = ast_arg_at(cur, 0);
  }
  if (!(cur.type() == identity_of(AtomicNodeType::Symbol) &&
        cur.symbol_identity() == dependent.symbol_identity()))
    return false;
  *order_out = total;
  return true;
}

struct FirstOrderShape {
  bool ok = false;
  Expression coeff;  /* N: coeficiente de y' */
  Expression rest;   /* M: soma dos termos livres de derivada (eq = N*y' + M) */
};

/**
 * @details Extrai a forma de primeira ordem N(x,y)·y' + M(x,y) = 0 de uma equação, com exatamente um fator derivado de ordem 1 e o resto livre de derivadas.
 * @param eq equação a extrair
 * @param dependent símbolo dependente
 * @return forma extraída com coeficiente e resto; ok falso quando há mais de um fator derivado ou ordem diferente de 1.
 */
FirstOrderShape ode_classify_extract_first_order(const Expression& eq,
                                                 const Expression& dependent) {
  FirstOrderShape shape;
  std::vector<Expression> flat;
  std::vector<Expression> stack{eq};
  while (!stack.empty()) {
    const Expression node = stack.back();
    stack.pop_back();
    if (node.is_null()) continue;
    if (node.type() == identity_of(AlgebraicNodeType::Add)) {
      for (std::size_t i = 0; i < ast_arg_count(node); ++i) stack.push_back(ast_arg_at(node, i));
      continue;
    }
    flat.push_back(node);
  }
  bool coeff_found = false;
  std::vector<Expression> rest;
  for (const Expression& term : flat) {
    if (is_derivative(term)) {
      long long order = 0;
      if (coeff_found || !ode_classify_peel_first_order_chain(term, dependent, &order) ||
          order != 1)
        return shape;
      coeff_found = true;
      shape.coeff = number(1);
      continue;
    }
    if (term.type() == identity_of(AlgebraicNodeType::Mul)) {
      const auto factors = ode_classify_collect_mul_factors(term);
      int deriv_factors = 0;
      long long deriv_order = 0;
      Expression coeff;
      for (const Expression& factor : factors) {
        if (ode_classify_subtree_has_derivative(factor)) {
          ++deriv_factors;
          if (!ode_classify_peel_first_order_chain(factor, dependent, &deriv_order) ||
              deriv_order != 1)
            return shape;
        } else {
          coeff = coeff.is_null() ? factor : ode_classify_fold(make_mul({coeff, factor}));
        }
      }
      if (deriv_factors == 1) {
        if (coeff_found) return shape;
        coeff_found = true;
        shape.coeff = coeff.is_null() ? number(1) : coeff;
      } else if (deriv_factors == 0) {
        rest.push_back(term);
      } else {
        return shape;  /* dois fatores derivados: fora da forma primeira ordem */
      }
      continue;
    }
    if (ode_classify_subtree_has_derivative(term)) return shape;  /* Pow(D(y,x),2), sin(D(y,x))... */
    rest.push_back(term);
  }
  if (!coeff_found) return shape;
  shape.rest = rest.empty() ? number(0)
                            : (rest.size() == 1u ? rest.front() : make_add(rest));
  shape.ok = true;
  return shape;
}

/**
 * @details Indica se a diferença de duas expressões é identicamente zero, pela prova de resíduo zero da casa.
 * @param a primeira expressão
 * @param b segunda expressão
 * @return true somente quando a − b simplifica identicamente para zero.
 */
bool ode_classify_zero_diff(const Expression& a, const Expression& b) {
  return residual_zero_basic(make_add({a, make_mul({number(-1), b})}));
}

/**
 * @details Testa a família exata M(x,y)·dx + N(x,y)·dy = 0 pela igualdade provada das derivadas cruzadas ∂M/∂y = ∂N/∂x, exigindo que N dependa de y.
 * @param shape forma de primeira ordem extraída
 * @param dependent símbolo dependente
 * @param variable variável independente
 * @param out resultado a preencher
 * @return true somente quando a exatidão é provada.
 */
bool ode_classify_try_exact(const FirstOrderShape& shape, const Expression& dependent,
                            const Expression& variable, OdeClassificationResult& out) {
  if (!mentions_symbol(shape.coeff, dependent)) return false;  /* N livre de y: linear, não exata */
  const Expression dm = differentiate(shape.rest, dependent);
  const Expression dn = differentiate(shape.coeff, variable);
  if (dm.is_null() || dn.is_null() || !ode_classify_zero_diff(dm, dn)) return false;
  out.ok = true;
  out.reason = OdeClassificationReason::ExactDifferential;
  out.spec.kind = OdeClass::ExactDifferential;
  out.spec.variable = variable;
  out.spec.unknown = dependent;
  out.spec.exact_mx = shape.rest;
  out.spec.exact_nx = shape.coeff;
  return true;
}

/**
 * @details Testa se uma inclinação dy/dx é linear em y, isto é, sua derivada em y é livre de y e não nula, e extrai p e q da forma y' + p·y = q.
 * @param slope inclinação dy/dx
 * @param dependent símbolo dependente
 * @param variable variável independente
 * @param out resultado a preencher
 * @return true somente quando a inclinação é linear em y.
 */
bool ode_classify_try_linear_slope(const Expression& slope, const Expression& dependent,
                                   const Expression& variable, OdeClassificationResult& out) {
  const Expression a = full_simplify(differentiate(slope, dependent));
  if (a.is_null() || mentions_symbol(a, dependent) || residual_zero_basic(a)) return false;
  const Expression b = full_simplify(ode_classify_fold(make_add(
      {slope, make_mul({number(-1), make_mul({a, dependent})})})));
  if (b.is_null() || mentions_symbol(b, dependent)) return false;
  out.ok = true;
  out.reason = OdeClassificationReason::FirstOrderLinear;
  out.spec.kind = OdeClass::FirstOrderLinear;
  out.spec.variable = variable;
  out.spec.unknown = dependent;
  out.spec.px = ode_classify_fold(make_mul({number(-1), a}));
  out.spec.qx = b;
  return true;
}

/**
 * @details Calcula a razão de duas expressões quando ela é um racional exato.
 * @param num numerador
 * @param den denominador
 * @return racional num/den, ou nullopt quando a razão não é racional.
 */
std::optional<Rational> ode_classify_rational_ratio(const Expression& num, const Expression& den) {
  const Expression q = full_simplify(make_mul({num, make_pow(den, number(-1))}));
  if (q.is_null()) return std::nullopt;
  return q.try_rational();
}

/**
 * @details Divide um somando em parte que depende só de x e parte que depende só de y, expandindo quando necessário.
 * @param summand somando a dividir
 * @param variable variável independente
 * @param dependent símbolo dependente
 * @param x_part saída com a parte em x
 * @param y_part saída com a parte em y
 * @return true somente quando nenhum fator mistura x e y.
 */
bool ode_classify_split_xy(const Expression& summand, const Expression& variable,
                           const Expression& dependent, Expression* x_part, Expression* y_part) {
  Expression e = summand;
  if (mentions_symbol(e, variable) && mentions_symbol(e, dependent)) {
    const Expression expanded = expand(e);  /* (y/x)^2 -> y^2*x^(-2) */
    if (!expanded.is_null() && !expr_equal(expanded, e)) e = expanded;
  }
  Expression fx;
  Expression gy;
  for (const Expression& factor : ode_classify_collect_mul_factors(e)) {
    const bool has_x = mentions_symbol(factor, variable);
    const bool has_y = mentions_symbol(factor, dependent);
    if (has_x && has_y) return false;
    if (has_y) {
      gy = gy.is_null() ? factor : ode_classify_fold(make_mul({gy, factor}));
    } else {
      fx = fx.is_null() ? factor : ode_classify_fold(make_mul({fx, factor}));
    }
  }
  *x_part = fx.is_null() ? number(1) : fx;
  *y_part = gy.is_null() ? number(1) : gy;
  return true;
}

/**
 * @details Achata recursivamente uma soma em sua lista de somandos.
 * @param e expressão a achatar
 * @return lista de somandos; lista unitária quando a expressão não é soma.
 */
std::vector<Expression> ode_classify_flatten_add(const Expression& e) {
  std::vector<Expression> out;
  if (e.type() == identity_of(AlgebraicNodeType::Add)) {
    for (std::size_t i = 0; i < ast_arg_count(e); ++i) {
      const auto kids = ode_classify_flatten_add(ast_arg_at(e, i));
      out.insert(out.end(), kids.begin(), kids.end());
    }
  } else {
    out.push_back(e);
  }
  return out;
}

/**
 * @details Testa separabilidade de uma inclinação a partir de seus somandos, extraindo fator-y ou fator-x comum por razões racionais entre somandos.
 * @param summands somandos da inclinação
 * @param dependent símbolo dependente
 * @param variable variável independente
 * @param out resultado a preencher
 * @return true somente quando um fator comum extrai a forma f(x)·g(y) com soma não nula.
 */
bool ode_classify_try_separable_from_summands(const std::vector<Expression>& summands,
                                              const Expression& dependent,
                                              const Expression& variable, OdeClassificationResult& out) {
  if (summands.empty()) return false;
  struct Part {
    Expression fx;
    Expression gy;
  };
  std::vector<Part> parts;
  for (const Expression& s : summands) {
    Part p;
    if (!ode_classify_split_xy(s, variable, dependent, &p.fx, &p.gy)) return false;
    parts.push_back(p);
  }
  /* (a) fator-y comum: todos os g_i múltiplos racionais de g_0 -> fx = Σ r_i*f_i. */
  {
    Expression f_sum;
    bool ok = true;
    for (const Part& p : parts) {
      const auto ratio = ode_classify_rational_ratio(p.gy, parts.front().gy);
      if (!ratio) {
        ok = false;
        break;
      }
      const Expression term = ode_classify_fold(
          make_mul({rational(ratio->numerator(), ratio->denominator()), p.fx}));
      f_sum = f_sum.is_null() ? term : ode_classify_fold(make_add({f_sum, term}));
    }
    if (ok && !f_sum.is_null() && !residual_zero_basic(f_sum)) {
      out.ok = true;
      out.reason = OdeClassificationReason::Separable;
      out.spec.kind = OdeClass::Separable;
      out.spec.variable = variable;
      out.spec.unknown = dependent;
      out.spec.fx = f_sum;
      out.spec.gy = parts.front().gy;
      return true;
    }
  }
  /* (b) fator-x comum: todos os f_i múltiplos racionais de f_0 -> gy = Σ r_i*g_i. */
  {
    Expression g_sum;
    bool ok = true;
    for (const Part& p : parts) {
      const auto ratio = ode_classify_rational_ratio(p.fx, parts.front().fx);
      if (!ratio) {
        ok = false;
        break;
      }
      const Expression term = ode_classify_fold(
          make_mul({rational(ratio->numerator(), ratio->denominator()), p.gy}));
      g_sum = g_sum.is_null() ? term : ode_classify_fold(make_add({g_sum, term}));
    }
    if (ok && !g_sum.is_null() && !residual_zero_basic(g_sum)) {
      out.ok = true;
      out.reason = OdeClassificationReason::Separable;
      out.spec.kind = OdeClass::Separable;
      out.spec.variable = variable;
      out.spec.unknown = dependent;
      out.spec.fx = parts.front().fx;
      out.spec.gy = g_sum;
      return true;
    }
  }
  return false;
}

/**
 * @details Testa separabilidade de uma inclinação em duas passadas, sem distribuir primeiro e depois distribuída, dobrando disfarces antes de cada passada.
 * @param slope inclinação dy/dx
 * @param dependent símbolo dependente
 * @param variable variável independente
 * @param out resultado a preencher
 * @return true somente quando uma das passadas prova separabilidade.
 */
bool ode_classify_try_separable(const Expression& slope, const Expression& dependent,
                                const Expression& variable, OdeClassificationResult& out) {
  /* Duas passadas: (1) sem distribuir — preserva gy natural de (y^2-1)/y;
   * (2) distribuída — y*(1-y) vira -y^2+y e o fator comum sai por somando.
   * Fold ANTES de distribuir (mesma razão da coleta): (x+1)*(x+1)^(-1)*y deve
   * cancelar para y, não se partir em x/(x+1) + 1/(x+1). */
  const Expression folded = ode_classify_fold_disguises(slope, dependent);
  if (ode_classify_try_separable_from_summands(ode_classify_flatten_add(folded), dependent,
                                               variable, out))
    return true;
  return ode_classify_try_separable_from_summands(
      ode_classify_flatten_add(ode_classify_distribute(folded)), dependent, variable, out);
}

/**
 * @details Testa se uma inclinação é de Bernoulli: soma de termo linear c₁·y e termo de potência única cₙ·yⁿ com n racional diferente de 0 e 1, sem termo constante.
 * @param slope inclinação dy/dx
 * @param dependent símbolo dependente
 * @param variable variável independente
 * @param out resultado a preencher
 * @return true somente quando a forma Bernoulli fecha com expoente e coeficientes extraídos.
 */
bool ode_classify_try_bernoulli(const Expression& slope, const Expression& dependent,
                                const Expression& variable, OdeClassificationResult& out) {
  const std::vector<Expression> summands = ode_classify_flatten_add(ode_classify_distribute(
      ode_classify_fold_disguises(slope, dependent)));
  Expression c1;
  Expression cn;
  Rational n_power{0};
  bool have_c1 = false;
  bool have_cn = false;
  for (const Expression& s : summands) {
    Expression coeff;
    bool dep_seen = false;
    Rational power{0};
    bool bad = false;
    for (const Expression& factor : ode_classify_collect_mul_factors(s)) {
      if (!mentions_symbol(factor, dependent)) {
        coeff = coeff.is_null() ? factor : ode_classify_fold(make_mul({coeff, factor}));
        continue;
      }
      if (dep_seen) {
        bad = true;  /* dois fatores com dependente (y*y^2): fora da forma simples */
        break;
      }
      dep_seen = true;
      if (factor.type() == identity_of(AtomicNodeType::Symbol)) {
        power = Rational{1};
      } else if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2u &&
                 ast_arg_at(factor, 0).type() == identity_of(AtomicNodeType::Symbol) &&
                 ast_arg_at(factor, 0).symbol_identity() == dependent.symbol_identity()) {
        const auto exp = ast_arg_at(factor, 1).try_rational();
        if (!exp) {
          bad = true;
          break;
        }
        power = *exp;
      } else {
        bad = true;  /* (y+1), sin(y)...: não é potência pura da dependente */
        break;
      }
    }
    if (bad) return false;
    coeff = coeff.is_null() ? number(1) : coeff;
    if (!dep_seen || power.is_zero()) return false;  /* termo constante: Riccati/linear, não Bernoulli */
    if (power == Rational{1}) {
      if (have_c1) return false;
      have_c1 = true;
      c1 = coeff;
    } else {
      if (have_cn) return false;
      have_cn = true;
      cn = coeff;
      n_power = power;
    }
  }
  if (!have_cn) return false;
  out.ok = true;
  out.reason = OdeClassificationReason::Bernoulli;
  out.spec.kind = OdeClass::Bernoulli;
  out.spec.variable = variable;
  out.spec.unknown = dependent;
  out.spec.px = have_c1 ? ode_classify_fold(make_mul({number(-1), c1})) : number(0);
  out.spec.qx = cn;
  out.spec.bernoulli_exponent = rational(n_power.numerator(), n_power.denominator());
  return true;
}

/**
 * @details Testa se uma inclinação é homogênea: invariante sob escalas comuns (kx, ky) e reversível pela substituição y ↦ v em y/x.
 * @param slope inclinação dy/dx
 * @param dependent símbolo dependente
 * @param variable variável independente
 * @param out resultado a preencher
 * @return true somente quando homogeneidade e reversibilidade são provadas.
 */
bool ode_classify_try_homogeneous(const Expression& slope, const Expression& dependent,
                                  const Expression& variable, OdeClassificationResult& out) {
  if (!mentions_symbol(slope, variable) || !mentions_symbol(slope, dependent)) return false;
  const Expression scale = symbol("ode_scale");
  const Expression v = symbol("v");
  if (mentions_symbol(slope, scale) || mentions_symbol(slope, v)) return false;
  const Expression scaled = substitute(
      slope, {{variable, make_mul({scale, variable})}, {dependent, make_mul({scale, dependent})}});
  if (scaled.is_null() || !ode_classify_zero_diff(scaled, slope)) return false;
  const Expression f_of_v = substitute(slope, {{variable, number(1)}, {dependent, v}});
  if (f_of_v.is_null() || mentions_symbol(f_of_v, variable) ||
      mentions_symbol(f_of_v, dependent))
    return false;
  const Expression back = substitute(
      f_of_v, {{v, make_mul({dependent, make_pow(variable, number(-1))})}});
  if (back.is_null() || !ode_classify_zero_diff(back, slope)) return false;
  out.ok = true;
  out.reason = OdeClassificationReason::HomogeneousFirstOrder;
  out.spec.kind = OdeClass::HomogeneousFirstOrder;
  out.spec.variable = variable;
  out.spec.unknown = dependent;
  out.spec.homogeneous_ratio = f_of_v;
  return true;
}

/**
 * @details Tenta classificar uma equação de primeira ordem extraindo sua forma e testando, em ordem, exata, linear, separável, Bernoulli e homogênea.
 * @param eq equação a classificar
 * @param dependent símbolo dependente
 * @param variable variável independente
 * @param out resultado a preencher
 * @return true somente quando uma das famílias de primeira ordem fecha.
 */
bool ode_classify_try_first_order(const Expression& eq, const Expression& dependent,
                                  const Expression& variable, OdeClassificationResult& out) {
  const Expression norm = ode_classify_fold_disguises(
      ode_classify_preexpand_tree(eq, dependent, variable).first, dependent);
  const FirstOrderShape shape = ode_classify_extract_first_order(norm, dependent);
  if (!shape.ok) return false;
  if (ode_classify_try_exact(shape, dependent, variable, out)) return true;
  Expression slope = make_mul({number(-1), shape.rest});
  if (!expr_equal(shape.coeff, number(1)))
    slope = make_mul({slope, make_pow(shape.coeff, number(-1))});
  if (ode_classify_try_linear_slope(slope, dependent, variable, out)) return true;
  if (ode_classify_try_separable(slope, dependent, variable, out)) return true;
  if (ode_classify_try_bernoulli(slope, dependent, variable, out)) return true;
  if (ode_classify_try_homogeneous(slope, dependent, variable, out)) return true;
  return false;
}

/* Classificação das classes ligadas por sintaxe. NÃO é detecção universal: fora daqui devolve
 * ok=false com motivo tipado (OdeClassificationReason), em vez de chutar classe e publicar família errada.
 * 'variable' é a independente da Equação: entra só para a detecção Cauchy-Euler (coeficientes a_k·x^k).
 * [R6] Orquestração fina: coleta (collect_ode_terms) + decisão (decide_ode_class) — a lógica
 * mora nas duas fases; esta função só liga uma à outra. Quando a coleta linear falha,
 * o fallback de primeira ordem tenta separável/linear-slope/Bernoulli/homogênea/exata. */
OdeClassificationResult classify_ode_equation(const Expression& eq, const Expression& dependent,
                                       const Expression& variable) {
  OdeClassificationResult out;
  out.spec.variable = variable;
  const OdeTermCollection collection = collect_ode_terms(eq, dependent, variable);
  decide_ode_class(out, collection, variable);
  if (!out.ok) ode_classify_try_first_order(eq, dependent, variable, out);
  return out;
}

ClassificationDecision classify_ode_equation_decision(const Expression& eq,
                                                       const Expression& dependent,
                                                       const Expression& variable) {
  // S-06 (face aditiva): traduz o resultado legado para a decisão-valor.
  // `ok` NÃO é copiado — accepted() deriva de spec.kind, e todo detector
  // que aceita atribui um kind concreto (17/17 sites de out.ok = true).
  // A ordem dos detectores é a de classify_ode_equation, intacta.
  const OdeClassificationResult legacy = classify_ode_equation(eq, dependent, variable);
  ClassificationDecision decision;
  decision.reason = legacy.reason;
  decision.spec = legacy.spec;
  decision.cond_nonzero = legacy.cond_nonzero;
  return decision;
}
}  // namespace symmath



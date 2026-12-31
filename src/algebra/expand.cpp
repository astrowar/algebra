// Expand / ExpandAll — expansão algébrica real (distributiva).
//
// Construída SOBRE internal/poly_canon (forma canônica única): o polinômio inteiro é normalizado
// com canon_polynomial + registro de átomos e reconstruído em forma expandida. Formas fora do
// domínio polinomial (expoente fraco/negativo, Extended, Apply, Numeric aproximado...) são átomos
// honestos: permanecem intactos. Budget local contém explosão; ESTOURO NÃO rejeita a entrada —
// devolve-se expansão parcial via descida estrutural (limitação não é invalidade).
#include "symmath/algebra/expand.hpp"
#include "algebra/expand_detail.hpp"

#include <functional>
#include <utility>
#include <vector>

#include "internal/conditional_rules.hpp"  // [C-F09] log_decomposition: única disciplina de positividade do log
#include "algebra/arith_fold.hpp"   // calc_detail::merge_power_factors: agrupamento de potências (dono único)
#include "algebra/expand_factor_detail.hpp"
#include "internal/ast_args.hpp"
#include "internal/node_build.hpp"
#include "internal/poly_canon.hpp"  // canon_flatten (post-pass de fusão de potências)

namespace symmath {

namespace {

/**
 * @details Expande (a + resto)^n por binômio de Newton quando o canon recusa a base.
 * @param base Base somada.
 * @param exponent Expoente inteiro não negativo.
 * @param assumptions Hipóteses da expansão.
 * @return Expansão binomial para 2 ≤ n ≤ 64; nullopt fora do padrão ou teto.
 */
std::optional<Expression> expand_binomial_add_pow(const Expression& base, const Expression& exponent,
                                              const Assumptions& assumptions) {
  const auto n = exponent.try_rational();
  if (!n || !n->is_integer() || n->is_negative() || !n->numerator().fits_long_long())
    return std::nullopt;
  const long long count = n->numerator().to_long_long();
  if (count < 2 || count > 64) return std::nullopt;   // teto anti-soufflement (mesma classe do canon)
  std::vector<Expression> terms;
  canon_flatten(base, identity_of(AlgebraicNodeType::Add), terms);
  if (terms.size() < 2) return std::nullopt;
  std::vector<Expression> sum_terms;
  Integer coeff = Integer{1};   // C(count, k), iterado com divisão exata
  for (long long k = 0; k <= count; ++k) {
    std::vector<Expression> factors;
    if (coeff != Integer{1}) factors.push_back(number(coeff));
    if (k > 0) factors.push_back(expand(make_pow(terms.front(), number(k)), assumptions));
    if (count - k > 0) {
      Expression rest = terms.size() == 2 ? terms.back() : make_add(std::vector<Expression>(terms.begin() + 1, terms.end()));
      factors.push_back(expand(make_pow(rest, number(count - k)), assumptions));
    }
    sum_terms.push_back(factors.size() == 1 ? factors.front() : make_mul(factors));
    coeff = coeff * Integer{count - k} / Integer{k + 1};   // C(n,k+1) = C(n,k)·(n−k)/(k+1)
  }
  return expand(make_add(sum_terms), assumptions);
}

/**
 * @details [C-F07] `expand_power_base`: distribui potência sobre a BASE.
 *  (i) expoente inteiro negativo sobre Add: recíproca da expansão binomial positiva;
 *  (ii) expoente simbólico sobre Mul monomial (fatores literais racionais positivos
 *      ou símbolos): (a·b)^z = a^z·b^z (classe clássica de expand_power_base);
 *  (iii) base literal racional positiva com expoente Add: 2^(a+b) = 2^a·2^b.
 * Fora dessas formas: nullopt (o chamador segue para binomial/forma intacta).
 */
// --- Rationalização de Pow(Add, -n) em P + Q*sqrt(d) -------------------------
// Bounded: n em 1..64 (teto do binômio), expansão de Pow(Add, n) só é
// aceita quando colapsa em P + Q*sqrt(d) com P, Q racionais e d
// quadrado-livre racional positivo; senão nullopt (sem palpite) e o
// chamador cai na recíproca da expansão (C-F07). Só chamada na entrada
// pública de expand() (Pow no topo, ou filhos diretos de um Add no topo).
bool squarefree_decomp_integer_ll(long long n, long long& square_part, long long& kernel) {
  if (n <= 0 || n > 100'000'000LL) return false;
  square_part = 1;
  kernel = 1;
  long long rest = n;
  for (long long d = 2; d * d <= rest; ++d) {
    int exponent = 0;
    while (rest % d == 0) { rest /= d; ++exponent; }
    if (exponent % 2 != 0) kernel *= d;
    for (int i = 0; i < exponent / 2; ++i) square_part *= d;
  }
  if (rest > 1) kernel *= rest;
  return true;
}

bool squarefree_decomp_rational(const Rational& value, Rational& square_part, Rational& kernel) {
  if (value.sign() <= 0 || !value.numerator().fits_long_long() ||
      !value.denominator().fits_long_long())
    return false;
  long long sn = 0, kn = 0, sd = 0, kd = 0;
  if (!squarefree_decomp_integer_ll(value.numerator().to_long_long(), sn, kn) ||
      !squarefree_decomp_integer_ll(value.denominator().to_long_long(), sd, kd))
    return false;
  square_part = Rational(sn, sd);
  kernel = Rational(kn, kd);
  return true;
}

std::optional<Rational> rational_pow_ll(const Rational& base, long long exponent) {
  if (exponent < 0 || exponent > 64) return std::nullopt;
  Rational acc{1};
  for (long long i = 0; i < exponent; ++i) acc = canon_rat_mul(acc, base);
  return acc;
}

// Pow(racional, m/2) ou Pow(racional, inteiro) como coeff * sqrt(d), d quadrado-livre.
bool parse_radical_pow_term(const Expression& factor, Rational& coeff, Rational& d) {
  if (factor.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(factor) != 2)
    return false;
  const auto base = ast_arg_at(factor, 0).try_rational();
  const auto exponent = ast_arg_at(factor, 1).try_rational();
  if (!base || !exponent) return false;
  if (exponent->is_integer()) {
    if (!exponent->numerator().fits_long_long()) return false;
    const auto value = rational_pow_ll(*base, exponent->numerator().to_long_long());
    if (!value) return false;
    coeff = *value;
    d = Rational{1};
    return true;
  }
  if (exponent->denominator() != Integer{2} || !exponent->numerator().fits_long_long())
    return false;
  const long long m = exponent->numerator().to_long_long();
  if (m < 0 || m > 128 || base->sign() <= 0) return false;
  Rational s, kernel;
  if (!squarefree_decomp_rational(*base, s, kernel)) return false;
  const auto power_part = rational_pow_ll(*base, m / 2);
  if (!power_part) return false;
  coeff = (m % 2 != 0) ? canon_rat_mul(*power_part, s) : *power_part;
  d = (m % 2 != 0) ? kernel : Rational{1};
  return true;
}

// Um termo expandido como coeff * sqrt(d) (d == 1: termo racional).
bool parse_expanded_radical_term(const Expression& term, Rational& coeff, Rational& d) {
  if (const auto value = term.try_rational()) {
    coeff = *value;
    d = Rational{1};
    return true;
  }
  if (term.type() == identity_of(AlgebraicNodeType::Pow)) return parse_radical_pow_term(term, coeff, d);
  if (term.type() != identity_of(AlgebraicNodeType::Mul)) return false;
  std::vector<Expression> factors;
  canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
  coeff = Rational{1};
  d = Rational{1};
  bool saw_radical = false;
  for (const Expression& factor : factors) {
    if (const auto value = factor.try_rational()) {
      coeff = canon_rat_mul(coeff, *value);
      continue;
    }
    Rational factor_coeff, factor_d;
    if (!parse_radical_pow_term(factor, factor_coeff, factor_d)) return false;
    if (factor_d != Rational{1}) {
      if (saw_radical) return false;
      saw_radical = true;
      d = factor_d;
    }
    coeff = canon_rat_mul(coeff, factor_coeff);
  }
  return true;
}

bool collect_two_term_radical(const Expression& expanded, Rational& p, Rational& q, Rational& d) {
  std::vector<Expression> terms;
  if (expanded.type() == identity_of(AlgebraicNodeType::Add))
    canon_flatten(expanded, identity_of(AlgebraicNodeType::Add), terms);
  else
    terms.push_back(expanded);
  p = Rational{};
  q = Rational{};
  d = Rational{1};
  bool have_d = false;
  for (const Expression& term : terms) {
    Rational coeff, term_d;
    if (!parse_expanded_radical_term(term, coeff, term_d)) return false;
    if (term_d == Rational{1}) {
      p = canon_rat_add(p, coeff);
    } else if (!have_d) {
      have_d = true;
      d = term_d;
      q = coeff;
    } else if (term_d == d) {
      q = canon_rat_add(q, coeff);
    } else {
      return false;   // segundo radical distinto: fora da forma P + Q*sqrt(d)
    }
  }
  if (!have_d) q = Rational{};
  return true;
}

std::optional<Expression> rationalize_negative_add_pow(const Expression& base,
                                                       const Expression& exponent,
                                                       const Assumptions& assumptions) {
  const auto n = exponent.try_rational();
  if (!n || !n->is_integer() || !n->is_negative() || !n->numerator().fits_long_long())
    return std::nullopt;
  const long long count = -n->numerator().to_long_long();
  if (count < 1 || count > 64) return std::nullopt;
  if (base.type() != identity_of(AlgebraicNodeType::Add)) return std::nullopt;
  const Expression expanded = expand(make_pow(base, number(count)), assumptions);
  if (expanded.is_null()) return std::nullopt;
  Rational p, q, d;
  if (!collect_two_term_radical(expanded, p, q, d)) return std::nullopt;
  if (q.is_zero()) {
    if (p.is_zero()) return std::nullopt;
    const auto reciprocal = canon_rat_div(Rational{1}, p);
    return reciprocal ? std::optional<Expression>{canon_rat_expr(*reciprocal)} : std::nullopt;
  }
  const Rational denom = canon_rat_sub(canon_rat_mul(p, p), canon_rat_mul(d, canon_rat_mul(q, q)));
  if (denom.is_zero()) return std::nullopt;
  const auto inv_denom = canon_rat_div(Rational{1}, denom);
  if (!inv_denom) return std::nullopt;
  const Expression sqrt_d = make_pow(canon_rat_expr(d), rational(1, 2));
  const Expression radical_term = make_mul({canon_rat_expr(canon_rat_neg(q)), sqrt_d});
  const Expression numerator = p.is_zero() ? radical_term
                                           : make_add({canon_rat_expr(p), radical_term});
  if (denom == Rational{1}) return expand(numerator, assumptions);
  return expand(make_mul({canon_rat_expr(*inv_denom), numerator}), assumptions);
}

// Caso (i) da família: recíproca de binômio. Só na ENTRADA pública de expand()
// — dentro de differentiate/hessian expandir Pow(Add,-n) destrói a estrutura
// que rational_reduce combina por base comum (medido: hessiana 641→1238 B).
std::optional<Expression> expand_power_base_add_reciprocal(const Expression& base,
                                                       const Expression& exponent,
                                                       const Assumptions& assumptions) {
  if (const auto n = exponent.try_rational(); n && n->is_integer() && n->is_negative() &&
      base.type() == identity_of(AlgebraicNodeType::Add)) {
    if (const auto rationalized = rationalize_negative_add_pow(base, exponent, assumptions))
      return rationalized;
    const Expression expanded = expand(make_pow(base, canon_rat_expr(canon_rat_neg(*n))), assumptions);
    return expanded.is_null() ? std::nullopt : std::optional<Expression>{make_pow(expanded, number(-1))};
  }
  return std::nullopt;
}

// [C-F08] Potência de meia-inteiro sobre Add: (u)^(n+1/2) = (u)^n · (u)^(1/2)
// com n inteiro >= 1; o fator inteiro expande por binômio e distribui sobre o
// radical. q = 1/2 (n = 0) e q negativo ficam intactos (ausência honesta).
std::optional<Expression> expand_half_integer_add_power(const Expression& base,
                                                    const Expression& exponent,
                                                    const Assumptions& assumptions) {
  const auto q = exponent.try_rational();
  if (!q || q->denominator() != Integer{2} || (q->numerator() % Integer{2}) != Integer{1} ||
      q->numerator() < Integer{3})
    return std::nullopt;
  if (base.type() != identity_of(AlgebraicNodeType::Add)) return std::nullopt;
  // REVIEW(defect)[UNCERTAIN]: expand_half_integer_add_power with exponent numerator > LLONG_MAX -> to_long_long() without a fits_long_long check; expected nullopt/refusal (other helpers guard huge/LLONG_MIN exponents). Could not verify Integer::to_long_long behaviour for out-of-range values.
  const long long n = (q->numerator().to_long_long() - 1) / 2;   // q = n + 1/2
  const Expression polynomial = expand(make_pow(base, number(n)), assumptions);
  if (polynomial.is_null()) return std::nullopt;
  return expand(make_mul({polynomial, make_pow(base, rational(1, 2))}), assumptions);
}

std::optional<Expression> expand_power_base(const Expression& base, const Expression& exponent,
                                            const Assumptions& assumptions) {
  if (!exponent.try_rational() && base.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors;
    canon_flatten(base, identity_of(AlgebraicNodeType::Mul), factors);
    if (factors.size() < 2) return std::nullopt;
    // Expoente inteiro: (a·b)^n = a^n·b^n para qualquer base (sem hipótese).
    const bool integer_exponent = assumptions.has_integer(exponent);
    if (integer_exponent) {
      std::vector<Expression> raised;
      for (const Expression& factor : factors)
        raised.push_back(expand(make_pow(factor, exponent), assumptions));
      return std::optional<Expression>{expand(make_mul(raised), assumptions)};
    }
    // Expoente não provado inteiro: (a·b)^z = a^z·b^z só vale se todos os fatores forem
    // provadamente POSITIVOS (ou um deles é descascado: (p·r)^z = p^z·r^z para p > 0 no
    // ramo principal, ex. (2*y)^z = 2^z·y^z). Símbolo nu NÃO é prova de positividade:
    // (x*y)^z -> x^z·y^z é errado em x=y=-1, z=1/2 (1 vs -1). Sobram os fatores não
    // positivos como um único Pow — nunca se duplica a regra sobre eles.
    std::vector<Expression> positive_factors;
    std::vector<Expression> rest_factors;
    for (const Expression& factor : factors) {
      const bool positive = assumptions.has_positive(factor) ||
                            (factor.try_rational() && factor.try_rational()->sign() > 0);
      (positive ? positive_factors : rest_factors).push_back(factor);
    }
    if (positive_factors.empty() || rest_factors.empty()) return std::nullopt;
    const Expression positive_product = positive_factors.size() == 1
                                           ? positive_factors.front()
                                           : make_mul(positive_factors);
    const Expression rest_product = rest_factors.size() == 1 ? rest_factors.front() : make_mul(rest_factors);
    return std::optional<Expression>{expand(
        make_mul({expand(make_pow(positive_product, exponent), assumptions),
                  expand(make_pow(rest_product, exponent), assumptions)}),
        assumptions)};
  }
  if (base.type() == identity_of(NumericNodeType::Rational) && base.rational_value().sign() > 0 &&
      exponent.type() == identity_of(AlgebraicNodeType::Add)) {
    std::vector<Expression> terms;
    canon_flatten(exponent, identity_of(AlgebraicNodeType::Add), terms);
    if (terms.size() < 2) return std::nullopt;
    std::vector<Expression> factors;
    for (const Expression& term : terms) factors.push_back(expand(make_pow(base, term), assumptions));
    // Sem expand() final: recombinaria 2^a·2^b em 2^(a+b) (combine_powers), desfazendo a regra.
    return std::optional<Expression>{make_mul(factors)};
  }
  return std::nullopt;
}

/**
 * @details Expande os filhos de um nó preservando apenas cabeças Add, Mul e Pow.
 * @param expression Nó expandido.
 * @param assumptions Hipóteses da expansão.
 * @return Nó reconstruído com filhos expandidos; Fn, Lambda e demais formas intactas.
 */
Expression expand_children(const Expression& expression, const Assumptions& assumptions) {
  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expression.type().family) {
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expression.type().subtype)) {
        case AlgebraicNodeType::Add: {
          std::vector<Expression> terms;
          for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
            terms.push_back(expand(ast_arg_at(expression, i), assumptions));
          return make_add(terms);
        }
        case AlgebraicNodeType::Mul: {
          std::vector<Expression> factors;
          for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
            factors.push_back(expand(ast_arg_at(expression, i), assumptions));
          // Distribui sobre Add (identidade de anel, incondicional): este fallback só roda
          // quando o canon polinomial recusa a entrada (expoente negativo, Complex, radical),
          // e sem isto (a+b)·m⁻¹ ficava fatorado. Cada termo volta por expand() para dobrar.
          for (std::size_t i = 0; i < factors.size(); ++i) {
            if (factors[i].type() != identity_of(AlgebraicNodeType::Add)) continue;
            std::vector<Expression> terms;
            for (std::size_t j = 0; j < ast_arg_count(factors[i]); ++j) {
              std::vector<Expression> rest;
              for (std::size_t k = 0; k < factors.size(); ++k)
                if (k != i) rest.push_back(factors[k]);
              rest.push_back(ast_arg_at(factors[i], j));
              terms.push_back(expand(make_mul(rest), assumptions));
            }
            return make_add(terms);
          }
          return make_mul(factors);
        }
        case AlgebraicNodeType::Pow: {
          if (ast_arg_count(expression) != 2) return expression;
          const Expression base = expand(ast_arg_at(expression, 0), assumptions);
          const Expression exponent = ast_arg_at(expression, 1);
          // Mesma distribuição do expand_node: potência inteira >= 0 sobre produto
          // (fallback do expand quando o canon recusa o fator radical, ex. (√2·x)^2).
          if (const auto n = exponent.try_rational();
              n && n->is_integer() && !n->is_negative() && base.type() == identity_of(AlgebraicNodeType::Mul)) {
            std::vector<Expression> factors;
            canon_flatten(base, identity_of(AlgebraicNodeType::Mul), factors);
            std::vector<Expression> raised;
            for (const Expression& factor : factors)
              raised.push_back(expand(make_pow(factor, exponent), assumptions));
            return expand(make_mul(raised), assumptions);
          }
          if (const auto power_base = expand_power_base(base, exponent, assumptions)) return *power_base;
          if (const auto half = expand_half_integer_add_power(base, exponent, assumptions)) return *half;
          if (const auto binomial = expand_binomial_add_pow(base, exponent, assumptions)) return *binomial;
          return make_pow(base, exponent);
        }
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expression.type().subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Approximate:
          return expression;   // átomo honesto: nada a distribuir aqui
        case NumericNodeType::Complex:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expression.type().subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant:
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expression.type().subtype)) {
        case FunctionalNodeType::Fn:
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expression.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(expression.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(expression.type().subtype)) {
        case CalculusNodeType::Derivative:
        case CalculusNodeType::Integral:
        case CalculusNodeType::Limit:
        case CalculusNodeType::Sum:
        case CalculusNodeType::Product:
        case CalculusNodeType::Series:
        case CalculusNodeType::Count: break;
      }
      break;
    case NodeFamily::LinearAlgebra:
      switch (static_cast<LinearAlgebraNodeType>(expression.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(expression.type().subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  return expression;  // fora do padrão: entrada preservada
}

/**
 * @details Expande uma expressão bottom-up aplicando a expansão canônica no nó remontado.
 * @param expression Expressão expandida.
 * @param assumptions Hipóteses da expansão.
 * @return Forma expandida recursivamente, incluindo dentro de potências e produtos aninhados.
 */
Expression expand_node(const Expression& expression, const Assumptions& assumptions) {
  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expression.type().family) {
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expression.type().subtype)) {
        case AlgebraicNodeType::Add: {
          std::vector<Expression> terms;
          for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
            terms.push_back(expand_node(ast_arg_at(expression, i), assumptions));
          return expand(make_add(terms), assumptions);
        }
        case AlgebraicNodeType::Mul: {
          std::vector<Expression> factors;
          for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
            factors.push_back(expand_node(ast_arg_at(expression, i), assumptions));
          return expand(make_mul(factors), assumptions);
        }
        case AlgebraicNodeType::Pow: {
          if (ast_arg_count(expression) != 2) return expression;
          const Expression base = expand_node(ast_arg_at(expression, 0), assumptions);
          const Expression exponent = ast_arg_at(expression, 1);
          // Potência inteira >= 0 sobre produto: (a·b)^n = a^n·b^n é produto iterado —
          // identidade incondicional (mesma classe da torre de fold_pow). Sem isto,
          // expand((√2·x)^2) ficava intacto (poly_canon recusa 2^(1/2) como fator),
          // e solve((√2·x)^2-1==0) caía em recusa sem ver a forma monomial 2x²-1.
          if (const auto n = exponent.try_rational();
              n && n->is_integer() && !n->is_negative() && base.type() == identity_of(AlgebraicNodeType::Mul)) {
            std::vector<Expression> factors;
            canon_flatten(base, identity_of(AlgebraicNodeType::Mul), factors);
            std::vector<Expression> raised;
            for (const Expression& factor : factors)
              raised.push_back(expand_node(make_pow(factor, exponent), assumptions));
            return expand(make_mul(raised), assumptions);
          }
          if (const auto power_base = expand_power_base(base, exponent, assumptions)) return *power_base;
          if (const auto half = expand_half_integer_add_power(base, exponent, assumptions)) return *half;
          if (const auto binomial = expand_binomial_add_pow(base, exponent, assumptions)) return *binomial;
          return expand(make_pow(base, exponent), assumptions);
        }
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expression.type().subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Approximate:
          return expression;
        case NumericNodeType::Complex:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expression.type().subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant:
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expression.type().subtype)) {
        case FunctionalNodeType::Fn:
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expression.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(expression.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(expression.type().subtype)) {
        case CalculusNodeType::Derivative:
        case CalculusNodeType::Integral:
        case CalculusNodeType::Limit:
        case CalculusNodeType::Sum:
        case CalculusNodeType::Product:
        case CalculusNodeType::Series:
        case CalculusNodeType::Count: break;
      }
      break;
    case NodeFamily::LinearAlgebra:
      switch (static_cast<LinearAlgebraNodeType>(expression.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(expression.type().subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  return expression;  // fora do padrão: entrada preservada
}

}  // namespace

/**
 * @details Funde potências da mesma base somando ou multiplicando expoentes gerais.
 * @param expression Expressão normalizada.
 * @param assumptions Hipóteses da expansão.
 * @return Forma com potências da mesma base fundidas; entrada preservada fora do padrão.
 */
Expression combine_powers(const Expression& expression, const Assumptions& assumptions) {
  if (expression.is_null()) return expression;
  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expression.type().family) {
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expression.type().subtype)) {
        case AlgebraicNodeType::Add: {
          std::vector<Expression> arguments;
          arguments.reserve(ast_arg_count(expression));
          bool changed = false;
          for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
            const Expression arg = ast_arg_at(expression, i);
            const Expression next = combine_powers(arg, assumptions);
            changed = changed || next.node() != arg.node();  // identidade do no (nao expr_equal)
            arguments.push_back(next);
          }
          if (!changed) return expression;   // [PERF] sem rebuild quando nada mudou
          return Expression(rebuild_node(expression, arguments, "expand/combine_powers"));
        }
        case AlgebraicNodeType::Pow: {
          if (ast_arg_count(expression) != 2) return expression;
          const Expression base = combine_powers(ast_arg_at(expression, 0), assumptions);
          const Expression exponent = combine_powers(ast_arg_at(expression, 1), assumptions);
          if (expr_equal(exponent, number(0))) {
            // 0^0 fica intacto (política DEC-09): só bases não-nulas dobram para 1.
            // [FIXED-BUG-DAS-01] dobra exata: base simbólica com expoente 0 vira 1
            // nesta camada (a camada canônica DEC-09=A permanece em poly_canon).
            if (const auto lb = base.try_rational(); lb && lb->is_zero())
              return make_pow(base, exponent);
            return number(1);
          }
          if (expr_equal(exponent, number(1))) return base;
          // Torre só com base interna NÃO-Mul: colapsar (w^e)^m → w^(e·m) com w produto muda a
          // forma que o provador de resíduo (ode_exact::expand_monomials) indexa por base
          // estrutural — medido: Riccati yp=1 perdia a prova (w^(-1)·w^(-1) → w^(-2) distribuído).
          if (base.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(base) == 2 &&
              ast_arg_at(base, 0).type() != identity_of(AlgebraicNodeType::Mul)) {
            if (const auto m = exponent.try_rational(); m && m->is_integer()) {
              // canon_rat_expr (não to_long_long): expoente inteiro gigante (ex.: 10^30)
              // não trap — o expand do Mul dobra em aritmética racional, como fold_pow.
              const Expression merged = expand(
                  make_mul({ast_arg_at(base, 1), canon_rat_expr(*m)}), assumptions);
              if (!merged.is_null())
                return combine_powers(make_pow(ast_arg_at(base, 0), merged), assumptions);
            }
          }
          if (base.node() == ast_arg_at(expression, 0).node() && exponent.node() == ast_arg_at(expression, 1).node())
            return expression;   // [PERF] sem make_pow quando base/expoente intactos (apos torre)
          return make_pow(base, exponent);
        }
        case AlgebraicNodeType::Mul: {
          // Fatores já normalizados recursivamente; o agrupamento de potências é o dono
          // único calc_detail::merge_power_factors (mesma regra do fold_product), com as
          // guardas deste post-pass: base Mul preservada, fator nu só em grupo Pow e
          // absorção de fração unitária. Soma de expoentes via expand() (não-nulo).
          std::vector<Expression> factors;
          factors.reserve(ast_arg_count(expression));
          canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
          std::vector<Expression> normalized;
          normalized.reserve(factors.size());
          for (const Expression& factor : factors) normalized.push_back(combine_powers(factor, assumptions));
          const auto merged = calc_detail::merge_power_factors(
              normalized,
              [assumptions](const Expression& a, const Expression& b) -> std::optional<Expression> {
                const Expression sum = expand(make_add({a, b}), assumptions);
                return sum.is_null() ? std::nullopt : std::optional<Expression>(sum);
              },
              /*preserve_mul_base=*/true, /*absorb_unitary_fractions=*/true, /*fold_result=*/false);
          if (!merged) return expression;   // nada fundiu: forma original intacta
          if (merged->empty()) return number(1);
          return merged->size() == 1 ? merged->front() : make_mul(*merged);
        }
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expression.type().subtype)) {
        case FunctionalNodeType::Fn: {
          std::vector<Expression> arguments;
          for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
            arguments.push_back(combine_powers(ast_arg_at(expression, i), assumptions));
          return Expression(rebuild_node(expression, arguments, "expand/combine_powers"));
        }
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expression.type().subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Approximate:
          return expression;
        case NumericNodeType::Complex:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expression.type().subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant:
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expression.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(expression.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(expression.type().subtype)) {
        case CalculusNodeType::Derivative:
        case CalculusNodeType::Integral:
        case CalculusNodeType::Limit:
        case CalculusNodeType::Sum:
        case CalculusNodeType::Product:
        case CalculusNodeType::Series:
        case CalculusNodeType::Count: break;
      }
      break;
    case NodeFamily::LinearAlgebra:
      switch (static_cast<LinearAlgebraNodeType>(expression.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(expression.type().subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  return expression;  // fora do padrão: entrada preservada
}

/**
 * @details Expande o nível superior de uma expressão.
 * @param expression Expressão expandida.
 * @param assumptions Hipóteses da expansão.
 * @return Forma expandida normalizada e com potências fundidas; fora da normalização, expansão dos filhos.
 */
// Profundidade do expand() público: a recíproca de binômio (caso i) só vale
// na chamada inicial — recursões de expand_children chamam expand() nos
// filhos e expandi-la quebraria Pow(Add,-n) embutido (hessiana/rational_reduce).
thread_local int expand_depth = 0;

Expression expand(const Expression& expression, const Assumptions& assumptions) {
  const bool outermost = expand_depth == 0;
  ++expand_depth;
  struct DepthGuard {
    ~DepthGuard() { --expand_depth; }
  } guard;
  // [C-F07] expand_power_base na entrada: o caminho de normalização trata
  // expoentes simbólicos/Add como átomos e nunca chegaria aos sítios de Pow.
  if (expression.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expression) == 2) {
    if (outermost)
      if (const auto reciprocal = expand_power_base_add_reciprocal(ast_arg_at(expression, 0),
                                                               ast_arg_at(expression, 1), assumptions))
        return *reciprocal;
    if (const auto power_base = expand_power_base(ast_arg_at(expression, 0),
                                                   ast_arg_at(expression, 1), assumptions))
      return *power_base;
  }
  // [C-F07, preservado] Rationalização só na entrada pública: filhos diretos
  // de um Add no topo (a soma de conjugados) — nunca em recursões de
  // expand_children (depth > 0), que preservam Pow(Add,-n) embutido.
  if (outermost && expression.type() == identity_of(AlgebraicNodeType::Add) && ast_arg_count(expression) >= 2) {
    std::vector<Expression> rebuilt;
    rebuilt.reserve(ast_arg_count(expression));
    bool changed = false;
    for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
      const Expression child = ast_arg_at(expression, i);
      Expression replacement = child;
      if (child.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(child) == 2)
        if (const auto rationalized =
                rationalize_negative_add_pow(ast_arg_at(child, 0), ast_arg_at(child, 1), assumptions))
          replacement = *rationalized;
      changed = changed || replacement != child;
      rebuilt.push_back(replacement);
    }
    if (changed) {
      // Rationalized children are already Adds (P + Q*sqrt(d)): flatten
      // them (and expand the remaining children) so the like terms
      // combine — expand() alone leaves duplicate P / Q terms uncombined.
      std::vector<Expression> flat;
      for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
        const Expression& child = rebuilt[i];
        const bool was_rationalized = child != ast_arg_at(expression, i);
        const Expression expanded_child = was_rationalized ? child : expand(child, assumptions);
        if (expanded_child.type() == identity_of(AlgebraicNodeType::Add))
          for (std::size_t j = 0; j < ast_arg_count(expanded_child); ++j)
            flat.push_back(ast_arg_at(expanded_child, j));
        else
          flat.push_back(expanded_child);
      }
      return calc_detail::fold_exact(make_add(flat));
    }
  }
  const auto normalized = ef::normalize(expression, assumptions);
  if (normalized) {
    const auto rebuilt = ef::rebuild(normalized->poly, normalized->atoms);
    if (rebuilt) return combine_powers(*rebuilt, assumptions);
  }
  return combine_powers(expand_children(expression, assumptions), assumptions);
}

/**
 * @details Expande o nível superior de uma expressão com hipóteses vazias.
 * @param expression Expressão expandida.
 * @return Resultado de expand(expression, Assumptions{}).
 */
Expression expand(const Expression& expression) { return expand(expression, Assumptions{}); }

/**
 * @details Expande recursivamente todas as subestruturas sob hipóteses.
 * @param expression Expressão expandida.
 * @param assumptions Hipóteses da expansão.
 * @return Forma recursivamente expandida.
 */
Expression expand_all(const Expression& expression, const Assumptions& assumptions) {
  return expand_node(expression, assumptions);
}

/**
 * @details Expande recursivamente todas as subestruturas com hipóteses vazias.
 * @param expression Expressão expandida.
 * @return Resultado de expand_all(expression, Assumptions{}).
 */
Expression expand_all(const Expression& expression) {
  return expand_all(expression, Assumptions{});
}

/**
 * @details Relata a expansão de nível superior sob hipóteses com canal estruturado de recusa.
 * @param expression Expressão expandida.
 * @param assumptions Hipóteses da expansão.
 * @return FrontierReport com a expansão em sucesso; entrada nula é a única recusa, InvalidArgument "null_expression".
 */
FrontierReport expand_report(const Expression& expression, const Assumptions& assumptions) {
  if (expression.is_null())
    return FrontierReport{Expression(), FailureKind::InvalidArgument, FailureDetail::NullExpression};
  return FrontierReport{expand(expression, assumptions), FailureKind::None, FailureDetail::None};
}

/**
 * @details Relata a expansão de nível superior com canal estruturado de recusa.
 * @param expression Expressão expandida.
 * @return Resultado de expand_report(expression, Assumptions{}).
 */
FrontierReport expand_report(const Expression& expression) {
  return expand_report(expression, Assumptions{});
}

/**
 * @details Relata a expansão recursiva sob hipóteses com canal estruturado de recusa.
 * @param expression Expressão expandida.
 * @param assumptions Hipóteses da expansão.
 * @return FrontierReport com a expansão em sucesso; entrada nula é a única recusa, InvalidArgument "null_expression".
 */
FrontierReport expand_all_report(const Expression& expression, const Assumptions& assumptions) {
  if (expression.is_null())
    return FrontierReport{Expression(), FailureKind::InvalidArgument, FailureDetail::NullExpression};
  return FrontierReport{expand_all(expression, assumptions), FailureKind::None, FailureDetail::None};
}

/**
 * @details Relata a expansão recursiva com canal estruturado de recusa.
 * @param expression Expressão expandida.
 * @return Resultado de expand_all_report(expression, Assumptions{}).
 */
FrontierReport expand_all_report(const Expression& expression) {
  return expand_all_report(expression, Assumptions{});
}

// --- [C-F22] expand(expr, Modulus{p}) ------------------------------------------
// Expansao sobre Q pela maquinaria existente (expand() -> CanonPoly) e SO DEPOIS
// reducao dos coeficientes racionais modulo p primo, residuo em [0, p). Nao ha
// dominio GF(p) no CanonPoly: o kernel continua unico sobre Q. Expoentes,
// Pow e atomos nao-polinomiais (Fn, simbolos) nao sao coeficientes e ficam
// intactos; so Add/Mul/Rational da forma ja expandida sao percorridos.
// Coeficiente a/b com p primo e b nao divisivel por p reduz a a*b^{-1} mod p
// (Fermat); b divisivel por p nao tem resíduo — recusa nomeada no report.
namespace {

enum class ModulusPrimeVerdict { Prime, NotPrime, BudgetExceeded };

/**
 * @details Primalidade por trial division impar, com orcamento nomeado.
 * @param p Valor a testar (o chamador separa p <= 1).
 * @return Veredito: BudgetExceeded ao estourar o orcamento, sem palpite.
 */
ModulusPrimeVerdict modulus_prime_verdict(long long p) {
  if (p == 2) return ModulusPrimeVerdict::Prime;
  if ((p % 2) == 0) return ModulusPrimeVerdict::NotPrime;
  long long tested = 0;
  constexpr long long kTrialDivisionBudget = 10'000'000;
  for (long long d = 3; d <= p / d; d += 2) {
    if (++tested > kTrialDivisionBudget) return ModulusPrimeVerdict::BudgetExceeded;
    if ((p % d) == 0) return ModulusPrimeVerdict::NotPrime;
  }
  return ModulusPrimeVerdict::Prime;
}

/**
 * @details Residuo euclidiano de um Integer em [0, p) (p > 0).
 * @param value Valor reduzido.
 * @param p Modulo positivo.
 * @return Residuo nao negativo.
 */
Integer euclidean_residue(const Integer& value, const Integer& p) {
  Integer residue = value % p;
  if (residue.is_negative()) residue = residue + p;
  return residue;
}

/**
 * @details Potencia modular exata por quadrados binarios (Integer, sem overflow).
 * @param base Base (qualquer Integer).
 * @param exponent Expoente nao negativo.
 * @param p Modulo positivo.
 * @return base^exponent em [0, p).
 */
Integer mod_pow_integer(Integer base, long long exponent, const Integer& p) {
  Integer result(1);
  base = euclidean_residue(base, p);
  while (exponent > 0) {
    if ((exponent & 1LL) != 0) result = (result * base) % p;
    base = (base * base) % p;
    exponent >>= 1;
  }
  return result;
}

/**
 * @details Reduz um coeficiente racional a/b modulo o primo p (residuo em [0, p)).
 * @param coefficient Coeficiente racional.
 * @param p Primo validado.
 * @param bad_denominator Marcado quando p divide b (sem inverso em F_p).
 * @return number(residuo); o racional original quando bad_denominator.
 */
Expression reduce_rational_mod_p(const Rational& coefficient, long long p,
                                 bool& bad_denominator) {
  const Integer p_int(p);
  const Integer denominator_residue = euclidean_residue(coefficient.denominator(), p_int);
  if (denominator_residue.is_zero()) {
    bad_denominator = true;
    return rational(coefficient.numerator(), coefficient.denominator());
  }
  // p primo e denominador coprimo de p: inverso por Fermat, a^(p-2) mod p.
  const Integer inverse = mod_pow_integer(denominator_residue, p - 2, p_int);
  const Integer numerator_residue = euclidean_residue(coefficient.numerator(), p_int);
  const Integer residue = (numerator_residue * inverse) % p_int;
  return number(residue.to_long_long());  // residuo em [0, p): cabe em long long
}

/**
 * @details Reduz os coeficientes de uma forma JA expandida modulo p, sobre Add/Mul.
 * @param expression Forma expandida sobre Q.
 * @param p Primo validado.
 * @param bad_denominator Marcado quando algum denominador e divisivel por p.
 * @return Forma com coeficientes reduzidos (termos nulos removidos); Pow/atomos intactos.
 */
Expression reduce_expanded_mod_p(const Expression& expression, long long p,
                                 bool& bad_denominator) {
  if (expression.is_null()) return expression;
  if (const auto coefficient = expression.try_rational())
    return reduce_rational_mod_p(*coefficient, p, bad_denominator);
  if (expression.type() == identity_of(AlgebraicNodeType::Add)) {
    std::vector<Expression> terms;
    for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
      Expression term = reduce_expanded_mod_p(ast_arg_at(expression, i), p, bad_denominator);
      if (const auto value = term.try_rational())
        if (value->is_zero()) continue;
      terms.push_back(term);
    }
    if (terms.empty()) return number(0);
    if (terms.size() == 1) return terms.front();
    return make_add(terms);
  }
  if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors;
    for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
      Expression factor = reduce_expanded_mod_p(ast_arg_at(expression, i), p, bad_denominator);
      if (const auto value = factor.try_rational()) {
        if (value->is_zero()) return number(0);
        if (value->is_one()) continue;
      }
      factors.push_back(factor);
    }
    if (factors.empty()) return number(1);
    if (factors.size() == 1) return factors.front();
    return make_mul(factors);
  }
  return expression;  // Pow / atomos: expoente e nao-coeficiente, intactos
}

}  // namespace

/**
 * @details Relata a expansão módulo primo com canal estruturado de recusa.
 * @param expression Expressão expandida.
 * @param modulus Módulo primo.
 * @return FrontierReport com a forma reduzida em sucesso; sob recusa, `.expression` ecoa a entrada.
 */
FrontierReport expand_report(const Expression& expression, Modulus modulus) {
  if (expression.is_null())
    return FrontierReport{Expression(), FailureKind::InvalidArgument, FailureDetail::NullExpression};
  if (modulus.p <= 1)
    return FrontierReport{expression, FailureKind::InvalidArgument, FailureDetail::ModulusLeOne};
  switch (modulus_prime_verdict(modulus.p)) {
    case ModulusPrimeVerdict::NotPrime:
      return FrontierReport{expression, FailureKind::InvalidArgument, FailureDetail::ModulusNotPrime};
    case ModulusPrimeVerdict::BudgetExceeded:
      return FrontierReport{expression, FailureKind::ResourceLimit,
                            FailureDetail::ModulusPrimalityBudgetExceeded};
    case ModulusPrimeVerdict::Prime: break;
  }
  bool bad_denominator = false;
  const Expression reduced = reduce_expanded_mod_p(expand(expression), modulus.p, bad_denominator);
  if (bad_denominator)
    return FrontierReport{expression, FailureKind::InvalidArgument,
                          FailureDetail::ModulusDenominatorNotInvertible};
  return FrontierReport{reduced, FailureKind::None, FailureDetail::None};
}

/**
 * @details Expande sobre Q e reduz os coeficientes modulo o primo `p`.
 * @param expression Expressão expandida.
 * @param modulus Módulo primo.
 * @return Forma reduzida em sucesso; entrada inalterada sob recusa (ver expand_report).
 */
Expression expand(const Expression& expression, Modulus modulus) {
  return expand_report(expression, modulus).expression;
}

// --- PiecewiseExpand ----------------------------------------------------------
// Distribui aritmetica sobre os casos do Piecewise (medido no oraculo 12.3:
// 2*Piecewise[{{x,x>0},{-x,x<=0}}] -> Piecewise[{{-2x,x<=0}},2x]; aqui as
// condicoes e a ordem dos casos sao PRESERVADAS — nao se move o ultimo caso
// para `otherwise`, que seria uma reordenacao sem ganho semantico). Cada caso
// e representado por (has_condition, condition, value): o `otherwise` e um
// caso sem condicao, o que unifica a distribuicao e o produto cartesiano.
namespace {

struct PwCase {
  bool has_condition = false;
  std::optional<Expression> condition;   // vazio quando !has_condition (caso padrão)
  Expression value;
};

/**
 * @details Divide os argumentos de um Piecewise em pares condição/valor e caso padrão.
 * @param expression Nó Piecewise dividido.
 * @param cases Destino dos casos.
 * @return true quando o nó é Piecewise com pares válidos; false caso contrário.
 */
std::optional<std::vector<PwCase>> split_piecewise(const Expression& expression) {
  if (!is_piecewise(expression)) return std::nullopt;
  const std::size_t arg_count = ast_arg_count(expression);
  if (arg_count == 0) return std::nullopt;
  const std::size_t pair_count = arg_count % 2u == 1u ? arg_count - 1u : arg_count;
  if (pair_count == 0u) return std::nullopt;
  std::vector<PwCase> cases;
  for (std::size_t i = 0; i < pair_count; i += 2u)
    cases.push_back(PwCase{true, std::optional<Expression>{ast_arg_at(expression, i)},
                           ast_arg_at(expression, i + 1u)});
  if (arg_count % 2u == 1u)
    cases.push_back(PwCase{false, std::nullopt, ast_arg_at(expression, arg_count - 1)});
  return cases;
}

/**
 * @details Reconstrói um Piecewise a partir de casos com e sem condição.
 * @param cases Casos preservados na ordem recebida.
 * @return Piecewise com os pares condição/valor e o caso padrão, quando presente.
 */
Expression rebuild_piecewise(const std::vector<PwCase>& cases) {
  std::vector<Expression> pairs;
  Expression otherwise;
  for (const PwCase& c : cases) {
    if (c.has_condition && c.condition) {
      pairs.push_back(*c.condition);
      pairs.push_back(c.value);
    } else {
      otherwise = c.value;
    }
  }
  return piecewise(pairs, otherwise);
}

/**
 * @details Aplica outros operandos aos valores de casos de um Piecewise por soma ou produto.
 * @param others Operandos aplicados a cada valor de caso.
 * @param value Valor de caso.
 * @param mul true para produto; false para soma.
 * @return Valor do caso combinado com os outros operandos, com termos nulos removidos na soma e coeficientes racionais dobrados no produto.
 */
Expression apply_others(const std::vector<Expression>& others, const Expression& value,
                        bool mul) {
  // Achatamento de mesma cabeca + dobra de coeficiente racional no Mul: o
  // valor do caso ja pode ser Mul/Add (ex.: -x e mul(-1,x)) e make_* nao
  // achata nem dobra, entao o splice e a dobra acontecem aqui. Valor primeiro:
  // e a ordem que as fabricas canonicas (mul/add) produzem em uso normal.
  std::vector<Expression> terms;
  // Splice RECURSIVO: mul(mul(-1,x), 2) (produto de Piecewise) achata em dois niveis.
  const std::function<void(const Expression&)> splice = [&](const Expression& term) {
    if ((mul && term.type() == identity_of(AlgebraicNodeType::Mul)) || (!mul && term.type() == identity_of(AlgebraicNodeType::Add))) {
      for (std::size_t i = 0; i < ast_arg_count(term); ++i) splice(ast_arg_at(term, i));
    } else {
      terms.push_back(term);
    }
  };
  splice(value);
  for (const Expression& other : others) splice(other);
  if (!mul) {
    std::vector<Expression> nonzero_terms;
    for (const Expression& term : terms) {
      const auto rat = term.try_rational();
      if (!rat.has_value() || !rat->is_zero()) nonzero_terms.push_back(term);
    }
    if (nonzero_terms.empty()) return number(0);
    return nonzero_terms.size() == 1u ? nonzero_terms.front() : make_add(nonzero_terms);
  }
  Rational coefficient(1);
  std::vector<Expression> non_numeric;
  for (const Expression& term : terms) {
    if (const auto rat = term.try_rational()) {
      coefficient = Rational(coefficient.numerator() * rat->numerator(),
                             coefficient.denominator() * rat->denominator());
    } else {
      non_numeric.push_back(term);
    }
  }
  std::vector<Expression> out;
  if (coefficient != Rational(1)) {
    out.push_back(rational(coefficient.numerator(), coefficient.denominator()));
  }
  out.insert(out.end(), non_numeric.begin(), non_numeric.end());
  if (out.size() == 1u) return out.front();
  return make_mul(out);
}

/**
 * @details Distribui uma soma sobre os casos de um Piecewise.
 * @param cases Casos do Piecewise.
 * @param others Demais operandos da soma.
 * @return Piecewise com cada valor combinado somatoriamente com os outros operandos.
 */
Expression distribute_add(const std::vector<PwCase>& cases,
                          const std::vector<Expression>& others) {
  std::vector<PwCase> out;
  for (const PwCase& c : cases)
    out.push_back(PwCase{c.has_condition, c.condition, apply_others(others, c.value, false)});
  return rebuild_piecewise(out);
}

/**
 * @details Distribui um produto sobre os casos de um Piecewise.
 * @param cases Casos do Piecewise.
 * @param others Demais fatores do produto.
 * @return Piecewise com cada valor combinado multiplicativamente com os outros fatores.
 */
Expression distribute_mul(const std::vector<PwCase>& cases,
                          const std::vector<Expression>& others) {
  std::vector<PwCase> out;
  for (const PwCase& c : cases)
    out.push_back(PwCase{c.has_condition, c.condition, apply_others(others, c.value, true)});
  return rebuild_piecewise(out);
}

/**
 * @details Combina dois Piecewise por produto cartesiano de casos.
 * @param left Primeiro Piecewise.
 * @param right Segundo Piecewise.
 * @return Casos combinados com condições por cond_and e valores multiplicados.
 */
std::vector<PwCase> combine_piecewise(const std::vector<PwCase>& left,
                                      const std::vector<PwCase>& right) {
  std::vector<PwCase> out;
  for (const PwCase& a : left) {
    for (const PwCase& b : right) {
      PwCase merged;
      merged.has_condition = a.has_condition || b.has_condition;
      merged.condition = (a.has_condition && b.has_condition && a.condition && b.condition)
                             ? std::optional<Expression>{cond_and({*a.condition, *b.condition})}
                             : (a.condition ? a.condition : b.condition);
      merged.value = mul({a.value, b.value});
      out.push_back(std::move(merged));
    }
  }
  return out;
}

/**
 * @details Combina dois Piecewise por produto cartesiano de casos para uma soma.
 * @param left Primeiro Piecewise.
 * @param right Segundo Piecewise.
 * @return Casos combinados com condições por cond_and e valores somados (com
 * achatamento de Adds e remoção de zeros, via apply_others).
 */
std::vector<PwCase> combine_piecewise_add(const std::vector<PwCase>& left,
                                          const std::vector<PwCase>& right) {
  std::vector<PwCase> out;
  for (const PwCase& a : left) {
    for (const PwCase& b : right) {
      PwCase merged;
      merged.has_condition = a.has_condition || b.has_condition;
      merged.condition = (a.has_condition && b.has_condition && a.condition && b.condition)
                             ? std::optional<Expression>{cond_and({*a.condition, *b.condition})}
                             : (a.condition ? a.condition : b.condition);
      merged.value = apply_others({b.value}, a.value, false);
      out.push_back(std::move(merged));
    }
  }
  return out;
}

/**
 * @details Expande recursivamente um nó Piecewise distribuindo Add, Mul e potências inteiras não negativas sobre seus casos.
 * @param expression Nó a expandir.
 * @return Nó expandido preservando condições e o caso padrão; entrada preservada quando nenhuma distribuição se aplica.
 */
Expression piecewise_expand_node(const Expression& expression) {
  if (expression.is_null()) return expression;
  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  // Hold/Inactive nunca descem; demais (Fn/List/Lambda/Apply/...) descem e remontam.
  switch (expression.type().family) {
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(expression.type().subtype)) {
        case StructuralNodeType::Piecewise: {
          std::vector<Expression> expanded;
          for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
            expanded.push_back(piecewise_expand_node(ast_arg_at(expression, i)));
          // Reconstroi sobre os args ja expandidos, preservando pares/otherwise.
          std::vector<Expression> pairs;
          Expression otherwise;
          const std::size_t pair_count = expanded.size() % 2u == 1u ? expanded.size() - 1u : expanded.size();
          for (std::size_t i = 0; i < pair_count; i += 2u) {
            pairs.push_back(expanded[i]);
            pairs.push_back(expanded[i + 1u]);
          }
          if (expanded.size() % 2u == 1u) otherwise = expanded.back();
          return piecewise(pairs, otherwise);
        }
        case StructuralNodeType::List:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expression.type().subtype)) {
        case AlgebraicNodeType::Add: {
          std::vector<Expression> children;
          for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
            children.push_back(piecewise_expand_node(ast_arg_at(expression, i)));
          // Distribui TODOS os Piecewise no topo por produto cartesiano
          // (como o caso Mul), depois soma os operandos restantes.
          std::vector<PwCase> acc;
          std::vector<Expression> others;
          bool have_piecewise = false;
          for (const Expression& child : children) {
            const auto cases = split_piecewise(child);
            if (cases) {
              acc = have_piecewise ? combine_piecewise_add(acc, *cases) : *cases;
              have_piecewise = true;
            } else {
              others.push_back(child);
            }
          }
          if (have_piecewise) return distribute_add(acc, others);
          return children.size() == 1u ? children.front() : make_add(children);
        }
        case AlgebraicNodeType::Mul: {
          std::vector<Expression> children;
          for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
            children.push_back(piecewise_expand_node(ast_arg_at(expression, i)));
          std::vector<PwCase> acc;
          std::vector<Expression> others;
          bool have_piecewise = false;
          for (const Expression& child : children) {
            const auto cases = split_piecewise(child);
            if (cases) {
              acc = have_piecewise ? combine_piecewise(acc, *cases) : *cases;
              have_piecewise = true;
            } else {
              others.push_back(child);
            }
          }
          if (have_piecewise) return distribute_mul(acc, others);
          return children.size() == 1u ? children.front() : make_mul(children);
        }
        case AlgebraicNodeType::Pow: {
          if (ast_arg_count(expression) != 2u) return expression;
          const Expression base = piecewise_expand_node(ast_arg_at(expression, 0));
          const Expression exponent = piecewise_expand_node(ast_arg_at(expression, 1));
          const auto cases = split_piecewise(base);
          const auto exp_value = exponent.try_rational();
          if (is_piecewise(base) && cases && exp_value.has_value() &&
              exp_value->is_integer() && !exp_value->is_negative()) {
            std::vector<PwCase> out;
            for (const PwCase& c : *cases) {
              Expression mapped;
              const auto inner = c.value.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(c.value) == 2u
                                     ? ast_arg_at(c.value, 1).try_rational()
                                     : std::nullopt;
              if (inner.has_value() && inner->is_integer()) {
                // (v^m)^n -> v^(m*n) com expoentes inteiros literais.
                const Rational combined(inner->numerator() * exp_value->numerator(),
                                        inner->denominator() * exp_value->denominator());
                mapped = pow(ast_arg_at(c.value, 0),
                             rational(combined.numerator(), combined.denominator()));
              } else if (c.value.try_rational().has_value()) {
                mapped = expand(pow(c.value, exponent));  // dobra constante: 0^2 -> 0
              } else {
                mapped = pow(c.value, exponent);
              }
              out.push_back(PwCase{c.has_condition, c.condition, std::move(mapped)});
            }
            return rebuild_piecewise(out);
          }
          return pow(base, exponent);
        }
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expression.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
          return expression;  // invólucros: nunca desce nos argumentos
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expression.type().subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Complex:
        case NumericNodeType::Approximate:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expression.type().subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant:
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expression.type().subtype)) {
        case FunctionalNodeType::Fn:
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(expression.type().subtype)) {
        case CalculusNodeType::Derivative:
        case CalculusNodeType::Integral:
        case CalculusNodeType::Limit:
        case CalculusNodeType::Sum:
        case CalculusNodeType::Product:
        case CalculusNodeType::Series:
        case CalculusNodeType::Count: break;
      }
      break;
    case NodeFamily::LinearAlgebra:
      switch (static_cast<LinearAlgebraNodeType>(expression.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(expression.type().subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  // Demais (Fn/List/Lambda/Apply/...): desce nos filhos e remonta
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
    const Expression arg = ast_arg_at(expression, i);
    Expression next = piecewise_expand_node(arg);
    changed = changed || next != arg;
    children.push_back(std::move(next));
  }
  return changed ? Expression(rebuild_node(expression, children, "piecewise_expand"))
                 : expression;
}

}  // namespace

/**
 * @details Expande a aritmética sobre os casos de um Piecewise.
 * @param expression Expressão expandida.
 * @return Piecewise expandido com condições preservadas; entrada nula devolve nula.
 */
Expression piecewise_expand(const Expression& expression) {
  if (expression.is_null()) return expression;
  return piecewise_expand_node(expression);
}

// [C-F09] expand_log: percorre a árvore decompondo Log sob hipóteses de
// positividade via log_decomposition (dono único). Sem hipótese, o nó Log
// permanece intacto; filhos são processados recursivamente.
Expression expand_log(const Expression& expression, const Assumptions& assumptions) {
  if (expression.is_null() || ast_arg_count(expression) == 0) return expression;
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
    const Expression child = ast_arg_at(expression, i);
    const Expression next = expand_log(child, assumptions);
    changed = changed || next != child;
    children.push_back(next);
  }
  const Expression rebuilt = changed ? Expression(rebuild_node(expression, children, "expand_log"))
                                     : expression;
  if (rebuilt.type() == identity_of(FunctionalNodeType::Fn) && rebuilt.fn_kind() == FnKind::Log &&
      ast_arg_count(rebuilt) == 1) {
    CanonBudget budget{512};
    if (const auto decomposed = log_decomposition(ast_arg_at(rebuilt, 0), assumptions, budget))
      return *decomposed;
  }
  return rebuilt;
}

}  // namespace symmath
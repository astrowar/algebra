// Integração imediata básica (FASE 4b) — tabela estrutural + substituição linear simples.
//
// ARQUITETURA (decisões documentadas):
//   * a TABELA propõe: cada linha é um par (forma estrutural -> primitiva por formula padrao);
//   * a DERIVACAO confirma: todo candidato so vira Closed se passa na verificacao independente
//     calc_detail::confirms_antiderivative (differentiate publico + expand + equivalent), o
//     criterio oficial de docs/proposta_suite_matematica.md. Tabela errada NAO publica resultado;
//     forma fora da tabela devolve Unevaluated honesto — jamais resultado fabricado.
//   * ConstantPolicy (GeneratedParameters): NamedConstant incrusta "+C"; IndexedConstants incrusta
//     "C#n" deterministico via IdentifierGenerator (next_generator sai avancado); None omite.
//     A constante nunca interfere nas integrais definidas (cancela na diferenca F(b)-F(a)).
//   * convencao log: integrar 1/x devolve log(x) (ramo principal, valendo para x > 0). O nucleo
//     nao carrega |x| dentro de Log nem dominios declarados; a convencao fica registrada aqui.
//   * fora do escopo deliberado (gaps do relatorio): partes/reducao (x*sin x, 2x*e^(x^2)),
//     fracoes parciais gerais, limites simbolicos e valor principal de Cauchy — tudo isso devolve
//     ausencia estruturada, nunca palpite. Consequentemente options.principal_value/conditions
//    /assumptions ainda nao tem efeito observavel nesta fase (documentado).
#include "symmath/calculus/integrate.hpp"

#include "calc_detail.hpp"
#include "internal/poly_canon.hpp"

#include "symmath/algebra/expand.hpp"
#include "symmath/calculus/differentiate.hpp"
#include "symmath/core/trap.hpp"

#include <optional>
#include <vector>

namespace symmath {

namespace {

using calc_detail::AffineShape;
using calc_detail::affine_shape;
using calc_detail::confirms_antiderivative;
using calc_detail::free_of;
using calc_detail::scale_by;

constexpr int kMaxDepth = 16;

IntegrationResult missing(FailureKind kind) {
  IntegrationResult result;
  // "motor não resolveu" é o status documentado do header para ausência calculada; o motivo
  // estruturado (FailureKind) carrega o porquê. Nunca fica Unresolved silencioso.
  result.status = IntegrationStatus::Unevaluated;
  result.failure = kind;
  return result;
}

// Inverso exato de racional; recusa alto quando o denominador é zero (improvável aqui: slopes
// afins já chegam não-nulos, mas ausência honesta custa nada).
Rational one_over(const Rational& value) {
  const auto inverse = canon_rat_div(Rational{1}, value);
  if (!inverse) reject("integrate: coeficiente com denominador nulo");
  return *inverse;
}

// --- política de constante (GeneratedParameters) -------------------------------------------

IntegrationResult resolved(Expression primitive, const IntegrateOptions& options) {
  IntegrationResult result;
  result.status = IntegrationStatus::Closed;   // chega aqui somente após confirmação por derivação
  switch (options.constants) {
    case ConstantPolicy::None:
      result.value = primitive;
      break;
    case ConstantPolicy::NamedConstant:
      result.value = make_add({primitive, symbol("C")});
      result.has_free_constant = true;
      break;
    case ConstantPolicy::IndexedConstants: {
      const IdentifierGenerator generator(Identifier("C"), 1);   // determinístico, sem estado
      result.value = make_add({primitive, symbol(generator.generate())});
      result.has_free_constant = true;
      result.next_generator = generator.advance();
      break;
    }
  }
  return result;
}

// --- linhas da tabela ------------------------------------------------------------------------

// Primitiva elementar por FnKind sobre argumento QUALQUER (sem fator de cadeia): a linha direta
// exige arg == x; a substituição linear simples divides pelo slope de arg = a*x + b.
std::optional<Expression> elementary_primitive(FnKind kind, const Expression& arg) {
  switch (kind) {
    case FnKind::Sin:  return scale_by(number(-1), cos(arg));
    case FnKind::Cos:  return sin(arg);
    case FnKind::Tan:  return scale_by(number(-1), log(cos(arg)));   // ∫tan = -log(cos)
    case FnKind::Exp:  return exp(arg);
    case FnKind::Sinh: return make_fn(FnKind::Cosh, {arg});   // sem fábrica pública sinh/cosh
    case FnKind::Cosh: return make_fn(FnKind::Sinh, {arg});   // construtores tipados do núcleo
    // ∫tanh = log(cosh): identidade tanh ≡ sinh/cosh entregue pelo motor de identidades faz o
    // oráculo oficial provar a derivação (d log(cosh u)·u' ≡ tanh·u'). G&R 2.01-24/2.41.
    case FnKind::Tanh: return log(make_fn(FnKind::Cosh, {arg}));
    default:           return std::nullopt;                          // fora da tabela: ausência
  }
}

std::optional<Expression> integrate_node(const Expression& e, const Expression& x, int depth);

// ∫c dx = c·x para toda forma livre de x (zero dobra para 0; símbolo constante vira c·x).
std::optional<Expression> row_constant(const Expression& e, const Expression& x) {
  return calc_detail::fold_exact(make_mul({e, x}));
}

// ∫(f+g) = ∫f + ∫g: soma achatada, recursão por termo; qualquer termo sem linha → ausência.
std::optional<Expression> row_sum(const Expression& e, const Expression& x, int depth) {
  std::vector<Expression> terms;
  canon_flatten(e, NodeType::Add, terms);
  std::vector<Expression> primitives;
  for (const auto& term : terms) {
    const auto part = integrate_node(term, x, depth + 1);
    if (!part) return std::nullopt;
    primitives.push_back(*part);
  }
  return make_add(primitives);
}

// Escalares constantes saem do produto; UM núcleo não-constant é recursivo. Dois núcleos
// (produto genuíno, ex. x·sin x) exigiria partes — fora do escopo: ausência honesta.
std::optional<Expression> row_scaled(const Expression& e, const Expression& x, int depth) {
  std::vector<Expression> factors;
  canon_flatten(e, NodeType::Mul, factors);
  std::vector<Expression> constants;
  std::optional<Expression> core;
  for (const auto& factor : factors) {
    if (free_of(factor, x)) {
      constants.push_back(factor);
      continue;
    }
    if (core) return std::nullopt;              // segundo núcleo: produto real, sem partes
    core = factor;
  }
  if (!core || core->type() == NodeType::Rational) return std::nullopt;   // constante pura
  const auto primitive_core = integrate_node(*core, x, depth + 1);
  if (!primitive_core) return std::nullopt;
  return scale_by(calc_detail::fold_exact(make_mul(constants)), *primitive_core);
}

// ∫x^n dx = x^(n+1)/(n+1) (n ≠ −1) e ∫dx/x = log(x); base afim u=ax+b divide pelo slope.
std::optional<Expression> row_power(const Expression& e, const Expression& x) {
  const auto args = e.args();
  if (args.size() != 2) return std::nullopt;
  const auto exponent = args[1].try_rational();
  if (!exponent) return std::nullopt;                        // expoente simbólico: fora
  const bool direct = expr_equal(args[0], x);
  std::optional<AffineShape> shape;
  if (!direct) {
    shape = affine_shape(args[0], x);
    if (!shape) return std::nullopt;                         // base não é afim em x
  }
  const Rational slope = direct ? Rational{1} : shape->slope;
  if (*exponent == Rational{-1})
    return scale_by(canon_rat_expr(one_over(slope)), log(args[0]));
  const Rational shifted = canon_rat_add(*exponent, Rational{1});
  const Rational coefficient = canon_rat_mul(one_over(shifted), one_over(slope));
  return scale_by(canon_rat_expr(coefficient), make_pow(args[0], canon_rat_expr(shifted)));
}

// Decomposição de um produto em numeradores + UM denominador reciprocado (Pow(q,-1)).
struct ReciprocalShape {
  std::vector<Expression> numerators;
  Expression denominator;
};

std::optional<ReciprocalShape> split_reciprocal(const Expression& e) {
  const Rational minus_one{-1};
  std::vector<Expression> factors;
  if (e.type() == NodeType::Mul) canon_flatten(e, NodeType::Mul, factors);
  else factors.push_back(e);
  ReciprocalShape shape;
  std::optional<Expression> denominator;
  for (const auto& factor : factors) {
    const auto power = factor.type() == NodeType::Pow ? factor.args()[1].try_rational()
                                                      : std::nullopt;
    const bool reciprocal = power && *power == minus_one;
    if (reciprocal && denominator) return std::nullopt;      // dois polos: fora do escopo
    if (reciprocal) {
      denominator = factor.args()[0];
      continue;
    }
    shape.numerators.push_back(factor);
  }
  if (!denominator) return std::nullopt;
  shape.denominator = *denominator;
  return shape;
}

// numer ≟ c · den': mesma base de monômios com coeficientes estritamente proporcionais.
// Única regra de proporção do módulo, lida pela camada canônica compartilhada (poly_canon).
std::optional<Rational> proportional_scale(const Expression& numer, const Expression& den_prime) {
  CanonBudget budget{512};
  const auto lhs = canon_polynomial(expand(numer), Assumptions{}, budget);
  const auto rhs = canon_polynomial(expand(den_prime), Assumptions{}, budget);
  if (!lhs || !rhs || canon_is_zero(*rhs) || lhs->size() != rhs->size()) return std::nullopt;
  std::optional<Rational> ratio;
  auto left_it = lhs->begin();
  auto right_it = rhs->begin();
  for (; left_it != lhs->end(); ++left_it, ++right_it) {
    if (left_it->first != right_it->first || right_it->second.is_zero()) return std::nullopt;
    const auto step = canon_rat_div(left_it->second, right_it->second);
    if (!step) return std::nullopt;
    if (ratio && *ratio != *step) return std::nullopt;
    ratio = step;
  }
  return ratio;
}

// Fórmula ∫f'/f = log(f) com f polinomial: cobre ∫dx/x, ∫dx/(ax+b) e ∫2x/(x²+1) (tsv R03-003).
// O denominador é derivado pelo differentiate() PÚBLICO — nenhuma segunda verdade derivativa.
std::optional<Expression> row_log_ratio(const Expression& e, const Expression& x) {
  const auto reciprocal = split_reciprocal(e);
  if (!reciprocal) return std::nullopt;
  const ReciprocalShape& shape = *reciprocal;
  const Expression numer = shape.numerators.empty()
                               ? number(1)
                               : calc_detail::fold_exact(make_mul(shape.numerators));
  const Expression den_prime = differentiate(shape.denominator, x);
  if (den_prime.is_null()) return std::nullopt;
  const auto scale = proportional_scale(numer, den_prime);
  if (!scale) return std::nullopt;
  return scale_by(canon_rat_expr(*scale), log(shape.denominator));
}

// Forma de um termo quadrático: Pow(u,2) puro ou Mul{coeficiente racional > 0, Pow(u,2)}.
// Devolve (base u, multiplicador); coeficiente negativo/nulo ou fatores não numéricos → nullopt
// (1 − m²u² é território de parciais/log — fora desta linha; ausência honesta).
std::optional<std::pair<Expression, Rational>> quadratic_term_shape(const Expression& term) {
  const Rational two{2};
  const Rational one{1};
  if (term.type() == NodeType::Pow) {
    const auto power = term.args()[1].try_rational();
    if (power && *power == two) return std::make_pair(term.args()[0], one);
    return std::nullopt;
  }
  if (term.type() != NodeType::Mul) return std::nullopt;
  std::vector<Expression> factors;
  canon_flatten(term, NodeType::Mul, factors);
  std::optional<Expression> base;
  Rational coefficient{1};
  for (const auto& factor : factors) {
    const auto power = factor.type() == NodeType::Pow ? factor.args()[1].try_rational()
                                                      : std::nullopt;
    if (power && *power == two) {
      if (base) return std::nullopt;                 // dois quadrados: fora do escopo
      base = factor.args()[0];
      continue;
    }
    const auto rat = factor.try_rational();
    if (!rat) return std::nullopt;
    coefficient = canon_rat_mul(coefficient, *rat);
  }
  if (!base || coefficient.is_negative() || coefficient.is_zero()) return std::nullopt;
  return std::make_pair(*base, coefficient);
}

// Raiz quadrada inteira EXATA por busca binária em inteiros (determinística, sem float).
std::optional<long long> exact_isqrt(long long value) {
  if (value < 0) return std::nullopt;
  long long low = 0;
  long long high = value;
  while (low < high) {
    const long long mid = low + (high - low + 1) / 2;
    if (mid > 0 && mid > value / mid) high = mid - 1;
    else low = mid;
  }
  return low * low == value ? std::optional<long long>{low} : std::nullopt;
}

// Raiz racional exata de r ≥ 0: numerador e denominador ambos quadrados perfeitos. O que não
// dobra exatamente devolve ausência — nunca aproximação float (política fold_exact do módulo).
std::optional<Rational> rational_square_root(const Rational& value) {
  if (value.is_negative()) return std::nullopt;
  const auto& num = value.numerator();
  const auto& den = value.denominator();
  if (!num.fits_long_long() || !den.fits_long_long()) return std::nullopt;
  const auto root_num = exact_isqrt(num.to_long_long());
  const auto root_den = exact_isqrt(den.to_long_long());
  if (!root_num || !root_den || *root_den == 0) return std::nullopt;
  return Rational{*root_num, *root_den};   // construtor explícito (long long, long long)
}

// Denominador lido como par POSITIVO A + B·u² (A, B racionais > 0, u base qualquer): o expoente
// quadrático vem de quadratic_term_shape e a constante geral generaliza a forma unitária antiga
// 1 + m²u² (G&R 2.141/2.124, z₂ com ab > 0). Constante não-positive ou forma estranha → nullopt.
struct ScaledQuadratic {
  Rational a_coeff;   // constante A > 0
  Expression base;    // base u do termo quadrático
  Rational b_coeff;   // coeficiente B > 0 de u²
};

std::optional<ScaledQuadratic> scaled_quadratic_denominator(const Expression& den) {
  if (den.type() != NodeType::Add) return std::nullopt;
  const auto terms = den.args();
  if (terms.size() != 2) return std::nullopt;
  for (std::size_t slot = 0; slot < 2; ++slot) {
    const auto constant = terms[1 - slot].try_rational();
    if (!constant || constant->is_zero() || constant->is_negative()) continue;
    const auto quad = quadratic_term_shape(terms[slot]);
    if (!quad) return std::nullopt;
    return ScaledQuadratic{*constant, quad->first, quad->second};
  }
  return std::nullopt;
}

// Fórmula ∫du/(A+B·u²) GENERALIZADA: k = √(B/A) racional EXATO e u = a·x+b afim ⇒
// primitiva atan(k·u)/(a·A·k). Cobre 1/(x²+1), 1/((x+1)²+1) (tsv R07-006), 1/(1+m²x²) e
// 1/(a²+x²) (G&R 2.141/2.124, ex. 1/(9+x²) = atan(x/3)/3). √(B/A) irracional (ex. 1/(1+2x²)
// pede √2) permanece AUSÊNCIA honesta — nunca aproximação (política fold_exact do módulo).
std::optional<Expression> row_atan(const Expression& e, const Expression& x) {
  const auto reciprocal = split_reciprocal(e);
  if (!reciprocal || !reciprocal->numerators.empty()) return std::nullopt;
  const auto denom = scaled_quadratic_denominator(reciprocal->denominator);
  if (!denom) return std::nullopt;
  const auto affine = affine_shape(denom->base, x);
  if (!affine) return std::nullopt;
  const auto ratio = canon_rat_div(denom->b_coeff, denom->a_coeff);
  const auto root = ratio ? rational_square_root(*ratio) : std::nullopt;
  if (!root) return std::nullopt;                        // √ irracional: ausência honesta
  const Expression inner = calc_detail::fold_exact(make_mul({canon_rat_expr(*root), denom->base}));
  const Rational divisor = canon_rat_mul(affine->slope, canon_rat_mul(denom->a_coeff, *root));
  return scale_by(canon_rat_expr(one_over(divisor)),
                  make_fn(FnKind::ArcTan, {inner}));   // atan: sem fábrica pública no núcleo
}

// --- NÍVEL L4: substituição direta genérica u-sub f(g(x))·g′(x) --------------------------
// Estratégia (docs/integracao_roadmap.md nível 4): TESTE DE FORMA estrutural, sem exigir
// simplificação prévia. Um fator do produto é um NÚCLEO tabelado K(g) (Fn elementar ou Pow de
// expoente racional); o RESTO R deve ser proporcional à jacobiana g′ com razão RACIONAL s —
// a prova usa só a camada canônica compartilhada (mesma de proportional_scale). A proposta
// s·A(g) só publica se o ORÁCULO de derivação público confirmar (verified_primitive): forma
// estrutural propõe, derivação confirma — jamais palpite.

// Núcleo composto reconhecido em UM fator: {base g, primitiva A(g) com A′ = núcleo}.
struct CompositeKernel {
  Expression inner;            // g(x)
  Expression antiderivative;   // A(g) tratando g como variável
};

std::optional<CompositeKernel> composite_kernel(const Expression& factor) {
  if (factor.type() == NodeType::Fn) {
    const auto args = factor.args();
    if (args.size() != 1) return std::nullopt;
    const auto primitive = elementary_primitive(factor.fn_kind(), args[0]);
    if (!primitive) return std::nullopt;
    return CompositeKernel{args[0], *primitive};
  }
  if (factor.type() != NodeType::Pow) return std::nullopt;
  const auto args = factor.args();
  if (args.size() != 2) return std::nullopt;
  const auto power = args[1].try_rational();
  if (!power) return std::nullopt;                       // expoente simbólico: fora
  if (*power == Rational{-1}) return CompositeKernel{args[0], log(args[0])};
  const Rational shifted = canon_rat_add(*power, Rational{1});
  return CompositeKernel{args[0], scale_by(canon_rat_expr(one_over(shifted)),
                                           make_pow(args[0], canon_rat_expr(shifted)))};
}

// Proposta para um candidato a núcleo: resto R dos OUTROS fatores deve ser proporcional à
// jacobiana g′ com razão racional s ⇒ primitiva s·A(g). Sem prova de proporcionalidade, nada.
std::optional<Expression> composite_proposal(const std::vector<Expression>& factors,
                                             std::size_t kernel_index, const CompositeKernel& kernel,
                                             const Expression& x) {
  std::vector<Expression> rest;
  for (std::size_t i = 0; i < factors.size(); ++i)
    if (i != kernel_index) rest.push_back(factors[i]);
  const Expression remainder =
      rest.empty() ? number(1) : calc_detail::fold_exact(make_mul(rest));
  const Expression jacobian = differentiate(kernel.inner, x);
  if (jacobian.is_null()) return std::nullopt;
  const auto scale = proportional_scale(remainder, jacobian);
  if (!scale) return std::nullopt;
  return scale_by(canon_rat_expr(*scale), kernel.antiderivative);
}

// Produto com UM núcleo tabelado K(g) cujo resto casa com a jacobiana: tenta CADA fator como
// núcleo candidato e usa o primeiro proporcional (sen/cos² tem dois candidatos válidos em forma).
// Dois núcleos genuínos (x·sen x) ou jacobiana não proporcional caem em ausência honesta.
std::optional<Expression> row_composite(const Expression& e, const Expression& x) {
  std::vector<Expression> factors;
  canon_flatten(e, NodeType::Mul, factors);
  for (std::size_t i = 0; i < factors.size(); ++i) {
    const auto kernel = composite_kernel(factors[i]);
    if (!kernel) continue;
    if (const auto proposal = composite_proposal(factors, i, *kernel, x)) return proposal;
  }
  return std::nullopt;
}

// Dispositivo central: ordem das linhas por especialização (recíprocas antes do escalamento e da
// regra de potência generalistas) e limite de profundidade contra árvores patológicas.
std::optional<Expression> integrate_node(const Expression& e, const Expression& x, int depth) {
  if (e.is_null() || depth > kMaxDepth) return std::nullopt;
  if (free_of(e, x)) return row_constant(e, x);
  switch (e.type()) {
    case NodeType::Add: return row_sum(e, x, depth);
    case NodeType::Mul:
      if (const auto ratio = row_log_ratio(e, x)) return ratio;
      if (const auto atan_row = row_atan(e, x)) return atan_row;
      if (const auto composite = row_composite(e, x)) return composite;
      return row_scaled(e, x, depth);
    case NodeType::Pow:   // mesma precedência das recíprocas em forma Pow pura (x^-1 etc.)
      if (const auto ratio = row_log_ratio(e, x)) return ratio;
      if (const auto atan_row = row_atan(e, x)) return atan_row;
      return row_power(e, x);
    case NodeType::Symbol:   // ∫x dx = x²/2; símbolo outro já caiu em free_of acima
      return expr_equal(e, x) ? row_power(make_pow(x, number(1)), x) : std::nullopt;
    case NodeType::Fn: {
      const auto args = e.args();
      if (args.size() != 1) return std::nullopt;
      const auto body = elementary_primitive(e.fn_kind(), args[0]);
      if (!body) return std::nullopt;
      if (expr_equal(args[0], x)) return body;
      const auto affine = affine_shape(args[0], x);       // substituição linear simples
      if (!affine) return std::nullopt;
      return scale_by(canon_rat_expr(one_over(affine->slope)), *body);
    }
    default: return std::nullopt;                         // formas fora da tabela: ausência
  }
}

// Tabela propõe, derivação confirma: só.publica quando o candidato sobrevive ao oráculo.
std::optional<Expression> verified_primitive(const Expression& e, const Expression& x) {
  const auto candidate = integrate_node(e, x, 0);
  if (!candidate) return std::nullopt;
  if (!confirms_antiderivative(e, *candidate, x)) return std::nullopt;
  return candidate;
}

}  // namespace

const char* constant_policy_name(ConstantPolicy policy) {
  switch (policy) {
    case ConstantPolicy::NamedConstant: return "named-constant";   // GeneratedParameters -> C
    case ConstantPolicy::IndexedConstants: return "indexed";       // GeneratedParameters -> C[i]
    case ConstantPolicy::None: return "none";                      // GeneratedParameters -> None
  }
  return "?";
}

const char* antiderivative_domain_name(AntiderivativeDomain domain) {
  switch (domain) {
    case AntiderivativeDomain::Complex: return "complex";
    case AntiderivativeDomain::Real: return "real";
  }
  return "?";
}

const char* integration_status_name(IntegrationStatus status) {
  switch (status) {
    case IntegrationStatus::Unresolved: return "unresolved";
    case IntegrationStatus::Closed: return "closed";
    case IntegrationStatus::Conditional: return "conditional";
    case IntegrationStatus::ConditionalUnchecked: return "conditional-unchecked";
    case IntegrationStatus::PrincipalValueOnly: return "principal-value-only";
    case IntegrationStatus::Divergent: return "divergent";
    case IntegrationStatus::ProvenNonElementary: return "proven-non-elementary";
    case IntegrationStatus::Unevaluated: return "unevaluated";
  }
  return "?";
}

IntegrationResult integrate(const Expression& expression, const Expression& variable,
                            const IntegrateOptions& options) {
  if (expression.is_null() || variable.is_null()) reject("integrate: operando nulo");
  const auto primitive = verified_primitive(expression, variable);
  if (!primitive) return missing(FailureKind::NotSupported);   // Unevaluated honesto
  return resolved(*primitive, options);
}

// Definida por Fundamento do Cálculo: F(b) − F(a), exigindo frontiers RACIONAIS EXATOS e valores
// dobráveis exatamente. Singularidade interior (ex. 1/x em [-1,1]) cai automaticamente em
// ausência: log(−1) não dobra, então NÃO existe resultado atravessando polo — o valor principal
// de Cauchy (options.principal_value) segue fora desta fase (gap documentado).
IntegrationResult integrate_definite(const Expression& expression, const IteratedRange& range,
                                     const IntegrateOptions& options) {
  (void)options;   // a constante cancela em F(b)−F(a); políticas não alteram o valor numérico
  if (expression.is_null() || range.variable.is_null()) reject("integrate_definite: operando nulo");
  const auto primitive = verified_primitive(expression, range.variable);
  if (!primitive) return missing(FailureKind::NotSupported);
  const auto lower = range.lower.try_rational();
  const auto upper = range.upper.try_rational();
  if (!lower || !upper) return missing(FailureKind::NotSupported);   // limites simbólicos: engine
  const Expression at_lower = calc_detail::eval_at(*primitive, range.variable, range.lower);
  const Expression at_upper = calc_detail::eval_at(*primitive, range.variable, range.upper);
  const auto value_lower = at_lower.try_rational();
  const auto value_upper = at_upper.try_rational();
  if (!value_lower || !value_upper) return missing(FailureKind::NotSupported);
  IntegrationResult result;
  result.status = IntegrationStatus::Closed;
  result.value = canon_rat_expr(canon_rat_add(*value_upper, canon_rat_neg(*value_lower)));
  return result;
}

// Uma faixa delega à definida; múltiplas faixas iteradas precisam de avaliação simbólica aninhada
// (escopo do engine de limites) — permanecem ausentes até lá, com a ordem documentada preservada.
IntegrationResult integrate_iterated(const Expression& expression,
                                     const std::vector<IteratedRange>& ranges,
                                     const IntegrateOptions& options) {
  if (ranges.size() == 1) return integrate_definite(expression, ranges.front(), options);
  return missing(FailureKind::NotSupported);
}

}  // namespace symmath
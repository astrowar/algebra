// integrate_rows_composite.cpp — familia de metodos de primitiva (extraida do
// bloco anonimo de integrate.cpp). Ver include/symmath/calculus/integrate.hpp.
// Integração imediata básica (FASE 4b) — tabela estrutural + substituição linear simples.
// [log|·|] Primitivas recíprocas/lineares e frações parciais emitem log(|base|)
// (convenção do livro): a certificação pelo oráculo usa a perna guardada de
// confirms_antiderivative (nonzero(base) por base Abs), e as condições publicadas
// seguem em result.conditions via pole_conditions.
//
// ARQUITETURA (decisões documentadas):
//   * a TABELA propõe: cada linha é um par (forma estrutural -> primitiva por formula padrao);
//   * a DERIVACAO confirma: todo candidato so vira Closed se passa na verificacao independente
//     calc_detail::confirms_antiderivative (differentiate publico + expand + equivalent), o
//     criterio oficial COB-06. Tabela errada NAO publica resultado;
//     forma fora da tabela devolve Unevaluated honesto — jamais resultado fabricado.
//   * ConstantPolicy (GeneratedParameters): NamedConstant incrusta "+C"; IndexedConstants incrusta
//     "C#n" deterministico via IdentifierGenerator (next_generator sai avancado); None omite.
//     A constante nunca interfere nas integrais definidas (cancela na diferenca F(b)-F(a)).
//   * convencao log: primitivas recíprocas/lineares e frações parciais devolvem log(|base|)
//     (ramo real do livro, válida em cada lado do polo); a guarda nonzero(base) viaja em
//     result.conditions via pole_conditions e a certificação usa a perna guardada do oráculo.
//   * fora do escopo deliberado (gaps do relatorio): partes/reducao (x*sin x, 2x*e^(x^2)),
//     fracoes parciais gerais, limites simbolicos — tudo isso devolve ausencia estruturada,
//     nunca palpite. Consequentemente options.opts.conditions segue sem efeito observável nesta fase
//     (documentado); EXCEÇÃO [DEC-29]: options.opts.domain==Real + assumptions.nonzero(parametro) gated
//     a rota atan de discriminante negativo simbólico (row_atan_symbolic; pós-fusão §14.3 continua vivo). [XDO-07 / QV2 item 6]: a rota PV da FTC definida passa
//     a cobrir polo simples interior na fatia c/(a·x+b) publicando PrincipalValueOnly + valor
//     exato — politica B (pedido explicito via options.opts.principal_value) e C (pedido geral)
//     publicam o MESMO status declarativo: o nome do enum É a condition informativa (nunca
//     upgrade silencioso); o flag continua disponível como INTENÇÃO registrada do chamador.
// [DEC-FUT-01 etapa 3] O CAMPO principal_value ganhoi DONO: com true, o gate de polos provados
//     internos roteia para calc_integ::pv_definite_route (canal largo: parciais Q sobre todos os
//     polos racionais internos simples, valor EXATO; ordem>=2/borda => Divergent provado mesmo-PV;
//     irredutíveis sobre Q => recusa tipada NotSupported). Default false: caminho antigo
//     byte-a-byte intacto (política C preservada — pins shc248_* seguem verdes sem tocá-los).
//     Precedente WL medido: PrincipalValue->True na consulta DEC-FUT-01 (docs/consulta_wolfram_decisoes.md).
// [OAD-104 owner ruling option C] The CAPACITY channel is now separate from the MATHEMATICAL DIVERGENCE
//     channel. When options.opts.principal_value == true meets a catalog TRANSCENDENTAL lattice pole, the
//     transcendental guard no longer short-circuits to `Divergent`: it reads the PARITY of the proven pole
//     order (calc_integ::transcendental_pole_parity). Odd total order => the Cauchy principal value exists
//     mathematically; [L-DEC-FUT-05] a single odd-order face (tan/cot/sec/csc, affine-rational argument,
//     order 1 or >= 3) now publishes PrincipalValueOnly, other odd forms keep the typed named refusal
//     Unevaluated + NotSupported with trace cause 'pv_transcendental_unsupported'. Even total order
//     (tan^2, sec^2, tan·sec) => the PV itself diverges, `Divergent` remains a TRUE claim and is kept.
//     Without the flag every path above is unchanged: the improper integral at an integer-order pole still
//     publishes its PROVEN Divergent (idiv stays idiv).
//     Independent verification (WolframScript kernel 12.3): Integrate[Tan[x],{x,0,8/5},PrincipalValue->True]
//     = Log[-Sec[8/5]] while Integrate[Tan[x]^2,{x,0,8/5}] stays non-evaluable (idiv) — see docs/audit_ode_cycle.md.
#include "internal/ast_args.hpp"
#include "internal/node_build.hpp"
#include "symmath/calculus/integrate.hpp"

#include "calc_detail.hpp"
#include "limit_bounds.hpp"   // [REUSE] limit_detail::is_negative_infinity_bound
#include "internal/sqrt_detail.hpp"   // detail::exact_sqrt
#include "symmath/calculus/limit.hpp"   // limit() (rotas de borda infinita)
#include "integ_detail.hpp"
#include "integ_closure.hpp"
#include "integ_trigpow.hpp"
#include "internal/fn_catalog.hpp"
#include "internal/trace.hpp"
#include "solver/dense_coeffs_detail.hpp"

#include "symmath/algebra/expand.hpp"
#include "symmath/algebra/simplify.hpp"
#include "symmath/calculus/differentiate.hpp"
#include "symmath/numeric/transcendent.hpp"   // [A3] numv_eval: sinal rigoroso de coeficientes

#include "integrate_internal.hpp"
#include "integrate_rows_detail.hpp"

namespace symmath {

using calc_detail::AffineShape;
using calc_detail::affine_shape;
using calc_detail::confirms_antiderivative;
using calc_detail::fold_exact;
using calc_detail::free_of;
using calc_detail::proportional_scale;
using calc_detail::scale_by;

namespace {

// --- NÍVEL L4: substituição direta genérica u-sub f(g(x))·g′(x) --------------------------

// Estratégia (nível 4 §INT): TESTE DE FORMA estrutural, sem exigir

// simplificação prévia. Um fator do produto é um NÚCLEO tabelado K(g) (Fn elementar ou Pow de

// expoente racional); o RESTO R deve ser proporcional à jacobiana g′ com razão RACIONAL s —

// a prova usa só a camada canônica compartilhada (mesma de proportional_scale). A proposta

// s·A(g) só publica se o ORÁCULO de derivação público confirmar (verified_primitive): forma

// estrutural propõe, derivação confirma — jamais palpite.

// Núcleo composto reconhecido em UM fator: {base g, primitiva A(g) com A′ = núcleo}.

}  // namespace

std::optional<CompositeKernel> composite_kernel(const Expression& factor, const Assumptions& assumptions) {
  if (factor.type() == identity_of(FunctionalNodeType::Fn)) {
    if (ast_arg_count(factor) != 1) return std::nullopt;
    const auto primitive = elementary_primitive(factor.fn_kind(), ast_arg_at(factor, 0), assumptions);
    if (!primitive) return std::nullopt;
    return CompositeKernel{ast_arg_at(factor, 0), *primitive};
  }
  if (factor.type() != identity_of(AlgebraicNodeType::Pow)) return std::nullopt;
  if (ast_arg_count(factor) != 2) return std::nullopt;
  const auto power = ast_arg_at(factor, 1).try_rational();
  if (!power) return std::nullopt;                       // expoente simbólico: fora
  if (*power == Rational{-1})
    return CompositeKernel{ast_arg_at(factor, 0), calc_integ::make_log_abs(ast_arg_at(factor, 0), assumptions)};
  const Rational shifted = canon_rat_add(*power, Rational{1});
  return CompositeKernel{ast_arg_at(factor, 0), scale_by(canon_rat_expr(one_over(shifted)),
                                                         make_pow(ast_arg_at(factor, 0), canon_rat_expr(shifted)))};
}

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
  const auto scale = proportional_scale_expr(remainder, jacobian, x);
  if (!scale) return std::nullopt;
  return scale_by(*scale, kernel.antiderivative);
}

std::optional<Expression> row_mul_composite(const Expression& e, const Expression& x, const Assumptions& assumptions) {
  std::vector<Expression> factors;
  canon_flatten(e, identity_of(AlgebraicNodeType::Mul), factors);
  for (std::size_t i = 0; i < factors.size(); ++i) {
    const auto kernel = composite_kernel(factors[i], assumptions);
    if (!kernel) continue;
    if (const auto proposal = composite_proposal(factors, i, *kernel, x)) return proposal;
  }
  return std::nullopt;
}

std::optional<Expression> row_pow_fn_parametric(const Expression& e, const Expression& x, const Assumptions& assumptions) {
  if (ast_arg_count(e) != 2 || ast_arg_at(e, 0).type() == identity_of(FunctionalNodeType::Fn)) return std::nullopt;
  const auto kernel = composite_kernel(e, assumptions);
  if (!kernel) return std::nullopt;
  return composite_proposal({e}, 0, *kernel, x);
}

std::optional<Expression> row_derivative_mul_pair(const Expression& e, const Expression& x) {
  std::vector<Expression> factors;
  canon_flatten(e, identity_of(AlgebraicNodeType::Mul), factors);
  std::vector<Expression> constants;
  std::vector<Expression> cores;
  for (const Expression& factor : factors) {
    if (calc_detail::free_of(factor, x)) constants.push_back(factor);
    else cores.push_back(factor);
  }
  if (cores.size() != 2) return std::nullopt;
  for (int slot = 0; slot < 2; ++slot) {
    const Expression derivative = differentiate(cores[slot], x);
    if (derivative.is_null()) continue;
    const auto scale = proportional_scale(cores[1 - slot], derivative);
    if (!scale) continue;
    const auto half = canon_rat_div(*scale, Rational{2});   // c·a²/2 (÷2 nunca é zero: defensivo)
    if (!half) continue;
    std::vector<Expression> coeff_parts{canon_rat_expr(*half)};
    for (const Expression& constant : constants) coeff_parts.push_back(constant);
    const Expression coeff = calc_detail::fold_exact(make_mul(coeff_parts));
    return scale_by(coeff, make_pow(cores[slot], number(2)));
  }
  return std::nullopt;
}

std::optional<Expression> multiply_powers_combined(const Expression& left,
                                                   const Expression& right) {
  auto tower_collapse = [](const Expression& node) -> std::optional<Expression> {
    if (node.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(node) != 2) return std::nullopt;
    const Expression inner = ast_arg_at(node, 0);
    if (inner.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(inner) != 2) return std::nullopt;
    const auto m = ast_arg_at(node, 1).try_rational();
    if (!m || !m->is_integer()) return std::nullopt;
    const Expression shifted =
        calc_detail::fold_product({ast_arg_at(inner, 1), number(m->numerator().to_long_long())});
    if (shifted.is_null()) return std::nullopt;
    return make_pow(ast_arg_at(inner, 0), shifted);
  };
  if (const auto collapsed = tower_collapse(left)) return multiply_powers_combined(*collapsed, right);
  if (const auto collapsed = tower_collapse(right)) return multiply_powers_combined(left, *collapsed);
  if (left.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(left) == 2 &&
      right.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(right) == 2 &&
      expr_equal(ast_arg_at(left, 0), ast_arg_at(right, 0))) {
    const Expression shifted =
        calc_detail::fold_sum({ast_arg_at(left, 1), ast_arg_at(right, 1)});
    if (shifted.is_null()) return std::nullopt;
    return make_pow(ast_arg_at(left, 0), shifted);
  }
  if (left.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(left) == 2 &&
      expr_equal(ast_arg_at(left, 0), right)) {
    const Expression shifted = calc_detail::fold_sum({ast_arg_at(left, 1), number(1)});
    if (shifted.is_null()) return std::nullopt;
    return make_pow(ast_arg_at(left, 0), shifted);
  }
  if (right.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(right) == 2 &&
      expr_equal(ast_arg_at(right, 0), left)) {
    const Expression shifted = calc_detail::fold_sum({ast_arg_at(right, 1), number(1)});
    if (shifted.is_null()) return std::nullopt;
    return make_pow(ast_arg_at(right, 0), shifted);
  }
  const Expression product = calc_detail::fold_exact(make_mul({left, right}));
  return product.is_null() ? std::nullopt : std::optional<Expression>{product};
}

std::optional<Expression> expand_power_of_sum(const Expression& e) {
  if (e.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(e) != 2) return std::nullopt;
  const Expression base = ast_arg_at(e, 0);
  if (base.type() != identity_of(AlgebraicNodeType::Add)) return std::nullopt;
  const auto exponent = ast_arg_at(e, 1).try_rational();
  if (!exponent || !exponent->is_integer()) return std::nullopt;
  const long long n = exponent->numerator().to_long_long();
  if (n < 0 || n > 8) return std::nullopt;
  std::vector<Expression> terms{number(1)};
  for (long long step = 0; step < n; ++step) {
    std::vector<Expression> next;
    for (const Expression& term : terms)
      for (std::size_t i = 0; i < ast_arg_count(base); ++i) {
        const auto combined = multiply_powers_combined(term, ast_arg_at(base, i));
        if (!combined) return std::nullopt;
        next.push_back(*combined);
      }
    terms = std::move(next);
  }
  // Coleta de termos iguais (mesma forma estrutural) com coeficiente inteiro.
  std::vector<Expression> distinct;
  std::vector<long long> counts;
  for (const Expression& term : terms) {
    std::size_t slot = 0;
    while (slot < distinct.size() && !expr_equal(distinct[slot], term)) ++slot;
    if (slot == distinct.size()) {
      distinct.push_back(term);
      counts.push_back(1);
    } else {
      ++counts[slot];
    }
  }
  std::vector<Expression> sum_terms;
  for (std::size_t i = 0; i < distinct.size(); ++i)
    sum_terms.push_back(counts[i] == 1 ? distinct[i] : make_mul({number(counts[i]), distinct[i]}));
  const Expression expanded =
      sum_terms.size() == 1 ? sum_terms.front() : calc_detail::fold_sum(sum_terms);
  return expanded.is_null() ? std::nullopt : std::optional<Expression>{expanded};
}

std::optional<Expression> row_expand_fallback(const Expression& e, const Expression& x, int depth,
                                              const calc_integ::IntegrationTrail& trail, const IntegRun& options) {
  const Expression expanded = expand(e);
  if (!expanded.is_null() && !expr_equal(expanded, e)) {
    calc_integ::IntegrationTrail deeper = trail;
    deeper.push_back(e);
    return integrate_node(expanded, x, depth + 1, deeper, options);
  }
  // expand() só dobra expoentes inteiros: Pow(Add, inteiro) com parcelas de expoente
  // simbólico/complexo (x^I + x^(2I))^4 entra pela expansão binomial local acima.
  if (const auto symbolic = expand_power_of_sum(e)) {
    if (expr_equal(*symbolic, e)) return std::nullopt;
    calc_integ::IntegrationTrail deeper = trail;
    deeper.push_back(e);
    return integrate_node(*symbolic, x, depth + 1, deeper, options);
  }
  return std::nullopt;
}

std::optional<Expression> improper_primitive(const Expression& integrand,
                                             const calc_integ::ImproperSplit& split,
                                             const Expression& den, const Expression& x, int depth,
                                             const calc_integ::IntegrationTrail& trail, const IntegRun& options) {
  (void)integrand;   // só o canal de tracing consome (evapora quando SYMMATH_TRACE está off)
  auto whole = integrate_node(split.quotient, x, depth + 1, trail, options);
  if (!whole) return std::nullopt;
  if (const auto literal = split.remainder.try_rational())
    if (literal->is_zero()) {
      TRACE_STEP("integrate/L9_division", integrand, *whole,
                 "divisao proprio-exata: quociente integral sem resto");
      return whole;
    }
  const Expression fraction = split.remainder / den;            // resto/den volta à tabela
  auto rest = integrate_node(fraction, x, depth + 1, trail, options);
  if (!rest) return std::nullopt;
  const Expression primitive = fold_exact(make_add({*whole, *rest}));
  TRACE_STEP("integrate/L9_division", integrand, primitive,
             "grau(num) >= grau(den): quociente + resto/den, partes recursivas (G&R 2.101)");
  return primitive;
}

std::optional<Expression> proper_primitive(const calc_integ::ProperPlan& plan, const Expression& x,
                                           int depth, const calc_integ::IntegrationTrail& trail, const IntegRun& options) {
  std::vector<Expression> primitives;
  for (const Expression& term : plan.terms) {
    auto part = integrate_node(term, x, depth + 1, trail, options);
    if (!part) {
      TRACE_STEP("integrate/L8_partial_term", term, Expression(),
                 "termo de parciais sem linha: ausencia honesta do plano");
      return std::nullopt;
    }
    TRACE_STEP("integrate/L8_partial_term", term, *part,
               "termo das fracoes parciais (G&R 2.102/2.103) integralizado");
    primitives.push_back(*part);
  }
  if (plan.quadratic) {
    const auto quad = calc_integ::quadratic_antiderivative(plan, x, options.assumptions);
    if (!quad) return std::nullopt;
    primitives.push_back(*quad);
  }
  if (primitives.empty()) return std::nullopt;
  return fold_exact(make_add(primitives));
}

std::optional<Expression> expand_reciprocal_power(const Expression& e, const Expression& x,
                                                  int depth, const calc_integ::IntegrationTrail& trail,
                                                  const IntegRun& options) {
  std::vector<Expression> factors;
  if (e.type() == identity_of(AlgebraicNodeType::Mul)) canon_flatten(e, identity_of(AlgebraicNodeType::Mul), factors);
  else factors.push_back(e);
  for (std::size_t i = 0; i < factors.size(); ++i) {
    if (factors[i].type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(factors[i]) != 2u) continue;
    const auto expo = ast_arg_at(factors[i], 1).try_rational();
    if (!expo || !expo->is_integer() || !expo->is_negative() ||
        !expo->numerator().fits_long_long())
      continue;
    const long long raw = expo->numerator().to_long_long();
    if (raw < -8 || raw > -2) continue;   // k = -raw só vale em [2,8]; LLONG_MIN fica de fora sem negação (UB)
    const long long k = -raw;
    const Expression base = ast_arg_at(factors[i], 0);
    if (free_of(base, x)) continue;
    const Expression expanded_den = expand(make_pow(base, number(k)));
    if (expanded_den.is_null() || expr_equal(expanded_den, make_pow(base, number(k))))
      continue;
    factors[i] = make_pow(expanded_den, number(-1));
    return row_rational(factors.size() == 1 ? factors.front() : make_mul(factors), x, depth + 1,
                        trail, options);
  }
  return std::nullopt;
}

std::optional<Expression> row_rational(const Expression& e, const Expression& x, int depth,
                                       const calc_integ::IntegrationTrail& trail, const IntegRun& options) {
  // [SR-14] hipóteses-plumbadas: a rota-de-parciais-também-consume-a-estrutura-recíproca-generic.
  const auto reciprocal = split_reciprocal(e, &options.assumptions);
  if (!reciprocal) return expand_reciprocal_power(e, x, depth, trail, options);
  const Expression numer = reciprocal->numerators.empty()
                               ? number(1)
                               : fold_exact(make_mul(reciprocal->numerators));
  if (const auto split = calc_integ::split_improper(numer, reciprocal->denominator, x))
    return improper_primitive(e, *split, reciprocal->denominator, x, depth, trail, options);
  const auto plan = calc_integ::plan_proper_rational(numer, reciprocal->denominator, x);
  if (!plan) return std::nullopt;
  return proper_primitive(*plan, x, depth, trail, options);
}


}  // namespace symmath

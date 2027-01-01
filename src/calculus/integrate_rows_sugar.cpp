// integrate_rows_sugar.cpp — familia de metodos de primitiva (extraida do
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

// --- [DONO/cot-sech caso-c] ∫sech = 2·arctan(eˣ): DESBLOQUEADO (KF-2) — ver row_sech ----

// A via geral (substituição exponencial u=e^(ax+b) pelas definições puras sinh/cosh,

// jacobiana du=a·u·dx, together/apart -> 2/(u²+1) em u) FECHA em u (2·arctan(u)+C);

// o obstáculo era o PORTÃO DE PROVA: confirmed_antiderivative comparava

// d/dx(2·arctan(eˣ)) = 2eˣ/(1+e^{2x}) com 1/cosh(x) e canon_rat_functions_equal

// trata exp(x) e exp(-x) como átomos INDEPENDENTES (falta eˣ·e⁻ˣ=1 no monômio —

// fold_exact rebobina pow(exp(x),-1) -> exp(-x)). Desbloqueio (tentativa D de

// power_basis_equal, integ_trigpow.cpp): prova-side, exp(c·t) -> exp(t)^c nos dois

// lados definicionais, de modo que o produto cruzado fecha por expoentes inteiros

// (e^t·e^(-t)=1, e^t·e^t=e^{2t}). row_sech PROPÕE só pow(cosh(x),-1) (argumento

// exatamente x); argumento afim permanece ausência honesta. GT Wolfram:

// Integrate[Sech[x],x]=2*ArcTan[Tanh[x/2]] (=2·arctan(eˣ) até constante).

std::optional<Expression> tower_self_pow_rule(const Expression& node) {
  if (node.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(node) != 2) return std::nullopt;
  const auto outer = ast_arg_at(node, 1).try_rational();
  if (!outer || !outer->is_integer()) return std::nullopt;
  if (const auto tower = canon_tower_read(node, *outer))  // expoente interno racional
    return make_pow(tower->first, canon_rat_expr(tower->second));
  // Expoente interno GERAL (simbólico/complexo, ex. (x^I)^2): (b^e)^m = b^(e·m) para m
  // inteiro vale por produto iterado; canon_tower_read só lê o caso racional.
  const Expression inner = ast_arg_at(node, 0);
  if (inner.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(inner) != 2) return std::nullopt;
  // REVIEW(defect)[LIKELY]: tower_self_pow_rule with an integer outer exponent whose numerator does not fit long long -> to_long_long() overflows silently.
  // Check outer->numerator().fits_long_long() first, as done for other integer exponents in this file.
  const Expression merged = calc_detail::fold_exact(
      make_mul({ast_arg_at(inner, 1), number(outer->numerator().to_long_long())}));
  if (merged.is_null()) return std::nullopt;
  return make_pow(ast_arg_at(inner, 0), merged);
}

std::optional<Expression> reciprocal_tangent_sugar(const Expression& node) {
  if (node.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(node) != 2) return std::nullopt;
  const Expression base = ast_arg_at(node, 0);
  if (base.type() != identity_of(FunctionalNodeType::Fn) || ast_arg_count(base) != 1)
    return std::nullopt;
  const auto kind = base.fn_kind();
  const bool circular = kind == FnKind::Tan;
  const bool hyperbolic = kind == FnKind::Tanh;
  if (!circular && !hyperbolic) return std::nullopt;
  const auto power = ast_arg_at(node, 1).try_rational();
  if (!power || *power != Rational{-1}) return std::nullopt;
  const Expression angle = ast_arg_at(base, 0);
  const Expression partner = make_fn(circular ? FnKind::Cos : FnKind::Cosh, {angle});
  const Expression denominator = make_fn(circular ? FnKind::Sin : FnKind::Sinh, {angle});
  return calc_detail::fold_exact(
      make_mul({partner, make_pow(denominator, number(-1))}));
}

std::optional<Expression> structural_desugar_rule(const Expression& node) {
  if (const auto tower = tower_self_pow_rule(node)) return tower;
  return reciprocal_tangent_sugar(node);
}

}  // namespace

Expression collapse_tower(const Expression& node) {
  return calc_detail::normalize_container(node, structural_desugar_rule);
}

namespace {

// Combina fatores exp(A)·exp(B) e pow(exp(A), n∈ℤ) em exp(A+B) (identidade de

// anel, sem corte de ramo: exp é inteira). Cobre o integrando da variação de

// parâmetros y₂·q/W com W = c·exp(b·x): exp(a·x)/(c·exp(b·x)) vira

// exp((a−b)·x)/c, que a linha de jacobiana constante fecha. pow(Mul, n∈ℤ) é

// distribuído antes de procurar os fatores exp. Só propõe quando muda a forma;

// o oráculo confirma no topo (verified_primitive).

}  // namespace

std::optional<Expression> combine_exp_factors(const Expression& e, const Expression& x) {
  (void)x;
  std::vector<Expression> raw;
  canon_flatten(e, identity_of(AlgebraicNodeType::Mul), raw);
  std::vector<Expression> factors;
  for (const Expression& factor : raw) {
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        ast_arg_at(factor, 0).type() == identity_of(AlgebraicNodeType::Mul)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long()) {
        std::vector<Expression> base_parts;
        canon_flatten(ast_arg_at(factor, 0), identity_of(AlgebraicNodeType::Mul), base_parts);
        const long long n = exponent->numerator().to_long_long();
        for (const Expression& part : base_parts)
          factors.push_back(n == 1 ? part : make_pow(part, number(n)));
        continue;
      }
    }
    factors.push_back(factor);
  }
  std::vector<Expression> exp_args;
  std::vector<Expression> others;
  for (const Expression& factor : factors) {
    if (factor.type() == identity_of(FunctionalNodeType::Fn) && factor.fn_kind() == FnKind::Exp &&
        ast_arg_count(factor) == 1) {
      exp_args.push_back(ast_arg_at(factor, 0));
    } else if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
               ast_arg_at(factor, 0).type() == identity_of(FunctionalNodeType::Fn) &&
               ast_arg_at(factor, 0).fn_kind() == FnKind::Exp && ast_arg_count(ast_arg_at(factor, 0)) == 1) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (!exponent || !exponent->is_integer() || !exponent->numerator().fits_long_long())
        return std::nullopt;
      const long long n = exponent->numerator().to_long_long();
      const Expression arg = ast_arg_at(ast_arg_at(factor, 0), 0);
      exp_args.push_back(n == 1 ? arg : calc_detail::fold_exact(make_mul({number(n), arg})));
    } else {
      others.push_back(factor);
    }
  }
  if (exp_args.size() < 2) return std::nullopt;
  const Expression sum = exp_args.size() == 1 ? exp_args.front()
                                             : calc_detail::fold_exact(make_add(exp_args));
  if (sum.is_null()) return std::nullopt;
  others.push_back(make_fn(FnKind::Exp, {sum}));
  const Expression combined = calc_detail::fold_exact(make_mul(others));
  if (combined.is_null() || expr_equal(combined, e)) return std::nullopt;
  return combined;
}

std::optional<Expression> row_exponent_mul_combine(const Expression& e, const Expression& x, int depth,
                                               const calc_integ::IntegrationTrail& trail, const IntegRun& options) {
  std::vector<Expression> factors;
  canon_flatten(e, identity_of(AlgebraicNodeType::Mul), factors);
  const std::vector<Expression> merged = calc_detail::merge_same_base_powers(factors);
  if (merged.size() == factors.size()) {
    bool unchanged = true;
    for (std::size_t i = 0; i < factors.size(); ++i)
      unchanged = unchanged && expr_equal(merged[i], factors[i]);
    if (unchanged) return std::nullopt;
  }
  const Expression combined = calc_detail::fold_exact(make_mul(merged));
  if (combined.is_null() || expr_equal(combined, e)) return std::nullopt;
  calc_integ::IntegrationTrail deeper = trail;
  deeper.push_back(e);
  return integrate_node(combined, x, depth + 1, deeper, options);
}

std::optional<Expression> row_affine_power_mul_reduce(const Expression& e, const Expression& x, int depth,
                                                 const calc_integ::IntegrationTrail& trail, const IntegRun& options) {
  std::vector<Expression> factors;
  canon_flatten(e, identity_of(AlgebraicNodeType::Mul), factors);
  std::vector<Expression> rest;
  std::size_t pow_count = 0;
  Expression base;
  std::optional<Rational> exponent;
  for (const Expression& factor : factors) {
    const auto power = calc_detail::rational_exponent_of(factor);
    if (power && affine_shape(ast_arg_at(factor, 0), x)) {
      ++pow_count;
      base = ast_arg_at(factor, 0);
      exponent = power;
      continue;
    }
    rest.push_back(factor);
  }
  if (pow_count != 1 || !exponent) return std::nullopt;
  const Expression numer = rest.empty() ? number(1) : fold_exact(make_mul(rest));
  const auto split = calc_integ::split_improper(numer, base, x);
  if (!split || !free_of(split->quotient, x)) return std::nullopt;
  const Rational one{1};
  calc_integ::IntegrationTrail deeper = trail;
  deeper.push_back(e);
  const auto high = integrate_node(
      scale_by(split->quotient, make_pow(base, canon_rat_expr(canon_rat_add(*exponent, one)))),
      x, depth + 1, deeper, options);
  if (!high) return std::nullopt;
  const auto low = integrate_node(scale_by(split->remainder,
                                          make_pow(base, canon_rat_expr(*exponent))),
                                  x, depth + 1, deeper, options);
  if (!low) return std::nullopt;
  return fold_exact(make_add({*high, *low}));
}


}  // namespace symmath

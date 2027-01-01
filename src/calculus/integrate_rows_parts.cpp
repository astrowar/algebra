// integrate_rows_parts.cpp — familia de metodos de primitiva (extraida do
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

// --- NÍVEL L7: integração por partes LIATE determinística --------------------------------------

// G&R 2.322–2.323 (P(x)e^{ax}), 2.72x (xⁿln x), produtos P(x)·trig: u = fator do melhor posto

// LIATE (Log > InvoTrig > Algebraic > Trig > Exp); dv = resto; ∫u dv' = uV − ∫V du fechado por

// recursão. Empate de posto ou fator não classificável ⇒ ausência honesta (heurística falha).

}  // namespace

std::optional<PartsPick> pick_liate(const Expression& e, const Expression& x) {
  std::vector<Expression> factors;
  canon_flatten(e, identity_of(AlgebraicNodeType::Mul), factors);
  std::vector<Expression> constants;
  std::vector<Expression> cores;
  for (const Expression& factor : factors) {
    if (calc_detail::free_of(factor, x)) constants.push_back(factor);
    else cores.push_back(factor);
  }
  if (cores.size() < 2) return std::nullopt;
  int best = 99;
  int winner = -1;
  for (std::size_t i = 0; i < cores.size(); ++i) {
    const auto rank = calc_integ::liate_rank(cores[i], x);
    if (!rank) return std::nullopt;                    // fator fora da heurística: ausência
    // Radical de expoente NEGATIVO nunca e' u: du carrega o mesmo Pow com o
    // expoente um passo MAIS negativo ((1-x^2)^(-3/2) -> 3x(1-x^2)^(-5/2)),
    // logo o residual e' estritamente pior e a busca gira ate kMaxDepth —
    // medido: intg(arcsin(x)*cosh(x),x) >8s subindo -1/2 -> -3/2 -> ... -> -15/2
    // com coeficientes 105, 945, 135135. Expoente positivo (√x -> 1/(2√x))
    // simplifica e continua elegivel. LIATE pressupoe du mais simples; aqui
    // ele nao e', e a ordem de posto Radicate < Trig esconde isso.
    if (*rank == calc_integ::Radicate && cores[i].type() == identity_of(AlgebraicNodeType::Pow) &&
        ast_arg_count(cores[i]) == 2) {
      if (const auto expo = ast_arg_at(cores[i], 1).try_rational())
        if (expo->is_negative()) continue;
    }
    if (*rank < best) { best = *rank; winner = static_cast<int>(i); }
    else if (*rank == best) return std::nullopt;       // empate LIATE: escolha ambígua
  }
  if (winner < 0) return std::nullopt;                 // todos radicais negativos: ausência
  PartsPick pick{cores[winner], number(1)};
  for (std::size_t i = 0; i < cores.size(); ++i)
    if (static_cast<int>(i) != winner)
      pick.v = fold_exact(make_mul({pick.v, cores[i]}));
  if (!constants.empty())
    pick.v = fold_exact(make_mul({pick.v, fold_exact(make_mul(constants))}));
  return pick;
}

std::optional<Expression> row_parts(const Expression& e, const Expression& x, int depth,
                                    const calc_integ::IntegrationTrail& trail, const IntegRun& options) {
  if (calc_integ::on_trail(trail, e)) return std::nullopt;
  const auto pick = pick_liate(e, x);
  if (!pick) return std::nullopt;
  // Trilha por caminho: `e` entra na trilha das DUAS recursões. Sem isso, o
  // par derivativo (u = arcsin x, dv = exp x) re-deriva o próprio `e`
  // (v_prim de exp é exp; rest de arcsin·exp é exp/√(1−x²), cuja u = exp
  // re-deriva arcsin·exp) e a busca gira até kMaxDepth — medido: intg(arcsin(x)·cosh(x),x)
  // >8s com ~300 chamadas de row_parts a profundidade 15–17, sem fechar.
  // Empurrar o integrando filho (rest) corta o ciclo no primeiro reingresso;
  // restricoes da trilha so acrescentam, logo a poda e' completa-segura.
  calc_integ::IntegrationTrail deeper = trail;
  deeper.push_back(e);
  const auto v_prim = integrate_node(pick->v, x, depth + 1, deeper, options);
  if (!v_prim) return std::nullopt;
  const Expression du = differentiate(pick->u, x);
  if (du.is_null()) return std::nullopt;
  const Expression rest_expr = fold_exact(make_mul({*v_prim, du}));
  calc_integ::IntegrationTrail rest_trail = deeper;
  rest_trail.push_back(rest_expr);
  const auto rest = integrate_node(rest_expr, x, depth + 1, rest_trail, options);
  if (!rest) return std::nullopt;
  const Expression primitive = fold_exact(make_add({make_mul({pick->u, *v_prim}), scale_by(number(-1), *rest)}));
  TRACE_STEP("integrate/LIATE_pick", e, primitive,
             "partes LIATE: u escolhida por classe, dv = resto; uv - integral de V du");
  return primitive;
}

std::optional<Expression> ibp_seed_node(const Expression& e) {
  const auto is_supported_kind = [](FnKind kind) {
    return kind == FnKind::Log || kind == FnKind::ArcTan ||
           kind == FnKind::ArcSin || kind == FnKind::ArcCos ||
           kind == FnKind::ArcSinh || kind == FnKind::ArcCosh;
  };
  if (e.type() == identity_of(FunctionalNodeType::Fn))
    return is_supported_kind(e.fn_kind()) ? std::optional<Expression>{e} : std::nullopt;
  if (e.type() != identity_of(AlgebraicNodeType::Pow)) return std::nullopt;
  if (ast_arg_count(e) != 2 || ast_arg_at(e, 0).type() != identity_of(FunctionalNodeType::Fn)) return std::nullopt;
  if (!is_supported_kind(ast_arg_at(e, 0).fn_kind())) return std::nullopt;
  const auto power = ast_arg_at(e, 1).try_rational();
  if (!power || !power->is_integer() || power->is_negative() || power->is_zero())
    return std::nullopt;
  return e;
}

std::optional<Expression> row_reciprocal_split(const Expression& e, const Expression& x, int depth,
                                              const calc_integ::IntegrationTrail& trail, const IntegRun& options) {
  if (e.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(e) != 2) return std::nullopt;
  if (ast_arg_at(e, 0).type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const auto power = ast_arg_at(e, 1).try_rational();
  if (!power || !power->is_negative()) return std::nullopt;
  if (calc_integ::on_trail(trail, e)) return std::nullopt;
  std::vector<Expression> distributed;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(ast_arg_at(e, 0)); ++ast_arg_i) {
    const Expression factor = ast_arg_at(ast_arg_at(e, 0), ast_arg_i);
    distributed.push_back(make_pow(factor, canon_rat_expr(*power)));
  }
  calc_integ::IntegrationTrail deeper = trail;
  deeper.push_back(e);
  return integrate_node(calc_detail::fold_exact(make_mul(distributed)), x, depth + 1, deeper, options);
}

std::optional<Expression> ibp_alone_row(const Expression& e, const Expression& x, int depth,
                                        const calc_integ::IntegrationTrail& trail, const IntegRun& options) {
  const auto seed = ibp_seed_node(e);
  if (!seed || calc_integ::on_trail(trail, e)) return std::nullopt;
  // Guard de custo (medido: intg(arcsin(cos(x)),x) levava >20s): a derivada de
  // ArcSin/ArcCos carrega sqrt(1-u^2); com u nao-afim o residual x·du dispara
  // busca exponencial ate kMaxDepth. Exigir argumento afim (u = a*x+b) SO
  // para essas duas: Log/ArcTan tem derivada racional em u (u'/u, u'/(1+u^2))
  // e o residual fecha sem sqrt — bloquea-los regrediu os definitos de log
  // (log(x^2-a^2), log(x^2-9) em calculus_pole_audit_test).
  const Expression& inner_fn = seed->type() == identity_of(AlgebraicNodeType::Pow)
                                   ? ast_arg_at(*seed, 0) : *seed;
  const FnKind seed_kind = inner_fn.fn_kind();
  if ((seed_kind == FnKind::ArcSin || seed_kind == FnKind::ArcCos ||
       seed_kind == FnKind::ArcSinh || seed_kind == FnKind::ArcCosh) &&
      !affine_shape(ast_arg_at(inner_fn, 0), x)) return std::nullopt;
  const Expression du = differentiate(*seed, x);
  if (du.is_null()) return std::nullopt;
  const Expression rest_expr = fold_exact(make_mul({x, du}));
  calc_integ::IntegrationTrail deeper = trail;
  deeper.push_back(e);
  deeper.push_back(rest_expr);  // trilha por caminho: corta reingresso do residual x·du
  const auto rest = integrate_node(rest_expr, x, depth + 1, deeper, options);
  if (!rest) return std::nullopt;
  const Expression primitive = fold_exact(make_add({make_mul({*seed, x}), scale_by(number(-1), *rest)}));
  TRACE_STEP("integrate/ibp_alone", e, primitive,
             "semente log/arcoTRIG^n com dv = dx: semente·x - integral de x·du");
  return primitive;
}

std::optional<Expression> row_identity_candidate(const Expression& e, const Expression& x, int depth,
                                                const calc_integ::IntegrationTrail& trail, const IntegRun& options) {
  if (calc_integ::on_trail(trail, e)) return std::nullopt;
  const Expression rewritten =
      calc_integ::power_basis_normalize(calc_integ::hyperbolic_definition_pass(e));
  if (expr_equal(rewritten, e)) return std::nullopt;
  calc_integ::IntegrationTrail deeper = trail;
  deeper.push_back(e);
  return integrate_node(calc_detail::fold_exact(expand(rewritten)), x, depth + 1, deeper, options);
}

Expression param_canon(const Expression& value) {
  return calc_detail::fold_exact(expand(value));
}

std::optional<Expression> share_of(const Expression& m, const Expression& n,
                                   const Expression& root, const Expression& other,
                                   const Expression& lead) {
  const Expression lift = param_canon(make_add({make_mul({m, root}), n}));
  const Expression span = param_canon(make_mul({param_canon(root - other), lead}));
  // Forma limpa quando a divisão é exata sobre os parâmetros (2a²/(2a) = a); caso contrário
  // mantém a forma de fração honesta — o oráculo decide em ambos os casos.
  if (const auto reduced = calc_integ::reduce_param_quotient(lift, span)) return reduced;
  return std::optional<Expression>{param_canon(lift / span)};
}

std::optional<Expression> log_of_shift(const Expression& var, const Expression& root,
                                        const Assumptions& assumptions) {
  return std::optional<Expression>{calc_integ::make_log_abs(param_canon(var - root), assumptions)};
}

std::optional<Expression> row_param_quadratic(const Expression& e, const Expression& x, const Assumptions& assumptions) {
  const auto reciprocal = split_reciprocal(e);
  if (!reciprocal) return std::nullopt;
  const auto quad = calc_integ::read_param_quadratic(reciprocal->denominator, x);
  if (!quad || !quad->parameterized) return std::nullopt;
  const Expression numer = reciprocal->numerators.empty()
                               ? number(1)
                               : calc_detail::fold_exact(make_mul(reciprocal->numerators));
  const auto num_coeffs = calc_integ::expr_poly_read(numer, x);
  if (!num_coeffs || num_coeffs->size() > 2) return std::nullopt;   // grau > 1: divisão primeiro
  const Expression m = num_coeffs->size() == 2 ? (*num_coeffs)[1] : number(0);
  const Expression n = num_coeffs->empty() ? number(0) : (*num_coeffs)[0];
  const Expression lead = quad->coeffs[2];
  const auto s_plus = share_of(m, n, quad->root_plus, quad->root_minus, lead);
  const auto s_minus = share_of(m, n, quad->root_minus, quad->root_plus, lead);
  if (!s_plus || !s_minus) return std::nullopt;
  auto proposal = calc_detail::fold_exact(
      make_add({scale_by(*s_plus, *log_of_shift(x, quad->root_plus, assumptions)),
                scale_by(*s_minus, *log_of_shift(x, quad->root_minus, assumptions))}));
  return proposal;
}

std::optional<Expression> row_pow_base_a(const Expression& e, const Expression& x,
                                         const IntegRun& options) {
  if (e.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(e) != 2) return std::nullopt;
  const Expression base = ast_arg_at(e, 0);
  const auto base_rat = base.try_rational();
  if (base_rat) {
    if (base_rat->is_zero() || base_rat->is_negative() || *base_rat == Rational{1})
      return std::nullopt;                   // a > 0 racional e a ≠ 1: ln(a) real e não-nulo
  } else if (is_constant_named(base, "pi") || is_constant_named(base, "e")) {
    // π/e > 1 por definição: ln(a) real e não-nulo, como os racionais (intg(pi^x) recusava
    // onde intg(2^x) fechava — assimetria de tipo Constant vs Rational).
  } else if (base.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(base) == 2) {
    // Base composta fechada positiva ≠ 1 (ex.: sqrt(3) = 3^(1/2)): ln(a) real e não-nulo.
    // finite_real_sign prova a positividade; expoente ≠ 0 e base interna ≠ 1 provam a ≠ 1.
    const auto inner_exp = ast_arg_at(base, 1).try_rational();
    const auto inner_base = ast_arg_at(base, 0).try_rational();
    if (!inner_exp || inner_exp->is_zero() || (inner_base && *inner_base == Rational{1}))
      return std::nullopt;
    if (!is_finite_real_term(base) || !(finite_real_sign(base) && *finite_real_sign(base) > 0))
      return std::nullopt;
  } else {
    /* [BUG-INT grupo 6] Base SIMBÓLICA livre de x: sai somente com positive(a) DECLARADO no canal
     * de hipoteses (mesma disciplina dos gates paramétricos da casa — par003). Sem declaração a
     * ausência nomeada anterior permanece intacta. */
    if (base.type() != identity_of(AtomicNodeType::Symbol) || !calc_detail::free_of(base, x))
      return std::nullopt;
    if (!options.assumptions.has_positive(base)) return std::nullopt;
  }
  const Expression exponent = ast_arg_at(e, 1);
  const auto affine = calc_detail::affine_shape(exponent, x);
  if (!affine || affine->slope.is_zero()) return std::nullopt;   // expoente afim com m ≠ 0
  const Expression denominator = calc_detail::fold_exact(
      make_mul({canon_rat_expr(affine->slope), calc_integ::make_log_abs(base, options.assumptions)}));
  const Expression primitive = calc_detail::fold_exact(
      make_mul({e, make_pow(denominator, rational(-1, 1))}));
  TRACE_STEP("integrate/row_pow_base_a", e, primitive,
             "BUG-INT grupo 2/6: a^(mx+b) → a^(mx+b)/(m·ln a) (G&R 2.31x); oráculo confirma no topo");
  return primitive;
}

std::optional<Expression> row_pow_param_affine(const Expression& e, const Expression& x, const Assumptions& assumptions) {
  if (e.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(e) != 2) return std::nullopt;
  const Expression u = ast_arg_at(e, 0);
  const Expression p = ast_arg_at(e, 1);
  if (const auto n = p.try_rational()) {
    if (calc_detail::free_of(u, x)) return std::nullopt;     // u constante: regra de potência pura
    const auto jac = differentiate(u, x);
    if (jac.is_null() || !calc_detail::free_of(jac, x)) return std::nullopt;   // jacobiana constante
    if (*n == Rational{-1})   // n=-1: família log com Abs (guarda nonzero(u) no oráculo)
      return calc_detail::fold_exact(make_mul({calc_integ::make_log_abs(u, assumptions), make_pow(jac, rational(-1, 1))}));
    const Rational raised_power = canon_rat_add(*n, Rational{1});
    const Expression raised = make_pow(u, canon_rat_expr(raised_power));
    const Expression denominator = calc_detail::fold_exact(
        make_mul({canon_rat_expr(raised_power), jac}));
    const Expression primitive =
        calc_detail::fold_exact(make_mul({raised, make_pow(denominator, rational(-1, 1))}));
    TRACE_STEP("integrate/row_pow_param_affine", e, primitive,
               "BUG-INT grupo 6: (m·x+b)^n → (m·x+b)^(n+1)/((n+1)·m) sob jacobiana paramétrica");
    return primitive;
  }
  // Expoente GERAL (simbólico/complexo, ex. I): ∫u^p dx = u^(p+1)/(jac·(p+1)) vale para
  // qualquer p com jacobiana constante (medido: x^I, (2x+1)^a recusavam — toda linha de
  // potência exigia expoente racional). Pré-condições fail-closed: p livre de x (x^x NÃO
  // entra) e p+1 ≠ 0 (p == -1 é a família log); o oráculo confirma toda proposta.
  if (calc_detail::free_of(u, x) || !calc_detail::free_of(p, x)) return std::nullopt;
  const auto jac = differentiate(u, x);
  if (jac.is_null() || !calc_detail::free_of(jac, x)) return std::nullopt;
  const Expression shifted = calc_detail::fold_exact(make_add({p, number(1)}));
  if (shifted.is_null() || expr_equal(shifted, number(0))) return std::nullopt;   // p == -1
  const Expression denominator = calc_detail::fold_exact(make_mul({shifted, jac}));
  if (denominator.is_null()) return std::nullopt;
  return calc_detail::fold_exact(
      make_mul({make_pow(u, shifted), make_pow(denominator, rational(-1, 1))}));
}

std::optional<Expression> row_sqrt_reciprocal_linear(const Expression& e, const Expression& x, const Assumptions& assumptions) {
  if (e.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(e) != 2) return std::nullopt;
  const auto power = ast_arg_at(e, 1).try_rational();
  if (!power || *power != Rational{-1}) return std::nullopt;
  std::vector<Expression> factors;
  canon_flatten(ast_arg_at(e, 0), identity_of(AlgebraicNodeType::Mul), factors);
  bool have_x = false;
  std::optional<Rational> head;
  Expression radical;
  for (const Expression& factor : factors) {
    if (factor.type() == identity_of(AtomicNodeType::Symbol) && expr_equal(factor, x)) {
      if (have_x) return std::nullopt;
      have_x = true;
      continue;
    }
    if (const auto literal = factor.try_rational()) {
      head = head ? std::optional<Rational>{canon_rat_mul(*head, *literal)} : *literal;
      continue;
    }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
      const auto p = ast_arg_at(factor, 1).try_rational();
      if (p && *p == Rational{1, 2}) {
        if (!radical.is_null()) return std::nullopt;
        radical = factor;
        continue;
      }
    }
    return std::nullopt;
  }
  if (!have_x || radical.is_null()) return std::nullopt;
  const Expression root = radical;
  const auto dense = solver_detail::univariate_coeffs(ast_arg_at(radical, 0), x, Assumptions{});
  if (!dense) return std::nullopt;
  Expression primitive;
  if (dense->size() == 3u && (*dense)[2] == Rational{1} && (*dense)[1].is_zero() &&
      (*dense)[0] == Rational{-1}) {
    // Fatia A (arcsec mônico): base ≡ x²−1 exato.
    primitive = make_fn(FnKind::ArcTan, {root});
  } else if (dense->size() == 2u && (*dense)[1] == Rational{1} &&
             (*dense)[0].sign() > 0) {
    // Fatia B (G&R 2.263): base ≡ x+c mônico-linear com c>0 quadrado-perfeito EXATO.
    const auto r = detail::exact_sqrt((*dense)[0]);
    if (!r || r->is_zero()) return std::nullopt;
    const Expression minus = calc_detail::fold_exact(
        make_add({root, make_mul({number(-1), canon_rat_expr(*r)})}));
    const Expression plus = calc_detail::fold_exact(
        make_add({root, canon_rat_expr(*r)}));
    Rational scale;
    if (head) {
      const auto quotient = canon_rat_div(*head, *r);
      if (!quotient) return std::nullopt;
      scale = *quotient;
    } else {
      const auto quotient = canon_rat_div(Rational{1}, *r);
      if (!quotient) return std::nullopt;
      scale = *quotient;
    }
    primitive = calc_detail::scale_by(canon_rat_expr(scale),
                                      calc_integ::make_log_abs(calc_detail::fold_exact(minus / plus), assumptions));
  } else {
    return std::nullopt;
  }
  if (head && dense->size() == 3u) primitive = calc_detail::scale_by(canon_rat_expr(*head), primitive);
  TRACE_STEP("integrate/row_sqrt_reciprocal_linear", e, primitive,
             "BUG-INT grupo 6: fatia arcsec 2.27x / log 2.263 mônica; oráculo confirma no topo");
  return primitive;
}

std::optional<Expression> row_sincos_over_u(const Expression& e, const Expression& x) {
  const auto factors_opt = canon_flatten_range(e, identity_of(AlgebraicNodeType::Mul), 2, 2);
  if (!factors_opt) return std::nullopt;
  const std::vector<Expression>& factors = factors_opt.value();  // named local: vive o escopo
  const Expression* trig_factor = nullptr;
  const Expression* reciprocal_factor = nullptr;
  for (const Expression& factor : factors) {
    if (factor.type() == identity_of(FunctionalNodeType::Fn) &&
        (factor.fn_kind() == FnKind::Sin || factor.fn_kind() == FnKind::Cos) &&
        ast_arg_count(factor) == 1) {
      if (trig_factor) return std::nullopt;
      trig_factor = &factor;
    } else if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
               ast_arg_at(factor, 1).try_rational() == std::optional<Rational>{Rational{-1}}) {
      if (reciprocal_factor) return std::nullopt;
      reciprocal_factor = &factor;
    } else {
      return std::nullopt;
    }
  }
  if (!trig_factor || !reciprocal_factor) return std::nullopt;
  const Expression inner = ast_arg_at(*trig_factor, 0);
  if (!expr_equal(inner, ast_arg_at(*reciprocal_factor, 0))) return std::nullopt;
  const auto affine = calc_detail::affine_shape(inner, x);
  if (!affine || affine->slope.is_zero()) return std::nullopt;
  const auto inverse = canon_rat_div(Rational{1}, affine->slope);
  if (!inverse) return std::nullopt;
  const FnKind special = trig_factor->fn_kind() == FnKind::Sin ? FnKind::Si : FnKind::Ci;
  return calc_detail::scale_by(canon_rat_expr(*inverse), make_fn(special, {inner}));
}

std::optional<Expression> row_ei_log_exp(const Expression& e, const Expression& x) {
  const auto factors_opt = canon_flatten_range(e, identity_of(AlgebraicNodeType::Mul), 2, 2);
  if (!factors_opt) return std::nullopt;
  const std::vector<Expression>& factors = factors_opt.value();  // named local: vive o escopo
  const Expression* log_factor = nullptr;
  const Expression* exp_factor = nullptr;
  for (const Expression& factor : factors) {
    if (factor.type() == identity_of(FunctionalNodeType::Fn) && factor.fn_kind() == FnKind::Log &&
        ast_arg_count(factor) == 1 && expr_equal(ast_arg_at(factor, 0), x)) {
      if (log_factor) return std::nullopt;
      log_factor = &factor;
    } else if (factor.type() == identity_of(FunctionalNodeType::Fn) && factor.fn_kind() == FnKind::Exp &&
               ast_arg_count(factor) == 1 &&
               expr_equal(ast_arg_at(factor, 0), make_mul({number(-1), x}))) {
      if (exp_factor) return std::nullopt;
      exp_factor = &factor;
    } else {
      return std::nullopt;
    }
  }
  if (!log_factor || !exp_factor) return std::nullopt;
  return fold_exact(make_add({make_fn(FnKind::Ei, {make_mul({number(-1), x})}),
                              make_mul({number(-1), *exp_factor, log(x)})}));
}

std::optional<Expression> row_gauss_odd_moment(const Expression& e, const Expression& x) {
  const auto factors_opt = canon_flatten_range(e, identity_of(AlgebraicNodeType::Mul), 2, 2);
  if (!factors_opt) return std::nullopt;
  const std::vector<Expression>& factors = factors_opt.value();  // named local: vive o escopo
  const Expression* power_factor = nullptr;
  const Expression* exp_factor = nullptr;
  for (const Expression& factor : factors) {
    if (factor.type() == identity_of(FunctionalNodeType::Fn) && factor.fn_kind() == FnKind::Exp && ast_arg_count(factor) == 1) {
      if (exp_factor) return std::nullopt;
      exp_factor = &factor;
    } else if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
               expr_equal(ast_arg_at(factor, 0), x)) {
      if (power_factor) return std::nullopt;
      power_factor = &factor;
    } else {
      return std::nullopt;
    }
  }
  if (!exp_factor || !power_factor) return std::nullopt;
  const auto exponent = ast_arg_at(*power_factor, 1).try_rational();
  if (!exponent || !exponent->is_integer() || exponent->sign() < 0 ||
      !exponent->numerator().fits_long_long() || exponent->numerator().to_long_long() % 2 == 0)
    return std::nullopt;   // só potências ímpares não-negativas
  const auto dense = solver_detail::univariate_coeffs(ast_arg_at(*exp_factor, 0), x, Assumptions{}, 2u);  // teto: só expoente -x^2 (parada precoce)
  if (!dense || dense->size() != 3u || !(*dense)[0].is_zero() || !(*dense)[1].is_zero() ||
      (*dense)[2] != Rational{-1})
    return std::nullopt;   // expoente −x² mônico exato
  const long long n = (exponent->numerator().to_long_long() - 1) / 2;
  if (n > 20) return std::nullopt;   // teto de n! em long long: ausência honesta
  std::vector<Expression> sum;
  // n!/(n−j)! (fatorial decrescente) vezes x^{2(n−j)}, para j = 0..n.
  long long factorial_rem = 1;   // produto dos j inteiros superiores n·(n−1)·...
  for (long long j = 0; j <= n; ++j) {
    if (j > 0) factorial_rem *= (n - j + 1);   // (n−j+1)! acumulado: n!/(n−j)! = produto
    sum.push_back(make_mul({canon_rat_expr(Rational{factorial_rem, 1}),
                            make_pow(x, number(2 * (n - j)))}));
  }
  return fold_exact(make_mul({rational(-1, 2), *exp_factor, make_add(sum)}));
}

std::optional<Expression> row_gauss_moment(const Expression& e, const Expression& x) {
  const auto factors_opt = canon_flatten_range(e, identity_of(AlgebraicNodeType::Mul), 2, 2);
  if (!factors_opt) return std::nullopt;
  const std::vector<Expression>& factors = factors_opt.value();  // named local: vive o escopo
  const Expression* power_factor = nullptr;
  const Expression* exp_factor = nullptr;
  for (const Expression& factor : factors) {
    if (factor.type() == identity_of(FunctionalNodeType::Fn) && factor.fn_kind() == FnKind::Exp && ast_arg_count(factor) == 1) {
      if (exp_factor) return std::nullopt;
      exp_factor = &factor;
    } else if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
               expr_equal(ast_arg_at(factor, 0), x)) {
      if (power_factor) return std::nullopt;
      power_factor = &factor;
    } else {
      return std::nullopt;
    }
  }
  if (!exp_factor || !power_factor) return std::nullopt;
  const auto exponent = ast_arg_at(*power_factor, 1).try_rational();
  if (!exponent || !exponent->is_integer() || exponent->sign() < 0 ||
      !exponent->numerator().fits_long_long() || exponent->numerator().to_long_long() % 2 != 0)
    return std::nullopt;   // só potências pares não-negativas
  const auto dense = solver_detail::univariate_coeffs(ast_arg_at(*exp_factor, 0), x, Assumptions{}, 2u);  // teto: só expoente -x^2 (parada precoce)
  if (!dense || dense->size() != 3u || !(*dense)[0].is_zero() || !(*dense)[1].is_zero() ||
      (*dense)[2] != Rational{-1})
    return std::nullopt;   // expoente −x² mônico exato
  const long long n = exponent->numerator().to_long_long() / 2;
  if (n == 0) return std::nullopt;   // e^{−x²} puro: row_erf_gauss
  Expression moment = fold_exact(make_mul({rational(1, 2), make_pow(constant("pi"), rational(1, 2)),
                                           make_fn(FnKind::Erf, {x})}));
  for (long long k = 1; k <= n; ++k) {
    const Expression boundary =
        make_mul({rational(-1, 2), make_pow(x, number(2 * k - 1)), *exp_factor});
    moment = fold_exact(make_add({boundary,
                                  calc_detail::scale_by(rational(2 * k - 1, 2), moment)}));
  }
  return moment;
}

/**
 * @details Tenta as cinco linhas de precedência comum a Mul e Pow (atan, racional,
 * coeficiente transcendente, quadrática paramétrica e split de recíprocas), nesta ordem.
 * @return Primitiva da primeira linha que fecha, ou nullopt quando nenhuma fecha.
 */
std::optional<Expression> integrate_common_prefix(const Expression& e, const Expression& x,
                                                  int depth, const calc_integ::IntegrationTrail& trail,
                                                  const IntegRun& options) {
  if (const auto atan_row = row_atan(e, x, options)) return atan_row;
  if (const auto rational = row_rational(e, x, depth, trail, options)) return rational;
  /* [A3] coeficientes transcendentes: depois de row_rational, para os racionais
   * manterem a forma histórica. */
  if (const auto trans = row_atan_transcendental_coeff(e, x, options)) return trans;
  if (const auto param_quad = row_param_quadratic(e, x, options.assumptions)) return param_quad;
  if (const auto split = row_reciprocal_split(e, x, depth, trail, options)) return split;
  return std::nullopt;
}


}  // namespace symmath

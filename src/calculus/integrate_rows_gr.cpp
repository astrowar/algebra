// integrate_rows_gr.cpp — familia de metodos de primitiva (extraida do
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

// --- Linhas G&R §2.81–2.83 (páginas transcricoes/pagina_0290–0291.md) ---------------

// (arcsin(x/a))^n e (arccos(x/a))^n por fórmula fechada com somas de fatoriais

// duplos (2.811/2.812); x^n·arcsin(x/a) por redução a ∫x^{n+1}/√(a²−x²) (2.831/

// 2.832); arctan(c·x) direto (2.822.1). Todas com argumento afim c·x, c racional

// > 0 (a = 1/c > 0) e expoentes inteiros — o oráculo confirma contra o original.

namespace {
/// Binomial C(n,k) exato em Rational (divisão exata a cada passo); 0 fora de 0≤k≤n.
Rational gr_binom(long long n, long long k) {
  if (k < 0 || k > n) return Rational{};
  long long acc = 1;
  for (long long i = 1; i <= k; ++i) acc = acc * (n - k + i) / i;  // divisão exata a cada passo
  return Rational{acc, 1};
}
/// Fatorial n! exato em Rational.
Rational gr_fact(long long n) {
  long long acc = 1;
  for (long long i = 2; i <= n; ++i) acc *= i;
  return Rational{acc, 1};
}
// Lê arg = c·x (intercepto zero, c racional > 0); devolve a = 1/c.
std::optional<Rational> gr_positive_scale(const Expression& arg, const Expression& x) {
  const auto shape = affine_shape(arg, x);
  if (!shape || shape->slope.sign() <= 0) return std::nullopt;
  const auto intercept = shape->intercept.try_rational();
  if (!intercept || !intercept->is_zero()) return std::nullopt;
  return canon_rat_div(Rational{1}, shape->slope);
}
/// Potência x^n (n=1 devolve x nu, sem Pow degenerado).
Expression gr_pow_x(const Expression& x, long long n) {
  return n == 1 ? x : make_pow(x, number(n));
}
}  // namespace

/// Linha G&R 2.811/2.812: primitiva de (arcsin/arccos(c·x))^n, n≥2, por somas de fatoriais.

}  // namespace

std::optional<Expression> row_arcsin_power(const Expression& e, const Expression& x, int depth,
                                           const calc_integ::IntegrationTrail& trail) {
  if (calc_integ::on_trail(trail, e)) return std::nullopt;
  if (e.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(e) != 2) return std::nullopt;
  const Expression& base = ast_arg_at(e, 0);
  if (base.type() != identity_of(FunctionalNodeType::Fn) || ast_arg_count(base) != 1) return std::nullopt;
  const FnKind kind = base.fn_kind();
  if (kind != FnKind::ArcSin && kind != FnKind::ArcCos) return std::nullopt;
  const auto power = ast_arg_at(e, 1).try_rational();
  if (!power || !power->is_integer() || power->is_negative() || !power->numerator().fits_long_long())
    return std::nullopt;
  const long long n = power->numerator().to_long_long();
  if (n < 2) return std::nullopt;  // n = 1 já fecha em ibp_alone_row
  const auto a_opt = gr_positive_scale(ast_arg_at(base, 0), x);
  if (!a_opt) return std::nullopt;
  const Rational a = *a_opt;
  const Expression q = fold_exact(make_add({make_pow(canon_rat_expr(a), number(2)),
                                            scale_by(number(-1), make_pow(x, number(2)))}));
  std::vector<Expression> terms;
  for (long long k = 0; 2 * k <= n; ++k) {
    const Rational coeff = canon_rat_mul(gr_binom(n, 2 * k), gr_fact(2 * k));
    const Expression term = fold_exact(make_mul({
        canon_rat_expr((k % 2 == 0) ? coeff : canon_rat_neg(coeff)), x,
        make_pow(base, number(n - 2 * k))}));
    terms.push_back(term);
  }
  for (long long k = 1; 2 * k - 1 <= n; ++k) {
    const Rational coeff = canon_rat_mul(gr_binom(n, 2 * k - 1), gr_fact(2 * k - 1));
    const bool neg = (kind == FnKind::ArcSin) ? (k % 2 == 0) : (k % 2 == 1);
    const Expression term = fold_exact(make_mul({
        canon_rat_expr(neg ? canon_rat_neg(coeff) : coeff), make_pow(q, canon_rat_expr(Rational{1, 2})),
        make_pow(base, number(n - 2 * k + 1))}));
    terms.push_back(term);
  }
  return fold_exact(make_add(terms));
}

namespace {

// ∫x^m/√(a²−x²) dx (a racional > 0): recorrência I_m = [−x^{m−1}√Q + (m−1)a²·I_{m−2}]/m,

// bases m=0 (arcsin(x/a)) e m=1 (−√Q). É o resíduo que 2.831/2.832 deixam.

}  // namespace

std::optional<Expression> row_xn_sqrt_quadratic(const Expression& e, const Expression& x, int depth,
                                                const calc_integ::IntegrationTrail& trail,
                                                const IntegRun& options) {
  if (calc_integ::on_trail(trail, e)) return std::nullopt;
  std::vector<Expression> factors;
  canon_flatten(e, identity_of(AlgebraicNodeType::Mul), factors);
  if (factors.empty()) factors.push_back(e);
  long long m = 0;
  Expression q;
  bool saw_root = false;
  Expression const_factor = number(1);
  for (const Expression& factor : factors) {
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), x)) {
      const auto p = ast_arg_at(factor, 1).try_rational();
      if (!p || !p->is_integer() || p->is_negative() || !p->numerator().fits_long_long()) return std::nullopt;
      m = p->numerator().to_long_long();
    } else if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
               ast_arg_at(factor, 1).try_rational() &&
               *ast_arg_at(factor, 1).try_rational() == Rational{-1, 2}) {
      if (saw_root) return std::nullopt;
      saw_root = true;
      q = ast_arg_at(factor, 0);
    } else if (free_of(factor, x)) {
      const_factor = fold_exact(make_mul({const_factor, factor}));
    } else {
      return std::nullopt;  // outro fator dependente: fora
    }
  }
  if (!saw_root || q.is_null()) return std::nullopt;
  const auto dense = solver_detail::univariate_coeffs(q, x, Assumptions{});
  if (!dense || dense->size() != 3 || !(*dense)[1].is_zero() || (*dense)[2] != Rational{-1} ||
      (*dense)[0].sign() <= 0)
    return std::nullopt;  // Q = a² − x², a racional > 0
  const Rational a2 = (*dense)[0];
  const auto a_opt = rational_square_root(a2);
  if (!a_opt) return std::nullopt;
  const Rational a = *a_opt;
  const Expression root = make_pow(q, canon_rat_expr(Rational{1, 2}));
  auto scaled = [&](const Expression& inner) {
    return expr_equal(const_factor, number(1)) ? inner : fold_exact(make_mul({const_factor, inner}));
  };
  if (m == 0)
    return scaled(make_fn(FnKind::ArcSin, {fold_exact(make_mul({canon_rat_expr(*canon_rat_div(Rational{1}, a)), x}))}));
  if (m == 1) return scaled(scale_by(number(-1), root));
  calc_integ::IntegrationTrail deeper = trail;
  deeper.push_back(e);
  const Expression lower = make_mul({gr_pow_x(x, m - 2), make_pow(q, canon_rat_expr(Rational{-1, 2}))});
  const auto inner = integrate_node(lower, x, depth + 1, deeper, options);
  if (!inner) return std::nullopt;
  const Expression numer = fold_exact(make_add({
      scale_by(number(-1), make_mul({gr_pow_x(x, m - 1), root})),
      scale_by(canon_rat_expr(canon_rat_mul(Rational{m - 1}, a2)), *inner)}));
  const auto inv_m = canon_rat_div(Rational{1}, Rational{m});
  if (!inv_m) return std::nullopt;
  return scaled(scale_by(canon_rat_expr(*inv_m), numer));
}

namespace {

// x^n·arcsin(x/a) / x^n·arccos(x/a) (n ≥ 1): IBP com dv = dx → x^{n+1}/(n+1)·F

// ∓ 1/(n+1)·∫x^{n+1}/√(a²−x²) dx (resíduo fechado por row_xn_sqrt_quadratic).

}  // namespace

std::optional<Expression> row_xn_arcsin(const Expression& e, const Expression& x, int depth,
                                        const calc_integ::IntegrationTrail& trail,
                                        const IntegRun& options) {
  if (calc_integ::on_trail(trail, e)) return std::nullopt;
  std::vector<Expression> factors;
  canon_flatten(e, identity_of(AlgebraicNodeType::Mul), factors);
  if (factors.size() != 2) return std::nullopt;
  const Expression* power_factor = nullptr;
  const Expression* fn_factor = nullptr;
  for (const Expression& factor : factors) {
    if (factor.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(factor) == 1 &&
        (factor.fn_kind() == FnKind::ArcSin || factor.fn_kind() == FnKind::ArcCos)) {
      fn_factor = &factor;
    } else if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
               expr_equal(ast_arg_at(factor, 0), x)) {
      power_factor = &factor;
    } else {
      return std::nullopt;
    }
  }
  if (!power_factor || !fn_factor) return std::nullopt;
  const auto power = ast_arg_at(*power_factor, 1).try_rational();
  if (!power || !power->is_integer() || power->is_zero() || power->is_negative() ||
      !power->numerator().fits_long_long())
    return std::nullopt;
  const long long n = power->numerator().to_long_long();
  const auto a_opt = gr_positive_scale(ast_arg_at(*fn_factor, 0), x);
  if (!a_opt) return std::nullopt;
  const Rational a = *a_opt;
  const Expression q = fold_exact(make_add({make_pow(canon_rat_expr(a), number(2)),
                                            scale_by(number(-1), make_pow(x, number(2)))}));
  calc_integ::IntegrationTrail deeper = trail;
  deeper.push_back(e);
  const Expression rest_expr = make_mul({gr_pow_x(x, n + 1), make_pow(q, canon_rat_expr(Rational{-1, 2}))});
  const auto rest = integrate_node(rest_expr, x, depth + 1, deeper, options);
  if (!rest) return std::nullopt;
  const auto one_over_n1_opt = canon_rat_div(Rational{1}, Rational{n + 1});
  if (!one_over_n1_opt) return std::nullopt;
  const Rational one_over_n1 = *one_over_n1_opt;
  const Expression head = fold_exact(make_mul({canon_rat_expr(one_over_n1), gr_pow_x(x, n + 1), *fn_factor}));
  const Expression tail = scale_by(canon_rat_expr(one_over_n1), *rest);
  return fn_factor->fn_kind() == FnKind::ArcSin ? fold_exact(make_add({head, scale_by(number(-1), tail)}))
                                                 : fold_exact(make_add({head, tail}));
}

namespace {

// arctan(c·x) (c racional ≠ 0) e arctan(x/a) (a simbolo): x·arctan(...) −

// ln(1+c²x²)/(2c) resp. x·arctan(x/a) − (a/2)·ln(a²+x²) (2.822.1, a = 1/c).

}  // namespace

std::optional<Expression> row_arctan_scaled(const Expression& e, const Expression& x, const Assumptions& assumptions) {
  if (e.type() != identity_of(FunctionalNodeType::Fn) || ast_arg_count(e) != 1 ||
      e.fn_kind() != FnKind::ArcTan)
    return std::nullopt;
  const Expression& arg = ast_arg_at(e, 0);
  if (const auto shape = affine_shape(arg, x)) {
    if (shape->slope.is_zero()) return std::nullopt;
    const auto intercept = shape->intercept.try_rational();
    if (!intercept || !intercept->is_zero()) return std::nullopt;
    const Rational c = shape->slope;
    const Expression denom = fold_exact(make_add({number(1),
                                                  make_mul({make_pow(canon_rat_expr(c), number(2)), make_pow(x, number(2))})}));
    const auto inv_2c = canon_rat_div(Rational{-1}, canon_rat_mul(Rational{2}, c));
    if (!inv_2c) return std::nullopt;
    return fold_exact(make_add({make_mul({x, e}), scale_by(canon_rat_expr(*inv_2c), calc_integ::make_log_abs(denom, assumptions))}));
  }
  // arg = x·a^{-1} (a simbolo livre): x·arctan(x/a) − (a/2)·ln(a²+x²).
  std::vector<Expression> factors;
  canon_flatten(arg, identity_of(AlgebraicNodeType::Mul), factors);
  if (factors.size() != 2) return std::nullopt;
  for (const Expression& factor : factors) {
    if (expr_equal(factor, x)) continue;
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        ast_arg_at(factor, 0).type() == identity_of(AtomicNodeType::Symbol) &&
        ast_arg_at(factor, 1).try_rational() && *ast_arg_at(factor, 1).try_rational() == Rational{-1}) {
      const Expression a = ast_arg_at(factor, 0);
      const Expression denom = fold_exact(make_add({make_pow(a, number(2)), make_pow(x, number(2))}));
      return fold_exact(make_add({make_mul({x, e}),
                                  fold_exact(make_mul({canon_rat_expr(Rational{-1, 2}), a, calc_integ::make_log_abs(denom, assumptions)}))}));
    }
    return std::nullopt;
  }
  return std::nullopt;
}

namespace {

// --- Linhas G&R §2.85x (páginas transcricoes/pagina_0294.md) --------------------

// arctan(x)/(α+βx)² (2.855), x·arctan(x)/√(1−x²) (2.858),

// x²·arctan(x)/(1+x²) (2.856.2) e arctan(x)/√(a+bx²)³ (2.859, a≠b, b>0: arctan

// para a<b, log para a>b). Coeficientes racionais; o oráculo confirma.

}  // namespace

std::optional<Expression> row_arctan_over_square(const Expression& e, const Expression& x, const Assumptions& assumptions) {
  std::vector<Expression> factors;
  canon_flatten(e, identity_of(AlgebraicNodeType::Mul), factors);
  if (factors.size() != 2) return std::nullopt;
  const Expression* arctan_factor = nullptr;
  const Expression* denom_factor = nullptr;
  for (const Expression& factor : factors) {
    if (factor.type() == identity_of(FunctionalNodeType::Fn) && factor.fn_kind() == FnKind::ArcTan &&
        ast_arg_count(factor) == 1 && expr_equal(ast_arg_at(factor, 0), x)) {
      arctan_factor = &factor;
    } else if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
               *ast_arg_at(factor, 1).try_rational() == Rational{-2}) {
      denom_factor = &factor;
    } else {
      return std::nullopt;
    }
  }
  if (!arctan_factor || !denom_factor) return std::nullopt;
  const auto dense = solver_detail::univariate_coeffs(ast_arg_at(*denom_factor, 0), x, Assumptions{});
  if (!dense || dense->size() != 2) return std::nullopt;  // α + β·x, β ≠ 0
  const Rational alpha = (*dense)[0];
  const Rational beta = (*dense)[1];
  if (beta.is_zero()) return std::nullopt;
  const Rational norm = canon_rat_add(canon_rat_mul(alpha, alpha), canon_rat_mul(beta, beta));
  if (norm.is_zero()) return std::nullopt;
  const Expression lin = fold_exact(make_add({canon_rat_expr(alpha),
                                              make_mul({canon_rat_expr(beta), x})}));
  const Expression sqrt_one_plus = make_pow(fold_exact(make_add({number(1), make_pow(x, number(2))})),
                                            canon_rat_expr(Rational{1, 2}));
  const Expression log_term = calc_integ::make_log_abs(fold_exact(make_mul({lin, make_pow(sqrt_one_plus, canon_rat_expr(Rational{-1}))})), assumptions);
  const Expression ratio = fold_exact(make_mul({
      make_add({canon_rat_expr(beta), scale_by(number(-1), make_mul({canon_rat_expr(alpha), x}))}),
      make_pow(lin, canon_rat_expr(Rational{-1}))}));
  const Expression inner = fold_exact(make_add({log_term, scale_by(number(-1), make_mul({ratio, *arctan_factor}))}));
  const auto inv_norm = canon_rat_div(Rational{1}, norm);
  if (!inv_norm) return std::nullopt;
  return scale_by(canon_rat_expr(*inv_norm), inner);
}

namespace {

/// Linha específica: primitiva de x·arctan(x)/√(1−x²).

}  // namespace

std::optional<Expression> row_arctan_sqrt_one_minus(const Expression& e, const Expression& x) {
  std::vector<Expression> factors;
  canon_flatten(e, identity_of(AlgebraicNodeType::Mul), factors);
  if (factors.size() != 3) return std::nullopt;
  bool saw_x = false, saw_arctan = false, saw_root = false;
  for (const Expression& factor : factors) {
    if (expr_equal(factor, x)) {
      saw_x = true;
    } else if (factor.type() == identity_of(FunctionalNodeType::Fn) && factor.fn_kind() == FnKind::ArcTan &&
               ast_arg_count(factor) == 1 && expr_equal(ast_arg_at(factor, 0), x)) {
      saw_arctan = true;
    } else if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
               *ast_arg_at(factor, 1).try_rational() == Rational{-1, 2}) {
      const auto dense = solver_detail::univariate_coeffs(ast_arg_at(factor, 0), x, Assumptions{});
      if (!dense || dense->size() != 3 || (*dense)[0] != Rational{1} || !(*dense)[1].is_zero() ||
          (*dense)[2] != Rational{-1})
        return std::nullopt;
      saw_root = true;
    } else {
      return std::nullopt;
    }
  }
  if (!saw_x || !saw_arctan || !saw_root) return std::nullopt;
  const Expression arctan_x = make_fn(FnKind::ArcTan, {x});
  const Expression sqrt_q = make_pow(fold_exact(make_add({number(1),
                                                          scale_by(number(-1), make_pow(x, number(2)))})) ,
                                                canon_rat_expr(Rational{1, 2}));
  const Expression sqrt2 = make_pow(number(2), canon_rat_expr(Rational{1, 2}));
  const Expression shifted = make_fn(FnKind::ArcTan,
                                     {fold_exact(make_mul({sqrt2, x, make_pow(sqrt_q, canon_rat_expr(Rational{-1}))}))});
  return fold_exact(make_add({scale_by(number(-1), make_mul({sqrt_q, arctan_x})),
                              make_mul({sqrt2, shifted}),
                              scale_by(number(-1), make_fn(FnKind::ArcSin, {x}))}));
}

namespace {

/// Linha específica: primitiva de x²·arctan(x)/(1+x²).

}  // namespace

std::optional<Expression> row_arctan_x2_over_one_plus(const Expression& e, const Expression& x, const Assumptions& assumptions) {
  std::vector<Expression> factors;
  canon_flatten(e, identity_of(AlgebraicNodeType::Mul), factors);
  if (factors.size() != 3) return std::nullopt;
  bool saw_x2 = false, saw_arctan = false, saw_denom = false;
  for (const Expression& factor : factors) {
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), x) && *ast_arg_at(factor, 1).try_rational() == Rational{2}) {
      saw_x2 = true;
    } else if (factor.type() == identity_of(FunctionalNodeType::Fn) && factor.fn_kind() == FnKind::ArcTan &&
               ast_arg_count(factor) == 1 && expr_equal(ast_arg_at(factor, 0), x)) {
      saw_arctan = true;
    } else if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
               *ast_arg_at(factor, 1).try_rational() == Rational{-1}) {
      const auto dense = solver_detail::univariate_coeffs(ast_arg_at(factor, 0), x, Assumptions{});
      if (!dense || dense->size() != 3 || (*dense)[0] != Rational{1} || !(*dense)[1].is_zero() ||
          (*dense)[2] != Rational{1})
        return std::nullopt;
      saw_denom = true;
    } else {
      return std::nullopt;
    }
  }
  if (!saw_x2 || !saw_arctan || !saw_denom) return std::nullopt;
  const Expression denom = fold_exact(make_add({number(1), make_pow(x, number(2))}));
  return fold_exact(make_add({make_mul({x, make_fn(FnKind::ArcTan, {x})}),
                              scale_by(rational(-1, 2), calc_integ::make_log_abs(denom, assumptions)),
                              scale_by(rational(-1, 2), make_pow(make_fn(FnKind::ArcTan, {x}), number(2)))}));
}

namespace {

/// Linha específica: primitiva de arctan(x)·(a+bx²)^(-3/2) por partes (a<b: arctan; a>b>0: log).

/// Derivação (a>b): partes com ∫dx/(a+bx²)^(3/2) = x/(a·√(a+bx²)) deixa o resíduo

/// -(1/a)·∫x·dx/((1+x²)·√(a+bx²)); com t=√(a+bx²), x·dx = t·dt/b, o resíduo vira

/// -(1/a)·∫dt/(t²-(a-b)) = -(1/(2a·√(a-b)))·(log(√(a+bx²)-√(a-b)) - log(√(a+bx²)+√(a-b))).

/// (Equivalente ao log da razão (√Q-√(a-b))/(√Q+√(a-b)) — transcrição G&R 2.859 traz o

/// sinal oposto nesse termo; a forma acima é a que a derivação prova. Publicação só se o

/// oráculo de derivação confirmar; guarda b>0 garante √Q ≥ √a > √(a-b) > 0 no domínio.)

}  // namespace

std::optional<Expression> row_arctan_over_sqrt_cubed(const Expression& e, const Expression& x) {
  std::vector<Expression> factors;
  canon_flatten(e, identity_of(AlgebraicNodeType::Mul), factors);
  if (factors.size() != 2) return std::nullopt;
  const Expression* arctan_factor = nullptr;
  Expression quad;
  for (const Expression& factor : factors) {
    if (factor.type() == identity_of(FunctionalNodeType::Fn) && factor.fn_kind() == FnKind::ArcTan &&
        ast_arg_count(factor) == 1 && expr_equal(ast_arg_at(factor, 0), x)) {
      arctan_factor = &factor;
    } else if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
               *ast_arg_at(factor, 1).try_rational() == Rational{-3, 2}) {
      quad = ast_arg_at(factor, 0);
    } else if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
               *ast_arg_at(factor, 1).try_rational() == Rational{-1} &&
               ast_arg_at(factor, 0).type() == identity_of(AlgebraicNodeType::Pow) &&
               ast_arg_count(ast_arg_at(factor, 0)) == 2 &&
               *ast_arg_at(ast_arg_at(factor, 0), 1).try_rational() == Rational{3} &&
               ast_arg_at(ast_arg_at(factor, 0), 0).type() == identity_of(AlgebraicNodeType::Pow) &&
               ast_arg_count(ast_arg_at(ast_arg_at(factor, 0), 0)) == 2 &&
               *ast_arg_at(ast_arg_at(ast_arg_at(factor, 0), 0), 1).try_rational() == Rational{1, 2}) {
      // Forma do parser: (√(a+bx²)^3)^(-1) — desmonta para (a+bx²)^(-3/2).
      quad = ast_arg_at(ast_arg_at(ast_arg_at(factor, 0), 0), 0);
    } else {
      return std::nullopt;
    }
  }
  if (!arctan_factor || quad.is_null()) return std::nullopt;
  const auto dense = solver_detail::univariate_coeffs(quad, x, Assumptions{});
  if (!dense || dense->size() != 3 || !(*dense)[1].is_zero()) return std::nullopt;
  const Rational a = (*dense)[0];
  const Rational b = (*dense)[2];
  if (a.is_zero() || a == b) return std::nullopt;
  const Expression sqrt_quad = make_pow(quad, canon_rat_expr(Rational{1, 2}));
  const auto inv_a = canon_rat_div(Rational{1}, a);
  if (!inv_a) return std::nullopt;
  const Expression head = fold_exact(make_mul({x, *arctan_factor, canon_rat_expr(*inv_a),
                                               make_pow(sqrt_quad, canon_rat_expr(Rational{-1}))}));
  if (b.sign() > 0 && b > a) {
    // arctan(√((a+bx²)/(b−a))): argumento = √quad / √(b−a) (raiz irracional ok)
    const Expression root_ba = make_pow(canon_rat_expr(canon_rat_sub(b, a)), canon_rat_expr(Rational{1, 2}));
    const Expression arg = fold_exact(make_mul({sqrt_quad, make_pow(root_ba, canon_rat_expr(Rational{-1}))}));
    const Expression tail = fold_exact(make_mul({
        canon_rat_expr(Rational{-1}), canon_rat_expr(*inv_a),
        make_pow(root_ba, canon_rat_expr(Rational{-1})), make_fn(FnKind::ArcTan, {arg})}));
    return fold_exact(make_add({head, tail}));
  }
  if (b.sign() > 0 && a > b) {
    // Forma log de 2.859 (a>b>0): -(1/(2a·√(a-b)))·(log(√Q-√(a-b)) - log(√Q+√(a-b))),
    // √Q = √(a+bx²). Em forma de diferença (não razão) para que o provador de radicais
    // do oráculo possa fechar; só publica se a derivação confirmar (verified_primitive).
    const Expression root_ab = make_pow(canon_rat_expr(canon_rat_sub(a, b)), canon_rat_expr(Rational{1, 2}));
    const Expression minus_root = fold_exact(make_add({sqrt_quad, make_mul({number(-1), root_ab})}));
    const Expression plus_root = fold_exact(make_add({sqrt_quad, root_ab}));
    // make_log_abs: √Q+√(a-b) é provado positivo (log sem Abs); √Q-√(a-b) não é
    // provado sintaticamente (embora >0 em b>0, a>b), logo log|·| — a derivada é a
    // mesma onde definida e é a forma que o oráculo confirma (medido: log puro recusa).
    const Expression log_diff = fold_exact(make_add({
        calc_integ::make_log_abs(minus_root, Assumptions{}),
        make_mul({number(-1), calc_integ::make_log_abs(plus_root, Assumptions{})})}));
    const Expression tail = fold_exact(make_mul({
        canon_rat_expr(Rational{-1, 2}), canon_rat_expr(*inv_a),
        make_pow(root_ab, canon_rat_expr(Rational{-1})), log_diff}));
    return fold_exact(make_add({head, tail}));
  }
  return std::nullopt;
}

std::optional<Expression> row_sec_csc(const Expression& e, const Expression& x,
                                      const Assumptions& assumptions) {
  if (e.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(e) != 2) return std::nullopt;
  const auto power = ast_arg_at(e, 1).try_rational();
  if (!power || *power != Rational{-1}) return std::nullopt;
  const Expression base = ast_arg_at(e, 0);
  if (base.type() != identity_of(FunctionalNodeType::Fn) || ast_arg_count(base) != 1) return std::nullopt;
  const FnKind kind = base.fn_kind();
  if (kind != FnKind::Cos && kind != FnKind::Sin) return std::nullopt;
  const Expression u = ast_arg_at(base, 0);
  const auto affine = affine_shape(u, x);
  if (!affine || affine->slope.is_zero()) return std::nullopt;
  Expression body;
  if (kind == FnKind::Cos) {
    body = make_add({make_pow(base, number(-1)), make_fn(FnKind::Tan, {u})});
  } else {
    body = make_add({make_pow(base, number(-1)),
                     make_mul({number(-1), make_fn(FnKind::Cos, {u}) / make_fn(FnKind::Sin, {u})})});
  }
  return scale_by(canon_rat_expr(one_over(affine->slope)),
                  calc_integ::make_log_abs(body, assumptions));
}

std::optional<Expression> row_arcsinh_xn(const Expression& e, const Expression& x, int depth,
                                          const calc_integ::IntegrationTrail& trail,
                                          const IntegRun& options) {
  if (calc_integ::on_trail(trail, e)) return std::nullopt;
  if (e.type() != identity_of(FunctionalNodeType::Fn) || ast_arg_count(e) != 1) return std::nullopt;
  const FnKind kind = e.fn_kind();
  if (kind != FnKind::ArcSinh && kind != FnKind::ArcCosh) return std::nullopt;
  const Expression arg = ast_arg_at(e, 0);
  long long n = 1;
  if (!expr_equal(arg, x)) {
    if (arg.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(arg) != 2 ||
        !expr_equal(ast_arg_at(arg, 0), x))
      return std::nullopt;
    const auto power = ast_arg_at(arg, 1).try_rational();
    if (!power || !power->is_integer() || power->is_negative() || power->is_zero() ||
        !power->numerator().fits_long_long())
      return std::nullopt;  // n inteiro >= 1 (n=0 excluído por DEC-13)
    n = power->numerator().to_long_long();
  }
  if (n == 1) {
    // Sem fold_exact no radicando: fold_sum reordena Add para constante-primeiro
    // (add(-1, x^2)), enquanto a derivada de arccosh (diff_detail) monta
    // add(x^2, -1) — a ordem diverge e o cancelamento x·F′ − x·(√)⁻¹ não
    // fecha na perna fraca de equivalence(). Manter a ordem do builder.
    const Expression radicand = kind == FnKind::ArcSinh
                                    ? make_add({number(1), make_pow(x, number(2))})
                                    : make_add({make_pow(x, number(2)), number(-1)});
    const Expression primitive = make_add({
        make_mul({x, e}), make_mul({number(-1), make_pow(radicand, rational(1, 2))})});
    TRACE_STEP("integrate/row_arcsinh_xn", e, primitive,
               "IBP n=1: x*F(x) - sqrt(1+x^2) resp. x*F(x) - sqrt(x^2-1)");
    return primitive;
  }
  if (n > LLONG_MAX / 2) return std::nullopt;
  const Expression radicand = kind == FnKind::ArcSinh
                                  ? make_add({number(1), make_pow(x, number(2 * n))})
                                  : make_add({make_pow(x, number(2 * n)), number(-1)});
  const Expression rest_expr = fold_exact(make_mul({make_pow(x, number(n)),
                                                    make_pow(radicand, rational(-1, 2))}));
  calc_integ::IntegrationTrail deeper = trail;
  deeper.push_back(e);
  deeper.push_back(rest_expr);
  const auto rest = integrate_node(rest_expr, x, depth + 1, deeper, options);
  if (!rest) return std::nullopt;  // residual não fecha: recusa nomeada no topo
  const Expression primitive = fold_exact(make_add({make_mul({x, e}), make_mul({number(-n), *rest})}));
  TRACE_STEP("integrate/row_arcsinh_xn", e, primitive,
             "IBP n>=2: x*F(x^n) - n*residual (residual fechado pelo motor)");
  return primitive;
}

namespace {

/// Despacho por família/subtipo: normaliza torres e roteia cada forma para a sua linha de primitiva.

}  // namespace

}  // namespace symmath

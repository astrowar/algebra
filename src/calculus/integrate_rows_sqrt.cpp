// integrate_rows_sqrt.cpp — familia de metodos de primitiva (extraida do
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

// --- UNIDADE 6: LINHA √-QUADRÁTICA (G&R 2.2xx — formas √(a+bx+cx²)) --------------------------

// Reconhece numer·Q^{−1/2} com Q quadrático denso [c,b,a]. Numerador NÃO-constante ⇒ divisão

// euclidiana N = s·Q′ + r: a parcela s·Q′/√Q volta à tabela (composite de u-sub estrutura); a

// constante cai na forma-padrão abaixo. Forma-padrão completa o quadrado em ARITMÉTICA RACIONAL

// EXATA (verificação à mão: d/dx da primitiva = 1/√Q):

//   a = k² > 0:  ∫dx/√Q = log(k·(x + b/2a) + √Q)/k               (valem TODO sinal de T);

//   a = −k² < 0: ∫dx/√Q = asin(w/t)/k,  w = k·x − b/(2k),  t = √T > 0,  T = c − b²/(4a).

// Raízes irracionais ⇒ AUSÊNCIA honesta (política fold_exact do módulo — nunca aproximação).

using solver_detail::DensePoly;

}  // namespace

Expression quadratic_from_coeffs(const DensePoly& q, const Expression& var) {
  std::vector<Expression> terms;
  if (!q.empty() && !q[0].is_zero()) terms.push_back(canon_rat_expr(q[0]));
  if (q.size() > 1 && !q[1].is_zero())
    terms.push_back(make_mul({canon_rat_expr(q[1]), var}));
  if (q.size() > 2 && !q[2].is_zero())
    terms.push_back(make_mul({canon_rat_expr(q[2]), make_pow(var, number(2))}));
  return terms.empty() ? number(0) : calc_detail::fold_exact(make_add(terms));
}

std::optional<Expression> sqrt_log_form(const DensePoly& q, const Expression& var,
                                        const Rational& k, const Expression& root_expression,
                                        const Assumptions& assumptions) {
  const auto intercept = canon_rat_div(q[1], canon_rat_mul(Rational{2}, q[2]));
  const auto inverse = k.is_zero() ? std::nullopt : canon_rat_div(Rational{1}, k);
  if (!intercept || !inverse) return std::nullopt;
  const Expression completed = calc_detail::fold_exact(
      make_mul({canon_rat_expr(k),
                calc_detail::fold_exact(make_add({var, canon_rat_expr(*intercept)}))}));
  const Expression inner = calc_detail::fold_exact(
      make_add({completed, make_pow(root_expression, rational(1, 2))}));
  return scale_by(canon_rat_expr(*inverse), calc_integ::make_log_abs(inner, assumptions));
}

bool perfect_square_degenerate(const DensePoly& q) {
  if (q.size() != 3 || q[2].is_zero()) return false;
  const Rational discrim =
      canon_rat_add(canon_rat_mul(q[1], q[1]),
                    canon_rat_neg(canon_rat_mul(canon_rat_mul(Rational{4}, q[0]), q[2])));
  return discrim.is_zero();   // T=0 ⇒ raiz dupla racional ⇒ afim ao quadrado sobre Q
}

std::optional<Expression> sqrt_standard_form(const DensePoly& q, const Expression& var, const Assumptions& assumptions) {
  if (q.size() != 3 || q[2].is_zero()) return std::nullopt;   // grau ≠ 2: fora daqui
  if (perfect_square_degenerate(q)) return std::nullopt;       // [SHC-137] T=0: recusa nomeada
  const Expression root_expression = quadratic_from_coeffs(q, var);
  if (const auto k = rational_square_root(q[2])) return sqrt_log_form(q, var, *k, root_expression, assumptions);
  const auto k_neg = rational_square_root(canon_rat_neg(q[2]));   // −a = k² → asin-form
  if (!k_neg || k_neg->is_zero()) return std::nullopt;
  const auto b_over_4a =
      canon_rat_div(canon_rat_mul(q[1], q[1]), canon_rat_mul(Rational{4}, q[2]));
  if (!b_over_4a) return std::nullopt;
  const Rational t_value = canon_rat_add(q[0], canon_rat_neg(*b_over_4a));
  const auto t_root = (!t_value.is_negative() && !t_value.is_zero())
                          ? rational_square_root(t_value)
                          : std::nullopt;
  if (!t_root) return std::nullopt;                           // T ≤ 0 ou √T irracional: ausência
  const auto w_intercept = canon_rat_div(canon_rat_neg(q[1]), canon_rat_mul(Rational{2}, *k_neg));
  const auto t_inverse = canon_rat_div(Rational{1}, *t_root);
  const auto k_inverse = canon_rat_div(Rational{1}, *k_neg);
  if (!w_intercept || !t_inverse || !k_inverse) return std::nullopt;
  const Expression w = calc_detail::fold_exact(
      make_add({make_mul({canon_rat_expr(*k_neg), var}), canon_rat_expr(*w_intercept)}));
  const Expression argument =
      calc_detail::fold_exact(make_mul({canon_rat_expr(*t_inverse), w}));
  return scale_by(canon_rat_expr(*k_inverse), make_fn(FnKind::ArcSin, {argument}));
}

std::optional<Expression> row_sqrt_quadratic(const Expression& e, const Expression& x, int depth,
                                             const calc_integ::IntegrationTrail& trail, const IntegRun& options) {
  if (calc_integ::on_trail(trail, e)) return std::nullopt;
  std::vector<Expression> factors;
  canon_flatten(e, identity_of(AlgebraicNodeType::Mul), factors);
  if (factors.empty()) factors.push_back(e);                  // Pow puro sem multiplicadores
  Expression q_base;
  std::size_t half_count = 0;
  std::vector<Expression> rest;
  for (const Expression& factor : factors) {
    const auto power = factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2
                           ? ast_arg_at(factor, 1).try_rational()
                           : std::nullopt;
    if (power && *power == Rational{-1, 2}) {
      ++half_count;
      q_base = ast_arg_at(factor, 0);
      continue;
    }
    rest.push_back(factor);
  }
  if (half_count != 1 || q_base.is_null()) return std::nullopt;
  const auto dense_q = solver_detail::univariate_coeffs(q_base, x, Assumptions{});
  if (!dense_q) return std::nullopt;
  const Expression numer = rest.empty() ? number(1) : fold_exact(make_mul(rest));
  if (free_of(numer, x)) {   // numerador CONSTANTE: forma-padrão ESCALADA por ele (não descartar!)
    const auto standard = sqrt_standard_form(*dense_q, x, options.assumptions);
    if (!standard) return std::nullopt;
    return scale_by(numer, *standard);
  }
  const auto dense_n = solver_detail::univariate_coeffs(numer, x, Assumptions{});
  if (!dense_n || dense_n->size() > 2 || dense_q->size() != 3) return std::nullopt;
  // N = s·Q′ + r com Q′ = b + 2a·x (álgebra linear exata 2×2).
  const auto s = canon_rat_div((*dense_n)[1], canon_rat_mul(Rational{2}, (*dense_q)[2]));
  if (!s) return std::nullopt;
  const Rational r =
      canon_rat_add(dense_n->empty() ? Rational{} : (*dense_n)[0], canon_rat_neg(canon_rat_mul(*s, (*dense_q)[1])));
  const Expression prime = calc_detail::fold_exact(
      make_add({canon_rat_expr((*dense_q)[1]),
                make_mul({canon_rat_expr(canon_rat_mul(Rational{2}, (*dense_q)[2])), x})}));
  const Expression root_pow = make_pow(q_base, rational(-1, 2));
  calc_integ::IntegrationTrail deeper = trail;
  deeper.push_back(e);
  const auto high = integrate_node(fold_exact(make_mul({canon_rat_expr(*s), prime, root_pow})),
                                   x, depth + 1, deeper, options);
  if (!high) return std::nullopt;
  if (r.is_zero()) return high;
  const auto low = integrate_node(scale_by(canon_rat_expr(r), root_pow), x, depth + 1, deeper, options);
  if (!low) return std::nullopt;
  return fold_exact(make_add({*high, *low}));
}

namespace {

// Canal tipado da tentativa de primitiva (§15/E-01): o nullopt de verified_primitive

// distinguia "nenhuma linha propôs" de "o oráculo rejeitou" — agora o chamador que

// PUBLICA a recusa lê `failure` (append-only FailureKind): BudgetExhausted quando o

// corte depth>kMaxDepth cortou a busca; NotProven quando um candidato existia mas as

// três pernas do oráculo (original/colapsada/expandida) não fecharam; NotSupported

// (legado, preservado) quando nenhuma linha propôs. SingularityEncountered/Divergent

// NÃO são emitidos aqui: este gate não decide polo nem divergência (isso é dos gates

// definidos/impróprios, que já publicam Divergent) — inventá-los seria palpite.

}  // namespace

}  // namespace symmath

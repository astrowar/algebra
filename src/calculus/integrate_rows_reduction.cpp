// integrate_rows_reduction.cpp — familia de metodos de primitiva (extraida do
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

// --- UNIDADE 5: REDUÇÃO POR RECORRÊNCIA de potências de sen/cos/sinh/cosh (G&R 2.511/2.512

// trig, 2.414 família hiperbólica). Fórmulas mecânicas clássicas:

//   ∫fⁿ = s₁·(f^{n−1}·g)/n + s₂·((n−1)/n)·∫f^{n−2},  (f,g) ∈ {(sen,cos),(cos,sen),(sinh,cosh),
//   (cosh,sinh)}; s₁ = −1 só para sen, s₂ = −1 só para sinh; base n≤1 cai nas linhas existentes.

// Termina por n decrescente; o ORÁCULO confirma cada proposta (as identidades piragráficas da

// prova vivem em integ_trigpow — normalizador de base de potências).

}  // namespace

std::optional<ReductionFrame> reduction_frame(const Expression& e) {
  if (e.type() != identity_of(AlgebraicNodeType::Pow)) return std::nullopt;
  if (ast_arg_count(e) != 2 || ast_arg_at(e, 0).type() != identity_of(FunctionalNodeType::Fn) ||
      ast_arg_count(ast_arg_at(e, 0)) != 1)
    return std::nullopt;
  const Expression base = ast_arg_at(e, 0);
  const auto exponent = ast_arg_at(e, 1).try_rational();
  if (!exponent || !exponent->is_integer() || !exponent->numerator().fits_long_long())
    return std::nullopt;
  const long long n = exponent->numerator().to_long_long();
  if (n < 2) return std::nullopt;
  ReductionFrame frame{base, Expression{}, n, Rational{1}, Rational{1}};
  // [CAT-B] Par relacional + sinais de redução vêm do catálogo canônico (TRA-20 — o exemplo
  // canônico do anti-padrão citado pelo dono): Sin↔Cos com primeiro=−1, Sinh↔Cosh com
  // cauda=−1 são DADOS (linha da tabela); a recorrência em row_power_reduction é a técnica
  // genérica já escrita uma vez. Kinds sem par mantêm a ausência honesta do default antigo.
  const auto spec = internal::fn_spec(base.fn_kind());
  if (!spec || !spec->has_reduction_pair) return std::nullopt;
  frame.partner = make_fn(spec->reduction_partner, {ast_arg_at(base, 0)});
  frame.first_sign = Rational{static_cast<int>(spec->reduction_first_sign)};
  frame.tail_sign = Rational{static_cast<int>(spec->reduction_tail_sign)};
  return frame;
}

std::optional<Expression> row_power_reduction(const Expression& e, const Expression& x, int depth,
                                             const calc_integ::IntegrationTrail& trail, const IntegRun& options) {
  const auto frame = reduction_frame(e);
  if (!frame) return std::nullopt;
  const Rational n(frame->power);
  const Rational one{1};
  // termo 1: sinal/n · f^{n−1}·partner — primitiva em u (argumento); em x divide por u'.
  const auto head_coeff = canon_rat_div(canon_rat_mul(frame->first_sign, one), n);
  if (!head_coeff) return std::nullopt;
  const Expression head = scale_by(
      canon_rat_expr(*head_coeff),
      make_mul({make_pow(frame->f, number(frame->power - 1)), frame->partner}));
  // [AFFINE] u afim (u' constante, inclusive simbólica/imaginária): o mesmo 1/u' do caso Fn
  // (proporcionalidade monomial); u' não constante ⇒ nullopt — a proposta sem o fator era
  // rejeitada pelo oráculo de qualquer forma (medido: sin(2x)², sin(I·x)² recusavam).
  const Expression jacobian = differentiate(ast_arg_at(frame->f, 0), x);
  if (jacobian.is_null()) return std::nullopt;
  const auto scale = proportional_scale_expr(number(1), jacobian, x);
  if (!scale) return std::nullopt;
  const Expression scaled_head = scale_by(*scale, head);
  // cauda: ((n−1)/n)·∫f^{n−2} — recursão sobre potência estritamente menor (termina em n≤1).
  // A recursão já integra em x (carrega seu próprio 1/u'), logo a cauda NÃO é reescalada.
  calc_integ::IntegrationTrail deeper = trail;
  deeper.push_back(e);
  const auto inner = integrate_node(
      frame->power == 2 ? number(1)
                        : make_pow(frame->f, number(frame->power - 2)),
      x, depth + 1, deeper, options);
  if (!inner) return std::nullopt;
  const auto tail = canon_rat_div(
      canon_rat_mul(frame->tail_sign, canon_rat_add(n, canon_rat_neg(one))), n);
  if (!tail) return std::nullopt;
  return calc_detail::fold_exact(make_add({scaled_head, scale_by(canon_rat_expr(*tail), *inner)}));
}


}  // namespace symmath

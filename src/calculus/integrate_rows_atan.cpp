// integrate_rows_atan.cpp — familia de metodos de primitiva (extraida do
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

// --- [DEC-29] Discriminante simbólico NEGATIVO: rota atan da soma-de-quadrados ---------------------

// den ≡ A·u² + b² com A racional QUADRADO PERFEITO k² > 0 (quadratic_term_shape exige positivo;

// k = √A via rational_square_root — lead não-quadrado permanece AUSÊNCIA honesta, mesma política

// da perna numérica), u afim em x (slope ≠ 0) e b NÃO-racional livre de x (ex.: x²+a²,

// discriminante −4A·b² sem raiz em Q(a)). Primitiva N·atan(k·u/b)/(k·slope·b): derivada é

// exatamente N/(A·(u²+b²)) para todo b≠0 — o sinal de b entra ÍMPAR em atan(k·u/b) e PAREADO no

// coeficiente, logo a forma vale ∀b real≠0 (adversarial b<0 coberto por teste). GATE DECLARADO

// do chamador (DEC-29): AntiderivativeDomain::Real + nonzero(b) no canal posicional de

// assumptions (unificacao A3: antes de options, nunca dentro de IntegrateOptions).

// Sem os dois, esta linha devolve nullopt e a AUSÊNCIA nomeada anterior permanece contrato

// (golden param-ln-x2-plus-a2 intocado; ConditionalUnchecked REJEITADO).

}  // namespace

std::optional<SymbolicSquareDen> read_symbolic_square_den(const Expression& den,
                                                          const Expression& x) {
  if (den.type() != identity_of(AlgebraicNodeType::Add) || ast_arg_count(den) != 2) return std::nullopt;
  const Rational two{2};
  for (int slot = 0; slot < 2; ++slot) {
    const auto quad = quadratic_term_shape(ast_arg_at(den, static_cast<std::size_t>(slot)));
    const auto affine =
        quad ? calc_detail::affine_shape(quad->first, x) : std::nullopt;
    if (!quad || !affine || affine->slope.is_zero()) continue;
    const auto lead_root = rational_square_root(quad->second);
    if (!lead_root) continue;                               // lead não-quadrado: ausência honesta
    const Expression other = ast_arg_at(den, static_cast<std::size_t>(1 - slot));
    if (other.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(other) != 2) continue;
    const auto power = ast_arg_at(other, 1).try_rational();
    if (!power || *power != two) continue;
    const Expression base = ast_arg_at(other, 0);
    if (base.try_rational() || !calc_detail::free_of(base, x)) continue;   // numeral: linha antiga
    return SymbolicSquareDen{*lead_root, quad->first, affine->slope, base};
  }
  return std::nullopt;
}

std::optional<Expression> row_atan_symbolic(const Expression& e, const Expression& x,
                                            const IntegRun& options) {
  if (options.opts.domain != AntiderivativeDomain::Real) return std::nullopt;
  const auto reciprocal = split_reciprocal(e);
  if (!reciprocal) return std::nullopt;
  const auto den = read_symbolic_square_den(reciprocal->denominator, x);
  if (!den) return std::nullopt;
  if (!options.assumptions.has_nonzero(den->square)) return std::nullopt;
  Expression numerator = number(1);                       // constante livre de x (ex.: −2a² da IBP)
  for (const Expression& factor : reciprocal->numerators) {
    if (!calc_detail::free_of(factor, x)) return std::nullopt;
    numerator = calc_detail::fold_exact(make_mul({numerator, factor}));
  }
  const Rational scale_divisor = one_over(canon_rat_mul(den->slope, den->root_lead));
  const Expression inverse_square = make_pow(den->square, number(-1));
  const Expression inner = calc_detail::fold_exact(
      make_mul({canon_rat_expr(den->root_lead), inverse_square, den->affine}));
  Expression primitive =
      scale_by(canon_rat_expr(scale_divisor), make_fn(FnKind::ArcTan, {inner}));
  primitive = calc_detail::fold_exact(make_mul({primitive, inverse_square, numerator}));
  TRACE_STEP("integrate/row_atan_symbolic", e, primitive,
             "DEC-29: discriminante negativo A·u²+b² → atan(√A·u/b)/(√A·slope·b) sob nonzero(b)+Real");
  return primitive;
}

Expression canonical_half_inverse_root(const Expression& q) {
  return make_mul({rational(1, 2), make_pow(q, rational(-1, 2))});
}

namespace {

// --- [QUAD-PARAM/2a] Discriminante com RADICAL: den ≡ A·u² + p, p LIVRE de x epositivo -----------

// DEC-29 cobre A·u²+b² quando o parâmetro JÁ aparece ao quadrado (b), dispensando radical. Esta linha

// generaliza para p sem forma de quadrado: ∫N/(A·u²+p)dx = N·atan(√A·u/√p)/(√A·m·√p), com u afim de

// inclinação m≠0 e A=k² racional quadrado perfeito. Escreve tudo como p^(-1/2), então NÃO existe

// segunda verdade sobre raiz: a proposta é um expression comum e quem confirma é o oráculo

// (confirms_antiderivative → provador de radicais, que prova em Q(atom)[S]/(S²−p)).

// MEDIDO antes de escrever a linha: o provador prova a identidade generalizada (k=3, m=2, N=5) tanto

// bruta quanto pós-expand — ou seja, a capacidade de VERIFICAÇÃO já existia; faltava a PROPOSTA.

// GATE DECLARADO do chamador: AntiderivativeDomain::Real + positive(p). Sem positive(p) esta linha não

// sai: com p<0 a primitiva é log/artanh (outra família), e publicar atan ali seria afirmação falsa.

}  // namespace

std::optional<std::pair<Expression, Rational>> squared_mul_term(const Expression& term) {
  if (term.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const auto factors_opt = canon_flatten_range(term, identity_of(AlgebraicNodeType::Mul), 2, 2);
  if (!factors_opt) return std::nullopt;
  const std::vector<Expression>& factors = factors_opt.value();  // named local: vive o escopo
  if (!expr_equal(factors[0], factors[1])) return std::nullopt;
  return std::make_pair(factors[0], Rational{1});
}

std::optional<SymbolicRadicalDen> read_symbolic_radical_den(const Expression& den,
                                                            const Expression& x) {
  if (den.type() != identity_of(AlgebraicNodeType::Add) || ast_arg_count(den) != 2) return std::nullopt;
  const Rational two{2};
  for (int slot = 0; slot < 2; ++slot) {
    auto quad = quadratic_term_shape(ast_arg_at(den, static_cast<std::size_t>(slot)));
    if (!quad) quad = squared_mul_term(ast_arg_at(den, static_cast<std::size_t>(slot)));
    const auto affine = quad ? calc_detail::affine_shape(quad->first, x) : std::nullopt;
    if (!quad || !affine || affine->slope.is_zero()) continue;
    const auto lead_root = rational_square_root(quad->second);
    if (!lead_root) continue;                        // lead não-quadrado-perfeito: ausência honesta
    const Expression other = ast_arg_at(den, static_cast<std::size_t>(1 - slot));
    if (other.type() == identity_of(NumericNodeType::Rational) || other.try_rational()) continue;  // numeral: linha antiga
    if (!calc_detail::free_of(other, x)) continue;   // depende de x: fora desta linha
    if (other.type() == identity_of(AlgebraicNodeType::Pow)) continue;     // b² já coberto por DEC-29 (row_atan_symbolic)
    return SymbolicRadicalDen{*lead_root, quad->first, affine->slope, other};
  }
  return std::nullopt;
}

std::optional<Expression> row_atan_radical(const Expression& e, const Expression& x,
                                           const IntegRun& options) {
  if (options.opts.domain != AntiderivativeDomain::Real) return std::nullopt;
  const auto reciprocal = split_reciprocal(e, &options.assumptions);
  if (!reciprocal) return std::nullopt;
  const auto den = read_symbolic_radical_den(reciprocal->denominator, x);
  if (!den) return std::nullopt;
  /* Hipótese POSITIVA é o que autoriza √p real: menos forte (nonzero) publicaria atan de argumento
   * imaginário-disfarçado. Ausência de positive(p) mantém a recusa nomeada anterior intacta. */
  if (!options.assumptions.has_positive(den->radical_base)) return std::nullopt;
  Expression numerator = number(1);
  for (const Expression& factor : reciprocal->numerators) {
    if (!calc_detail::free_of(factor, x)) return std::nullopt;
    numerator = calc_detail::fold_exact(make_mul({numerator, factor}));
  }
  const Rational scale_divisor = one_over(canon_rat_mul(den->root_lead, den->slope));
  const Expression root_inv = make_pow(den->radical_base, rational(-1, 2));
  const Expression inner =
      calc_detail::fold_exact(make_mul({canon_rat_expr(den->root_lead), root_inv, den->affine}));
  Expression primitive =
      scale_by(canon_rat_expr(scale_divisor), make_fn(FnKind::ArcTan, {inner}));
  primitive = calc_detail::fold_exact(make_mul({primitive, root_inv, numerator}));
  TRACE_STEP("integrate/row_atan_radical", e, primitive,
             "QUAD-PARAM/2a: A·u²+p com p>0 declarado → N·atan(√A·u/√p)/(√A·m·√p); confirmação pelo "
             "oráculo de derivação (provador de radicais), nunca palpite sobre o sinal de p");
  return primitive;
}

std::optional<LogDifferenceDen> read_log_difference_den(const Expression& den, const Expression& x,
                                                        const Assumptions& assumptions) {
  if (den.type() != identity_of(AlgebraicNodeType::Add) || ast_arg_count(den) != 2) return std::nullopt;
  for (int slot = 0; slot < 2; ++slot) {
    auto quad = quadratic_term_shape(ast_arg_at(den, static_cast<std::size_t>(slot)));
    if (!quad) quad = squared_mul_term(ast_arg_at(den, static_cast<std::size_t>(slot)));
    if (!quad) continue;
    if (quad->second != Rational{1}) return std::nullopt;      /* coeficiente ≠ 1: fora da fatia */
    const auto affine = calc_detail::affine_shape(quad->first, x);
    if (!affine || affine->slope.is_zero()) continue;          /* base precisa ser afim não-constante */
    const Expression other = ast_arg_at(den, static_cast<std::size_t>(1 - slot));
    if (other.try_rational()) return std::nullopt;              /* numeral: rotas antigas cobrem */
    if (!calc_detail::free_of(other, x)) return std::nullopt;
    /* Forma A: u² − q, onde o outro termo é MUL{−1, q} com q POSITIVO declarado. Medido: a primeira
     * versão comparava um fator com o nó inteiro (expr_equal(factors[1], other)) e nunca casava, então
     * 'assume q > 0' + intg(1/(x*x-q),x) recusava sem razão. */
    if (other.type() == identity_of(AlgebraicNodeType::Mul)) {
      std::vector<Expression> factors;
      canon_flatten(other, identity_of(AlgebraicNodeType::Mul), factors);
      if (factors.size() == 2u) {
        for (int slot2 = 0; slot2 < 2; ++slot2) {
          const auto coeff = factors[slot2].try_rational();
          const Expression q = factors[1 - slot2];
          if (!coeff || *coeff != Rational{-1}) continue;
          if (q.try_rational()) continue;                     /* numeral: rotas antigas cobrem */
          if (!assumptions.has_positive(q)) continue;
          return LogDifferenceDen{quad->first, q};
        }
      }
    }
    /* forma B: u² + p  com p declarado MENOR que zero → q = −p (positivo por declaração) */
    if (assumptions.has_negative(other)) {
      return LogDifferenceDen{quad->first, calc_detail::fold_exact(make_mul({number(-1), other}))};
    }
    return std::nullopt;
  }
  return std::nullopt;
}

std::optional<Expression> row_log_difference(const Expression& e, const Expression& x,
                                             const IntegRun& options) {
  if (options.opts.domain != AntiderivativeDomain::Real) return std::nullopt;
  const auto reciprocal = split_reciprocal(e, &options.assumptions);
  if (!reciprocal) return std::nullopt;
  const auto den = read_log_difference_den(reciprocal->denominator, x, options.assumptions);
  if (!den) return std::nullopt;
  Expression numerator = number(1);
  for (const Expression& factor : reciprocal->numerators) {
    if (!calc_detail::free_of(factor, x)) return std::nullopt;
    numerator = calc_detail::fold_exact(make_mul({numerator, factor}));
  }
  const Expression root = make_pow(den->root_base, rational(1, 2));
  const Expression scale = canonical_half_inverse_root(den->root_base);
  const Expression minus_root =
      calc_detail::fold_exact(make_add({den->base, make_mul({number(-1), root})}));
  const Expression plus_root = calc_detail::fold_exact(make_add({den->base, root}));
  const Expression body = calc_detail::fold_exact(
      make_add({calc_integ::make_log_abs(minus_root, options.assumptions),
                make_mul({number(-1), calc_integ::make_log_abs(plus_root, options.assumptions)})}));
  Expression primitive = scale_by(scale, body);
  primitive = calc_detail::fold_exact(make_mul({primitive, numerator}));
  TRACE_STEP("integrate/row_log_difference", e, primitive,
             "QUAD-PARAM/2b: u²-q com q>0 DECLARADO → (1/(2√q))·(log(u-√q)-log(u+√q)); confirmação "
             "pelo oráculo (provador de radicais). Sem declaração de sinal a linha não sai.");
  return primitive;
}

std::optional<Expression> row_atan(const Expression& e, const Expression& x,
                                   const IntegRun& options) {
  if (const auto symbolic = row_atan_symbolic(e, x, options)) return symbolic;
  /* [QUAD-PARAM/2a] Última perna: paramêtro sob raiz, exigindo positive(p) declarado. Fica DEPOIS das
   * duas anteriores para manter byte-idênticos todos os resultados que já saíam por elas. */
  if (const auto atan_row = row_atan_radical(e, x, options)) return atan_row;
  /* [QUAD-PARAM/2b] Irmã logarítmica: u²-q com q>0 declarado. Só depois de todas as pernas anteriores. */
  if (const auto log_row = row_log_difference(e, x, options)) return log_row;
  /* [BUG-INT/campanha grupo 6] SOMA-DE-QUADRADOS paramétrica por ASSUNÇÕES: mesma forma do
   * DEC-29 (A·u²+b² com b simbólico livre de x), porém o gate vem do canal de hipoteses
   * (positive(b) declarado) em vez do gate options-domain — o contrato DEC-29 permanecce intacto
   * na perna antiga (precedência byte-idêntica). MEDIDO antes (evidence/bugint/g6_probe: confirma=1).
   * Com o sinal POSITIVO declarado o ramo atan é o válido (negativo cairia em log/artanh — outra
   * família); sem declaração nada sai (ausência nomeada anterior preservada). */
  return row_atan_declared_square(e, x, options);
}

std::optional<Expression> row_atan_declared_square(const Expression& e, const Expression& x,
                                                  const IntegRun& options) {
  const auto reciprocal = split_reciprocal(e);
  if (!reciprocal) return std::nullopt;
  const auto den = read_symbolic_square_den(reciprocal->denominator, x);
  if (!den) return std::nullopt;
  if (!options.assumptions.has_positive(den->square)) return std::nullopt;
  Expression numerator = number(1);
  for (const Expression& factor : reciprocal->numerators) {
    if (!calc_detail::free_of(factor, x)) return std::nullopt;
    numerator = calc_detail::fold_exact(make_mul({numerator, factor}));
  }
  const Rational scale_divisor = one_over(canon_rat_mul(den->slope, den->root_lead));
  const Expression inverse_square = make_pow(den->square, number(-1));
  const Expression inner = calc_detail::fold_exact(
      make_mul({canon_rat_expr(den->root_lead), inverse_square, den->affine}));
  Expression primitive =
      calc_detail::scale_by(canon_rat_expr(scale_divisor), make_fn(FnKind::ArcTan, {inner}));
  primitive = calc_detail::fold_exact(make_mul({primitive, inverse_square, numerator}));
  TRACE_STEP("integrate/row_atan_declared_square", e, primitive,
             "BUG-INT grupo 6: A·u²+b² com positive(b) no canal de hipoteses → N·atan(k·u/b)/(k·m·b)");
  return primitive;
}

int proven_sign(const Expression& e, const Assumptions& assumptions) {
  if (const auto rat = e.try_rational()) return rat->sign();
  if (assumptions.has_positive(e)) return 1;
  if (assumptions.has_negative(e)) return -1;
  if (has_free_symbol(e)) return 0;   // símbolo só decide por declaração
  const NumvEvaluated eval = numv_eval(e, 20);
  if (eval.available && !eval.is_complex && eval.value.is_machine()) {
    if (const auto v = eval.value.to_double(); v && std::fabs(*v) > eval.absolute_error_bound)
      return *v < 0.0 ? -1 : 1;
  }
  return 0;
}

std::optional<Expression> quadratic_coeff_in_x(const Expression& term, const Expression& x) {
  const Rational two{2};
  if (term.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(term) == 2) {
    if (const auto power = ast_arg_at(term, 1).try_rational();
        power && *power == two && expr_equal(ast_arg_at(term, 0), x))
      return number(1);
    return std::nullopt;
  }
  if (term.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  std::vector<Expression> factors;
  canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
  Expression coeff = number(1);
  int x_count = 0;
  for (const Expression& factor : factors) {
    if (expr_equal(factor, x)) { ++x_count; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
      if (const auto power = ast_arg_at(factor, 1).try_rational();
          power && *power == two && expr_equal(ast_arg_at(factor, 0), x)) { x_count += 2; continue; }
    }
    if (!free_of(factor, x)) return std::nullopt;
    coeff = fold_exact(make_mul({coeff, factor}));
  }
  if (x_count != 2) return std::nullopt;
  return coeff;
}

std::optional<Expression> row_atan_transcendental_coeff(const Expression& e, const Expression& x,
                                                        const IntegRun& options) {
  const auto reciprocal = split_reciprocal(e, &options.assumptions);
  if (!reciprocal || reciprocal->denominator.type() != identity_of(AlgebraicNodeType::Add) ||
      ast_arg_count(reciprocal->denominator) != 2)
    return std::nullopt;
  Expression numerator = number(1);
  for (const Expression& factor : reciprocal->numerators) {
    if (!free_of(factor, x)) return std::nullopt;
    numerator = fold_exact(make_mul({numerator, factor}));
  }
  for (int slot = 0; slot < 2; ++slot) {
    const Expression quad_term = ast_arg_at(reciprocal->denominator, static_cast<std::size_t>(slot));
    const Expression constant_term =
        ast_arg_at(reciprocal->denominator, static_cast<std::size_t>(1 - slot));
    const auto a = quadratic_coeff_in_x(quad_term, x);
    if (!a || !free_of(constant_term, x) ||
        (constant_term.type() == identity_of(AtomicNodeType::Symbol) && expr_equal(constant_term, x)))
      continue;
    const int sign_a = proven_sign(*a, options.assumptions);
    const int sign_c = proven_sign(constant_term, options.assumptions);
    if (sign_a == 0 || sign_c == 0) continue;
    const Expression magnitude_a =
        sign_a > 0 ? *a : fold_exact(make_mul({number(-1), *a}));
    const Expression magnitude_c =
        sign_c > 0 ? constant_term : fold_exact(make_mul({number(-1), constant_term}));
    const Expression ac = fold_exact(make_mul({magnitude_a, magnitude_c}));
    const Expression ac_inv_sqrt = make_pow(ac, rational(-1, 2));
    /* UMA só família de radical (base A·Cc): √(A/Cc) = A/√(A·Cc) e o quociente logarítmico
     * divide-se por √Cc — o provador de radicais vigente prova identidades de uma família;
     * com √(A) e √(Cc) separados a confirmação do oráculo falhava (medido em pi+2x²). */
    const Expression scaled_x = fold_exact(make_mul({magnitude_a, ac_inv_sqrt, x}));
    Expression primitive;
    if (sign_a == sign_c) {
      const Expression coeff = fold_exact(make_mul({number(sign_a), ac_inv_sqrt}));
      primitive = fold_exact(make_mul({coeff, make_fn(FnKind::ArcTan, {scaled_x})}));
    } else {
      const Expression minus = fold_exact(make_add({scaled_x, number(-1)}));
      const Expression plus = fold_exact(make_add({scaled_x, number(1)}));
      const Expression body = fold_exact(make_add({calc_integ::make_log_abs(minus, options.assumptions),
                                                   make_mul({number(-1), calc_integ::make_log_abs(plus, options.assumptions)})}));
      const Expression coeff =
          fold_exact(make_mul({number(sign_a), rational(1, 2), ac_inv_sqrt}));
      primitive = fold_exact(make_mul({coeff, body}));
    }
    primitive = fold_exact(make_mul({primitive, numerator}));
    TRACE_STEP("integrate/A3_transcendental_coeff", e, primitive,
               "1/(C + a·x²) com sinais provados: atan (sinais iguais) ou log (opostos); "
               "confirmação pelo oráculo no topo");
    return primitive;
  }
  return std::nullopt;
}

/**
 * @details [SQ-CIRCLE] Quarto-de-círculo clássico: ∫√(1−x²) dx = (x·√(1−x²) + arcsin x)/2.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note MEDIDO antes de escrever a linha (evidence/di_integ/probe5): o provador de radicais PROVA
 * d/dx[F] == √(1−x²) para esta forma; a generalização p-arbitrary (raiz embutida em arcsin(x/√p))
 * NÃO é provável hoje — bases radicais distintas — logo a fatia é MÔNICA e fail-closed:
 * só sae quando o denominador-base é EXATAMENTE p − x² com p racional positivo E termo linear zero.
 * Escalares c·√(1−x²) já são cobertos pela linha row_scaled pré-existente. Gate: domínio Real
 * (mesma disciplina das linhas radicais — branches de arcsen em C ficam fora desta fatia).
 * A proposta é confirmada pelo oráculo no topo (verified_primitive) — nunca confiança própria.
 */
std::optional<Expression> row_pow_sqrt_circle(const Expression& e, const Expression& x,
                                          const IntegRun& options) {
  if (options.opts.domain != AntiderivativeDomain::Real) return std::nullopt;
  if (e.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(e) != 2) return std::nullopt;
  const auto power = ast_arg_at(e, 1).try_rational();
  if (!power || *power != Rational{1, 2}) return std::nullopt;
  const Expression base = ast_arg_at(e, 0);
  const auto dense = solver_detail::univariate_coeffs(base, x, Assumptions{});
  if (!dense || dense->size() != 3u) return std::nullopt;          // precisa ser grau 2 puro
  if ((*dense)[0].sign() <= 0) return std::nullopt;                // p > 0 racional EXATO
  if (!(*dense)[1].is_zero()) return std::nullopt;                 // termo linear: fora da fatia
  if (!(*dense)[2].is_negative() || (*dense)[2] != Rational{-1})   // lead −1 mônico exato
    return std::nullopt;
  const Expression sq = make_pow(base, rational(1, 2));            // √(p−x²) sobre a base original
  Expression primitive = fold_exact(make_mul({rational(1, 2),
      fold_exact(make_add({make_mul({x, sq}), make_fn(FnKind::ArcSin, {x})}))}));
  TRACE_STEP("integrate/sq_circle", e, primitive,
             "SQ-CIRCLE: √(1−x²) → (x·√(1−x²)+arcsin x)/2; oráculo confirma no topo");
  return primitive;
}

std::optional<Expression> row_erf_gauss(const Expression& e, const Expression& x) {
  if (e.type() != identity_of(FunctionalNodeType::Fn) || e.fn_kind() != FnKind::Exp || ast_arg_count(e) != 1)
    return std::nullopt;
  // G&R 2.15x: expoente QUADRÁTICO denso a·x²+b·x+c (a racional ≠ 0, c livre de x).
  // Completando o quadrado: a·x²+b·x+c = a·(x + b/(2a))² + (c − b²/(4a)); a primitiva
  // é exp(c − b²/(4a))·(√π/(2√|a|))·F(√|a|·(x + b/(2a))), F = erf (a<0) ou
  // erfi (a>0). O caso histórico −x²+C (a=−1, b=0) é o subcaso mônico; o c
  // livre (ex.: −x²−y² em integração 2D) continua coberto.
  const auto dense = solver_detail::univariate_coeffs(expand(ast_arg_at(e, 0)), x, Assumptions{});
  if (!dense || dense->size() != 3) {
    // Fallback histórico: −x² + C com C livre de x (ex.: gaussiana 2D
    // exp(−(x²+y²)) em y, onde C = −x² não é racional).
    std::vector<Expression> parts;
    canon_flatten(expand(ast_arg_at(e, 0)), identity_of(AlgebraicNodeType::Add), parts);
    Expression rest;
    bool saw_quadratic = false;
    for (const Expression& part : parts) {
      if (!mentions(part, x)) {
        rest = rest.is_null() ? part : fold_exact(make_add({rest, part}));
        continue;
      }
      if (saw_quadratic || part.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
      saw_quadratic = true;
      std::vector<Expression> factors;
      canon_flatten(part, identity_of(AlgebraicNodeType::Mul), factors);
      bool saw_pow2 = false;
      Rational coefficient{1};
      for (const Expression& factor : factors) {
        if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
            expr_equal(ast_arg_at(factor, 0), x) &&
            ast_arg_at(factor, 1).try_rational() == std::optional<Rational>{Rational{2}}) {
          if (saw_pow2) return std::nullopt;
          saw_pow2 = true;
          continue;
        }
        if (const auto literal = factor.try_rational()) {
          coefficient = canon_rat_mul(coefficient, *literal);
          continue;
        }
        return std::nullopt;
      }
      if (!saw_pow2 || coefficient != Rational{-1}) return std::nullopt;
    }
    if (!saw_quadratic) return std::nullopt;
    Expression primitive = fold_exact(make_mul({rational(1, 2), make_pow(constant("pi"), rational(1, 2)),
                                                make_fn(FnKind::Erf, {x})}));
    if (!rest.is_null()) primitive = fold_exact(make_mul({exp(rest), primitive}));
    return primitive;
  }
  const Rational a = (*dense)[2];
  const Rational b = (*dense)[1];
  const Rational c = (*dense)[0];
  if (a.is_zero()) return std::nullopt;
  const auto shift_opt = canon_rat_div(b, canon_rat_mul(Rational{2}, a));
  if (!shift_opt) return std::nullopt;
  const Rational shift = *shift_opt;
  const auto b2_over_4a = canon_rat_div(canon_rat_mul(b, b), canon_rat_mul(Rational{4}, a));
  if (!b2_over_4a) return std::nullopt;
  const Rational remainder = canon_rat_add(c, canon_rat_neg(*b2_over_4a));
  const Rational abs_a = a.sign() < 0 ? canon_rat_neg(a) : a;
  const Expression root_abs_a = make_pow(canon_rat_expr(abs_a), rational(1, 2));
  const Expression shifted = fold_exact(make_add({x, canon_rat_expr(shift)}));
  const Expression arg = fold_exact(make_mul({root_abs_a, shifted}));
  const FnKind special = a.sign() < 0 ? FnKind::Erf : FnKind::Erfi;
  const Expression coeff = fold_exact(make_mul({rational(1, 2), make_pow(constant("pi"), rational(1, 2)),
                                                make_pow(root_abs_a, canon_rat_expr(Rational{-1}))}));
  Expression primitive = fold_exact(make_mul({coeff, make_fn(special, {arg})}));
  if (!remainder.is_zero()) primitive = fold_exact(make_mul({exp(canon_rat_expr(remainder)), primitive}));
  TRACE_STEP("integrate/erf_gauss", e, primitive,
             "ERF/ERFI: e^(a·x²+b·x+c) por quadrado completo; oráculo confirma via GaussianExp/ImaginaryGaussianExp");
  return primitive;
}

namespace {

// ∫erfi(u) du = u·erfi(u) − e^{u²}/√π (análogo de row_erf_fn_primitive, com +u²).

}  // namespace

std::optional<Expression> row_erfi_fn_primitive(const Expression& e, const Expression& x) {
  if (e.type() != identity_of(FunctionalNodeType::Fn) || e.fn_kind() != FnKind::Erfi || ast_arg_count(e) != 1)
    return std::nullopt;
  const Expression u = ast_arg_at(e, 0);
  const auto affine = affine_shape(u, x);
  if (!affine || affine->slope.is_zero()) return std::nullopt;
  const Expression body = fold_exact(make_add({
      make_mul({u, e}),
      scale_by(number(-1), make_mul({make_fn(FnKind::Exp, {make_pow(u, number(2))}),
                                     make_pow(constant("pi"), rational(-1, 2))}))}));
  return scale_by(canon_rat_expr(one_over(affine->slope)), body);
}

std::optional<Expression> row_erf_fn_primitive(const Expression& e, const Expression& x) {
  if (e.type() != identity_of(FunctionalNodeType::Fn) || e.fn_kind() != FnKind::Erf || ast_arg_count(e) != 1)
    return std::nullopt;
  const Expression u = ast_arg_at(e, 0);
  const auto affine = affine_shape(u, x);
  if (!affine || affine->slope.is_zero()) return std::nullopt;
  const Expression body = fold_exact(make_add({
      make_mul({u, e}),
      make_mul({make_fn(FnKind::Exp, {number(-1) * make_pow(u, number(2))}),
                make_pow(constant("pi"), rational(-1, 2))})}));
  TRACE_STEP("integrate/erf_primitive", e, body,
             "ERF-PRIM: ∫erf(a·x+b) = (u·erf(u) + e^(−u²)/√π)/a; oráculo confirma por derivação");
  return scale_by(canon_rat_expr(one_over(affine->slope)), body);
}

std::optional<Expression> row_trig_exp(const Expression& e, const Expression& x) {
  if (e.type() != identity_of(FunctionalNodeType::Fn) ||
      (e.fn_kind() != FnKind::Sin && e.fn_kind() != FnKind::Cos) || ast_arg_count(e) != 1)
    return std::nullopt;
  const Expression inner = ast_arg_at(e, 0);
  if (inner.type() != identity_of(FunctionalNodeType::Fn) || inner.fn_kind() != FnKind::Exp ||
      ast_arg_count(inner) != 1)
    return std::nullopt;
  const auto affine = affine_shape(ast_arg_at(inner, 0), x);
  if (!affine || affine->slope.is_zero()) return std::nullopt;
  const FnKind special = e.fn_kind() == FnKind::Sin ? FnKind::Si : FnKind::Ci;
  const auto inverse = canon_rat_div(Rational{1}, affine->slope);
  if (!inverse) return std::nullopt;
  return scale_by(canon_rat_expr(*inverse), make_fn(special, {inner}));
}

std::optional<Expression> row_fn_lambert(const Expression& e, const Expression& x) {
  if (e.type() != identity_of(FunctionalNodeType::Fn) || (e.fn_kind() != FnKind::LambertW && e.fn_kind() != FnKind::LambertWm1) ||
      ast_arg_count(e) != 1)
    return std::nullopt;
  const Expression u = ast_arg_at(e, 0);
  const auto affine = affine_shape(u, x);
  if (!affine || affine->slope.is_zero()) return std::nullopt;
  const Expression body = fold_exact(make_mul({
      u / e,
      make_add({make_pow(e, number(2)), number(-1) * e, number(1)})}));
  TRACE_STEP("integrate/lambert", e, body,
             "LAMBERT-PRIM: ∫W(u) = e^W(u)·(W(u)²−W(u)+1), escala 1/a p/ afim; oráculo confirma");
  return scale_by(canon_rat_expr(one_over(affine->slope)), body);
}


}  // namespace symmath

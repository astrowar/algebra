// integrate_rows_base.cpp — familia de metodos de primitiva (extraida do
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

using calc_detail::AffineShape;

using calc_detail::affine_shape;

using calc_detail::confirms_antiderivative;

using calc_detail::fold_exact;

using calc_detail::free_of;

using calc_detail::proportional_scale;   // [BUG-INT grupo 1] movida para calc_detail (provador consome a mesma regra)
using calc_detail::scale_by;

constexpr int kMaxDepth = 16;

// contains_free_symbol: versão única has_free_symbol() em internal/ast_args.hpp.

// [PRED-SIMPL] Ponto ÚNICO de publicação de Conditions de integrate(): simplifica

// (core/assumptions.hpp::simplify_conditions) antes de devolver. Conjunção

// contraditória (unsatisfiable) preserva as conditions ORIGINAIS — nunca reescreve

// um conjunto contraditório em coleção vazia (vazia = sem restrição). Usado por

// integrate()/integrate_definite()/integrate_iterated() via wrappers *_impl.

}  // namespace

Rational one_over(const Rational& value) {
  const auto inverse = canon_rat_div(Rational{1}, value);
  if (!inverse) reject("integrate: coeficiente com denominador nulo");
  return *inverse;
}

namespace {

// log primitivo: calc_integ::make_log_abs(f, assumptions) (integ_detail) —

// log(f) sob prova de positividade, log(-f) sob prova de negatividade, senão

// log(|f|). O helper local log_abs anterior foi aposentado nesta centralização.

// --- política de constante (GeneratedParameters) -------------------------------------------

}  // namespace

std::optional<Expression> elementary_primitive(FnKind kind, const Expression& arg, const Assumptions& assumptions) {
  const auto spec = internal::fn_spec(kind);
  if (!spec || !spec->has_primitive) return std::nullopt;
  const FnKind target = spec->prim_target == FnKind::None ? kind : spec->prim_target;
  Expression result = make_fn(target, {arg});
  if (spec->prim_outer == internal::PrimitiveOuter::Log) result = calc_integ::make_log_abs(result, assumptions);
  return spec->prim_sign < 0 ? scale_by(number(-1), result) : result;
}

namespace {

/// Despacho por família/subtipo: normaliza torres e roteia cada forma para a sua linha de primitiva.

}  // namespace

bool carries_div_zero_pow_atom(const Expression& e) {
  if (e.is_null()) return false;
  if (e.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(e) == 2) {
    const auto base = ast_arg_at(e, 0).try_rational();
    const auto exponent = ast_arg_at(e, 1).try_rational();
    if (base && base->is_zero() && exponent && exponent->is_negative()) return true;
  }
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(e); ++ast_arg_i) {
    const Expression child = ast_arg_at(e, ast_arg_i);
    if (carries_div_zero_pow_atom(child)) return true;
  }
  return false;
}

bool collapses_to_zero_base(const Expression& base) {
  const auto direct = base.try_rational();
  if (direct && direct->is_zero()) return true;
  const auto folded = calc_detail::fold_exact(base);
  const auto after = folded.try_rational();
  return after && after->is_zero();
}

bool has_zero_value_after_folding(const Expression& value) {
  const auto direct = value.try_rational();
  if (direct && direct->is_zero()) return true;
  // [CLUSTER-harm small3 / N-2] Folded-exponent sibling: measured escape (x - x)^(0 + 0) bypassed the
  // guard because the raw exponent is not yet a rational literal; the exact fold decides identically.
  const auto folded = calc_detail::fold_exact(value).try_rational();
  return folded && folded->is_zero();
}

bool carries_duplicate_literal_invalid_fn_log(const Expression& e, int budget_remaining) {
  if (e.is_null() || budget_remaining <= 0) return false;
  if (e.type() == identity_of(FunctionalNodeType::Fn) && e.fn_kind() == FnKind::Log && ast_arg_count(e) == 1) {
    const auto arg = calc_detail::fold_exact(ast_arg_at(e, 0)).try_rational();
    if (arg && arg->is_negative()) return true;
  }
  // [ROM-08] Shared traversal owner in calc_detail; threshold stays here.
  const long long occurrences = calc_detail::count_literal_invalid_log_nodes(e);
  return occurrences >= 2;
}

bool carries_pow_zero_zero(const Expression& e) {
  if (e.is_null()) return false;
  if (e.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(e) == 2) {
    if (has_zero_value_after_folding(ast_arg_at(e, 1)) && collapses_to_zero_base(ast_arg_at(e, 0))) return true;
  }
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(e); ++ast_arg_i) {
    const Expression child = ast_arg_at(e, ast_arg_i);
    if (carries_pow_zero_zero(child)) return true;
  }
  return false;
}

std::optional<Expression> row_constant(const Expression& e, const Expression& x) {
  // [SHC-138v2 / qa-s138 F1] Checagem PÓS-fold: formas free-of-x sem colapso-sintático do zero
  // chegam CRUAS à linha (1/(π−π), 1/sin(0), 1/log(1)) e o fold-exato DA PUBLICANÇA MATERIALIZA
  // pow(0,−1) depois-da-checagem-pré-existente — medido: fold_exact dos três denominadores = 0.
  // Completamento da claim-de-cobertura-da-mesma-família (NÃO extensão-de-escopo; política-completa
  //-de-polos permanece SHC-135 gatilho-incondito, NÃO aberto aqui).
  if (carries_div_zero_pow_atom(e) || carries_div_zero_pow_atom(calc_detail::fold_exact(e)) ||
      carries_pow_zero_zero(e) || carries_pow_zero_zero(calc_detail::fold_exact(e)) ||
      carries_duplicate_literal_invalid_fn_log(e, 64))
    return std::nullopt;   // [SHC-138 + CLUSTER-harm + SHC-233] typed refusal on every sibling face
  return calc_detail::fold_exact(make_mul({e, x}));
}

std::optional<Expression> row_add_sum(const Expression& e, const Expression& x, int depth,
                                  const calc_integ::IntegrationTrail& trail, const IntegRun& options) {
  std::vector<Expression> terms;
  canon_flatten(e, identity_of(AlgebraicNodeType::Add), terms);
  std::vector<Expression> primitives;
  for (const auto& term : terms) {
    const auto part = integrate_node(term, x, depth + 1, trail, options);
    if (!part) {
      TRACE_STEP("integrate/term_recursion", term, Expression(),
                 "linearidade: termo sem linha — ausencia honesta da soma");
      return std::nullopt;
    }
    TRACE_STEP("integrate/term_recursion", term, *part,
               "linearidade: termo da soma integralizado por recursao");
    primitives.push_back(*part);
  }
  return make_add(primitives);
}

std::optional<Expression> row_scaled(const Expression& e, const Expression& x, int depth,
                                     const calc_integ::IntegrationTrail& trail, const IntegRun& options) {
  std::vector<Expression> factors;
  canon_flatten(e, identity_of(AlgebraicNodeType::Mul), factors);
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
  if (!core || core->type() == identity_of(NumericNodeType::Rational)) return std::nullopt;   // constante pura
  const auto primitive_core = integrate_node(*core, x, depth + 1, trail, options);
  if (!primitive_core) return std::nullopt;
  return scale_by(calc_detail::fold_exact(make_mul(constants)), *primitive_core);
}

std::optional<Expression> row_power(const Expression& e, const Expression& x, const Assumptions& assumptions) {
  if (ast_arg_count(e) != 2) return std::nullopt;
  const auto exponent = ast_arg_at(e, 1).try_rational();
  if (!exponent) return std::nullopt;                        // expoente simbólico: fora
  const bool direct = expr_equal(ast_arg_at(e, 0), x);
  std::optional<AffineShape> shape;
  if (!direct) {
    shape = affine_shape(ast_arg_at(e, 0), x);
    if (!shape) return std::nullopt;                         // base não é afim em x
  }
  const Rational slope = direct ? Rational{1} : shape->slope;
  if (*exponent == Rational{-1})
    return scale_by(canon_rat_expr(one_over(slope)), calc_integ::make_log_abs(ast_arg_at(e, 0), assumptions));
  const Rational shifted = canon_rat_add(*exponent, Rational{1});
  const Rational coefficient = canon_rat_mul(one_over(shifted), one_over(slope));
  return scale_by(canon_rat_expr(coefficient), make_pow(ast_arg_at(e, 0), canon_rat_expr(shifted)));
}

std::optional<Expression> row_sech_squared(const Expression& e) {
  if (e.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(e) != 2) return std::nullopt;
  const Expression base = ast_arg_at(e, 0);
  if (base.type() != identity_of(FunctionalNodeType::Fn)) return std::nullopt;
  const auto kind = base.fn_kind();
  const bool circular = kind == FnKind::Cos;
  const bool hyperbolic = kind == FnKind::Cosh;
  const auto power = ast_arg_at(e, 1).try_rational();
  if (!power || *power != Rational{-2}) return std::nullopt;
  if (ast_arg_count(base) != 1) return std::nullopt;
  if (kind == FnKind::Sin || kind == FnKind::Sinh) {
    const Expression angle = ast_arg_at(base, 0);
    const Expression partner =
        make_fn(kind == FnKind::Sin ? FnKind::Cos : FnKind::Cosh, {angle});
    return calc_detail::fold_exact(make_mul({number(-1), partner / base}));
  }
  if ((!circular && !hyperbolic)) return std::nullopt;
  return make_fn(circular ? FnKind::Tan : FnKind::Tanh, {ast_arg_at(base, 0)});
}

std::optional<Expression> row_sech(const Expression& e, const Expression& x) {
  if (e.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(e) != 2) return std::nullopt;
  const Expression base = ast_arg_at(e, 0);
  if (base.type() != identity_of(FunctionalNodeType::Fn) || base.fn_kind() != FnKind::Cosh ||
      ast_arg_count(base) != 1)
    return std::nullopt;
  const auto power = ast_arg_at(e, 1).try_rational();
  if (!power || *power != Rational{-1}) return std::nullopt;
  if (!expr_equal(ast_arg_at(base, 0), x)) return std::nullopt;   // só argumento == x
  return calc_detail::fold_exact(make_mul(
      {number(2), make_fn(FnKind::ArcTan, {make_fn(FnKind::Exp, {x})})}));
}

namespace {

// Decomposição de um produto em numeradores + UM denominador reciprocado (Pow(q,-1)).

}  // namespace

std::optional<Expression> monomial_ratio_scale(const MonoKey& left_key, const Rational& left_coeff,
                                              const MonoKey& right_key, const Rational& right_coeff,
                                              const CanonAtoms& atoms, const Expression& var) {
  const auto coeff_ratio = canon_rat_div(left_coeff, right_coeff);
  if (!coeff_ratio) return std::nullopt;
  std::vector<Expression> factors{canon_rat_expr(*coeff_ratio)};
  for (const auto source : {&left_key, &right_key}) {
    const int sign = source == &left_key ? 1 : -1;
    for (const auto& entry : *source) {
      // [A.9/L-STRINGS P1] CanonAtoms keyed por AtomId: lookup direto pelo id do monômio.
      const auto atom = atoms.find(entry.first);
      if (entry.second == 0 || atom == atoms.end()) continue;
      /* [BUG-INT grupo 6] FIX de conversão: entry.second é uint32 e `sign * entry.second` promovia
       * a UNSIGNED — com sign=-1 dava wrap-around (−1·1u = 4294967295) e publicava um nó
       * pow(a,4294967295) não-diferenciável que o oráculo rejeitava (medido via trace build:
       * toda escala paramétrica simbólica morria aqui — jacobiana a⁻¹ das linhas log-ratio/composite).
       * Aritmética em long long ANTES do number(): expoente −1 correto. */
      factors.push_back(
          make_pow(atom->second,
                   number(static_cast<long long>(sign) *
                          static_cast<long long>(entry.second))));
    }
  }
  const Expression scale = calc_detail::fold_exact(make_mul(factors));
  // A escala é uma CONSTANTE da substituição: fator com a própria incógnita invalida a dobra
  // (caso x·sen x — seria um "s = x" espúrio que mataria a linha de partes por engano).
  if (!calc_detail::free_of(scale, var)) return std::nullopt;
  return scale;
}

std::optional<Expression> proportional_scale_expr(const Expression& numer,
                                                 const Expression& den_prime,
                                                 const Expression& var) {
  if (const auto rational_scale = proportional_scale(numer, den_prime))
    return canon_rat_expr(*rational_scale);
  CanonBudget budget{512};
  CanonAtoms atoms;
  const auto lhs = canon_polynomial(expand(numer), Assumptions{}, budget, &atoms);
  const auto rhs = canon_polynomial(expand(den_prime), Assumptions{}, budget, &atoms);
  if (!lhs || !rhs || lhs->empty() || rhs->empty() || lhs->size() != 1 || rhs->size() != 1)
    return std::nullopt;   // fora do caso monomial: permanece ausência das linhas racionais
  return monomial_ratio_scale(lhs->begin()->first, lhs->begin()->second,
                              rhs->begin()->first, rhs->begin()->second, atoms, var);
}

std::optional<std::pair<Expression, Rational>> quadratic_term_shape(const Expression& term) {
  const Rational two{2};
  const Rational one{1};
  if (term.type() == identity_of(AlgebraicNodeType::Pow)) {
    const auto power = ast_arg_at(term, 1).try_rational();
    if (power && *power == two) return std::make_pair(ast_arg_at(term, 0), one);
    return std::nullopt;
  }
  if (term.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  std::vector<Expression> factors;
  canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
  std::optional<Expression> base;
  Rational coefficient{1};
  for (const auto& factor : factors) {
    const auto power = factor.type() == identity_of(AlgebraicNodeType::Pow) ? ast_arg_at(factor, 1).try_rational()
                                                      : std::nullopt;
    if (power && *power == two) {
      if (base) return std::nullopt;                 // dois quadrados: fora do escopo
      base = ast_arg_at(factor, 0);
      continue;
    }
    const auto rat = factor.try_rational();
    if (!rat) return std::nullopt;
    coefficient = canon_rat_mul(coefficient, *rat);
  }
  if (!base || coefficient.is_negative() || coefficient.is_zero()) return std::nullopt;
  return std::make_pair(*base, coefficient);
}

std::optional<Rational> rational_square_root(const Rational& value) {
  return detail::exact_sqrt(value);
}


}  // namespace symmath

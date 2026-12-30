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
#include <climits>
#include "internal/node_build.hpp"
#include "symmath/calculus/integrate.hpp"
#include <algorithm>
#include <functional>
#include <map>

#include "calc_detail.hpp"
#include "calculus/limit_detail.hpp"   // [REUSE] limit_detail::is_negative_infinity_bound
#include "integ_detail.hpp"
#include "integ_closure.hpp"
#include "integ_trigpow.hpp"
#include "internal/poly_canon.hpp"
#include "internal/fn_catalog.hpp"
#include "internal/rat_detail.hpp"  // [C-G02] rat_gauss_solve: sistema de Liouville em Q
#include "internal/trace.hpp"
#include "solver/solve_detail.hpp"

#include "symmath/algebra/expand.hpp"
#include "symmath/algebra/simplify.hpp"
#include "symmath/algebra/structural.hpp"   // substitute (verificacao por integral em laplace_transform)
#include "symmath/core/equivalence.hpp"     // equivalent (verificacao por integral em laplace_transform)
#include "symmath/calculus/differentiate.hpp"
#include "symmath/core/format.hpp"
#include "symmath/calculus/limit.hpp"
#include "symmath/core/trap.hpp"
#include "symmath/numeric/transcendent.hpp"   // [A3] numv_eval: sinal rigoroso de coeficientes

#include <optional>
#include <vector>

namespace symmath {

namespace {

using calc_detail::AffineShape;
using calc_detail::affine_shape;
using calc_detail::confirms_antiderivative;
using calc_detail::fold_exact;
using calc_detail::free_of;
using calc_detail::proportional_scale;   // [BUG-INT grupo 1] movida para calc_detail (provador consome a mesma regra)
using calc_detail::scale_by;

constexpr int kMaxDepth = 16;

/* [FORMAL] Verdadeiro quando a árvore contém ao menos um símbolo livre. Vive no namespace anônimo ao
 * lado de missing(): é detalhe de implementação da face definida, não superfície pública. Percorre como
 * free_of()/is_closed_form() já fazem (args()), sem estado e sem alocação própria. */
// contains_free_symbol: versão única has_free_symbol() em internal/ast_args.hpp.

/**
 * @details [FTC-PARAM] Gate ESTRUTURAL de continuidade em toda R para o rótulo forte Closed da classe paramétrica.
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note Acceptance: integrando construído SOMENTE de aritmética (+,−,×, potência inteira POSITIVA) e funções inteiras do catálogo (sin, cos, exp) — composição/produto de contínuas é contínua, logo a FTC vale em QUALQUER intervalo real sem hipótese adicional. Tudo fora do gate falha fechado (não-contínuo por construção ou domínio incerto): * expoente negativo (recíprocas — a divisão canônica Normaliza p/ pow(b,−1)): polos possíveis; * expoente fracionário (raízes): dominio restrito a base >= 0; * Log/Tan/Abs/Erf/Floor/Sign/outros Fn: polo ou dominio dependem do argumento; * Lambda/Piecewise/RootOf/Complex/Numeric como operador: fora do alcance deste estagio.
 * Semelhança com pole_collides_with_bound: ambos olham a ESTRUTURA, não decidem raízes — aqui a
 * pergunta é 'existe SOMEWHERE um polo?', lá é 'COLIDE na borda substituída?'.
 */
bool integrand_continuous_em_todo_R(const Expression& expr) {
  if (expr.is_null()) return false;
  switch (expr.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expr.type().subtype)) {
        case NumericNodeType::Rational: return true;  // átomo sem singularidade
        case NumericNodeType::Complex:
        case NumericNodeType::Approximate:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expr.type().subtype)) {
        case AtomicNodeType::Constant:
        case AtomicNodeType::Symbol: return true;  // átomos sem singularidade
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expr.type().subtype)) {
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::Mul: {
          if (ast_arg_count(expr) == 0) return false;
          for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expr); ++ast_arg_i) {
            if (!integrand_continuous_em_todo_R(ast_arg_at(expr, ast_arg_i))) return false;
          }
          return true;  // divisão chega aqui como pow(expoente negativo): o gate Pow rejeita
        }
        case AlgebraicNodeType::Pow: {
          if (ast_arg_count(expr) != 2) return false;  // Pow usa exatamente 2 argumentos
          const auto exponent = ast_arg_at(expr, 1).try_rational();
          if (!exponent || !exponent->is_integer() || exponent->is_negative())
            return false;  // fracionário (raiz) ou negativo (polo): fora do gate, fail-closed
          return integrand_continuous_em_todo_R(ast_arg_at(expr, 0));
        }
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expr.type().subtype)) {
        case FunctionalNodeType::Fn: {
          const FnKind kind = expr.fn_kind();
          if (kind != FnKind::Sin && kind != FnKind::Cos && kind != FnKind::Exp)
            return false;  // tan/log/abs/erf/…: dominio ou polos dependem do argumento
          if (ast_arg_count(expr) == 0) return false;
          for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expr); ++ast_arg_i) {
            if (!integrand_continuous_em_todo_R(ast_arg_at(expr, ast_arg_i))) return false;
          }
          return true;  // composição de contínuas é contínua
        }
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
    case NodeFamily::Structural:
    case NodeFamily::Calculus:
    case NodeFamily::LinearAlgebra:
    case NodeFamily::Logic:
    case NodeFamily::Quantum:
    case NodeFamily::Count: break;
  }
  return false;  // qualquer outra forma: AUSÊNCIA structural — nunca Continuidade por palpite
}

/**
 * @details Monta um resultado de integração ausente com status Unevaluated, carregando falha estruturada e causa tipada da recusa.
 * @param kind falha estrutural.
 * @param cause causa tipada da recusa (None quando genérica).
 * @return IntegrationResult ausente, nunca Unresolved silencioso.
 */
IntegrationResult missing(FailureKind kind,
                          IntegrationRefusal cause = IntegrationRefusal::None) {
  IntegrationResult result;
  // "motor não resolveu" é o status documentado do header para ausência calculada; o motivo
  // estruturado (FailureKind) carrega o porquê. Nunca fica Unresolved silencioso.
  // [DEFNAMED] A causa tipada acompanha o kind: kind diz a CLASSE, refusal diz QUAL sitio recusou.
  result.status = IntegrationStatus::Unevaluated;
  result.failure = kind;
  result.refusal = cause;
  return result;
}

// [PRED-SIMPL] Ponto ÚNICO de publicação de Conditions de integrate(): simplifica
// (core/assumptions.hpp::simplify_conditions) antes de devolver. Conjunção
// contraditória (unsatisfiable) preserva as conditions ORIGINAIS — nunca reescreve
// um conjunto contraditório em coleção vazia (vazia = sem restrição). Usado por
// integrate()/integrate_definite()/integrate_iterated() via wrappers *_impl.
IntegrationResult publish_conditions(IntegrationResult result) {
  const SimplifiedConditions simplified = simplify_conditions(result.conditions);
  if (!simplified.unsatisfiable) result.conditions = simplified.conditions;
  return result;
}

/**
 * @details Inverso exato de racional; recusa alto quando o denominador é zero (improvável aqui: slopes afins já chegam não-nulos, mas ausência honesta custa nada).
 * @return Rational produzido pela operação.
 */
Rational one_over(const Rational& value) {
  const auto inverse = canon_rat_div(Rational{1}, value);
  if (!inverse) reject("integrate: coeficiente com denominador nulo");
  return *inverse;
}

// log primitivo: calc_integ::make_log_abs(f, assumptions) (integ_detail) —
// log(f) sob prova de positividade, log(-f) sob prova de negatividade, senão
// log(|f|). O helper local log_abs anterior foi aposentado nesta centralização.

// --- política de constante (GeneratedParameters) -------------------------------------------

// [A3-unificacao] Transportador interno compartilhado pelas rotas de integracao:
// opcoes publicas + canal POSICIONAL de assumptions (convencao: assumptions sempre
// imediatamente antes de options; nunca dentro de IntegrateOptions).
// Diagnóstico por tentativa de primitiva (E-01/§15): registrado pelo único corte por
// profundidade de integrate_node (depth > kMaxDepth) e lido por
// verified_primitive_outcome para distinguir BudgetExhausted de ausência de linha.
// Vive em IntegRun (mutable: integrate_node recebe const IntegRun&) — estado por
// corrida explícita, nunca global de "última recusa"; resetado a cada tentativa.
struct PrimitiveAttemptDiag {
  bool depth_budget_exhausted = false;
};
struct IntegRun {
  IntegrateOptions opts;
  Assumptions assumptions;
  mutable PrimitiveAttemptDiag diag;
};

/**
 * @details Monta um resultado de integração fechado a partir de uma primitiva já confirmada por derivação, aplicando a política de constante livre.
 * @param primitive primitiva confirmada.
 * @param options opções e hipóteses da corrida.
 * @return IntegrationResult Closed com origem VerificationBySubstitution.
 */
IntegrationResult resolved(Expression primitive, const IntegRun& options) {
  IntegrationResult result;
  result.status = IntegrationStatus::Closed;   // chega aqui somente após confirmação por derivação
  /* [SPRINT-2/F1] origem da validação: a primitiva só chega aqui confirmada pelo oráculo de
   * derivação (d/dx(F)-f ≡ 0) — substituição na regra é exatamente o que fechou =>
   * VerificationBySubstitution (vocabulário P4 insights_fundamentos). */
  result.origin = ProofOrigin::VerificationBySubstitution;
  switch (options.opts.constants) {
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

/**
 * @details Primitiva elementar por FnKind sobre argumento QUALQUER (sem fator de cadeia): a linha direta exige arg == x; a substituição linear simples divides pelo slope de arg = a*x + b.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note [CAT-B] DADOS vindos do catálogo canônico (TRA-17 migrado): ∫sen=−cos, ∫cos=sen,
 * ∫tan=−log(cos), ∫exp=exp, ∫sinh=cosh, ∫cosh=sinh, ∫tanh=log(cosh) são linhas da tabela;
 * kinds sem has_primitive mantêm o default:nullopt antigo (ausência honesta). A identidade
 * tanh ≡ sinh/cosh é entregue pelo motor de identidades ao oráculo oficial (G&R 2.01-24/2.41).
 */
std::optional<Expression> elementary_primitive(FnKind kind, const Expression& arg, const Assumptions& assumptions) {
  const auto spec = internal::fn_spec(kind);
  if (!spec || !spec->has_primitive) return std::nullopt;
  const FnKind target = spec->prim_target == FnKind::None ? kind : spec->prim_target;
  Expression result = make_fn(target, {arg});
  if (spec->prim_outer == internal::PrimitiveOuter::Log) result = calc_integ::make_log_abs(result, assumptions);
  return spec->prim_sign < 0 ? scale_by(number(-1), result) : result;
}

/// Despacho por família/subtipo: normaliza torres e roteia cada forma para a sua linha de primitiva.
std::optional<Expression> integrate_node(const Expression& e, const Expression& x, int depth,
                                         const calc_integ::IntegrationTrail& trail, const IntegRun& options);
Expression collapse_tower(const Expression& node);
std::optional<Expression> row_exponent_mul_combine(const Expression& e, const Expression& x, int depth,
                                               const calc_integ::IntegrationTrail& trail, const IntegRun& options);
std::optional<Expression> combine_exp_factors(const Expression& e, const Expression& x);
std::optional<Expression> row_affine_power_mul_reduce(const Expression& e, const Expression& x, int depth,
                                                 const calc_integ::IntegrationTrail& trail, const IntegRun& options);
std::optional<Expression> row_power_reduction(const Expression& e, const Expression& x, int depth,
                                             const calc_integ::IntegrationTrail& trail, const IntegRun& options);
std::optional<Expression> row_sqrt_quadratic(const Expression& e, const Expression& x, int depth,
                                            const calc_integ::IntegrationTrail& trail, const IntegRun& options);
std::optional<Expression> row_reciprocal_split(const Expression& e, const Expression& x, int depth,
                                              const calc_integ::IntegrationTrail& trail, const IntegRun& options);
/* [SYM-BOUND] Forward declarations da classe FTC-formal de borda (XDO-03): definidas mais abaixo
 * no MESMO namespace anônimo; a face definida única passou a consultá-las para bordas CONSTANTES. */
struct PoleCollisionCheck {
  bool hit = false;
  CanonBudget budget;   // orçamento restante após a checagem (CanonBudget é move-only: nunca copiado)
};
PoleCollisionCheck pole_collides_with_bound(const Expression& expression, CanonBudget budget);

/**
 * @details [SHC-138 S2-adjacente] Guard fail-closed: a linha ∫c dx NÃO publica quando o integrando colapsado-em-div-zero carrega átomo pow(0,−k), k∈ℤ⁺ — não-há-verdade-fechável (status Closed sobre integrando-indefinido EXCEDE o provado; o oráculo-confirmava por igualdade-estrutural-do-MESMO átomo, cego para domínio).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note Precedente-da-casa: BUG-22 establishou pow(0,−1) como-jamais-publicado na simplify; aqui wire-análogo cobre a FAMÍLIA cross-portas (mesmo-princípio-do-SHC-137).
 * A política-de-polos-completa é do SHC-135 (gatilho-incondito — NÃO aberto aqui).
 */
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

/**
 * @details [CLUSTER-harm / B-03 / SHC-144] Symmetric counterpart of the guard above for zero-to-the-zero power: fold_pow rewrites pow(0,0) into 1, and the constant row published Closed x+C (definite integral over [0,1]: Closed 1), laundering a convention that the oracle itself refuses (house decision DEC-13: 0^0 is refused everywhere; measured corroboration: equivalent(pow(0,0), 1) is FALSE).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note Detection covers both forms: a literally zero base before folding AND a base whose exact fold collapses to zero ((x - x)^0 is the measured case; after folding the atom is gone, so inspecting the pre-fold base is essential).
 * Existing refusal channel at this site: std::nullopt from the row, exactly like the pow(0,-k) sibling.
 */
bool collapses_to_zero_base(const Expression& base) {
  const auto direct = base.try_rational();
  if (direct && direct->is_zero()) return true;
  const auto folded = calc_detail::fold_exact(base);
  const auto after = folded.try_rational();
  return after && after->is_zero();
}

/**
 * @details Indica se uma expressão é zero diretamente ou após dobra exata.
 * @param value expressão examinada.
 * @return True somente quando o valor dobrado é o racional zero.
 */
bool has_zero_value_after_folding(const Expression& value) {
  const auto direct = value.try_rational();
  if (direct && direct->is_zero()) return true;
  // [CLUSTER-harm small3 / N-2] Folded-exponent sibling: measured escape (x - x)^(0 + 0) bypassed the
  // guard because the raw exponent is not yet a rational literal; the exact fold decides identically.
  const auto folded = calc_detail::fold_exact(value).try_rational();
  return folded && folded->is_zero();
}

/**
 * @details [SHC-233] Literal duplicate-invalid-log guard for the constant row: log(-1) - log(-1) folds to 0 and the row published Closed 0*C-style values (measured: integrate publishes add(0,C), definite publishes 0) while series refuses the same class since the B-03 pre-folding gate.
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note Conservative scope registered: only CONSTANT arguments that fold to a negative rational count here (symbolic arguments need an expansion point, which this face does not have); the family keeps refusing where it already refuses.
 */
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

/**
 * @details Indica se uma expressão contém uma potência 0^0 após dobra exata da base e do expoente.
 * @param e expressão examinada.
 * @return True somente para Pow com expoente zero dobrado e base que colapsa a zero.
 */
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

/**
 * @details ∫c dx = c·x para toda forma livre de x (zero dobra para 0; símbolo constante vira c·x).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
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

/**
 * @details ∫(f+g) = ∫f + ∫g: soma achatada, recursão por termo; qualquer termo sem linha → ausência.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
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

/**
 * @details Escalares constantes saem do produto; UM núcleo não-constant é recursivo.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Dois núcleos (produto genuíno, ex. x·sin x) exigiria partes — fora do escopo: ausência honesta.
 */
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

/**
 * @details ∫x^n dx = x^(n+1)/(n+1) (n ≠ −1) e ∫dx/x = log(|x|); base afim u=ax+b divide pelo slope (log(|u|)).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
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

/**
 * @details [DEC-06=B] Fila aditiva da família sech²: ∫cosh(t)^{−2} dt = tanh(t).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note O açúcar DEC-06 faz a forma representável SEM enum novo (pow(fn,−1) é sugar); G&R 2.424 — destrava ∫tanh² via tanh² = 1 − cosh^{−2}. A tabela PROPÕE; o ORÁCULO confirma (diff_detail já produz d/dx tanh(u) = cosh(u)^{−2}·u′). Argumento arbitrario t; argumento afim ax+b permanece ausência honesta (sem fator de cadeia nesta fila).
 * [INT-01/SR-61 · G&R 2.527-3] Generalizada à base CIRCULAR Cos: ∫cos(t)^{−2} dt = tan(t)
 * (d/dx tan(u) = cos(u)^{−2}·u′, mesma garantia do oráculo). Aditiva: nenhuma outra base casou
 * antes desta linha (ausência pinada desde DEC-06).
 * [arquitetura-int/arbitragem-do-dono §3] COMPLETUDÃO DA FAMÍLIA até Sin/Sinh — conhecimento no
 * MECANISMO, não em regras por identidade: os recíprocos ao quadrado das QUATRO bases da família
 * PartnerFirst fecham numa ÚNICA linha de catálogo; as duas pernas novas saem em forma estrutural
 * (cos/sin, cosh/sinh — sem açúcares novos no catálogo). Sinais UNIFORMES −partner/fn (medido:
 * d/dx(−cos/sin) = 1/sin² e d/dx(−cosh/sinh) = 1/sinh²; o oráculo confirma toda proposta no topo
 * — sinal errado seria REJEITADO, nunca publicado). Justificativa de cobertura medida: a assimetria
 * sec²↔csc² era exatamente o BUG-INT-18 da campanha. Pernas Cos/Cosh mantêm saída byte-idêntica
 * (linhas existentes seguem como teste de regressão — arbitragem do dono).
 */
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

/**
 * @details [KF-2] Fila aditiva sech (exponente -1, argumento EXATAMENTE a variável):
 * ∫cosh(x)^{−1} dx = 2·arctan(e^x) (G&R 2.423; equivalente a 2·arctan(tanh(x/2)) até
 * constante — d/dx da forma proposta é 2e^x/(1+e^{2x}) = 2/(e^x+e^{−x}) = 1/cosh(x)).
 * Só o caso x: argumento afim ax+b (ex.: 1/cosh(2x+1)) permanece ausência honesta
 * nesta fatia (pin [BUG-COB-19] da fronteira intacto). A tabela PROPÕE; o ORÁCULO
 * confirma — a prova d/dx ≡ 1/cosh(x) só fecha pela lei de expoentes e^a·e^b = e^(a+b)
 * da tentativa D de power_basis_equal (exp(c·t) -> exp(t)^c, integ_trigpow.cpp).
 */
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

/* [arquitetura-int/arbitragem-do-dono §3] row_csc_squared e row_cot_squared APOSENTADAS: o caso
 * csc² passa pela completudão da família acima (mecanismo geral de uma linha para as quatro
 * bases); cot² fica [ADIADO] documentado — o caminho geral (identidade cot²=csc²−1 no proponente
 * + linearidade) exige um passo de IDENTIDADES PROPOSITIVAS que ainda não existe na arquitetura.
 * Anti-casuísmo do dono: prefere-se ADIADO documentado com plano a regra casuística rápida
 * (plano completo em evidence/bugint_progress.md). */

/* [arquitetura-int/arbitragem-do-dono §3] row_coth_log APOSENTADA: ∫coth = log(sinh) passa a
 * sair pelo MECANISMO GERAL — açúcar definicional pow(tanh(u),−1) ≡ cosh(u)·sinh(u)^{−1} na
 * normalização de entrada + row_log_ratio vigente (f'/f = log). Composições escaladas herdam SEM
 * regra nova (MEDIDO: ∫3coth(3x)=log(sinh(3x)) e ∫cosh(5x)/sinh(5x)=log(sinh(5x))/5 — casos-extra
 * do dono pinados na suíte). Regra específica aposentada; regressões antigas seguem pinadas.
 * [EXEC-fusao-row §14.3-passo-2] row_log_ratio foi REMOVIDA na trinceta morta; as composições
 * acima seguem fechando pelas rotas gerais (medido: âncoras da campanha verdes + corpus 295 sem
 * perdas — formas byte-idênticas nestes casos). */

// Decomposição de um produto em numeradores + UM denominador reciprocado (Pow(q,-1)).
struct ReciprocalShape {
  std::vector<Expression> numerators;
  Expression denominator;
};

/**
 * @details [SR-14/INT-11] Flip-autorizado-do-dono(2026-12-16 docs/decisoes_dono Bônus-SR-14): Pow(b,−k) com k INTEIRO ≥2 vale como estrutura-recíproca PORQUE Pow(b,−k)=1/b^k para b≠0 (identidade de expoentes em Q).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note HIPÓTESE base≠0 EXPLÍCITA-obrigatória-pelo-canal-Assumptions(nonzero) DEC-S2-style (precedente gate-int-PAR(c)); sem-hipótese a rota-nova-permanece-fechada = ausência-honesta. k=1 e expoentes fracionários NÃO-entram aqui (legado byte-idêntico; generalização-posterior registrada-no-frag).
 */
std::optional<Expression> generic_reciprocal_denominator(const Expression& factor,
                                                         const Rational& power,
                                                         const Assumptions* hypotheses) {
  if (!hypotheses || !hypotheses->has_nonzero(ast_arg_at(factor, 0))) return std::nullopt;
  if (!power.numerator().fits_long_long())   // expoente-bilionário: pow-form sem converter
    return make_pow(ast_arg_at(factor, 0), rational(-power.numerator(), power.denominator()));
  const long long repeticoes = power.numerator().to_long_long();
  if (repeticoes < 2 || repeticoes > 32)   // teto-defensivo: pow-form preserva a identidade
    return make_pow(ast_arg_at(factor, 0), rational(-power.numerator(), power.denominator()));
  Expression acumulado;                             // produto-repetido = forma-canonical-inv
  for (long long i = 0; i < repeticoes; ++i)
    acumulado = acumulado.is_null() ? ast_arg_at(factor, 0)
                                    : make_mul({acumulado, ast_arg_at(factor, 0)});
  return acumulado;
}

/**
 * @details Separa um produto em numeradores e um único denominador recíproco, aceitando expoente negativo inteiro genérico quando nonzero está declarado.
 * @param e expressão a separar.
 * @param hypotheses hipóteses opcionais para o ramo genérico.
 * @return Forma com numeradores e denominador, ou nullopt para dois polos ou sem denominador.
 */
std::optional<ReciprocalShape> split_reciprocal(const Expression& e, const Assumptions* hypotheses = nullptr) {
  const Rational minus_one{-1};
  std::vector<Expression> factors;
  if (e.type() == identity_of(AlgebraicNodeType::Mul)) canon_flatten(e, identity_of(AlgebraicNodeType::Mul), factors);
  else factors.push_back(e);
  ReciprocalShape shape;
  std::optional<Expression> denominator;
  for (const auto& factor : factors) {
    const auto power = factor.type() == identity_of(AlgebraicNodeType::Pow) ? ast_arg_at(factor, 1).try_rational()
                                                      : std::nullopt;
    const bool reciprocal = power && *power == minus_one;
    const bool generica = power && *power != minus_one && power->is_negative() &&
                          power->denominator() == Integer(1);
    const auto denominator_generica =
        generica ? generic_reciprocal_denominator(factor, *power, hypotheses) : std::nullopt;
    if ((reciprocal || denominator_generica) && denominator) return std::nullopt;  // dois polos
    if (denominator_generica) {
      denominator = *denominator_generica;
      continue;
    }
    if (reciprocal) {
      denominator = ast_arg_at(factor, 0);
      continue;
    }
    const auto literal = factor.try_rational();
    if (literal && literal->is_one()) continue;               // coeficiente unitário é neutro
    shape.numerators.push_back(factor);
  }
  if (!denominator) return std::nullopt;
  shape.denominator = *denominator;
  return shape;
}

/**
 * @details numer ≟ c · den': ÚNICA regra de proporção do módulo — agora vive em calc_detail (compartilhada com o provador de radicais na absorção de bases escaladas; corpo idêntico).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Escala SIMBÓLICA (parâmetro livre de x): caminho paramétrico da proporcionalidade — caso
 * MONOMIAL único em ambos os lados lido pela camada canônica (registro de átomos). A escala sai
 * da DIFERENÇA DE EXPOENTES dos monômios vezes a razão RACIONAL dos coeficientes (sem dividir
 * expressões simbólicas — forma limpa por construção, ex. ∫2ax/(x²+a²) ⇒ s = a). A corretude
 * matemática é papel do ORÁCULO oficial (verified_primitive confirma toda proposta — arquitetura
 * "a tabela propõe, a derivação confirma"); aqui vale só o critério estrutural.
 */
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

/**
 * @details Determina a escala simbólica entre numerador e derivada de denominador, primeiro por escala racional e depois por razão monomial paramétrica.
 * @param numer numerador.
 * @param den_prime derivada do denominador.
 * @param var variável.
 * @return Escala constante livre de var, ou nullopt fora do caso monomial.
 */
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

/**
 * @details Forma de um termo quadrático: Pow(u,2) puro ou Mul{coeficiente racional > 0, Pow(u,2)}.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Devolve (base u, multiplicador); coeficiente negativo/nulo ou fatores não numéricos → nullopt
 * (1 − m²u² é território de parciais/log — fora desta linha; ausência honesta).
 */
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

/**
 * @details [R2] Raiz racional exata: delega ao dono único detail::exact_sqrt (internal/sqrt_detail) — antes havia reimplementação local com teto long long; a delegação remove o teto sem mudar o contrato (negativo ⇒ nullopt, não quadrado perfeito ⇒ nullopt, zero ⇒ 0).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<Rational> rational_square_root(const Rational& value) {
  return detail::exact_sqrt(value);
}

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
struct SymbolicSquareDen {
  Rational root_lead;   // k = √A > 0 racional exato (lead quadrado perfeito)
  Expression affine;    // u = base afim em x (o que está ao quadrado)
  Rational slope;       // coeficiente linear de u em x
  Expression square;    // b = base do termo quadrado simbólico, livre de x
};

/**
 * @details Lê um denominador da forma A·u² + b² com b simbólico livre de x e A quadrado perfeito racional, para a linha atan simbólica.
 * @param den denominador soma de dois termos.
 * @param x variável.
 * @return Raiz de A, base afim, inclinação e base quadrada, ou nullopt quando a forma não fecha.
 */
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

/**
 * @details Propõe primitiva atan para ∫N/(A·u²+b²) em domínio Real sob nonzero(b) declarado, usando numerador livre de x.
 * @param e integrando.
 * @param x variável.
 * @param options opções e hipóteses.
 * @return Primitiva proposta, ou nullopt fora da classe ou sem a hipótese.
 */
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

/**
 * @details Escala padrão da família log: 1/(2√q) escrita como produto de rationais e potência, para que a comparação canônica receba uma única forma (sem duplicar literais em dois sítios).
 * @return Expression produzido pela operação.
 */
Expression canonical_half_inverse_root(const Expression& q) {
  return make_mul({rational(1, 2), make_pow(q, rational(-1, 2))});
}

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
struct SymbolicRadicalDen {
  Rational root_lead;     // k = √A > 0 (racional exato)
  Expression affine;      // u afim em x
  Rational slope;         // m ≠ 0
  Expression radical_base;// p livre de x (o que vai sob a raiz)
};

/**
 * @details [QUAD-PARAM/2a] quadratic_term_shape cobre pow(u,2) e Mul{racional>0, pow(u,2)}, mas a saida do parser guarda x² como MUL de dois simbolos iguais — medido: '1/(x*x+a)' nao era reconhecido como quadrado.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Este leitor aceita tambem u*u (mesma identidade estrutural nos dois fatores), sem tocar a linha antiga: quem ja saía por ela continua saindo byte-idêntico.
 */
std::optional<std::pair<Expression, Rational>> squared_mul_term(const Expression& term) {
  if (term.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const auto factors_opt = canon_flatten_range(term, identity_of(AlgebraicNodeType::Mul), 2, 2);
  if (!factors_opt) return std::nullopt;
  const std::vector<Expression>& factors = factors_opt.value();  // named local: vive o escopo
  if (!expr_equal(factors[0], factors[1])) return std::nullopt;
  return std::make_pair(factors[0], Rational{1});
}

/**
 * @details Lê um denominador da forma A·u² + p com p livre de x (não quadrado), para a linha atan com radical.
 * @param den denominador soma de dois termos.
 * @param x variável.
 * @return Raiz de A, base afim, inclinação e base radical, ou nullopt quando p depende de x ou é numeral.
 */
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

/**
 * @details Propõe primitiva atan para ∫N/(A·u²+p) em domínio Real sob positive(p) declarado, escrevendo o radical como p^(-1/2).
 * @param e integrando.
 * @param x variável.
 * @param options opções e hipóteses.
 * @return Primitiva proposta, ou nullopt fora da classe ou sem positive(p).
 */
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

/* [QUAD-PARAM/2b] Familia LOG para denominador da forma u² − q com q POSITIVO declarado:
 *   ∫dx/(u²−q) = (1/(2√q))·(log(u−√q) − log(u+√q))
 * MEDIDO antes de escrever a linha: o provador de radicais prova esta identidade (bruta e pós-expand),
 * então a proposta é confirmada pelo mesmo oráculo das outras linhas — nenhuma segunda verdade.
 *
 * Duas formas de entrada, ambas exigindo DECLARE explicitamente o sinal:
 *   u² − q  com positive(q)      (o usuario escreve o menos e declara o parametro positivo)
 *   u² + p  com p declarado < 0  (o usuario escreve o mais e declara o parametro negativo)
 * Sem declaracao de sinal nada sai: as duas familias (atan e log) trocam de forma conforme o sinal, e
 * escolher por palpite publicaria a errada. Coeficiente nao-mônico fica FORA desta fatia (ausência
 * nomeada permanece), registrado em ui/docs/grammar.md. */
struct LogDifferenceDen {
  Expression base;    /* u afim/quadrático ao quadrado (coeficiente 1 nesta fatia) */
  Expression root_base;  /* q > 0 conhecido: a raiz é sqrt(q) */
};

/**
 * @details Lê um denominador da forma u² − q com q positivo declarado (ou u² + p com p negativo declarado), para a linha logarítmica.
 * @param den denominador soma de dois termos.
 * @param x variável.
 * @param assumptions hipóteses declaradas.
 * @return Base afim e q positivo, ou nullopt sem declaração de sinal.
 */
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

/**
 * @details Propõe primitiva logarítmica para ∫N/(u²−q) em domínio Real sob q positivo declarado, na forma (1/(2√q))(log(u−√q) − log(u+√q)).
 * @param e integrando.
 * @param x variável.
 * @param options opções e hipóteses.
 * @return Primitiva proposta, ou nullopt fora da classe ou sem a hipótese.
 */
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

/* [EXEC-fusao-row §14.3-passo-1] Dispatcher da linha atan PÓS-FUSÃO: as pernas NUMÉRICA
 * (row_atan_numeric, discriminante positivo racional) e GERAL irredutível (row_atan_general,
 * B²−4AC<0) foram REMOVIDAS — medição da auditoria (variante atanfuse) mostrou zero perdas no
 * corpus de 295 DSLs E nas suítes completas (root 25/25 + ui); a via geral assume com formas
 * equivalentes até constante (re-pin provado em evidence/exec_row/equiv_probe.cpp: D(P_new-P_old)=0 +
 * dupla confirmação do oráculo; pins em tests/integration_campaign_test.cpp). As pernas DEC-29
 * (symbolic), QUAD-PARAM/2a (radical) e 2b (log_difference) estiveram também marcadas para fusão
 * mas foram REVERTIDAS com perda REAL medida nos goldens da casa (ui repl_corpus 47 + c45: formas
 * x*x±param sob sinal declarado e recusa condicional dominio_real_nao_provedo da FTC definida) —
 * o corpus de 295 não cobre essas formas (canal REPL/domínio Real ≠ chamada direta da sonda). */
std::optional<Expression> row_atan_declared_square(const Expression& e, const Expression& x,
                                                  const IntegRun& options);
/**
 * @details Despacha a linha atan nas pernas simbólica, radical, logarítmica e quadrado-declarado, na ordem que preserva resultados já publicados.
 * @param e integrando.
 * @param x variável.
 * @param options opções e hipóteses.
 * @return Primitiva da primeira perna que fecha, ou nullopt quando nenhuma fecha.
 */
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

/**
 * @details [BUG-INT/campanha grupo 6] Variante DEC-29 sob o canal de ASSUNÇÕES: ver chamada acima.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Leitor estrutural reutiliza read_symbolic_square_den (mesma leitura canônica — sem segunda verdade).
 */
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

/**
 * @details (row_rational) só admite coeficientes em Q.
 * @return int produzido pela operação.
 * @note Para a, C livres de x com SINAIS PROVADOS: sinais iguais:  ∫dx/(C + a·x²) = s/√(A·Cc) · atan(√(A/Cc)·x),  A=|a|, Cc=|C|, s=sign(a) sinais opostos: ∫dx/(C + a·x²) = s/(2√(A·Cc)) · log((√A·x − √Cc)/(√A·x + √Cc)) (ambas verificadas por derivação: a forma logarítmica evita artanh, ausente do catálogo).
 * O sinal vem de: racional exato, hipótese declarada, ou numv_eval com cota de erro
 * (|valor| > cota ⇒ sinal provado — mesmo critério de inequality_solve.cpp). Símbolo sem
 * declaração segue ausência honesta: escolher atan vs log por palpite seria afirmação falsa.
 * A proposta passa pelo oráculo de confirmação no topo (verified_primitive).
 */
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

/**
 * @details Lê um termo quadrático em x: Pow(x,2) (coeficiente 1), x·x, ou Mul{a, Pow(x,2)} com a livre de x.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Devolve a (coeficiente, expressão) ou nullopt.
 */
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

/**
 * @details Propõe primitiva atan ou log para ∫N/(C + a·x²) com coeficientes não-racionais cujos sinais são prováveis, usando uma única família de radical.
 * @param e integrando.
 * @param x variável.
 * @param options opções e hipóteses.
 * @return Primitiva proposta, ou nullopt quando algum sinal não é provado.
 */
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

/* [EXEC-fusao-row §14.3-passo-2 / REVERTIDO-MEDIDO] A perna SQ-CIRCLE estava marcada para
 * fusão por "não disparar em nenhum caso do corpus" — mas a suíte DA CASA a dispara:
 * tests/calculus_pole_audit_test.cpp (math_calculus) pina ∫√(1−x²)dx Closed sob domínio Real
 * e a FTC ∫₀¹ = pi/4. Perda real mensurada com ctest raiz ⇒ linha restaurada.
 */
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

/**
 * @details [ERF] Linha gaussiana MÔNICA: ∫e^(−x²) dx = (√π/2)·erf(x).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note O integrando é o átomo Fn(Exp) cujo argumento dobra em −x² EXATO (coeficiente −1 sobre pow(x,2), sem termo linear — fatia fail-closed; e^{±a·x²} não-mônico segue ausência honesta nomeada como gap). Sem gate de domínio: erf entra no catálogo ao lado de exp/log (função inteira real única, sem ramos como log/atan — precedente das linhas não-radicais). A confirmação é do ORÁCULO no topo: d/dx[(√π/2)erf(x)] vale a regra nova GaussianExp do catálogo e π^(1/2)·π^(−1/2)=1 dobra na camada canônica (medido: probe foldchk).
 */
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

// ∫erfi(u) du = u·erfi(u) − e^{u²}/√π (análogo de row_erf_fn_primitive, com +u²).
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

/**
 * @details [ERF-PRIM] ∫erf(u) du = u·erf(u) + e^(−u²)/√π (integração por partes com a derivada do catálogo d/du erf(u) = (2/√π)·e^(−u²)).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Só argumento AFIM u = a·x+b (a,b ∈ Q, a≠0): dx = du/a escala a primitiva por 1/a. u não-afim (∫erf(x²)) não tem forma fechada nesta fatia — ausência honesta. A confirmação é do ORÁCULO no topo (verified_primitive): a derivada da proposta fecha por parts + regra GaussianExp do catálogo, sem confiança própria.
 */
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

/**
 * @details [TRIG-EXP] C-G02: ∫sin(exp(u)) dx = Si(exp(u))/a e ∫cos(exp(u)) dx = Ci(exp(u))/a,
 * com u afim a·x+b (a ∈ Q, a≠0). Pela regra da cadeia: d/dx[Si(exp(u))] = sin(exp(u))/exp(u)
 * · a·exp(u) = a·sin(exp(u)) — a exponencial cancela (mesma identidade de
 * row_sincos_over_u em u afim; aqui a variável muda é w = exp(u), cuja derivada é a·w). u não-afim (ex. exp(x²))
 * segue ausência honesta. O oráculo confirma pela derivada do catálogo (SinOverU/CosOverU).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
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

/**
 * @details [LAMBERT-PRIM] ∫W(u) du = (u/W(u))·(W(u)² − W(u) + 1) — mesma primitiva de e^W·(W²−W+1) via e^W = u/W, na forma que o ORÁCULO verifica só com a regra de derivada (sem identidade W·e^W = u na camada canônica): d/du[(u/W)(W²−W+1)] = (W²−W+1)/(1+W) + (2W−1)/(1+W) = W.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Vale para os dois ramos reais.
 * Só argumento AFIM u = a·x+b (a≠0): escala por 1/a. u não-afim: ausência honesta.
 */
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

// --- NÍVEL L4: substituição direta genérica u-sub f(g(x))·g′(x) --------------------------
// Estratégia (nível 4 §INT): TESTE DE FORMA estrutural, sem exigir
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

/**
 * @details Reconhece um fator como núcleo composto de um único argumento com primitiva elementar conhecida, para a regra de cadeia.
 * @param factor fator candidato.
 * @return Argumento interno e primitiva do núcleo, ou nullopt para função sem primitiva elementar ou expoente simbólico.
 */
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

/**
 * @details Proposta para um candidato a núcleo: resto R dos OUTROS fatores deve ser proporcional à jacobiana g′ com razão racional s ⇒ primitiva s·A(g).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Sem prova de proporcionalidade, nada.
 */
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

/**
 * @details Produto com UM núcleo tabelado K(g) cujo resto casa com a jacobiana: tenta CADA fator como núcleo candidato e usa o primeiro proporcional (sen/cos² tem dois candidatos válidos em forma).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Dois núcleos genuínos (x·sen x) ou jacobiana não proporcional caem em ausência honesta.
 */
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

/**
 * @details [SHC-098] u-sub COMPOSTA para Pow de base afim-paramétrica (irmã da linha L4 acima): o próprio nó é o núcleo, com resto 1 — a jacobiana g′ lê-se SIMBOLICAMENTE quando constante (s = g′⁻¹), cobrindo bases ax+b com coeficientes/interceptos simbólicos que affine_shape (só-racional) recusava.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Hypothesis honesta por construção: expoente simbólico, jacobiana não-proporcional a 1 (ex. bases de grau ≥ 2) e bases Fn (fatia DEC-06=B pinada) seguem recusa-nomeada; o ORÁCULO confirma toda proposta no topo (verified_primitive) — forma estrutural propõe, derivação prova.
 */
std::optional<Expression> row_pow_fn_parametric(const Expression& e, const Expression& x, const Assumptions& assumptions) {
  if (ast_arg_count(e) != 2 || ast_arg_at(e, 0).type() == identity_of(FunctionalNodeType::Fn)) return std::nullopt;
  const auto kernel = composite_kernel(e, assumptions);
  if (!kernel) return std::nullopt;
  return composite_proposal({e}, 0, *kernel, x);
}

/**
 * @details Quando um dos núcleos é PROPORCIONAL à derivada do outro, u-sub fecha direto: ∫a·(c·da/dx)dx = c·a²/2 (família G&R 2.145 adjacentes: sen x·cos x = sen²x/2, sinh x·cosh x = sinh²x/2, afins sin(kx)cos(kx) pela mesma regra).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Exatamente DOIS núcleos + constantes opcionais; sem esse formato, ausência honesta. O oráculo confirma no topo (verified_primitive).
 */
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

/**
 * @details Multiplica dois fatores combinando potências da MESMA base com expoente simbólico/complexo: b^e1 · b^e2 → b^(e1+e2), b · b^e → b^(e+1), (b^e)^m → b^(m·e) (m inteiro).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note A álgebra de potências da camada canônica só cobre expoentes INTEIROS (medido: expand não dobra x^a·x^(2a) nem (x^a)^2); aqui a combinação é local à integração e o oráculo confirma.
 */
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

/**
 * @details Expansão binomial/multinomial de Pow(Add, inteiro não-negativo) quando expand() não dobra (expoentes simbólicos/complexos nas parcelas, ex.: (x^I + x^(2I))^4).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Multiplicação repetida com combinação de potências da mesma base e coleta de termos iguais por igualdade estrutural; teto anti-explosão combinatória. O oráculo confirma no topo.
 */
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

/**
 * @details Fallback de DISTRIBUTIVIDADE/binômio: expand() expõe estrutura somática escondida em produtos (x²·(1+x²)² = x²+2x⁴+x⁶ ⇒ linearidade + regra de potência fecham).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Técnica algébrica genérica: nenhuma forma específica é casada. Ciclos evitados pela trilha (integrandos já vistos abortam).
 */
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

/**
 * @details Integrando racional (numeradores × um denominador reciprocado): impróprio ⇒ divisão polinomial + parte inteira (G&R 2.101); próprio ⇒ frações parciais sobre Q (G&R 2.102/2.103).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Cada parte volta pela tabela via recursão; o ORÁCULO confirma no topo — proposta estrutural,
 * jamais resultado sem prova. Fora da dobra exata: nullopt (ausência honesta preservada).
 */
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

/**
 * @details Integra cada termo de um plano de frações parciais e soma as primitivas, incluindo as parcelas quadráticas.
 * @param plan plano próprio.
 * @param x variável.
 * @param depth profundidade atual.
 * @param trail trilha anti-ciclo.
 * @param options opções e hipóteses.
 * @return Soma das primitivas, ou nullopt quando algum termo ou parcela quadrática falha.
 */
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

std::optional<Expression> row_rational(const Expression& e, const Expression& x, int depth,
                                       const calc_integ::IntegrationTrail& trail, const IntegRun& options);

/**
 * @details [B2] Denominador elevado a potência negativa ≥2, ex.: (1+x²)^(−2): split_reciprocal só reconhece Pow(base, −1) (o ramo genérico exige nonzero(base) declarado).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Expandir a base uma vez — (1+x²)² = 1+2x²+x⁴ — entrega o denominador polinomial à via INT-03 (square_quadratic_candidate), que já provava a recorrência de redução. Recursão única: a forma expandida é Pow(polynomial, −1), fora do padrão desta expansão.
 */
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

/**
 * @details Integra um integrando racional por divisão imprópria ou por plano de frações parciais, expandindo potências recíprocas de ordem maior que um quando necessário.
 * @param e integrando.
 * @param x variável.
 * @param depth profundidade atual.
 * @param trail trilha anti-ciclo.
 * @param options opções e hipóteses.
 * @return Primitiva racional, ou nullopt quando a decomposição falha.
 */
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

// --- NÍVEL L7: integração por partes LIATE determinística --------------------------------------
// G&R 2.322–2.323 (P(x)e^{ax}), 2.72x (xⁿln x), produtos P(x)·trig: u = fator do melhor posto
// LIATE (Log > InvoTrig > Algebraic > Trig > Exp); dv = resto; ∫u dv' = uV − ∫V du fechado por
// recursão. Empate de posto ou fator não classificável ⇒ ausência honesta (heurística falha).
struct PartsPick {
  Expression u;
  Expression v;
};

/**
 * @details Escolhe u como o fator de melhor posto LIATE de um produto com pelo menos dois fatores dependentes da variável, recusando empate ou fator não classificável.
 * @param e produto a decompor.
 * @param x variável.
 * @return u e o restante v (com constantes), ou nullopt quando a escolha não é única.
 */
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

/**
 * @details Passos por partes com trilha anti-ciclo: integrandos já vistos no caminho abortam a busca (sen x·cos x é circular sob LIATE) em vez de girar até o teto de profundidade.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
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

/**
 * @details Log/arcoTRIG SOLOS (∫ln x, ∫arctan x, ∫arcsen x): partes com dv = dx é o fechamento clássico (G&R 2.72x para ln xⁿ; arcosenos por derivação confirmada). demais Fn: ausência.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Semente elegível para IBP-alone: Fn log/arcoTRIG direto OU sua potência INTEIRA positiva
 * ([7e] ∫log²x, ∫arcsen³x — famílias G&R 2.71x/2.8xx; u = semente, dv = dx). n ≤ 0: fora.
 */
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

/**
 * @details [7b] Distribuição de recíproca COMO LINHA (não no colapso global — lá quebraria os pares parciais 1/(x(x+1)), que exigem UM denominador único): pow(Mul, k≤−1) → Mul{pow(f_i,k)} (sound no domínio comum) e re-entra na tabela.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Deixa o composite ver 1/(x·log x) como x⁻¹·(log x)⁻¹ ⇒ log(log x) pela jacobiana d(log x) = 1/x. Só dispara DEPOIS de row_rational (parciais tenta primeiro); o trail corta re-entradas.
 */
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

/**
 * @details Integra por partes um integrando de semente log/arco com dv = dx, como semente·x − ∫x·du.
 * @param e integrando.
 * @param x variável.
 * @param depth profundidade atual.
 * @param trail trilha anti-ciclo.
 * @param options opções e hipóteses.
 * @return Primitiva por partes, ou nullopt quando a semente ou a integral residual falha.
 */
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

/**
 * @details [7d] Candidato cobrindo também a conversão DEFINICIONAL hiperbólica (vive em integ_trigpow, aplicada nos dois lados da prova): destrava racionais hiperbólicos cujos denominadores colapsam em exponencial (cosh−sinh = e^{−x}; G&R 2.44x).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note O oráculo confirma contra o integrando ORIGINAL.
 * [7c] Candidato produto-soma/piragráfico via power_basis_normalize (integ_trigpow): produtos
 * sen·cos viram somas de senos (G&R 1.3xx) e a tabela existente fecha termo a termo.
 * ORDEM: rodado DEPOIS do fallback de expand — expand normaliza pow(u,1)→u (caminho das
 * recorrências U5) e não pode ser encurtado por reescrita que trocasse a base de átomos da
 * prova. Ambos seguem o padrão fallback: reescrita sonora → recursa com trilha; sem mudança
 * estrutural, ausência honesta.
 */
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

/**
 * @details discriminante B²−4AC = E² estruturalmente reconhecido: parciais sobre raízes simbólicas r± = (−B±E)/(2A): s± = (M·r±+N)/((r±∓r...)·A); primitiva s₊·log(x−r₊) + s₋·log(x−r₋).
 * @return Expression produzido pela operação.
 * @note Casos PURAMENTE racionais deferem às linhas tradicionais (comportamento existente intacto);
 * toda proposta é confirmada pelo oráculo de derivação no topo (verified_primitive). Domínio:
 * polos publicáveis via F4 (nonzero(x−r±)) — política honesta de ramos preservada.
 * Normalização paramétrica: expand funde termos semelhantes QUE fold_exact não funde (a+b−b = a
 * exige normalização polinomial da camada compartilhada — poly_canon via expand).
 */
Expression param_canon(const Expression& value) {
  return calc_detail::fold_exact(expand(value));
}

/**
 * @details Calcula a participação (M·raiz + N)/((raiz − outra)·lead) de uma raiz paramétrica, simplificando por quociente paramétrico quando exato.
 * @param m coeficiente linear do numerador.
 * @param n termo constante do numerador.
 * @param root raiz própria.
 * @param other outra raiz.
 * @param lead coeficiente líder.
 * @return Participação normalizada, ou fração honesta quando a simplificação não é exata.
 */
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

/**
 * @details Monta log(var − raiz) como termo de primitiva de fração parcial paramétrica.
 * @param var variável.
 * @param root raiz paramétrica.
 * @return log(var − raiz).
 */
std::optional<Expression> log_of_shift(const Expression& var, const Expression& root,
                                        const Assumptions& assumptions) {
  return std::optional<Expression>{calc_integ::make_log_abs(param_canon(var - root), assumptions)};
}

/**
 * @details Propõe primitiva por frações parciais sobre raízes simbólicas de um denominador quadrático paramétrico com discriminante quadrado estrutural.
 * @param e integrando.
 * @param x variável.
 * @return Primitiva s₊·log(x−r₊) + s₋·log(x−r₋), ou nullopt quando o denominador não é paramétrico ou o grau do numerador excede 1.
 */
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

/**
 * @details [BUG-INT/campanha grupo 2] Base-a exponencial (G&R 2.31x): a^(m·x+b) com a RACIONAL positivo ≠ 1 e expoente AFIM em x → primitiva a^(m·x+b)/(m·ln a).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note MEDIDO antes de escrever (evidence/bugint/ g_probe3): differentiate público já deriva pow(a,u) = pow(a,u)·ln(a)·u′ e o oráculo confirma a proposta estruturalmente nos seis casos da campanha (2^x, 3^x, 2^(3x), 5^(x/2), 10^x, 2^(−x)).
 * Fail-closed: base não-racional (paramétrica par003 é outra linha/outra fatia), base ≤ 0 ou = 1
 * (ln a = 0 — divisão indevida), expoente não-afim ou de inclinação nula. Sem gate de domínio:
 * a prova d/dx(F)=f passa no oráculo no topo (verified_primitive) — nunca confiança própria.
 */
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

/**
 * @details [BUG-INT/campanha grupo 6] Regra da potência PARAMÉTRICA afim: ∫(m·x+b)^n dx = (m·x+b)^(n+1)/((n+1)·m) para n ≠ −1; n = −1 é log(|m·x+b|)/m (família log, esta fatia).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note MEDIDO antes (evidence/bugint/g6_probe): (ax+b)^2 e (ax+b)^(1/2) confirmam=1. Registrada DEPOIS de
 * row_pow_fn_parametric/row_pow_base_a na ordem do dispatcher — todos os saimentos pré-existentes
 * permanecem byte-idênticos. Exige u-dependente-em-x com jacobiana CONSTANTE (livre de x,
 * possivelmente simbólica); bases puramente racionais caem nas linhas anteriores.
 */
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

/**
 * @details [BUG-INT/campanha grupo 6] Recíprocas de radicais lineares (G&R 2.2xx), duas fatias MÔNICAS fail-closed (precedente SQ-CIRCLE para slices monônicos): A) arcsec (G&R 2.27x): 1/(x·√(x²−1)) → atan(√(x²−1)) — base EXATAMENTE x²−1 mônica; B) G&R 2.263: 1/(x·√(x+c)) → (1/r)·log((s−r)/(s+r)), s=√(x+c), c=r² QUADRADO-PERFEITO racional positivo (r via detail::exact_sqrt — raiz irracional segue ausência honesta).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Ambas MEDIDAS antes (evidence/bugint/g6_probe: confirma=1). Coeficiente racional constante dobra a
 * escala; o oráculo confirma toda proposta no topo. Forma normalizada medida: as entradas chegam
 * como pow(Mul{x, pow(v,±1/2)}, -1) — o leitor abaixo olha ESSA forma.
 */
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

/**
 * @details G&R 2.11x: ∫ sin(u)/u dx = Si(u) e ∫ cos(u)/u dx = Ci(u), com u afim
 * (∫ sin(a·x+b)/(a·x+b) dx = Si(a·x+b)/a; idem para cos/Ci). Par sin/cos do
 * catálogo: Si tem derivada sin(u)/u·u' (SinOverU) e Ci, cos(u)/u·u' (CosOverU).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note O oráculo confirma pela derivada do catálogo (SinOverU/CosOverU).
 */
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

/**
 * @details G&R 3.484.5 (indefinida): ∫ log(x)·e^{−x} dx = Ei(−x) − e^{−x}·log(x) — derivada de Ei(−x) é e^{−x}/x e a de −e^{−x}·log(x) é e^{−x}·log(x) − e^{−x}/x; a soma fecha o integrando (oráculo confirma).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Só a forma mônica em x; a definida [0,∞) vive em euler_gamma_definite (limite em 0⁺ exige γ, fora do oráculo de derivação).
 */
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

/**
 * @details Momentos gaussianos G&R 3.331: ∫ x^{2n}·e^{−x²} dx por partes (u = x^{2n−1}, dv = x·e^{−x²} dx): M_k = −(x^{2k−1}/2)·e^{−x²} + ((2k−1)/2)·M_{k−1},   M_0 = (√π/2)·erf(x).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Só mônico −x² (expoente racional exato) e potências pares não-negativas; n = 0 delega a
 * row_erf_gauss. A recorrência constrói a forma fechada sem recursão em integrate_node
 * (trilha/depth intactos); o oráculo confirma no topo como nas demais linhas.
 * Momentos gaussianos ímpares G&R 3.331: recorrência por partes (u = x^{2n}, dv = x·e^{−x²})
 * M_n = −(x^{2n}/2)·e^{−x²} + n·M_{n−1},   M_0 = −(1/2)·e^{−x²}
 * dá a forma fechada  ∫ x^{2n+1}·e^{−x²} dx = −(1/2)·e^{−x²} · Σ_{j=0}^{n} [n!/(n−j)!]·x^{2(n−j)}
 * (fatorial decrescente; n = 0 é −(1/2)·e^{−x²}). Só mônico −x². O oráculo confirma no topo.
 */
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

/**
 * @details Integra momentos gaussianos pares x^{2n}·e^{−x²} por integração por partes a partir do momento base com erf, somente para n ≥ 1.
 * @param e integrando.
 * @param x variável.
 * @return Primitiva do momento par, ou nullopt quando a forma não é exatamente x^{2n}·e^{−x²}.
 */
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
 * @details Dispositivo central: ordem das linhas por especialização (recíprocas antes do escalamento e da regra de potência generalistas; quociente racional ANTES do núcleo composto — cancellation x/x cai na divisão, não numa proposta log arbitrária) e limite de profundidade.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
/* Prefixo comum das cadeias Mul/Pow (ordem historica das tentativas). */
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

// ∫x^m/√(a²−x²) dx (a racional > 0): recorrência I_m = [−x^{m−1}√Q + (m−1)a²·I_{m−2}]/m,
// bases m=0 (arcsin(x/a)) e m=1 (−√Q). É o resíduo que 2.831/2.832 deixam.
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

// x^n·arcsin(x/a) / x^n·arccos(x/a) (n ≥ 1): IBP com dv = dx → x^{n+1}/(n+1)·F
// ∓ 1/(n+1)·∫x^{n+1}/√(a²−x²) dx (resíduo fechado por row_xn_sqrt_quadratic).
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

// arctan(c·x) (c racional ≠ 0) e arctan(x/a) (a simbolo): x·arctan(...) −
// ln(1+c²x²)/(2c) resp. x·arctan(x/a) − (a/2)·ln(a²+x²) (2.822.1, a = 1/c).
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

// --- Linhas G&R §2.85x (páginas transcricoes/pagina_0294.md) --------------------
// arctan(x)/(α+βx)² (2.855), x·arctan(x)/√(1−x²) (2.858),
// x²·arctan(x)/(1+x²) (2.856.2) e arctan(x)/√(a+bx²)³ (2.859, a≠b, b>0: arctan
// para a<b, log para a>b). Coeficientes racionais; o oráculo confirma.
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

/// Linha específica: primitiva de x·arctan(x)/√(1−x²).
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

/// Linha específica: primitiva de x²·arctan(x)/(1+x²).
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

/// Linha específica: primitiva de arctan(x)·(a+bx²)^(-3/2) por partes (a<b: arctan; a>b>0: log).
/// Derivação (a>b): partes com ∫dx/(a+bx²)^(3/2) = x/(a·√(a+bx²)) deixa o resíduo
/// -(1/a)·∫x·dx/((1+x²)·√(a+bx²)); com t=√(a+bx²), x·dx = t·dt/b, o resíduo vira
/// -(1/a)·∫dt/(t²-(a-b)) = -(1/(2a·√(a-b)))·(log(√(a+bx²)-√(a-b)) - log(√(a+bx²)+√(a-b))).
/// (Equivalente ao log da razão (√Q-√(a-b))/(√Q+√(a-b)) — transcrição G&R 2.859 traz o
/// sinal oposto nesse termo; a forma acima é a que a derivação prova. Publicação só se o
/// oráculo de derivação confirmar; guarda b>0 garante √Q ≥ √a > √(a-b) > 0 no domínio.)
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

/* Cadeia de tentativas para identity_of(AlgebraicNodeType::Mul) (apos o prefixo comum). */
/**
 * @details Tenta as linhas específicas de identity_of(AlgebraicNodeType::Mul) após o prefixo comum, na ordem histórica.
 * @return Primitiva da primeira linha que fecha, ou nullopt quando nenhuma fecha.
 */
std::optional<Expression> integrate_mul_row(const Expression& e, const Expression& x, int depth,
                                            const calc_integ::IntegrationTrail& trail,
                                            const IntegRun& options) {
  if (const auto combined_exp = combine_exp_factors(e, x)) {
    calc_integ::IntegrationTrail deeper = trail;
    deeper.push_back(e);
    return integrate_node(*combined_exp, x, depth + 1, deeper, options);
  }
  if (const auto combined = row_exponent_mul_combine(e, x, depth, trail, options)) return combined;
  if (const auto reduced = row_affine_power_mul_reduce(e, x, depth, trail, options)) return reduced;
  if (const auto composite = row_mul_composite(e, x, options.assumptions)) return composite;
  if (const auto xn_arcsin = row_xn_arcsin(e, x, depth, trail, options)) return xn_arcsin;
  if (const auto xn_sqrt = row_xn_sqrt_quadratic(e, x, depth, trail, options)) return xn_sqrt;
  if (const auto arctan_sq = row_arctan_over_square(e, x, options.assumptions)) return arctan_sq;
  if (const auto arctan_sqrt = row_arctan_sqrt_one_minus(e, x)) return arctan_sqrt;
  if (const auto arctan_x2 = row_arctan_x2_over_one_plus(e, x, options.assumptions)) return arctan_x2;
  if (const auto arctan_cubed = row_arctan_over_sqrt_cubed(e, x)) return arctan_cubed;
  if (const auto sqrt_row = row_sqrt_quadratic(e, x, depth, trail, options)) return sqrt_row;
  if (const auto pair = row_derivative_mul_pair(e, x)) return pair;
  if (const auto moment = row_gauss_moment(e, x)) return moment;
  if (const auto odd_moment = row_gauss_odd_moment(e, x)) return odd_moment;
  if (const auto ei_row = row_ei_log_exp(e, x)) return ei_row;
  if (const auto si_ci_row = row_sincos_over_u(e, x)) return si_ci_row;
  if (const auto parts = row_parts(e, x, depth, trail, options)) return parts;
  if (const auto scaled = row_scaled(e, x, depth, trail, options)) return scaled;
  if (const auto closure = calc_integ::closure_antiderivative(e, x)) {
    // [7e] órbita fechada sob D + coeficientes indeterminados exatos (G&R 2.66x): o valor
    // volta ao fluxo geral e continua sendo confirmado pelo oráculo oficial.
    return closure;
  }
  if (const auto expanded = row_expand_fallback(e, x, depth, trail, options)) return expanded;
  return row_identity_candidate(e, x, depth, trail, options);
}

/**
 * @details Recíprocas simples de cos/sin (sec/csc, G&R 2.4xx): ∫cos(u)^{-1} = log|sec u + tan u|,
 * ∫sin(u)^{-1} = log|csc u − cot u|, com u afim racional em x (escala 1/slope). O corpo é
 * construído em forma estrutural (pow(fn,-1) e Fn tan / cos/sin); make_log_abs decide o
 * Abs sob prova (sinal desconhecido => log|.|). O oráculo confirma toda proposta.
 * @note Preserva o gate afim racional: u não-afim segue ausência honesta.
 */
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

/* Cadeia de tentativas para identity_of(AlgebraicNodeType::Pow) (apos o prefixo comum). */
/**
 * @details Tenta as linhas específicas de identity_of(AlgebraicNodeType::Pow) após o prefixo comum, na ordem histórica.
 * @return Primitiva da primeira linha que fecha, ou nullopt quando nenhuma fecha.
 */
std::optional<Expression> integrate_pow_row(const Expression& e, const Expression& x, int depth,
                                           const calc_integ::IntegrationTrail& trail,
                                           const IntegRun& options) {
  if (const auto xn_sqrt = row_xn_sqrt_quadratic(e, x, depth, trail, options)) return xn_sqrt;
  if (const auto arctan_cubed = row_arctan_over_sqrt_cubed(e, x)) return arctan_cubed;
  if (const auto sqrt_row = row_sqrt_quadratic(e, x, depth, trail, options)) return sqrt_row;
  if (const auto reduced = row_power_reduction(e, x, depth, trail, options)) return reduced;
  if (const auto arcsin_pow = row_arcsin_power(e, x, depth, trail)) return arcsin_pow;
  if (const auto alone = ibp_alone_row(e, x, depth, trail, options)) return alone;   // [7e] log^n etc.
  if (const auto sech = row_sech(e, x)) return sech;                  // [KF-2] ∫cosh^{−1}=2·arctan(e^x) (só argumento x)
  if (const auto sech = row_sech_squared(e)) return sech;             // [DEC-06=B] ∫cosh^{−2}=tanh (+ família completa até sin/sinh, arquitetura-int)
  if (const auto sec_csc = row_sec_csc(e, x, options.assumptions)) return sec_csc;
  if (const auto power = row_power(e, x, options.assumptions)) return power;
  if (const auto param = row_pow_fn_parametric(e, x, options.assumptions)) return param;      // [SHC-098] afim-paramétrico
  if (const auto base_a = row_pow_base_a(e, x, options)) return base_a;  // [BUG-INT grupo 2/6] a^(mx+b)
  if (const auto par_affine = row_pow_param_affine(e, x, options.assumptions)) return par_affine;  // [BUG-INT grupo 6] (mx+b)^n
  if (const auto sqrt_recip = row_sqrt_reciprocal_linear(e, x, options.assumptions)) return sqrt_recip;   // [BUG-INT grupo 6]
  if (const auto circle = row_pow_sqrt_circle(e, x, options)) return circle;   // [SQ-CIRCLE] √(p−x²) mônico
  if (const auto expanded = row_expand_fallback(e, x, depth, trail, options)) return expanded;
  return row_identity_candidate(e, x, depth, trail, options);
}

/* [KF-2/P1 G&R §2.74x] arcsinh(x^n) / arccosh(x^n), n inteiro >= 1, por partes
 * com dv = dx:  ∫F(x^n) dx = x·F(x^n) − ∫ x · d/dx[F(x^n)] dx
 *   = x·F(x^n) − n ∫ x^n / sqrt(±(x^{2n} ∓ 1)) dx
 * (sinal: + no radicando e derivada positiva para arcsinh; radicando x^{2n}−1
 * para arccosh). CORREÇÃO ao esboço do card: o termo de cabeça é x·F(x^n) e o
 * residual é n·x^n/√(…), NÃO n·x^{n−1}·F − n·x^{2n−1}/√(…) (essa forma não
 * diferencia para o integrando). n = 1 fecha em forma fechada (residual
 * ∫x/√(1±x²) = √(1±x²)); n ≥ 2 delega o residual a integrate_node e só
 * publica se o motor fechar — o resíduo ∫x^n/√(1+x^{2n}) é elíptico/hiper-
 * geométrico para n ≥ 2, logo a recusa (nullopt → NoVerifiedPrimitive no
 * topo) é o fechamento honesto. Toda proposta passa pelo oráculo de derivação
 * em verified_primitive. n = 0 é excluído (DEC-13: 0^0 indeterminado; pow(x,0)
 * já dobra para 1 antes de chegar aqui). */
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

/* Cadeia de tentativas para identity_of(FunctionalNodeType::Fn) (primitivas elementares e especiais). */
/**
 * @details Tenta as linhas específicas de identity_of(FunctionalNodeType::Fn) (erf gaussiano, Lambert, primitivas elementares
 * e substituição afim), na ordem histórica.
 * @return Primitiva da primeira linha que fecha, ou nullopt quando nenhuma fecha.
 */
std::optional<Expression> integrate_fn_row(const Expression& e, const Expression& x, int depth,
                                          const calc_integ::IntegrationTrail& trail,
                                          const IntegRun& options) {

      /* [ERF] antes da primitiva elementar: e^(−x²) NÃO tem primitiva elementar — a linha erf
       * (não-elementar por natureza, com a função ESPECIAL no catálogo) responde nesta fatia. */
      if (const auto gauss = row_erf_gauss(e, x)) return gauss;
      if (const auto erf_prim = row_erf_fn_primitive(e, x)) return erf_prim;
      if (const auto erfi_prim = row_erfi_fn_primitive(e, x)) return erfi_prim;
      if (const auto trig_exp = row_trig_exp(e, x)) return trig_exp;
      if (const auto lambert = row_fn_lambert(e, x)) return lambert;
      if (ast_arg_count(e) != 1) return std::nullopt;
      const Expression fn_arg = ast_arg_at(e, 0);
      const auto body = elementary_primitive(e.fn_kind(), fn_arg, options.assumptions);
      if (!body) {
        if (const auto arcsinh_xn = row_arcsinh_xn(e, x, depth, trail, options)) return arcsinh_xn;
        if (const auto arctan_scaled = row_arctan_scaled(e, x, options.assumptions)) return arctan_scaled;
        if (const auto alone = ibp_alone_row(e, x, depth, trail, options)) return alone;
        return row_expand_fallback(e, x, depth, trail, options);
      }
      if (expr_equal(fn_arg, x)) return body;
      const auto affine = affine_shape(fn_arg, x);       // substituição linear simples
      if (!affine) {
        // Jacobiana PARAMÉTRICA: ∫K(a·x)dx = K-primitiva/jacobiana quando 1 ≡ s·g′ com s
        // simbólico (cobre ∫e^{ax} = e^{ax}/a). O oráculo confirma a proposta no topo.
        const Expression jacobian = differentiate(fn_arg, x);
        if (jacobian.is_null()) return std::nullopt;
        const auto scale = proportional_scale_expr(number(1), jacobian, x);
        if (scale) return std::optional<Expression>{scale_by(*scale, *body)};
        // Jacobiana constante livre de x (ex.: sqrt(2)·x, (3/2 + sqrt(21)/2)·x):
        // canon_polynomial recusa coeficientes irracionais, mas a escala é 1/g′
        // por construção — o oráculo confirma (g′ == 0 só com fn_arg constante,
        // já barrado por free_of(e, x); proposta espúria é rejeitada por ele).
        if (calc_detail::free_of(jacobian, x))
          return std::optional<Expression>{scale_by(make_pow(jacobian, number(-1)), *body)};
        return std::nullopt;
      }
      return scale_by(canon_rat_expr(one_over(affine->slope)), *body);
}

/// Despacho por família/subtipo: normaliza torres e roteia cada forma para a sua linha de primitiva.
std::optional<Expression> integrate_node(const Expression& e_in, const Expression& x, int depth,
                                         const calc_integ::IntegrationTrail& trail, const IntegRun& options) {
  // Normalização canônica local: torres colapsadas em TODA chamada (subtermos incluídos) para
  // que as linhas vejam formas únicas; identidade matemática sob expoente externo inteiro.
  const Expression e = collapse_tower(e_in);
  if (e.is_null()) return std::nullopt;
  if (depth > kMaxDepth) {  // §15: corte por orçamento nomeado, não nullopt mudo
    options.diag.depth_budget_exhausted = true;
    return std::nullopt;
  }
  if (free_of(e, x)) return row_constant(e, x);
  
    
  switch (e.type().family) {
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(e.type().subtype)) {
        case AlgebraicNodeType::Add: return row_add_sum(e, x, depth, trail, options);
        case AlgebraicNodeType::Mul:
          if (const auto common = integrate_common_prefix(e, x, depth, trail, options)) return common;
          return integrate_mul_row(e, x, depth, trail, options);
        case AlgebraicNodeType::Pow:  // mesma precedência das recíprocas em forma Pow pura (x^-1 etc.)
          if (const auto common = integrate_common_prefix(e, x, depth, trail, options)) return common;
          return integrate_pow_row(e, x, depth, trail, options);
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(e.type().subtype)) {
        case AtomicNodeType::Symbol:  // ∫x dx = x²/2; símbolo outro já caiu em free_of acima
          return expr_equal(e, x) ? row_power(make_pow(x, number(1)), x, options.assumptions) : std::nullopt;
        case AtomicNodeType::Constant:
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(e.type().subtype)) {
        case FunctionalNodeType::Fn: return integrate_fn_row(e, x, depth, trail, options);
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Numeric:
    case NodeFamily::Evaluation:
    case NodeFamily::Structural:
    case NodeFamily::Calculus:
    case NodeFamily::LinearAlgebra:
    case NodeFamily::Logic:
    case NodeFamily::Quantum:
    case NodeFamily::Count: break;
  }
  return std::nullopt;  // formas fora da tabela: ausência
}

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

/**
 * @details Mesma regra de soundness da fusão canônica: funde SOMENTE com expoente EXTERNO inteiro (não cruza cortes de ramo do log principal).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Atua na árvore ANTES das linhas para que o motor veja formas canônicas — 1/√(1+x) vira pow(1+x,-1/2) e cai na linha de potência. Fn fica intacto (identidades de usuário preservadas); o oráculo continua confirmando contra o integrando ORIGINAL em verified_primitive — segurança integral.
 * A POLICY aqui é só a decisão de fusão (expoente externo INTEIRO); a leitura da torre vem do
 * dono único poly_canon::canon_tower_read e a varredura post-order do calc_detail.
 */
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

/**
 * @details [arquitetura-int/arbitragem-do-dono §3] AÇÚCAR DEFINICIONAL de recíprocos — MECANISMO GERAL, não regra por identidade: pow(fn(u),−1) ≡ partner·fn^{alternada}^{−1} nas DUAS faces da família PartnerFirst — hiperbólica (definição do coth: tanh⁻¹ = cosh/sinh, desde hyp004) e CIRCULAR (definição do cotangente: tan⁻¹ = cos/sin — caso colado pelo dono no REPL).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Post-order em TODA subárvore da entrada: qualquer composição escalada herda fechamento
 * pelas linhas VIGENTES sem regra nova — MEDIDO: ∫coth dx = log(sinh x) via row_log_ratio
 * (f'/f = log), ∫3coth(3x)dx = log(sinh(3x)) e ∫cosh(5x)/sinh(5x)dx = log(sinh(5x))/5;
 * análogos circulares medidos pós-fix: ∫cot dx = log(sin x) + nonzero(sin(x)), ∫cot(2x)dx =
 * ½log(sin 2x) e a forma decimal exata 1.0/(tan(x)) (lei da casa: dobra para 1/tan(x)).
 * Fail-closed: só expoente −1 literal sobre Fn(Tan|Tanh) monocular; todo o resto segue intacto.
 * Soundness: identidade definicional sob o log principal (convenção log da casa); o oráculo
 * confirma contra o integrando ORIGINAL em verified_primitive — segurança integral.
 */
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

/**
 * @details Cadeia de regras estruturais da normalização de entrada: torre primeiro (precedência histórica byte-idêntica), depois açúcar definicional (formas antes recusadas).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<Expression> structural_desugar_rule(const Expression& node) {
  if (const auto tower = tower_self_pow_rule(node)) return tower;
  return reciprocal_tangent_sugar(node);
}

/**
 * @details Normaliza recursivamente torres de potências e açúcar recíproco de tangente de uma expressão.
 * @param node expressão a normalizar.
 * @return Expressão com torres colapsadas.
 */
Expression collapse_tower(const Expression& node) {
  return calc_detail::normalize_container(node, structural_desugar_rule);
}

/**
 * @details Lei de expoentes em produto de potências DA MESMA base: os expoentes somam (vale em todo domínio comum; o oráculo confirma). x·√x = x^{3/2}; (1+x)·(1+x)^{1/2} = (1+x)^{3/2} ⇒ linha de potência.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Delegação ao dono único calc_detail::merge_same_base_powers (expoentes GERAIS: x^I·x^(2I) →
 * x^(3I) ⇒ linha de potência geral; antes só racionais e o produto recusava).
 */
// Combina fatores exp(A)·exp(B) e pow(exp(A), n∈ℤ) em exp(A+B) (identidade de
// anel, sem corte de ramo: exp é inteira). Cobre o integrando da variação de
// parâmetros y₂·q/W com W = c·exp(b·x): exp(a·x)/(c·exp(b·x)) vira
// exp((a−b)·x)/c, que a linha de jacobiana constante fecha. pow(Mul, n∈ℤ) é
// distribuído antes de procurar os fatores exp. Só propõe quando muda a forma;
// o oráculo confirma no topo (verified_primitive).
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

/**
 * @details Redução afim N·Q^p (Q = a·x+b, p racional): divisão euclidiana exata N = q·Q + r separa em q·Q^{p+1} + r·Q^p; fecha quando o quociente é CONSTANTE (família G&R 2.24x: ∫x/√(1+x) etc.).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Quociente de grau ≥ 1 permanece ausência honesta (território de redução completa/Hermite).
 */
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

// --- UNIDADE 5: REDUÇÃO POR RECORRÊNCIA de potências de sen/cos/sinh/cosh (G&R 2.511/2.512
// trig, 2.414 família hiperbólica). Fórmulas mecânicas clássicas:
//   ∫fⁿ = s₁·(f^{n−1}·g)/n + s₂·((n−1)/n)·∫f^{n−2},  (f,g) ∈ {(sen,cos),(cos,sen),(sinh,cosh),
//   (cosh,sinh)}; s₁ = −1 só para sen, s₂ = −1 só para sinh; base n≤1 cai nas linhas existentes.
// Termina por n decrescente; o ORÁCULO confirma cada proposta (as identidades piragráficas da
// prova vivem em integ_trigpow — normalizador de base de potências).
struct ReductionFrame {
  Expression f;
  Expression partner;
  long long power;
  Rational first_sign;
  Rational tail_sign;
};

/**
 * @details Reconhece uma potência de sen/cos/sinh/cosh de expoente inteiro ≥ 2 e lê seu parceiro e sinais de redução do catálogo.
 * @param e nó Pow candidato.
 * @return Quadro com base, parceiro, potência e sinais, ou nullopt quando não há par de redução.
 */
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

/**
 * @details Integra potências de sen/cos/sinh/cosh por recorrência de redução, dividindo por u′ quando o argumento é afim.
 * @param e integrando.
 * @param x variável.
 * @param depth profundidade atual.
 * @param trail trilha anti-ciclo.
 * @param options opções e hipóteses.
 * @return Primitiva por recorrência, ou nullopt quando o quadro ou a proporcionalidade de u′ falha.
 */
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

// --- UNIDADE 6: LINHA √-QUADRÁTICA (G&R 2.2xx — formas √(a+bx+cx²)) --------------------------
// Reconhece numer·Q^{−1/2} com Q quadrático denso [c,b,a]. Numerador NÃO-constante ⇒ divisão
// euclidiana N = s·Q′ + r: a parcela s·Q′/√Q volta à tabela (composite de u-sub estrutura); a
// constante cai na forma-padrão abaixo. Forma-padrão completa o quadrado em ARITMÉTICA RACIONAL
// EXATA (verificação à mão: d/dx da primitiva = 1/√Q):
//   a = k² > 0:  ∫dx/√Q = log(k·(x + b/2a) + √Q)/k               (valem TODO sinal de T);
//   a = −k² < 0: ∫dx/√Q = asin(w/t)/k,  w = k·x − b/(2k),  t = √T > 0,  T = c − b²/(4a).
// Raízes irracionais ⇒ AUSÊNCIA honesta (política fold_exact do módulo — nunca aproximação).
using solver_detail::DensePoly;

/**
 * @details Reconstroi c + b·var + a·var² a partir do denso crescente [c, b, a].
 * @return Expression produzido pela operação.
 */
Expression quadratic_from_coeffs(const DensePoly& q, const Expression& var) {
  std::vector<Expression> terms;
  if (!q.empty() && !q[0].is_zero()) terms.push_back(canon_rat_expr(q[0]));
  if (q.size() > 1 && !q[1].is_zero())
    terms.push_back(make_mul({canon_rat_expr(q[1]), var}));
  if (q.size() > 2 && !q[2].is_zero())
    terms.push_back(make_mul({canon_rat_expr(q[2]), make_pow(var, number(2))}));
  return terms.empty() ? number(0) : calc_detail::fold_exact(make_add(terms));
}

/**
 * @details Forma-padrão com a > 0 (a = k²): log-form log(k·(x + b/2a) + √Q)/k.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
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

/**
 * @details [SHC-137 S1] Guard FAIL-CLOSED do discriminante-zero: Q quadrado-perfeito-de-afim (T=B²−4AC=0) SEM case-split produz forma-log cujo argumento colapsa em 0 numa semi-reta e o fold da FTC racional CANCELA log(0)−log(0)→Rational 0, PUBLICANDO valor errado (medido ciclo-23: ∫1/sqrt(x²)[-2,-1] = Closed 0; verdade ln2; sósia x/(x-x) classe-SHC-138 separada).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note AUSÊNCIA tipada substitui a publicação-indevida; a generalização |x|-com-case-split pertence à
 * arbitragem-de-radicales do dono (card SHC-137 sub-escopo registrado — NÃO implementada aqui).
 */
bool perfect_square_degenerate(const DensePoly& q) {
  if (q.size() != 3 || q[2].is_zero()) return false;
  const Rational discrim =
      canon_rat_add(canon_rat_mul(q[1], q[1]),
                    canon_rat_neg(canon_rat_mul(canon_rat_mul(Rational{4}, q[0]), q[2])));
  return discrim.is_zero();   // T=0 ⇒ raiz dupla racional ⇒ afim ao quadrado sobre Q
}

/**
 * @details Forma-padrão ∫dx/√(ax²+bx+c): completa o quadrado e emite log-form (a>0) ou asin-form (a<0).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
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

/**
 * @details Integra integrandos com um único fator (quadrática)^(−1/2) separando numerador proporcional à derivada da quadrática do resto.
 * @param e integrando.
 * @param x variável.
 * @param depth profundidade atual.
 * @param trail trilha anti-ciclo.
 * @param options opções e hipóteses.
 * @return Primitiva, ou nullopt quando há mais de um fator de raiz ou a quadrática não é univariada.
 */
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

// Canal tipado da tentativa de primitiva (§15/E-01): o nullopt de verified_primitive
// distinguia "nenhuma linha propôs" de "o oráculo rejeitou" — agora o chamador que
// PUBLICA a recusa lê `failure` (append-only FailureKind): BudgetExhausted quando o
// corte depth>kMaxDepth cortou a busca; NotProven quando um candidato existia mas as
// três pernas do oráculo (original/colapsada/expandida) não fecharam; NotSupported
// (legado, preservado) quando nenhuma linha propôs. SingularityEncountered/Divergent
// NÃO são emitidos aqui: este gate não decide polo nem divergência (isso é dos gates
// definidos/impróprios, que já publicam Divergent) — inventá-los seria palpite.
struct VerifiedPrimitiveOutcome {
  std::optional<Expression> value;              // presente somente com failure == None
  FailureKind failure = FailureKind::NotSupported;
};

/**
 * @details Tabela propõe, derivação confirma: só.publica quando o candidato sobrevive ao oráculo.
 * @return Outcome tipado (valor + FailureKind da recusa) em vez de nullopt mudo.
 * @note Preprocessamento canônico: colapso de torres ANTES das linhas; confirmação SEMPRE contra o
 * integrando original (collapse é identidade matemática sob expoente externo inteiro).
 */
VerifiedPrimitiveOutcome verified_primitive_outcome(const Expression& e, const Expression& x,
                                                    const IntegRun& options = {}) {
  options.diag.depth_budget_exhausted = false;
  const auto candidate = integrate_node(e, x, 0, calc_integ::IntegrationTrail{}, options);
  if (!candidate) {
    VerifiedPrimitiveOutcome outcome;
    outcome.failure = options.diag.depth_budget_exhausted ? FailureKind::BudgetExhausted
                                                         : FailureKind::NotSupported;
    return outcome;
  }
  const auto succeed = [&](const Expression& proven) {
    VerifiedPrimitiveOutcome outcome;
    outcome.value = proven;
    outcome.failure = FailureKind::None;
    return outcome;
  };
  if (confirms_antiderivative(e, *candidate, x)) {
    TRACE_STEP("integrate/oracle_confirm", e, *candidate,
               "oraculo de derivacao confirmou a proposta (differentiate + expand + equivalent)");
    return succeed(*candidate);
  }
  // Segunda perna: confirmação contra a forma COLAPSADA do integrando (identidade matemática
  // sob expoente externo inteiro — mesma regra de soundness da fusão canônica).
  const auto collapsed = collapse_tower(e);
  if (!expr_equal(collapsed, e)) {
    if (confirms_antiderivative(collapsed, *candidate, x)) {
      TRACE_STEP("integrate/oracle_confirm", e, *candidate,
                 "oraculo confirmou contra a forma colapsada do integrando");
      return succeed(*candidate);
    }
  }
  // Terceira perna: expansão binomial local de Pow(Add, inteiro) com expoentes
  // simbólicos/complexos (mesma identidade que row_expand_fallback propõe — a álgebra de
  // expand() só cobre expoentes inteiros, logo a comparação direta não dobra
  // (x^I + x^(2I))^2; a forma expandida é provável termo a termo).
  if (const auto symbolic = expand_power_of_sum(e)) {
    if (!expr_equal(*symbolic, e) && confirms_antiderivative(*symbolic, *candidate, x)) {
      TRACE_STEP("integrate/oracle_confirm", e, *candidate,
                 "oraculo confirmou contra a forma expandida (binomial simbólico)");
      return succeed(*candidate);
    }
  }
  // Quarta perna: forma combinada exp(A)·exp(B) → exp(A+B) (identidade de anel,
  // mesma reescrita que integrate_mul_row propõe — expand() não dobra expoentes
  // simbólicos, logo a derivada em forma combinada não equivale sintaticamente
  // ao quociente original exp(A)/exp(B)).
  if (const auto combined = combine_exp_factors(e, x)) {
    if (confirms_antiderivative(*combined, *candidate, x)) {
      TRACE_STEP("integrate/oracle_confirm", e, *candidate,
                 "oraculo confirmou contra a forma combinada de exponenciais");
      return succeed(*candidate);
    }
  }
  TRACE_STEP("integrate/oracle_confirm", e, Expression(),
             "proposta REJEITADA: derivacao nao confirma em nenhuma forma equivalente");
  VerifiedPrimitiveOutcome rejected;  // candidato existia; nenhuma perna do oráculo fechou
  rejected.failure = FailureKind::NotProven;
  return rejected;
}

/**
 * @details Wrapper std::optional sobre verified_primitive_outcome (chamadores internos que
 * só precisam do valor, ex. staged_bound_difference) — o canal tipado vive no outcome.
 */
std::optional<Expression> verified_primitive(const Expression& e, const Expression& x,
                                             const IntegRun& options = {}) {
  return verified_primitive_outcome(e, x, options).value;
}

/**
 * @details [QUAD-PARAM] Diagnostico estrutural: o integrando é RECÍPROCO de um denominador QUADRATICO que contem parametro livre (simbolo diferente da variável)? Serve apenas para NOMEAR a recusa — nenhuma afirmação matemática é feita aqui, e nada é publicado.
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note Duas saídas distinguem a ação do usuário: QuadraticSignUndetermined      -> nenhum predicado menciona o parametro; QuadraticParamSqrtUnsupported  -> o parametro aparece em hipoteses (ex.: assume a > 0) mas a verificação continua impossible enquanto sqrt de base simbolica nao for normalizada/comparável.
 * Heurística DELIBERADAMENTE simples (denominador com Pow(var,2) + ao menos um simbolo estrangeiro):
 * diagnosticar forma generica demais é melhor que não diagnosticar, desde que o literal diga isso.
 */
struct QuadraticParameterMatch {
  Expression parameter;   // simbolo estrangeiro detectado; nulo quando nenhuma hipotese o menciona
  bool positive_flag = false;
};
std::optional<QuadraticParameterMatch> quadratic_reciprocal_with_parameter(
    const Expression& e, const Expression& var, const Assumptions& assumptions) {
  const auto reciprocal = split_reciprocal(e, &assumptions);
  Expression den;
  if (reciprocal) {
    den = reciprocal->denominator;
  } else if (e.type() == identity_of(AlgebraicNodeType::Pow)) {
    /* [FOLD-POW] Forma dobrada Pow(den, -1/2) (fold de Pow(Pow) em make_pow achatou
     * Pow(Pow(den, 1/2), -1) -> Pow(den, -1/2)): tratar como recíproca de sqrt(den),
     * restaurando a recusa tipada quadratic_rule_absent para 1/sqrt(a^2-x^2). */
    const auto power = ast_arg_at(e, 1).try_rational();
    const Rational minus_half{-1, 2};
    if (power && *power == minus_half) den = make_pow(ast_arg_at(e, 0), canon_rat_expr(Rational{1, 2}));
  }
  if (den.is_null()) return std::nullopt;

  /* coleta simbolos estrangeiros e detecta o termo quadratico na variavel */
  /* [DI-INTEG/BUG-D] UAF medido: a versao antiga empilhava `&arg` de `for (... : node.args())`, e
   * args() devolve std::vector POR VALOR (a mesma armadilha pinada em audit_polynomial_base_roots):
   * todo ponteiro Guardava para heap ja destruido no fim da iteracao. Sintomas observados na bateria:
   * veredicto de classificazione oscilando entre execucoes (quadratic_rule_absent vs none) e abort
   * intermitente std::length_error em vector::reserve. A varredura agora carrega Expressoes POR VALOR
   * num worklist proprio — sem ponteiros para temporarios. */
  std::vector<Expression> worklist;
  Expression foreign;
  unsigned degree = 0;
  bool quadratic_seen = false;
  worklist.push_back(den);
  while (!worklist.empty()) {
    const Expression node = std::move(worklist.back());
    worklist.pop_back();
    if (node.is_null()) continue;
    if (node.type() == identity_of(AtomicNodeType::Symbol)) {
      const bool is_var = var.type() == identity_of(AtomicNodeType::Symbol) &&
                          node.symbol_identity() == var.symbol_identity();
      /* [QUAD-PARAM] Medido com sonda: a versao anterior fazia 'continue' AQUI, antes de contar grau,
       * e o ramo Symbol que contava ficava inalcançável — degree saía 0 para x*x. O simbolo da
       * variavel conta grau 1 no proprio lugar; simbolo estrangeiro marca o parametro. */
      if (is_var) {
        degree += 1u;
      } else if (foreign.is_null()) {
        foreign = node;
      }
      continue;
    }
    /* GRAU em var vale por soma de exposientes: 'x*x' (Mul de dois simbolos iguais) é o mesmo grau 2
     * que 'pow(x,2)', e a saida canonica usa as duas formas — medido: 1/(x*x+a) nao era detectado pela
     * versao que exigia Pow(var,2) puro. Contar exposientes cobre ambas sem heurística textual. */
    if (node.type() == identity_of(AlgebraicNodeType::Pow)) {
      const auto power = ast_arg_at(node, 1).try_rational();
      const auto base = ast_arg_at(node, 0);
      const bool base_is_var = var.type() == identity_of(AtomicNodeType::Symbol) && base.type() == identity_of(AtomicNodeType::Symbol) &&
                               base.symbol_identity() == var.symbol_identity();
      if (base_is_var && power && power->is_integer() && power->numerator().fits_long_long()) {
        const long long n = power->numerator().to_long_long();
        if (n > 0) degree += static_cast<unsigned>(n);
      }
    }
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i)
      worklist.push_back(ast_arg_at(node, ast_arg_i));
  }
  quadratic_seen = (degree >= 2u);
  if (!quadratic_seen || foreign.is_null()) return std::nullopt;

  /* o parametro declarado pelo chamador: existe predicado sobre ESTE simbolo? E positivo? */
  bool mentioned = false;
  bool positive = false;
  for (const Assumption& as : assumptions.items()) {
    const Expression* cands[3] = {&as.subject, &as.lhs, &as.rhs};
    for (int k = 0; k < 3; k++) {
      const Expression* c = cands[k];
      if (c->is_null()) continue;
      if (c->type() == identity_of(AtomicNodeType::Symbol) && c->symbol_identity() == foreign.symbol_identity()) {
        mentioned = true;
        if (assumptions.has_positive(*c)) positive = true;
      }
    }
  }
  /* [QUAD-PARAM] Duas informacoes distintas: DETECTADO é o fato estrutural; has_param diz se o
   * chamador declarou algo sobre o parametro. Medido: devolver 'mentioned' aqui fazia a recusa sem
   * hipotese cair em None — exatamente o caso que mais precisa de nome. */
  return QuadraticParameterMatch{mentioned ? foreign : Expression(), positive};
}

/**
 * @details Classifica a recusa quando verific_primitive falhou: causa especifica para o caso conhecido, None para tudo que nao é esta face (mantendo o comportamento anterior intacto).
 * @return IntegrationRefusal produzido pela operação.
 */
IntegrationRefusal classify_primitive_failure(const Expression& e, const Expression& var,
                                              const Assumptions& assumptions) {
  const auto match = quadratic_reciprocal_with_parameter(e, var, assumptions);
  if (!match) return IntegrationRefusal::None;
  const Expression& parameter = match->parameter;
  const bool positive = match->positive_flag;
  if (parameter.is_null()) return IntegrationRefusal::QuadraticSignUndetermined;   /* sem hipotese */
  /* [DI-INTEG/BUG-C] Medido com probe: 'assume b != 0' caía em NegativeParameterBranch porque o teste
   * antigo era apenas !has_positive — nomeando um sinal NEGATIVO que ninguém declarou, contra a tabela
   * de ui/docs/grammar.md ('sinal negativo DECLARADO'). Só a declaração explícita < 0 ganha o nome
   * próprio; predicado que menciona o parâmetro sem determinar o sinal (nonzero etc.) deixa o sinal
   * INDETERMINADO — fato honesto e ação acionável idêntica ao caso sem declaração. */
  if (assumptions.has_negative(parameter))
    return IntegrationRefusal::NegativeParameterBranch;
  /* Hipótese POSITIVA DECLARADA: o que falta é regra proponente para este formato
   * (medido: o provador de radicais verifica essas formas), não verificação. */
  return positive ? IntegrationRefusal::QuadraticRuleAbsent
                  : IntegrationRefusal::QuadraticSignUndetermined;
}
/**
 * @details [DEF-REAL] Termos NÃO-NEGATIVOS para todo valor real da variável: quadrado par (pow(u,par)), produto de um coeficiente racional ≥0 com um quadrado par, ou u^(2k) escrito como MUL de fatores IGUAIS em quantidade par — forma que o parser guarda para x² (medido: mul(x,x)).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note Anything else -> false (ausência honesta: não provamos, e o caminho anterior permanece).
 */
bool term_is_nonnegative(const Expression& node, const Assumptions& assumptions) {
  if (node.is_null()) return false;
  if (assumptions.has_positive(node)) return false;   /* estritamente positivo é OUTRA classe */
  if (const auto rat = node.try_rational()) return !rat->is_negative();
  if (node.type() == identity_of(AlgebraicNodeType::Pow)) {
    const auto power = ast_arg_at(node, 1).try_rational();
    if (!power || !power->is_integer() || !power->numerator().fits_long_long()) return false;
    const long long n = power->numerator().to_long_long();
    return n > 0 && (n % 2) == 0;                    /* expoente par positivo: u^n >= 0 */
  }
  if (node.type() != identity_of(AlgebraicNodeType::Mul)) return false;    /* símbolo solto sem hipótese: ausência */
  std::vector<Expression> factors;
  canon_flatten(node, identity_of(AlgebraicNodeType::Mul), factors);
  Expression base;
  unsigned copies = 0;
  bool coefficient_ok = true;
  for (const auto& factor : factors) {
    if (const auto rat = factor.try_rational()) {
      if (rat->is_negative()) coefficient_ok = false;   /* negativo pode inverter o sinal */
      continue;
    }
    if (base.is_null()) {
      base = factor;
    } else if (!expr_equal(base, factor)) {
      return false;                                  /* fatores distintos: nao é quadrado */
    }
    copies++;
  }
  if (!coefficient_ok || base.is_null()) return false;
  return (copies % 2) == 0u;                        /* pares iguais = potência par >= 0 */
}

/**
 * @details [DEF-REAL] O denominador NUNCA se anula em ℝ sob as hipóteses do chamador? Prova elementar para somas: cada termo é não-negativo E ao menos um é estritamente positivo por HIPÓTESE declarada ⇒ soma estritamente positiva ⇒ sem zero real ⇒ integrando contínuo em toda reta, inclusive na faixa.
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note Com isso a FTC vale inteira e o valor deixa de ser "substituição formal": passa a forma fechada condicional às hipóteses PUBLICADAS (conditions carrega o que foi assumido — nada de premissa invisível).
 * Fora desta família a função devolve false e o comportamento anterior permanece intacto.
 */
bool denominator_positive_add_under(const Expression& den, const Expression& var,
                                const Assumptions& assumptions) {
  (void)var;   /* prova identiana em todos os átomos: nenhuma hipótese sobre a variável é usada */
  if (den.is_null()) return false;
  if (den.type() != identity_of(AlgebraicNodeType::Add)) {
    /* termo único: precisa ser estritamente positivo por hipótese direta */
    return assumptions.has_positive(den);
  }
  bool saw_strictly_positive = false;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(den); ++ast_arg_i) {
    const Expression term = ast_arg_at(den, ast_arg_i);
    if (!term.is_null() && assumptions.has_positive(term)) {
      saw_strictly_positive = true;
      continue;
    }
    if (!term_is_nonnegative(term, assumptions)) return false;   /* qualquer termo com sinal incerto */
  }
  return saw_strictly_positive;
}

/**
 * @details Recíproco do integrando: devolve o denominador quando a forma é recíproca simples.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<Expression> reciprocal_denominator_of(const Expression& e,
                                                   const Assumptions& assumptions) {
  const auto reciprocal = split_reciprocal(e, &assumptions);
  if (!reciprocal) return std::nullopt;
  return reciprocal->denominator;
}

/**
 * @details [DI-INTEG/E] Owner ruling: "em caso de duvida, veja como o Mathematica resolve".
 * @return Expression produzido pela operação.
 * @note WL fecha as integrais que aqui recusavam porque as bordas dejavam logs de argumentos NEGATIVOS (medido: Integrate[1/(x-2),{x,0,1}] = -Log[2]; Integrate[x/(x^2-4),{x,0,1}] = -(1/2)Log[4/3]; …): usa o antiderivante real ln|g|. Este helper reescreve cada log(de CONSTANTE RACIONAL negativa) como log(|constante|) — dobra racional exata, nada de estimativa. LICANÇÁVEL apenas onde a FTC é soundness-safe: chamador exige integrando RECÍPROCO REAL (split_reciprocal) + ausência de símbolo livre + gate de polos já pasado (nenhum zero da base no fechado ⇒ integrando contínuo ali ⇒ F e a primitiva ln|·|-based diferem por constante local, e a diferença F(b)-F(a) é invariante).
 * Fail-closed: o resultado continua submetido a is_closed_form; qualquer log restante fora do
 * domínio mantém a recusa nomeada anterior. Nós Fn NÃO-Log com filhos alterados voltam INTACTOS
 * (rebuild genérico não carrega identidade de função) — ausência antes de afirmação.
 */
struct AbsWrappedLogResult {
  Expression value;
  bool changed = false;
};
AbsWrappedLogResult abs_wrapped_log_args(const Expression& node) {
  if (node.is_null()) return {node, false};
  if (ast_arg_count(node) == 0) return {node, false};
  std::vector<Expression> new_args;
  new_args.reserve(ast_arg_count(node));
  bool child_changed = false;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
    AbsWrappedLogResult child = abs_wrapped_log_args(ast_arg_at(node, ast_arg_i));
    child_changed = child_changed || child.changed;
    new_args.push_back(std::move(child.value));
  }
  if (node.type() == identity_of(FunctionalNodeType::Fn) && node.fn_kind() == FnKind::Log && new_args.size() == 1u) {
    if (const auto folded_arg = fold_exact(new_args[0]).try_rational()) {
      if (folded_arg->is_negative()) {
        /* (-1)·(negativo) dobra em racional positivo EXATO pela camada canônica compartilhada. */
        const Expression flipped = fold_exact(make_mul({number(-1), new_args[0]}));
        return {make_fn(FnKind::Log, {flipped}), true};
      }
    }
    return {node, child_changed};
  }
  if (!child_changed) return {node, false};
  if (node.type() == identity_of(FunctionalNodeType::Fn))
    return {node, child_changed};  // identidade de função fora do alcance deste rebuild: intacta
  return {rebuild(node.type(), new_args), child_changed};
}

}  // namespace

/**
 * @details [DEFNAMED] Literal unico por causa: quem formata presentation consome desta funcao, entao nao existe segundo vocabulario para o mesmo fato (norma da matriz normativa: familia Calculus usa canal TIPADO, e o literal mora aqui).
 * @return Literal diagnóstico estável correspondente.
 */
const char* integration_refusal_name(IntegrationRefusal cause) {
  switch (cause) {
    case IntegrationRefusal::None: return "none";
    case IntegrationRefusal::SymbolicBounds: return "symbolic_bounds_not_rational";
    case IntegrationRefusal::NoVerifiedPrimitive: return "no_verified_primitive";
    case IntegrationRefusal::PolePlacementInconclusive: return "pole_placement_inconclusive";
    /* [DEFNAMED/TAMANHO] O canal de qualifier da interface tem SYM_UI_MAX_QUAL bytes; o literal
 * mais longo medido antes era "closed_form_not_certified_over_reals" (36) e chegava TRUNCADO
 * como "<closed_form_not_certified_over_>" na tela do dono. Nome curto e fiel: o dominio real
 * nao certificado ja esta descrito no enum e nos docs. */
    case IntegrationRefusal::ClosedFormNotCertified: return "closed_form_not_certified";
    case IntegrationRefusal::FormalSubstitutionUnverified: return "formal_substitution";
    /* [QUAD-PARAM] Literais dentro do teto do canal de presentation (SYM_UI_MAX_QUAL = 32 bytes):
     * medido antes, um literal mais longo chegava TRUNCADO na tela do usuario. */
    case IntegrationRefusal::QuadraticSignUndetermined: return "quadratic_sign_undetermined";
    case IntegrationRefusal::NegativeParameterBranch: return "negative_parameter_branch";
    case IntegrationRefusal::QuadraticRuleAbsent: return "quadratic_rule_absent";
    /* [SPRINT-0/DEF-2] Nome curto e fiel: o candidato histórico do audit
     * ("iterated_range_dependency_invalid", 33 bytes) TRUNCARIA no canal de presentation
     * (SYM_UI_MAX_QUAL = 32) — mesma disciplina registrada em ClosedFormNotCertified acima. */
    case IntegrationRefusal::IterRangeInverted: return "iter_range_inverted";
    /* [SPRINT-2/L1] 'duplicate_range_variable' mediu 24 bytes ≤ SYM_UI_MAX_QUAL (32): cabe no
     * canal de presentation sem truncamento (mesma disciplina do nome curto acima). */
    case IntegrationRefusal::DuplicateRangeVariable: return "duplicate_range_variable";
  }
  return "unclassified_definite_refusal"; /* fora de faixa: nome honesto, nunca string nula */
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

namespace {
/// Núcleo de integrate(): primitiva verificada pelo oráculo, com recusa nomeada e condições de polo.
IntegrationResult integrate_impl(const Expression& expression, const Expression& variable,
                            const Assumptions& assumptions, const IntegrateOptions& options) {
  if (expression.is_null() || variable.is_null()) {
    IntegrationResult refused;
    refused.failure = FailureKind::InvalidArgument;
    return refused;
  }
  const IntegRun run{options, assumptions, PrimitiveAttemptDiag{}};
  const auto outcome = verified_primitive_outcome(expression, variable, run);
  if (!outcome.value) {
    /* [QUAD-PARAM] Recusa generica ganha causa quando o formato é conhecido: denominador quadratico
     * com parametro livre. Sem isto o usuario via só 'operacao nao suportada' sem saber o que falta. */
    IntegrationRefusal why0 = classify_primitive_failure(expression, variable, run.assumptions);
    /* [DEFNAMED-INT/D1 — caso colado pelo dono no REPL] Regra da casa: TODA recusa carrega o
     * literal canônico append-only da matriz de motivos; apresentação publica o literal do canal
     * tipado, nunca texto próprio. Medido antes: esta face devolvia refusal=None para TUDO que não
     * fosse a família quadrática-paramétrica e o adapter (symmath_adapter.cpp integrate_one) só
     * publicava qualifier quando refusal != None — 'intg(1.0/(tan(x)),x)' chegou à tela do dono como
     * 'recusado: operacao nao suportada' CRUA, indistinguível das demais ausências. Fallback:
     * recusa imediata sem primitiva verificada pelo oráculo É exatamente NoVerifiedPrimitive (valor
     * EXISTENTE do enum — zero churn na tabela append-only; literal já canônico "no_verified_
     * primitive", ponto único em integration_refusal_name). Classificações específicas vigentes
     * (família QUAD-PARAM etc.) preservam byte-idêntico o seu literal. */
    if (why0 == IntegrationRefusal::None) why0 = IntegrationRefusal::NoVerifiedPrimitive;
    return missing(outcome.failure, why0);  // §15: BudgetExhausted/NotProven fluem do outcome
  }
  IntegrationResult result = resolved(*outcome.value, run);
  // F4 (§BUG): raízes racionais dos denominadores viram hipóteses
  // nonzero(x − raiz) publicáveis pelas Assumptions EXISTENTES — needs_conditions() observa o
  // canal hoje; propagação downstream plena segue GAP documentado no relatório da missão.
  const auto poles = calc_integ::pole_conditions(expression, variable);
  if (poles) result.conditions = *poles;
  return result;
}
}  // namespace

IntegrationResult integrate(const Expression& expression, const Expression& variable,
                            const Assumptions& assumptions, const IntegrateOptions& options) {
  return publish_conditions(integrate_impl(expression, variable, assumptions, options));
}

namespace {

/**
 * @details [DEC-34 / SHC-GAP-A] Paridade com a rota DEF-EVAL da FTC finita: quando F(+∞) ou F(borda) não dobram em Racional, o valor da cauda é fundido como estrutura EXATA por fold_exact sob is_closed_form — mesma base de confiança da FTC (oráculo de derivação já verificado a montante; os gates desta função permanecem na mesma ordem).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Racionais seguem a aritmética ℚ existente SEM alteração alguma (sequência byte-idêntica; corpus PRE-vs-POST medido).
 */
std::optional<Expression> tail_minus_edge(const Expression& tail_value,
                                          const Expression& edge_value) {
  const auto tv = tail_value.try_rational();
  const auto ev = edge_value.try_rational();
  if (tv && ev)
    return canon_rat_expr(canon_rat_add(*tv, canon_rat_neg(*ev)));   // caminho racional: inalterado
  const Expression folded =
      fold_exact(make_add({tail_value, make_mul({number(-1), edge_value})}));
  if (calc_detail::is_closed_form(folded)) return folded;            // bem-definido em ℝ
  return std::nullopt;                                               // fora do DomínioReal: ausência
}

}  // namespace

namespace {

// [L-DEC-FUT-05] PV slice for a SINGLE catalog face of ODD pole order (1, or >= 3 capped at 255;
// raised 31 -> 127 -> 255, with the runtime budget guard in
// pv_transcendental_product below bounding the product-recursion work)
// with affine-rational argument u = a*x+b (a != 0), optionally times a rational scale.
// Laurent proof (generalised): each face is an ODD function of t = u-c at every lattice pole
// (tan(c+t)=-cot t; sec(c+t)=-csc t; csc/cot analogously), so an odd power is odd in t and
// its Laurent expansion contains only odd powers of 1/t. Under symmetric exclusion every
// singular term cancels, and the antiderivative built below (reduction recurrences, log|.| base)
// is EVEN in t at the pole, hence F(c-eps)-F(c+eps)=0 and PV = (scale/a)*(F(hi)-F(lo)).
// Order 1: F = -log|cos u| / log|(1+sin u)/cos u| / log|(1-cos u)/sin u| / log|sin u|
// (d/du of each is the face). Orders >= 3 use the recurrences
//   tan:  I_n = tan^(n-1)/(n-1) - I_(n-2)                 (tan^(n-2)*(sec^2-1))
//   sec:  J_n = sec^(n-2)*tan/(n-1) + (n-2)/(n-1)*J_(n-2)
//   csc:  K_n = -csc^(n-2)*cot/(n-1) + (n-2)/(n-1)*K_(n-2)
//   cot:  L_n = -cot^(n-1)/(n-1) - L_(n-2)                (cot^(n-2)*(csc^2-1))
// with the order-1 bases above; unrolling by 2 preserves oddness/evenness at every step.
// Even orders / non-affine arguments stay outside (EvenOrderPole or the named refusal,
// handled by the caller). Products of >= 2 faces sharing the same affine argument
// are handled by pv_transcendental_product below (net sin^p*cos^q reduction via the
// Pythagorean identities, then the same reduction recurrences). Endpoint poles on the
// {k*pi} lattice (argument 0 at a rational bound; the {pi/2+k*pi} lattice never meets Q)
// are one-sided divergences: EdgePole -> Divergent, never a PV.
struct PvTransOutcome { enum class Kind { Unsupported, EdgePole, Value } kind; Expression value; };

enum class PvTransFaceKind { Tan, Sec, Csc, Cot };
struct ParsedPvFace { PvTransFaceKind kind = PvTransFaceKind::Tan; long long order = 1; };
// Documented cap for every PV face/product exponent (single faces and the
// net sin^p*cos^q exponents of pv_transcendental_product, and the matching
// parity gate in integ_detail.cpp). Above it the PV slice declines with the
// named NotSupported refusal; even orders below the cap still publish the
// true Divergent verdict, and non-affine arguments keep their named refusal.
constexpr long long kMaxPvTransOrder = 255;
// Intermediate sin^p*cos^q exponents in the product recursion never exceed
// the sum of the two input exponents (each step lowers one exponent by 2
// and raises the other by at most 2), so |pp|,|qq| <= 2*255 bounds every
// reachable state; beyond that the state is unreachable and refused.
constexpr long long kPvTransExponentBound = 2 * kMaxPvTransOrder;
// Runtime budget guard for pv_transcendental_product: maximum number of
// DISTINCT (pp,qq) expansions per endpoint evaluation. Memoisation makes
// the distinct-state count polynomial (~(cap/2)^2), so this budget only
// refuses pathological expansions instead of ever running unbounded; an
// exhausted budget returns nullopt -> Unsupported -> named NotSupported
// refusal, never a value built from a truncated recursion.
constexpr long long kPvTransCallBudget = 32768;
// Cumulative work budget (Expression node visits) per endpoint evaluation.
// Distinct-state memoisation alone does not bound the SIZE of the built
// antiderivative: a state combines two subexpressions, so sizes can double
// per recursion level (e.g. sin^33*cos^-33). This budget makes such
// expansions refuse (Unsupported) after bounded work instead of growing
// without bound; linear-recursion products (tan/sec/csc powers and
// order-33 both-lattice products) stay far below it.
constexpr long long kPvTransWorkBudget = 131072;
// Per-state size limit, checked BEFORE combining two subexpressions: a
// combination whose inputs already exceed this is refused without running
// fold_exact on it (fold_exact cost is superlinear in term count, so
// bounding the cumulative work alone still lets one huge combination
// dominate the runtime).
constexpr long long kPvTransMaxStateNodes = 16384;

// [L-DEC-FUT-05 residual] Product of >= 2 faces: tan^a*sec^b (a+b odd),
// cot^a*csc^b, or a sin/cos power pair, all sharing one affine argument
// u = slope*x + shift. Returns nullopt when the expression is not a Mul of
// >= 2 trig faces plus a rational scale (caller falls through to the
// single-face logic); otherwise decides Value / EdgePole / Unsupported.
// >2 faces are reduced by factoring EVERY face into sin^p*cos^q
// (tan^e -> (e,-e), sec/cos^e -> (0,e), sin^e -> (e,0)) and summing the net
// exponents -- exactly the two-face reduction, applied to the net (p,q)
// instead of a pair -- then sin^2 = 1-cos^2 / cos^2 = 1-sin^2 steps lower
// the exponents until a single-face (sec/csc) recurrence, a sin*cos^q or
// cos*sin^p closed form, or an entire sin^p/cos^q recurrence applies.
// Publishing happens only when every face parses, shares the argument, the
// net exponents are within cap and odd on every hitting lattice, and the
// reduction closes at both endpoints; any miss is Unsupported (named
// refusal upstream), never a partial value. Single-lattice products: p>=0, q<0 with -q odd (cos poles)
// or p<0, q>=0 with -p odd (sin poles). Both-lattice products [L-DEC-FUT-05
// residual]: p<0 and q<0 with BOTH -p and -q odd, via sin^2+cos^2=1 lifting
// (p,q)->(p+2,q)+(p,q+2) until a mixed or single-face case; the base (-1,-1)
// is log|tan u| (csc*sec). An even exponent on either lattice is refused here
// (its pole order is even there; the parity gate decides Divergent vs refusal
// depending on whether that lattice is hit). Sums and non-affine arguments
// stay outside. The antiderivative
// F(u) is odd-in-t at the pole in every step, so F is even in t and the PV is
// (scale/slope)*(F(hi)-F(lo)) exactly as for a single face.
// Forward declaration: the p == -q collapse below delegates to the
// single-face machinery defined after this function.
PvTransOutcome pv_transcendental_odd_order(const Expression& expression, const Expression& var,
                                            const Rational& lower, const Rational& upper);
std::optional<PvTransOutcome> pv_transcendental_product(const Expression& expression,
                                                        const Expression& var,
                                                        const Rational& lower,
                                                        const Rational& upper) {
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  struct ProductFace { long long p = 0; long long q = 0; Expression arg; };
  Rational scale{1};
  std::vector<ProductFace> faces;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) {
      scale = canon_rat_mul(scale, *literal);
      continue;
    }
    ProductFace face;
    bool parsed = false;
    const auto parse_pow = [&](const Expression& base, const Expression& exponent_expr) {
      const auto exponent = exponent_expr.try_rational();
      if (!exponent || !exponent->is_integer() || exponent->is_zero() ||
          !exponent->numerator().fits_long_long()) return;
      const long long e = exponent->numerator().to_long_long();
      if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return;
      face.arg = ast_arg_at(base, 0);
      switch (base.fn_kind()) {
        case FnKind::Tan: face.p = e; face.q = -e; break;
        case FnKind::Cos: face.p = 0; face.q = e; break;
        case FnKind::Sin: face.p = e; face.q = 0; break;
        default: return;
      }
      parsed = true;
    };
    if (factor.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(factor) == 1) {
      face.arg = ast_arg_at(factor, 0);
      switch (factor.fn_kind()) {
        case FnKind::Tan: face.p = 1; face.q = -1; parsed = true; break;
        case FnKind::Cos: face.p = 0; face.q = 1; parsed = true; break;
        case FnKind::Sin: face.p = 1; face.q = 0; parsed = true; break;
        default: break;
      }
    } else if (factor.type() == identity_of(AlgebraicNodeType::Pow) &&
               ast_arg_count(factor) == 2) {
      const Expression base = ast_arg_at(factor, 0);
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1)
        parse_pow(base, ast_arg_at(factor, 1));
    }
    if (!parsed) return std::nullopt;
    faces.push_back(face);
  }
  if (faces.size() < 2u) return std::nullopt;
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return unsupported;
  long long p = 0;
  long long q = 0;
  for (const ProductFace& face : faces) { p += face.p; q += face.q; }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return unsupported;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return unsupported;
  const Expression arg = faces[0].arg;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 2u) return unsupported;
  const Rational slope = (*dense)[1];
  const Rational shift = (*dense)[0];
  if (slope.is_zero()) return unsupported;
  const Rational arg_lo = canon_rat_add(canon_rat_mul(slope, lower), shift);
  const Rational arg_hi = canon_rat_add(canon_rat_mul(slope, upper), shift);
  if ((sin_lattice || both_lattice) && (arg_lo.is_zero() || arg_hi.is_zero()))
    return PvTransOutcome{PvTransOutcome::Kind::EdgePole, Expression()};
  // Closed-form collapse: sin^p * cos^-p == tan^p and cos^p * sin^-p == tan^-p
  // (= cot^p) when p == -q. The generic sin^p*cos^q lifting below doubles the
  // antiderivative size per step, so sin^33*cos^-33 hit the work budget
  // instead of publishing; rewriting to the single tan/cot face (odd order,
  // affine argument already validated, edge check above preserved) avoids
  // the explosion entirely. The rewritten expression is a bare Pow (or a
  // rational-scaled Mul of one Pow), so pv_transcendental_odd_order falls
  // through to the single-face recurrences and cannot recurse back here.
  if (p == -q) {
    const Expression rewritten_pow = make_pow(make_fn(FnKind::Tan, {arg}), number(p));
    const Expression rewritten = scale == Rational{1}
        ? rewritten_pow
        : make_mul({canon_rat_expr(scale), rewritten_pow});
    return pv_transcendental_odd_order(rewritten, var, lower, upper);
  }
  const auto fn_at = [&](FnKind kind, const Rational& at) { return make_fn(kind, {canon_rat_expr(at)}); };
  const auto pow_at = [&](FnKind kind, long long exp, const Rational& at) {
    return make_pow(fn_at(kind, at), number(exp));
  };
  const auto log_abs = [](const Expression& e) {
    if (const auto v = e.try_rational(); v && *v == Rational{1}) return number(0);
    return make_fn(FnKind::Log, {make_fn(FnKind::Abs, {e})});
  };
  const auto body_at = [&](bool is_sec, const Rational& at) -> Expression {
    if (at.is_zero() && is_sec) return number(1);
    Expression raw;
    if (is_sec)
      raw = make_mul({make_add({number(1), fn_at(FnKind::Sin, at)}),
                      make_pow(fn_at(FnKind::Cos, at), number(-1))});
    else
      raw = make_mul({make_add({number(1), make_mul({number(-1), fn_at(FnKind::Cos, at)})}),
                      make_pow(fn_at(FnKind::Sin, at), number(-1))});
    return fold_exact(raw);
  };
  const auto single_face_f = [&](bool is_sec, long long order, const Rational& at) -> std::optional<Expression> {
    std::vector<Expression> terms;
    const auto add_coeff_term = [&](const Rational& coeff, const Expression& factor) {
      if (coeff == Rational{1}) terms.push_back(factor);
      else if (coeff == Rational{-1}) terms.push_back(make_mul({number(-1), factor}));
      else terms.push_back(make_mul({canon_rat_expr(coeff), factor}));
    };
    Rational ratio{1};
    for (long long m = order; m >= 3; m -= 2) {
      const auto coeff = canon_rat_div(ratio, Rational{m - 1});
      if (!coeff) return std::nullopt;
      if (is_sec)
        add_coeff_term(*coeff, make_mul({pow_at(FnKind::Cos, -(m - 2), at), fn_at(FnKind::Tan, at)}));
      else
        add_coeff_term(canon_rat_neg(*coeff),
                       make_mul({pow_at(FnKind::Sin, -(m - 2), at), pow_at(FnKind::Tan, -1, at)}));
      const auto next = canon_rat_div(canon_rat_mul(ratio, Rational{m - 2}), Rational{m - 1});
      if (!next) return std::nullopt;
      ratio = *next;
    }
    add_coeff_term(ratio, log_abs(body_at(is_sec, at)));
    const Expression folded = fold_exact(terms.size() == 1u ? terms[0] : make_add(terms));
    return folded.is_null() ? std::nullopt : std::optional<Expression>{folded};
  };
  // --- Linear reduction for single-lattice sin^p*cos^q (p,q>0) ---
  // [L-DEC-FUT-05 residual] The branching f_at recursion below doubles
  // the antiderivative size per step for pp>=2, qq<0 (sin^33*cos^-31 hit
  // the work budget). Instead, reduce by 2 in ONE exponent, linearly:
  //   d/du[sin^(m-1) cos^(q+1)] = (m-1) sin^(m-2) cos^(q+2) - (q+1) sin^m cos^q
  // and cos^2 = 1 - sin^2 gives, with q_signed = -q_abs,
  //   I(m,q) = [(m-1) I(m-2,q) - sin^(m-1) cos^(q+1)] / (m+q)   (m+q != 0)
  //   I(p,q) = [(q-1) I(p,q-2) + sin^(p+1) cos^(q-1)] / (p+q)   (p+q != 0, symmetric)
  // Each step adds ONE boundary term and scales the previous F, so F grows
  // linearly in the exponent. The denominator vanishes exactly at the
  // tan/cot single-face case (m == -q, resp. q == -p), which is delegated
  // to the tan/cot recurrences; the chain resumes from there. Bases are
  // the single faces sec/csc and the m=1 / q=1 closed forms below.
  const auto scale_expr = [](const Rational& coeff, const Expression& factor) -> Expression {
    if (coeff == Rational{1}) return factor;
    if (coeff == Rational{-1}) return make_mul({number(-1), factor});
    return make_mul({canon_rat_expr(coeff), factor});
  };
  // Distribute scaling over an Add so fold_exact can combine like terms
  // (make_mul(-1, Add) alone is not distributed by fold_exact).
  const auto scale_distributed = [&](const Rational& coeff, const Expression& expr) -> Expression {
    if (expr.type() != identity_of(AlgebraicNodeType::Add)) return scale_expr(coeff, expr);
    std::vector<Expression> scaled;
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
      scaled.push_back(scale_expr(coeff, ast_arg_at(expr, i)));
    return scaled.size() == 1u ? scaled[0] : make_add(scaled);
  };
  const auto pow_factor = [&](FnKind kind, long long exp, const Rational& at) -> Expression {
    if (exp == 0) return number(1);
    return pow_at(kind, exp, at);
  };
  const auto tan_f = [&](long long order, const Rational& at) -> std::optional<Expression> {
    if (at.is_zero()) return std::optional<Expression>{number(0)};  // F_tan(0)=0 (cos 0 = 1)
    std::vector<Expression> terms;
    const auto add_coeff_term = [&](const Rational& coeff, const Expression& factor) {
      if (coeff == Rational{1}) terms.push_back(factor);
      else if (coeff == Rational{-1}) terms.push_back(make_mul({number(-1), factor}));
      else terms.push_back(make_mul({canon_rat_expr(coeff), factor}));
    };
    for (long long m = order; m >= 3; m -= 2) {
      const bool first = ((order - m) / 2) % 2 == 0;
      add_coeff_term(Rational{first ? 1LL : -1LL, m - 1}, pow_at(FnKind::Tan, m - 1, at));
    }
    add_coeff_term(Rational{((order - 1) / 2) % 2 == 1 ? 1LL : -1LL, 1LL},
                   log_abs(fn_at(FnKind::Cos, at)));
    const Expression f = fold_exact(terms.size() == 1u ? terms[0] : make_add(terms));
    return f.is_null() ? std::nullopt : std::optional<Expression>{f};
  };
  const auto cot_f = [&](long long order, const Rational& at) -> std::optional<Expression> {
    std::vector<Expression> terms;
    const auto add_coeff_term = [&](const Rational& coeff, const Expression& factor) {
      if (coeff == Rational{1}) terms.push_back(factor);
      else if (coeff == Rational{-1}) terms.push_back(make_mul({number(-1), factor}));
      else terms.push_back(make_mul({canon_rat_expr(coeff), factor}));
    };
    for (long long m = order; m >= 3; m -= 2) {
      const bool first = ((order - m) / 2) % 2 == 0;
      add_coeff_term(Rational{first ? -1LL : 1LL, m - 1}, pow_at(FnKind::Tan, -(m - 1), at));
    }
    add_coeff_term(Rational{((order - 1) / 2) % 2 == 0 ? 1LL : -1LL, 1LL},
                   log_abs(fn_at(FnKind::Sin, at)));
    const Expression f = fold_exact(terms.size() == 1u ? terms[0] : make_add(terms));
    return f.is_null() ? std::nullopt : std::optional<Expression>{f};
  };
  const auto lattice_f = [&](long long pp, long long qq, const Rational& at)
      -> std::optional<Expression> {
    if (pp >= 0 && qq < 0 && ((-qq) % 2 != 0)) {  // sin^p * cos^-q, q odd
      const long long base = pp % 2;
      std::optional<Expression> current;
      if (base == -qq) {
        current = tan_f(base, at);  // sin*cos^-1 = tan (only when -qq == 1)
      } else if (base == 0) {
        current = single_face_f(true, -qq, at);
      } else {
        const auto coeff = canon_rat_div(Rational{-1}, Rational{qq + 1});
        if (!coeff) return std::nullopt;
        current = scale_expr(*coeff, pow_factor(FnKind::Cos, qq + 1, at));
      }
      if (!current) return std::nullopt;
      for (long long m = base + 2; m <= pp; m += 2) {
        if (m == -qq) {
          current = tan_f(m, at);
          if (!current) return std::nullopt;
          continue;
        }
        const long long denom = m + qq;  // m - q_abs, non-zero here
        const auto coeff_prev = canon_rat_div(Rational{m - 1}, Rational{denom});
        const auto coeff_bound = canon_rat_div(Rational{-1}, Rational{denom});
        if (!coeff_prev || !coeff_bound) return std::nullopt;
        // Boundary sin^(m-1) cos^(qq+1). When denom == -1 this is
        // sec*tan (same factor order as single_face_f) so fold_exact
        // combines it with the sec*tan term of the sec^q base, e.g.
        // tan^2*sec -> (1/2)sec*tan - (1/2)log|...|; other denoms keep
        // the sin/cos form (cos*tan would not fold back to sin).
        const Expression boundary =
            denom == -1
                ? make_mul({pow_factor(FnKind::Cos, denom, at), pow_factor(FnKind::Tan, m - 1, at)})
                : make_mul({pow_factor(FnKind::Sin, m - 1, at), pow_factor(FnKind::Cos, qq + 1, at)});
        const Expression next = fold_exact(make_add({scale_distributed(*coeff_prev, *current),
                                                     scale_distributed(*coeff_bound, boundary)}));
        if (next.is_null()) return std::nullopt;
        current = next;
      }
      return current;
    }
    if (pp < 0 && qq >= 0 && ((-pp) % 2 != 0)) {  // cos^q * sin^-p, -p odd
      const long long base = qq % 2;
      std::optional<Expression> current;
      if (base == -pp) {
        current = cot_f(base, at);  // cos*sin^-1 = cot (only when -pp == 1)
      } else if (base == 0) {
        current = single_face_f(false, -pp, at);
      } else {
        const auto coeff = canon_rat_div(Rational{1}, Rational{pp + 1});
        if (!coeff) return std::nullopt;
        current = scale_expr(*coeff, pow_factor(FnKind::Sin, pp + 1, at));
      }
      if (!current) return std::nullopt;
      for (long long n = base + 2; n <= qq; n += 2) {
        if (n == -pp) {
          current = cot_f(n, at);
          if (!current) return std::nullopt;
          continue;
        }
        const long long denom = pp + n;  // n - (-pp), non-zero here
        const auto coeff_prev = canon_rat_div(Rational{n - 1}, Rational{denom});
        const auto coeff_bound = canon_rat_div(Rational{1}, Rational{denom});
        if (!coeff_prev || !coeff_bound) return std::nullopt;
        const Expression boundary = make_mul({pow_factor(FnKind::Sin, pp + 1, at),
                                              pow_factor(FnKind::Cos, n - 1, at)});
        const Expression next = fold_exact(make_add({scale_distributed(*coeff_prev, *current),
                                                     scale_distributed(*coeff_bound, boundary)}));
        if (next.is_null()) return std::nullopt;
        current = next;
      }
      return current;
    }
    return std::nullopt;
  };
  // Memoisation + runtime budget guard (see kPvTransCallBudget): the
  // memo is keyed only by (pp,qq) and reset by the f_at_endpoint wrapper
  // before each endpoint (the endpoint value `at` is fixed per evaluation);
  // the budget counts distinct expansions per endpoint and exhaustion
  // fails the whole evaluation (Unsupported).
  std::map<std::pair<long long, long long>, std::optional<Expression>> f_memo;
  long long f_budget = kPvTransCallBudget;
  long long f_work = 0;
  bool f_exhausted = false;
  std::function<std::optional<Expression>(long long, long long, const Rational&)> f_at;
  f_at = [&](long long pp, long long qq, const Rational& at) -> std::optional<Expression> {
    if (f_exhausted) return std::nullopt;
    const auto memo_key = std::make_pair(pp, qq);
    if (const auto hit = f_memo.find(memo_key); hit != f_memo.end()) return hit->second;
    if (--f_budget < 0) { f_exhausted = true; return std::nullopt; }
    const auto compute = [&]() -> std::optional<Expression> {
    if (pp < -kPvTransExponentBound || pp > kPvTransExponentBound ||
        qq < -kPvTransExponentBound || qq > kPvTransExponentBound)
      return std::nullopt;
    const auto subtract = [&](const Expression& a, const Expression& b) -> std::optional<Expression> {
      if (a.is_null() || b.is_null()) return std::nullopt;
      if (static_cast<long long>(count_nodes(a)) + static_cast<long long>(count_nodes(b)) >
          kPvTransMaxStateNodes)
        return std::nullopt;
      const Expression combined = fold_exact(make_add({a, make_mul({number(-1), b})}));
      return combined.is_null() ? std::nullopt : std::optional<Expression>{combined};
    };
    const auto scaled_pow = [&](const Rational& coeff, const Expression& factor) -> Expression {
      if (coeff == Rational{1}) return factor;
      if (coeff == Rational{-1}) return make_mul({number(-1), factor});
      return make_mul({canon_rat_expr(coeff), factor});
    };
    if (pp == 0 && qq < 0) {
      return single_face_f(true, -qq, at);
    }
    if (qq == 0 && pp < 0) {
      return single_face_f(false, -pp, at);
    }
    if (pp == 1 && qq == -1) return make_mul({number(-1), log_abs(fn_at(FnKind::Cos, at))});
    if (qq == 1 && pp == -1) return log_abs(fn_at(FnKind::Sin, at));
    if (pp == 1 && qq < 0) {
      const auto coeff = canon_rat_div(Rational{-1}, Rational{qq + 1});
      return coeff ? std::optional<Expression>{scaled_pow(*coeff, pow_at(FnKind::Cos, qq + 1, at))}
                   : std::nullopt;
    }
    if (qq == 1 && pp < 0) {
      const auto coeff = canon_rat_div(Rational{1}, Rational{pp + 1});
      return coeff ? std::optional<Expression>{scaled_pow(*coeff, pow_at(FnKind::Sin, pp + 1, at))}
                   : std::nullopt;
    }
    if (pp < 0 && qq < 0) {
      // Both-lattice: odd order on each lattice only. Lift by sin^2+cos^2=1:
      // sin^pp*cos^qq = sin^(pp+2)*cos^qq + sin^pp*cos^(qq+2); each branch
      // raises one exponent by 2, so recursion reaches the mixed cases or
      // the (-1,-1) base. Even exponent on either lattice: no PV there.
      if ((-pp) % 2 == 0 || (-qq) % 2 == 0) return std::nullopt;
      if (pp == -1 && qq == -1) return log_abs(fn_at(FnKind::Tan, at));
      const auto first = f_at(pp + 2, qq, at);
      const auto second = f_at(pp, qq + 2, at);
      if (!first || !second) return std::nullopt;
      if (static_cast<long long>(count_nodes(*first)) + static_cast<long long>(count_nodes(*second)) >
          kPvTransMaxStateNodes)
        return std::nullopt;
      const Expression combined = fold_exact(make_add({*first, *second}));
      return combined.is_null() ? std::nullopt : std::optional<Expression>{combined};
    }
    if (pp >= 0 && qq < 0 && pp >= 2) {
      const auto first = f_at(pp - 2, qq, at);
      const auto second = f_at(pp - 2, qq + 2, at);
      return first && second ? subtract(*first, *second) : std::nullopt;
    }
    if (pp < 0 && qq >= 0 && qq >= 2) {
      const auto first = f_at(pp, qq - 2, at);
      const auto second = f_at(pp + 2, qq - 2, at);
      return first && second ? subtract(*first, *second) : std::nullopt;
    }
    if (pp >= 0 && qq >= 0) {
      if (qq >= 2) {
        const auto first = f_at(pp, qq - 2, at);
        const auto second = f_at(pp + 2, qq - 2, at);
        return first && second ? subtract(*first, *second) : std::nullopt;
      }
      if (qq == 1) {
        const auto coeff = canon_rat_div(Rational{1}, Rational{pp + 1});
        return coeff ? std::optional<Expression>{scaled_pow(*coeff, pow_at(FnKind::Sin, pp + 1, at))}
                     : std::nullopt;
      }
      if (qq == 0) {
        if (pp == 0) return canon_rat_expr(at);
        if (pp == 1) return make_mul({number(-1), fn_at(FnKind::Cos, at)});
        const auto rest = f_at(pp - 2, 0, at);
        if (!rest) return std::nullopt;
        const auto first_coeff = canon_rat_div(Rational{-1}, Rational{pp});
        const auto second_coeff = canon_rat_div(Rational{pp - 1}, Rational{pp});
        if (!first_coeff || !second_coeff) return std::nullopt;
        const Expression combined = fold_exact(make_add({
            scaled_pow(*first_coeff, make_mul({fn_at(FnKind::Cos, at), pow_at(FnKind::Sin, pp - 1, at)})),
            scaled_pow(*second_coeff, *rest)}));
        return combined.is_null() ? std::nullopt : std::optional<Expression>{combined};
      }
    }
    return std::nullopt;
    }();
    if (compute) {
      f_work += static_cast<long long>(count_nodes(*compute));
      if (f_work > kPvTransWorkBudget) { f_exhausted = true; return std::nullopt; }
    }
    f_memo[memo_key] = compute;
    return compute;
  };
  const auto f_at_endpoint = [&](long long pp, long long qq, const Rational& at) {
    f_memo.clear();
    f_budget = kPvTransCallBudget;
    f_work = 0;
    f_exhausted = false;
    return f_at(pp, qq, at);
  };
  // Single-lattice cases first: the linear lattice_f reduction (above)
  // publishes sin^33*cos^-31 etc. without the branching work budget.
  // Both-lattice products (pp<0 && qq<0) keep the lifting recursion below.
  if ((cos_lattice || sin_lattice)) {
    const auto lattice_hi = lattice_f(p, q, arg_hi);
    const auto lattice_lo = lattice_f(p, q, arg_lo);
    if (lattice_hi && lattice_lo) {
      const Expression lattice_diff =
          fold_exact(make_add({*lattice_hi, make_mul({number(-1), *lattice_lo})}));
      if (!lattice_diff.is_null()) {
        const auto lattice_scale = canon_rat_div(scale, slope);
        if (lattice_scale) {
          Expression lattice_value =
              *lattice_scale == Rational{1}
                  ? lattice_diff
                  : fold_exact(make_mul({canon_rat_expr(*lattice_scale), lattice_diff}));
          if (!lattice_value.is_null())
            return PvTransOutcome{PvTransOutcome::Kind::Value, lattice_value};
        }
      }
    }
  }
  const auto f_hi = f_at_endpoint(p, q, arg_hi);
  const auto f_lo = f_at_endpoint(p, q, arg_lo);
  if (!f_hi || !f_lo) return unsupported;
  const Expression diff = fold_exact(make_add({*f_hi, make_mul({number(-1), *f_lo})}));
  if (diff.is_null()) return unsupported;
  const auto total_scale = canon_rat_div(scale, slope);
  if (!total_scale) return unsupported;
  Expression value = *total_scale == Rational{1} ? diff
                                                 : fold_exact(make_mul({canon_rat_expr(*total_scale), diff}));
  return value.is_null() ? unsupported : PvTransOutcome{PvTransOutcome::Kind::Value, value};
}

/// Valor principal de integral de face transcendental (tan/sec/csc/cot) em ordem ímpar.
PvTransOutcome pv_transcendental_odd_order(const Expression& expression, const Expression& var,
                                        const Rational& lower, const Rational& upper) {
  if (const auto product = pv_transcendental_product(expression, var, lower, upper))
    return *product;   // >=2-face product slice (decided above); else single-face below
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  // Match: optional rational scale x (bare Tan | Pow(trig, integer exponent)) — division
  // 1/cos canonicalizes to Mul(1, Pow(cos,-1)), so a Mul of rationals + exactly one
  // trig face is unwrapped. Positive powers of sin/cos are entire: not a pole face.
  ParsedPvFace parsed;
  Expression arg;
  Rational scale{1};
  const auto match_face = [&](const Expression& cand, ParsedPvFace& out, Expression& out_arg) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && cand.fn_kind() == FnKind::Tan &&
        ast_arg_count(cand) == 1) { out = {PvTransFaceKind::Tan, 1}; out_arg = ast_arg_at(cand, 0); return true; }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() && exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        switch (base.fn_kind()) {
          case FnKind::Tan: out = e > 0 ? ParsedPvFace{PvTransFaceKind::Tan, e}
                                        : ParsedPvFace{PvTransFaceKind::Cot, -e}; break;
          case FnKind::Cos: if (e < 0) { out = {PvTransFaceKind::Sec, -e}; break; } return false;
          case FnKind::Sin: if (e < 0) { out = {PvTransFaceKind::Csc, -e}; break; } return false;
          default: return false;
        }
        out_arg = ast_arg_at(base, 0);
        return true;
      }
    }
    return false;
  };
  if (match_face(expression, parsed, arg)) {
    // single face, scale 1
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors; canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    bool saw_face = false;
    for (const Expression& factor : factors) {
      if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
      ParsedPvFace f; Expression a;
      if (!match_face(factor, f, a) || saw_face) return unsupported;
      parsed = f; arg = a; saw_face = true;
    }
    if (!saw_face) return unsupported;
  } else return unsupported;
  // Defensive: caller routes only OddOrderPole here; even / over-cap orders stay refusals.
  if (parsed.order < 1 || parsed.order % 2 == 0 || parsed.order > kMaxPvTransOrder) return unsupported;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 2) return unsupported;   // affine rational only
  const Rational slope = (*dense)[1]; const Rational shift = (*dense)[0];
  if (slope.is_zero()) return unsupported;
  const Rational arg_lo = canon_rat_add(canon_rat_mul(slope, lower), shift);
  const Rational arg_hi = canon_rat_add(canon_rat_mul(slope, upper), shift);
  // Lattice: tan/sec live on {pi/2+k*pi}; csc/cot on {k*pi}.
  const bool on_even_lattice = parsed.kind == PvTransFaceKind::Csc || parsed.kind == PvTransFaceKind::Cot;
  if (on_even_lattice && (arg_lo.is_zero() || arg_hi.is_zero()))
    return PvTransOutcome{PvTransOutcome::Kind::EdgePole, Expression()};
  const auto fn_at = [&](FnKind kind, const Rational& at) {
    return make_fn(kind, {canon_rat_expr(at)});
  };
  const auto body_at = [&](const Rational& at) -> Expression {
    if (at.is_zero() && !on_even_lattice) return number(1);   // cos(0)=1 / sec body (1+0)/1=1 (odd lattice only)
    Expression raw;
    if (parsed.kind == PvTransFaceKind::Tan) raw = fn_at(FnKind::Cos, at);  // tan: F = -(1/a) log|cos u|
    else if (parsed.kind == PvTransFaceKind::Sec)                                           // sec: F = (1/a) log|(1+sin u)/cos u|
      raw = make_mul({make_add({number(1), fn_at(FnKind::Sin, at)}), make_pow(fn_at(FnKind::Cos, at), number(-1))});
    else if (parsed.kind == PvTransFaceKind::Csc)                                           // csc: F = (1/a) log|(1-cos u)/sin u|
      raw = make_mul({make_add({number(1), make_mul({number(-1), fn_at(FnKind::Cos, at)})}), make_pow(fn_at(FnKind::Sin, at), number(-1))});
    else raw = fn_at(FnKind::Sin, at);                                      // cot: F = (1/a) log|sin u|
    return fold_exact(raw);   // cos(0)->1, sin(0)->0 etc. at rational bounds
  };
  const auto log_abs = [](const Expression& e) {
    if (const auto v = e.try_rational(); v && *v == Rational{1}) return number(0);   // log|1| = 0 (fold_exact leaves it)
    return make_fn(FnKind::Log, {make_fn(FnKind::Abs, {e})});
  };
  const auto total_scale = canon_rat_div(scale, slope);
  if (!total_scale) return unsupported;
  if (parsed.order == 1) {
    // PV = (sign/a) * (log|body(hi)| - log|body(lo)|), sign=-1 for tan only.
    Expression diff = make_add({log_abs(body_at(arg_hi)), make_mul({number(-1), log_abs(body_at(arg_lo))})});
    if (parsed.kind == PvTransFaceKind::Tan) diff = make_mul({number(-1), diff});
    Expression value = *total_scale == Rational{1} ? fold_exact(diff)
                                                    : fold_exact(make_mul({canon_rat_expr(*total_scale), diff}));
    return value.is_null() ? unsupported : PvTransOutcome{PvTransOutcome::Kind::Value, value};
  }
  // Orders >= 3 (odd): unroll the reduction recurrences into F(u) = algebraic + c*log|body(u)|.
  const auto build_f = [&](const Rational& at) -> std::optional<Expression> {
    const auto pow_at = [&](FnKind kind, long long exp) { return make_pow(fn_at(kind, at), number(exp)); };
    std::vector<Expression> terms;
    const auto add_coeff_term = [&](const Rational& coeff, const Expression& factor) {
      if (coeff == Rational{1}) terms.push_back(factor);
      else if (coeff == Rational{-1}) terms.push_back(make_mul({number(-1), factor}));
      else terms.push_back(make_mul({canon_rat_expr(coeff), factor}));
    };
    if (parsed.kind == PvTransFaceKind::Tan) {
      for (long long m = parsed.order; m >= 3; m -= 2) {
        const bool first = ((parsed.order - m) / 2) % 2 == 0;
        add_coeff_term(Rational{first ? 1LL : -1LL, m - 1}, pow_at(FnKind::Tan, m - 1));
      }
      add_coeff_term(Rational{((parsed.order - 1) / 2) % 2 == 1 ? 1LL : -1LL, 1LL}, log_abs(body_at(at)));
    } else if (parsed.kind == PvTransFaceKind::Sec) {
      Rational ratio{1};
      for (long long m = parsed.order; m >= 3; m -= 2) {
        const auto coeff = canon_rat_div(ratio, Rational{m - 1});
        if (!coeff) return std::nullopt;
        add_coeff_term(*coeff, make_mul({pow_at(FnKind::Cos, -(m - 2)), fn_at(FnKind::Tan, at)}));
        const auto next = canon_rat_div(canon_rat_mul(ratio, Rational{m - 2}), Rational{m - 1});
        if (!next) return std::nullopt;
        ratio = *next;
      }
      add_coeff_term(ratio, log_abs(body_at(at)));
    } else if (parsed.kind == PvTransFaceKind::Csc) {
      Rational ratio{1};
      for (long long m = parsed.order; m >= 3; m -= 2) {
        const auto coeff = canon_rat_div(ratio, Rational{m - 1});
        if (!coeff) return std::nullopt;
        add_coeff_term(canon_rat_neg(*coeff),
                       make_mul({pow_at(FnKind::Sin, -(m - 2)), pow_at(FnKind::Tan, -1)}));
        const auto next = canon_rat_div(canon_rat_mul(ratio, Rational{m - 2}), Rational{m - 1});
        if (!next) return std::nullopt;
        ratio = *next;
      }
      add_coeff_term(ratio, log_abs(body_at(at)));
    } else {  // Cot
      for (long long m = parsed.order; m >= 3; m -= 2) {
        const bool first = ((parsed.order - m) / 2) % 2 == 0;
        add_coeff_term(Rational{first ? -1LL : 1LL, m - 1}, pow_at(FnKind::Tan, m - 1));
      }
      add_coeff_term(Rational{((parsed.order - 1) / 2) % 2 == 0 ? 1LL : -1LL, 1LL}, log_abs(body_at(at)));
    }
    const Expression folded = fold_exact(terms.size() == 1 ? terms[0] : make_add(terms));
    return folded.is_null() ? std::nullopt : std::optional<Expression>{folded};
  };
  const auto f_hi = build_f(arg_hi);
  const auto f_lo = build_f(arg_lo);
  if (!f_hi || !f_lo) return unsupported;
  const Expression diff = make_add({*f_hi, make_mul({number(-1), *f_lo})});
  Expression value = *total_scale == Rational{1} ? fold_exact(diff)
                                                  : fold_exact(make_mul({canon_rat_expr(*total_scale), diff}));
  return value.is_null() ? unsupported : PvTransOutcome{PvTransOutcome::Kind::Value, value};
}

// [L-DEC-FUT-05 x-factor cancellation] x * face1(a*x^2+b) * face2(a*x^2+b)
// * ... (>= 1 catalog faces, all on the SAME pure-quadratic argument
// a*x^2+b, a != 0, no linear term) DOES close, unlike the bare quadratic
// face above: with u = a*x^2+b, du = 2a*x*dx, so the prefactor x
// cancels the Jacobian exactly (x*dx = du/(2a)) and the integral is
// (scale/(2a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the single-face
// recurrences for one face, or the >2-face / net-exponent machinery
// (pv_transcendental_product) for >= 2 faces. The interval must not
// straddle x = 0 (u(x) is then monotone and the substitution is a
// diffeomorphism away from x = 0, so the PV in x and the PV in u
// agree: F is even in u-u0 at each pole, and the O(eps^2) asymmetry of
// the u-exclusion vanishes as eps -> 0). A linear term (du/dx =
// 2a*x+c) breaks the cancellation and falls through to the quadratic
// refusal below. Delegation: rebuild every face in a dummy variable u
// with endpoints u(lo)/u(hi) and total scale scale/(2a) and call
// pv_transcendental_odd_order there -- its affine slope is 1, so it
// returns exactly (scale/(2a))*(F(u_hi)-F(u_lo)), including the
// {k*pi} endpoint (EdgePole) check on the u endpoints. Publishing
// happens only when the u-space net exponents are odd on every hitting
// lattice (the same parity gate as pv_transcendental_product); even /
// over-cap nets fall through (nullopt) so the generic gate decides.
// Faces on DIFFERENT pure-quadratic arguments are decided Unsupported
// here (no common u, no delegation) -- the caller refuses by name.
// Returns nullopt when the shape does not match (caller falls
// through); otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x_factor(const Expression& expression,
                                                          const Expression& var,
                                                          const Rational& lower,
                                                          const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct XFactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, XFactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = XFactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = XFactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<XFactorFace> faces;
  int x_factors = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_factors; continue; }
    XFactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_factors != 1) return std::nullopt;
  // Every face must sit on a pure quadratic a*x^2+b (ascending [b, c, a]).
  std::optional<DensePoly> first_dense;
  for (const XFactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 3u || (*dense)[2].is_zero() || !(*dense)[1].is_zero())
      return std::nullopt;   // non-quadratic argument or linear term: du/dx != 2a*x
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // u(x) not monotone across 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[2];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const XFactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    return canon_rat_add(canon_rat_mul(a, canon_rat_mul(x, x)), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{2}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const XFactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 quartic x^3-factor cancellation] x^3 * face1(a*x^4+b) *
// face2(a*x^4+b) * ... (>= 1 catalog faces, all on the SAME pure-quartic
// argument a*x^4+b, a != 0, no x^3/x^2/x term) DOES close, unlike
// x*face(a*x^4+b): with u = a*x^4+b, du = 4a*x^3*dx, so the prefactor
// x^3 cancels the Jacobian exactly (x^3*dx = du/(4a)) and the integral
// is (scale/(4a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the single-face
// recurrences for one face, or the >2-face / net-exponent machinery
// (pv_transcendental_product) for >= 2 faces. The interval must not
// straddle x = 0 (u(x) is then monotone and the substitution is a
// diffeomorphism away from x = 0, so the PV in x and the PV in u
// agree, as for the quadratic x-factor slice). Any lower-degree term
// breaks the cancellation: du/dx = 4a*x^3 + 3c*x^2 + 2d*x + e is not
// a constant multiple of x^3, and x^3*dx/du is non-constant in u.
// Delegation: rebuild every face in a dummy variable u with endpoints
// u(lo)/u(hi) and total scale scale/(4a) and call
// pv_transcendental_odd_order there -- its affine slope is 1, so it
// returns exactly (scale/(4a))*(F(u_hi)-F(u_lo)), including the
// {k*pi} endpoint (EdgePole) check on the u endpoints. Publishing
// happens only when the u-space net exponents are odd on every
// hitting lattice (the same parity gate as pv_transcendental_product);
// even / over-cap nets fall through (nullopt) so the generic gate
// decides. Faces on DIFFERENT pure-quartic arguments are decided
// Unsupported here (no common u, no delegation) -- the caller
// refuses by name. Returns nullopt when the shape does not match
// (caller falls through); otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x3_quartic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X3FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X3FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X3FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X3FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X3FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X3FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 3) return std::nullopt;
  // Every face must sit on a pure quartic a*x^4+b (ascending [b, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X3FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 5u || (*dense)[4].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero())
      return std::nullopt;   // non-quartic argument or lower term: du/dx != 4a*x^3
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // u(x) not monotone across 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[4];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X3FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    return canon_rat_add(canon_rat_mul(a, canon_rat_mul(x2, x2)), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{4}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X3FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 quintic x^4-factor cancellation] x^4 * face1(a*x^5+b) *
// face2(a*x^5+b) * ... (>= 1 catalog faces, all on the SAME pure-quintic
// argument a*x^5+b, a != 0, no x^4/x^3/x^2/x term) DOES close, unlike
// the bare quintic face above: with u = a*x^5+b, du = 5a*x^4*dx, so
// the prefactor x^4 cancels the Jacobian exactly (x^4*dx = du/(5a))
// and the integral is (scale/(5a)) * F(u) evaluated at u(lo), u(hi),
// where F is the ordinary antiderivative of the face PRODUCT in u --
// the single-face recurrences for one face, or the >2-face /
// net-exponent machinery (pv_transcendental_product) for >= 2 faces.
// The interval must not straddle x = 0 (the Jacobian vanishes there,
// so the substitution is not a diffeomorphism at that point;
// mirroring the quartic x^3 slice, straddling intervals fall
// through). Any lower-degree term breaks the cancellation: du/dx =
// 5a*x^4 + 4c*x^3 + ... is not a constant multiple of x^4, and
// x^4*dx/du is non-constant in u. Delegation: rebuild every face in
// a dummy variable u with endpoints u(lo)/u(hi) and total scale
// scale/(5a) and call pv_transcendental_odd_order there -- its
// affine slope is 1, so it returns exactly (scale/(5a))*(F(u_hi)-
// F(u_lo)), including the {k*pi} endpoint (EdgePole) check on the u
// endpoints. Publishing happens only when the u-space net exponents
// are odd on every hitting lattice (the same parity gate as
// pv_transcendental_product); even / over-cap nets fall through
// (nullopt) so the generic gate decides. Faces on DIFFERENT
// pure-quintic arguments are decided Unsupported here (no common u,
// no delegation) -- the caller refuses by name. Returns nullopt
// when the shape does not match (caller falls through); otherwise a
// decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x4_quintic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X4FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X4FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X4FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X4FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X4FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X4FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 4) return std::nullopt;
  // Every face must sit on a pure quintic a*x^5+b (ascending [b, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X4FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 6u || (*dense)[5].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero())
      return std::nullopt;   // non-quintic argument or lower term: du/dx != 5a*x^4
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[5];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X4FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x5 = canon_rat_mul(canon_rat_mul(x2, x2), x);
    return canon_rat_add(canon_rat_mul(a, x5), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{5}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X4FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 sextic x^5-factor cancellation] x^5 * face1(a*x^6+b) *
// face2(a*x^6+b) * ... (>= 1 catalog faces, all on the SAME pure-sextic
// argument a*x^6+b, a != 0, no x^5/x^4/x^3/x^2/x term) DOES close, unlike
// the bare sextic face above: with u = a*x^6+b, du = 6a*x^5*dx, so the
// prefactor x^5 cancels the Jacobian exactly (x^5*dx = du/(6a)) and the
// integral is (scale/(6a)) * F(u) evaluated at u(lo), u(hi), where F is
// the ordinary antiderivative of the face PRODUCT in u -- the single-face
// recurrences for one face, or the >2-face / net-exponent machinery
// (pv_transcendental_product) for >= 2 faces. The interval must not
// straddle x = 0 (the Jacobian vanishes there, so the substitution is
// not a diffeomorphism at that point; mirroring the quartic x^3 and
// quintic x^4 slices, straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 6a*x^5 + 5c*x^4 +
// ... is not a constant multiple of x^5, and x^5*dx/du is non-constant
// in u. Delegation: rebuild every face in a dummy variable u with
// endpoints u(lo)/u(hi) and total scale scale/(6a) and call
// pv_transcendental_odd_order there -- its affine slope is 1, so it
// returns exactly (scale/(6a))*(F(u_hi)-F(u_lo)), including the {k*pi}
// endpoint (EdgePole) check on the u endpoints. Publishing happens only
// when the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap nets
// fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-sextic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x5_sextic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X5FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X5FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X5FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X5FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X5FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X5FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 5) return std::nullopt;
  // Every face must sit on a pure sextic a*x^6+b (ascending [b, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X5FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 7u || (*dense)[6].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero())
      return std::nullopt;   // non-sextic argument or lower term: du/dx != 6a*x^5
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[6];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X5FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x3 = canon_rat_mul(x2, x);
    const Rational x6 = canon_rat_mul(x3, x3);
    return canon_rat_add(canon_rat_mul(a, x6), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{6}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X5FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 septic x^6-factor cancellation] x^6 * face1(a*x^7+b) *
// face2(a*x^7+b) * ... (>= 1 catalog faces, all on the SAME pure-septic
// argument a*x^7+b, a != 0, no x^6/x^5/x^4/x^3/x^2/x term) DOES close, unlike
// the bare septic face below: with u = a*x^7+b, du = 7a*x^6*dx, so the
// prefactor x^6 cancels the Jacobian exactly (x^6*dx = du/(7a)) and the
// integral is (scale/(7a)) * F(u) evaluated at u(lo), u(hi), where F is
// the ordinary antiderivative of the face PRODUCT in u -- the single-face
// recurrences for one face, or the >2-face / net-exponent machinery
// (pv_transcendental_product) for >= 2 faces. The interval must not
// straddle x = 0 (the Jacobian vanishes there, so the substitution is
// not a diffeomorphism at that point; mirroring the quartic x^3,
// quintic x^4 and sextic x^5 slices, straddling intervals fall
// through). Any lower-degree term breaks the cancellation: du/dx =
// 7a*x^6 + 6c*x^5 + ... is not a constant multiple of x^6, and
// x^6*dx/du is non-constant in u. Delegation: rebuild every face in
// a dummy variable u with endpoints u(lo)/u(hi) and total scale
// scale/(7a) and call pv_transcendental_odd_order there -- its affine
// slope is 1, so it returns exactly (scale/(7a))*(F(u_hi)-F(u_lo)),
// including the {k*pi} endpoint (EdgePole) check on the u endpoints.
// Publishing happens only when the u-space net exponents are odd on
// every hitting lattice (the same parity gate as
// pv_transcendental_product); even / over-cap nets fall through
// (nullopt) so the generic gate decides. Faces on DIFFERENT
// pure-septic arguments are decided Unsupported here (no common u,
// no delegation) -- the caller refuses by name. Returns nullopt when
// the shape does not match (caller falls through); otherwise a
// decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x6_septic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X6FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X6FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X6FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X6FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X6FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X6FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 6) return std::nullopt;
  // Every face must sit on a pure septic a*x^7+b (ascending [b, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X6FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 8u || (*dense)[7].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero())
      return std::nullopt;   // non-septic argument or lower term: du/dx != 7a*x^6
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[7];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X6FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x7 = canon_rat_mul(canon_rat_mul(x4, x2), x);
    return canon_rat_add(canon_rat_mul(a, x7), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{7}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X6FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 octic x^7-factor cancellation] x^7 * face1(a*x^8+b) *
// face2(a*x^8+b) * ... (>= 1 catalog faces, all on the SAME pure-octic
// argument a*x^8+b, a != 0, no x^7/x^6/x^5/x^4/x^3/x^2/x term) DOES close,
// unlike the bare octic face below: with u = a*x^8+b, du = 8a*x^7*dx, so
// the prefactor x^7 cancels the Jacobian exactly (x^7*dx = du/(8a)) and
// the integral is (scale/(8a)) * F(u) evaluated at u(lo), u(hi), where F
// is the ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5 and septic x^6 slices,
// straddling intervals fall through). Any lower-degree term breaks the
// cancellation: du/dx = 8a*x^7 + 7c*x^6 + ... is not a constant
// multiple of x^7, and x^7*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(8a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(8a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-octic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x7_octic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X7FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X7FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X7FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X7FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X7FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X7FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 7) return std::nullopt;
  // Every face must sit on a pure octic a*x^8+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X7FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 9u || (*dense)[8].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero())
      return std::nullopt;   // non-octic argument or lower term: du/dx != 8a*x^7
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[8];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X7FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    return canon_rat_add(canon_rat_mul(a, x8), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{8}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X7FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 nonic x^8-factor cancellation] x^8 * face1(a*x^9+b) *
// face2(a*x^9+b) * ... (>= 1 catalog faces, all on the SAME pure-nonic
// (degree-9) argument a*x^9+b, a != 0, no x^8/x^7/x^6/x^5/x^4/x^3/x^2/x
// term) DOES close, unlike the bare nonic face below: with u = a*x^9+b,
// du = 9a*x^8*dx, so the prefactor x^8 cancels the Jacobian exactly
// (x^8*dx = du/(9a)) and the integral is (scale/(9a)) * F(u) evaluated
// at u(lo), u(hi), where F is the ordinary antiderivative of the face
// PRODUCT in u -- the single-face recurrences for one face, or the
// >2-face / net-exponent machinery (pv_transcendental_product) for >= 2
// faces. The interval must not straddle x = 0 (the Jacobian vanishes
// there, so the substitution is not a diffeomorphism at that point;
// mirroring the quartic x^3, quintic x^4, sextic x^5, septic x^6 and
// octic x^7 slices, straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 9a*x^8 + 8c*x^7
// + ... is not a constant multiple of x^8, and x^8*dx/du is
// non-constant in u. Delegation: rebuild every face in a dummy
// variable u with endpoints u(lo)/u(hi) and total scale scale/(9a)
// and call pv_transcendental_odd_order there -- its affine slope is
// 1, so it returns exactly (scale/(9a))*(F(u_hi)-F(u_lo)), including
// the {k*pi} endpoint (EdgePole) check on the u endpoints.
// Publishing happens only when the u-space net exponents are odd on
// every hitting lattice (the same parity gate as
// pv_transcendental_product); even / over-cap nets fall through
// (nullopt) so the generic gate decides. Faces on DIFFERENT
// pure-nonic arguments are decided Unsupported here (no common u,
// no delegation) -- the caller refuses by name. Returns nullopt when
// the shape does not match (caller falls through); otherwise a
// decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x8_nonic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X8FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X8FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X8FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X8FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X8FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X8FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 8) return std::nullopt;
  // Every face must sit on a pure nonic a*x^9+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X8FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 10u || (*dense)[9].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero())
      return std::nullopt;   // non-nonic argument or lower term: du/dx != 9a*x^8
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[9];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X8FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x9 = canon_rat_mul(x8, x);
    return canon_rat_add(canon_rat_mul(a, x9), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{9}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X8FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 decic x^9-factor cancellation] x^9 * face1(a*x^10+b) *
// face2(a*x^10+b) * ... (>= 1 catalog faces, all on the SAME pure-decic
// (degree-10) argument a*x^10+b, a != 0, no x^9/x^8/x^7/x^6/x^5/x^4/
// x^3/x^2/x term) DOES close, unlike the bare decic face below: with
// u = a*x^10+b, du = 10a*x^9*dx, so the prefactor x^9 cancels the
// Jacobian exactly (x^9*dx = du/(10a)) and the integral is
// (scale/(10a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7 and
// nonic x^8 slices, straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 10a*x^9 +
// 9c*x^8 + ... is not a constant multiple of x^9, and
// x^9*dx/du is non-constant in u. Delegation: rebuild every face in
// a dummy variable u with endpoints u(lo)/u(hi) and total scale
// scale/(10a) and call pv_transcendental_odd_order there -- its
// affine slope is 1, so it returns exactly
// (scale/(10a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-decic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x9_decic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X9FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X9FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X9FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X9FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X9FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X9FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 9) return std::nullopt;
  // Every face must sit on a pure decic a*x^10+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X9FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 11u || (*dense)[10].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero())
      return std::nullopt;   // non-decic argument or lower term: du/dx != 10a*x^9
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[10];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X9FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x10 = canon_rat_mul(x8, x2);
    return canon_rat_add(canon_rat_mul(a, x10), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{10}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X9FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 undecic x^10-factor cancellation] x^10 * face1(a*x^11+b) *
// face2(a*x^11+b) * ... (>= 1 catalog faces, all on the SAME pure-undecic
// (degree-11) argument a*x^11+b, a != 0, no x^10/x^9/x^8/x^7/x^6/x^5/x^4/
// x^3/x^2/x term) DOES close, unlike the bare undecic face above: with
// u = a*x^11+b, du = 11a*x^10*dx, so the prefactor x^10 cancels the
// Jacobian exactly (x^10*dx = du/(11a)) and the integral is
// (scale/(11a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8 and decic x^9 slices, straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 11a*x^10 +
// 10c*x^9 + ... is not a constant multiple of x^10, and
// x^10*dx/du is non-constant in u. Delegation: rebuild every face in
// a dummy variable u with endpoints u(lo)/u(hi) and total scale
// scale/(11a) and call pv_transcendental_odd_order there -- its
// affine slope is 1, so it returns exactly
// (scale/(11a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-undecic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x10_undecic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X10FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X10FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X10FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X10FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X10FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X10FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 10) return std::nullopt;
  // Every face must sit on a pure undecic a*x^11+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X10FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 12u || (*dense)[11].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero())
      return std::nullopt;   // non-undecic argument or lower term: du/dx != 11a*x^10
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[11];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X10FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x10 = canon_rat_mul(x8, x2);
    const Rational x11 = canon_rat_mul(x10, x);
    return canon_rat_add(canon_rat_mul(a, x11), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{11}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X10FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 dodecic x^11-factor cancellation] x^11 * face1(a*x^12+b) *
// face2(a*x^12+b) * ... (>= 1 catalog faces, all on the SAME pure-dodecic
// (degree-12) argument a*x^12+b, a != 0, no x^11/x^10/x^9/x^8/x^7/x^6/x^5/
// x^4/x^3/x^2/x term) DOES close, unlike the bare dodecic face below: with
// u = a*x^12+b, du = 12a*x^11*dx, so the prefactor x^11 cancels the
// Jacobian exactly (x^11*dx = du/(12a)) and the integral is
// (scale/(12a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9 and undecic x^10 slices, straddling intervals fall
// through). Any lower-degree term breaks the cancellation: du/dx =
// 12a*x^11 + 11c*x^10 + ... is not a constant multiple of x^11, and
// x^11*dx/du is non-constant in u. Delegation: rebuild every face in
// a dummy variable u with endpoints u(lo)/u(hi) and total scale
// scale/(12a) and call pv_transcendental_odd_order there -- its
// affine slope is 1, so it returns exactly
// (scale/(12a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-dodecic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x11_dodecic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X11FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X11FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X11FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X11FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X11FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X11FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 11) return std::nullopt;
  // Every face must sit on a pure dodecic a*x^12+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X11FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 13u || (*dense)[12].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero())
      return std::nullopt;   // non-dodecic argument or lower term: du/dx != 12a*x^11
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[12];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X11FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x12 = canon_rat_mul(x8, x4);
    return canon_rat_add(canon_rat_mul(a, x12), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{12}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X11FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 tridecic x^12-factor cancellation] x^12 * face1(a*x^13+b) *
// face2(a*x^13+b) * ... (>= 1 catalog faces, all on the SAME pure-tridecic
// (degree-13) argument a*x^13+b, a != 0, no x^12/x^11/x^10/x^9/x^8/x^7/x^6/
// x^5/x^4/x^3/x^2/x term) DOES close, unlike the bare tridecic face below: with
// u = a*x^13+b, du = 13a*x^12*dx, so the prefactor x^12 cancels the
// Jacobian exactly (x^12*dx = du/(13a)) and the integral is
// (scale/(13a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9, undecic x^10 and dodecic x^11 slices, straddling
// intervals fall through). Any lower-degree term breaks the
// cancellation: du/dx = 13a*x^12 + 12c*x^11 + ... is not a constant
// multiple of x^12, and x^12*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(13a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(13a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-tridecic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x12_tridecic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X12FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X12FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X12FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X12FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X12FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X12FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 12) return std::nullopt;
  // Every face must sit on a pure tridecic a*x^13+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X12FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 14u || (*dense)[13].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero() || !(*dense)[12].is_zero())
      return std::nullopt;   // non-tridecic argument or lower term: du/dx != 13a*x^12
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[13];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X12FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x12 = canon_rat_mul(x8, x4);
    const Rational x13 = canon_rat_mul(x12, x);
    return canon_rat_add(canon_rat_mul(a, x13), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{13}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X12FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 tetradecic x^13-factor cancellation] x^13 * face1(a*x^14+b) *
// face2(a*x^14+b) * ... (>= 1 catalog faces, all on the SAME pure-tetradecic
// (degree-14) argument a*x^14+b, a != 0, no x^13/x^12/x^11/x^10/x^9/x^8/x^7/x^6/
// x^5/x^4/x^3/x^2/x term) DOES close, unlike the bare tetradecic face below: with
// u = a*x^14+b, du = 14a*x^13*dx, so the prefactor x^13 cancels the
// Jacobian exactly (x^13*dx = du/(14a)) and the integral is
// (scale/(14a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9, undecic x^10, dodecic x^11 and tridecic x^12 slices, straddling
// intervals fall through). Any lower-degree term breaks the
// cancellation: du/dx = 14a*x^13 + 13c*x^12 + ... is not a constant
// multiple of x^13, and x^13*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(14a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(14a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-tetradecic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x13_tetradecic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X13FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X13FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X13FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X13FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X13FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X13FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 13) return std::nullopt;
  // Every face must sit on a pure tetradecic a*x^14+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X13FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 15u || (*dense)[14].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero() || !(*dense)[12].is_zero() || !(*dense)[13].is_zero())
      return std::nullopt;   // non-tetradecic argument or lower term: du/dx != 14a*x^13
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[14];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X13FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x12 = canon_rat_mul(x8, x4);
    const Rational x14 = canon_rat_mul(x12, x2);
    return canon_rat_add(canon_rat_mul(a, x14), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{14}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X13FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 pentadecic x^14-factor cancellation] x^14 * face1(a*x^15+b) *
// face2(a*x^15+b) * ... (>= 1 catalog faces, all on the SAME pure-pentadecic
// (degree-15) argument a*x^15+b, a != 0, no x^14/x^13/x^12/x^11/x^10/x^9/x^8/x^7/x^6/
// x^5/x^4/x^3/x^2/x term) DOES close, unlike the bare pentadecic face below: with
// u = a*x^15+b, du = 15a*x^14*dx, so the prefactor x^14 cancels the
// Jacobian exactly (x^14*dx = du/(15a)) and the integral is
// (scale/(15a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9, undecic x^10, dodecic x^11, tridecic x^12 and
// tetradecic x^13 slices, straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 15a*x^14 + 14c*x^13 + ... is not a constant
// multiple of x^14, and x^14*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(15a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(15a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-pentadecic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x14_pentadecic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X14FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X14FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X14FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X14FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X14FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X14FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 14) return std::nullopt;
  // Every face must sit on a pure pentadecic a*x^15+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X14FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 16u || (*dense)[15].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero() || !(*dense)[12].is_zero() || !(*dense)[13].is_zero() ||
        !(*dense)[14].is_zero())
      return std::nullopt;   // non-pentadecic argument or lower term: du/dx != 15a*x^14
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[15];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X14FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x12 = canon_rat_mul(x8, x4);
    const Rational x15 = canon_rat_mul(canon_rat_mul(x12, x2), x);
    return canon_rat_add(canon_rat_mul(a, x15), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{15}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X14FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 hexadecic x^15-factor cancellation] x^15 * face1(a*x^16+b) *
// face2(a*x^16+b) * ... (>= 1 catalog faces, all on the SAME pure-hexadecic
// (degree-16) argument a*x^16+b, a != 0, no x^15/x^14/x^13/x^12/x^11/x^10/x^9/x^8/x^7/x^6/
// x^5/x^4/x^3/x^2/x term) DOES close, unlike the bare hexadecic face below: with
// u = a*x^16+b, du = 16a*x^15*dx, so the prefactor x^15 cancels the
// Jacobian exactly (x^15*dx = du/(16a)) and the integral is
// (scale/(16a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9, undecic x^10, dodecic x^11, tridecic x^12,
// tetradecic x^13 and pentadecic x^14 slices, straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 16a*x^15 + 15c*x^14 + ... is not a constant
// multiple of x^15, and x^15*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(16a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(16a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-hexadecic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x15_hexadecic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X15FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X15FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X15FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X15FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X15FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X15FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 15) return std::nullopt;
  // Every face must sit on a pure hexadecic a*x^16+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X15FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 17u || (*dense)[16].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero() || !(*dense)[12].is_zero() || !(*dense)[13].is_zero() ||
        !(*dense)[14].is_zero() || !(*dense)[15].is_zero())
      return std::nullopt;   // non-hexadecic argument or lower term: du/dx != 16a*x^15
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[16];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X15FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x16 = canon_rat_mul(x8, x8);
    return canon_rat_add(canon_rat_mul(a, x16), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{16}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X15FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 heptadecic x^16-factor cancellation] x^16 * face1(a*x^17+b) *
// face2(a*x^17+b) * ... (>= 1 catalog faces, all on the SAME pure-heptadecic
// (degree-17) argument a*x^17+b, a != 0, no x^16/x^15/x^14/x^13/x^12/x^11/x^10/x^9/x^8/x^7/x^6/
// x^5/x^4/x^3/x^2/x term) DOES close, unlike the bare heptadecic face below: with
// u = a*x^17+b, du = 17a*x^16*dx, so the prefactor x^16 cancels the
// Jacobian exactly (x^16*dx = du/(17a)) and the integral is
// (scale/(17a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9, undecic x^10, dodecic x^11, tridecic x^12,
// tetradecic x^13, pentadecic x^14 and hexadecic x^15 slices,
// straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 17a*x^16 + 16c*x^15 + ... is not a constant
// multiple of x^16, and x^16*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(17a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(17a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-heptadecic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x16_heptadecic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X16FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X16FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X16FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X16FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X16FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X16FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 16) return std::nullopt;
  // Every face must sit on a pure heptadecic a*x^17+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X16FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 18u || (*dense)[17].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero() || !(*dense)[12].is_zero() || !(*dense)[13].is_zero() ||
        !(*dense)[14].is_zero() || !(*dense)[15].is_zero() || !(*dense)[16].is_zero())
      return std::nullopt;   // non-heptadecic argument or lower term: du/dx != 17a*x^16
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[17];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X16FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x16 = canon_rat_mul(x8, x8);
    const Rational x17 = canon_rat_mul(x16, x);
    return canon_rat_add(canon_rat_mul(a, x17), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{17}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X16FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 octodecic x^17-factor cancellation] x^17 * face1(a*x^18+b) *
// face2(a*x^18+b) * ... (>= 1 catalog faces, all on the SAME pure-octodecic
// (degree-18) argument a*x^18+b, a != 0, no x^18/x^17/x^15/x^14/x^13/x^12/x^11/x^10/x^9/x^8/x^7/x^6/
// x^5/x^4/x^3/x^2/x term) DOES close, unlike the bare octodecic face below: with
// u = a*x^18+b, du = 18a*x^17*dx, so the prefactor x^17 cancels the
// Jacobian exactly (x^17*dx = du/(18a)) and the integral is
// (scale/(18a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9, undecic x^10, dodecic x^11, tridecic x^12,
// tetradecic x^13, pentadecic x^14 and hexadecic x^15 slices,
// straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 18a*x^17 + 16c*x^15 + ... is not a constant
// multiple of x^17, and x^17*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(18a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(18a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-octodecic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x17_octodecic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X17FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X17FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X17FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X17FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X17FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X17FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 17) return std::nullopt;
  // Every face must sit on a pure octodecic a*x^18+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X17FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 19u || (*dense)[18].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero() || !(*dense)[12].is_zero() || !(*dense)[13].is_zero() ||
        !(*dense)[14].is_zero() || !(*dense)[15].is_zero() || !(*dense)[16].is_zero() || !(*dense)[17].is_zero())
      return std::nullopt;   // non-octodecic argument or lower term: du/dx != 18a*x^17
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[18];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X17FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x16 = canon_rat_mul(x8, x8);
    const Rational x18 = canon_rat_mul(x16, x2);
    return canon_rat_add(canon_rat_mul(a, x18), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{18}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X17FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 enneadecic x^18-factor cancellation] x^18 * face1(a*x^19+b) *
// face2(a*x^19+b) * ... (>= 1 catalog faces, all on the SAME pure-enneadecic
// (degree-19) argument a*x^19+b, a != 0, no x^19/x^18/x^15/x^14/x^13/x^12/x^11/x^10/x^9/x^8/x^7/x^6/
// x^5/x^4/x^3/x^2/x term) DOES close, unlike the bare enneadecic face below: with
// u = a*x^19+b, du = 19a*x^18*dx, so the prefactor x^18 cancels the
// Jacobian exactly (x^18*dx = du/(19a)) and the integral is
// (scale/(19a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9, undecic x^10, dodecic x^11, tridecic x^12,
// tetradecic x^13, pentadecic x^14 and hexadecic x^15 slices,
// straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 19a*x^18 + 16c*x^15 + ... is not a constant
// multiple of x^18, and x^18*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(19a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(19a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-enneadecic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x18_enneadecic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X18FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X18FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X18FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X18FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X18FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X18FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 18) return std::nullopt;
  // Every face must sit on a pure enneadecic a*x^19+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X18FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 20u || (*dense)[19].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero() || !(*dense)[12].is_zero() || !(*dense)[13].is_zero() ||
        !(*dense)[14].is_zero() || !(*dense)[15].is_zero() || !(*dense)[16].is_zero() || !(*dense)[17].is_zero() || !(*dense)[18].is_zero())
      return std::nullopt;   // non-enneadecic argument or lower term: du/dx != 19a*x^18
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[19];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X18FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x16 = canon_rat_mul(x8, x8);
    const Rational x18 = canon_rat_mul(x16, x2);
    const Rational x19 = canon_rat_mul(x18, x);
    return canon_rat_add(canon_rat_mul(a, x19), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{19}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X18FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 icosaedic x^19-factor cancellation] x^19 * face1(a*x^20+b) *
// face2(a*x^20+b) * ... (>= 1 catalog faces, all on the SAME pure-icosaedic
// (degree-20) argument a*x^20+b, a != 0, no x^20/x^19/x^15/x^14/x^13/x^12/x^11/x^10/x^9/x^8/x^7/x^6/
// x^5/x^4/x^3/x^2/x term) DOES close, unlike the bare icosaedic face below: with
// u = a*x^20+b, du = 20a*x^19*dx, so the prefactor x^19 cancels the
// Jacobian exactly (x^19*dx = du/(20a)) and the integral is
// (scale/(20a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9, undecic x^10, dodecic x^11, tridecic x^12,
// tetradecic x^13, pentadecic x^14 and hexadecic x^15 slices,
// straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 20a*x^19 + 16c*x^15 + ... is not a constant
// multiple of x^19, and x^19*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(20a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(20a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-icosaedic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x19_icosaedic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X19FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X19FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X19FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X19FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X19FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X19FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 19) return std::nullopt;
  // Every face must sit on a pure icosaedic a*x^20+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X19FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 21u || (*dense)[20].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero() || !(*dense)[12].is_zero() || !(*dense)[13].is_zero() ||
        !(*dense)[14].is_zero() || !(*dense)[15].is_zero() || !(*dense)[16].is_zero() || !(*dense)[17].is_zero() || !(*dense)[18].is_zero() || !(*dense)[19].is_zero())
      return std::nullopt;   // non-icosaedic argument or lower term: du/dx != 20a*x^19
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[20];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X19FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x16 = canon_rat_mul(x8, x8);
    const Rational x18 = canon_rat_mul(x16, x2);
    const Rational x19 = canon_rat_mul(x18, x);
    const Rational x20 = canon_rat_mul(x19, x);
    return canon_rat_add(canon_rat_mul(a, x20), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{20}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X19FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 unicosaedic x^20-factor cancellation] x^20 * face1(a*x^21+b) *
// face2(a*x^21+b) * ... (>= 1 catalog faces, all on the SAME pure-unicosaedic
// (degree-21) argument a*x^21+b, a != 0, no x^20/x^19/x^18/x^17/x^16/
// x^15/x^14/x^13/x^12/x^11/x^10/x^9/x^8/x^7/x^6/
// x^5/x^4/x^3/x^2/x term) DOES close, unlike the bare unicosaedic face below: with
// u = a*x^21+b, du = 21a*x^20*dx, so the prefactor x^20 cancels the
// Jacobian exactly (x^20*dx = du/(21a)) and the integral is
// (scale/(21a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9, undecic x^10, dodecic x^11, tridecic x^12,
// tetradecic x^13, pentadecic x^14 and hexadecic x^15 slices,
// straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 21a*x^20 + 16c*x^15 + ... is not a constant
// multiple of x^20, and x^20*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(21a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(21a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-unicosaedic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x20_unicosaedic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X20FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X20FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X20FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X20FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X20FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X20FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 20) return std::nullopt;
  // Every face must sit on a pure unicosaedic a*x^21+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X20FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 22u || (*dense)[21].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero() || !(*dense)[12].is_zero() || !(*dense)[13].is_zero() ||
        !(*dense)[14].is_zero() || !(*dense)[15].is_zero() || !(*dense)[16].is_zero() || !(*dense)[17].is_zero() || !(*dense)[18].is_zero() || !(*dense)[19].is_zero() || !(*dense)[20].is_zero())
      return std::nullopt;   // non-unicosaedic argument or lower term: du/dx != 21a*x^20
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[21];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X20FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x16 = canon_rat_mul(x8, x8);
    const Rational x18 = canon_rat_mul(x16, x2);
    const Rational x19 = canon_rat_mul(x18, x);
    const Rational x20 = canon_rat_mul(x19, x);
    const Rational x21 = canon_rat_mul(x20, x);
    return canon_rat_add(canon_rat_mul(a, x21), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{21}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X20FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 vicosaedic x^21-factor cancellation] x^21 * face1(a*x^22+b) *
// face2(a*x^22+b) * ... (>= 1 catalog faces, all on the SAME pure-vicosaedic
// (degree-22) argument a*x^22+b, a != 0, no x^21/x^20/x^19/x^18/
// x^17/x^16/x^15/x^14/x^13/x^12/x^11/x^10/x^9/x^8/x^7/x^6/
// x^5/x^4/x^3/x^2/x term) DOES close, unlike the bare vicosaedic face below: with
// u = a*x^22+b, du = 22a*x^21*dx, so the prefactor x^21 cancels the
// Jacobian exactly (x^21*dx = du/(22a)) and the integral is
// (scale/(22a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9, undecic x^10, dodecic x^11, tridecic x^12,
// tetradecic x^13, pentadecic x^14 and hexadecic x^15 slices,
// straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 22a*x^21 + 16c*x^15 + ... is not a constant
// multiple of x^21, and x^21*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(22a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(22a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-vicosaedic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x21_vicosaedic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X21FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X21FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X21FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X21FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X21FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X21FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 21) return std::nullopt;
  // Every face must sit on a pure vicosaedic a*x^22+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X21FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 23u || (*dense)[22].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero() || !(*dense)[12].is_zero() || !(*dense)[13].is_zero() ||
        !(*dense)[14].is_zero() || !(*dense)[15].is_zero() || !(*dense)[16].is_zero() || !(*dense)[17].is_zero() || !(*dense)[18].is_zero() || !(*dense)[19].is_zero() || !(*dense)[20].is_zero() || !(*dense)[21].is_zero())
      return std::nullopt;   // non-vicosaedic argument or lower term: du/dx != 22a*x^21
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[22];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X21FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x16 = canon_rat_mul(x8, x8);
    const Rational x18 = canon_rat_mul(x16, x2);
    const Rational x19 = canon_rat_mul(x18, x);
    const Rational x20 = canon_rat_mul(x19, x);
    const Rational x21 = canon_rat_mul(x20, x);
    const Rational x22 = canon_rat_mul(x21, x);
    return canon_rat_add(canon_rat_mul(a, x22), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{22}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X21FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 unvicosaedic x^22-factor cancellation] x^22 * face1(a*x^23+b) *
// face2(a*x^23+b) * ... (>= 1 catalog faces, all on the SAME pure-unvicosaedic
// (degree-23) argument a*x^23+b, a != 0, no x^22/x^21/x^20/x^19/
// x^18/x^17/x^16/x^15/x^14/x^13/x^12/x^11/x^10/x^9/x^8/x^7/x^6/
// x^5/x^4/x^3/x^2/x term) DOES close, unlike the bare unvicosaedic face below: with
// u = a*x^23+b, du = 23a*x^22*dx, so the prefactor x^22 cancels the
// Jacobian exactly (x^22*dx = du/(23a)) and the integral is
// (scale/(23a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9, undecic x^10, dodecic x^11, tridecic x^12,
// tetradecic x^13, pentadecic x^14 and hexadecic x^15 slices,
// straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 23a*x^22 + 16c*x^15 + ... is not a constant
// multiple of x^22, and x^22*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(23a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(23a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-unvicosaedic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x22_unvicosaedic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X22FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X22FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X22FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X22FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X22FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X22FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 22) return std::nullopt;
  // Every face must sit on a pure unvicosaedic a*x^23+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X22FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 24u || (*dense)[23].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero() || !(*dense)[12].is_zero() || !(*dense)[13].is_zero() ||
        !(*dense)[14].is_zero() || !(*dense)[15].is_zero() || !(*dense)[16].is_zero() || !(*dense)[17].is_zero() || !(*dense)[18].is_zero() || !(*dense)[19].is_zero() || !(*dense)[20].is_zero() || !(*dense)[21].is_zero() || !(*dense)[22].is_zero())
      return std::nullopt;   // non-unvicosaedic argument or lower term: du/dx != 23a*x^22
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[23];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X22FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x16 = canon_rat_mul(x8, x8);
    const Rational x18 = canon_rat_mul(x16, x2);
    const Rational x19 = canon_rat_mul(x18, x);
    const Rational x20 = canon_rat_mul(x19, x);
    const Rational x21 = canon_rat_mul(x20, x);
    const Rational x22 = canon_rat_mul(x21, x);
    const Rational x23 = canon_rat_mul(x22, x);
    return canon_rat_add(canon_rat_mul(a, x23), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{23}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X22FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 tetravicosaedic x^23-factor cancellation] x^23 * face1(a*x^24+b) *
// face2(a*x^24+b) * ... (>= 1 catalog faces, all on the SAME pure-tetravicosaedic
// (degree-24) argument a*x^24+b, a != 0, no x^23/x^22/x^21/x^20/
// x^19/x^18/x^17/x^16/x^15/x^14/x^13/x^12/x^11/x^10/x^9/x^8/x^7/x^6/
// x^5/x^4/x^3/x^2/x term) DOES close, unlike the bare tetravicosaedic face below: with
// u = a*x^24+b, du = 24a*x^23*dx, so the prefactor x^23 cancels the
// Jacobian exactly (x^23*dx = du/(24a)) and the integral is
// (scale/(24a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9, undecic x^10, dodecic x^11, tridecic x^12,
// tetradecic x^13, pentadecic x^14 and hexadecic x^15 slices,
// straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 24a*x^23 + 16c*x^15 + ... is not a constant
// multiple of x^23, and x^23*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(24a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(24a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-tetravicosaedic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x23_tetravicosaedic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X23FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X23FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X23FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X23FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X23FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X23FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 23) return std::nullopt;
  // Every face must sit on a pure tetravicosaedic a*x^24+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X23FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 25u || (*dense)[24].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero() || !(*dense)[12].is_zero() || !(*dense)[13].is_zero() ||
        !(*dense)[14].is_zero() || !(*dense)[15].is_zero() || !(*dense)[16].is_zero() || !(*dense)[17].is_zero() || !(*dense)[18].is_zero() || !(*dense)[19].is_zero() || !(*dense)[20].is_zero() || !(*dense)[21].is_zero() || !(*dense)[22].is_zero() || !(*dense)[23].is_zero())
      return std::nullopt;   // non-tetravicosaedic argument or lower term: du/dx != 24a*x^23
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[24];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X23FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x16 = canon_rat_mul(x8, x8);
    const Rational x18 = canon_rat_mul(x16, x2);
    const Rational x19 = canon_rat_mul(x18, x);
    const Rational x20 = canon_rat_mul(x19, x);
    const Rational x21 = canon_rat_mul(x20, x);
    const Rational x22 = canon_rat_mul(x21, x);
    const Rational x23 = canon_rat_mul(x22, x);
    const Rational x24 = canon_rat_mul(x23, x);
    return canon_rat_add(canon_rat_mul(a, x24), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{24}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X23FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 pentavigesimal x^24-factor cancellation] x^24 * face1(a*x^25+b) *
// face2(a*x^25+b) * ... (>= 1 catalog faces, all on the SAME pure-pentavigesimal
// (degree-25) argument a*x^25+b, a != 0, no x^24/x^23/x^22/x^21/
// x^20/x^19/x^18/x^17/x^16/x^15/x^14/x^13/x^12/x^11/x^10/x^9/x^8/x^7/x^6/
// x^5/x^4/x^3/x^2/x term) DOES close, unlike the bare pentavigesimal face below: with
// u = a*x^25+b, du = 25a*x^24*dx, so the prefactor x^24 cancels the
// Jacobian exactly (x^24*dx = du/(25a)) and the integral is
// (scale/(25a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9, undecic x^10, dodecic x^11, tridecic x^12,
// tetradecic x^13, pentadecic x^14 and hexadecic x^15 slices,
// straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 25a*x^24 + 16c*x^15 + ... is not a constant
// multiple of x^24, and x^24*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(25a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(25a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-pentavigesimal arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x24_pentavigesimal_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X24FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X24FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X24FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X24FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X24FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X24FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 24) return std::nullopt;
  // Every face must sit on a pure pentavigesimal a*x^25+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X24FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 26u || (*dense)[25].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero() || !(*dense)[12].is_zero() || !(*dense)[13].is_zero() ||
        !(*dense)[14].is_zero() || !(*dense)[15].is_zero() || !(*dense)[16].is_zero() || !(*dense)[17].is_zero() || !(*dense)[18].is_zero() || !(*dense)[19].is_zero() || !(*dense)[20].is_zero() || !(*dense)[21].is_zero() || !(*dense)[22].is_zero() || !(*dense)[23].is_zero() || !(*dense)[24].is_zero())
      return std::nullopt;   // non-pentavigesimal argument or lower term: du/dx != 25a*x^24
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[25];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X24FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x16 = canon_rat_mul(x8, x8);
    const Rational x18 = canon_rat_mul(x16, x2);
    const Rational x19 = canon_rat_mul(x18, x);
    const Rational x20 = canon_rat_mul(x19, x);
    const Rational x21 = canon_rat_mul(x20, x);
    const Rational x22 = canon_rat_mul(x21, x);
    const Rational x23 = canon_rat_mul(x22, x);
    const Rational x24 = canon_rat_mul(x23, x);
    const Rational x25 = canon_rat_mul(x24, x);
    return canon_rat_add(canon_rat_mul(a, x25), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{25}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X24FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 quadratic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with a GENERAL quadratic argument
// u = a*x^2 + c*x + b (a != 0; c and b arbitrary rationals), optionally
// times a rational scale. Completing the square reduces it to the pure
// case: u = a*(x + c/(2a))^2 + (b - c^2/(4a)). With the shifted variable
// y = x + c/(2a) this is u = a*y^2 + b', so du/dx = du/dy = 2a*y and the
// Jacobian correction dx/du = 1/(2a*y) = (1/(2a))*(u-b')^(-1/2) (up to
// the branch sign of y) is NON-CONSTANT in u -- the linear term only
// shifts the vertex, it does not restore a constant Jacobian. The affine
// reduction recurrences integrate face^n(u) (F'(u) = face^n(u)); after
// substitution the integrand is instead face^n(u)*(u-b')^(-1/2), and
// differentiating any F(u)*(u-b')^(-1/2) candidate introduces a
// (u-b')^(-3/2) term the recurrences cannot absorb. Hence the
// substitution NEVER closes for a != 0 (the Jacobian would be constant
// only for a == 0, i.e. the affine slice above): no F(hi)-F(lo) value in
// x is licensed. Returning true therefore means "attempted and did not
// close"; the caller refuses with a named NotSupported, never a value.
// Products and even/over-cap orders are outside this slice and fall
// through to the generic gate.
bool quadratic_single_face_attempt(const Expression& expression, const Expression& var) {
  ParsedPvFace parsed;
  Expression arg;
  const auto match_face = [&](const Expression& cand, ParsedPvFace& out, Expression& out_arg) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && cand.fn_kind() == FnKind::Tan &&
        ast_arg_count(cand) == 1) { out = {PvTransFaceKind::Tan, 1}; out_arg = ast_arg_at(cand, 0); return true; }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() && exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        switch (base.fn_kind()) {
          case FnKind::Tan: out = e > 0 ? ParsedPvFace{PvTransFaceKind::Tan, e}
                                        : ParsedPvFace{PvTransFaceKind::Cot, -e}; break;
          case FnKind::Cos: if (e < 0) { out = {PvTransFaceKind::Sec, -e}; break; } return false;
          case FnKind::Sin: if (e < 0) { out = {PvTransFaceKind::Csc, -e}; break; } return false;
          default: return false;
        }
        out_arg = ast_arg_at(base, 0);
        return true;
      }
    }
    return false;
  };
  bool have_face = false;
  if (match_face(expression, parsed, arg)) {
    have_face = true;
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors; canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.try_rational()) continue;  // rational scale only
      ParsedPvFace f; Expression a;
      if (!match_face(factor, f, a) || have_face) return false;
      parsed = f; arg = a; have_face = true;
    }
  } else {
    return false;
  }
  if (!have_face) return false;
  if (parsed.order < 1 || parsed.order % 2 == 0 || parsed.order > kMaxPvTransOrder) return false;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 3u) return false;   // ascending [b, c, a]
  return !(*dense)[2].is_zero();   // a != 0: any linear coefficient c (completing the
                                  // square reduces to the pure a*y^2 + b' case above)
}

// [L-DEC-FUT-05 cubic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with a cubic argument
// u = a*x^3 + c2*x^2 + c1*x + b (a != 0; the pure a*x^3+b case is
// c2 = c1 = 0), optionally times a rational scale. Completing the
// cube -- the shift y = x + c2/(3a) that depresses the cubic --
// reduces it to u = a*y^3 + p*y + q with p, q rational, so
// du/dy = 3a*y^2 + p is NON-CONSTANT for every a != 0 (for pure
// a*x^3+b, p = 0 and dx/du = (1/(3a))*((u-b)/a)^(-2/3), a fractional
// power; for p != 0, y is a root of a*y^3+p*y+q-u = 0, not a rational
// function of u). The affine recurrences integrate face^n(u)
// (F'(u) = face^n(u)); after substitution the integrand is instead
// face^n(u) * (3a*y^2+p)^(-1), and differentiating any F(u)-candidate
// introduces (3a*y^2+p)^(-2) terms the recurrences -- rational in
// sin/cos of u -- cannot absorb. Hence the substitution NEVER closes
// for a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller refuses
// with a named NotSupported, never a value. Products and
// even/over-cap orders are outside this slice and fall through to
// the generic gate.
bool cubic_single_face_attempt(const Expression& expression, const Expression& var) {
  ParsedPvFace parsed;
  Expression arg;
  const auto match_face = [&](const Expression& cand, ParsedPvFace& out, Expression& out_arg) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && cand.fn_kind() == FnKind::Tan &&
        ast_arg_count(cand) == 1) { out = {PvTransFaceKind::Tan, 1}; out_arg = ast_arg_at(cand, 0); return true; }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() && exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        switch (base.fn_kind()) {
          case FnKind::Tan: out = e > 0 ? ParsedPvFace{PvTransFaceKind::Tan, e}
                                        : ParsedPvFace{PvTransFaceKind::Cot, -e}; break;
          case FnKind::Cos: if (e < 0) { out = {PvTransFaceKind::Sec, -e}; break; } return false;
          case FnKind::Sin: if (e < 0) { out = {PvTransFaceKind::Csc, -e}; break; } return false;
          default: return false;
        }
        out_arg = ast_arg_at(base, 0);
        return true;
      }
    }
    return false;
  };
  bool have_face = false;
  if (match_face(expression, parsed, arg)) {
    have_face = true;
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors; canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.try_rational()) continue;  // rational scale only
      ParsedPvFace f; Expression a;
      if (!match_face(factor, f, a) || have_face) return false;
      parsed = f; arg = a; have_face = true;
    }
  } else {
    return false;
  }
  if (!have_face) return false;
  if (parsed.order < 1 || parsed.order % 2 == 0 || parsed.order > kMaxPvTransOrder) return false;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 4u) return false;   // ascending [b, c1, c2, a]
  return !(*dense)[3].is_zero();   // a != 0: completing the cube (shift
                                  // y = x + c2/(3a)) depresses to
                                  // a*y^3 + p*y + q, Jacobian 3a*y^2+p
                                  // still non-constant (see above)
}

// [L-DEC-FUT-05 quintic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with a quintic argument
// u = a*x^5 + c*x^4 + d*x^3 + e*x^2 + f*x + b (a != 0; the pure
// a*x^5+b case is c = d = e = f = 0), optionally times a rational
// scale. Completing the fifth power -- the shift y = x + c/(5a) that
// depresses the quintic -- removes the x^4 term, reducing it to
// u = a*y^5 + p*y^3 + q*y^2 + r*y + s, so du/dy = 5a*y^4 + 3p*y^2 +
// 2q*y + r is NON-CONSTANT for every a != 0 (for pure a*x^5+b,
// dx/du = (1/(5a))*((u-b)/a)^(-4/5), a fractional power of u; for
// the general case y is a root of a degree-5 equation in u, not a
// rational function of u). The affine recurrences integrate
// face^n(u) (F'(u) = face^n(u)); after substitution the integrand is
// instead face^n(u) * dx/du, and differentiating any F(u)-candidate
// introduces (u-b)^(-9/5)-type terms the recurrences -- rational in
// sin/cos of u -- cannot absorb. Hence the substitution NEVER closes
// for a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller refuses
// with a named NotSupported, never a value. Products and even/over-cap
// orders are outside this slice and fall through to the generic gate.
bool quintic_single_face_attempt(const Expression& expression, const Expression& var) {
  ParsedPvFace parsed;
  Expression arg;
  const auto match_face = [&](const Expression& cand, ParsedPvFace& out, Expression& out_arg) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && cand.fn_kind() == FnKind::Tan &&
        ast_arg_count(cand) == 1) { out = {PvTransFaceKind::Tan, 1}; out_arg = ast_arg_at(cand, 0); return true; }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() && exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        switch (base.fn_kind()) {
          case FnKind::Tan: out = e > 0 ? ParsedPvFace{PvTransFaceKind::Tan, e}
                                        : ParsedPvFace{PvTransFaceKind::Cot, -e}; break;
          case FnKind::Cos: if (e < 0) { out = {PvTransFaceKind::Sec, -e}; break; } return false;
          case FnKind::Sin: if (e < 0) { out = {PvTransFaceKind::Csc, -e}; break; } return false;
          default: return false;
        }
        out_arg = ast_arg_at(base, 0);
        return true;
      }
    }
    return false;
  };
  bool have_face = false;
  if (match_face(expression, parsed, arg)) {
    have_face = true;
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors; canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.try_rational()) continue;  // rational scale only
      ParsedPvFace f; Expression a;
      if (!match_face(factor, f, a) || have_face) return false;
      parsed = f; arg = a; have_face = true;
    }
  } else {
    return false;
  }
  if (!have_face) return false;
  if (parsed.order < 1 || parsed.order % 2 == 0 || parsed.order > kMaxPvTransOrder) return false;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 6u) return false;   // ascending [b, f, e, d, c, a]
  return !(*dense)[5].is_zero();   // a != 0: completing the fifth power
                                  // (shift y = x + c/(5a)) depresses to
                                  // a*y^5 + p*y^3 + q*y^2 + r*y + s,
                                  // Jacobian 5a*y^4 + ... still
                                  // non-constant (see above)
}

// [L-DEC-FUT-05 sextic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with a sextic argument
// u = a*x^6 + c*x^5 + d*x^4 + e*x^3 + f*x^2 + g*x + b (a != 0; the pure
// a*x^6+b case is c = d = e = f = g = 0), optionally times a rational
// scale. Completing the sixth power -- the shift y = x + c/(6a) that
// depresses the sextic -- removes the x^5 term, reducing it to
// u = a*y^6 + p*y^4 + q*y^3 + r*y^2 + s*y + t, so du/dy = 6a*y^5 +
// 4p*y^3 + 3q*y^2 + 2r*y + s is NON-CONSTANT for every a != 0 (for
// pure a*x^6+b, dx/du = (1/(6a))*((u-b)/a)^(-5/6), a fractional power
// of u; for the general case y is a root of a degree-6 equation in u,
// not a rational function of u). The affine recurrences integrate
// face^n(u) (F'(u) = face^n(u)); after substitution the integrand is
// instead face^n(u) * dx/du, and differentiating any F(u)-candidate
// introduces (u-b)^(-11/6)-type terms the recurrences -- rational in
// sin/cos of u -- cannot absorb. Hence the substitution NEVER closes
// for a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller refuses
// with a named NotSupported, never a value. Products and even/over-cap
// orders are outside this slice and fall through to the generic gate.
bool sextic_single_face_attempt(const Expression& expression, const Expression& var) {
  ParsedPvFace parsed;
  Expression arg;
  const auto match_face = [&](const Expression& cand, ParsedPvFace& out, Expression& out_arg) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && cand.fn_kind() == FnKind::Tan &&
        ast_arg_count(cand) == 1) { out = {PvTransFaceKind::Tan, 1}; out_arg = ast_arg_at(cand, 0); return true; }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() && exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        switch (base.fn_kind()) {
          case FnKind::Tan: out = e > 0 ? ParsedPvFace{PvTransFaceKind::Tan, e}
                                        : ParsedPvFace{PvTransFaceKind::Cot, -e}; break;
          case FnKind::Cos: if (e < 0) { out = {PvTransFaceKind::Sec, -e}; break; } return false;
          case FnKind::Sin: if (e < 0) { out = {PvTransFaceKind::Csc, -e}; break; } return false;
          default: return false;
        }
        out_arg = ast_arg_at(base, 0);
        return true;
      }
    }
    return false;
  };
  bool have_face = false;
  if (match_face(expression, parsed, arg)) {
    have_face = true;
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors; canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.try_rational()) continue;  // rational scale only
      ParsedPvFace f; Expression a;
      if (!match_face(factor, f, a) || have_face) return false;
      parsed = f; arg = a; have_face = true;
    }
  } else {
    return false;
  }
  if (!have_face) return false;
  if (parsed.order < 1 || parsed.order % 2 == 0 || parsed.order > kMaxPvTransOrder) return false;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 7u) return false;   // ascending [b, g, f, e, d, c, a]
  return !(*dense)[6].is_zero();   // a != 0: completing the sixth power
                                  // (shift y = x + c/(6a)) depresses to
                                  // a*y^6 + p*y^4 + q*y^3 + r*y^2 + s*y + t,
                                  // Jacobian 6a*y^5 + ... still
                                  // non-constant (see above)
}

// [L-DEC-FUT-05 septic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with a septic argument
// u = a*x^7 + c*x^6 + d*x^5 + e*x^4 + f*x^3 + g*x^2 + h*x + b (a != 0;
// the pure a*x^7+b case is c = d = e = f = g = h = 0), optionally times
// a rational scale. Completing the seventh power -- the shift
// y = x + c/(7a) that depresses the septic -- removes the x^6 term,
// reducing it to u = a*y^7 + p*y^5 + q*y^4 + r*y^3 + s*y^2 + t*y + v,
// so du/dy = 7a*y^6 + 5p*y^4 + 4q*y^3 + 3r*y^2 + 2s*y + t is
// NON-CONSTANT for every a != 0 (for pure a*x^7+b,
// dx/du = (1/(7a))*((u-b)/a)^(-6/7), a fractional power of u; for the
// general case y is a root of a degree-7 equation in u, not a rational
// function of u). The affine recurrences integrate face^n(u)
// (F'(u) = face^n(u)); after substitution the integrand is instead
// face^n(u) * dx/du, and differentiating any F(u)-candidate
// introduces (u-b)^(-13/7)-type terms the recurrences -- rational in
// sin/cos of u -- cannot absorb. Hence the substitution NEVER closes
// for a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller refuses
// with a named NotSupported, never a value. Products and
// even/over-cap orders are outside this slice and fall through to
// the generic gate.
bool septic_single_face_attempt(const Expression& expression, const Expression& var) {
  ParsedPvFace parsed;
  Expression arg;
  const auto match_face = [&](const Expression& cand, ParsedPvFace& out, Expression& out_arg) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && cand.fn_kind() == FnKind::Tan &&
        ast_arg_count(cand) == 1) { out = {PvTransFaceKind::Tan, 1}; out_arg = ast_arg_at(cand, 0); return true; }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() && exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        switch (base.fn_kind()) {
          case FnKind::Tan: out = e > 0 ? ParsedPvFace{PvTransFaceKind::Tan, e}
                                        : ParsedPvFace{PvTransFaceKind::Cot, -e}; break;
          case FnKind::Cos: if (e < 0) { out = {PvTransFaceKind::Sec, -e}; break; } return false;
          case FnKind::Sin: if (e < 0) { out = {PvTransFaceKind::Csc, -e}; break; } return false;
          default: return false;
        }
        out_arg = ast_arg_at(base, 0);
        return true;
      }
    }
    return false;
  };
  bool have_face = false;
  if (match_face(expression, parsed, arg)) {
    have_face = true;
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors; canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.try_rational()) continue;  // rational scale only
      ParsedPvFace f; Expression a;
      if (!match_face(factor, f, a) || have_face) return false;
      parsed = f; arg = a; have_face = true;
    }
  } else {
    return false;
  }
  if (!have_face) return false;
  if (parsed.order < 1 || parsed.order % 2 == 0 || parsed.order > kMaxPvTransOrder) return false;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 8u) return false;   // ascending [b, h, g, f, e, d, c, a]
  return !(*dense)[7].is_zero();   // a != 0: completing the seventh power
                                  // (shift y = x + c/(7a)) depresses to
                                  // a*y^7 + p*y^5 + q*y^4 + r*y^3 + s*y^2 + t*y + v,
                                  // Jacobian 7a*y^6 + ... still
                                  // non-constant (see above)
}

// [L-DEC-FUT-05 octic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with an octic argument
// u = a*x^8 + c*x^7 + d*x^6 + e*x^5 + f*x^4 + g*x^3 + h*x^2 + k*x + b
// (a != 0; the pure a*x^8+b case is c = d = e = f = g = h = k = 0),
// optionally times a rational scale. Completing the eighth power --
// the shift y = x + c/(8a) that depresses the octic -- removes the
// x^7 term, reducing it to
// u = a*y^8 + p*y^6 + q*y^5 + r*y^4 + s*y^3 + t*y^2 + v*y + w, so
// du/dy = 8a*y^7 + 6p*y^5 + 5q*y^4 + 4r*y^3 + 3s*y^2 + 2t*y + v is
// NON-CONSTANT for every a != 0 (for pure a*x^8+b,
// dx/du = (1/(8a))*((u-b)/a)^(-7/8), a fractional power of u; for the
// general case y is a root of a degree-8 equation in u, not a rational
// function of u). The affine recurrences integrate face^n(u)
// (F'(u) = face^n(u)); after substitution the integrand is instead
// face^n(u) * dx/du, and differentiating any F(u)-candidate
// introduces (u-b)^(-15/8)-type terms the recurrences -- rational in
// sin/cos of u -- cannot absorb. Hence the substitution NEVER closes
// for a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller refuses
// with a named NotSupported, never a value. Products and
// even/over-cap orders are outside this slice and fall through to
// the generic gate.
bool octic_single_face_attempt(const Expression& expression, const Expression& var) {
  ParsedPvFace parsed;
  Expression arg;
  const auto match_face = [&](const Expression& cand, ParsedPvFace& out, Expression& out_arg) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && cand.fn_kind() == FnKind::Tan &&
        ast_arg_count(cand) == 1) { out = {PvTransFaceKind::Tan, 1}; out_arg = ast_arg_at(cand, 0); return true; }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() && exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        switch (base.fn_kind()) {
          case FnKind::Tan: out = e > 0 ? ParsedPvFace{PvTransFaceKind::Tan, e}
                                        : ParsedPvFace{PvTransFaceKind::Cot, -e}; break;
          case FnKind::Cos: if (e < 0) { out = {PvTransFaceKind::Sec, -e}; break; } return false;
          case FnKind::Sin: if (e < 0) { out = {PvTransFaceKind::Csc, -e}; break; } return false;
          default: return false;
        }
        out_arg = ast_arg_at(base, 0);
        return true;
      }
    }
    return false;
  };
  bool have_face = false;
  if (match_face(expression, parsed, arg)) {
    have_face = true;
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors; canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.try_rational()) continue;  // rational scale only
      ParsedPvFace f; Expression a;
      if (!match_face(factor, f, a) || have_face) return false;
      parsed = f; arg = a; have_face = true;
    }
  } else {
    return false;
  }
  if (!have_face) return false;
  if (parsed.order < 1 || parsed.order % 2 == 0 || parsed.order > kMaxPvTransOrder) return false;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 9u) return false;   // ascending [b, k, h, g, f, e, d, c, a]
  return !(*dense)[8].is_zero();   // a != 0: completing the eighth power
                                  // (shift y = x + c/(8a)) depresses to
                                  // a*y^8 + p*y^6 + q*y^5 + r*y^4 + s*y^3 + t*y^2 + v*y + w,
                                  // Jacobian 8a*y^7 + ... still
                                  // non-constant (see above)
}

// [L-DEC-FUT-05 nonic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with a nonic (degree-9) argument
// u = a*x^9 + c*x^8 + d*x^7 + e*x^6 + f*x^5 + g*x^4 + h*x^3 + k*x^2 +
// m*x + b (a != 0; the pure a*x^9+b case is c = d = e = f = g = h =
// k = m = 0), optionally times a rational scale. Completing the ninth
// power -- the shift y = x + c/(9a) that depresses the nonic --
// removes the x^8 term, reducing it to
// u = a*y^9 + p*y^7 + q*y^6 + r*y^5 + s*y^4 + t*y^3 + v*y^2 + w*y + z,
// so du/dy = 9a*y^8 + 7p*y^6 + 6q*y^5 + 5r*y^4 + 4s*y^3 + 3t*y^2 +
// 2v*y + w is NON-CONSTANT for every a != 0 (for pure a*x^9+b,
// dx/du = (1/(9a))*((u-b)/a)^(-8/9), a fractional power of u; for the
// general case y is a root of a degree-9 equation in u, not a rational
// function of u). The affine recurrences integrate face^n(u)
// (F'(u) = face^n(u)); after substitution the integrand is instead
// face^n(u) * dx/du, and differentiating any F(u)-candidate
// introduces (u-b)^(-17/9)-type terms the recurrences -- rational in
// sin/cos of u -- cannot absorb. Hence the substitution NEVER closes
// for a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller refuses
// with a named NotSupported, never a value. Products and
// even/over-cap orders are outside this slice and fall through to
// the generic gate.
bool nonic_single_face_attempt(const Expression& expression, const Expression& var) {
  ParsedPvFace parsed;
  Expression arg;
  const auto match_face = [&](const Expression& cand, ParsedPvFace& out, Expression& out_arg) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && cand.fn_kind() == FnKind::Tan &&
        ast_arg_count(cand) == 1) { out = {PvTransFaceKind::Tan, 1}; out_arg = ast_arg_at(cand, 0); return true; }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() && exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        switch (base.fn_kind()) {
          case FnKind::Tan: out = e > 0 ? ParsedPvFace{PvTransFaceKind::Tan, e}
                                        : ParsedPvFace{PvTransFaceKind::Cot, -e}; break;
          case FnKind::Cos: if (e < 0) { out = {PvTransFaceKind::Sec, -e}; break; } return false;
          case FnKind::Sin: if (e < 0) { out = {PvTransFaceKind::Csc, -e}; break; } return false;
          default: return false;
        }
        out_arg = ast_arg_at(base, 0);
        return true;
      }
    }
    return false;
  };
  bool have_face = false;
  if (match_face(expression, parsed, arg)) {
    have_face = true;
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors; canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.try_rational()) continue;  // rational scale only
      ParsedPvFace f; Expression a;
      if (!match_face(factor, f, a) || have_face) return false;
      parsed = f; arg = a; have_face = true;
    }
  } else {
    return false;
  }
  if (!have_face) return false;
  if (parsed.order < 1 || parsed.order % 2 == 0 || parsed.order > kMaxPvTransOrder) return false;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 10u) return false;   // ascending [b, m, k, h, g, f, e, d, c, a]
  return !(*dense)[9].is_zero();   // a != 0: completing the ninth power
                                  // (shift y = x + c/(9a)) depresses to
                                  // a*y^9 + p*y^7 + q*y^6 + r*y^5 + s*y^4 + t*y^3 + v*y^2 + w*y + z,
                                  // Jacobian 9a*y^8 + ... still
                                  // non-constant (see above)
}

// [L-DEC-FUT-05 decic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with a decic (degree-10) argument
// u = a*x^10 + c*x^9 + d*x^8 + e*x^7 + f*x^6 + g*x^5 + h*x^4 + k*x^3 +
// m*x^2 + n*x + b (a != 0; the pure a*x^10+b case is c = d = e = f =
// g = h = k = m = n = 0), optionally times a rational scale.
// Completing the tenth power -- the shift y = x + c/(10a) that
// depresses the decic -- removes the x^9 term, reducing it to
// u = a*y^10 + p*y^8 + q*y^7 + r*y^6 + s*y^5 + t*y^4 + v*y^3 +
// w*y^2 + z*y + d0, so du/dy = 10a*y^9 + 8p*y^7 + 7q*y^6 +
// 6r*y^5 + 5s*y^4 + 4t*y^3 + 3v*y^2 + 2w*y + z is NON-CONSTANT
// for every a != 0 (for pure a*x^10+b,
// dx/du = (1/(10a))*((u-b)/a)^(-9/10), a fractional power of u;
// for the general case y is a root of a degree-10 equation in u,
// not a rational function of u). The affine recurrences integrate
// face^n(u) (F'(u) = face^n(u)); after substitution the integrand
// is instead face^n(u) * dx/du, and differentiating any
// F(u)-candidate introduces (u-b)^(-19/10)-type terms the
// recurrences -- rational in sin/cos of u -- cannot absorb. Hence
// the substitution NEVER closes for a != 0: no F(hi)-F(lo) value
// in x is licensed. Returning true therefore means "attempted and
// did not close"; the caller refuses with a named NotSupported,
// never a value. Products and even/over-cap orders are outside
// this slice and fall through to the generic gate.
bool decic_single_face_attempt(const Expression& expression, const Expression& var) {
  ParsedPvFace parsed;
  Expression arg;
  const auto match_face = [&](const Expression& cand, ParsedPvFace& out, Expression& out_arg) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && cand.fn_kind() == FnKind::Tan &&
        ast_arg_count(cand) == 1) { out = {PvTransFaceKind::Tan, 1}; out_arg = ast_arg_at(cand, 0); return true; }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() && exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        switch (base.fn_kind()) {
          case FnKind::Tan: out = e > 0 ? ParsedPvFace{PvTransFaceKind::Tan, e}
                                        : ParsedPvFace{PvTransFaceKind::Cot, -e}; break;
          case FnKind::Cos: if (e < 0) { out = {PvTransFaceKind::Sec, -e}; break; } return false;
          case FnKind::Sin: if (e < 0) { out = {PvTransFaceKind::Csc, -e}; break; } return false;
          default: return false;
        }
        out_arg = ast_arg_at(base, 0);
        return true;
      }
    }
    return false;
  };
  bool have_face = false;
  if (match_face(expression, parsed, arg)) {
    have_face = true;
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors; canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.try_rational()) continue;  // rational scale only
      ParsedPvFace f; Expression a;
      if (!match_face(factor, f, a) || have_face) return false;
      parsed = f; arg = a; have_face = true;
    }
  } else {
    return false;
  }
  if (!have_face) return false;
  if (parsed.order < 1 || parsed.order % 2 == 0 || parsed.order > kMaxPvTransOrder) return false;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 11u) return false;   // ascending [b, n, m, k, h, g, f, e, d, c, a]
  return !(*dense)[10].is_zero();   // a != 0: completing the tenth power
                                   // (shift y = x + c/(10a)) depresses to
                                   // a*y^10 + p*y^8 + q*y^7 + r*y^6 + s*y^5 + t*y^4 + v*y^3 + w*y^2 + z*y + d0,
                                   // Jacobian 10a*y^9 + ... still
                                   // non-constant (see above)
}

// [L-DEC-FUT-05 undecic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with an undecic (degree-11) argument
// u = a*x^11 + c*x^10 + d*x^9 + e*x^8 + f*x^7 + g*x^6 + h*x^5 + k*x^4 +
// m*x^3 + n*x^2 + p*x + b (a != 0; the pure a*x^11+b case is
// c = d = e = f = g = h = k = m = n = p = 0), optionally times a
// rational scale. Completing the eleventh power -- the shift
// y = x + c/(11a) that depresses the undecic -- removes the x^10
// term, reducing it to u = a*y^11 + q*y^9 + r*y^8 + s*y^7 + t*y^6 +
// v*y^5 + w*y^4 + z*y^3 + d0*y^2 + e0*y + d1, so du/dy =
// 11a*y^10 + 9q*y^8 + 8r*y^7 + 7s*y^6 + 6t*y^5 + 5v*y^4 + 4w*y^3 +
// 3z*y^2 + 2d0*y + e0 is NON-CONSTANT for every a != 0 (for pure
// a*x^11+b, dx/du = (1/(11a))*((u-b)/a)^(-10/11), a fractional
// power of u; for the general case y is a root of a degree-11
// equation in u, not a rational function of u). The affine
// recurrences integrate face^n(u) (F'(u) = face^n(u)); after
// substitution the integrand is instead face^n(u) * dx/du, and
// differentiating any F(u)-candidate introduces
// (u-b)^(-21/11)-type terms the recurrences -- rational in
// sin/cos of u -- cannot absorb. Hence the substitution NEVER
// closes for a != 0: no F(hi)-F(lo) value in x is licensed.
// Returning true therefore means "attempted and did not close";
// the caller refuses with a named NotSupported, never a value.
// Products and even/over-cap orders are outside this slice and
// fall through to the generic gate.
bool undecic_single_face_attempt(const Expression& expression, const Expression& var) {
  ParsedPvFace parsed;
  Expression arg;
  const auto match_face = [&](const Expression& cand, ParsedPvFace& out, Expression& out_arg) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && cand.fn_kind() == FnKind::Tan &&
        ast_arg_count(cand) == 1) { out = {PvTransFaceKind::Tan, 1}; out_arg = ast_arg_at(cand, 0); return true; }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() && exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        switch (base.fn_kind()) {
          case FnKind::Tan: out = e > 0 ? ParsedPvFace{PvTransFaceKind::Tan, e}
                                        : ParsedPvFace{PvTransFaceKind::Cot, -e}; break;
          case FnKind::Cos: if (e < 0) { out = {PvTransFaceKind::Sec, -e}; break; } return false;
          case FnKind::Sin: if (e < 0) { out = {PvTransFaceKind::Csc, -e}; break; } return false;
          default: return false;
        }
        out_arg = ast_arg_at(base, 0);
        return true;
      }
    }
    return false;
  };
  bool have_face = false;
  if (match_face(expression, parsed, arg)) {
    have_face = true;
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors; canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.try_rational()) continue;  // rational scale only
      ParsedPvFace f; Expression a;
      if (!match_face(factor, f, a) || have_face) return false;
      parsed = f; arg = a; have_face = true;
    }
  } else {
    return false;
  }
  if (!have_face) return false;
  if (parsed.order < 1 || parsed.order % 2 == 0 || parsed.order > kMaxPvTransOrder) return false;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 12u) return false;   // ascending [b, p, n, m, k, h, g, f, e, d, c, a]
  return !(*dense)[11].is_zero();   // a != 0: completing the eleventh power
                                   // (shift y = x + c/(11a)) depresses to
                                   // a*y^11 + q*y^9 + r*y^8 + s*y^7 + t*y^6 + v*y^5 + w*y^4 + z*y^3 + d0*y^2 + e0*y + d1,
                                   // Jacobian 11a*y^10 + ... still
                                   // non-constant (see above)
}

// [L-DEC-FUT-05 dodecic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with a dodecic (degree-12) argument
// u = a*x^12 + c*x^11 + d*x^10 + e*x^9 + f*x^8 + g*x^7 + h*x^6 +
// k*x^5 + m*x^4 + n*x^3 + p*x^2 + q0*x + b (a != 0; the pure
// a*x^12+b case is c = d = e = f = g = h = k = m = n = p = q0 = 0),
// optionally times a rational scale. Completing the twelfth power --
// the shift y = x + c/(12a) that depresses the dodecic -- removes the
// x^11 term, reducing it to u = a*y^12 + q*y^10 + r*y^9 + s*y^8 +
// t*y^7 + v*y^6 + w*y^5 + z*y^4 + d0*y^3 + e0*y^2 + f0*y + d1, so
// du/dy = 12a*y^11 + 10q*y^9 + 9r*y^8 + 8s*y^7 + 7t*y^6 + 6v*y^5 +
// 5w*y^4 + 4z*y^3 + 3d0*y^2 + 2e0*y + f0 is NON-CONSTANT for every
// a != 0 (for pure a*x^12+b, dx/du = (1/(12a))*((u-b)/a)^(-11/12), a
// fractional power of u; for the general case y is a root of a
// degree-12 equation in u, not a rational function of u). The affine
// recurrences integrate face^n(u) (F'(u) = face^n(u)); after
// substitution the integrand is instead face^n(u) * dx/du, and
// differentiating any F(u)-candidate introduces (u-b)^(-23/12)-type
// terms the recurrences -- rational in sin/cos of u -- cannot absorb.
// Hence the substitution NEVER closes for a != 0: no F(hi)-F(lo)
// value in x is licensed. Returning true therefore means
// "attempted and did not close"; the caller refuses with a named
// NotSupported, never a value. Products and even/over-cap orders are
// outside this slice and fall through to the generic gate.
bool dodecic_single_face_attempt(const Expression& expression, const Expression& var) {
  ParsedPvFace parsed;
  Expression arg;
  const auto match_face = [&](const Expression& cand, ParsedPvFace& out, Expression& out_arg) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && cand.fn_kind() == FnKind::Tan &&
        ast_arg_count(cand) == 1) { out = {PvTransFaceKind::Tan, 1}; out_arg = ast_arg_at(cand, 0); return true; }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() && exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        switch (base.fn_kind()) {
          case FnKind::Tan: out = e > 0 ? ParsedPvFace{PvTransFaceKind::Tan, e}
                                        : ParsedPvFace{PvTransFaceKind::Cot, -e}; break;
          case FnKind::Cos: if (e < 0) { out = {PvTransFaceKind::Sec, -e}; break; } return false;
          case FnKind::Sin: if (e < 0) { out = {PvTransFaceKind::Csc, -e}; break; } return false;
          default: return false;
        }
        out_arg = ast_arg_at(base, 0);
        return true;
      }
    }
    return false;
  };
  bool have_face = false;
  if (match_face(expression, parsed, arg)) {
    have_face = true;
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors; canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.try_rational()) continue;  // rational scale only
      ParsedPvFace f; Expression a;
      if (!match_face(factor, f, a) || have_face) return false;
      parsed = f; arg = a; have_face = true;
    }
  } else {
    return false;
  }
  if (!have_face) return false;
  if (parsed.order < 1 || parsed.order % 2 == 0 || parsed.order > kMaxPvTransOrder) return false;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 13u) return false;   // ascending [b, q0, p, n, m, k, h, g, f, e, d, c, a]
  return !(*dense)[12].is_zero();   // a != 0: completing the twelfth power
                                   // (shift y = x + c/(12a)) depresses to
                                   // a*y^12 + q*y^10 + r*y^9 + s*y^8 + t*y^7 + v*y^6 + w*y^5 + z*y^4 + d0*y^3 + e0*y^2 + f0*y + d1,
                                   // Jacobian 12a*y^11 + ... still
                                   // non-constant (see above)
}

// [L-DEC-FUT-05 tridecic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with a tridecic (degree-13) argument
// u = a*x^13 + c*x^12 + d*x^11 + e*x^10 + f*x^9 + g*x^8 + h*x^7 +
// k*x^6 + m*x^5 + n*x^4 + p*x^3 + q0*x^2 + r0*x + b (a != 0; the pure
// a*x^13+b case is c = d = e = f = g = h = k = m = n = p = q0 = r0 = 0),
// optionally times a rational scale. Completing the thirteenth power --
// the shift y = x + c/(13a) that depresses the tridecic -- removes the
// x^12 term, reducing it to u = a*y^13 + q*y^11 + r*y^10 + s*y^9 +
// t*y^8 + v*y^7 + w*y^6 + z*y^5 + d0*y^4 + e0*y^3 + f0*y^2 + g0*y + d1,
// so du/dy = 13a*y^12 + 11q*y^10 + 10r*y^9 + 9s*y^8 + 8t*y^7 + 7v*y^6 +
// 6w*y^5 + 5z*y^4 + 4d0*y^3 + 3e0*y^2 + 2f0*y + g0 is NON-CONSTANT for
// every a != 0 (for pure a*x^13+b, dx/du = (1/(13a))*((u-b)/a)^(-12/13),
// a fractional power of u; for the general case y is a root of a
// degree-13 equation in u, not a rational function of u). The affine
// recurrences integrate face^n(u) (F'(u) = face^n(u)); after
// substitution the integrand is instead face^n(u) * dx/du, and
// differentiating any F(u)-candidate introduces (u-b)^(-25/13)-type
// terms the recurrences -- rational in sin/cos of u -- cannot absorb.
// Hence the substitution NEVER closes for a != 0: no F(hi)-F(lo) value
// in x is licensed. Returning true therefore means "attempted and did
// not close"; the caller refuses with a named NotSupported, never a
// value. Products and even/over-cap orders are outside this slice and
// fall through to the generic gate.
bool tridecic_single_face_attempt(const Expression& expression, const Expression& var) {
  ParsedPvFace parsed;
  Expression arg;
  const auto match_face = [&](const Expression& cand, ParsedPvFace& out, Expression& out_arg) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && cand.fn_kind() == FnKind::Tan &&
        ast_arg_count(cand) == 1) { out = {PvTransFaceKind::Tan, 1}; out_arg = ast_arg_at(cand, 0); return true; }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() && exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        switch (base.fn_kind()) {
          case FnKind::Tan: out = e > 0 ? ParsedPvFace{PvTransFaceKind::Tan, e}
                                        : ParsedPvFace{PvTransFaceKind::Cot, -e}; break;
          case FnKind::Cos: if (e < 0) { out = {PvTransFaceKind::Sec, -e}; break; } return false;
          case FnKind::Sin: if (e < 0) { out = {PvTransFaceKind::Csc, -e}; break; } return false;
          default: return false;
        }
        out_arg = ast_arg_at(base, 0);
        return true;
      }
    }
    return false;
  };
  bool have_face = false;
  if (match_face(expression, parsed, arg)) {
    have_face = true;
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors; canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.try_rational()) continue;  // rational scale only
      ParsedPvFace f; Expression a;
      if (!match_face(factor, f, a) || have_face) return false;
      parsed = f; arg = a; have_face = true;
    }
  } else {
    return false;
  }
  if (!have_face) return false;
  if (parsed.order < 1 || parsed.order % 2 == 0 || parsed.order > kMaxPvTransOrder) return false;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 14u) return false;   // ascending [b, r0, q0, p, n, m, k, h, g, f, e, d, c, a]
  return !(*dense)[13].is_zero();   // a != 0: completing the thirteenth power
                                   // (shift y = x + c/(13a)) depresses to
                                   // a*y^13 + q*y^11 + r*y^10 + s*y^9 + t*y^8 + v*y^7 + w*y^6 + z*y^5 + d0*y^4 + e0*y^3 + f0*y^2 + g0*y + d1,
                                   // Jacobian 13a*y^12 + ... still
                                   // non-constant (see above)
}

// [L-DEC-FUT-05 tetradecic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with a tetradecic (degree-14) argument
// u = a*x^14 + c*x^13 + d*x^12 + e*x^11 + f*x^10 + g*x^9 + h*x^8 +
// k*x^7 + m*x^6 + n*x^5 + p*x^4 + q0*x^3 + r0*x^2 + s0*x + b (a != 0; the pure
// a*x^14+b case is c = d = e = f = g = h = k = m = n = p = q0 = r0 = s0 = 0),
// optionally times a rational scale. Completing the fourteenth power --
// the shift y = x + c/(14a) that depresses the tetradecic -- removes the
// x^13 term, reducing it to u = a*y^14 + q*y^12 + r*y^11 + s*y^10 +
// t*y^9 + v*y^8 + w*y^7 + z*y^6 + d0*y^5 + e0*y^4 + f0*y^3 + g0*y^2 +
// h0*y + d1, so du/dy = 14a*y^13 + 12q*y^11 + 11r*y^10 + 10s*y^9 +
// 9t*y^8 + 8v*y^7 + 7w*y^6 + 6z*y^5 + 5d0*y^4 + 4e0*y^3 + 3f0*y^2 +
// 2g0*y + h0 is NON-CONSTANT for every a != 0 (for pure a*x^14+b,
// dx/du = (1/(14a))*((u-b)/a)^(-13/14), a fractional power of u; for
// the general case y is a root of a degree-14 equation in u, not a
// rational function of u). The affine recurrences integrate
// face^n(u) (F'(u) = face^n(u)); after substitution the integrand is
// instead face^n(u) * dx/du, and differentiating any F(u)-candidate
// introduces (u-b)^(-27/14)-type terms the recurrences -- rational in
// sin/cos of u -- cannot absorb. Hence the substitution NEVER closes
// for a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller refuses
// with a named NotSupported, never a value. Products and even/over-cap
// orders are outside this slice and fall through to the generic gate.
bool tetradecic_single_face_attempt(const Expression& expression, const Expression& var) {
  ParsedPvFace parsed;
  Expression arg;
  const auto match_face = [&](const Expression& cand, ParsedPvFace& out, Expression& out_arg) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && cand.fn_kind() == FnKind::Tan &&
        ast_arg_count(cand) == 1) { out = {PvTransFaceKind::Tan, 1}; out_arg = ast_arg_at(cand, 0); return true; }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() && exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        switch (base.fn_kind()) {
          case FnKind::Tan: out = e > 0 ? ParsedPvFace{PvTransFaceKind::Tan, e}
                                        : ParsedPvFace{PvTransFaceKind::Cot, -e}; break;
          case FnKind::Cos: if (e < 0) { out = {PvTransFaceKind::Sec, -e}; break; } return false;
          case FnKind::Sin: if (e < 0) { out = {PvTransFaceKind::Csc, -e}; break; } return false;
          default: return false;
        }
        out_arg = ast_arg_at(base, 0);
        return true;
      }
    }
    return false;
  };
  bool have_face = false;
  if (match_face(expression, parsed, arg)) {
    have_face = true;
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors; canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.try_rational()) continue;  // rational scale only
      ParsedPvFace f; Expression a;
      if (!match_face(factor, f, a) || have_face) return false;
      parsed = f; arg = a; have_face = true;
    }
  } else {
    return false;
  }
  if (!have_face) return false;
  if (parsed.order < 1 || parsed.order % 2 == 0 || parsed.order > kMaxPvTransOrder) return false;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 15u) return false;   // ascending [b, s0, r0, q0, p, n, m, k, h, g, f, e, d, c, a]
  return !(*dense)[14].is_zero();   // a != 0: completing the fourteenth power
                                   // (shift y = x + c/(14a)) depresses to
                                   // a*y^14 + q*y^12 + r*y^11 + s*y^10 + t*y^9 + v*y^8 + w*y^7 + z*y^6 + d0*y^5 + e0*y^4 + f0*y^3 + g0*y^2 + h0*y + d1,
                                   // Jacobian 14a*y^13 + ... still
                                   // non-constant (see above)
}

// [L-DEC-FUT-05 pentadecic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with a pentadecic (degree-15) argument
// u = a*x^15 + c*x^14 + d*x^13 + e*x^12 + f*x^11 + g*x^10 + h*x^9 + k*x^8 +
// m*x^7 + n*x^6 + p*x^5 + q0*x^4 + r0*x^3 + s0*x^2 + t0*x + b (a != 0; the pure
// a*x^15+b case is c = d = e = f = g = h = k = m = n = p = q0 = r0 = s0 = t0 = 0),
// optionally times a rational scale. Completing the fifteenth power --
// the shift y = x + c/(15a) that depresses the pentadecic -- removes the
// x^14 term, reducing it to u = a*y^15 + q*y^13 + r*y^12 + s*y^11 +
// t*y^10 + v*y^9 + w*y^8 + z*y^7 + d0*y^6 + e0*y^5 + f0*y^4 + g0*y^3 +
// h0*y^2 + i0*y + d1, so du/dy = 15a*y^14 + 13q*y^12 + 12r*y^11 +
// 11s*y^10 + 10t*y^9 + 9v*y^8 + 8w*y^7 + 7z*y^6 + 6d0*y^5 + 5e0*y^4 +
// 4f0*y^3 + 3g0*y^2 + 2h0*y + i0 is NON-CONSTANT for every a != 0 (for pure
// a*x^15+b, dx/du = (1/(15a))*((u-b)/a)^(-14/15), a fractional power of u;
// for the general case y is a root of a degree-15 equation in u, not a
// rational function of u). The affine recurrences integrate
// face^n(u) (F'(u) = face^n(u)); after substitution the integrand is
// instead face^n(u) * dx/du, and differentiating any F(u)-candidate
// introduces (u-b)^(-29/15)-type terms the recurrences -- rational in
// sin/cos of u -- cannot absorb. Hence the substitution NEVER closes
// for a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller refuses
// with a named NotSupported, never a value. Products and even/over-cap
// orders are outside this slice and fall through to the generic gate.
bool pentadecic_single_face_attempt(const Expression& expression, const Expression& var) {
  ParsedPvFace parsed;
  Expression arg;
  const auto match_face = [&](const Expression& cand, ParsedPvFace& out, Expression& out_arg) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && cand.fn_kind() == FnKind::Tan &&
        ast_arg_count(cand) == 1) { out = {PvTransFaceKind::Tan, 1}; out_arg = ast_arg_at(cand, 0); return true; }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() && exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        switch (base.fn_kind()) {
          case FnKind::Tan: out = e > 0 ? ParsedPvFace{PvTransFaceKind::Tan, e}
                                        : ParsedPvFace{PvTransFaceKind::Cot, -e}; break;
          case FnKind::Cos: if (e < 0) { out = {PvTransFaceKind::Sec, -e}; break; } return false;
          case FnKind::Sin: if (e < 0) { out = {PvTransFaceKind::Csc, -e}; break; } return false;
          default: return false;
        }
        out_arg = ast_arg_at(base, 0);
        return true;
      }
    }
    return false;
  };
  bool have_face = false;
  if (match_face(expression, parsed, arg)) {
    have_face = true;
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors; canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.try_rational()) continue;  // rational scale only
      ParsedPvFace f; Expression a;
      if (!match_face(factor, f, a) || have_face) return false;
      parsed = f; arg = a; have_face = true;
    }
  } else {
    return false;
  }
  if (!have_face) return false;
  if (parsed.order < 1 || parsed.order % 2 == 0 || parsed.order > kMaxPvTransOrder) return false;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 16u) return false;   // ascending [b, t0, s0, r0, q0, p, n, m, k, h, g, f, e, d, c, a]
  return !(*dense)[15].is_zero();   // a != 0: completing the fifteenth power
                                   // (shift y = x + c/(15a)) depresses to
                                   // a*y^15 + q*y^13 + r*y^12 + s*y^11 + t*y^10 + v*y^9 + w*y^8 + z*y^7 + d0*y^6 + e0*y^5 + f0*y^4 + g0*y^3 + h0*y^2 + i0*y + d1,
                                   // Jacobian 15a*y^14 + ... still
                                   // non-constant (see above)
}

// [L-DEC-FUT-05 hexadecic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with a hexadecic (degree-16) argument
// u = a*x^16 + c*x^15 + d*x^14 + e*x^13 + f*x^12 + g*x^11 + h*x^10 + k*x^9 +
// m*x^8 + n*x^7 + p*x^6 + q0*x^5 + r0*x^4 + s0*x^3 + t0*x^2 + v0*x + b
// (a != 0; the pure a*x^16+b case is c = d = e = f = g = h = k = m = n = p =
// q0 = r0 = s0 = t0 = v0 = 0), optionally times a rational scale.
// Completing the sixteenth power -- the shift y = x + c/(16a) that
// depresses the hexadecic -- removes the x^15 term, reducing it to
// u = a*y^16 + p*y^14 + q*y^13 + r*y^12 + s*y^11 + t*y^10 + v*y^9 +
// w*y^8 + z*y^7 + d0*y^6 + e0*y^5 + f0*y^4 + g0*y^3 + h0*y^2 + i0*y + j0,
// so du/dy = 16a*y^15 + 14p*y^13 + 13q*y^12 + 12r*y^11 + 11s*y^10 +
// 10t*y^9 + 9v*y^8 + 8w*y^7 + 7z*y^6 + 6d0*y^5 + 5e0*y^4 + 4f0*y^3 +
// 3g0*y^2 + 2h0*y + i0 is NON-CONSTANT for every a != 0 (for pure
// a*x^16+b, dx/du = (1/(16a))*((u-b)/a)^(-15/16), a fractional power
// of u; for the general case y is a root of a degree-16 equation in
// u, not a rational function of u). The affine recurrences integrate
// face^n(u) (F'(u) = face^n(u)); after substitution the integrand is
// instead face^n(u) * dx/du, and differentiating any F(u)-candidate
// introduces (u-b)^(-31/16)-type terms the recurrences -- rational in
// sin/cos of u -- cannot absorb. Hence the substitution NEVER closes
// for a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller refuses
// with a named NotSupported, never a value. Products and even/over-cap
// orders are outside this slice and fall through to the generic gate.
bool hexadecic_single_face_attempt(const Expression& expression, const Expression& var) {
  ParsedPvFace parsed;
  Expression arg;
  const auto match_face = [&](const Expression& cand, ParsedPvFace& out, Expression& out_arg) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && cand.fn_kind() == FnKind::Tan &&
        ast_arg_count(cand) == 1) { out = {PvTransFaceKind::Tan, 1}; out_arg = ast_arg_at(cand, 0); return true; }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() && exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        switch (base.fn_kind()) {
          case FnKind::Tan: out = e > 0 ? ParsedPvFace{PvTransFaceKind::Tan, e}
                                        : ParsedPvFace{PvTransFaceKind::Cot, -e}; break;
          case FnKind::Cos: if (e < 0) { out = {PvTransFaceKind::Sec, -e}; break; } return false;
          case FnKind::Sin: if (e < 0) { out = {PvTransFaceKind::Csc, -e}; break; } return false;
          default: return false;
        }
        out_arg = ast_arg_at(base, 0);
        return true;
      }
    }
    return false;
  };
  bool have_face = false;
  if (match_face(expression, parsed, arg)) {
    have_face = true;
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors; canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.try_rational()) continue;  // rational scale only
      ParsedPvFace f; Expression a;
      if (!match_face(factor, f, a) || have_face) return false;
      parsed = f; arg = a; have_face = true;
    }
  } else {
    return false;
  }
  if (!have_face) return false;
  if (parsed.order < 1 || parsed.order % 2 == 0 || parsed.order > kMaxPvTransOrder) return false;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 17u) return false;   // ascending [b, v0, t0, s0, r0, q0, p, n, m, k, h, g, f, e, d, c, a]
  return !(*dense)[16].is_zero();   // a != 0: completing the sixteenth power
                                   // (shift y = x + c/(16a)) depresses to
                                   // a*y^16 + p*y^14 + q*y^13 + r*y^12 + s*y^11 + t*y^10 + v*y^9 + w*y^8 + z*y^7 + d0*y^6 + e0*y^5 + f0*y^4 + g0*y^3 + h0*y^2 + i0*y + j0,
                                   // Jacobian 16a*y^15 + ... still
                                   // non-constant (see above)
}

// [L-DEC-FUT-05 heptadecic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with a heptadecic (degree-17) argument
// u = a*x^17 + c*x^16 + d*x^15 + e*x^14 + f*x^13 + g*x^12 + h*x^11 + k*x^10 +
// m*x^9 + n*x^8 + p*x^7 + q0*x^6 + r0*x^5 + s0*x^4 + t0*x^3 + v0*x^2 + w0*x + b
// (a != 0; the pure a*x^17+b case is c = d = e = f = g = h = k = m = n = p =
// q0 = r0 = s0 = t0 = v0 = w0 = 0), optionally times a rational scale.
// Completing the seventeenth power -- the shift y = x + c/(17a) that
// depresses the heptadecic -- removes the x^16 term, reducing it to
// u = a*y^17 + p*y^15 + q*y^14 + r*y^13 + s*y^12 + t*y^11 + v*y^10 +
// w*y^9 + z*y^8 + d0*y^7 + e0*y^6 + f0*y^5 + g0*y^4 + h0*y^3 + i0*y^2 +
// j0*y + k0, so du/dy = 17a*y^16 + 15p*y^14 + 14q*y^13 + 13r*y^12 +
// 12s*y^11 + 11t*y^10 + 10v*y^9 + 9w*y^8 + 8z*y^7 + 7d0*y^6 + 6e0*y^5 +
// 5f0*y^4 + 4g0*y^3 + 3h0*y^2 + 2i0*y + j0 is NON-CONSTANT for every a != 0 (for pure
// a*x^17+b, dx/du = (1/(17a))*((u-b)/a)^(-16/17), a fractional power
// of u; for the general case y is a root of a degree-17 equation in
// u, not a rational function of u). The affine recurrences integrate
// face^n(u) (F'(u) = face^n(u)); after substitution the integrand is
// instead face^n(u) * dx/du, and differentiating any F(u)-candidate
// introduces (u-b)^(-33/17)-type terms the recurrences -- rational in
// sin/cos of u -- cannot absorb. Hence the substitution NEVER closes
// for a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller refuses
// with a named NotSupported, never a value. Products and even/over-cap
// orders are outside this slice and fall through to the generic gate.
bool heptadecic_single_face_attempt(const Expression& expression, const Expression& var) {
  ParsedPvFace parsed;
  Expression arg;
  const auto match_face = [&](const Expression& cand, ParsedPvFace& out, Expression& out_arg) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && cand.fn_kind() == FnKind::Tan &&
        ast_arg_count(cand) == 1) { out = {PvTransFaceKind::Tan, 1}; out_arg = ast_arg_at(cand, 0); return true; }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() && exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        switch (base.fn_kind()) {
          case FnKind::Tan: out = e > 0 ? ParsedPvFace{PvTransFaceKind::Tan, e}
                                        : ParsedPvFace{PvTransFaceKind::Cot, -e}; break;
          case FnKind::Cos: if (e < 0) { out = {PvTransFaceKind::Sec, -e}; break; } return false;
          case FnKind::Sin: if (e < 0) { out = {PvTransFaceKind::Csc, -e}; break; } return false;
          default: return false;
        }
        out_arg = ast_arg_at(base, 0);
        return true;
      }
    }
    return false;
  };
  bool have_face = false;
  if (match_face(expression, parsed, arg)) {
    have_face = true;
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors; canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.try_rational()) continue;  // rational scale only
      ParsedPvFace f; Expression a;
      if (!match_face(factor, f, a) || have_face) return false;
      parsed = f; arg = a; have_face = true;
    }
  } else {
    return false;
  }
  if (!have_face) return false;
  if (parsed.order < 1 || parsed.order % 2 == 0 || parsed.order > kMaxPvTransOrder) return false;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 18u) return false;   // ascending [b, w0, v0, t0, s0, r0, q0, p, n, m, k, h, g, f, e, d, c, a]
  return !(*dense)[17].is_zero();   // a != 0: completing the seventeenth power
                                   // (shift y = x + c/(17a)) depresses to
                                   // a*y^17 + p*y^15 + q*y^14 + r*y^13 + s*y^12 + t*y^11 + v*y^10 + w*y^9 + z*y^8 + d0*y^7 + e0*y^6 + f0*y^5 + g0*y^4 + h0*y^3 + i0*y^2 + j0*y + k0,
                                   // Jacobian 17a*y^16 + ... still
                                   // non-constant (see above)
}

// [L-DEC-FUT-05 octodecic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with an octodecic (degree-18) argument
// u = a*x^18 + c*x^17 + d*x^16 + e*x^15 + f*x^14 + g*x^13 + h*x^12 +
// k*x^11 + m*x^10 + n*x^9 + p*x^8 + q0*x^7 + r0*x^6 + s0*x^5 +
// t0*x^4 + v0*x^3 + w0*x^2 + z0*x + b
// (a != 0; the pure a*x^18+b case is c = d = e = f = g = h = k = m = n =
// p = q0 = r0 = s0 = t0 = v0 = w0 = z0 = 0), optionally times a
// rational scale. Completing the eighteenth power -- the shift
// y = x + c/(18a) that depresses the octodecic -- removes the x^17
// term, reducing it to u = a*y^18 + p*y^16 + q*y^15 + r*y^14 +
// s*y^13 + t*y^12 + v*y^11 + w*y^10 + z*y^9 + d0*y^8 + e0*y^7 +
// f0*y^6 + g0*y^5 + h0*y^4 + i0*y^3 + j0*y^2 + k0*y + l0, so
// du/dy = 18a*y^17 + 16p*y^15 + 15q*y^14 + 14r*y^13 + 13s*y^12 +
// 12t*y^11 + 11v*y^10 + 10w*y^9 + 9z*y^8 + 8d0*y^7 + 7e0*y^6 +
// 6f0*y^5 + 5g0*y^4 + 4h0*y^3 + 3i0*y^2 + 2j0*y + k0 is
// NON-CONSTANT for every a != 0 (for pure a*x^18+b, dx/du =
// (1/(18a))*((u-b)/a)^(-17/18), a fractional power of u; for the
// general case y is a root of a degree-18 equation in u, not a
// rational function of u). The affine recurrences integrate
// face^n(u) (F'(u) = face^n(u)); after substitution the integrand is
// instead face^n(u) * dx/du, and differentiating any F(u)-candidate
// introduces (u-b)^(-35/18)-type terms the recurrences -- rational in
// sin/cos of u -- cannot absorb. Hence the substitution NEVER closes
// for a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller refuses
// with a named NotSupported, never a value. Products and even/over-cap
// orders are outside this slice and fall through to the generic gate.
bool octodecic_single_face_attempt(const Expression& expression, const Expression& var) {
  ParsedPvFace parsed;
  Expression arg;
  const auto match_face = [&](const Expression& cand, ParsedPvFace& out, Expression& out_arg) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && cand.fn_kind() == FnKind::Tan &&
        ast_arg_count(cand) == 1) { out = {PvTransFaceKind::Tan, 1}; out_arg = ast_arg_at(cand, 0); return true; }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() && exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        switch (base.fn_kind()) {
          case FnKind::Tan: out = e > 0 ? ParsedPvFace{PvTransFaceKind::Tan, e}
                                        : ParsedPvFace{PvTransFaceKind::Cot, -e}; break;
          case FnKind::Cos: if (e < 0) { out = {PvTransFaceKind::Sec, -e}; break; } return false;
          case FnKind::Sin: if (e < 0) { out = {PvTransFaceKind::Csc, -e}; break; } return false;
          default: return false;
        }
        out_arg = ast_arg_at(base, 0);
        return true;
      }
    }
    return false;
  };
  bool have_face = false;
  if (match_face(expression, parsed, arg)) {
    have_face = true;
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors; canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.try_rational()) continue;  // rational scale only
      ParsedPvFace f; Expression a;
      if (!match_face(factor, f, a) || have_face) return false;
      parsed = f; arg = a; have_face = true;
    }
  } else {
    return false;
  }
  if (!have_face) return false;
  if (parsed.order < 1 || parsed.order % 2 == 0 || parsed.order > kMaxPvTransOrder) return false;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 19u) return false;   // ascending [b, w0, v0, t0, s0, r0, q0, p, n, m, k, h, g, f, e, d, c, a]
  return !(*dense)[18].is_zero();   // a != 0: completing the eighteenth power
                                   // (shift y = x + c/(18a)) depresses to
                                   // a*y^18 + ... with Jacobian 18a*y^17 + ...
                                   // still non-constant (see above)
}

// [L-DEC-FUT-05 enneadecic] Attempt (recognition only) for a SINGLE
// catalog face of odd order <= cap with an enneadecic (degree-19)
// argument
// u = a*x^19 + c*x^18 + d*x^17 + e*x^16 + f*x^15 + g*x^14 + h*x^13 +
// k*x^12 + m*x^11 + n*x^10 + p*x^9 + q0*x^8 + r0*x^7 + s0*x^6 +
// t0*x^5 + v0*x^4 + w0*x^3 + z0*x^2 + a0*x + b
// (a != 0; the pure a*x^19+b case is c = d = e = f = g = h = k = m = n =
// p = q0 = r0 = s0 = t0 = v0 = w0 = z0 = a0 = 0), optionally times a
// rational scale. Completing the nineteenth power -- the shift
// y = x + c/(19a) that depresses the enneadecic -- removes the x^18
// term, reducing it to u = a*y^19 + p*y^17 + q*y^16 + r*y^15 +
// s*y^14 + t*y^13 + v*y^12 + w*y^11 + z*y^10 + d0*y^9 + e0*y^8 +
// f0*y^7 + g0*y^6 + h0*y^5 + i0*y^4 + j0*y^3 + k0*y^2 + l0*y + m0, so
// du/dy = 19a*y^18 + 17p*y^16 + 16q*y^15 + 15r*y^14 + 14s*y^13 +
// 13t*y^12 + 12v*y^11 + 11w*y^10 + 10z*y^9 + 9d0*y^8 + 8e0*y^7 +
// 7f0*y^6 + 6g0*y^5 + 5h0*y^4 + 4i0*y^3 + 3j0*y^2 + 2k0*y + l0 is
// NON-CONSTANT for every a != 0 (for pure a*x^19+b, dx/du =
// (1/(19a))*((u-b)/a)^(-18/19), a fractional power of u; for the
// general case y is a root of a degree-19 equation in u, not a
// rational function of u). The affine recurrences integrate
// face^n(u) (F'(u) = face^n(u)); after substitution the integrand is
// instead face^n(u) * dx/du, and differentiating any F(u)-candidate
// introduces (u-b)^(-37/19)-type terms the recurrences -- rational in
// sin/cos of u -- cannot absorb. Hence the substitution NEVER closes
// for a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller refuses
// with a named NotSupported, never a value. Products and even/over-cap
// orders are outside this slice and fall through to the generic gate.
bool enneadecic_single_face_attempt(const Expression& expression, const Expression& var) {
  ParsedPvFace parsed;
  Expression arg;
  const auto match_face = [&](const Expression& cand, ParsedPvFace& out, Expression& out_arg) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && cand.fn_kind() == FnKind::Tan &&
        ast_arg_count(cand) == 1) { out = {PvTransFaceKind::Tan, 1}; out_arg = ast_arg_at(cand, 0); return true; }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() && exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        switch (base.fn_kind()) {
          case FnKind::Tan: out = e > 0 ? ParsedPvFace{PvTransFaceKind::Tan, e}
                                        : ParsedPvFace{PvTransFaceKind::Cot, -e}; break;
          case FnKind::Cos: if (e < 0) { out = {PvTransFaceKind::Sec, -e}; break; } return false;
          case FnKind::Sin: if (e < 0) { out = {PvTransFaceKind::Csc, -e}; break; } return false;
          default: return false;
        }
        out_arg = ast_arg_at(base, 0);
        return true;
      }
    }
    return false;
  };
  bool have_face = false;
  if (match_face(expression, parsed, arg)) {
    have_face = true;
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors; canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.try_rational()) continue;  // rational scale only
      ParsedPvFace f; Expression a;
      if (!match_face(factor, f, a) || have_face) return false;
      parsed = f; arg = a; have_face = true;
    }
  } else {
    return false;
  }
  if (!have_face) return false;
  if (parsed.order < 1 || parsed.order % 2 == 0 || parsed.order > kMaxPvTransOrder) return false;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 20u) return false;   // ascending [b, w0, v0, t0, s0, r0, q0, p, n, m, k, h, g, f, e, d, c, a]
  return !(*dense)[19].is_zero();   // a != 0: completing the nineteenth power
                                   // (shift y = x + c/(19a)) depresses to
                                   // a*y^19 + ... with Jacobian 19a*y^18 + ...
                                   // still non-constant (see above)
}

// [L-DEC-FUT-05 icosaedic] Attempt (recognition only) for a SINGLE
// catalog face of odd order <= cap with an icosaedic (degree-20)
// argument
// u = a*x^20 + c*x^19 + d*x^18 + e*x^17 + f*x^16 + g*x^15 + h*x^14 +
// k*x^13 + m*x^12 + n*x^11 + p*x^10 + q0*x^9 + r0*x^8 + s0*x^7 +
// t0*x^6 + v0*x^5 + w0*x^4 + z0*x^3 + a0*x^2 + b0*x + b
// (a != 0; the pure a*x^20+b case is c = d = e = f = g = h = k = m = n =
// p = q0 = r0 = s0 = t0 = v0 = w0 = z0 = a0 = b0 = 0), optionally
// times a rational scale. Completing the twentieth power -- the
// shift y = x + c/(20a) that depresses the icosaedic -- removes the
// x^19 term, reducing it to u = a*y^20 + p*y^18 + q*y^17 + r*y^16 +
// s*y^15 + t*y^14 + v*y^13 + w*y^12 + z*y^11 + d0*y^10 + e0*y^9 +
// f0*y^8 + g0*y^7 + h0*y^6 + i0*y^5 + j0*y^4 + k0*y^3 + l0*y^2 +
// m0*y + n0, so du/dy = 20a*y^19 + 18p*y^17 + 17q*y^16 + 16r*y^15 +
// 15s*y^14 + 14t*y^13 + 13v*y^12 + 12w*y^11 + 11z*y^10 + 10d0*y^9 +
// 9e0*y^8 + 8f0*y^7 + 7g0*y^6 + 6h0*y^5 + 5i0*y^4 + 4j0*y^3 +
// 3k0*y^2 + 2l0*y + m0 is NON-CONSTANT for every a != 0 (for pure
// a*x^20+b, dx/du = (1/(20a))*((u-b)/a)^(-19/20), a fractional
// power of u; for the general case y is a root of a degree-20
// equation in u, not a rational function of u). The affine
// recurrences integrate face^n(u) (F'(u) = face^n(u)); after
// substitution the integrand is instead face^n(u) * dx/du, and
// differentiating any F(u)-candidate introduces
// (u-b)^(-39/20)-type terms the recurrences -- rational in sin/cos
// of u -- cannot absorb. Hence the substitution NEVER closes for
// a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller refuses
// with a named NotSupported, never a value. Products and even/over-cap
// orders are outside this slice and fall through to the generic gate.
bool icosaedic_single_face_attempt(const Expression& expression, const Expression& var) {
  ParsedPvFace parsed;
  Expression arg;
  const auto match_face = [&](const Expression& cand, ParsedPvFace& out, Expression& out_arg) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && cand.fn_kind() == FnKind::Tan &&
        ast_arg_count(cand) == 1) { out = {PvTransFaceKind::Tan, 1}; out_arg = ast_arg_at(cand, 0); return true; }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() && exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        switch (base.fn_kind()) {
          case FnKind::Tan: out = e > 0 ? ParsedPvFace{PvTransFaceKind::Tan, e}
                                        : ParsedPvFace{PvTransFaceKind::Cot, -e}; break;
          case FnKind::Cos: if (e < 0) { out = {PvTransFaceKind::Sec, -e}; break; } return false;
          case FnKind::Sin: if (e < 0) { out = {PvTransFaceKind::Csc, -e}; break; } return false;
          default: return false;
        }
        out_arg = ast_arg_at(base, 0);
        return true;
      }
    }
    return false;
  };
  bool have_face = false;
  if (match_face(expression, parsed, arg)) {
    have_face = true;
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors; canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.try_rational()) continue;  // rational scale only
      ParsedPvFace f; Expression a;
      if (!match_face(factor, f, a) || have_face) return false;
      parsed = f; arg = a; have_face = true;
    }
  } else {
    return false;
  }
  if (!have_face) return false;
  if (parsed.order < 1 || parsed.order % 2 == 0 || parsed.order > kMaxPvTransOrder) return false;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 21u) return false;   // ascending [b, w0, v0, t0, s0, r0, q0, p, n, m, k, h, g, f, e, d, c, a]
  return !(*dense)[20].is_zero();   // a != 0: completing the twentieth power
                                   // (shift y = x + c/(20a)) depresses to
                                   // a*y^20 + ... with Jacobian 20a*y^19 + ...
                                   // still non-constant (see above)
}

// [L-DEC-FUT-05 unicosaedic] Attempt (recognition only) for a
// SINGLE catalog face of odd order <= cap with a unicosaedic
// (degree-21) argument
// u = a*x^21 + c*x^20 + d*x^19 + e*x^18 + f*x^17 + g*x^16 + h*x^15 +
// k*x^14 + m*x^13 + n*x^12 + p*x^11 + q0*x^10 + r0*x^9 + s0*x^8 +
// t0*x^7 + v0*x^6 + w0*x^5 + z0*x^4 + a0*x^3 + b0*x^2 + c0*x + b
// (a != 0; the pure a*x^21+b case is c = d = e = f = g = h = k = m = n =
// p = q0 = r0 = s0 = t0 = v0 = w0 = z0 = a0 = b0 = c0 = 0),
// optionally times a rational scale. Completing the twenty-first
// power -- the shift y = x + c/(21a) that depresses the
// unicosaedic -- removes the x^20 term, reducing it to u =
// a*y^21 + p*y^19 + q*y^18 + r*y^17 + s*y^16 + t*y^15 + v*y^14 +
// w*y^13 + z*y^12 + d0*y^11 + e0*y^10 + f0*y^9 + g0*y^8 + h0*y^7 +
// i0*y^6 + j0*y^5 + k0*y^4 + l0*y^3 + m0*y^2 + n0*y + p0, so
// du/dy = 21a*y^20 + 19p*y^18 + 18q*y^17 + 17r*y^16 + 16s*y^15 +
// 15t*y^14 + 14v*y^13 + 13w*y^12 + 12z*y^11 + 11d0*y^10 +
// 10e0*y^9 + 9f0*y^8 + 8g0*y^7 + 7h0*y^6 + 6i0*y^5 + 5j0*y^4 +
// 4k0*y^3 + 3l0*y^2 + 2m0*y + n0 is NON-CONSTANT for every a != 0
// (for pure a*x^21+b, dx/du = (1/(21a))*((u-b)/a)^(-20/21), a
// fractional power of u; for the general case y is a root of a
// degree-21 equation in u, not a rational function of u). The
// affine recurrences integrate face^n(u) (F'(u) = face^n(u));
// after substitution the integrand is instead face^n(u) * dx/du,
// and differentiating any F(u)-candidate introduces
// (u-b)^(-41/21)-type terms the recurrences -- rational in sin/cos
// of u -- cannot absorb. Hence the substitution NEVER closes for
// a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller
// refuses with a named NotSupported, never a value. Products and
// even/over-cap orders are outside this slice and fall through to
// the generic gate.
bool unicosaedic_single_face_attempt(const Expression& expression, const Expression& var) {
  ParsedPvFace parsed;
  Expression arg;
  const auto match_face = [&](const Expression& cand, ParsedPvFace& out, Expression& out_arg) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && cand.fn_kind() == FnKind::Tan &&
        ast_arg_count(cand) == 1) { out = {PvTransFaceKind::Tan, 1}; out_arg = ast_arg_at(cand, 0); return true; }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() && exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        switch (base.fn_kind()) {
          case FnKind::Tan: out = e > 0 ? ParsedPvFace{PvTransFaceKind::Tan, e}
                                        : ParsedPvFace{PvTransFaceKind::Cot, -e}; break;
          case FnKind::Cos: if (e < 0) { out = {PvTransFaceKind::Sec, -e}; break; } return false;
          case FnKind::Sin: if (e < 0) { out = {PvTransFaceKind::Csc, -e}; break; } return false;
          default: return false;
        }
        out_arg = ast_arg_at(base, 0);
        return true;
      }
    }
    return false;
  };
  bool have_face = false;
  if (match_face(expression, parsed, arg)) {
    have_face = true;
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors; canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.try_rational()) continue;  // rational scale only
      ParsedPvFace f; Expression a;
      if (!match_face(factor, f, a) || have_face) return false;
      parsed = f; arg = a; have_face = true;
    }
  } else {
    return false;
  }
  if (!have_face) return false;
  if (parsed.order < 1 || parsed.order % 2 == 0 || parsed.order > kMaxPvTransOrder) return false;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 22u) return false;   // ascending [b, w0, v0, t0, s0, r0, q0, p, n, m, k, h, g, f, e, d, c, a]
  return !(*dense)[21].is_zero();   // a != 0: completing the twenty-first power
                                   // (shift y = x + c/(21a)) depresses to
                                   // a*y^21 + ... with Jacobian 21a*y^20 + ...
                                   // still non-constant (see above)
}

// [L-DEC-FUT-05 vicosaedic] Attempt (recognition only) for a
// SINGLE catalog face of odd order <= cap with a vicosaedic
// (degree-22) argument
// u = a*x^22 + c*x^21 + d*x^20 + e*x^19 + f*x^18 + g*x^17 + h*x^16 +
// k*x^15 + m*x^14 + n*x^13 + p*x^12 + q0*x^11 + r0*x^10 + s0*x^9 +
// t0*x^8 + v0*x^7 + w0*x^6 + z0*x^5 + a0*x^4 + b0*x^3 + c0*x^2 + d0*x + b
// (a != 0; the pure a*x^22+b case is c = d = e = f = g = h = k = m = n =
// p = q0 = r0 = s0 = t0 = v0 = w0 = z0 = a0 = b0 = c0 = d0 = 0),
// optionally times a rational scale. Completing the twenty-second
// power -- the shift y = x + c/(22a) that depresses the
// vicosaedic -- removes the x^21 term, reducing it to u =
// a*y^22 + p*y^20 + q*y^19 + r*y^18 + s*y^17 + t*y^16 + v*y^15 +
// w*y^14 + z*y^13 + d1*y^12 + e1*y^11 + f1*y^10 + g1*y^9 +
// h1*y^8 + i1*y^7 + j1*y^6 + k1*y^5 + l1*y^4 + m1*y^3 + n1*y^2 +
// p1*y + q1, so du/dy = 22a*y^21 + 20p*y^19 + 19q*y^18 + 18r*y^17 +
// 17s*y^16 + 16t*y^15 + 15v*y^14 + 14w*y^13 + 13z*y^12 +
// 12d1*y^11 + 11e1*y^10 + 10f1*y^9 + 9g1*y^8 + 8h1*y^7 +
// 7i1*y^6 + 6j1*y^5 + 5k1*y^4 + 4l1*y^3 + 3m1*y^2 + 2n1*y + p1 is
// NON-CONSTANT for every a != 0 (for pure a*x^22+b, dx/du =
// (1/(22a))*((u-b)/a)^(-21/22), a fractional power of u; for the
// general case y is a root of a degree-22 equation in u, not a
// rational function of u). The affine recurrences integrate
// face^n(u) (F'(u) = face^n(u)); after substitution the integrand
// is instead face^n(u) * dx/du, and differentiating any
// F(u)-candidate introduces (u-b)^(-43/22)-type terms the
// recurrences -- rational in sin/cos of u -- cannot absorb. Hence
// the substitution NEVER closes for a != 0: no F(hi)-F(lo) value
// in x is licensed. Returning true therefore means "attempted and
// did not close"; the caller refuses with a named NotSupported,
// never a value. Products and even/over-cap orders are outside
// this slice and fall through to the generic gate.
bool vicosaedic_single_face_attempt(const Expression& expression, const Expression& var) {
  ParsedPvFace parsed;
  Expression arg;
  const auto match_face = [&](const Expression& cand, ParsedPvFace& out, Expression& out_arg) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && cand.fn_kind() == FnKind::Tan &&
        ast_arg_count(cand) == 1) { out = {PvTransFaceKind::Tan, 1}; out_arg = ast_arg_at(cand, 0); return true; }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() && exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        switch (base.fn_kind()) {
          case FnKind::Tan: out = e > 0 ? ParsedPvFace{PvTransFaceKind::Tan, e}
                                        : ParsedPvFace{PvTransFaceKind::Cot, -e}; break;
          case FnKind::Cos: if (e < 0) { out = {PvTransFaceKind::Sec, -e}; break; } return false;
          case FnKind::Sin: if (e < 0) { out = {PvTransFaceKind::Csc, -e}; break; } return false;
          default: return false;
        }
        out_arg = ast_arg_at(base, 0);
        return true;
      }
    }
    return false;
  };
  bool have_face = false;
  if (match_face(expression, parsed, arg)) {
    have_face = true;
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors; canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.try_rational()) continue;  // rational scale only
      ParsedPvFace f; Expression a;
      if (!match_face(factor, f, a) || have_face) return false;
      parsed = f; arg = a; have_face = true;
    }
  } else {
    return false;
  }
  if (!have_face) return false;
  if (parsed.order < 1 || parsed.order % 2 == 0 || parsed.order > kMaxPvTransOrder) return false;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 23u) return false;   // ascending [b, w0, v0, t0, s0, r0, q0, p, n, m, k, h, g, f, e, d, c, a]
  return !(*dense)[22].is_zero();   // a != 0: completing the twenty-second power
                                   // (shift y = x + c/(22a)) depresses to
                                   // a*y^22 + ... with Jacobian 22a*y^21 + ...
                                   // still non-constant (see above)
}

// [L-DEC-FUT-05 unvicosaedic] Attempt (recognition only) for a
// SINGLE catalog face of odd order <= cap with an unvicosaedic
// (degree-23) argument
// u = a*x^23 + c*x^22 + d*x^21 + e*x^20 + f*x^19 + g*x^18 + h*x^17 +
// k*x^16 + m*x^15 + n*x^14 + p*x^13 + q0*x^12 + r0*x^11 + s0*x^10 +
// t0*x^9 + v0*x^8 + w0*x^7 + z0*x^6 + a0*x^5 + b0*x^4 + c0*x^3 +
// d0*x^2 + e0*x + b
// (a != 0; the pure a*x^23+b case is c = d = e = f = g = h = k = m = n =
// p = q0 = r0 = s0 = t0 = v0 = w0 = z0 = a0 = b0 = c0 = d0 = e0 = 0),
// optionally times a rational scale. Completing the twenty-third
// power -- the shift y = x + c/(23a) that depresses the
// unvicosaedic -- removes the x^22 term, reducing it to u =
// a*y^23 + p*y^21 + q*y^20 + r*y^19 + s*y^18 + t*y^17 + v*y^16 +
// w*y^15 + z*y^14 + d1*y^13 + e1*y^12 + f1*y^11 + g1*y^10 +
// h1*y^9 + i1*y^8 + j1*y^7 + k1*y^6 + l1*y^5 + m1*y^4 + n1*y^3 +
// p1*y^2 + q1*y + r1, so du/dy = 23a*y^22 + 21p*y^20 + 20q*y^19 +
// 19r*y^18 + 18s*y^17 + 17t*y^16 + 16v*y^15 + 15w*y^14 + 14z*y^13 +
// 13d1*y^12 + 12e1*y^11 + 11f1*y^10 + 10g1*y^9 + 9h1*y^8 +
// 8i1*y^7 + 7j1*y^6 + 6k1*y^5 + 5l1*y^4 + 4m1*y^3 + 3n1*y^2 +
// 2p1*y + q1 is NON-CONSTANT for every a != 0 (for pure
// a*x^23+b, dx/du = (1/(23a))*((u-b)/a)^(-22/23), a fractional
// power of u; for the general case y is a root of a degree-23
// equation in u, not a rational function of u). The affine
// recurrences integrate face^n(u) (F'(u) = face^n(u)); after
// substitution the integrand is instead face^n(u) * dx/du, and
// differentiating any F(u)-candidate introduces
// (u-b)^(-45/23)-type terms the recurrences -- rational in sin/cos
// of u -- cannot absorb. Hence the substitution NEVER closes for
// a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller
// refuses with a named NotSupported, never a value. Products and
// even/over-cap orders are outside this slice and fall through to
// the generic gate.
bool unvicosaedic_single_face_attempt(const Expression& expression, const Expression& var) {
  ParsedPvFace parsed;
  Expression arg;
  const auto match_face = [&](const Expression& cand, ParsedPvFace& out, Expression& out_arg) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && cand.fn_kind() == FnKind::Tan &&
        ast_arg_count(cand) == 1) { out = {PvTransFaceKind::Tan, 1}; out_arg = ast_arg_at(cand, 0); return true; }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() && exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        switch (base.fn_kind()) {
          case FnKind::Tan: out = e > 0 ? ParsedPvFace{PvTransFaceKind::Tan, e}
                                        : ParsedPvFace{PvTransFaceKind::Cot, -e}; break;
          case FnKind::Cos: if (e < 0) { out = {PvTransFaceKind::Sec, -e}; break; } return false;
          case FnKind::Sin: if (e < 0) { out = {PvTransFaceKind::Csc, -e}; break; } return false;
          default: return false;
        }
        out_arg = ast_arg_at(base, 0);
        return true;
      }
    }
    return false;
  };
  bool have_face = false;
  if (match_face(expression, parsed, arg)) {
    have_face = true;
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors; canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.try_rational()) continue;  // rational scale only
      ParsedPvFace f; Expression a;
      if (!match_face(factor, f, a) || have_face) return false;
      parsed = f; arg = a; have_face = true;
    }
  } else {
    return false;
  }
  if (!have_face) return false;
  if (parsed.order < 1 || parsed.order % 2 == 0 || parsed.order > kMaxPvTransOrder) return false;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 24u) return false;   // ascending [b, w0, v0, t0, s0, r0, q0, p, n, m, k, h, g, f, e, d, c, a]
  return !(*dense)[23].is_zero();   // a != 0: completing the twenty-third power
                                   // (shift y = x + c/(23a)) depresses to
                                   // a*y^23 + ... with Jacobian 23a*y^22 + ...
                                   // still non-constant (see above)
}

// [L-DEC-FUT-05 tetravicosaedic] Attempt (recognition only) for a
// SINGLE catalog face of odd order <= cap with a tetravicosaedic
// (degree-24) argument
// u = a*x^24 + c*x^23 + d*x^22 + e*x^21 + f*x^20 + g*x^19 + h*x^18 +
// k*x^17 + m*x^16 + n*x^15 + p*x^14 + q0*x^13 + r0*x^12 + s0*x^11 +
// t0*x^10 + v0*x^9 + w0*x^8 + z0*x^7 + a0*x^6 + b0*x^5 + c0*x^4 +
// d0*x^3 + e0*x^2 + f0*x + b
// (a != 0; the pure a*x^24+b case is c = d = e = f = g = h = k = m = n =
// p = q0 = r0 = s0 = t0 = v0 = w0 = z0 = a0 = b0 = c0 = d0 = e0 = f0 = 0),
// optionally times a rational scale. Completing the twenty-fourth
// power -- the shift y = x + c/(24a) that depresses the
// tetravicosaedic -- removes the x^23 term, reducing it to u =
// a*y^24 + p*y^22 + q*y^21 + r*y^20 + s*y^19 + t*y^18 + v*y^17 +
// w*y^16 + z*y^15 + d1*y^14 + e1*y^13 + f1*y^12 + g1*y^11 +
// h1*y^10 + i1*y^9 + j1*y^8 + k1*y^7 + l1*y^6 + m1*y^5 + n1*y^4 +
// p1*y^3 + q1*y^2 + r1*y + s1, so du/dy = 24a*y^23 + 22p*y^21 +
// 21q*y^20 + 20r*y^19 + 19s*y^18 + 18t*y^17 + 17v*y^16 + 16w*y^15 +
// 15z*y^14 + 14d1*y^13 + 13e1*y^12 + 12f1*y^11 + 11g1*y^10 +
// 10h1*y^9 + 9i1*y^8 + 8j1*y^7 + 7k1*y^6 + 6l1*y^5 + 5m1*y^4 +
// 4n1*y^3 + 3p1*y^2 + 2q1*y + r1 is NON-CONSTANT for every a != 0
// (for pure a*x^24+b, dx/du = (1/(24a))*((u-b)/a)^(-23/24), a
// fractional power of u; for the general case y is a root of a
// degree-24 equation in u, not a rational function of u). The
// affine recurrences integrate face^n(u) (F'(u) = face^n(u));
// after substitution the integrand is instead face^n(u) * dx/du,
// and differentiating any F(u)-candidate introduces
// (u-b)^(-47/24)-type terms the recurrences -- rational in sin/cos
// of u -- cannot absorb. Hence the substitution NEVER closes for
// a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller
// refuses with a named NotSupported, never a value. Products and
// even/over-cap orders are outside this slice and fall through to
// the generic gate.
bool tetravicosaedic_single_face_attempt(const Expression& expression, const Expression& var) {
  ParsedPvFace parsed;
  Expression arg;
  const auto match_face = [&](const Expression& cand, ParsedPvFace& out, Expression& out_arg) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && cand.fn_kind() == FnKind::Tan &&
        ast_arg_count(cand) == 1) { out = {PvTransFaceKind::Tan, 1}; out_arg = ast_arg_at(cand, 0); return true; }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() && exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        switch (base.fn_kind()) {
          case FnKind::Tan: out = e > 0 ? ParsedPvFace{PvTransFaceKind::Tan, e}
                                        : ParsedPvFace{PvTransFaceKind::Cot, -e}; break;
          case FnKind::Cos: if (e < 0) { out = {PvTransFaceKind::Sec, -e}; break; } return false;
          case FnKind::Sin: if (e < 0) { out = {PvTransFaceKind::Csc, -e}; break; } return false;
          default: return false;
        }
        out_arg = ast_arg_at(base, 0);
        return true;
      }
    }
    return false;
  };
  bool have_face = false;
  if (match_face(expression, parsed, arg)) {
    have_face = true;
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors; canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.try_rational()) continue;  // rational scale only
      ParsedPvFace f; Expression a;
      if (!match_face(factor, f, a) || have_face) return false;
      parsed = f; arg = a; have_face = true;
    }
  } else {
    return false;
  }
  if (!have_face) return false;
  if (parsed.order < 1 || parsed.order % 2 == 0 || parsed.order > kMaxPvTransOrder) return false;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 25u) return false;   // ascending [b, w0, v0, t0, s0, r0, q0, p, n, m, k, h, g, f, e, d, c, a]
  return !(*dense)[24].is_zero();   // a != 0: completing the twenty-fourth power
                                   // (shift y = x + c/(24a)) depresses to
                                   // a*y^24 + ... with Jacobian 24a*y^23 + ...
                                   // still non-constant (see above)
}

// [L-DEC-FUT-05 pentavigesimal] Attempt (recognition only) for a
// SINGLE catalog face of odd order <= cap with a pentavigesimal
// (degree-25) argument
// u = a*x^25 + c*x^24 + d*x^23 + e*x^22 + f*x^21 + g*x^20 + h*x^19 +
// k*x^18 + m*x^17 + n*x^16 + p*x^15 + q0*x^14 + r0*x^13 + s0*x^12 +
// t0*x^11 + v0*x^10 + w0*x^9 + z0*x^8 + a0*x^7 + b0*x^6 + c0*x^5 +
// d0*x^4 + e0*x^3 + f0*x^2 + g0*x + b
// (a != 0; the pure a*x^25+b case is c = d = e = f = g = h = k = m = n =
// p = q0 = r0 = s0 = t0 = v0 = w0 = z0 = a0 = b0 = c0 = d0 = e0 = f0 =
// g0 = 0), optionally times a rational scale. Completing the
// twenty-fifth power -- the shift y = x + c/(25a) that depresses
// the pentavigesimal -- removes the x^24 term, reducing it to u =
// a*y^25 + p*y^23 + q*y^22 + r*y^21 + s*y^20 + t*y^19 + v*y^18 +
// w*y^17 + z*y^16 + d1*y^15 + e1*y^14 + f1*y^13 + g1*y^12 +
// h1*y^11 + i1*y^10 + j1*y^9 + k1*y^8 + l1*y^7 + m1*y^6 + n1*y^5 +
// p1*y^4 + q1*y^3 + r1*y^2 + s1*y + t1, so du/dy = 25a*y^24 +
// 23p*y^22 + 22q*y^21 + 21r*y^20 + 20s*y^19 + 19t*y^18 +
// 18v*y^17 + 17w*y^16 + 16z*y^15 + 15d1*y^14 + 14e1*y^13 +
// 13f1*y^12 + 12g1*y^11 + 11h1*y^10 + 10i1*y^9 + 9j1*y^8 +
// 8k1*y^7 + 7l1*y^6 + 6m1*y^5 + 5n1*y^4 + 4p1*y^3 + 3q1*y^2 +
// 2r1*y + s1 is NON-CONSTANT for every a != 0 (for pure
// a*x^25+b, dx/du = (1/(25a))*((u-b)/a)^(-24/25), a fractional
// power of u; for the general case y is a root of a degree-25
// equation in u, not a rational function of u). The affine
// recurrences integrate face^n(u) (F'(u) = face^n(u)); after
// substitution the integrand is instead face^n(u) * dx/du, and
// differentiating any F(u)-candidate introduces
// (u-b)^(-49/25)-type terms the recurrences -- rational in sin/cos
// of u -- cannot absorb. Hence the substitution NEVER closes for
// a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller
// refuses with a named NotSupported, never a value. Products and
// even/over-cap orders are outside this slice and fall through to
// the generic gate.
bool pentavigesimal_single_face_attempt(const Expression& expression, const Expression& var) {
  ParsedPvFace parsed;
  Expression arg;
  const auto match_face = [&](const Expression& cand, ParsedPvFace& out, Expression& out_arg) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && cand.fn_kind() == FnKind::Tan &&
        ast_arg_count(cand) == 1) { out = {PvTransFaceKind::Tan, 1}; out_arg = ast_arg_at(cand, 0); return true; }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() && exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        switch (base.fn_kind()) {
          case FnKind::Tan: out = e > 0 ? ParsedPvFace{PvTransFaceKind::Tan, e}
                                        : ParsedPvFace{PvTransFaceKind::Cot, -e}; break;
          case FnKind::Cos: if (e < 0) { out = {PvTransFaceKind::Sec, -e}; break; } return false;
          case FnKind::Sin: if (e < 0) { out = {PvTransFaceKind::Csc, -e}; break; } return false;
          default: return false;
        }
        out_arg = ast_arg_at(base, 0);
        return true;
      }
    }
    return false;
  };
  bool have_face = false;
  if (match_face(expression, parsed, arg)) {
    have_face = true;
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors; canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.try_rational()) continue;  // rational scale only
      ParsedPvFace f; Expression a;
      if (!match_face(factor, f, a) || have_face) return false;
      parsed = f; arg = a; have_face = true;
    }
  } else {
    return false;
  }
  if (!have_face) return false;
  if (parsed.order < 1 || parsed.order % 2 == 0 || parsed.order > kMaxPvTransOrder) return false;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 26u) return false;   // ascending [b, w0, v0, t0, s0, r0, q0, p, n, m, k, h, g, f, e, d, c, a]
  return !(*dense)[25].is_zero();   // a != 0: completing the twenty-fifth power
                                   // (shift y = x + c/(25a)) depresses to
                                   // a*y^25 + ... with Jacobian 25a*y^24 + ...
                                   // still non-constant (see above)
}

// [L-DEC-FUT-05 quartic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with an even quartic argument
// u = a*x^4 + c*x^2 + b (a != 0; odd coefficients zero; the pure
// a*x^4+b case is c = 0), optionally times a rational scale. Set
// y = x^2 and complete the square in y: u = a*(y + c/(2a))^2 +
// (b - c^2/(4a)) =: a*z^2 + b', with z = y + c/(2a). Inverting
// that square gives y = z - c/(2a) with z = ((u-b')/a)^(1/2), and
// inverting y = x^2 gives the second square root x = (y)^(1/2):
// dx/du = 1/(4a*x*z) is a nested fractional power of u, not a
// rational function of u and not constant. For the pure case c = 0
// it collapses to dx/du = (1/(4a))*((u-b)/a)^(-3/4). The affine
// recurrences integrate face^n(u) (F'(u) = face^n(u)); after
// substitution the integrand is instead face^n(u)*dx/du, and
// differentiating any F(u) candidate introduces (u-b')^(-3/2)
// (and, for c != 0, nested-radical derivative) terms the
// recurrences -- rational in sin/cos of u -- cannot absorb. Hence
// the substitution NEVER closes for a != 0 (constant Jacobian
// would require a == 0, i.e. the affine slice above): no F(hi)-F(lo)
// value in x is licensed. Returning true therefore means
// "attempted and did not close"; the caller refuses with a named
// NotSupported, never a value. Products, odd-coefficient quartics
// (a*x^4 + c3*x^3 + ...) and even/over-cap orders are outside this
// slice and fall through to the generic gate.
bool quartic_single_face_attempt(const Expression& expression, const Expression& var) {
  ParsedPvFace parsed;
  Expression arg;
  const auto match_face = [&](const Expression& cand, ParsedPvFace& out, Expression& out_arg) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && cand.fn_kind() == FnKind::Tan &&
        ast_arg_count(cand) == 1) { out = {PvTransFaceKind::Tan, 1}; out_arg = ast_arg_at(cand, 0); return true; }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() && exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        switch (base.fn_kind()) {
          case FnKind::Tan: out = e > 0 ? ParsedPvFace{PvTransFaceKind::Tan, e}
                                        : ParsedPvFace{PvTransFaceKind::Cot, -e}; break;
          case FnKind::Cos: if (e < 0) { out = {PvTransFaceKind::Sec, -e}; break; } return false;
          case FnKind::Sin: if (e < 0) { out = {PvTransFaceKind::Csc, -e}; break; } return false;
          default: return false;
        }
        out_arg = ast_arg_at(base, 0);
        return true;
      }
    }
    return false;
  };
  bool have_face = false;
  if (match_face(expression, parsed, arg)) {
    have_face = true;
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors; canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.try_rational()) continue;  // rational scale only
      ParsedPvFace f; Expression a;
      if (!match_face(factor, f, a) || have_face) return false;
      parsed = f; arg = a; have_face = true;
    }
  } else {
    return false;
  }
  if (!have_face) return false;
  if (parsed.order < 1 || parsed.order % 2 == 0 || parsed.order > kMaxPvTransOrder) return false;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 5u) return false;   // ascending [b, 0, c, 0, a]
  return !(*dense)[4].is_zero() && (*dense)[1].is_zero() && (*dense)[3].is_zero();
}

// [L-DEC-FUT-05 quartic x-factor] Attempt (recognition only) for
// x * face1(a*x^4+c*x^2+b) * face2(...) * ... (>= 1 catalog faces
// on the SAME even quartic argument, odd net sin^p*cos^q order on
// every hitting lattice, optionally times a rational scale). Unlike
// the quadratic x-factor slice, the prefactor x does NOT cancel
// the Jacobian here: du = (4a*x^3+2c*x)*dx, so
// x*dx/du = 1/(4a*x^2+2c). For the pure case c = 0, x/(4a*x^3) =
// (1/(4a))*((u-b)/a)^(-1/2) -- a non-constant fractional power of
// u, the same obstruction as the bare quadratic face -- and for
// c != 0 the remaining factor involves x^2 = z - c/(2a) with
// z = ((u-b')/a)^(1/2), a nested square root. The integrand in u is
// therefore face-product(u) times a non-constant, non-rational
// function of u, and differentiating an F(u)-candidate introduces
// (u-b')^(-3/2)-type terms the recurrences cannot absorb. Hence
// this shape NEVER closes by the u-substitution: no F(hi)-F(lo)
// value in x is licensed. Returning true therefore means
// "attempted and did not close"; the caller refuses with a named
// NotSupported, never a value. (The x^3 prefactor WOULD cancel
// du for the pure a*x^4+b case; that distinct shape is handled
// separately by pv_transcendental_x3_quartic_factor. Even/over-cap
// nets and different arguments fall through to the generic gate.)
bool quartic_x_factor_attempt(const Expression& expression, const Expression& var) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return false;
  struct QuarticXFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, QuarticXFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = QuarticXFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = QuarticXFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  std::vector<QuarticXFace> faces;
  int x_factors = 0;
  for (const Expression& factor : factors) {
    if (factor.try_rational()) continue;  // rational scale only
    if (expr_equal(factor, var)) { ++x_factors; continue; }
    QuarticXFace f;
    if (!match_face(factor, f)) return false;
    faces.push_back(f);
  }
  if (faces.empty() || x_factors != 1) return false;
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return false;
  const auto dense = solver_detail::univariate_coeffs(faces[0].arg, var, Assumptions{});
  if (!dense || dense->size() != 5u || (*dense)[4].is_zero() || !(*dense)[1].is_zero() ||
      !(*dense)[3].is_zero())
    return false;   // ascending [b, 0, c, 0, a]: even quartic only
  long long p = 0;
  long long q = 0;
  for (const QuarticXFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return false;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return false;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  return cos_lattice || sin_lattice || both_lattice;   // odd net only; even falls through
}

/**
 * @details [DEC-55 / SHC-078 fatia-i] Guard fail-closed da FTC para a malha de polos TRANSCENDENTAIS da catalogação (tan, recíprocos de sin/cos/tan — zeros em π/2+kπ e kπ, invisíveis à varredura de raízes RACIONAIS).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note S1 do AUDITOR ciclo-12: ∫₀²tan saía Closed = −log(cos 2) atravessando o polo π/2 ∈ (0,2) — a impropria DIVERGE. DEC-55 vincula: Closed só com continuidade-no-fechado PROVADA; interseção provada com ordem inteira ⇒ Divergent (mesmo canal honesto do gate CAL-001); não-decidido na enclausuração exata de π ⇒ RECUSA-NOMEADA NotSupported (ConditionalUnchecked foi REJEITADO para esta classe; amostragem-probabilística VETADA).
 */
std::optional<IntegrationResult> transcendental_pole_gate(const Expression& expression,
                                                          const Expression& var,
                                                          const Rational& lower,
                                                          const Rational& upper,
                                                          bool principal_value_opt_in) {
  // [L-DEC-FUT-05 x-factor] PV opt-in only: x * face1(a*x^2+b) *
  // face2(a*x^2+b) * ... closes via du = 2a*x*dx (the x cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x_factor). Decided outcomes mirror the PV Pole
  // branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x_factor = pv_transcendental_x_factor(expression, var, lower, upper)) {
      if (x_factor->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x_factor->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x_factor->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 quartic x^3-factor] PV opt-in only: x^3 * face1(a*x^4+b) *
  // face2(a*x^4+b) * ... closes via du = 4a*x^3*dx (the x^3 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x3_quartic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and
  // reaches the generic gate.
  if (principal_value_opt_in) {
    if (const auto x3_quartic = pv_transcendental_x3_quartic_factor(expression, var, lower, upper)) {
      if (x3_quartic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x3_quartic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x3_quartic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 quintic x^4-factor] PV opt-in only: x^4 * face1(a*x^5+b) *
  // face2(a*x^5+b) * ... closes via du = 5a*x^4*dx (the x^4 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x4_quintic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and
  // reaches the generic gate.
  if (principal_value_opt_in) {
    if (const auto x4_quintic = pv_transcendental_x4_quintic_factor(expression, var, lower, upper)) {
      if (x4_quintic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x4_quintic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x4_quintic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 sextic x^5-factor] PV opt-in only: x^5 * face1(a*x^6+b) *
  // face2(a*x^6+b) * ... closes via du = 6a*x^5*dx (the x^5 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x5_sextic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and
  // reaches the generic gate.
  if (principal_value_opt_in) {
    if (const auto x5_sextic = pv_transcendental_x5_sextic_factor(expression, var, lower, upper)) {
      if (x5_sextic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x5_sextic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x5_sextic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 septic x^6-factor] PV opt-in only: x^6 * face1(a*x^7+b) *
  // face2(a*x^7+b) * ... closes via du = 7a*x^6*dx (the x^6 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x6_septic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and
  // reaches the generic gate.
  if (principal_value_opt_in) {
    if (const auto x6_septic = pv_transcendental_x6_septic_factor(expression, var, lower, upper)) {
      if (x6_septic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x6_septic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x6_septic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 octic x^7-factor] PV opt-in only: x^7 * face1(a*x^8+b) *
  // face2(a*x^8+b) * ... closes via du = 8a*x^7*dx (the x^7 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x7_octic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and
  // reaches the generic gate.
  if (principal_value_opt_in) {
    if (const auto x7_octic = pv_transcendental_x7_octic_factor(expression, var, lower, upper)) {
      if (x7_octic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x7_octic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x7_octic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 nonic x^8-factor] PV opt-in only: x^8 * face1(a*x^9+b) *
  // face2(a*x^9+b) * ... closes via du = 9a*x^8*dx (the x^8 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x8_nonic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and
  // reaches the generic gate.
  if (principal_value_opt_in) {
    if (const auto x8_nonic = pv_transcendental_x8_nonic_factor(expression, var, lower, upper)) {
      if (x8_nonic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x8_nonic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x8_nonic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 decic x^9-factor] PV opt-in only: x^9 * face1(a*x^10+b) *
  // face2(a*x^10+b) * ... closes via du = 10a*x^9*dx (the x^9 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x9_decic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and
  // reaches the generic gate.
  if (principal_value_opt_in) {
    if (const auto x9_decic = pv_transcendental_x9_decic_factor(expression, var, lower, upper)) {
      if (x9_decic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x9_decic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x9_decic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 undecic x^10-factor] PV opt-in only: x^10 * face1(a*x^11+b) *
  // face2(a*x^11+b) * ... closes via du = 11a*x^10*dx (the x^10 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x10_undecic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x10_undecic = pv_transcendental_x10_undecic_factor(expression, var, lower, upper)) {
      if (x10_undecic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x10_undecic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x10_undecic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 dodecic x^11-factor] PV opt-in only: x^11 * face1(a*x^12+b) *
  // face2(a*x^12+b) * ... closes via du = 12a*x^11*dx (the x^11 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x11_dodecic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x11_dodecic = pv_transcendental_x11_dodecic_factor(expression, var, lower, upper)) {
      if (x11_dodecic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x11_dodecic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x11_dodecic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 tridecic x^12-factor] PV opt-in only: x^12 * face1(a*x^13+b) *
  // face2(a*x^13+b) * ... closes via du = 13a*x^12*dx (the x^12 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x12_tridecic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x12_tridecic = pv_transcendental_x12_tridecic_factor(expression, var, lower, upper)) {
      if (x12_tridecic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x12_tridecic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x12_tridecic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 tetradecic x^13-factor] PV opt-in only: x^13 * face1(a*x^14+b) *
  // face2(a*x^14+b) * ... closes via du = 14a*x^13*dx (the x^13 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x13_tetradecic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x13_tetradecic = pv_transcendental_x13_tetradecic_factor(expression, var, lower, upper)) {
      if (x13_tetradecic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x13_tetradecic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x13_tetradecic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 pentadecic x^14-factor] PV opt-in only: x^14 * face1(a*x^15+b) *
  // face2(a*x^15+b) * ... closes via du = 15a*x^14*dx (the x^14 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x14_pentadecic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x14_pentadecic = pv_transcendental_x14_pentadecic_factor(expression, var, lower, upper)) {
      if (x14_pentadecic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x14_pentadecic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x14_pentadecic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 hexadecic x^15-factor] PV opt-in only: x^15 * face1(a*x^16+b) *
  // face2(a*x^16+b) * ... closes via du = 16a*x^15*dx (the x^15 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x15_hexadecic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x15_hexadecic = pv_transcendental_x15_hexadecic_factor(expression, var, lower, upper)) {
      if (x15_hexadecic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x15_hexadecic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x15_hexadecic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 heptadecic x^16-factor] PV opt-in only: x^16 * face1(a*x^17+b) *
  // face2(a*x^17+b) * ... closes via du = 17a*x^16*dx (the x^16 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x16_heptadecic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x16_heptadecic = pv_transcendental_x16_heptadecic_factor(expression, var, lower, upper)) {
      if (x16_heptadecic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x16_heptadecic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x16_heptadecic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 octodecic x^17-factor] PV opt-in only: x^17 * face1(a*x^18+b) *
  // face2(a*x^18+b) * ... closes via du = 18a*x^17*dx (the x^17 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x17_octodecic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x17_octodecic = pv_transcendental_x17_octodecic_factor(expression, var, lower, upper)) {
      if (x17_octodecic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x17_octodecic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x17_octodecic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 enneadecic x^18-factor] PV opt-in only: x^18 * face1(a*x^19+b) *
  // face2(a*x^19+b) * ... closes via du = 19a*x^18*dx (the x^18 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x18_enneadecic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x18_enneadecic = pv_transcendental_x18_enneadecic_factor(expression, var, lower, upper)) {
      if (x18_enneadecic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x18_enneadecic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x18_enneadecic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 icosaedic x^19-factor] PV opt-in only: x^19 * face1(a*x^20+b) *
  // face2(a*x^20+b) * ... closes via du = 20a*x^19*dx (the x^19 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x19_icosaedic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x19_icosaedic = pv_transcendental_x19_icosaedic_factor(expression, var, lower, upper)) {
      if (x19_icosaedic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x19_icosaedic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x19_icosaedic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 unicosaedic x^20-factor] PV opt-in only: x^20 * face1(a*x^21+b) *
  // face2(a*x^21+b) * ... closes via du = 21a*x^20*dx (the x^20 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x20_unicosaedic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x20_unicosaedic = pv_transcendental_x20_unicosaedic_factor(expression, var, lower, upper)) {
      if (x20_unicosaedic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x20_unicosaedic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x20_unicosaedic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 vicosaedic x^21-factor] PV opt-in only: x^21 * face1(a*x^22+b) *
  // face2(a*x^22+b) * ... closes via du = 22a*x^21*dx (the x^21 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x21_vicosaedic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x21_vicosaedic = pv_transcendental_x21_vicosaedic_factor(expression, var, lower, upper)) {
      if (x21_vicosaedic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x21_vicosaedic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x21_vicosaedic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 unvicosaedic x^22-factor] PV opt-in only: x^22 * face1(a*x^23+b) *
  // face2(a*x^23+b) * ... closes via du = 23a*x^22*dx (the x^22 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x22_unvicosaedic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x22_unvicosaedic = pv_transcendental_x22_unvicosaedic_factor(expression, var, lower, upper)) {
      if (x22_unvicosaedic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x22_unvicosaedic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x22_unvicosaedic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 tetravicosaedic x^23-factor] PV opt-in only: x^23 * face1(a*x^24+b) *
  // face2(a*x^24+b) * ... closes via du = 24a*x^23*dx (the x^23 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x23_tetravicosaedic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x23_tetravicosaedic = pv_transcendental_x23_tetravicosaedic_factor(expression, var, lower, upper)) {
      if (x23_tetravicosaedic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x23_tetravicosaedic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x23_tetravicosaedic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 pentavigesimal x^24-factor] PV opt-in only: x^24 * face1(a*x^25+b) *
  // face2(a*x^25+b) * ... closes via du = 25a*x^24*dx (the x^24 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x24_pentavigesimal_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x24_pentavigesimal = pv_transcendental_x24_pentavigesimal_factor(expression, var, lower, upper)) {
      if (x24_pentavigesimal->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x24_pentavigesimal->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x24_pentavigesimal->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 quadratic] PV opt-in only: a single odd-order face on a
  // general quadratic argument a*x^2+c*x+b is attempted
  // (quadratic_single_face_attempt) and the substitution provably does
  // not close (completing the square gives u = a*y^2+b' with
  // y = x+c/(2a); the non-constant Jacobian (u-b')^(-1/2)); refuse by
  // name here, before the affine-only lattice verdict would answer the
  // same status with a generic reason. The default (no-PV) channel is
  // untouched: it reaches the generic gate.
  if (principal_value_opt_in && quadratic_single_face_attempt(expression, var)) {
    TRACE_STEP("integration/dec_fut05_quadratic_no_close", expression, Expression(),
               "[L-DEC-FUT-05] quadratic single face: substitution u = a*x^2+c*x+b does not close "
               "(completing the square: u = a*(x+c/(2a))^2 + const, Jacobian dx/du is "
               "(u-const)^(-1/2) in u, not constant; the face recurrences do not absorb the "
               "(u-const)^(-3/2) terms) - named NotSupported refusal, no F(hi)-F(lo) "
               "value published in x");
    return missing(FailureKind::NotSupported);
  }
  // [L-DEC-FUT-05 cubic] PV opt-in only: a single odd-order face on a
  // cubic argument a*x^3+c2*x^2+c1*x+b is attempted
  // (cubic_single_face_attempt) and the substitution provably does
  // not close (completing the cube depresses to a*y^3+p*y+q with
  // Jacobian 3a*y^2+p, non-constant; for pure a*x^3+b, dx/du is the
  // fractional power ((u-b)/a)^(-2/3)); refuse by name here, before
  // the affine-only lattice verdict would answer the same status with
  // a generic reason. The default (no-PV) channel is untouched.
  if (principal_value_opt_in && cubic_single_face_attempt(expression, var)) {
    TRACE_STEP("integration/dec_fut05_cubic_no_close", expression, Expression(),
               "[L-DEC-FUT-05] cubic single face: substitution u = a*x^3+c2*x^2+c1*x+b "
               "does not close (completing the cube: u = a*y^3+p*y+q, Jacobian "
               "du/dy = 3a*y^2+p is non-constant in u; the face recurrences do not "
               "absorb the (3a*y^2+p)^(-2) terms) - named NotSupported refusal, no "
               "F(hi)-F(lo) value published in x");
    return missing(FailureKind::NotSupported);
  }
  // [L-DEC-FUT-05 quartic] PV opt-in only: a single odd-order face on
  // an even quartic argument a*x^4+c*x^2+b is attempted
  // (quartic_single_face_attempt) and the substitution provably does
  // not close (completing the square in y=x^2 gives u = a*z^2+b' with
  // z = y+c/(2a); inverting the two square roots leaves dx/du a
  // nested fractional power of u, (u-b)^(-3/4) for the pure case);
  // refuse by name here, before the affine-only lattice verdict
  // would answer the same status with a generic reason. The default
  // (no-PV) channel is untouched.
  if (principal_value_opt_in && quartic_single_face_attempt(expression, var)) {
    TRACE_STEP("integration/dec_fut05_quartic_no_close", expression, Expression(),
               "[L-DEC-FUT-05] quartic single face: substitution u = a*x^4+c*x^2+b does "
               "not close (completing the square in y=x^2: u = a*(y+c/(2a))^2+const, "
               "Jacobian dx/du is a nested fractional power of u, (u-const)^(-3/4) for "
               "c=0; the face recurrences do not absorb the (u-const)^(-3/2) terms) - "
               "named NotSupported refusal, no F(hi)-F(lo) value published in x");
    return missing(FailureKind::NotSupported);
  }
  // [L-DEC-FUT-05 quartic x-factor] PV opt-in only: x * faces on an
  // even quartic argument a*x^4+c*x^2+b is attempted
  // (quartic_x_factor_attempt) and the substitution provably does not
  // close either: du = (4a*x^3+2c*x)*dx, so x does not cancel the
  // Jacobian -- x*dx/du = 1/(4a*x^2+2c) is (1/(4a))*((u-b)/a)^(-1/2)
  // for the pure case, a non-constant fractional power of u. Refuse
  // by name here; the default (no-PV) channel is untouched.
  if (principal_value_opt_in && quartic_x_factor_attempt(expression, var)) {
    TRACE_STEP("integration/dec_fut05_quartic_x_factor_no_close", expression, Expression(),
               "[L-DEC-FUT-05] quartic x-factor: substitution u = a*x^4+c*x^2+b does not "
               "close for x*face(u) (du = (4a*x^3+2c*x)*dx, x*dx/du = 1/(4a*x^2+2c) is "
               "(u-const)^(-1/2)-like in u, not constant; the face recurrences do not "
               "absorb the (u-const)^(-3/2) terms) - named NotSupported refusal, no "
               "F(hi)-F(lo) value published in x");
    return missing(FailureKind::NotSupported);
  }
  // [L-DEC-FUT-05 quintic] PV opt-in only: a single odd-order face on
  // a quintic argument a*x^5+c*x^4+... is attempted
  // (quintic_single_face_attempt) and the substitution provably does
  // not close (completing the fifth power shifts y = x+c/(5a) to
  // u = a*y^5+p*y^3+q*y^2+r*y+s with Jacobian 5a*y^4+...; for pure
  // a*x^5+b, dx/du is (u-b)^(-4/5)); refuse by name here, before the
  // affine-only lattice verdict would answer the same status with a
  // generic reason. The default (no-PV) channel is untouched.
  if (principal_value_opt_in && quintic_single_face_attempt(expression, var)) {
    TRACE_STEP("integration/dec_fut05_quintic_no_close", expression, Expression(),
               "[L-DEC-FUT-05] quintic single face: substitution u = a*x^5+c*x^4+... does "
               "not close (completing the fifth power: u = a*(x+c/(5a))^5+lower terms, "
               "Jacobian dx/du is (u-const)^(-4/5)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-9/5) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x");
    return missing(FailureKind::NotSupported);
  }
  // [L-DEC-FUT-05 sextic] PV opt-in only: a single odd-order face on a
  // sextic argument a*x^6+c*x^5+... is attempted
  // (sextic_single_face_attempt) and the substitution provably does
  // not close (completing the sixth power shifts y = x+c/(6a) to
  // u = a*y^6+p*y^4+... with Jacobian 6a*y^5+...; for pure
  // a*x^6+b, dx/du is (u-b)^(-5/6)); refuse by name here, before the
  // affine-only lattice verdict would answer the same status with a
  // generic reason. The default (no-PV) channel is untouched.
  if (principal_value_opt_in && sextic_single_face_attempt(expression, var)) {
    TRACE_STEP("integration/dec_fut05_sextic_no_close", expression, Expression(),
               "[L-DEC-FUT-05] sextic single face: substitution u = a*x^6+c*x^5+... does "
               "not close (completing the sixth power: u = a*(x+c/(6a))^6+lower terms, "
               "Jacobian dx/du is (u-const)^(-5/6)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-11/6) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x");
    return missing(FailureKind::NotSupported);
  }
  // [L-DEC-FUT-05 septic] PV opt-in only: a single odd-order face on a
  // septic argument a*x^7+c*x^6+... is attempted
  // (septic_single_face_attempt) and the substitution provably does
  // not close (completing the seventh power shifts y = x+c/(7a) to
  // u = a*y^7+p*y^5+... with Jacobian 7a*y^6+...; for pure
  // a*x^7+b, dx/du is (u-b)^(-6/7)); refuse by name here, before the
  // affine-only lattice verdict would answer the same status with a
  // generic reason. The default (no-PV) channel is untouched.
  if (principal_value_opt_in && septic_single_face_attempt(expression, var)) {
    TRACE_STEP("integration/dec_fut05_septic_no_close", expression, Expression(),
               "[L-DEC-FUT-05] septic single face: substitution u = a*x^7+c*x^6+... does "
               "not close (completing the seventh power: u = a*(x+c/(7a))^7+lower terms, "
               "Jacobian dx/du is (u-const)^(-6/7)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-13/7) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x");
    return missing(FailureKind::NotSupported);
  }
  // [L-DEC-FUT-05 octic] PV opt-in only: a single odd-order face on an
  // octic argument a*x^8+c*x^7+... is attempted
  // (octic_single_face_attempt) and the substitution provably does
  // not close (completing the eighth power shifts y = x+c/(8a) to
  // u = a*y^8+p*y^6+... with Jacobian 8a*y^7+...; for pure
  // a*x^8+b, dx/du is (u-b)^(-7/8)); refuse by name here, before the
  // affine-only lattice verdict would answer the same status with a
  // generic reason. The default (no-PV) channel is untouched.
  if (principal_value_opt_in && octic_single_face_attempt(expression, var)) {
    TRACE_STEP("integration/dec_fut05_octic_no_close", expression, Expression(),
               "[L-DEC-FUT-05] octic single face: substitution u = a*x^8+c*x^7+... does "
               "not close (completing the eighth power: u = a*(x+c/(8a))^8+lower terms, "
               "Jacobian dx/du is (u-const)^(-7/8)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-15/8) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x");
    return missing(FailureKind::NotSupported);
  }
  // [L-DEC-FUT-05 nonic] PV opt-in only: a single odd-order face on a
  // nonic (degree-9) argument a*x^9+c*x^8+... is attempted
  // (nonic_single_face_attempt) and the substitution provably does
  // not close (completing the ninth power shifts y = x+c/(9a) to
  // u = a*y^9+p*y^7+... with Jacobian 9a*y^8+...; for pure
  // a*x^9+b, dx/du is (u-b)^(-8/9)); refuse by name here, before the
  // affine-only lattice verdict would answer the same status with a
  // generic reason. The default (no-PV) channel is untouched.
  if (principal_value_opt_in && nonic_single_face_attempt(expression, var)) {
    TRACE_STEP("integration/dec_fut05_nonic_no_close", expression, Expression(),
               "[L-DEC-FUT-05] nonic (degree-9) single face: substitution u = a*x^9+c*x^8+... "
               "does not close (completing the ninth power: u = a*(x+c/(9a))^9+lower terms, "
               "Jacobian dx/du is (u-const)^(-8/9)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-17/9) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x");
    return missing(FailureKind::NotSupported);
  }
  // [L-DEC-FUT-05 decic] PV opt-in only: a single odd-order face on a
  // decic (degree-10) argument a*x^10+c*x^9+... is attempted
  // (decic_single_face_attempt) and the substitution provably does
  // not close (completing the tenth power shifts y = x+c/(10a) to
  // u = a*y^10+p*y^8+... with Jacobian 10a*y^9+...; for pure
  // a*x^10+b, dx/du is (u-b)^(-9/10)); refuse by name here, before the
  // affine-only lattice verdict would answer the same status with a
  // generic reason. The default (no-PV) channel is untouched.
  if (principal_value_opt_in && decic_single_face_attempt(expression, var)) {
    TRACE_STEP("integration/dec_fut05_decic_no_close", expression, Expression(),
               "[L-DEC-FUT-05] decic (degree-10) single face: substitution u = a*x^10+c*x^9+... "
               "does not close (completing the tenth power: u = a*(x+c/(10a))^10+lower terms, "
               "Jacobian dx/du is (u-const)^(-9/10)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-19/10) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x");
    return missing(FailureKind::NotSupported);
  }
  // [L-DEC-FUT-05 undecic] PV opt-in only: a single odd-order face on an
  // undecic (degree-11) argument a*x^11+c*x^10+... is attempted
  // (undecic_single_face_attempt) and the substitution provably does
  // not close (completing the eleventh power shifts y = x+c/(11a) to
  // u = a*y^11+q*y^9+... with Jacobian 11a*y^10+...; for pure
  // a*x^11+b, dx/du is (u-b)^(-10/11)); refuse by name here, before the
  // affine-only lattice verdict would answer the same status with a
  // generic reason. The default (no-PV) channel is untouched.
  if (principal_value_opt_in && undecic_single_face_attempt(expression, var)) {
    TRACE_STEP("integration/dec_fut05_undecic_no_close", expression, Expression(),
               "[L-DEC-FUT-05] undecic (degree-11) single face: substitution u = a*x^11+c*x^10+... "
               "does not close (completing the eleventh power: u = a*(x+c/(11a))^11+lower terms, "
               "Jacobian dx/du is (u-const)^(-10/11)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-21/11) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x");
    return missing(FailureKind::NotSupported);
  }
  // [L-DEC-FUT-05 dodecic] PV opt-in only: a single odd-order face on a
  // dodecic (degree-12) argument a*x^12+c*x^11+... is attempted
  // (dodecic_single_face_attempt) and the substitution provably does
  // not close (completing the twelfth power shifts y = x+c/(12a) to
  // u = a*y^12+q*y^10+... with Jacobian 12a*y^11+...; for pure
  // a*x^12+b, dx/du is (u-b)^(-11/12)); refuse by name here, before the
  // affine-only lattice verdict would answer the same status with a
  // generic reason. The default (no-PV) channel is untouched.
  if (principal_value_opt_in && dodecic_single_face_attempt(expression, var)) {
    TRACE_STEP("integration/dec_fut05_dodecic_no_close", expression, Expression(),
               "[L-DEC-FUT-05] dodecic (degree-12) single face: substitution u = a*x^12+c*x^11+... "
               "does not close (completing the twelfth power: u = a*(x+c/(12a))^12+lower terms, "
               "Jacobian dx/du is (u-const)^(-11/12)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-23/12) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x");
    return missing(FailureKind::NotSupported);
  }
  // [L-DEC-FUT-05 tridecic] PV opt-in only: a single odd-order face on a
  // tridecic (degree-13) argument a*x^13+c*x^12+... is attempted
  // (tridecic_single_face_attempt) and the substitution provably does
  // not close (completing the thirteenth power shifts y = x+c/(13a) to
  // u = a*y^13+q*y^11+... with Jacobian 13a*y^12+...; for pure
  // a*x^13+b, dx/du is (u-b)^(-12/13)); refuse by name here, before the
  // affine-only lattice verdict would answer the same status with a
  // generic reason. The default (no-PV) channel is untouched.
  if (principal_value_opt_in && tridecic_single_face_attempt(expression, var)) {
    TRACE_STEP("integration/dec_fut05_tridecic_no_close", expression, Expression(),
               "[L-DEC-FUT-05] tridecic (degree-13) single face: substitution u = a*x^13+c*x^12+... "
               "does not close (completing the thirteenth power: u = a*(x+c/(13a))^13+lower terms, "
               "Jacobian dx/du is (u-const)^(-12/13)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-25/13) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x");
    return missing(FailureKind::NotSupported);
  }
  // [L-DEC-FUT-05 tetradecic] PV opt-in only: a single odd-order face on a
  // tetradecic (degree-14) argument a*x^14+c*x^13+... is attempted
  // (tetradecic_single_face_attempt) and the substitution provably does
  // not close (completing the fourteenth power shifts y = x+c/(14a) to
  // u = a*y^14+q*y^12+... with Jacobian 14a*y^13+...; for pure
  // a*x^14+b, dx/du is (u-b)^(-13/14)); refuse by name here, before the
  // affine-only lattice verdict would answer the same status with a
  // generic reason. The default (no-PV) channel is untouched.
  if (principal_value_opt_in && tetradecic_single_face_attempt(expression, var)) {
    TRACE_STEP("integration/dec_fut05_tetradecic_no_close", expression, Expression(),
               "[L-DEC-FUT-05] tetradecic (degree-14) single face: substitution u = a*x^14+c*x^13+... "
               "does not close (completing the fourteenth power: u = a*(x+c/(14a))^14+lower terms, "
               "Jacobian dx/du is (u-const)^(-13/14)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-27/14) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x");
    return missing(FailureKind::NotSupported);
  }
  // [L-DEC-FUT-05 pentadecic] PV opt-in only: a single odd-order face on a
  // pentadecic (degree-15) argument a*x^15+c*x^14+... is attempted
  // (pentadecic_single_face_attempt) and the substitution provably does
  // not close (completing the fifteenth power shifts y = x+c/(15a) to
  // u = a*y^15+q*y^13+... with Jacobian 15a*y^14+...; for pure
  // a*x^15+b, dx/du is (u-b)^(-14/15)); refuse by name here, before the
  // affine-only lattice verdict would answer the same status with a
  // generic reason. The default (no-PV) channel is untouched.
  if (principal_value_opt_in && pentadecic_single_face_attempt(expression, var)) {
    TRACE_STEP("integration/dec_fut05_pentadecic_no_close", expression, Expression(),
               "[L-DEC-FUT-05] pentadecic (degree-15) single face: substitution u = a*x^15+c*x^14+... "
               "does not close (completing the fifteenth power: u = a*(x+c/(15a))^15+lower terms, "
               "Jacobian dx/du is (u-const)^(-14/15)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-29/15) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x");
    return missing(FailureKind::NotSupported);
  }
  // [L-DEC-FUT-05 hexadecic] PV opt-in only: a single odd-order face on a
  // hexadecic (degree-16) argument a*x^16+c*x^15+... is attempted
  // (hexadecic_single_face_attempt) and the substitution provably does
  // not close (completing the sixteenth power shifts y = x+c/(16a) to
  // u = a*y^16+q*y^14+... with Jacobian 16a*y^15+...; for pure
  // a*x^16+b, dx/du is (u-b)^(-15/16)); refuse by name here, before the
  // affine-only lattice verdict would answer the same status with a
  // generic reason. The default (no-PV) channel is untouched.
  if (principal_value_opt_in && hexadecic_single_face_attempt(expression, var)) {
    TRACE_STEP("integration/dec_fut05_hexadecic_no_close", expression, Expression(),
               "[L-DEC-FUT-05] hexadecic (degree-16) single face: substitution u = a*x^16+c*x^15+... "
               "does not close (completing the sixteenth power: u = a*(x+c/(16a))^16+lower terms, "
               "Jacobian dx/du is (u-const)^(-15/16)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-31/16) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x");
    return missing(FailureKind::NotSupported);
  }
  // [L-DEC-FUT-05 heptadecic] PV opt-in only: a single odd-order face on a
  // heptadecic (degree-17) argument a*x^17+c*x^16+... is attempted
  // (heptadecic_single_face_attempt) and the substitution provably does
  // not close (completing the seventeenth power shifts y = x+c/(17a) to
  // u = a*y^17+q*y^15+... with Jacobian 17a*y^16+...; for pure
  // a*x^17+b, dx/du is (u-b)^(-16/17)); refuse by name here, before the
  // affine-only lattice verdict would answer the same status with a
  // generic reason. The default (no-PV) channel is untouched.
  if (principal_value_opt_in && heptadecic_single_face_attempt(expression, var)) {
    TRACE_STEP("integration/dec_fut05_heptadecic_no_close", expression, Expression(),
               "[L-DEC-FUT-05] heptadecic (degree-17) single face: substitution u = a*x^17+c*x^16+... "
               "does not close (completing the seventeenth power: u = a*(x+c/(17a))^17+lower terms, "
               "Jacobian dx/du is (u-const)^(-16/17)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-33/17) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x");
    return missing(FailureKind::NotSupported);
  }
  // [L-DEC-FUT-05 octodecic] PV opt-in only: a single odd-order face on a
  // octodecic (degree-18) argument a*x^18+c*x^17+... is attempted
  // (octodecic_single_face_attempt) and the substitution provably does
  // not close (completing the eighteenth power shifts y = x+c/(18a) to
  // u = a*y^18+q*y^16+... with Jacobian 18a*y^17+...; for pure
  // a*x^18+b, dx/du is (u-b)^(-17/18)); refuse by name here, before the
  // affine-only lattice verdict would answer the same status with a
  // generic reason. The default (no-PV) channel is untouched.
  if (principal_value_opt_in && octodecic_single_face_attempt(expression, var)) {
    TRACE_STEP("integration/dec_fut05_octodecic_no_close", expression, Expression(),
               "[L-DEC-FUT-05] octodecic (degree-18) single face: substitution u = a*x^18+c*x^17+... "
               "does not close (completing the eighteenth power: u = a*(x+c/(18a))^18+lower terms, "
               "Jacobian dx/du is (u-const)^(-17/18)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-35/18) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x");
    return missing(FailureKind::NotSupported);
  }
  // [L-DEC-FUT-05 enneadecic] PV opt-in only: a single odd-order face on a
  // enneadecic (degree-18) argument a*x^19+c*x^18+... is attempted
  // (enneadecic_single_face_attempt) and the substitution provably does
  // not close (completing the nineteenth power shifts y = x+c/(19a) to
  // u = a*y^18+q*y^16+... with Jacobian 19a*y^17+...; for pure
  // a*x^19+b, dx/du is (u-b)^(-18/19)); refuse by name here, before the
  // affine-only lattice verdict would answer the same status with a
  // generic reason. The default (no-PV) channel is untouched.
  if (principal_value_opt_in && enneadecic_single_face_attempt(expression, var)) {
    TRACE_STEP("integration/dec_fut05_enneadecic_no_close", expression, Expression(),
               "[L-DEC-FUT-05] enneadecic (degree-18) single face: substitution u = a*x^19+c*x^18+... "
               "does not close (completing the nineteenth power: u = a*(x+c/(19a))^18+lower terms, "
               "Jacobian dx/du is (u-const)^(-18/19)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-37/19) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x");
    return missing(FailureKind::NotSupported);
  }
  // [L-DEC-FUT-05 icosaedic] PV opt-in only: a single odd-order face on a
  // icosaedic (degree-18) argument a*x^20+c*x^19+... is attempted
  // (icosaedic_single_face_attempt) and the substitution provably does
  // not close (completing the twentieth power shifts y = x+c/(20a) to
  // u = a*y^18+q*y^16+... with Jacobian 20a*y^17+...; for pure
  // a*x^20+b, dx/du is (u-b)^(-19/20)); refuse by name here, before the
  // affine-only lattice verdict would answer the same status with a
  // generic reason. The default (no-PV) channel is untouched.
  if (principal_value_opt_in && icosaedic_single_face_attempt(expression, var)) {
    TRACE_STEP("integration/dec_fut05_icosaedic_no_close", expression, Expression(),
               "[L-DEC-FUT-05] icosaedic (degree-18) single face: substitution u = a*x^20+c*x^19+... "
               "does not close (completing the twentieth power: u = a*(x+c/(20a))^18+lower terms, "
               "Jacobian dx/du is (u-const)^(-19/20)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-39/20) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x");
    return missing(FailureKind::NotSupported);
  }
  // [L-DEC-FUT-05 unicosaedic] PV opt-in only: a single odd-order face on a
  // unicosaedic (degree-18) argument a*x^21+c*x^20+... is attempted
  // (unicosaedic_single_face_attempt) and the substitution provably does
  // not close (completing the twenty-first power shifts y = x+c/(21a) to
  // u = a*y^18+q*y^16+... with Jacobian 21a*y^17+...; for pure
  // a*x^21+b, dx/du is (u-b)^(-20/21)); refuse by name here, before the
  // affine-only lattice verdict would answer the same status with a
  // generic reason. The default (no-PV) channel is untouched.
  if (principal_value_opt_in && unicosaedic_single_face_attempt(expression, var)) {
    TRACE_STEP("integration/dec_fut05_unicosaedic_no_close", expression, Expression(),
               "[L-DEC-FUT-05] unicosaedic (degree-18) single face: substitution u = a*x^21+c*x^20+... "
               "does not close (completing the twenty-first power: u = a*(x+c/(21a))^18+lower terms, "
               "Jacobian dx/du is (u-const)^(-20/21)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-41/21) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x");
    return missing(FailureKind::NotSupported);
  }
  // [L-DEC-FUT-05 vicosaedic] PV opt-in only: a single odd-order face on a
  // vicosaedic (degree-18) argument a*x^22+c*x^21+... is attempted
  // (vicosaedic_single_face_attempt) and the substitution provably does
  // not close (completing the twenty-second power shifts y = x+c/(22a) to
  // u = a*y^18+q*y^16+... with Jacobian 22a*y^17+...; for pure
  // a*x^22+b, dx/du is (u-b)^(-21/22)); refuse by name here, before the
  // affine-only lattice verdict would answer the same status with a
  // generic reason. The default (no-PV) channel is untouched.
  if (principal_value_opt_in && vicosaedic_single_face_attempt(expression, var)) {
    TRACE_STEP("integration/dec_fut05_vicosaedic_no_close", expression, Expression(),
               "[L-DEC-FUT-05] vicosaedic (degree-18) single face: substitution u = a*x^22+c*x^21+... "
               "does not close (completing the twenty-second power: u = a*(x+c/(22a))^18+lower terms, "
               "Jacobian dx/du is (u-const)^(-21/22)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-43/22) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x");
    return missing(FailureKind::NotSupported);
  }
  // [L-DEC-FUT-05 unvicosaedic] PV opt-in only: a single odd-order face on a
  // unvicosaedic (degree-18) argument a*x^23+c*x^22+... is attempted
  // (unvicosaedic_single_face_attempt) and the substitution provably does
  // not close (completing the twenty-third power shifts y = x+c/(23a) to
  // u = a*y^18+q*y^16+... with Jacobian 23a*y^17+...; for pure
  // a*x^23+b, dx/du is (u-b)^(-22/23)); refuse by name here, before the
  // affine-only lattice verdict would answer the same status with a
  // generic reason. The default (no-PV) channel is untouched.
  if (principal_value_opt_in && unvicosaedic_single_face_attempt(expression, var)) {
    TRACE_STEP("integration/dec_fut05_unvicosaedic_no_close", expression, Expression(),
               "[L-DEC-FUT-05] unvicosaedic (degree-18) single face: substitution u = a*x^23+c*x^22+... "
               "does not close (completing the twenty-third power: u = a*(x+c/(23a))^18+lower terms, "
               "Jacobian dx/du is (u-const)^(-22/23)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-45/23) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x");
    return missing(FailureKind::NotSupported);
  }
  // [L-DEC-FUT-05 tetravicosaedic] PV opt-in only: a single odd-order face on a
  // tetravicosaedic (degree-18) argument a*x^24+c*x^23+... is attempted
  // (tetravicosaedic_single_face_attempt) and the substitution provably does
  // not close (completing the twenty-fourth power shifts y = x+c/(24a) to
  // u = a*y^18+q*y^16+... with Jacobian 24a*y^17+...; for pure
  // a*x^24+b, dx/du is (u-b)^(-23/24)); refuse by name here, before the
  // affine-only lattice verdict would answer the same status with a
  // generic reason. The default (no-PV) channel is untouched.
  if (principal_value_opt_in && tetravicosaedic_single_face_attempt(expression, var)) {
    TRACE_STEP("integration/dec_fut05_tetravicosaedic_no_close", expression, Expression(),
               "[L-DEC-FUT-05] tetravicosaedic (degree-18) single face: substitution u = a*x^24+c*x^23+... "
               "does not close (completing the twenty-fourth power: u = a*(x+c/(24a))^18+lower terms, "
               "Jacobian dx/du is (u-const)^(-23/24)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-47/24) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x");
    return missing(FailureKind::NotSupported);
  }
  // [L-DEC-FUT-05 pentavigesimal] PV opt-in only: a single odd-order face on a
  // pentavigesimal (degree-18) argument a*x^25+c*x^24+... is attempted
  // (pentavigesimal_single_face_attempt) and the substitution provably does
  // not close (completing the twenty-fifth power shifts y = x+c/(25a) to
  // u = a*y^18+q*y^16+... with Jacobian 25a*y^17+...; for pure
  // a*x^25+b, dx/du is (u-b)^(-24/25)); refuse by name here, before the
  // affine-only lattice verdict would answer the same status with a
  // generic reason. The default (no-PV) channel is untouched.
  if (principal_value_opt_in && pentavigesimal_single_face_attempt(expression, var)) {
    TRACE_STEP("integration/dec_fut05_pentavigesimal_no_close", expression, Expression(),
               "[L-DEC-FUT-05] pentavigesimal (degree-18) single face: substitution u = a*x^25+c*x^24+... "
               "does not close (completing the twenty-fifth power: u = a*(x+c/(25a))^18+lower terms, "
               "Jacobian dx/du is (u-const)^(-24/25)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-49/25) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x");
    return missing(FailureKind::NotSupported);
  }
  using calc_integ::TransPoleVerdict;
  const TransPoleVerdict verdict =
      calc_integ::transcendental_pole_verdict(expression, var, lower, upper);
  if (verdict == TransPoleVerdict::Clear) return std::nullopt;   // continuidade provada: segue
  IntegrationResult outcome;
  switch (verdict) {
    case TransPoleVerdict::Pole:
      if (!principal_value_opt_in) {
        outcome.status = IntegrationStatus::Divergent;  // polo de ordem inteira: divergência É o resultado
        break;
      } {
    // [OAD-104 / owner ruling option C] CAPACITY channel separated from the MATHEMATICAL DIVERGENCE
    // channel. With an explicitly requested principal value the question is no longer "is there a pole?"
    // but "can symmetric exclusion cancel the logarithmic term?". An ODD total order admits the PV, and
    // publishing `Divergent` would then assert something false: the honest answer is a NAMED capability
    // refusal, because exact-form coverage of the wide PV route is the rational-Q family only. An EVEN
    // total order keeps the true divergence claim (the -2-order term survives symmetric exclusion).
    const calc_integ::TransPoleParity parity =
        calc_integ::transcendental_pole_parity(expression, var, lower, upper);
    if (parity == calc_integ::TransPoleParity::EvenOrderPole)
      outcome.status = IntegrationStatus::Divergent;   // divergência VERDADEIRA mesmo sob PV: manter
    else if (parity == calc_integ::TransPoleParity::OddOrderPole) {
      // [L-DEC-FUT-05] Slice verificável: a single catalog face (tan/cot/sec/csc,
      // affine-rational argument) of odd order 1 or >= 3, and products of >= 2 faces
      // sharing the same affine argument (net odd order on every hitting lattice),
      // publish PrincipalValueOnly via pv_transcendental_odd_order; edge poles stay
      // Divergent; other products, even orders and other odd forms keep the named
      // capacity refusal.
      const PvTransOutcome pv = pv_transcendental_odd_order(expression, var, lower, upper);
      if (pv.kind == PvTransOutcome::Kind::EdgePole) {
        outcome.status = IntegrationStatus::Divergent;
      } else if (pv.kind == PvTransOutcome::Kind::Value) {
        outcome.status = IntegrationStatus::PrincipalValueOnly;
        outcome.value = pv.value;
      } else {
        TRACE_STEP("integration/oad104_pv_capacity_refusal", expression, Expression(),
                   "[OAD-104] principal value requested but exact-form coverage requires the rational-Q "
                   "family (pv_transcendental_unsupported): catalog lattice poles have no exact PV form in "
                   "this engine - named capability refusal, never a divergence claim about the integrand");
        outcome = missing(FailureKind::NotSupported);
      }
    } else {
      TRACE_STEP("integration/oad104_pv_capacity_refusal", expression, Expression(),
                 "[OAD-104] principal value requested but exact-form coverage requires the rational-Q "
                 "family (pv_transcendental_unsupported): catalog lattice poles have no exact PV form in "
                 "this engine - named capability refusal, never a divergence claim about the integrand");
      outcome = missing(FailureKind::NotSupported);
    }
      }
      break;
    case TransPoleVerdict::Uncertain:
      outcome = missing(FailureKind::NotSupported);  // recusa nomeada: continuidade não provável
      break;
    case TransPoleVerdict::Clear:  // inatingível: Clear retornou acima (nullopt)
    default:
      outcome = missing(FailureKind::NotSupported);
      break;
  }
  TRACE_STEP("integration/dec55_trans_guard", expression, outcome.value,
             "DEC-55: guard transcendentais da FTC (rede pi/2+pi*k via catalogacao)");
  return outcome;
}

}  // namespace
/**
 * @details [DEF-INF] integral imprópria com borda SUPERIOR +∞: ∫ₑ^∞ f = lim_{R→∞} F(R) − F(e) via limit() PÚBLICO sobre a primitiva confirmada pelo oráculo.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Gate da semi-reta (ray_pole_status): polo de expoente INTEIRO ≥ e ⇒ Divergent PROVADO; blow-up fracionário ou limite não-finito ⇒ ausência honesta (Bounded/Unknown/DNE não publicam valor — DEC-07). Borda inferior infinita e bordas simbólicas seguem fora (ausência existente; custo/benefício medido no lote FASE-B).
 * [DEC-34] só o requisito ARITMÉTICO final foi generalizado (tail_minus_edge acima); todos os
 * gates anteriores seguem INTACTOS e nesta ordem.
 * Coeficiente c de uma borda c·π (c racional, incluindo o π nu): gate de semi-reta com
 * enclausura exata (ray_pole_status_pi). Borda e/múltiplos de e seguem fora (sem enclausura
 * de e no motor de polos — ausência honesta).
 */
std::optional<Rational> pi_coefficient_mul_of(const Expression& bound) {
  // fold_exact normaliza a forma crua do parser (pi·2^{-1} -> (1/2)·pi) antes da leitura.
  const Expression folded = fold_exact(bound);
  std::vector<Expression> factors;
  if (folded.type() == identity_of(AlgebraicNodeType::Mul)) canon_flatten(folded, identity_of(AlgebraicNodeType::Mul), factors);
  else factors.push_back(folded);
  bool saw_pi = false;
  Rational coeff{1};
  for (const Expression& factor : factors) {
    if (expr_equal(factor, constant("pi"))) {
      if (saw_pi) return std::nullopt;
      saw_pi = true;
      continue;
    }
    if (const auto literal = factor.try_rational()) {
      coeff = canon_rat_mul(coeff, *literal);
      continue;
    }
    return std::nullopt;
  }
  return saw_pi ? std::optional<Rational>{coeff} : std::nullopt;
}

/**
 * @details Avalia uma integral imprópria até +∞ pela cauda da primitiva, com gate de polos na semi-reta e divergência declarada para cauda infinita.
 * @param expression integrando.
 * @param primitive primitiva verificada.
 * @param range faixa com limite superior +∞.
 * @return Resultado fechado ou divergente, ou nullopt quando o gate de polos ou a cauda não decide.
 */
std::optional<IntegrationResult> improper_upper_limit(const Expression& expression,
                                                      const Expression& primitive,
                                                      const IteratedRange& range) {
  if (!is_extended(range.upper) ||
      extended_kind_of(range.upper) != ExtendedKind::PosInfinity)
    return std::nullopt;
  IntegrationResult outcome;
  if (const auto edge = range.lower.try_rational()) {
    const calc_integ::RayPoleStatus poles =
        calc_integ::ray_pole_status(expression, range.variable, *edge);
    if (poles == calc_integ::RayPoleStatus::Pole) {
      outcome.status = IntegrationStatus::Divergent;   // prova constructiva: blow-up inteiro na semi-reta
      return outcome;
    }
    if (poles == calc_integ::RayPoleStatus::FractionalPole)
      return std::nullopt;                             // x^(−1/2)-style: converge em ℝ; recusa honrada
  } else if (const auto coeff = pi_coefficient_mul_of(range.lower)) {
    // Borda c·π: gate de janela (enclausura exata); Undecidable ⇒ ausência fail-closed.
    const calc_integ::RayPoleStatus poles =
        calc_integ::ray_pole_status_pi(expression, range.variable, *coeff);
    if (poles == calc_integ::RayPoleStatus::Pole) {
      outcome.status = IntegrationStatus::Divergent;
      return outcome;
    }
    if (poles != calc_integ::RayPoleStatus::Clear) return std::nullopt;
  } else {
    return std::nullopt;
  }
  const LimitResult tail = limit(primitive, limit_point(range.variable, positive_infinity()));
  if (tail.status != LimitStatus::Exists || !tail.resolved()) return std::nullopt;
  if (is_extended(tail.value)) {                     // F→±∞: integrais parciais não-limitadas
    outcome.status = IntegrationStatus::Divergent;
    return outcome;
  }
  const Expression at_edge = calc_detail::eval_at(primitive, range.variable, range.lower);
  const auto closed_value = tail_minus_edge(tail.value, at_edge);
  if (!closed_value) return std::nullopt;
  outcome.status = IntegrationStatus::Closed;
  outcome.value = *closed_value;
  /* [SPRINT-2/F1] cadeia DEF-INF: primitiva de oráculo + limite estendido provado + aritmética
   * exata na borda — a prova que sustenta o valor é a substituição na regra. */
  outcome.origin = ProofOrigin::VerificationBySubstitution;
  TRACE_STEP("integration/def_inf", expression, outcome.value,
             "DEF-INF: borda +inf via limit() da primitiva - F(edge), gate de polos na semi-reta");
  return outcome;
}

/**
 * @details [DEF-INF/−∞] Espelho de improper_upper_limit: ∫^{e}_{−∞} f = F(e) − lim_{x→−∞} F(x) via limit() público sobre a primitiva de oráculo.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Mesmo contrato: gate de polos na semi-reta (−∞, e] (direção `below`), cauda estendida ⇒ Divergent, FractionalPole ⇒ ausência honrada.
 */
std::optional<IntegrationResult> improper_lower_limit(const Expression& expression,
                                                      const Expression& primitive,
                                                      const IteratedRange& range) {
  if (!limit_detail::is_negative_infinity_bound(range.lower)) return std::nullopt;
  const auto edge = range.upper.try_rational();
  if (!edge) return std::nullopt;
  IntegrationResult outcome;
  const calc_integ::RayPoleStatus poles =
      calc_integ::ray_pole_status(expression, range.variable, *edge, /*below=*/true);
  if (poles == calc_integ::RayPoleStatus::Pole) {
    outcome.status = IntegrationStatus::Divergent;
    return outcome;
  }
  if (poles == calc_integ::RayPoleStatus::FractionalPole)
    return std::nullopt;                             // convergência possível: ausência honrada
  const LimitResult tail = limit(primitive, limit_point(range.variable, negative_infinity()));
  if (tail.status != LimitStatus::Exists || !tail.resolved()) return std::nullopt;
  if (is_extended(tail.value)) {
    outcome.status = IntegrationStatus::Divergent;
    return outcome;
  }
  const Expression at_edge = calc_detail::eval_at(primitive, range.variable, range.upper);
  const auto closed_value = tail_minus_edge(at_edge, tail.value);   // F(e) − lim F(−∞)
  if (!closed_value) return std::nullopt;
  outcome.status = IntegrationStatus::Closed;
  outcome.value = *closed_value;
  outcome.origin = ProofOrigin::VerificationBySubstitution;
  TRACE_STEP("integration/def_inf_neg", expression, outcome.value,
             "DEF-INF: borda -inf via F(edge) - limit() da primitiva em -inf, gate de polos na semi-reta");
  return outcome;
}

// --- [SHC-248] Exact real-root placement verdicts for POLYNOMIAL bases of negative power nodes ----
// The CAL-001 scan sees RATIONAL roots only, so algebraic irrational poles (x^2-2, x^2-5, x^4-4) went
// unproven and DEF-EVAL published Closed 0 over DIVERGENT integrals (measured twins T01/T02/T03, map
// cycle-51 section 10.2). These local helpers decide root placement EXACTLY (Rational arithmetic only,
// never floats): an endpoint sign change proves INSIDE (intermediate value theorem, edges already
// ruled out); degree <=2 receives the FULL exact decision by monic completion — comparing sqrt(m)
// against a rational bound t reduces to comparing the non-negative rationals m versus t^2.
// [DEC-FUT-01] GRAU GERAL LANDED: the degree >= 3 branch no longer stops at "inconclusive". It now
// runs two exact proofs in sequence — (a) rational-root deflation through the single owner
// calc_integ::deflate_rational_roots (rational root theorem + Ruffini; each root found is tested for
// membership in the CLOSED interval, so multiplicity parity is irrelevant there), and (b) dichotomic
// bisection for a SIGN CHANGE on the remaining cofactor, which proves a real root by IVT inside the
// half-interval that flips. A cofactor deflating back to degree <=2 reuses the monic completion above.
// Fronteira registrada (ausência honesta, nunca Closed por omissão): TANGÊNCIAS de multiplicidade PAR
// dentro do intervalo não giram sinal e escapam da bisseção (ex.: (x²−2)² em [1,2], pole duplo em
// √2 ≈ 1.414); um cofator de grau alto cujo orçamento de avalações estoura também fica indeciso.
// Ambos seguem Inconclusive => recusa nomeada NotSupported no consumidor abaixo (Diretiva-8).
// [OAD-103] That registered frontier is now HONORED at the walk level: budget exhaustion marks the
// audit Inconclusive (fail-closed) instead of returning an empty, silent audit; and the budget is
// CUMULATIVE across sibling nodes (kPoleWalkBudget node visits per call), not per-depth branch.
// Exemplo aterrado: x⁴−7x²+10 = (x²−2)(x²−5) em [11/10,23/10] gira de sinal entre os dois polos
// irracionais internos ⇒ Divergent (pin shc248_grau4_bissecao_polo_interno_diverge), tratamento
// uniforme com os graus <=2 e com os polos racionais — DEC-FUT-01 passo (2), igual ao WL medido.

enum class RootPlacementKind { OutsideOrNone, InsideOrOnEdge, Inconclusive };

/**
 * @details Subtrai dois racionais exatos pela aritmética canônica compartilhada.
 * @param left primeiro racional.
 * @param right segundo racional.
 * @return left − right.
 */
Rational rat_diff(const Rational& left, const Rational& right) {   // subtraction via shared primitives
  return canon_rat_add(left, canon_rat_neg(right));
}

/**
 * @details Avalia um polinômio denso em ordem decrescente de coeficientes em um ponto racional por Horner.
 * @param desc coeficientes do maior para o menor grau.
 * @param point ponto de avaliação.
 * @return Valor avaliado.
 */
Rational eval_dense_desc(const DensePoly& desc, const Rational& point) {
  Rational accumulator{0};
  for (const Rational& coefficient : desc)
    accumulator = canon_rat_add(canon_rat_mul(accumulator, point), coefficient);
  return accumulator;
}

/**
 * @details Remove zeros líderes de um polinômio denso decrescente, mantendo ao menos um coeficiente.
 * @param desc polinômio denso decrescente.
 * @return Polinômio sem zeros líderes.
 */
DensePoly strip_leading_zeros(DensePoly desc) {
  while (desc.size() > 1 && desc.front().is_zero()) desc.erase(desc.begin());
  return desc;
}

/**
 * @details Exact comparisons between s = sqrt(m) (m >= 0) and a rational bound t: squaring both sides is order-preserving when t >= 0, so these are integer-precision decisions, never estimates.
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 */
bool sqrt_less_or_equal(const Rational& m, const Rational& t) {
  if (t.is_negative()) return false;                 // s > 0 can never sit below a negative bound
  // s <= t (both sides non-negative) <=> m <= t^2 <=> the difference is NOT strictly positive.
  return !(rat_diff(m, canon_rat_mul(t, t)).sign() > 0);
}
/**
 * @details Compara exata e sem estimativa se √(m) é maior ou igual a um racional t, tratando t negativo trivialmente.
 * @param m radicando não-negativo.
 * @param t limite racional.
 * @return True somente quando m ≥ t² para t ≥ 0, ou sempre para t < 0.
 */
bool sqrt_greater_or_equal(const Rational& m, const Rational& t) {
  if (t.is_negative()) return true;                  // s >= 0 sits above any negative bound trivially
  return !rat_diff(m, canon_rat_mul(t, t)).is_negative();
}

/**
 * @details Full exact quadratic decision on DESCENDING coefficients [a, b, c] (a nonzero after stripping).
 * @return RootPlacementKind produzido pela operação.
 * @note Endpoint sign changes were excluded by the caller. With vertex xv = -b/(2a) and minimum m = f(xv)
 * < 0, the roots are xv +- s where s^2 = -m; membership of each root in the CLOSED interval reduces
 * to comparing s against the four exact bounds built from xv, lo and hi. Degenerate quotients
 * degrade to Inconclusive instead of throwing (NO_EXCEPTIONS-safe). Hand-verified faces documented in
 * tests/calculus_integral_series_test.cpp pin shc248_*.
 */
RootPlacementKind quadratic_placement(const DensePoly& desc, const Rational& lo, const Rational& hi) {
  const auto p_maybe = canon_rat_div(desc[1], desc.front());
  const auto q_maybe = canon_rat_div(desc[2], desc.front());
  if (!p_maybe || !q_maybe) return RootPlacementKind::Inconclusive;
  const Rational half = canon_rat_div(*p_maybe, Rational{2}).value_or(Rational{0});
  const Rational vertex = canon_rat_neg(half);
  const Rational minimum = rat_diff(*q_maybe, canon_rat_mul(half, half));
  if (!minimum.is_negative())
    return (minimum.is_zero() && lo <= vertex && vertex <= hi)
               ? RootPlacementKind::InsideOrOnEdge : RootPlacementKind::OutsideOrNone;
  const Rational radius_square = canon_rat_neg(minimum);        // s^2, strictly positive
  const Rational lower_span = rat_diff(vertex, lo);             // xv - lo
  const Rational upper_span = rat_diff(hi, vertex);             // hi - xv
  /* [DI-INTEG/BUG-A] Membership of v±s em [lo,hi] é comparação de s contra os MESMES spans, e
   * sqrt_less_or_equal / sqrt_greater_or_equal já possuem a lógica de bound negativo (s <= t<0 é
   * impossível; s >= t<0 é automático). As ternárias removidas pulavam a comparação exatamente onde
   * ela importa: intervalo INTEIRAMENTE à direita das duas raízes (lo > xv) tomava `true` para
   * larger_root_inside sem checar s >= lo-xv — ∫₃⁴ 1/(x²−4) dx saía Divergent sobre integrando
   * contínuo (WL medido: Log[5/3]/4). Sem as ternárias a comparação exata volta; todo veredicto
   * que os helpers já decidiam certo permanece igual (bordas-zero e troca-de-sinal saem antes,
   * em root_placement_verdict; biseção/deflação de grau>=3 não passa por aqui). */
  const bool smaller_root_inside =
      sqrt_less_or_equal(radius_square, lower_span) &&
      sqrt_greater_or_equal(radius_square, canon_rat_neg(upper_span));
  const bool larger_root_inside =
      sqrt_greater_or_equal(radius_square, canon_rat_neg(lower_span)) &&
      sqrt_less_or_equal(radius_square, upper_span);
  return (smaller_root_inside || larger_root_inside) ? RootPlacementKind::InsideOrOnEdge
                                                     : RootPlacementKind::OutsideOrNone;
}

/**
 * @details Inverte um polinômio denso ascendente para ordem decrescente, removendo zeros líderes resultantes.
 * @param ascending coeficientes crescentes.
 * @return Coeficientes decrescentes aparados.
 */
DensePoly reversed_desc(const DensePoly& ascending) {
  return strip_leading_zeros(DensePoly(ascending.rbegin(), ascending.rend()));
}

// Teto de avaliações da bisseção dicotômica (~64 no fundo, profundidade 4 = 16 subintervalos):
// orçamento honesto por base polinomial, na mesma escala do budget 64 do chamador.
constexpr int kBracketDepth = 4;
constexpr int kBracketBudget = 64;

/**
 * @details [DEC-FUT-01] Bisseção dicotômica de mudança de sinal sobre o intervalo FECHADO, aritmética Rational pura.
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note CONTRATO: devolve true somente quando PROVA que a base tem raiz real em [lo,hi] — há um nó onde a base vale zero, ou dois nós vizinhos de sinais opostos (TVI garante a raiz entre eles).
 * Ausência honesta: cada chamada desconta o orçamento; estourando `budget` ou esgotando a profundidade
 * sem nenhum giro de sinal retorna false, que NÃO significa "sem raiz" (tangências de paridade par e
 * pares de raízes simples somem sob amostragem grosseira) — o chamador traduz em Inconclusive e o
 * consumidor recusa nomeadamente. EXEMPLO: x⁴−7x²+10 em [11/10,23/10] tem f>0 nas duas extremidades
 * mas f<0 entre √2 e √5; a refinação dyadic encontra o giro antes de esgotar o orçamento.
 */
struct DyadicBracketScanResult {
  bool found = false;
  int budget_remaining = 0;
};
DyadicBracketScanResult dyadic_bracket_scan(const DensePoly& desc, const Rational& lo, const Rational& hi,
                                            int depth, int budget_remaining) {
  if (budget_remaining < 3)
    return {false, budget_remaining};                        // orçamento cortou: nada foi provado
  const Rational at_lo = eval_dense_desc(desc, lo);
  const Rational at_hi = eval_dense_desc(desc, hi);
  budget_remaining -= 2;
  if (at_lo.is_zero() || at_hi.is_zero()) return {true, budget_remaining};   // raiz exatamente na borda do subintervalo
  const auto midpoint_maybe = canon_rat_div(canon_rat_add(lo, hi), Rational{2});
  if (!midpoint_maybe) return {false, budget_remaining};     // quociente degenerado: indeciso, jamais palpite
  const Rational at_mid = eval_dense_desc(desc, *midpoint_maybe);
  ++budget_remaining;
  if (at_mid.is_zero()) return {true, budget_remaining};
  if (at_lo.is_negative() != at_mid.is_negative()) return {true, budget_remaining};   // TVI em [lo, mid]
  if (at_mid.is_negative() != at_hi.is_negative()) return {true, budget_remaining};   // TVI em [mid, hi]
  if (depth <= 0)
    return {false, budget_remaining};                        // paridade par sob orçamento: ausência honesta
  --budget_remaining;
  DyadicBracketScanResult left = dyadic_bracket_scan(desc, lo, *midpoint_maybe, depth - 1, budget_remaining);
  if (left.found) return left;   // curto-circuito: segunda metade não é visitada, como antes
  return dyadic_bracket_scan(desc, *midpoint_maybe, hi, depth - 1, left.budget_remaining);
}

/**
 * @details Decide se um polinômio denso tem raiz real no intervalo fechado por graus exatos, deflação de raízes racionais e bisseção quando necessário.
 * @param dense coeficientes crescentes.
 * @param lo limite inferior.
 * @param hi limite superior.
 * @return InsideOrOnEdge, OutsideOrNone ou Inconclusive quando nenhuma rota prova.
 */
RootPlacementKind root_placement_verdict(const DensePoly& dense, const Rational& lo, const Rational& hi) {
  // Measured convention: solver_detail::univariate_coeffs yields ASCENDING coefficients (probe
  // evidence/probe_s248_uc.* returned [-2, 0, 1] for x^2-2); normalize to DESCENDING here once so every
  // helper below reads highest degree first.
  DensePoly desc(dense.rbegin(), dense.rend());
  desc = strip_leading_zeros(desc);
  if (desc.size() == 1 && desc.front().is_zero())
    return RootPlacementKind::InsideOrOnEdge;      // identically vanishing denominator
  const Rational at_lo = eval_dense_desc(desc, lo);
  const Rational at_hi = eval_dense_desc(desc, hi);
  if (at_lo.is_zero() || at_hi.is_zero())
    return RootPlacementKind::InsideOrOnEdge;      // pole exactly on the boundary counts
  if (at_lo.is_negative() != at_hi.is_negative())
    return RootPlacementKind::InsideOrOnEdge;      // intermediate value theorem, edges excluded above
  switch (desc.size()) {
    case 2: {                                     // linear a*x + b: root exactly at -b/a
      const auto root = canon_rat_div(canon_rat_neg(desc[1]), desc.front());
      if (!root) return RootPlacementKind::Inconclusive;
      return (lo <= *root && *root <= hi) ? RootPlacementKind::InsideOrOnEdge
                                          : RootPlacementKind::OutsideOrNone;
    }
    case 3:
      return quadratic_placement(desc, lo, hi);
    default: {
      // [DEC-FUT-01] Grau geral: (a) deflação das raízes RACIONAIS exatas (cada uma testada por
      // pertinência ao fechado — multiplicidade é irrelevante nessa prova); (b) bisseção dicotômica
      // de mudança de sinal no COFATOR restante; (c) cofator rebaixado a grau ≤ 2 volta à completação
      // mônica exata acima. Sem prova em nenhuma das rotas => Inconclusive (recusa nomeada abaixo).
      // `budget_hit` da deflação só acompanha resíduo de grau >= 2 (o sondador devolve probe vazio
      // apenas quando não há candidato), portanto a rota (c)-constante abaixo continua PROVADA mesmo
      // com teto cortado; já o resíduo de grau alto indeciso segue para a bisseção e, sem giro de
      // sinal, para Inconclusive — ausência honesta nos dois sentidos.
      const calc_integ::RationalRootDeflation deflated = calc_integ::deflate_rational_roots(dense);
      for (const auto& entry : deflated.roots)
        if (lo <= entry.first && entry.first <= hi)
          return RootPlacementKind::InsideOrOnEdge;          // raiz racional EXATA dentro do fechado
      const DensePoly residual = reversed_desc(deflated.residual);
      if (residual.size() <= 1)                             // cofator constante: sem outra raiz real
        return residual.empty() || residual.front().is_zero()
                   ? RootPlacementKind::InsideOrOnEdge      // denominador identicamente nulo
                   : RootPlacementKind::OutsideOrNone;      // PROVADO: nenhum zero restante
      if (residual.size() == 3)
        return quadratic_placement(residual, lo, hi);       // completação mônica exata
      // kBracketBudget/kBracketDepth: estourar o teto aqui devolve Inconclusive, jamais
      // OutsideOrNone — ausência > afirmação não provada.
      return dyadic_bracket_scan(residual, lo, hi, kBracketDepth, kBracketBudget).found
                 ? RootPlacementKind::InsideOrOnEdge
                 : RootPlacementKind::Inconclusive;
    }
  
  }
}

// --- [SHC-248 removability discipline] A pole claimed on the interior of B must NOT be cancelled by
// the numerator: mirrors the existing gate's residue-is-blown-up verification for the class of
// algebraic poles. Exact criterion: B divides the numerator polynomial => shared factor => the
// singularity is removable (measured regression caught by the shipped pin x^2/x @ [-1,1], which must
// keep computing). Polynomial remainder by long division over Rationals; zero remainder proves
// divisibility, so every decision below stays integer-precision and float-free.

/**
 * @details Calcula o resto da divisão de polinômios densos decrescentes sobre racionais por subtração alinhada de graus.
 * @param numerator dividendo denso decrescente.
 * @param denominator_desc divisor denso decrescente.
 * @return Resto denso decrescente.
 */
DensePoly poly_remainder_desc(DensePoly numerator, const DensePoly& denominator_desc) {
  DensePoly rem = strip_leading_zeros(std::move(numerator));
  const DensePoly den = strip_leading_zeros(denominator_desc);
  if (den.size() == 1 && den.front().is_zero()) return rem;   // degenerate divisor: nothing proved
  while (rem.size() > den.size()) {
    const auto quotient_term = canon_rat_div(rem.front(), den.front());
    if (!quotient_term) break;
    /* [PORT-Msvc] A variável 'shift' foi removida quando a colocação correta passou a ser o próprio
     * índice k; sob /WX ela sobrevivia como aviso C4189 e derrubava o build. O comentário abaixo guarda
     * o PORQUÊ do índice — que é o que impede o laço de girar para sempre — sem carregar nome morto. */
    // [HANG-FIX / design-review] Alinhamento da subtração na dense-descending:
    // den[k] tem grau D-1-k; multiplicado por q·x^shift vira grau D-1-k+shift, que no
    // array de tamanho D+shift ocupa EXATAMENTE o indice k (indices D..D+shift-1 ja sao
    // os termos de maior grau do dividendo). A antiga placement em [k+shift] deslocava o
    // produto para baixo: o termo lider nao cancelava, `strip_leading_zeros` nunca encolhia
    // `rem` e o laco girava para sempre (medido: ∫₀¹ x²·x⁻² dx em 100% CPU dentro de
    // poly_remainder_desc via base_divides_numerator — o pin singularidade_removivel).
    DensePoly scaled(rem.size(), Rational{0});
    for (std::size_t k = 0; k < den.size(); ++k)
      scaled[k] = canon_rat_mul(den[k], *quotient_term);
    for (std::size_t k = 0; k < rem.size(); ++k)
      rem[k] = rat_diff(rem[k], scaled[k]);
    rem = strip_leading_zeros(rem);
  }
  return rem;
}

/**
 * @details Indica se uma base polinomial divide exatamente o numerador, provando por resto zero da divisão.
 * @param numerator_desc numerador denso decrescente.
 * @param base_desc base denso decrescente.
 * @return True somente para divisor não-constante com resto zero.
 */
bool base_divides_numerator(const DensePoly& numerator_desc, const DensePoly& base_desc) {
  if (base_desc.size() <= 1) return false;             // constant base carries no variable pole
  const DensePoly remainder = poly_remainder_desc(numerator_desc, base_desc);
  return remainder.size() == 1 && remainder.front().is_zero();
}

struct AlgebraicBaseAudit {
  bool proven_pole = false;     // some polynomial base provably vanishes on the closed interval
  bool inconclusive = false;    // some polynomial base could NOT be decided (consumers fail closed)
};

// [OAD-103] Declared pole-walk budget: total NODE VISITS across the whole walk (siblings accumulate;
// the old pass-by-value scheme decayed by DEPTH only, so wide products never exercised the cut).
// Exhaustion now marks the audit INCONCLUSIVE (fail-closed): the consumer refuses with the named
// NotSupported channel instead of silently dropping the proof obligation.
inline constexpr int kPoleWalkBudget = 64;
struct PoleWalkBudget { int remaining = kPoleWalkBudget; };

/**
 * @details Mescla uma auditoria de base polinomial em outra, combinando flags de polo provado e inconclusivo por OR.
 * @param target auditoria acumulada.
 * @param child auditoria parcial.
 * @return Nenhum; a auditoria alvo é atualizada in place.
 */
AlgebraicBaseAudit absorb_audit(const AlgebraicBaseAudit& target, const AlgebraicBaseAudit& child) {
  return AlgebraicBaseAudit{target.proven_pole || child.proven_pole,
                            target.inconclusive || child.inconclusive};
}

/**
 * @details Applies the placement verdict to one polynomial base, honoring the removability discipline: a shared factor with the numerator downgrades the claim rather than asserting a cancelled pole.
 * @return AlgebraicBaseAudit produzido pela operação.
 * @note Numerator normalization mirrors the caller-side convention (ascending from univariate_coeffs, reversed here).
 */
AlgebraicBaseAudit verdict_from_base(const DensePoly& base_asc, const Expression& numerator_expr,
                                     const Expression& var, const Rational& lo, const Rational& hi) {
  AlgebraicBaseAudit audit;
  // Colocação da base PRIMEIRO: sem raiz no intervalo fechado não há polo, qualquer que seja o
  // numerador (log(x)/x em [1,2]: raiz 0 fora do intervalo — o numerador transcendental NÃO
  // torna a auditoria inconclusiva; a ordem antiga recusava o caso por precaução espúria).
  const RootPlacementKind verdict = root_placement_verdict(base_asc, lo, hi);
  if (verdict == RootPlacementKind::OutsideOrNone) return audit;
  if (verdict == RootPlacementKind::Inconclusive) { audit.inconclusive = true; return audit; }
  // Raiz DENTRO: só o numerador decide (cancela ⇒ removível; transcendental ⇒ indecidível).
  if (numerator_expr.is_null()) {                          // numerator not provably polynomial
    audit.inconclusive = true;                            // fail closed: publish only what was proven
    return audit;
  }
  const auto numerator = solver_detail::univariate_coeffs(numerator_expr, var, Assumptions{});
  if (!numerator) {
    // Numerador transcendental: removível se ANULA em TODA raiz racional da base dentro de
    // [lo, hi] (ex.: sin(x)/x em 0 — sin(0) dobra a 0). Avaliação exata por substituição
    // (eval_at + fold_exact): qualquer raiz sem avaliação zero ⇒ indecidível (fail-closed).
    bool saw_interior_root = false;
    const auto deflation = calc_integ::deflate_rational_roots(base_asc);
    if (deflation.budget_hit) audit.inconclusive = true;
    for (const auto& [root, multiplicity] : deflation.roots) {
      (void)multiplicity;
      if (root < lo || root > hi) continue;
      saw_interior_root = true;
      const Expression at_root = calc_detail::eval_at(numerator_expr, var, canon_rat_expr(root));
      const Expression folded = at_root.is_null() ? Expression() : fold_exact(at_root);
      const auto value = folded.try_rational();
      if (!value || !value->is_zero()) audit.inconclusive = true;
    }
    if (!saw_interior_root) audit.inconclusive = true;   // denominador idêntico a zero: não removível
    // Todas as raízes internas anulam o numerador: removível — claim contido (sem provar ordem).
    return audit;
  }
  const DensePoly base(strip_leading_zeros(DensePoly(base_asc.rbegin(), base_asc.rend())));
  const DensePoly num_desc(strip_leading_zeros(DensePoly(numerator->rbegin(), numerator->rend())));
  if (base_divides_numerator(num_desc, base)) return audit;   // removable: claim withheld honestly
  audit.proven_pole = true;
  return audit;
}

/**
 * @details Audita raízes de bases polinomiais de expoentes negativos em um intervalo fechado, consumindo orçamento global de visitas e marcando inconclusivo ao esgotar.
 * @param node nó examinado.
 * @param var variável.
 * @param lo limite inferior.
 * @param hi limite superior.
 * @param budget orçamento global de visitas.
 * @return Polo provado, removível ou inconclusivo conforme a disciplina de cancelamento.
 */
struct AuditWalkOutcome {
  AlgebraicBaseAudit audit;
  PoleWalkBudget budget;   // orçamento global restante após a visita (threaded por valor)
};
AuditWalkOutcome audit_polynomial_base_roots(const Expression& node, const Expression& var,
                                             const Rational& lo, const Rational& hi,
                                             PoleWalkBudget budget) {
  AlgebraicBaseAudit audit;
  if (node.is_null()) return {audit, budget};               // null node contributes nothing
  if (budget.remaining <= 0) {
    // [OAD-103] FAIL-CLOSED on exhaustion: the former empty-audit return was fail-open — it erased
    // both proven_pole AND inconclusive, violating the DEC-FUT-01 registered frontier ("a high-degree
    // cofactor whose evaluation budget overflows is also undecided ... Inconclusive => named refusal").
    // Precedent for a named warning/refusal: NIntegrate::slwcon / NIntegrate::ncvb.
    audit.inconclusive = true;
    return {audit, budget};
  }
  --budget.remaining;                                     // one visit consumes one unit GLOBALLY
  if (node.type() == identity_of(AlgebraicNodeType::Mul)) {
    // Sibling-aware face: for each direct negative-power child, the numerator is the product of the
    // remaining factors; a lone remaining factor stands alone (empty product is the unit). Such
    // children are consumed HERE and must not be revisited by the generic recursion below.
    bool revisit_child = false;
    (void)revisit_child;
    // [ASAN-UAF-FIX] factor por VALOR via ast_arg_at: ligar uma referência a node.args()[i]
    // deixava o laço ler heap já liberado no fim da instrução anterior (use-after-free medido
    // por ASan em Expression::type(), detectado via demo_integral_quadrature e symmath_api_tour).
    const std::size_t factor_count = ast_arg_count(node);
    for (std::size_t i = 0; i < factor_count; ++i) {
      const Expression factor = ast_arg_at(node, i);
      const bool negative_pow =
          factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
          ast_arg_at(factor, 1).try_rational() && ast_arg_at(factor, 1).try_rational()->is_negative();
      const auto dense = negative_pow ? solver_detail::univariate_coeffs(ast_arg_at(factor, 0), var,
                                                                        Assumptions{})
                                      : std::nullopt;
      if (negative_pow && dense) {
        Expression numerator;
        std::vector<Expression> rest;
        for (std::size_t j = 0; j < factor_count; ++j)
          if (j != i) rest.push_back(ast_arg_at(node, j));
        numerator = rest.empty() ? Expression(number(1))
                                 : (rest.size() == 1 ? rest.front() : make_mul(rest));
        audit = absorb_audit(audit, verdict_from_base(*dense, numerator, var, lo, hi));
        continue;                                        // consumed; skip generic descent
      }
      const AuditWalkOutcome child = audit_polynomial_base_roots(factor, var, lo, hi, budget);
      audit = absorb_audit(audit, child.audit);
      budget = child.budget;
    }
    return {audit, budget};
  }
  if (node.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(node) == 2) {
    const auto power = ast_arg_at(node, 1).try_rational();
    if (power && power->is_negative())
      if (const auto dense = solver_detail::univariate_coeffs(ast_arg_at(node, 0), var, Assumptions{}))
        // Bare face (no product context around it): the numerator is the structural unit 1.
        audit = absorb_audit(audit, verdict_from_base(*dense, number(1), var, lo, hi));
  }
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
    const Expression arg = ast_arg_at(node, ast_arg_i);
    const AuditWalkOutcome child = audit_polynomial_base_roots(arg, var, lo, hi, budget);
    audit = absorb_audit(audit, child.audit);
    budget = child.budget;
  }
  return {audit, budget};
}

/**
 * @details Gate de SONORIDADE da FTC definida (CAL-001 + DEC-55/SHC-078 + [SHC-248] widening + [DEC-FUT-01] grau geral), extraído do corpo de integrate_definite para poder rodar ANTES da busca por primitiva.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note CONTRATO: publica o resultado quando há polo PROVADO no intervalo fechado (Divergent, ou PrincipalValueOnly quando a fatia recíproca-linear c/(ax+b) com polo simples interno é elegível); `inconclusive` sai true quando alguma base algébrica NÃO pôde ser decidida exatamente — nesse caso NADA foi provado e o chamador recusa nomeadamente (NotSupported).
 * AUSENCIA: nullopt = nenhum polo provado; nunca transforma indecisão em "sem polo".
 * EXEMPLO: x⁴−7x²+10 em [11/10,23/10] => publicação Divergent mesmo sem primitiva disponível —
 * divergência é prova sobre o INTEGRANDO, não consequência de a integral fechar.
 * [DEC-FUT-01 etapa 3] CANAL PV OPT-IN: quando options.opts.principal_value == true (pedido
 * explícito do chamador; default false mantém o caminho antigo BYTE-A-BYTE), um polo PROVADO
 * interno deixa de cair direto em Divergent/recíproca-linear e passa pela rota larga
 * calc_integ::pv_definite_route — que prova convergência em valor principal por parcela
 * elementar (parciais Q + cancelamento local simétrico dos termos log) e publica o valor EXATO
 * ou Divergent PROVADO mesmo-PV ou recusa tipada NotSupported (família 'pv_exact_form_unsupported'
 * documentada — canal tipado da calculus, regra 4 da matriz normativa: zero literais novos).
 */
struct PoleGateOutcome {
  std::optional<IntegrationResult> published;   // nullopt = nenhum polo provado (ausência, não indecisão)
  bool inconclusive = false;                   // alguma base algébrica não pôde ser decidida exatamente
};
PoleGateOutcome pole_gate_publication(const Expression& expression,
                                      const Expression& var, const Rational& lower,
                                      const Rational& upper, bool principal_value_opt_in) {
  // Gate DEC-55/SHC-078: malha de polos transcendentes (tan, 1/sin, 1/cos, cot) antes do gate
  // racional — sem ela a FTC publicava Closed atravessando π/2 (S1 ciclo-12 T01..T10/R01/R04/R06).
  // [OAD-104] The gate now receives the opt-in intent: under an explicit PV request a catalog pole
  // with ODD total order yields the named capacity refusal below instead of a Divergent publication.
  if (const auto guarded =
          transcendental_pole_gate(expression, var, lower, upper, principal_value_opt_in))
    return PoleGateOutcome{*guarded, false};
  // Gate CAL-001: FTC só publica Closed sem singularidade genuína no intervalo fechado.
  // [SHC-248] Widening: the rational-only scan gains the exact polynomial placement audit above; a
  // PROVEN interior/or-edge root joins the existing Divergent/PV routing, and an INCONCLUSIVE one
  // refuses with the named NotSupported channel instead of letting DEF-EVAL launder divergence into
  // a Closed publication (Diretiva-8: publish only what was proven). [OAD-103] Budget exhaustion
  // inside the walk reports INCONCLUSIVE (fail-closed) through this same named channel.
  const AlgebraicBaseAudit widened =
      audit_polynomial_base_roots(expression, var, lower, upper, PoleWalkBudget{}).audit;
  if (calc_integ::has_interior_pole(expression, var, lower, upper) || widened.proven_pole) {
    if (principal_value_opt_in) {
      // [DEC-FUT-01 etapa 3] rota larga opt-in: substitui a fatia recíproca-linear por completo
      // (subsume o caso antigo — o slice c/(ax+b) é um plano de uma única parcela j=1 na rota nova).
      const calc_integ::PvRouteOutcome pv =
          calc_integ::pv_definite_route(expression, var, lower, upper);
      if (pv.verdict == calc_integ::PvVerdict::Closed) {
        IntegrationResult principal;
        principal.status = IntegrationStatus::PrincipalValueOnly;
        principal.value = pv.value;   // failure None: PV é resultado publicado, prova simbólica
        return PoleGateOutcome{principal, false};
      }
      if (pv.verdict == calc_integ::PvVerdict::Divergent) {
        IntegrationResult divergent;
        divergent.status = IntegrationStatus::Divergent;   // divergência É o resultado, declarado
        return PoleGateOutcome{divergent, false};
      }
      TRACE_STEP("integration/decfut01_pv_refusal", expression, Expression(),
                 "DEC-FUT-01 etapa3: forma exata fora do alcance do motor (polos irracionais/cauda "
                 "quadratica) - recusa nomeada NotSupported ('pv_exact_form_unsupported' nos docs)");
      return PoleGateOutcome{missing(FailureKind::NotSupported), false};   // AUSÊNCIA honesta: jamais Divergent/Closed aqui
    }
    const auto audit = calc_integ::audit_poles(expression, var, lower, upper);
    if (const auto pv_value =
            calc_integ::principal_value_form(expression, var, lower, upper, audit)) {
      IntegrationResult principal;
      principal.status = IntegrationStatus::PrincipalValueOnly;
      principal.value = *pv_value;   // failure None: PV é resultado publicado, prova simbólica
      return PoleGateOutcome{principal, false};   // (não é estimativa numérica — F10/D29 intactos)
    }
    IntegrationResult divergent;
    divergent.status = IntegrationStatus::Divergent;   // failure None: divergência É o resultado
    return PoleGateOutcome{divergent, false};         // declarado, não uma tentativa falha
  }
  // fail-closed: o chamador recusa nomeadamente quando inconclusive
  return PoleGateOutcome{std::nullopt, widened.inconclusive};
}

/**
 * @details Definida por Fundamento do Cálculo: F(b) − F(a), exigindo frontiers RACIONAIS EXATOS e valores dobráveis exatamente.
 * @note REGRESSÃO CAL-001 (auditoria soundness @47e1016, S1): antes da varredura de singularidade a FTC publicava Closed atravessando polos (∫₋₁¹ x⁻²dx saía −2); agora polo GENUÍNO em [a,b] inclusivo declara Divergent (status existente no enum). [XDO-07 / QV2 item 6] Antes do Divergent, a rota de VALOR PRINCIPAL DE CAUCHY tenta a fatia recíproca-linear com polo SIMPLES INTERIOR: sucesso ⇒ PrincipalValueOnly + valor exato (demonstração anti-SOLV-003 no comentário de principal_value_form); pedido explícito (options.opts.principal_value, política B) e implícito (política C) publicam o MESMO status declarativo — o rótulo PrincipalValueOnly É a condition informativa, sem symbols novos nem upgrade silencioso. Fora da fatia (borda, ordem par/não-inteira, numerador não-constante) segue Divergent exatamente como CAL-001 pinou.
 * Integrandos com abs(u) não têm primitiva verificável em forma única (u muda de sinal).
 * Se todo argumento de abs é afim RACIONAL em var (raiz −b/a em ℚ decidível), divide-se o
 * intervalo nos pontos de quebra, reescreve-se cada abs por ±u conforme o sinal no ponto-médio
 * do pedaço e soma-se os pedaços fechados (recursão: os pedaços já não têm abs). Qualquer
 * argumento não-afim/irracional ⇒ nullopt (ausência honesta; primitiva indefinida segue
 * recusando como antes).
 */
struct AbsFnBreakpoints {
  std::vector<Rational> roots;
  bool ok = true;
};
AbsFnBreakpoints collect_abs_fn_breakpoints(const Expression& expr, const Expression& var,
                                            const AbsFnBreakpoints& so_far) {
  AbsFnBreakpoints result = so_far;
  if (!result.ok) return result;
  if (expr.type() == identity_of(FunctionalNodeType::Fn) && expr.fn_kind() == FnKind::Abs && ast_arg_count(expr) == 1) {
    const auto shape = calc_detail::affine_shape(ast_arg_at(expr, 0), var);
    if (!shape || shape->slope.is_zero()) { result.ok = false; return result; }
    const auto intercept = shape->intercept.try_rational();
    if (!intercept) { result.ok = false; return result; }
    if (const auto root = canon_rat_div(canon_rat_neg(*intercept), shape->slope))
      result.roots.push_back(*root);
    else
      result.ok = false;
    return result;
  }
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    result = collect_abs_fn_breakpoints(ast_arg_at(expr, i), var, result);
  return result;
}

/**
 * @details Reescreve um valor absoluto afim conforme o sinal avaliado em uma amostra, removendo ou negando o argumento.
 * @param expr expressão a reescrever.
 * @param var variável.
 * @param sample ponto de amostra dentro do subintervalo.
 * @return Expressão com Abs resolvido, ou original quando não-afim.
 */
Expression rewrite_abs_fn_sign(const Expression& expr, const Expression& var, const Rational& sample) {
  if (expr.type() == identity_of(FunctionalNodeType::Fn) && expr.fn_kind() == FnKind::Abs && ast_arg_count(expr) == 1) {
    const Expression arg = ast_arg_at(expr, 0);
    const auto shape = calc_detail::affine_shape(arg, var);
    if (!shape) return expr;   // não-afim: não deveria ocorrer após collect_abs_fn_breakpoints
    const auto intercept = shape->intercept.try_rational();
    if (!intercept) return expr;
    const Rational value = canon_rat_add(canon_rat_mul(shape->slope, sample), *intercept);
    if (value.is_zero()) return number(0);
    return value.sign() > 0 ? arg : make_mul({number(-1), arg});
  }
  if (ast_arg_count(expr) == 0) return expr;
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    Expression child = rewrite_abs_fn_sign(ast_arg_at(expr, i), var, sample);
    changed = changed || !expr_equal(child, ast_arg_at(expr, i));
    children.push_back(child);
  }
  return changed ? Expression(rebuild_node(expr, children, "abs_split")) : expr;
}

/**
 * @details Integra uma função com valores absolutos por divisão do intervalo nos pontos de quebra, resolvendo cada pedaço com sinal fixo.
 * @param expression integrando.
 * @param var variável.
 * @param lower limite inferior.
 * @param upper limite superior.
 * @param assumptions hipóteses.
 * @param options opções.
 * @return Soma fechada dos pedaços, ou nullopt quando algum pedaço não fecha.
 */
std::optional<IntegrationResult> abs_split_definite(const Expression& expression,
                                                    const Expression& var, const Rational& lower,
                                                    const Rational& upper,
                                                    const Assumptions& assumptions,
                                                    const IntegrateOptions& options) {
  const AbsFnBreakpoints breakpoints = collect_abs_fn_breakpoints(expression, var, {});
  const std::vector<Rational>& roots = breakpoints.roots;
  if (!breakpoints.ok || roots.empty()) return std::nullopt;
  std::vector<Rational> edges{lower};
  for (const Rational& root : roots)
    if (lower < root && root < upper &&
        std::find(edges.begin(), edges.end(), root) == edges.end())
      edges.push_back(root);
  edges.push_back(upper);
  std::sort(edges.begin(), edges.end());
  std::vector<Expression> pieces;
  for (std::size_t i = 0; i + 1 < edges.size(); ++i) {
    const auto sample = canon_rat_div(canon_rat_add(edges[i], edges[i + 1]), Rational{2});
    if (!sample) return std::nullopt;
    const Expression rewritten = rewrite_abs_fn_sign(expression, var, *sample);
    const IntegrationResult piece = integrate_definite(
        rewritten,
        IteratedRange{var, canon_rat_expr(edges[i]), canon_rat_expr(edges[i + 1])},
        assumptions, options);
    if (!piece.resolved() || piece.status != IntegrationStatus::Closed) return std::nullopt;
    pieces.push_back(piece.value);
  }
  if (pieces.empty()) return std::nullopt;
  IntegrationResult outcome;
  outcome.status = IntegrationStatus::Closed;
  outcome.value = fold_exact(make_add(pieces));
  outcome.origin = ProofOrigin::VerificationBySubstitution;
  return outcome;
}

/**
 * @details Teorema nomeado G&R 3.253.4: ∫₀^∞ dx/(1+x⁴) = π/(2√2).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Prova (anti-SOLV-003): por x→1/x, ∫₀^∞ dx/(1+x⁴) = ∫₀^∞ x²dx/(1+x⁴); somando, 2I = ∫₀^∞ (1+x²)/(1+x⁴) dx = ∫₀^∞ dx/(x²+1/x²).
 * Com u = x − 1/x (du = (1+1/x²)dx) o integrando vira du/(u²+2) sobre ℝ, cuja primitiva
 * arctan(u/√2) fecha em π/√2; logo I = π/(2√2). A forma indefinida (frações parciais sobre
 * ℚ(√2)) segue fora — só a definida imprópria, provada aqui. Origem: RewritingProved.
 */
std::optional<IntegrationResult> quartic_reciprocal_definite(const Expression& expression,
                                                             const Expression& var,
                                                             const IteratedRange& range) {
  const Expression folded = fold_exact(expression);
  if (folded.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(folded) != 2) return std::nullopt;
  if (ast_arg_at(folded, 1).try_rational() != std::optional<Rational>{Rational{-1}}) return std::nullopt;
  const Expression base = ast_arg_at(folded, 0);
  std::vector<Expression> terms;
  canon_flatten(base, identity_of(AlgebraicNodeType::Add), terms);
  bool saw_one = false, saw_x4 = false;
  for (const Expression& term : terms) {
    if (term.try_rational() == std::optional<Rational>{Rational{1}}) { saw_one = true; continue; }
    if (term.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(term) == 2 &&
        expr_equal(ast_arg_at(term, 0), var) &&
        ast_arg_at(term, 1).try_rational() == std::optional<Rational>{Rational{4}}) {
      saw_x4 = true;
      continue;
    }
    return std::nullopt;
  }
  if (!saw_one || !saw_x4) return std::nullopt;
  const bool lower_zero = range.lower.try_rational() == std::optional<Rational>{Rational{0}};
  const bool upper_zero = range.upper.try_rational() == std::optional<Rational>{Rational{0}};
  const bool lower_inf = limit_detail::is_negative_infinity_bound(range.lower);
  const bool upper_inf = is_extended(range.upper) &&
                         extended_kind_of(range.upper) == ExtendedKind::PosInfinity;
  Expression value;
  if (lower_zero && upper_inf) {
    value = fold_exact(make_mul({rational(1, 2), constant("pi"),
                                 make_pow(number(2), rational(-1, 2))}));
  } else if (lower_inf && upper_zero) {
    value = fold_exact(make_mul({rational(1, 2), constant("pi"),
                                 make_pow(number(2), rational(-1, 2))}));
  } else if (lower_inf && upper_inf) {
    value = fold_exact(make_mul({constant("pi"), make_pow(number(2), rational(-1, 2))}));
  } else {
    return std::nullopt;
  }
  IntegrationResult outcome;
  outcome.status = IntegrationStatus::Closed;
  outcome.value = value;
  outcome.origin = ProofOrigin::RewritingProved;
  return outcome;
}

/**
 * @details Base (1 − var) na forma canônica add(1, mul(−1, var)).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 */
bool is_one_minus_var(const Expression& base, const Expression& var) {
  if (base.type() != identity_of(AlgebraicNodeType::Add)) return false;
  std::vector<Expression> terms;
  canon_flatten(base, identity_of(AlgebraicNodeType::Add), terms);
  bool saw_one = false, saw_neg_var = false;
  for (const Expression& term : terms) {
    if (term.try_rational() == std::optional<Rational>{Rational{1}}) { saw_one = true; continue; }
    if (term.type() == identity_of(AlgebraicNodeType::Mul) && ast_arg_count(term) == 2 &&
        term.try_rational() == std::nullopt) {
      std::vector<Expression> factors;
      canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
      bool neg_one = false, var_seen = false;
      for (const Expression& factor : factors) {
        if (factor.try_rational() == std::optional<Rational>{Rational{-1}}) neg_one = true;
        else if (expr_equal(factor, var)) var_seen = true;
        else return false;
      }
      if (neg_one && var_seen) { saw_neg_var = true; continue; }
    }
    return false;
  }
  return saw_one && saw_neg_var;
}

/**
 * @details [G&R 3.381] Beta: ∫₀¹ x^{p−1}(1−x)^{q−1} dx = Beta(p, q), Re(p), Re(q) > 0.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Casos inteiros já fecham pela rota polinomial (prioridade preservada: esta linha só dispara quando o expoente é simbólico — ver guarda abaixo). Status Conditional com as hipóteses publicadas.
 */
std::optional<IntegrationResult> beta_definite(const Expression& expression, const Expression& var,
                                               const IteratedRange& range) {
  if (range.lower.try_rational() != std::optional<Rational>{Rational{0}} ||
      range.upper.try_rational() != std::optional<Rational>{Rational{1}})
    return std::nullopt;
  const auto factors_opt = canon_flatten_range(fold_exact(expression), identity_of(AlgebraicNodeType::Mul), 2, 2);
  if (!factors_opt) return std::nullopt;
  const std::vector<Expression>& factors = factors_opt.value();  // named local: vive o escopo
  Expression p, q;
  bool saw_x = false, saw_one_minus_x = false;
  for (const Expression& factor : factors) {
    if (factor.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(factor) != 2) return std::nullopt;
    const Expression base = ast_arg_at(factor, 0);
    const Expression exponent = ast_arg_at(factor, 1);
    if (exponent.try_rational()) return std::nullopt;   // expoente racional: rota polinomial
    if (expr_equal(base, var) && !saw_x) {
      saw_x = true;
      p = fold_exact(exponent + number(1));
      continue;
    }
    if (!saw_one_minus_x && is_one_minus_var(base, var)) {
      saw_one_minus_x = true;
      q = fold_exact(exponent + number(1));
      continue;
    }
    return std::nullopt;
  }
  if (!saw_x || !saw_one_minus_x) return std::nullopt;
  IntegrationResult outcome;
  outcome.status = IntegrationStatus::Conditional;
  outcome.value = beta(p, q);
  outcome.conditions = Assumptions{greater(p, number(0)), greater(q, number(0))};
  outcome.origin = ProofOrigin::RewritingProved;
  return outcome;
}

/**
 * @details [G&R 3.484.5] ∫₀^∞ log(x)·e^{−x} dx = −γ (constante de Euler–Mascheroni, constant("gamma")): forma mônica log(x)·e^{−x} sobre [0, ∞) somente.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Ver justificativa no chamador.
 */
std::optional<IntegrationResult> euler_gamma_definite(const Expression& expression,
                                                      const Expression& var,
                                                      const IteratedRange& range) {
  if (range.lower.try_rational() != std::optional<Rational>{Rational{0}} ||
      !is_extended(range.upper) || extended_kind_of(range.upper) != ExtendedKind::PosInfinity)
    return std::nullopt;
  const auto factors_opt = canon_flatten_range(fold_exact(expression), identity_of(AlgebraicNodeType::Mul), 2, 2);
  if (!factors_opt) return std::nullopt;
  const std::vector<Expression>& factors = factors_opt.value();  // named local: vive o escopo
  bool saw_log = false, saw_exp = false;
  for (const Expression& factor : factors) {
    if (factor.type() == identity_of(FunctionalNodeType::Fn) && factor.fn_kind() == FnKind::Log &&
        ast_arg_count(factor) == 1 && expr_equal(ast_arg_at(factor, 0), var)) {
      if (saw_log) return std::nullopt;
      saw_log = true;
      continue;
    }
    if (factor.type() == identity_of(FunctionalNodeType::Fn) && factor.fn_kind() == FnKind::Exp &&
        ast_arg_count(factor) == 1 &&
        expr_equal(ast_arg_at(factor, 0), make_mul({number(-1), var}))) {
      if (saw_exp) return std::nullopt;
      saw_exp = true;
      continue;
    }
    return std::nullopt;
  }
  if (!saw_log || !saw_exp) return std::nullopt;
  IntegrationResult outcome;
  outcome.status = IntegrationStatus::Closed;
  outcome.value = make_mul({number(-1), constant("gamma")});
  outcome.origin = ProofOrigin::RewritingProved;
  return outcome;
}

/**
 * @details [R4] Semi-reta imprópria unilaterais: primitiva de oráculo primeiro, depois a cauda via improper_upper/lower_limit — o corpo idêntico dos dois gates de integrate_definite, unificado sem mover a ORDEM dos gates (contrato DEC-FUT-01 intacto).
 * @return IntegrationResult produzido pela operação.
 */
IntegrationResult half_line_via_primitive(const Expression& expression, const Expression& variable,
                                          const IntegRun& run, const IteratedRange& half_line,
                                          bool upper) {
  const auto outcome = verified_primitive_outcome(expression, variable, run);
  if (!outcome.value) {
    const IntegrationRefusal why =
        classify_primitive_failure(expression, variable, run.assumptions);
    return missing(outcome.failure,
                   why == IntegrationRefusal::None ? IntegrationRefusal::NoVerifiedPrimitive : why);
  }
  const auto improper = upper ? improper_upper_limit(expression, *outcome.value, half_line)
                              : improper_lower_limit(expression, *outcome.value, half_line);
  if (improper) return *improper;
  return missing(FailureKind::NotSupported);   // cauda não fecha em ℝ: ausência honesta
}

/* Teoremas nomeados antes de qualquer primitiva (ordem historica): quartica
 * recíproca simétrica, Beta e Euler–Mascheroni. */
/**
 * @details Aplica os teoremas nomeados antes de qualquer primitiva: quadrática recíproca simétrica,
 * Beta (G&R 3.381) e Euler–Mascheroni (G&R 3.484.5), nesta ordem.
 * @return Resultado fechado pelo primeiro teorema que fecha, ou nullopt quando nenhum fecha.
 */
std::optional<IntegrationResult> integrate_definite_named_theorems(const Expression& expression,
                                                                   const Expression& variable,
                                                                   const IteratedRange& range) {
  // [G&R 3.253.4] Teorema nomeado: 1/(1+x⁴) imprópria (simetria x→1/x) — antes de qualquer
  // primitiva (a indefinida sobre ℚ(√2) segue fora; a definida imprópria fecha aqui).
  if (const auto quartic = quartic_reciprocal_definite(expression, variable, range))
    return *quartic;
  // [G&R 3.381] Beta: ∫₀¹ x^{p−1}(1−x)^{q−1} dx = Beta(p, q) sob p, q > 0 (condições viajam).
  if (const auto beta_result = beta_definite(expression, variable, range))
    return *beta_result;
  // [G&R 3.484.5] Euler–Mascheroni: ∫₀^∞ log(x)·e^{−x} dx = −γ. Prova: Γ'(1) = −γ (derivada
  // de Γ em 1 é a definição de γ); a primitiva Ei(−x) − e^{−x}·log(x) da row_ei_log_exp tem
  // cauda 0 em +∞ (ei_tail + log dominado) e limite −γ em 0⁺ (Ei(−x) = γ + log x + O(x)).
  // Só a definida imprópria [0, ∞) — o limite em 0⁺ é o fato γ, fora do oráculo de derivação.
  if (const auto gamma_result = euler_gamma_definite(expression, variable, range))
    return *gamma_result;
  return std::nullopt;
}

/* [ABSTRACT-S2B] SIMETRIA ESTRUTURAL antes de qualquer primitiva: ∫₋ₐᵃ f = 0 sob odd(f)
 * DECLARADA (integrabilidade delegada à hypothesis, publicada em conditions). Par NÃO fecha:
 * gap formal even→2∫₀ᵃ segue ausência-com-motivo (sem nó de integral incomputada no AST). */
/**
 * @details Fecha ∫₋ₐᵃ f = 0 sob odd(f) declarada (integrabilidade delegada à hipótese).
 * @return Resultado Closed com origem UserAssumed, ou nullopt quando a simetria não se aplica.
 */
std::optional<IntegrationResult> integrate_definite_symmetric_odd(const Expression& expression,
                                                                  const IteratedRange& range,
                                                                  const IntegRun& run) {
  const auto symmetric = calc_integ::symmetric_odd_value(expression, range, run.assumptions);
  if (!symmetric) return std::nullopt;
  IntegrationResult closed_by_symmetry;
  closed_by_symmetry.status = IntegrationStatus::Closed;
  closed_by_symmetry.value = *symmetric;                   // number(0) exato, nunca palpite
  closed_by_symmetry.conditions = run.assumptions;         // carrier: hipóteses consumidas
  /* [SPRINT-2/F1] A simetria ímpar delega INTEGRABILIDADE à hipótese DECLARADA pelo chamador:
   * a origem honesta é UserAssumed (nunca prova — Def 9.1: verificar não valida enunciado);
   * as condições viajam no campo conditions ao lado. */
  closed_by_symmetry.origin = ProofOrigin::UserAssumed;
  return closed_by_symmetry;
}

/* Gates de semi-reta imprópria (DI-INTEG/DEF-INF): superior +∞, inferior −∞ e
 * ambas (aditividade em 0), nesta ordem. nullopt = nenhum gate de semi-reta se aplica. */
/**
 * @details Aplica os gates de semi-reta imprópria: superior +∞, inferior −∞ e ambas (aditividade em 0), nesta ordem.
 * @return Resultado do primeiro gate de semi-reta que fecha, ou nullopt quando nenhum se aplica.
 */
std::optional<IntegrationResult> integrate_definite_half_lines(const Expression& expression,
                                                               const IteratedRange& range,
                                                               const IntegRun& run,
                                                               const Expression& lower_bound,
                                                               const Expression& upper_bound) {
  /* [DI-INTEG/BUG-B] A semi-reta com borda SUPERIOR +∞ não dobra em Rational e morreu AQUI com
   * symbolic_bounds desde a reordenação DEC-FUT-01 dos gates — antes dela (9bb5c24, onde DEF-INF
   * nasceu) improper_upper_limit corria primeiro e ∫₁^∞ x⁻² dx fechava em 1. Capability quebrada é
   * consertada, nunca removida: restaurar o alcance SEM mover nenhum outro gate. O resto da disciplina
   * vive dentro de improper_upper_limit (ray_pole_status => Divergent PROVADO; cauda via limit()
   * público; DEC-34 para dobras exatas). Borda inferior infinita e bordas simbólicas seguem fora —
   * ausência honesta inalterada. */
  if (is_extended(upper_bound) && extended_kind_of(upper_bound) == ExtendedKind::PosInfinity &&
      (range.lower.try_rational() || pi_coefficient_mul_of(range.lower))) {
    return half_line_via_primitive(expression, range.variable, run,
                                   IteratedRange{range.variable, lower_bound, range.upper}, true);
  }
  /* [DEF-INF/−∞] Semi-reta (−∞, b] com b racional: espelho de improper_upper_limit (mesma
   * ordem dos gates — primitiva de oráculo primeiro, depois a cauda via limit() público).
   * Borda superior infinita segue no gate anterior; duas bordas infinitas seguem fora
   * (ausência honesta: cada semi-reta é provada independentemente, sem compor provas). */
  if (limit_detail::is_negative_infinity_bound(range.lower) && range.upper.try_rational()) {
    return half_line_via_primitive(expression, range.variable, run,
                                   IteratedRange{range.variable, range.lower, upper_bound}, false);
  }
  /* [DEF-INF/±∞] Duas semi-retas: aditividade (3.011) em 0 — ∫_{−∞}^{∞} = ∫_{−∞}^{0} + ∫_{0}^{∞},
   * cada metade pela sua porta de semi-reta sobre a MESMA primitiva de oráculo. Divergência em
   * qualquer metade ⇒ Divergent; ambas Closed ⇒ soma exata; ausência em qualquer metade ⇒
   * ausência honesta (provas independentes, nunca compostas por palpite). */
  if (limit_detail::is_negative_infinity_bound(range.lower) && is_extended(upper_bound) &&
      extended_kind_of(upper_bound) == ExtendedKind::PosInfinity) {
    const auto outcome = verified_primitive_outcome(expression, range.variable, run);
    if (!outcome.value) {
      const IntegrationRefusal why =
          classify_primitive_failure(expression, range.variable, run.assumptions);
      return missing(outcome.failure,
                     why == IntegrationRefusal::None ? IntegrationRefusal::NoVerifiedPrimitive : why);
    }
    const IteratedRange left{range.variable, range.lower, number(0)};
    const IteratedRange right{range.variable, number(0), range.upper};
    const auto left_res = improper_lower_limit(expression, *outcome.value, left);
    const auto right_res = improper_upper_limit(expression, *outcome.value, right);
    if (left_res && right_res) {
      if (left_res->status == IntegrationStatus::Divergent ||
          right_res->status == IntegrationStatus::Divergent) {
        IntegrationResult outcome;
        outcome.status = IntegrationStatus::Divergent;
        return outcome;
      }
      if (left_res->status == IntegrationStatus::Closed &&
          right_res->status == IntegrationStatus::Closed) {
        // simplify (não só fold_exact): soma de caudas idênticas (√π/2 + √π/2) precisa
        // fundir o termo em √π — a dobra exata sozinha deixa 2·(1/2·√π) solto.
        const Expression total = simplify(make_add({left_res->value, right_res->value}));
        if (!total.is_null()) {
          IntegrationResult outcome;
          outcome.status = IntegrationStatus::Closed;
          outcome.value = total;
          outcome.origin = ProofOrigin::VerificationBySubstitution;
          TRACE_STEP("integration/def_inf_both", expression, total,
                     "DEF-INF: (-inf, +inf) por aditividade em 0 — duas semi-retas provadas");
          return outcome;
        }
      }
    }
    return missing(FailureKind::NotSupported);
  }
  return std::nullopt;
}

/**
 * @details Indica se a borda é π ou e nu, ou múltiplo racional deles (π/2, 2π, −π/4).
 * @return true quando a borda é constante real conhecida desse tipo.
 */
bool known_real_mul_constant(const Expression& bound) {
    std::vector<Expression> factors;
    if (bound.type() == identity_of(AlgebraicNodeType::Mul)) canon_flatten(bound, identity_of(AlgebraicNodeType::Mul), factors);
    else factors.push_back(bound);
    bool saw_constant = false;
    for (const Expression& factor : factors) {
      if (expr_equal(factor, constant("pi")) || expr_equal(factor, constant("e"))) {
        if (saw_constant) return false;
        saw_constant = true;
        continue;
      }
      if (!factor.try_rational()) return false;
    }
    return saw_constant;
}

/* [SYM-BOUND] Bordas CONSTANTES reais (pi, e): classe FTC-formal de XDO-03 na face única.
 * A auditoria de intervalo exige racionais exatos (não existem fatos de ordem para e/pi aqui),
 * então a forma F(b)−F(a) publica como ConditionalUnchecked + formal_substitution — convergência
 * ASSUMIDA, nunca '[exato]' — sob primitiva confirmada pelo oráculo, guarda de colisão de borda
 * e recusa quando o integrando carrega risco de polo de catálogo. Símbolos livres ('a','b') e
 * infinitas seguem nos caminhos anteriores intactos. Decisão fail-closed registrada no ledger.
 * Constante real conhecida: π ou e NU, ou múltiplo RACIONAL deles (π/2, 2π, −π/4...).
 * Antes só a forma nua casava: π/2 caía em symbolic_bounds_not_rational e as integrais de
 * Wallis/trigonométricas sobre [0, π/2] recusavam sem motivo — a FTC-formal (com o gate de
 * continuidade) é o mesmo canal das bordas π/e. */
/**
 * @details Gate FTC-formal para bordas constantes reais (π, e): publica F(b)−F(a) como Closed ou
 * ConditionalUnchecked segundo a prova de continuidade em ℝ.
 * @return Resultado do gate, ou nullopt quando as bordas não são ambas formais (racional ou π/e).
 */
std::optional<IntegrationResult> integrate_definite_sym_bound(const Expression& expression,
                                                              const IteratedRange& range,
                                                              const IntegRun& run,
                                                              const Expression& lower_bound,
                                                              const Expression& upper_bound) {
  /* [SYM-BOUND] Bordas CONSTANTES reais (pi, e): classe FTC-formal de XDO-03 na face única.
   * A auditoria de intervalo exige racionais exatos (não existem fatos de ordem para e/pi aqui),
   * então a forma F(b)−F(a) publica como ConditionalUnchecked + formal_substitution — convergência
   * ASSUMIDA, nunca '[exato]' — sob primitiva confirmada pelo oráculo, guarda de colisão de borda
   * e recusa quando o integrandocarrega risco de polo de catálogo. Símbolos livres ('a','b') e
   * infinitas seguem nos caminhos anteriores intactos. Decisão fail-closed registrada no ledger. */
  // Constante real conhecida: π ou e NU, ou múltiplo RACIONAL deles (π/2, 2π, −π/4...).
  // Antes só a forma nua casava: π/2 caía em symbolic_bounds_not_rational e as integrais de
  // Wallis/trigonométricas sobre [0, π/2] recusavam sem motivo — a FTC-formal (com o gate de
  // continuidade) é o mesmo canal das bordas π/e.
  const bool lower_formal = lower_bound.try_rational().has_value() ||
                            known_real_mul_constant(lower_bound);
  const bool upper_formal = upper_bound.try_rational().has_value() ||
                            known_real_mul_constant(upper_bound);
  if (lower_formal && upper_formal &&
      !(lower_bound.try_rational().has_value() && upper_bound.try_rational().has_value())) {
    const auto formal_outcome = verified_primitive_outcome(expression, range.variable, run);
    if (!formal_outcome.value) {
      const IntegrationRefusal why =
          classify_primitive_failure(expression, range.variable, run.assumptions);
      return missing(formal_outcome.failure,
                     why == IntegrationRefusal::None ? IntegrationRefusal::NoVerifiedPrimitive : why);
    }
    const auto formal_primitive = formal_outcome.value;
    if (calc_integ::has_catalog_pole_risk(expression))
      return missing(FailureKind::NotSupported);   // malha transcendental: CU vetado (DEC-55)
    const Expression at_upper = calc_detail::eval_at(*formal_primitive, range.variable, range.upper);
    const Expression at_lower = calc_detail::eval_at(*formal_primitive, range.variable, range.lower);
    if (at_upper.is_null() || at_lower.is_null())
      return missing(FailureKind::NotSupported);   // avaliação na borda não dobra: ausência
    const Expression formal_diff =
        fold_exact(make_add({at_upper, make_mul({number(-1), at_lower})}));
    if (pole_collides_with_bound(formal_diff, CanonBudget{1024}).hit)
      return missing(FailureKind::NotSupported);   // singularidade CANONICAMENTE zero na borda
    IntegrationResult result;
    result.value = formal_diff;
    if (integrand_continuous_em_todo_R(expression)) {
      // Continuidade em ℝ PROVADA estruturalmente + primitiva de oráculo: a FTC vale em
      // qualquer intervalo real — π/e são constantes, não parâmetros — e F(b)−F(a) fecha
      // como Closed (mesmo ramo do FTC-PARAM; GT WL: Integrate[Cos[x],{x,0,Pi}]→0).
      result.status = IntegrationStatus::Closed;
      result.origin = ProofOrigin::VerificationBySubstitution;
      TRACE_STEP("integration/sym_bound_closed", expression, formal_diff,
                 "SYM-BOUND: bordas pi/e + primitiva de oráculo + continuidade em R => F(b)-F(a) Closed");
    } else {
      result.status = IntegrationStatus::ConditionalUnchecked;
      result.refusal = IntegrationRefusal::FormalSubstitutionUnverified;
      TRACE_STEP("integration/sym_bound_formal", expression, formal_diff,
                 "SYM-BOUND: bordas pi/e com primitiva de oráculo — F(b)-F(a) como condicional "
                 "(convergência assumida; auditoria de intervalo exige racionais)");
    }
    return result;
  }
  return std::nullopt;
}

/* [FTC-PARAM] Bordas SÍMBOLO-LIVRE ('a','b','x'): a classe FTC-formal da etapa iterada (XDO-03)
 * chega à face única — ordem ordenada pelo dono (API ja deveria ter suporte a FTC simbolica).
 * Primitiva CONFIRMADA PELO ORÁCULO ⇒ publica F(b)−F(a) como Expressão paramétrica, com status
 * honesto segundo o gate estrutural de continuidade:
 *   - integrando contínuo em toda R (integrand_continuous_em_todo_R): Closed — a FTC vale em
 *     qualquer intervalo real, nada a assumir (GT WL: Integrate[u²,{u,0,x}]→x³/3);
 *   - fora do gate (dominio depende do parâmetro): ConditionalUnchecked + FormalSubstitution-
 *     Unverified — MESMA semântica da via pi/e acima (convergência ASSUMIDA, nunca '[exato]').
 * Toda caminho de falha devolve a recusa ATUAL SymbolicBounds intata (ausência ≠ palpite); o
 * veto DEC-55 sobre malhas de catálogo também vale aqui (1/x em [1,a] segue recusado — pin vivo).
 * Bordas infinitas seguem fora da fatia (os caminhos improper/DI-INTEG anteriores não se movem) e
 * a autorreferência à própria variável de integração também fica de fora (caso patológico). */
/**
 * @details Gate FTC paramétrico para bordas símbolo-livres ('a','b','x'): publica F(b)−F(a)
 * como Closed ou ConditionalUnchecked segundo a prova de continuidade em ℝ.
 * @return Resultado do gate, ou nullopt quando nenhuma borda é paramétrica.
 */
std::optional<IntegrationResult> integrate_definite_ftc_parametric(const Expression& expression,
                                                                   const IteratedRange& range,
                                                                   const IntegRun& run,
                                                                   const Expression& lower_bound,
                                                                   const Expression& upper_bound) {
const auto bound_is_parametric = [&](const Expression& bound) {
    if (bound.is_null() || is_extended(bound)) return false;
    if (bound.try_rational().has_value() || known_real_mul_constant(bound)) return false;
    if (!has_free_symbol(bound)) return false;   // numeral não-racional comum cai adiante
    return !expr_equal(bound, range.variable);
  };
  if (bound_is_parametric(lower_bound) || bound_is_parametric(upper_bound)) {
    const auto parametric_outcome = verified_primitive_outcome(expression, range.variable, run);
    if (!parametric_outcome.value)
      return missing(parametric_outcome.failure, IntegrationRefusal::SymbolicBounds);
    const auto parametric_primitive = parametric_outcome.value;
    if (calc_integ::has_catalog_pole_risk(expression))
      return missing(FailureKind::NotSupported, IntegrationRefusal::SymbolicBounds);  // DEC-55: CU vetado
    const Expression at_upper =
        calc_detail::eval_at(*parametric_primitive, range.variable, range.upper);
    const Expression at_lower =
        calc_detail::eval_at(*parametric_primitive, range.variable, range.lower);
    if (at_upper.is_null() || at_lower.is_null())
      return missing(FailureKind::NotSupported, IntegrationRefusal::SymbolicBounds);
    const Expression parametric_diff =
        fold_exact(make_add({at_upper, make_mul({number(-1), at_lower})}));
    if (pole_collides_with_bound(parametric_diff, CanonBudget{1024}).hit)
      return missing(FailureKind::NotSupported, IntegrationRefusal::SymbolicBounds);
    IntegrationResult result;
    result.value = parametric_diff;
    result.conditions = run.assumptions;   // hipóteses do chamador viajam com a forma publicada
    if (integrand_continuous_em_todo_R(expression)) {
      result.status = IntegrationStatus::Closed;   // f contínua em R ⇒ FTC vale em todo intervalo real
      /* [SPRINT-2/F1] continuidade em R PROVADA estruturalmente + primitiva de oráculo: o valor
       * F(b)-F(a) fecha pela substituição na regra => VerificationBySubstitution (o ramo else
       * permanece Unverified — condição pendente é ausência de prova, não hipótese do chamador). */
      result.origin = ProofOrigin::VerificationBySubstitution;
      TRACE_STEP("integration/ftc_parametric", expression, parametric_diff,
                 "FTC-PARAM: bordas símbolo-livre + primitiva de oráculo + continuidade em R => "
                 "F(b)-F(a) como Closed (GT WL: x^3/3)");
    } else {
      result.status = IntegrationStatus::ConditionalUnchecked;
      result.refusal = IntegrationRefusal::FormalSubstitutionUnverified;
      TRACE_STEP("integration/ftc_parametric_formal", expression, parametric_diff,
                 "FTC-PARAM: dominio depende do parametro -> F(b)-F(a) condicional-não-verificado "
                 "(mesma semântica da via de borda pi/e)");
    }
    return result;
  }
  return std::nullopt;
}

/// Núcleo de integrate_definite(): teoremas nomeados, simetria, half-lines e FTC antes das bordas racionais.
IntegrationResult integrate_definite_impl(const Expression& expression, const IteratedRange& range,
                                     const Assumptions& assumptions, const IntegrateOptions& options) {
  const IntegRun run{options, assumptions, PrimitiveAttemptDiag{}};
  (void)run.opts.constants;   // a constante cancela em F(b)−F(a); políticas não alteram o valor;
                             // principal_value é intenção registrada — pela política C o status
                             // declarativo sai igual com ou sem o flag (QV2 item 6).
  if (expression.is_null() || range.variable.is_null()) {
    IntegrationResult refused;
    refused.failure = FailureKind::InvalidArgument;
    return refused;
  }
  if (const auto named = integrate_definite_named_theorems(expression, range.variable, range))
    return *named;
  if (const auto symmetric = integrate_definite_symmetric_odd(expression, range, run))
    return *symmetric;
  // [DEC-FUT-01] ORDEM DOS GATES: o gate de sonoridade roda ANTES da busca por primitiva. Motivo
  // medido: um integrando cuja primitiva é incapaz (x/(x⁴−7x²+10): quartica sem raiz racional sobre
  // Q) recusava por "sem primitiva" MASCANDO a divergência já provável pelos polos irracionais.
  // Divergência é afirmação sobre o integrando, não subproduto da primitiva — quem tem prova de polo
  // interno a publica; a recusa por falta de primitiva continua existindo para os casos SEM polo.
  /* [DEFNAMED/GATE] Borda com sinal negativo vem CANONICAMENTE como neg(literal) e try_rational() nao
   * dobra essa forma: medido, intg(1/x,x,-1,1) caía em 'symbolic_bounds_not_rational' apesar de as
   * bordas serem racionais — nome errado eh pior que ausencia de nome. Fold antes do gate devolve a
   * forma racional ao analisador e a recusa passa a vir do sitio correto (polo interno, abaixo). */
  const Expression lower_bound = fold_exact(range.lower);
  const Expression upper_bound = fold_exact(range.upper);
  if (const auto half_line = integrate_definite_half_lines(expression, range, run, lower_bound,
                                                            upper_bound))
    return *half_line;
  if (const auto sym = integrate_definite_sym_bound(expression, range, run, lower_bound,
                                                    upper_bound))
    return *sym;
  if (const auto ftc = integrate_definite_ftc_parametric(expression, range, run, lower_bound,
                                                         upper_bound))
    return *ftc;
  const auto lower = lower_bound.try_rational();
  const auto upper = upper_bound.try_rational();
  if (!lower || !upper)
    return missing(FailureKind::NotSupported, IntegrationRefusal::SymbolicBounds); // bordas que nao dobram em racional
  // Bordas invertidas: os audits de polo assumem intervalo [min, max]; a FTC
  // F(b)−F(a) já dá o sinal certo com as bordas originais, então só o gate e
  // o split recebem o intervalo ordenado.
  const bool reversed = *upper < *lower;
  const Rational lo = reversed ? *upper : *lower;
  const Rational hi = reversed ? *lower : *upper;
  const PoleGateOutcome pole_gate = pole_gate_publication(
      expression, range.variable, lo, hi, run.opts.principal_value);
  const bool algebraic_inconclusive = pole_gate.inconclusive;
  if (pole_gate.published) return *pole_gate.published;
  // Split de |·| por aditividade (3.011): abs(u) com u afim racional divide o intervalo nas
  // raízes e fecha por pedaços reescritos; ausência ⇒ caminho normal abaixo (recusa honesta).
  if (const auto split = abs_split_definite(expression, range.variable, lo, hi,
                                            run.assumptions, run.opts))
    return *split;
  if (algebraic_inconclusive) {
    // Pole placement could not be decided exactly (or the walk budget
    // was exhausted): no publication is possible either way -- a found
    // primitive would be refused by the check below, and a missing one
    // is Unevaluated regardless. Skip the (expensive) primitive search
    // and the oracle verification entirely; the named refusal is the
    // only reachable outcome. Soundness: fail closed, as before.
    return missing(FailureKind::NotSupported, IntegrationRefusal::PolePlacementInconclusive);
  }
  /* [QUAD-PARAM/2a] A face definida buscava a primitiva SEM as hipóteses nem as opções do chamador
   * (default IntegRun{}), o que deixava invisíveis todas as linhas gated em domínio/hipótese — medido:
   * intg(1/(x*x+a),x,1,2) recusava mesmo com 'assume a > 0' já resolvendo a face indefinida. Passar o
   * run alinha as duas faces; o lote medido antes/depois mostra o que mudou de fato. */
  const auto outcome = verified_primitive_outcome(expression, range.variable, run);
  if (!outcome.value) {
    /* [QUAD-PARAM] Na face definida a causa antiga (no_verified_primitive) era verdadeira masGENÉRICA:
     * quando o formato é o quadratico-paramétrico ela passa a dizer o que falta de concreto. */
    const IntegrationRefusal why = classify_primitive_failure(expression, range.variable,
                                                              run.assumptions);
    return missing(outcome.failure,
                   why == IntegrationRefusal::None ? IntegrationRefusal::NoVerifiedPrimitive : why);
  }
  const auto primitive = outcome.value;  // alias local: restante do gate historico inalterado
  if (const auto improper = improper_upper_limit(expression, *primitive, range)) return *improper;
  if (algebraic_inconclusive) {                        // [SHC-248] fail-closed named refusal
    TRACE_STEP("integration/cal001_widening", expression, Expression(),
               "SHC-248/DEC-FUT-01/OAD-103: polo algébrico interior nao decidivel exatamente ou "
               "orcamento do walk de polos estourado - recusa nomeada NotSupported em vez de "
               "publicacao Closed");
    return missing(FailureKind::NotSupported, IntegrationRefusal::PolePlacementInconclusive);
  }
  const Expression at_lower = calc_detail::eval_at(*primitive, range.variable, range.lower);
  const Expression at_upper = calc_detail::eval_at(*primitive, range.variable, range.upper);
  const auto value_lower = at_lower.try_rational();
  const auto value_upper = at_upper.try_rational();
  if (value_lower && value_upper) {
    IntegrationResult result;
    result.status = IntegrationStatus::Closed;
    result.value = canon_rat_expr(canon_rat_add(*value_upper, canon_rat_neg(*value_lower)));
    /* [SPRINT-2/F1] FTC racional: primitiva de oráculo + avaliações e diferença exatas em Q. */
    result.origin = ProofOrigin::VerificationBySubstitution;
    return result;
  }
  // [DEF-EVAL] valor simbólico FECHADO: quando uma borda não dobra em racional (log 2, e−1,
  // log(e)…), a FTC publica F(b)−F(a) como estrutura EXATA — desde que o resultado esteja bem
  // definido em ℝ (is_closed_form: sem símbolo livre, sem log/potência fora do domínio). A mesma
  // base de confiança da rota racional: oráculo de derivação + gate CAL-001 acima. Nada é
  // aproximado; o que não fecha DomínioReal continua ausência honesta (def56-53/54 intactos).
  const Expression closed_value =
      fold_exact(make_add({at_upper, make_mul({number(-1), at_lower})}));
  if (calc_detail::is_closed_form(closed_value)) {
    IntegrationResult result;
    result.status = IntegrationStatus::Closed;
    result.value = closed_value;
    /* [SPRINT-2/F1] DEF-EVAL: mesma base de confiança da rota racional (oráculo + gate CAL-001). */
    result.origin = ProofOrigin::VerificationBySubstitution;
    TRACE_STEP("integration/def_eval", expression, closed_value,
               "DEF-EVAL: F(b)-F(a) publicado como forma exata quando as bordas nao dobram em Racional");
    return result;
  }
  /* [DEF-REAL] Denominador SEM ZERO REAL sob as hipóteses declaradas: a primitiva já foi confirmada pelo
   * oráculo contra o integrando original e a integrando é contínuo em toda reta — logo a FTC vale e o
   * valor é FECHADO, condicionado às hipóteses que vão publicadas em conditions. Caso medido antes desta
   * linha: 'assume a > 0' + intg(1/(x*x+a),x,1,2) saía como <formal_substitution> com "dominio_real_nao
   * provedo", rotulando de DESCONHECIDO um estado que as próprias hipóteses do chamador decidem. */
  if (const auto den = reciprocal_denominator_of(expression, run.assumptions)) {
    if (denominator_positive_add_under(*den, range.variable, run.assumptions)) {
      IntegrationResult result;
      result.status = IntegrationStatus::Closed;
      result.value = closed_value;
      result.conditions = run.assumptions;   /* o que foi assumido VIAJA com o resultado */
      /* [SPRINT-2/F1] DEF-REAL: valor fechado pela cadeia verificada (oráculo + gate CAL-001);
       * as hipóteses do chamador que decidem o domínio viajam em conditions — o canal delas é
       * Assumptions, não a origem (que descreve a PROVA do valor). */
      result.origin = ProofOrigin::VerificationBySubstitution;
      TRACE_STEP("integration/def_real", expression, closed_value,
                 "DEF-REAL: denominador sem zero real sob hipóteses publicadas -> FTC integral, "
                 "valor fechado condicional às hypotheses do chamador");
      return result;
    }
  }
  /* [DEFNAMED] A candidata existe, mas is_closed_form() nao certificou dominio real: simbolo livre ou
   * log/potencia fora de R. Caso medido na tela do dono: intg(log(x^2-a^2),x,0,2) — 'a' simbolico
   * impede provar o dominio. Publicar qualquer valor aqui seria inventar; o nome diz o por quê. */
  /* [FORMAL] Decisao do dono: a substituicao F(b)-F(a) E uma expressao legítima — escreve-la nao exige
   * hipotese, assim como escrever 1/a. O que nao se pode érotulá-la de valor EXATO da definida quando o
   * dominio em R depende de parametro livre. Entao ela e PUBLICADA como expressao, com status
   * ConditionalUnchecked e a pendencia tipada (FormalSubstitutionUnverified): quem le recebe a forma e
   * sabe que a validade não foi provada — nem "[exato]", nem ausencia muda.
   * Contraexemplo que impede o rotulo forte, medido: intg(1/x,x,0,1) diverge e intg(log(x^2-9),x,0,2)
   * tem integrando complexo em toda a faixa; substituicao formal nesses casos publicaria numero falso. */
  /* [FORMAL/ESCOPO] A publicacao condicional vale quando sobra PARAMETRO LIVRE: ai a expressao e uma
   * resposta algebraica legitima ('escrever 1/a nao exige hipotese') e o que falta é so provar dominio.
   * Quando tudo ja e numerico e ainda assim is_closed_form falhou (medido: log(x^2-9) em [0,2], cujo
   * integrando e complexo em toda a faixa), nao ha parametro para conditionar — o valor definido real
   * la simplesmente nao existe, e a recusa nomeada continua sendo a resposta correta. */
  /* [DI-INTEG/E] Empate com o Mathematica (decisão do dono): valor numérico ainda não certificável
   * apenas por logs de argumento negativo nas bordas — polo PROVADAMENTE fora do fechado — fecha por
   * ln|g| exatamente como Integrate[] do WL (testemunhas: -Log[2], -ArcTanh[1/2], -(1/6)Log[5/2]).
   * Integrando precisa ser RECÍPROCO REAL: log(x²-9) em [0,2] tem valor COMPLEXO no WL (medido)
   * e permanece recusa nomeada. Falha em qualquer gate => comportamento anterior intacto. */
  if (!has_free_symbol(closed_value) && split_reciprocal(expression, &run.assumptions)) {
    const AbsWrappedLogResult abs_wrapped = abs_wrapped_log_args(closed_value);
    const Expression& abs_value = abs_wrapped.value;
    if (abs_wrapped.changed && calc_detail::is_closed_form(abs_value)) {
      IntegrationResult result;
      result.status = IntegrationStatus::Closed;
      result.value = abs_value;
      /* [SPRINT-2/F1] DI-INTEG/E: ln|.| é REESCRITA estrutural sobre a forma já verificada do
       * recíproco real sem polo no fechado — a cadeia que fecha o valor é a reescrita sonora. */
      result.origin = ProofOrigin::RewritingProved;
      TRACE_STEP("integration/def_abs", expression, abs_value,
                 "DI-INTEG/E: logs de constantes negativas reescritos por ln|.| sob integrando "
                 "recíproco real sem polo no fechado — mesma resolução do WL (owner ruling)");
      return result;
    }
  }
  if (!has_free_symbol(closed_value)) {
    TRACE_STEP("integration/def_eval_refused", expression, Expression(),
               "DEFNAMED: F(b)-F(a) numerico nao certificavel em R (integrando fora do dominio real)");
    return missing(FailureKind::NotSupported, IntegrationRefusal::ClosedFormNotCertified);
  }
  {
    IntegrationResult result;
    result.status = IntegrationStatus::ConditionalUnchecked;
    result.value = closed_value;
    result.refusal = IntegrationRefusal::FormalSubstitutionUnverified;
    TRACE_STEP("integration/def_eval_formal", expression, closed_value,
               "FORMAL: F(b)-F(a) publicado como expressao condicional; dominio real nao provado");
    return result;
  }
}

IntegrationResult integrate_definite(const Expression& expression, const IteratedRange& range,
                                     const Assumptions& assumptions, const IntegrateOptions& options) {
  return publish_conditions(
      integrate_definite_impl(expression, range, assumptions, options));
}

namespace {

/**
 * @details Estágio interno de faixa com borda SIMBÓLICA (variável de outra faixa iterada): a definida vira F(borda superior) − F(borda inferior) por FTC formal sob primitiva CONFIRMADA PELO ORÁCULO (verified_primitive — mesma base de confiança da definida pública).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Ausência honesta fora do alcance: sem primitiva verificável não há valor. Domínio de convergência segue o contrato da fase (bordas simbólicas plenas pertencem ao engine de limites — gap XDO-03 registrado).
 * Valor da primitiva numa borda de estágio: borda INFINITA via limit() (substituição crua
 * deixaria erf(±oo) solto); borda finita via eval_at. Ausência honesta em qualquer falha.
 */
std::optional<Expression> staged_bound_value(const Expression& primitive, const Expression& var,
                                             const Expression& bound) {
  if (is_extended(bound) && extended_kind_of(bound) == ExtendedKind::PosInfinity) {
    const LimitResult tail = limit(primitive, limit_point(var, positive_infinity()));
    if (tail.status != LimitStatus::Exists || !tail.resolved() || tail.value.is_null())
      return std::nullopt;
    return tail.value;
  }
  if (limit_detail::is_negative_infinity_bound(bound)) {
    const LimitResult tail = limit(primitive, limit_point(var, negative_infinity()));
    if (tail.status != LimitStatus::Exists || !tail.resolved() || tail.value.is_null())
      return std::nullopt;
    return tail.value;
  }
  const Expression value = calc_detail::eval_at(primitive, var, bound);
  return value.is_null() ? std::nullopt : std::optional<Expression>{value};
}

/**
 * @details Calcula F(b) − F(a) de uma primitiva verificada nas bordas de uma faixa, recusando quando alguma avaliação de fronteira falha.
 * @param e integrando.
 * @param range faixa iterada.
 * @return Diferença de fronteiras, ou nullopt sem primitiva verificada.
 */
std::optional<Expression> staged_bound_difference(const Expression& e, const IteratedRange& range) {
  if (e.is_null() || range.variable.is_null()) return std::nullopt;
  const auto primitive = verified_primitive(e, range.variable);
  if (!primitive) return std::nullopt;
  const auto at_upper = staged_bound_value(*primitive, range.variable, range.upper);
  const auto at_lower = staged_bound_value(*primitive, range.variable, range.lower);
  if (!at_upper || !at_lower) return std::nullopt;
  return fold_exact(make_add({*at_upper, make_mul({number(-1), *at_lower})}));
}

/**
 * @details DEMONSTRAÇÃO DA GUARDA DE COLISÃO (anti-SOLV-003 genérico; estrutura, não lookup): a forma formal F(b)−F(a) da FTC só é publicação honesta se a primitiva está DEFINIDA nas bordas.
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note Quando a substituição das bordas deixa alguma base de Log ou de potência recíproca CANONICAMENTE ZERO (literal 0, ou identidade tipo add(a,−a) que a camada canônica funde em 0), o valor blow-up NA borda: se o polo realmente colide depende de decisão de sinal/parâmetro (motor de limites/assumptions — fora deste estágio), então RECUSAMOS aqui com ausência estruturada em vez de publicar uma forma com singularidade na fronteira. A decisão "é identicamente zero" vem da camada canônica COMPARTILHADA (canon_polynomial/canon_is_zero — mesma verdade do resto do módulo, sem segundo normalizador); nada mais é avaliado.
 * POR QUE audit_poles/principal_value_form NÃO são reutilizados aqui: ambas exigem fronteiras
 * RACIONAIS para auditar o intervalo fechado (domínio XDO-07/CAL-001) — borda simbólica não
 * admite essa auditoria; a guarda de substituição cobre exatamente esse domínio disjunto.
 */
struct CanonBudgetCheck {
  bool is_zero = false;
  CanonBudget budget;   // orçamento restante após a canonização (move-only)
};
CanonBudgetCheck base_identically_zero(const Expression& base, CanonBudget budget) {
  const auto poly = canon_polynomial(base, Assumptions{}, budget);
  return CanonBudgetCheck{poly && canon_is_zero(*poly), std::move(budget)};
}

/**
 * @details Indica se uma expressão contém Log ou potência recíproca cuja base é identicamente zero, sinal de polo colidindo com a fronteira.
 * @param expression expressão examinada.
 * @param budget orçamento de canonização.
 * @return True somente para base canonicamente zero em Log ou potência negativa.
 */
PoleCollisionCheck pole_collides_with_bound(const Expression& expression, CanonBudget budget) {
  if (expression.is_null()) return {false, std::move(budget)};
  if (ast_arg_count(expression) != 0) {
    CanonBudgetCheck zero_check = base_identically_zero(ast_arg_at(expression, 0), std::move(budget));
    budget = std::move(zero_check.budget);
    if (zero_check.is_zero) {
      if (expression.type() == identity_of(FunctionalNodeType::Fn) && expression.fn_kind() == FnKind::Log)
        return {true, std::move(budget)};
      if (expression.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expression) == 2)
        if (const auto power = ast_arg_at(expression, 1).try_rational())
          if (power->is_negative()) return {true, std::move(budget)};   // 0^(−q): divergência literal na borda
    }
  }
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
    PoleCollisionCheck child = pole_collides_with_bound(ast_arg_at(expression, ast_arg_i), std::move(budget));
    budget = std::move(child.budget);
    if (child.hit) return {true, std::move(budget)};
  }
  return {false, std::move(budget)};
}

/**
 * @details Resultado FTC-FORMAL sob primitiva CONFIRMADA PELO ORÁCULO: publica F(b)−F(a) como ConditionalUnchecked — a MESMA semântica documentada do close_outer_stage vigente (convergência assumida; forma provada por derivação em cada estágio; unverified()=true observa o rótulo).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Sem prova de fechamento (colisão de borda ou sem primitiva verificável) devolve nullopt:
 * AUSÊNCIA honesta, nunca ConditionalUnchecked por conveniência.
 */
std::optional<IntegrationResult> formal_stage_result(const Expression& accumulated,
                                                     const IteratedRange& range) {
  // [DEC-55] borda SIMBÓLICA não admite auditoria de intervalo racional: qualquer nó-de-risco da
  // catalogação (tan, recíprocos de sin/cos/tan) deixa a continuidade não-provável ⇒ recusa; CU
  // está VETADO para esta classe (não entrega número atravessando polo de Fn).
  if (calc_integ::has_catalog_pole_risk(accumulated)) return std::nullopt;
  const auto difference = staged_bound_difference(accumulated, range);
  if (!difference) return std::nullopt;
  if (pole_collides_with_bound(*difference, CanonBudget{1024}).hit) return std::nullopt;
  IntegrationResult result;
  result.status = IntegrationStatus::ConditionalUnchecked;
  result.value = *difference;
  TRACE_STEP("integrate/formal_boundary", accumulated, *difference,
             "FTC-formal F(b)-F(a) sob primitiva confirmada pelo oráculo; convergência assumida");
  return result;
}

/**
 * @details Indica se ambas as bordas de uma faixa iterada são racionais literais.
 * @param range faixa iterada.
 * @return True somente quando inferior e superior são racionais.
 */
bool rational_bounds(const IteratedRange& range) {
  return range.lower.try_rational().has_value() && range.upper.try_rational().has_value();
}

/**
 * @details [SPRINT-0/DEF-2] Detectores de ordem INVÁLIDA em faixas iteradas (regra da casa: primeira entrada = MAIS EXTERNA; estágios internos fecham antes).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note A borda de uma faixa k só pode referenciar variáveis ainda vivas — as de faixas EXTERIORES (índice < k). Se referencia a variável de uma faixa INTERNA (índice > k, já consumida), a forma publicada carrega um símbolo que não existe mais naquele ponto da iteração: dependência invertida. UAF-CALC-POLE respeitado: args()/node são lidos por laço com cópia controlada, sem referência a temporários.
 */
bool references_variable(const Expression& expression, const Expression& var) {
  if (expression.is_null() || var.is_null()) return false;
  if (expr_equal(expression, var)) return true;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
    const Expression arg = ast_arg_at(expression, ast_arg_i);
    if (references_variable(arg, var)) return true;
  }
  return false;
}

/**
 * @details Indica se alguma borda de uma faixa iterada referencia a variável de uma faixa mais interna, violando a ordem de avaliação.
 * @param ranges faixas iteradas, primeira mais externa.
 * @return True somente para dependência invertida entre bordas e variáveis internas.
 */
bool iter_ranges_inverted(const std::vector<IteratedRange>& ranges) {
  for (std::size_t k = 0; k < ranges.size(); ++k)
    for (std::size_t j = k + 1; j < ranges.size(); ++j)
      if (references_variable(ranges[k].lower, ranges[j].variable) ||
          references_variable(ranges[k].upper, ranges[j].variable))
        return true;
  return false;
}

/**
 * @details Etapa externa com borda RACIONAL: tenta primeiro a definida pública (exata/PV/Divergent); quando falha por valor NÃO dobrável (acumulada paramétrica), cai no caminho FTC-formal SOMENTE com o gate CAL-001 provando ausência de polo no intervalo fechado — reuso direto de has_interior_pole como verificação de continuidade de F sobre o intervalo (sem segunda verdade; a mesma base de confiança que impediu a regressão ∫₋₁¹x⁻²dx = −2).
 * @return IntegrationResult produzido pela operação.
 * @note Sem prova ⇒ propaga a ausência ORIGINAL estruturada: publica apenas o que a prova fecha.
 */
IntegrationResult close_rational_outer(const Expression& accumulated, const IteratedRange& outer,
                                       const IntegRun& options) {
  const IntegrationResult definite = integrate_definite(accumulated, outer, options.assumptions, options.opts);
  if (definite.resolved()) return definite;
  const auto lower = outer.lower.try_rational();
  const auto upper = outer.upper.try_rational();
  if (!lower || !upper) return definite;
  if (calc_integ::has_interior_pole(accumulated, outer.variable, *lower, *upper)) return definite;
  // [SHC-248] Same blindness reached this continuity proof: proven OR undecidable algebraic poles both
  // propagate the original structural absence instead of publishing ConditionalUnchecked formally.
  {
    const AlgebraicBaseAudit widened =
        audit_polynomial_base_roots(accumulated, outer.variable, *lower, *upper, PoleWalkBudget{})
            .audit;
    if (widened.proven_pole || widened.inconclusive) return definite;
  }
  // [DEC-55] mesma cegueira no estágio iterado: malha transcendental não-auditada aqui derrubaria
  // a continuidade assumida do ConditionalUnchecked — sem prova de ausência, propaga a ausência.
  if (calc_integ::transcendental_pole_verdict(accumulated, outer.variable, *lower, *upper) !=
      calc_integ::TransPoleVerdict::Clear)
    return definite;
  if (const auto formal = formal_stage_result(accumulated, outer)) return *formal;
  return definite;   // propaga o motivo estruturado original
}

/**
 * @details Última etapa consome a acumulada na faixa MAIS EXTERNA (ranges.front(), feita por último — ordem documentada no header).
 * @return IntegrationResult produzido pela operação.
 * @note Bordas racionais seguem o caminho público exato (com o fallback demonstrado acima); borda simbólica produz a forma F(b)−F(a) sob primitiva verificada pelo oráculo E guarda de colisão de borda (ConditionalUnchecked: convergência assumida).
 */
IntegrationResult close_outer_stage(const Expression& accumulated,
                                    const std::vector<IteratedRange>& ranges,
                                    const IntegRun& options) {
  const IteratedRange& outer = ranges.front();
  IntegrationResult result;
  if (rational_bounds(outer))
    result = close_rational_outer(accumulated, outer, options);
  else if (const auto formal = formal_stage_result(accumulated, outer))
    result = *formal;
  else
    return missing(FailureKind::NotSupported);
  /* [SPRINT-0/DEF-2] CAUSA TIPADA append-only (IterRangeInverted): a publicação ConditionalUnchecked
   * permanece HONESTA e byte-a-byte idêntica à vigente (valor/forma/status inalterados — goldens
   * preservados); o que muda é o canal diagnosticar POR QUÊ ficou unchecked quando a ordem das
   * faixas é impossível (borda externa referenciando variável interna já consumida). Sem isto o
   * usuário não distinguia "ordem invertida" de pendência genérica (audit §6.4 defecto #2). */
  if (result.status == IntegrationStatus::ConditionalUnchecked && iter_ranges_inverted(ranges))
    result.refusal = IntegrationRefusal::IterRangeInverted;
  return result;
}

}  // namespace

/**
 * @details Faixas iteradas ANINHADAS (domínios cruzados, auditoria gr-X04): cada estágio interno usa ConstantPolicy::None (constante intermediária poluiria o integrando externo; nas definidas ela cancela de qualquer forma em F(b)−F(a)).
 * @return IntegrationResult produzido pela operação.
 * @note Estágios com borda simbólica produzem a forma F(b)−F(a) sob primitiva verificada; a etapa externa fecha por FTC racional quando possível.
 */
IntegrationResult integrate_iterated_impl(const Expression& expression,
                                     const std::vector<IteratedRange>& ranges,
                                     const Assumptions& assumptions, const IntegrateOptions& options) {
  const IntegRun run{options, assumptions, PrimitiveAttemptDiag{}};
  if (ranges.empty()) return missing(FailureKind::InvalidArgument);
  /* [SPRINT-2/L1] BINDING INVÁLIDO antes de qualquer estágio: variável repetida na lista faz duas
   * faixas brigarem pelo MESMO símbolo — o motor antigo dobrava as faixas e publicava um número
   * Closed sem prova de domínio (medido: f=x, {x,0,1},{x,0,2} ⇒ 2; WL devolve 2·y para x·y — forma
   * que nem o oráculo define). Sem prova nada publicado: recusa tipada append-only. */
  for (std::size_t k = 0; k < ranges.size(); ++k)
    for (std::size_t j = k + 1; j < ranges.size(); ++j)
      if (expr_equal(ranges[k].variable, ranges[j].variable))
        return missing(FailureKind::InvalidArgument, IntegrationRefusal::DuplicateRangeVariable);
  if (ranges.size() == 1) {
    const IntegrationResult definite = integrate_definite(expression, ranges.front(), run.assumptions, run.opts);
    // Fronteiras RACIONAIS preservam a delegação íntegra à definida (exata/PV/Divergent/ausência —
    // pins vigentes). Borda SIMBÓLICA única ganha o caminho FTC-formal da classe (i): forma
    // F(b)−F(a) sob primitiva confirmada pelo oráculo + guarda de colisão de borda.
    if (definite.resolved() || rational_bounds(ranges.front())) return definite;
    if (const auto formal = formal_stage_result(expression, ranges.front())) return *formal;
    return missing(FailureKind::NotSupported);
  }
  IntegrateOptions stage_opts = run.opts;
  stage_opts.constants = ConstantPolicy::None;
  const IntegRun stage_run{stage_opts, run.assumptions, PrimitiveAttemptDiag{}};
  std::optional<Expression> accumulated = expression;
  // Estágios internos: da faixa MAIS INTERNA (fim) para fora, até sobrar a variável externa.
  for (std::size_t k = ranges.size(); k-- > 1;) {
    const IteratedRange& range = ranges[k];
    if (rational_bounds(range)) {
      const IntegrationResult definite = integrate_definite(*accumulated, range, stage_run.assumptions, stage_run.opts);
      if (definite.resolved()) {
        accumulated = definite.value;
        continue;
      }
      // Bordas racionais mas valor de estágio NÃO-numérico (ex.: ∫₀¹t dx = t, ordem trocada
      // auditada XD4): cai no caminho formal FTC — mesma base de oráculo, forma exata.
      const auto difference = staged_bound_difference(*accumulated, range);
      if (!difference) return definite;   // propaga o motivo estruturado do caminho público
      accumulated = *difference;
    } else {
      const auto difference = staged_bound_difference(*accumulated, range);
      if (!difference) return missing(FailureKind::NotSupported);
      accumulated = *difference;   // forma formal em símbolos das faixas externas
    }
  }
  return close_outer_stage(*accumulated, ranges, stage_run);
}

IntegrationResult integrate_iterated(const Expression& expression,
                                     const std::vector<IteratedRange>& ranges,
                                     const Assumptions& assumptions, const IntegrateOptions& options) {
  return publish_conditions(
      integrate_iterated_impl(expression, ranges, assumptions, options));
}

// ===== IntegrateOverRegion: retangulo (produto de dois intervalos) ==========================
// Integracao ITERADA em dois estagios pela face definida do motor integrate(): primeiro em
// x (interno), depois em y (externo) sobre o resultado do primeiro. Cada estagio e um
// integrate_definite completo (primitiva verificada pelo oraculo + F(b)-F(a)); sem
// primitiva verificada o estagio devolve valor nulo e a recusa aqui e nomeada POR ESTAGIO,
// em vez de propagar um generico NotSupported sem dizer qual integral falhou.

IntegrateOverRectangleResult integrate_over_rectangle(
    const Expression& expression,
    const Expression& x, const Expression& x_lower, const Expression& x_upper,
    const Expression& y, const Expression& y_lower, const Expression& y_upper,
    const Assumptions& assumptions, const IntegrateOptions& options) {
  IntegrateOverRectangleResult result;
  if (expression.is_null() || x.is_null() || x_lower.is_null() || x_upper.is_null() ||
      y.is_null() || y_lower.is_null() || y_upper.is_null() || expr_equal(x, y)) {
    result.failure = FailureKind::InvalidArgument;
    result.refusal = RectangleIntegrationRefusal::InvalidInput;
    return result;
  }
  // Retangulo = PRODUTO de intervalos: nenhuma borda pode mencionar x ou y. Uma borda
  // dependente (ex.: y in [0, x]) e uma regiao dependente — fora desta face minima.
  for (const Expression& bound : {x_lower, x_upper, y_lower, y_upper}) {
    if (mentions_symbol(bound, x) || mentions_symbol(bound, y)) {
      result.failure = FailureKind::InvalidArgument;
      result.refusal = RectangleIntegrationRefusal::BoundDependsOnVariable;
      return result;
    }
  }
  const IntegrationResult inner = integrate_definite(expression, IteratedRange{x, x_lower, x_upper}, assumptions, options);
  if (!inner.resolved()) {
    result.status = inner.status;
    result.failure = inner.failure != FailureKind::None ? inner.failure : FailureKind::NotSupported;
    result.refusal = RectangleIntegrationRefusal::InnerIntegralFailed;
    result.conditions = inner.conditions;
    return result;
  }
  const IntegrationResult outer = integrate_definite(inner.value, IteratedRange{y, y_lower, y_upper}, assumptions, options);
  if (!outer.resolved()) {
    result.status = outer.status;
    result.failure = outer.failure != FailureKind::None ? outer.failure : FailureKind::NotSupported;
    result.refusal = RectangleIntegrationRefusal::OuterIntegralFailed;
    result.conditions = outer.conditions;
    return result;
  }
  result.value = outer.value;
  result.status = outer.status;
  result.failure = FailureKind::None;
  result.refusal = RectangleIntegrationRefusal::None;
  result.conditions = conjunction(inner.conditions, outer.conditions);
  return result;
}

// ===== Transformada de Laplace (C-F18) =======================================================
namespace {

/// True quando var ocorre em algum lugar da árvore de e.
bool laplace_mentions(const Expression& e, const Expression& var) {
  if (e.is_null()) return false;
  if (expr_equal(e, var)) return true;
  for (const Expression& child : e.args())
    if (laplace_mentions(child, var)) return true;
  return false;
}
/// True quando e não contém var (negação de laplace_mentions).
bool laplace_free_of(const Expression& e, const Expression& var) {
  return !laplace_mentions(e, var);
}
/// Fatores de e quando e é nó de cabeça head; caso contrário, lista unitária com e.
std::vector<Expression> laplace_flatten(const Expression& e, NodeIdentity head) {
  if (e.type() == head) return e.args();
  return std::vector<Expression>{e};
}

struct LinearArg { bool ok = false; Expression coeff; Expression constant; };
// arg = coeff*var + constant, com coeff/constant livres de var; caso contrario ok=false.
LinearArg parse_linear_arg(const Expression& arg, const Expression& var) {
  LinearArg out;
  if (expr_equal(arg, var)) { out.ok = true; out.coeff = number(1); out.constant = number(0); return out; }
  if (laplace_free_of(arg, var)) { out.ok = true; out.coeff = number(0); out.constant = arg; return out; }
  if (arg.type() == identity_of(AlgebraicNodeType::Mul)) {
    bool saw_var = false;
    for (const Expression& f : laplace_flatten(arg, identity_of(AlgebraicNodeType::Mul))) {
      if (expr_equal(f, var)) {
        if (saw_var) return LinearArg{};  // var duplicado: nao afim
        saw_var = true;
        out.coeff = out.ok ? out.coeff : number(1);
        out.ok = true;
      } else if (laplace_free_of(f, var)) {
        out.coeff = out.ok ? out.coeff * f : f;
        out.ok = true;
      } else return LinearArg{};
    }
    if (!saw_var) return LinearArg{};
    out.constant = number(0);
    return out;
  }
  if (arg.type() == identity_of(AlgebraicNodeType::Add)) {
    Expression constant_part = number(0);
    bool saw_var = false;
    for (const Expression& term : laplace_flatten(arg, identity_of(AlgebraicNodeType::Add))) {
      if (laplace_free_of(term, var)) { constant_part = constant_part + term; continue; }
      if (saw_var) return LinearArg{};  // dois termos em var: nao afim
      saw_var = true;
      if (expr_equal(term, var)) { out.coeff = number(1); }
      else if (term.type() == identity_of(AlgebraicNodeType::Mul)) {
        Expression coeff = number(1); bool has_var = false;
        for (const Expression& f : laplace_flatten(term, identity_of(AlgebraicNodeType::Mul))) {
          if (expr_equal(f, var)) { if (has_var) return LinearArg{}; has_var = true; }
          else if (laplace_free_of(f, var)) coeff = coeff * f;
          else return LinearArg{};
        }
        if (!has_var) return LinearArg{};
        out.coeff = coeff;
      } else return LinearArg{};
    }
    if (!saw_var) return LinearArg{};
    out.ok = true; out.constant = constant_part;
    return out;
  }
  return LinearArg{};
}

constexpr long long kLaplaceMaxPower = 32;
/// Fatorial n! como Expression (Integer exato).
Expression laplace_factorial(long long n) {
  Integer fact(1);
  for (long long k = 2; k <= n; ++k) fact = fact * Integer(k);
  return number(fact);
}

struct LaplaceTerm {
  Expression coeff = number(1);
  long long power = 0;
  bool has_exp = false; Expression exp_a; Expression exp_const_factor = number(1);
  bool has_trig = false; FnKind trig_kind = FnKind::None; Expression trig_b;
  bool zero_term = false;  // sin(0*t): termo identicamente nulo
  LaplaceRefusal refusal = LaplaceRefusal::None;
};

/// Decompõe um termo de Laplace em coeficiente × var^power × exp/trig, com recusa tipada fora da tabela.
LaplaceTerm parse_laplace_term(const Expression& term, const Expression& var) {
  LaplaceTerm parsed;
  for (const Expression& factor : laplace_flatten(term, identity_of(AlgebraicNodeType::Mul))) {
    if (laplace_free_of(factor, var)) { parsed.coeff = parsed.coeff * factor; continue; }
    if (expr_equal(factor, var)) { parsed.power += 1; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && factor.args().size() == 2u &&
        expr_equal(factor.args()[0], var)) {
      const auto exp_rat = factor.args()[1].try_rational();
      if (!exp_rat || !exp_rat->is_integer()) { parsed.refusal = LaplaceRefusal::NonIntegerPower; return parsed; }
      if (!exp_rat->numerator().fits_long_long()) { parsed.refusal = LaplaceRefusal::PowerTooLarge; return parsed; }
      const long long n = exp_rat->numerator().to_long_long();
      if (n < 0) { parsed.refusal = LaplaceRefusal::NegativePower; return parsed; }
      if (n > kLaplaceMaxPower) { parsed.refusal = LaplaceRefusal::PowerTooLarge; return parsed; }
      parsed.power += n; continue;
    }
    if (factor.type() == identity_of(FunctionalNodeType::Fn) && factor.fn_kind() == FnKind::Exp &&
        factor.args().size() == 1u) {
      if (parsed.has_exp) { parsed.refusal = LaplaceRefusal::OutOfTable; return parsed; }
      const LinearArg lin = parse_linear_arg(factor.args()[0], var);
      if (!lin.ok) { parsed.refusal = LaplaceRefusal::ExpArgumentNotLinear; return parsed; }
      const auto coeff_rat = lin.coeff.try_rational();
      if (coeff_rat && coeff_rat->is_zero()) {  // exp(constante): vira coeficiente
        parsed.coeff = parsed.coeff * factor; continue;
      }
      parsed.has_exp = true; parsed.exp_a = lin.coeff;
      if (!(lin.constant.try_rational() && lin.constant.try_rational()->is_zero()))
        parsed.exp_const_factor = exp(lin.constant);
      continue;
    }
    if (factor.type() == identity_of(FunctionalNodeType::Fn) &&
        (factor.fn_kind() == FnKind::Sin || factor.fn_kind() == FnKind::Cos) &&
        factor.args().size() == 1u) {
      if (parsed.has_trig) { parsed.refusal = LaplaceRefusal::OutOfTable; return parsed; }
      const LinearArg lin = parse_linear_arg(factor.args()[0], var);
      if (!lin.ok) { parsed.refusal = LaplaceRefusal::TrigArgumentNotLinear; return parsed; }
      if (!(lin.constant.try_rational() && lin.constant.try_rational()->is_zero())) {
        parsed.refusal = LaplaceRefusal::TrigPhaseUnsupported; return parsed;  // fase nao nula: sin(b*t+c) nao e sin(b*t)
      }
      const auto coeff_rat = lin.coeff.try_rational();
      if (coeff_rat && coeff_rat->is_zero()) {  // sin(0)=0 / cos(0)=1
        if (factor.fn_kind() == FnKind::Sin) parsed.zero_term = true;
        continue;
      }
      parsed.has_trig = true; parsed.trig_kind = factor.fn_kind(); parsed.trig_b = lin.coeff;
      continue;
    }
    parsed.refusal = LaplaceRefusal::OutOfTable; return parsed;
  }
  return parsed;
}

/// Produto de fatores omitindo fatores 1 (Mul(1, …) não dobra no simplify).
Expression laplace_mul_nonunit(std::vector<Expression> factors) {
  std::vector<Expression> kept;
  for (const Expression& f : factors) {
    const auto r = f.try_rational();
    if (r && r->is_one()) continue;  // fator 1 nao entra no Mul (simplify nao dobrava Mul(1, ...))
    kept.push_back(f);
  }
  if (kept.empty()) return number(1);
  if (kept.size() == 1u) return kept.front();
  return make_mul(kept);
}
/// True quando e é o racional 1.
bool laplace_is_unit(const Expression& e) {
  const auto r = e.try_rational();
  return r && r->is_one();
}

/// Candidato da tabela de Laplace para o termo decomposto (trig via derivação em s, exp via shift).
struct LaplaceTermCandidate {
  std::optional<Expression> value;
  LaplaceRefusal refusal = LaplaceRefusal::None;
  bool ok() const { return value.has_value(); }
};
LaplaceTermCandidate laplace_term_candidate(const LaplaceTerm& parsed, const Expression& s) {
  if (parsed.zero_term) return LaplaceTermCandidate{number(0)};
  const Expression u = parsed.has_exp ? (s - parsed.exp_a) : s;
  if (parsed.has_trig) {
    const Expression denom_inv = make_pow(make_add({pow(u, 2), pow(parsed.trig_b, 2)}), number(-1));
    const Expression base = laplace_is_unit(parsed.trig_kind == FnKind::Sin ? parsed.trig_b : u)
        ? denom_inv
        : make_mul({parsed.trig_kind == FnKind::Sin ? parsed.trig_b : u, denom_inv});
    if (parsed.power == 0) {
      const Expression numerator = laplace_mul_nonunit({parsed.coeff, parsed.exp_const_factor});
      return LaplaceTermCandidate{laplace_is_unit(numerator) ? base : make_mul({numerator, base})};
    }
    const auto deriv = differentiate(base, s, parsed.power);
    if (!ok(deriv)) return LaplaceTermCandidate{std::nullopt, LaplaceRefusal::DifferentiateFailed};
    // L{t^n g} = (-1)^n G^(n)(s): o -1 entra na MESMA lista de make_mul, que achata e dobra -1*-1.
    std::vector<Expression> scaled_factors{parsed.coeff, parsed.exp_const_factor};
    if (parsed.power % 2 != 0) scaled_factors.push_back(number(-1));
    scaled_factors.push_back(value_of(deriv));
    return LaplaceTermCandidate{laplace_mul_nonunit(scaled_factors)};
  }
  const Expression numerator = laplace_mul_nonunit(
      {parsed.coeff, parsed.exp_const_factor, laplace_factorial(parsed.power)});
  const Expression inv = make_pow(u, number(-(parsed.power + 1)));
  return LaplaceTermCandidate{laplace_is_unit(numerator) ? inv : make_mul({numerator, inv})};
}

/// Compara integral e candidato por simplify/full_simplify/expand (exatamente, sem tolerância).
bool laplace_matches_integral(const Expression& from_integral, const Expression& candidate) {
  if (equivalent(simplify(from_integral), simplify(candidate))) return true;
  if (equivalent(full_simplify(from_integral), full_simplify(candidate))) return true;
  if (equivalent(expand(from_integral), expand(candidate))) return true;
  const auto diff = simplify(expand(from_integral - candidate)).try_rational();
  return diff.has_value() && diff->is_zero();
}

// Dobra os coeficientes racionais de uma arvore Mul (aninhada) num unico Rational:
// make_mul/simplify nao dobram Mul(-1, Mul(-1, ...)) vindo de differentiate().
Expression laplace_fold_rational_mul(const Expression& e) {
  if (e.type() != identity_of(AlgebraicNodeType::Mul)) return e;
  std::vector<Expression> non_rational;
  Rational coeff(1);
  const auto collect = [&](const Expression& node, auto&& self) -> void {
    if (node.type() == identity_of(AlgebraicNodeType::Mul)) {
      for (const Expression& child : node.args()) self(child, self);
    } else if (const auto r = node.try_rational()) {
      coeff = canon_rat_mul(coeff, *r);
    } else {
      non_rational.push_back(node);
    }
  };
  collect(e, collect);
  if (coeff.is_zero()) return number(0);
  if (non_rational.empty()) return canon_rat_expr(coeff);
  if (coeff.is_one()) {
    if (non_rational.size() == 1u) return non_rational.front();
    return make_mul(non_rational);
  }
  std::vector<Expression> factors{canon_rat_expr(coeff)};
  factors.insert(factors.end(), non_rational.begin(), non_rational.end());
  return make_mul(factors);
}

/// Confere o candidato por integral: primitiva de e^(-s·var)·f(var) em 0, com fallback por especialização racional.
bool laplace_verified_by_integral(const Expression& f, const Expression& var,
                                  const Expression& s, const Expression& candidate,
                                  const Assumptions& assumptions) {
  IntegrateOptions opts;
  opts.constants = ConstantPolicy::None;
  // (1) Integral direta: primitiva de exp(-s*t)*f(t) de integrate(), avaliada em 0.
  //     Fecha p/ constantes e exp puro; kernel*trig/polinomio com s simbolico nao fecha
  //     no motor (declive simbolico), por isso o passo (2) abaixo.
  const Expression kernel = exp(make_mul({number(-1), s, var}));
  const IntegrationResult prim = integrate(make_mul({kernel, f}), var, assumptions, opts);
  if (prim.resolved() && !prim.value.is_null()) {
    const Expression at_zero = substitute(prim.value, var, number(0));
    if (!at_zero.is_null() && laplace_matches_integral(-at_zero, candidate)) return true;
  }
  // (2) Verificacao por especializacao racional: s -> s0 inteiro e cada simbolo livre
  //     de f -> 1 (instancia concreta na meia-plano de convergencia). Se a integral
  //     definida/indefinida da instancia bate com o candidato especializado, a tabela
  //     e conferida por integral num ponto; flag so registra que a conferencia ocorreu.
  std::vector<Expression> free_symbols;
  const auto collect = [&](const Expression& e, auto&& self) -> void {
    if (e.is_null()) return;
    if (e.type() == identity_of(AtomicNodeType::Symbol) && !expr_equal(e, var) &&
        !expr_equal(e, s) &&
        std::find(free_symbols.begin(), free_symbols.end(), e) == free_symbols.end())
      free_symbols.push_back(e);
    for (const Expression& child : e.args()) self(child, self);
  };
  collect(f, collect);
  for (const long long s0 : {2LL, 3LL, 4LL, 5LL, 6LL}) {
    std::vector<Replacement> reps;
    reps.push_back(Replacement{s, number(s0)});
    for (const Expression& sym : free_symbols) reps.push_back(Replacement{sym, number(1)});
    const Expression f_spec = substitute(f, reps);
    const Expression cand_spec = substitute(candidate, reps);
    const Expression kernel_spec = exp(make_mul({number(-1), number(s0), var}));
    const Expression integrand_spec = make_mul({kernel_spec, f_spec});
    // Integral definida primeiro (cauda provada pelo motor para declive racional).
    const IntegrationResult def = integrate_definite(
        integrand_spec, IteratedRange{var, number(0), positive_infinity()}, assumptions, opts);
    if (def.resolved() && !def.value.is_null() && laplace_matches_integral(def.value, cand_spec))
      return true;
    const IntegrationResult prim_spec = integrate(integrand_spec, var, assumptions, opts);
    if (prim_spec.resolved() && !prim_spec.value.is_null()) {
      const Expression at_zero = substitute(prim_spec.value, var, number(0));
      if (!at_zero.is_null() && laplace_matches_integral(-at_zero, cand_spec)) return true;
    }
  }
  return false;
}

}  // namespace

LaplaceResult laplace_transform(const Expression& expression, const Expression& variable,
                                const Expression& transform_variable,
                                const Assumptions& assumptions) {
  LaplaceResult result;
  if (expression.is_null() || variable.is_null() || transform_variable.is_null()) {
    result.failure = FailureKind::InvalidArgument;
    result.refusal = LaplaceRefusal::InvalidInput;
    return result;
  }
  if (expr_equal(variable, transform_variable)) {
    result.failure = FailureKind::InvalidArgument;
    result.refusal = LaplaceRefusal::InvalidInput;
    return result;
  }
  std::vector<Expression> candidates;
  Assumptions conditions;
  for (const Expression& term : laplace_flatten(expression, identity_of(AlgebraicNodeType::Add))) {
    const LaplaceTerm parsed = parse_laplace_term(term, variable);
    if (parsed.refusal != LaplaceRefusal::None) {
      result.failure = FailureKind::NotSupported;
      result.refusal = parsed.refusal;
      return result;
    }
    const LaplaceTermCandidate candidate = laplace_term_candidate(parsed, transform_variable);
    if (!candidate.ok()) {
      result.failure = FailureKind::NotSupported;
      result.refusal = candidate.refusal;
      return result;
    }
    candidates.push_back(*candidate.value);
    const Assumption bound = greater(transform_variable,
                                     parsed.has_exp ? parsed.exp_a : number(0));
    bool seen = false;
    for (const Assumption& existing : conditions.items())
      if (existing.kind == bound.kind && expr_equal(existing.lhs, bound.lhs) &&
          expr_equal(existing.rhs, bound.rhs)) seen = true;
    if (!seen) conditions = conditions.with(bound);
  }
  Expression total = candidates.empty() ? number(0)
                     : (candidates.size() == 1u ? candidates.front() : make_add(candidates));
  const Expression simplified = simplify(total);
  result.value = simplified.is_null() ? laplace_fold_rational_mul(total)
                                      : laplace_fold_rational_mul(simplified);
  result.failure = FailureKind::None;
  result.refusal = LaplaceRefusal::None;
  result.conditions = conditions;
  // [PRED-SIMPL] Publicação simplificada (greater(s, deslocamento) intacta:
  // nenhum item da tabela reescreve Greater; unsatisfiable preserva o original).
  const SimplifiedConditions simplified_conditions = simplify_conditions(result.conditions);
  if (!simplified_conditions.unsatisfiable) result.conditions = simplified_conditions.conditions;
  result.verified_by_integral = laplace_verified_by_integral(expression, variable, transform_variable,
                                                             result.value, assumptions);
  return result;
}

// --- [C-G02 residual] Decisão de não-elementaridade em classe estreita -------------------
// Fatia contida, NÃO algoritmo Risch completo. Polinômios são vetores de
// coeficientes racionais em grau crescente, lidos da forma expandida; o
// sistema de Liouville S' + P' S = R (resp. o par S sin(P) + T cos(P))
// é resolvido exatamente em Q por rat_gauss_solve. Completeness do teste
// polinomial: um S racional com polo teria polo de ordem maior em S'+P'S
// (P polinomial não cancela), logo R polinomial força S polinomial; para
// sin/cos, a forma exponencial e^{±iP} reduz ao mesmo argumento sobre Q(i).
// Sem solução e deg(P) >= 2 => ProvenNonElementary; com solução =>
// HasElementaryForm. Coeficientes racionais A/D usam S=U/D (limpeza D^2),
// e erf(P) com coeficiente racional usa a antiderivada racional Q de R
// (U/D com U'D - U D' = A D) na redução por partes a exp(-P^2); Q
// logarítmica (ex.: R=1/x) fica NotInClass. Argumentos não-polinomiais
// (exp de função racional, erf de não-polinômio) e mais de dois fatores
// transcendentais ficam NotInClass.
namespace {

using NePoly = std::vector<Rational>;  // coeficientes em grau crescente
constexpr int kNeMaxDegree = 16;

NePoly ne_trim(NePoly poly) {
  while (poly.size() > 1 && poly.back().is_zero()) poly.pop_back();
  if (poly.empty()) poly = NePoly{Rational(0)};
  return poly;
}
bool ne_is_zero(const NePoly& poly) {
  for (const Rational& c : poly)
    if (!c.is_zero()) return false;
  return true;
}
int ne_degree(const NePoly& poly) {
  int d = -1;
  for (std::size_t i = 0; i < poly.size(); ++i)
    if (!poly[i].is_zero()) d = static_cast<int>(i);
  return d;
}
NePoly ne_add(const NePoly& a, const NePoly& b) {
  NePoly out(std::max(a.size(), b.size()), Rational(0));
  for (std::size_t i = 0; i < a.size(); ++i) out[i] = canon_rat_add(out[i], a[i]);
  for (std::size_t i = 0; i < b.size(); ++i) out[i] = canon_rat_add(out[i], b[i]);
  return ne_trim(out);
}
NePoly ne_mul(const NePoly& a, const NePoly& b) {
  if (ne_is_zero(a) || ne_is_zero(b)) return NePoly{Rational(0)};
  NePoly out(a.size() + b.size() - 1, Rational(0));
  for (std::size_t i = 0; i < a.size(); ++i)
    for (std::size_t j = 0; j < b.size(); ++j)
      out[i + j] = canon_rat_add(out[i + j], canon_rat_mul(a[i], b[j]));
  return ne_trim(out);
}
NePoly ne_deriv(const NePoly& a) {
  if (a.size() <= 1) return NePoly{Rational(0)};
  NePoly out(a.size() - 1, Rational(0));
  for (std::size_t i = 1; i < a.size(); ++i)
    out[i - 1] = canon_rat_mul(Rational(static_cast<long long>(i)), a[i]);
  return ne_trim(out);
}
// Lê `expr` como polinômio univariado em `variable` com coeficientes em Q.
std::optional<NePoly> ne_read_poly(const Expression& expr, const Expression& variable) {
  if (const auto literal = expr.try_rational()) {
    return NePoly{*literal};
  }
  if (expr_equal(expr, variable)) {
    return NePoly{Rational(0), Rational(1)};
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Add)) {
    NePoly acc{Rational(0)};
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const auto part = ne_read_poly(ast_arg_at(expr, i), variable);
      if (!part) return std::nullopt;
      acc = ne_add(acc, *part);
    }
    return acc;
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Mul)) {
    NePoly acc{Rational(1)};
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const auto part = ne_read_poly(ast_arg_at(expr, i), variable);
      if (!part) return std::nullopt;
      acc = ne_mul(acc, *part);
      if (ne_degree(acc) > kNeMaxDegree) return std::nullopt;
    }
    return acc;
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
    const auto exponent = ast_arg_at(expr, 1).try_rational();
    if (!exponent || !exponent->is_integer() || !exponent->numerator().fits_long_long())
      return std::nullopt;
    const long long n = exponent->numerator().to_long_long();
    if (n < 0 || n > kNeMaxDegree) return std::nullopt;
    const auto base = ne_read_poly(ast_arg_at(expr, 0), variable);
    if (!base) return std::nullopt;
    NePoly acc{Rational(1)};
    for (long long i = 0; i < n; ++i) acc = ne_mul(acc, *base);
    return acc;
  }
  return std::nullopt;
}
std::optional<NePoly> ne_poly_of(const Expression& expr, const Expression& variable) {
  return ne_read_poly(expand(expr), variable);
}

// Sistema de Liouville para R * exp(P): S' + P' * S = R, deg(S) <= deg(R).
enum class NeSolve { Consistent, Inconsistent, Undecided };
NeSolve ne_solve_exp(const NePoly& r, const NePoly& p) {
  if (ne_is_zero(r)) return NeSolve::Consistent;  // S = 0
  const int d = ne_degree(r);
  const int max_deg = std::max(d, (ne_degree(p) - 1) + d);
  const NePoly pd = ne_deriv(p);
  detail::RatGrid matrix(static_cast<std::size_t>(max_deg + 1),
                         detail::RatVec(static_cast<std::size_t>(d + 1), Rational(0)));
  detail::RatVec rhs(static_cast<std::size_t>(max_deg + 1), Rational(0));
  for (int k = 0; k <= max_deg; ++k) {
    if (k <= d) rhs[static_cast<std::size_t>(k)] = r[static_cast<std::size_t>(k)];
    // S': coeficiente k vem de (k+1) * s_{k+1}.
    if (k + 1 <= d) matrix[static_cast<std::size_t>(k)][static_cast<std::size_t>(k + 1)] =
        canon_rat_add(matrix[static_cast<std::size_t>(k)][static_cast<std::size_t>(k + 1)],
                      Rational(static_cast<long long>(k + 1)));
    // P' * S: coeficiente k = sum_i pd[i] * s_{k-i}.
    for (int i = 0; i <= ne_degree(pd) && i <= k; ++i) {
      const int j = k - i;
      if (j < 0 || j > d) continue;
      matrix[static_cast<std::size_t>(k)][static_cast<std::size_t>(j)] =
          canon_rat_add(matrix[static_cast<std::size_t>(k)][static_cast<std::size_t>(j)], pd[static_cast<std::size_t>(i)]);
    }
  }
  const detail::ExactGauss solved = detail::rat_gauss_solve(matrix, rhs);
  if (!solved.decided) return NeSolve::Undecided;
  return solved.consistent ? NeSolve::Consistent : NeSolve::Inconsistent;
}

// Sistema pareado para R * sin(P) / R * cos(P):
//   S' + P' T = target_sin,   T' - P' S = target_cos.
NeSolve ne_solve_trig(const NePoly& r, const NePoly& p, bool want_sin) {
  if (ne_is_zero(r)) return NeSolve::Consistent;
  const int d = ne_degree(r);
  const int max_deg = std::max(d, (ne_degree(p) - 1) + d);
  const NePoly pd = ne_deriv(p);
  const std::size_t cols = static_cast<std::size_t>(2 * (d + 1));
  // Duas equações por grau k: linha 2k (sen) e linha 2k+1 (cos).
  detail::RatGrid matrix(static_cast<std::size_t>(2 * (max_deg + 1)), detail::RatVec(cols, Rational(0)));
  detail::RatVec rhs(static_cast<std::size_t>(2 * (max_deg + 1)), Rational(0));
  for (int k = 0; k <= max_deg; ++k) {
    const Rational target = (k <= d) ? r[static_cast<std::size_t>(k)] : Rational(0);
    // Equação sen (linha 2k): S' + P' T = target_sin.
    if (k + 1 <= d) matrix[static_cast<std::size_t>(2 * k)][static_cast<std::size_t>(k + 1)] =
        canon_rat_add(matrix[static_cast<std::size_t>(2 * k)][static_cast<std::size_t>(k + 1)],
                      Rational(static_cast<long long>(k + 1)));
    for (int i = 0; i <= ne_degree(pd) && i <= k; ++i) {
      const int j = k - i;
      if (j < 0 || j > d) continue;
      matrix[static_cast<std::size_t>(2 * k)][static_cast<std::size_t>((d + 1) + j)] =
          canon_rat_add(matrix[static_cast<std::size_t>(2 * k)][static_cast<std::size_t>((d + 1) + j)],
                        pd[static_cast<std::size_t>(i)]);
    }
    if (want_sin) rhs[static_cast<std::size_t>(2 * k)] = target;
    // Equação cos (linha 2k+1): T' - P' S = target_cos.
    if (k + 1 <= d) matrix[static_cast<std::size_t>(2 * k + 1)][static_cast<std::size_t>((d + 1) + k + 1)] =
        canon_rat_add(matrix[static_cast<std::size_t>(2 * k + 1)][static_cast<std::size_t>((d + 1) + k + 1)],
                      Rational(static_cast<long long>(k + 1)));
    for (int i = 0; i <= ne_degree(pd) && i <= k; ++i) {
      const int j = k - i;
      if (j < 0 || j > d) continue;
      matrix[static_cast<std::size_t>(2 * k + 1)][static_cast<std::size_t>(j)] =
          canon_rat_add(matrix[static_cast<std::size_t>(2 * k + 1)][static_cast<std::size_t>(j)],
                        canon_rat_neg(pd[static_cast<std::size_t>(i)]));
    }
    if (!want_sin) rhs[static_cast<std::size_t>(2 * k + 1)] = target;
  }
  const detail::ExactGauss solved = detail::rat_gauss_solve(matrix, rhs);
  if (!solved.decided) return NeSolve::Undecided;
  return solved.consistent ? NeSolve::Consistent : NeSolve::Inconsistent;
}

// --- [C-G02 rational/product] Coeficiente racional R = A/D e produtos exp*trig ---
// Para R racional, a ansatz de Liouville usa S (e T) com o MESMO denominador D:
// S = U/D, T = V/D, U/V polinomios. Completeness: um polo de S de ordem m>0
// forca, em S'+P'S = R (resp. no sistema pareado, pelo segundo argumento de
// ordem de polo), um polo de R de ordem >= m+1; logo o denominador reduzido
// de S divide D (e, para deg(P)>=2, o grau de U fica <= deg(A)). Multiplicar
// a equacao por D^2 torna o sistema polinomial em U,V:
//   U'D - U D' + P' U D = A D        (exp)
//   U'D - U D' + P' U D - Q' V D = (A D se sin)   (exp*trig, linha sen)
//   Q' U D + V'D - V D' + P' V D = (A D se cos)   (exp*trig, linha cos)
// Sem solucao e deg(P)>=2 (resp. max(deg P, deg Q)>=2, via exp(P+-iQ)) =>
// ProvenNonElementary; deg menor fica Undecided, como nos solvers polinomiais.
Rational ne_coeff(const NePoly& poly, int index) {
  if (index < 0 || static_cast<std::size_t>(index) >= poly.size()) return Rational(0);
  return poly[static_cast<std::size_t>(index)];
}
NePoly ne_pow_poly(const NePoly& base, long long n) {
  NePoly acc{Rational(1)};
  for (long long i = 0; i < n; ++i) acc = ne_mul(acc, base);
  return acc;
}
void ne_add_entry(detail::RatGrid& matrix, std::size_t row, std::size_t col, const Rational& value) {
  if (!value.is_zero())
    matrix[row][col] = canon_rat_add(matrix[row][col], value);
}
// Termo U' * poly na linha k (colunas base..base+dU).
void ne_add_deriv_times_poly(detail::RatGrid& matrix, std::size_t row, int dU, int base,
                             const NePoly& poly, int k, const Rational& sign) {
  for (int col = 1; col <= dU; ++col) {
    const Rational term = canon_rat_mul(Rational(static_cast<long long>(col)),
                                        ne_coeff(poly, k - (col - 1)));
    ne_add_entry(matrix, row, static_cast<std::size_t>(base + col), canon_rat_mul(sign, term));
  }
}
// Termo U * poly' na linha k.
void ne_add_times_deriv(detail::RatGrid& matrix, std::size_t row, int dU, int base,
                        const NePoly& poly, int k, const Rational& sign) {
  for (int col = 0; col <= dU; ++col) {
    const int j = k - col;
    const Rational term = canon_rat_mul(Rational(static_cast<long long>(j + 1)),
                                        ne_coeff(poly, j + 1));
    ne_add_entry(matrix, row, static_cast<std::size_t>(base + col), canon_rat_mul(sign, term));
  }
}
// Termo A * U * B na linha k.
void ne_add_times_two_polys(detail::RatGrid& matrix, std::size_t row, int dU, int base,
                            const NePoly& a, const NePoly& b, int k, const Rational& sign) {
  for (int col = 0; col <= dU; ++col) {
    Rational sum(Rational(0));
    for (int i = 0; i <= ne_degree(a) && i <= k - col; ++i) {
      const Rational prod = canon_rat_mul(ne_coeff(a, i), ne_coeff(b, k - col - i));
      sum = canon_rat_add(sum, prod);
    }
    ne_add_entry(matrix, row, static_cast<std::size_t>(base + col), canon_rat_mul(sign, sum));
  }
}
struct NeRat {
  NePoly num{Rational(0)};
  NePoly den{Rational(1)};
};
std::optional<NeRat> ne_read_rational(const Expression& expr, const Expression& variable) {
  if (const auto literal = expr.try_rational()) {
    return NeRat{NePoly{*literal}, NePoly{Rational(1)}};
  }
  if (expr_equal(expr, variable)) {
    return NeRat{NePoly{Rational(0), Rational(1)}, NePoly{Rational(1)}};
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Add)) {
    NeRat acc{NePoly{Rational(0)}, NePoly{Rational(1)}};
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const auto part = ne_read_rational(ast_arg_at(expr, i), variable);
      if (!part) return std::nullopt;
      acc.num = ne_add(ne_mul(acc.num, part->den), ne_mul(part->num, acc.den));
      acc.den = ne_mul(acc.den, part->den);
      if (ne_degree(acc.num) > kNeMaxDegree || ne_degree(acc.den) > kNeMaxDegree) return std::nullopt;
    }
    return acc;
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Mul)) {
    NeRat acc{NePoly{Rational(1)}, NePoly{Rational(1)}};
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const auto part = ne_read_rational(ast_arg_at(expr, i), variable);
      if (!part) return std::nullopt;
      acc.num = ne_mul(acc.num, part->num);
      acc.den = ne_mul(acc.den, part->den);
      if (ne_degree(acc.num) > kNeMaxDegree || ne_degree(acc.den) > kNeMaxDegree) return std::nullopt;
    }
    return acc;
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
    const auto exponent = ast_arg_at(expr, 1).try_rational();
    if (!exponent || !exponent->is_integer() || !exponent->numerator().fits_long_long()) return std::nullopt;
    const long long n = exponent->numerator().to_long_long();
    if (n == 0) {
      return NeRat{NePoly{Rational(1)}, NePoly{Rational(1)}};
    }
    if (n < -kNeMaxDegree || n > kNeMaxDegree) return std::nullopt;
    const auto base = ne_read_rational(ast_arg_at(expr, 0), variable);
    if (!base) return std::nullopt;
    if (n > 0) {
      return NeRat{ne_pow_poly(base->num, n), ne_pow_poly(base->den, n)};
    }
    return NeRat{ne_pow_poly(base->den, -n), ne_pow_poly(base->num, -n)};
  }
  return std::nullopt;
}
std::optional<NeRat> ne_rational_of(const Expression& expr, const Expression& variable) {
  if (const auto expanded = ne_read_rational(expand(expr), variable)) return expanded;
  return ne_read_rational(expr, variable);
}
int ne_rational_max_k(const NePoly& rhs_poly, int dU, const NePoly& den,
                      const std::vector<NePoly>& derivs) {
  int max_k = ne_degree(rhs_poly);
  if (dU > 0) max_k = std::max(max_k, (dU - 1) + ne_degree(den));
  if (ne_degree(den) > 0) max_k = std::max(max_k, dU + ne_degree(den) - 1);
  for (const NePoly& d : derivs)
    if (!ne_is_zero(d)) max_k = std::max(max_k, ne_degree(d) + dU + ne_degree(den));
  return max_k;
}
NeSolve ne_solve_exp_rational(const NeRat& r, const NePoly& p) {
  if (ne_is_zero(r.num)) return NeSolve::Consistent;
  if (ne_degree(p) < 1) return NeSolve::Undecided;  // exp(constante): S' = R, grau de U = deg(A)+1
  const int dU = ne_degree(r.num);
  const NePoly pd = ne_deriv(p);
  const NePoly rhs_poly = ne_mul(r.num, r.den);
  const int max_k = ne_rational_max_k(rhs_poly, dU, r.den, {pd});
  if (max_k > 64 || dU > kNeMaxDegree) return NeSolve::Undecided;
  detail::RatGrid matrix(static_cast<std::size_t>(max_k + 1),
                         detail::RatVec(static_cast<std::size_t>(dU + 1), Rational(0)));
  detail::RatVec rhs(static_cast<std::size_t>(max_k + 1), Rational(0));
  for (int k = 0; k <= max_k; ++k) {
    rhs[static_cast<std::size_t>(k)] = ne_coeff(rhs_poly, k);
    ne_add_deriv_times_poly(matrix, static_cast<std::size_t>(k), dU, 0, r.den, k, Rational(1));
    ne_add_times_deriv(matrix, static_cast<std::size_t>(k), dU, 0, r.den, k, Rational(-1));
    ne_add_times_two_polys(matrix, static_cast<std::size_t>(k), dU, 0, pd, r.den, k, Rational(1));
  }
  const detail::ExactGauss solved = detail::rat_gauss_solve(matrix, rhs);
  if (!solved.decided) return NeSolve::Undecided;
  return solved.consistent ? NeSolve::Consistent : NeSolve::Inconsistent;
}
// Antiderivada racional de R = A/D, quando existe: busca Q = U/D com
// deg(U) <= deg(A)+1 (o grau de Q em infinito e <= deg(A)-deg(D)+1, logo
// U = Q*D tem esse teto; se Q racional existe, U e polinomial com D o
// denominador dado). Equacao: U'*D - U*D' = A*D. Consistente => Q e
// antiderivada genuina de R (a equacao e a definicao de Q'); inconsistente
// => nenhuma antiderivada racional (a ansatz e completa p/ D dado), logo
// a reducao por partes de erf(P) com coeficiente racional deixa log.
struct NeAntiderivativeOutcome {
  NeSolve solve = NeSolve::Undecided;
  NeRat q;   // só preenchida quando solve == Consistent
};
NeAntiderivativeOutcome ne_rational_antiderivative(const NeRat& r) {
  if (ne_is_zero(r.num))
    return NeAntiderivativeOutcome{NeSolve::Consistent,
                                  NeRat{NePoly{Rational(0)}, NePoly{Rational(1)}}};
  const int dU = ne_degree(r.num) + 1;
  if (dU > kNeMaxDegree) return NeAntiderivativeOutcome{NeSolve::Undecided, NeRat{}};
  const NePoly rhs_poly = ne_mul(r.num, r.den);
  const int max_k = std::max(ne_degree(rhs_poly), (dU - 1) + ne_degree(r.den));
  if (max_k > 64) return NeAntiderivativeOutcome{NeSolve::Undecided, NeRat{}};
  detail::RatGrid matrix(static_cast<std::size_t>(max_k + 1),
                         detail::RatVec(static_cast<std::size_t>(dU + 1), Rational(0)));
  detail::RatVec rhs(static_cast<std::size_t>(max_k + 1), Rational(0));
  for (int k = 0; k <= max_k; ++k) {
    rhs[static_cast<std::size_t>(k)] = ne_coeff(rhs_poly, k);
    ne_add_deriv_times_poly(matrix, static_cast<std::size_t>(k), dU, 0, r.den, k, Rational(1));
    ne_add_times_deriv(matrix, static_cast<std::size_t>(k), dU, 0, r.den, k, Rational(-1));
  }
  const detail::ExactGauss solved = detail::rat_gauss_solve(matrix, rhs);
  if (!solved.decided) return NeAntiderivativeOutcome{NeSolve::Undecided, NeRat{}};
  if (!solved.consistent) return NeAntiderivativeOutcome{NeSolve::Inconsistent, NeRat{}};
  if (solved.particular.size() != static_cast<std::size_t>(dU + 1))
    return NeAntiderivativeOutcome{NeSolve::Undecided, NeRat{}};
  return NeAntiderivativeOutcome{NeSolve::Consistent, NeRat{solved.particular, r.den}};
}

NeSolve ne_solve_trig_rational(const NeRat& r, const NePoly& p, bool want_sin) {
  if (ne_is_zero(r.num)) return NeSolve::Consistent;
  if (ne_degree(p) < 1) return NeSolve::Undecided;
  const int dU = ne_degree(r.num);
  const NePoly pd = ne_deriv(p);
  const NePoly rhs_poly = ne_mul(r.num, r.den);
  const int max_k = ne_rational_max_k(rhs_poly, dU, r.den, {pd});
  if (max_k > 64 || dU > kNeMaxDegree) return NeSolve::Undecided;
  const std::size_t cols = static_cast<std::size_t>(2 * (dU + 1));
  detail::RatGrid matrix(static_cast<std::size_t>(2 * (max_k + 1)), detail::RatVec(cols, Rational(0)));
  detail::RatVec rhs(static_cast<std::size_t>(2 * (max_k + 1)), Rational(0));
  for (int k = 0; k <= max_k; ++k) {
    const std::size_t sin_row = static_cast<std::size_t>(2 * k);
    const std::size_t cos_row = static_cast<std::size_t>(2 * k + 1);
    ne_add_deriv_times_poly(matrix, sin_row, dU, 0, r.den, k, Rational(1));
    ne_add_times_deriv(matrix, sin_row, dU, 0, r.den, k, Rational(-1));
    ne_add_times_two_polys(matrix, sin_row, dU, 0, pd, r.den, k, Rational(1));
    if (want_sin) rhs[sin_row] = ne_coeff(rhs_poly, k);
    ne_add_deriv_times_poly(matrix, cos_row, dU, dU + 1, r.den, k, Rational(1));
    ne_add_times_deriv(matrix, cos_row, dU, dU + 1, r.den, k, Rational(-1));
    ne_add_times_two_polys(matrix, cos_row, dU, dU + 1, pd, r.den, k, Rational(1));
    if (!want_sin) rhs[cos_row] = ne_coeff(rhs_poly, k);
  }
  const detail::ExactGauss solved = detail::rat_gauss_solve(matrix, rhs);
  if (!solved.decided) return NeSolve::Undecided;
  return solved.consistent ? NeSolve::Consistent : NeSolve::Inconsistent;
}
// Paired polynomial system for R*exp(P)*sin(Q) / R*exp(P)*cos(Q):
//   S' + P' S - Q' T = target_sin,   Q' S + T' + P' T = target_cos.
NeSolve ne_solve_exp_trig(const NePoly& r, const NePoly& p, const NePoly& q, bool want_sin) {
  if (ne_is_zero(r)) return NeSolve::Consistent;
  const int d = ne_degree(r);
  const NePoly pd = ne_deriv(p);
  const NePoly qd = ne_deriv(q);
  const int max_deg = std::max(d, std::max(ne_degree(pd) + d, ne_degree(qd) + d));
  const std::size_t cols = static_cast<std::size_t>(2 * (d + 1));
  detail::RatGrid matrix(static_cast<std::size_t>(2 * (max_deg + 1)), detail::RatVec(cols, Rational(0)));
  detail::RatVec rhs(static_cast<std::size_t>(2 * (max_deg + 1)), Rational(0));
  for (int k = 0; k <= max_deg; ++k) {
    const Rational target = (k <= d) ? r[static_cast<std::size_t>(k)] : Rational(0);
    const std::size_t sin_row = static_cast<std::size_t>(2 * k);
    const std::size_t cos_row = static_cast<std::size_t>(2 * k + 1);
    if (k + 1 <= d) ne_add_entry(matrix, sin_row, static_cast<std::size_t>(k + 1),
                                 Rational(static_cast<long long>(k + 1)));
    for (int i = 0; i <= ne_degree(pd) && i <= k; ++i) {
      const int j = k - i;
      if (j >= 0 && j <= d) ne_add_entry(matrix, sin_row, static_cast<std::size_t>(j), pd[static_cast<std::size_t>(i)]);
    }
    for (int i = 0; i <= ne_degree(qd) && i <= k; ++i) {
      const int j = k - i;
      if (j >= 0 && j <= d)
        ne_add_entry(matrix, sin_row, static_cast<std::size_t>((d + 1) + j), canon_rat_neg(qd[static_cast<std::size_t>(i)]));
    }
    if (want_sin) rhs[sin_row] = target;
    for (int i = 0; i <= ne_degree(qd) && i <= k; ++i) {
      const int j = k - i;
      if (j >= 0 && j <= d) ne_add_entry(matrix, cos_row, static_cast<std::size_t>(j), qd[static_cast<std::size_t>(i)]);
    }
    if (k + 1 <= d) ne_add_entry(matrix, cos_row, static_cast<std::size_t>((d + 1) + k + 1),
                                 Rational(static_cast<long long>(k + 1)));
    for (int i = 0; i <= ne_degree(pd) && i <= k; ++i) {
      const int j = k - i;
      if (j >= 0 && j <= d)
        ne_add_entry(matrix, cos_row, static_cast<std::size_t>((d + 1) + j), pd[static_cast<std::size_t>(i)]);
    }
    if (!want_sin) rhs[cos_row] = target;
  }
  const detail::ExactGauss solved = detail::rat_gauss_solve(matrix, rhs);
  if (!solved.decided) return NeSolve::Undecided;
  return solved.consistent ? NeSolve::Consistent : NeSolve::Inconsistent;
}
NeSolve ne_solve_exp_trig_rational(const NeRat& r, const NePoly& p, const NePoly& q, bool want_sin) {
  if (ne_is_zero(r.num)) return NeSolve::Consistent;
  if (ne_degree(p) < 1 && ne_degree(q) < 1) return NeSolve::Undecided;
  const int dU = ne_degree(r.num);
  const NePoly pd = ne_deriv(p);
  const NePoly qd = ne_deriv(q);
  const NePoly rhs_poly = ne_mul(r.num, r.den);
  const int max_k = ne_rational_max_k(rhs_poly, dU, r.den, {pd, qd});
  if (max_k > 64 || dU > kNeMaxDegree) return NeSolve::Undecided;
  const std::size_t cols = static_cast<std::size_t>(2 * (dU + 1));
  detail::RatGrid matrix(static_cast<std::size_t>(2 * (max_k + 1)), detail::RatVec(cols, Rational(0)));
  detail::RatVec rhs(static_cast<std::size_t>(2 * (max_k + 1)), Rational(0));
  for (int k = 0; k <= max_k; ++k) {
    const std::size_t sin_row = static_cast<std::size_t>(2 * k);
    const std::size_t cos_row = static_cast<std::size_t>(2 * k + 1);
    ne_add_deriv_times_poly(matrix, sin_row, dU, 0, r.den, k, Rational(1));
    ne_add_times_deriv(matrix, sin_row, dU, 0, r.den, k, Rational(-1));
    ne_add_times_two_polys(matrix, sin_row, dU, 0, pd, r.den, k, Rational(1));
    ne_add_times_two_polys(matrix, sin_row, dU, dU + 1, qd, r.den, k, Rational(-1));
    if (want_sin) rhs[sin_row] = ne_coeff(rhs_poly, k);
    ne_add_times_two_polys(matrix, cos_row, dU, 0, qd, r.den, k, Rational(1));
    ne_add_deriv_times_poly(matrix, cos_row, dU, dU + 1, r.den, k, Rational(1));
    ne_add_times_deriv(matrix, cos_row, dU, dU + 1, r.den, k, Rational(-1));
    ne_add_times_two_polys(matrix, cos_row, dU, dU + 1, pd, r.den, k, Rational(1));
    if (!want_sin) rhs[cos_row] = ne_coeff(rhs_poly, k);
  }
  const detail::ExactGauss solved = detail::rat_gauss_solve(matrix, rhs);
  if (!solved.decided) return NeSolve::Undecided;
  return solved.consistent ? NeSolve::Consistent : NeSolve::Inconsistent;
}

NePoly ne_neg_poly(const NePoly& poly) {
  NePoly out = poly;
  for (Rational& c : out) c = canon_rat_neg(c);
  return out;
}
NePoly ne_sub_poly(const NePoly& a, const NePoly& b) { return ne_add(a, ne_neg_poly(b)); }

// [C-G02 rational-P] exp(P) com P RACIONAL (nao polinomial): S' + P' S = R,
// P = Ap/Dp, R = A/D, ansatz S = U/D. Completeness (polos): se alpha tem
// polo de ordem r>=1 em P e de ordem s em R, um polo de S de ordem m>=1
// da polo de ordem m+r+1 em P'S, dominante sobre m+1 em S' e sobre s em
// R; logo m+r+1 <= s (e, se alpha nao e polo de P, m+1 <= s). Em ambos
// os casos m <= s-1, logo o denominador reduzido de S divide D. Grau de
// U: com delta = deg(U)-deg(D), delta <= deg(A)-deg(D) se deg(P')>=0 e
// delta <= max(deg(A)-deg(D)+1, 0) se deg(P')<=-2 (o termo x^-1 de P'
// seria resíduo, impossivel para uma derivada racional); logo
// deg(U) <= max(deg(A)+1, deg(D)) e o sistema e completo quando P' != 0.
// Multiplicando por D^2*Dp^2:
//   U'*(D*Dp^2) - U*(D'*Dp^2) + U*((Ap'*Dp - Ap*Dp')*D) = A*D*Dp^2.
// Inconsistente => nenhuma S racional existe => ProvenNonElementary
// (sem limiar de grau); consistente => HasElementaryForm.
NeSolve ne_solve_exp_rational_p(const NeRat& r, const NeRat& p) {
  if (ne_is_zero(r.num)) return NeSolve::Consistent;
  if (ne_is_zero(p.den)) return NeSolve::Undecided;
  const NePoly pd_num =
      ne_sub_poly(ne_mul(ne_deriv(p.num), p.den), ne_mul(p.num, ne_deriv(p.den)));
  if (ne_is_zero(pd_num)) return NeSolve::Undecided;  // P constante: P' = 0
  const int dU = std::max(ne_degree(r.num) + 1, ne_degree(r.den));
  if (dU > kNeMaxDegree) return NeSolve::Undecided;
  const NePoly dp2 = ne_pow_poly(p.den, 2);
  const NePoly term1 = ne_mul(r.den, dp2);
  const NePoly rhs_poly = ne_mul(ne_mul(r.num, r.den), dp2);
  int max_k = ne_degree(rhs_poly);
  if (dU > 0) max_k = std::max(max_k, (dU - 1) + ne_degree(term1));
  max_k = std::max(max_k, dU + ne_degree(ne_mul(dp2, ne_deriv(r.den))));
  max_k = std::max(max_k, dU + ne_degree(ne_mul(pd_num, r.den)));
  if (max_k > 64) return NeSolve::Undecided;
  detail::RatGrid matrix(static_cast<std::size_t>(max_k + 1),
                         detail::RatVec(static_cast<std::size_t>(dU + 1), Rational(0)));
  detail::RatVec rhs(static_cast<std::size_t>(max_k + 1), Rational(0));
  for (int k = 0; k <= max_k; ++k) {
    rhs[static_cast<std::size_t>(k)] = ne_coeff(rhs_poly, k);
    ne_add_deriv_times_poly(matrix, static_cast<std::size_t>(k), dU, 0, term1, k, Rational(1));
    ne_add_times_two_polys(matrix, static_cast<std::size_t>(k), dU, 0, dp2, ne_deriv(r.den), k,
                           Rational(-1));
    ne_add_times_two_polys(matrix, static_cast<std::size_t>(k), dU, 0, pd_num, r.den, k,
                           Rational(1));
  }
  const detail::ExactGauss solved = detail::rat_gauss_solve(matrix, rhs);
  if (!solved.decided) return NeSolve::Undecided;
  return solved.consistent ? NeSolve::Consistent : NeSolve::Inconsistent;
}

// [C-G02 >2 fatores] Reducao de produtos de trig por soma de produtos:
//   sin A sin B = (cos(A-B) - cos(A+B))/2, cos A cos B = (cos(A+B) + cos(A-B))/2,
//   sin A cos B = (sin(A+B) + sin(A-B))/2, cos A sin B = (sin(A+B) + sin(B-A))/2.
// Cada par e reduzido por vez; o caso de >2 fatores se decide iterando o
// sistema pareado de 2 fatores em cada somando final (<=1 fator trig).
// Coeficientes 1/2 nao afetam consistência do sistema linear. sin(0)
// descarta o somando; cos(0)=1 o deixa sem fator trig. Somandos
// duplicados sao fundidos: os expoentes exp(P +/- iQ) finais sao
// distintos, e por Liouville para expoentes distintos um somando sem
// forma elementar (deg>=2, inconsistente) torna a soma sem forma.
struct NeTrigFactor {
  bool is_sin = false;
  NePoly arg{Rational(0)};
};
struct NeTrigSummand {
  std::vector<NeTrigFactor> factors;
};
bool ne_poly_equal(const NePoly& a, const NePoly& b) {
  if (a.size() != b.size()) return false;
  for (std::size_t i = 0; i < a.size(); ++i)
    if (a[i] != b[i]) return false;
  return true;
}
struct NePairTerm {
  bool drop = false;
  bool has_factor = false;
  NeTrigFactor factor;
};
NePairTerm ne_pair_term(bool is_sin, const NePoly& arg) {
  NePairTerm term;
  if (ne_is_zero(arg)) {
    if (is_sin) term.drop = true;
    return term;
  }
  term.has_factor = true;
  term.factor = NeTrigFactor{is_sin, arg};
  return term;
}
std::vector<NePairTerm> ne_combine_trig_pair(const NeTrigFactor& a, const NeTrigFactor& b) {
  const NePoly sum = ne_add(a.arg, b.arg);
  const NePoly diff = ne_sub_poly(a.arg, b.arg);
  const NePoly diff_ba = ne_sub_poly(b.arg, a.arg);
  if (a.is_sin && b.is_sin) return {ne_pair_term(false, diff), ne_pair_term(false, sum)};
  if (!a.is_sin && !b.is_sin) return {ne_pair_term(false, sum), ne_pair_term(false, diff)};
  if (a.is_sin) return {ne_pair_term(true, sum), ne_pair_term(true, diff)};
  return {ne_pair_term(true, sum), ne_pair_term(true, diff_ba)};
}
std::vector<NeTrigSummand> ne_reduce_trig_products(const std::vector<NeTrigFactor>& initial) {
  std::vector<NeTrigSummand> summands{NeTrigSummand{initial}};
  std::size_t index = 0;
  while (index < summands.size()) {
    if (summands[index].factors.size() < 2) {
      ++index;
      continue;
    }
    NeTrigSummand current = summands[index];
    summands.erase(summands.begin() + static_cast<long long>(index));
    const std::vector<NePairTerm> terms =
        ne_combine_trig_pair(current.factors[0], current.factors[1]);
    std::vector<NeTrigSummand> generated;
    for (const NePairTerm& term : terms) {
      if (term.drop) continue;
      NeTrigSummand next;
      if (term.has_factor) next.factors.push_back(term.factor);
      for (std::size_t i = 2; i < current.factors.size(); ++i)
        next.factors.push_back(current.factors[i]);
      generated.push_back(std::move(next));
    }
    summands.insert(summands.begin() + static_cast<long long>(index),
                    std::make_move_iterator(generated.begin()),
                    std::make_move_iterator(generated.end()));
  }
  std::vector<NeTrigSummand> unique;
  for (const NeTrigSummand& summand : summands) {
    bool duplicate = false;
    for (const NeTrigSummand& kept : unique) {
      if (kept.factors.size() != summand.factors.size()) continue;
      if (kept.factors.empty() && summand.factors.empty())
        duplicate = true;
      else if (kept.factors.size() == 1 && summand.factors.size() == 1 &&
               kept.factors[0].is_sin == summand.factors[0].is_sin &&
               ne_poly_equal(kept.factors[0].arg, summand.factors[0].arg))
        duplicate = true;
    }
    if (!duplicate) unique.push_back(summand);
  }
  return unique;
}
NeSolve ne_solve_trig_term(bool has_rest_poly, const NePoly& rest, const NeRat& rest_rat,
                           const NePoly* exp_p, const NeTrigFactor* trig) {
  if (exp_p == nullptr && trig == nullptr) return NeSolve::Consistent;
  if (trig == nullptr)
    return has_rest_poly ? ne_solve_exp(rest, *exp_p) : ne_solve_exp_rational(rest_rat, *exp_p);
  if (exp_p == nullptr)
    return has_rest_poly ? ne_solve_trig(rest, trig->arg, trig->is_sin)
                         : ne_solve_trig_rational(rest_rat, trig->arg, trig->is_sin);
  return has_rest_poly ? ne_solve_exp_trig(rest, *exp_p, trig->arg, trig->is_sin)
                       : ne_solve_exp_trig_rational(rest_rat, *exp_p, trig->arg, trig->is_sin);
}
bool ne_trig_term_proven_threshold(const NePoly* exp_p, const NeTrigFactor* trig) {
  if (exp_p != nullptr && trig != nullptr)
    return std::max(ne_degree(*exp_p), ne_degree(trig->arg)) >= 2;
  if (exp_p != nullptr) return ne_degree(*exp_p) >= 2;
  if (trig != nullptr) return ne_degree(trig->arg) >= 2;
  return false;
}

// --- [C-G02 residual 30] Logaritmos e radicais de quadratica ----------------
// Logaritmo: R(x)*log(x)^k (R polinomial em Q, k inteiro >= 0). Toda
// integral dessa forma tem primitiva elementar, provada pelo sistema de
// reducao por partes: uma primitiva candidata sum_j P_j(x)*log(x)^j tem
// derivada sum_j P_j' log^j + sum_{j>=1} j*P_j/x * log^(j-1). Coeficiente
// a log^k da P_k' = R; a log^j (j<k) da P_j' + (j+1)*P_{j+1}/x = 0.
// Escolhendo cada P_j com constante de integracao zero (P_j(0)=0), a
// divisao por x e sempre polinomial e o sistema fecha de cima para
// baixo. ne_log_power_elementary CONSTRUI esse sistema; sucesso e a
// prova, nao uma assercao sobre o grau. k<0 (ex.: 1/log(x)) fica fora
// da fatia: NoMatch -> NotInClass no chamador.
// Radical: R(x)/sqrt(Q) (resp. R(x)*sqrt(Q) = (R*Q)/sqrt(Q)) com Q
// polinomial de grau 1 ou 2. A substituicao de Euler (primeiro tipo,
// sqrt(Q) = t*x + ... na forma canonica, ou a reducao padrao para
// racionais em x e sqrt(Q)) transforma a integral num racional em t,
// logo elementar para todo Q de grau <= 2 com coeficiente dominante
// nao nulo. Potencias de sqrt(Q) distintas de +/-1/2, mais de um fator
// radical ou Q de grau >= 3 ficam NoMatch -> NotInClass.
enum class NeDecision { NoMatch, HasElementary, Incomplete };
NePoly ne_antiderivative_zero(const NePoly& s) {
  NePoly out(s.size() + 1, Rational(0));
  for (std::size_t i = 0; i < s.size(); ++i) {
    const auto quotient = canon_rat_div(s[i], Rational(static_cast<long long>(i + 1)));
    if (!quotient) return NePoly{};
    out[i + 1] = *quotient;
  }
  return out;
}
bool ne_log_power_elementary(const NePoly& r, int k) {
  if (k < 0) return false;
  if (ne_is_zero(r)) return true;
  NePoly pj = ne_antiderivative_zero(r);  // P_k, com P_k(0)=0 por construcao
  if (pj.empty()) return false;
  for (int j = k; j >= 1; --j) {
    if (pj.empty() || !pj[0].is_zero()) return false;  // P_j(0) != 0: divisao por x nao e polinomial
    NePoly divided(pj.size() > 1 ? pj.size() - 1 : 0, Rational(0));
    for (std::size_t i = 0; i < divided.size(); ++i)
      divided[i] = canon_rat_neg(canon_rat_mul(Rational(static_cast<long long>(j)), pj[i + 1]));
    pj = ne_antiderivative_zero(divided);
    if (pj.empty()) return false;
  }
  return true;
}
bool ne_is_log_of_variable(const Expression& factor, const Expression& variable) {
  return factor.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(factor) == 1 &&
         factor.fn_kind() == FnKind::Log && expr_equal(ast_arg_at(factor, 0), variable);
}
NeDecision ne_try_log_power(const Expression& expression, const Expression& variable) {
  std::vector<Expression> factors;
  if (expression.type() == identity_of(AlgebraicNodeType::Mul))
    canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  else
    factors.push_back(expression);
  int total_k = 0;
  std::vector<Expression> rest;
  for (const Expression& factor : factors) {
    if (ne_is_log_of_variable(factor, variable)) {
      total_k += 1;
      continue;
    }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        ne_is_log_of_variable(ast_arg_at(factor, 0), variable)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (!exponent || !exponent->is_integer() || !exponent->numerator().fits_long_long())
        return NeDecision::NoMatch;
      const long long n = exponent->numerator().to_long_long();
      if (n < 1 || n > 64) return NeDecision::NoMatch;  // k<0 ou gigante: fora da fatia
      total_k += static_cast<int>(n);
      continue;
    }
    if (factor.type() == identity_of(FunctionalNodeType::Fn)) return NeDecision::NoMatch;
    rest.push_back(factor);
  }
  if (total_k == 0) return NeDecision::NoMatch;
  NePoly r{Rational(1)};
  if (!rest.empty()) {
    const Expression rest_expr = rest.size() == 1 ? rest.front() : make_mul(rest);
    const auto r_opt = ne_poly_of(rest_expr, variable);
    if (!r_opt) return NeDecision::NoMatch;
    r = *r_opt;
  }
  return ne_log_power_elementary(r, total_k) ? NeDecision::HasElementary
                                              : NeDecision::Incomplete;
}
NeDecision ne_try_sqrt_quadratic(const Expression& expression, const Expression& variable) {
  std::vector<Expression> factors;
  if (expression.type() == identity_of(AlgebraicNodeType::Mul))
    canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  else
    factors.push_back(expression);
  int sqrt_count = 0;
  Rational sqrt_exponent(Rational(0));
  NePoly quad;
  std::vector<Expression> rest;
  for (const Expression& factor : factors) {
    bool handled = false;
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && (*exponent == Rational(-1, 2) || *exponent == Rational(1, 2))) {
        if (const auto q_opt = ne_poly_of(ast_arg_at(factor, 0), variable); q_opt && (ne_degree(*q_opt) == 1 || ne_degree(*q_opt) == 2)) { const NePoly& q = *q_opt;
          quad = q;
          sqrt_exponent = *exponent;
          handled = true;
        }
      } else if (exponent && *exponent == Rational(-1) &&
                 ast_arg_at(factor, 0).type() == identity_of(AlgebraicNodeType::Pow) &&
                 ast_arg_count(ast_arg_at(factor, 0)) == 2) {
        const auto inner_exp = ast_arg_at(ast_arg_at(factor, 0), 1).try_rational();
        if (const auto q_opt = ne_poly_of(ast_arg_at(ast_arg_at(factor, 0), 0), variable); inner_exp && *inner_exp == Rational(1, 2) && q_opt && (ne_degree(*q_opt) == 1 || ne_degree(*q_opt) == 2)) { const NePoly& q = *q_opt;
          quad = q;
          sqrt_exponent = Rational(-1, 2);
          handled = true;
        }
      }
    }
    if (handled) {
      if (sqrt_count > 0) return NeDecision::NoMatch;  // mais de um fator radical
      ++sqrt_count;
      continue;
    }
    if (factor.type() == identity_of(FunctionalNodeType::Fn)) return NeDecision::NoMatch;
    rest.push_back(factor);
  }
  if (sqrt_count == 0) return NeDecision::NoMatch;
  NePoly r{Rational(1)};
  if (!rest.empty()) {
    const Expression rest_expr = rest.size() == 1 ? rest.front() : make_mul(rest);
    const auto r_opt = ne_poly_of(rest_expr, variable);
    if (!r_opt) return NeDecision::NoMatch;
    r = *r_opt;
  }
  // R*sqrt(Q) = (R*Q)/sqrt(Q): mesmo argumento de Euler. A validade e
  // o grau de Q (1 ou 2, ja checado); o polinomio efetivo so e usado
  // para garantir que o restante e polinomial (checagem acima).
  if (sqrt_exponent == Rational(1, 2)) r = ne_mul(r, quad);
  (void)r;
  return NeDecision::HasElementary;
}

// --- [C-G02 log(g)/torre/elíptica] Divisão polinomial em Q (para log(g),
// torre exp(exp(...)) e cúbica elíptica) ---
struct NeDivMod {
  NePoly quotient{Rational(0)};
  NePoly remainder{Rational(0)};
};
NeDivMod ne_poly_divmod(const NePoly& a, const NePoly& b) {
  NeDivMod out;
  if (ne_is_zero(b)) {
    out.remainder = a;
    return out;
  }
  const int da = ne_degree(a);
  const int db = ne_degree(b);
  if (da < db) {
    out.remainder = a;
    return out;
  }
  NePoly work = a;
  out.quotient.assign(static_cast<std::size_t>(da - db + 1), Rational(0));
  const Rational lead_b = ne_coeff(b, db);
  for (int k = da - db; k >= 0; --k) {
    const auto coeff = canon_rat_div(ne_coeff(work, db + k), lead_b);
    if (!coeff) return NeDivMod{};  // divisor nulo: não esperado (lead_b != 0)
    out.quotient[static_cast<std::size_t>(k)] = *coeff;
    for (int i = 0; i <= db; ++i) {
      work[static_cast<std::size_t>(i + k)] = canon_rat_add(
          work[static_cast<std::size_t>(i + k)],
          canon_rat_neg(canon_rat_mul(*coeff, ne_coeff(b, i))));
    }
  }
  work = ne_trim(work);
  out.quotient = ne_trim(out.quotient);
  out.remainder = work;
  return out;
}
NePoly ne_poly_rem(const NePoly& a, const NePoly& b) { return ne_poly_divmod(a, b).remainder; }
int ne_poly_gcd_degree(NePoly a, NePoly b) {
  while (!ne_is_zero(b)) {
    NePoly r = ne_poly_rem(a, b);
    a = b;
    b = r;
  }
  return ne_degree(a);  // 0 se o mdc é constante não nula; >= 1 se há fator comum
}
NePoly ne_poly_add_const(const NePoly& p, const Rational& c) {
  NePoly out = p.empty() ? NePoly{Rational(0)} : p;
  out[0] = canon_rat_add(out[0], c);
  return out;
}
// Logaritmos de argumento polinomial g (não só x): R(x)*log(g(x))^k.
// k=1: por partes uma vez, ∫R·log(g) = Q·log(g) - ∫ Q·g'/g com Q
// antiderivada polinomial de R; o segundo termo é racional, logo
// elementar (frações parciais). k>=2: primitiva ansatz
// sum_j P_j(x)·log(g)^j com P_j polinomiais; derivar dá P_k' = R e
// P_j' + (j+1)·P_{j+1}·g'/g = 0 (j<k). Construindo de cima para
// baixo, a constante de integração de P_{j+1} é escolhida para que
// P_{j+1}·g' seja divisível por g (resto de P_{j+1}·g' e de g' módulo
// g devem cancelar: sistema linear 1-desconhecida em Q, sem fatorar
// g). Sucesso da construção é a prova; falha NÃO prova nada (ex.:
// log(x^2+1)^2 pode exigir dilogaritmos) => NoMatch => NotInClass.
// Cobre log(x^2) (g=x^2), log(1+x), log(2x+1), log((x-1)^2), potências
// de um polinômio linear, e log(x) já tratado antes. Coeficiente
// racional ou outros fatores ficam fora.
bool ne_log_power_polynomial_ansatz(const NePoly& r, const NePoly& g, int k) {
  if (k < 1 || ne_is_zero(g) || ne_degree(g) < 1) return false;
  if (ne_is_zero(r)) return true;
  NePoly pj = ne_antiderivative_zero(r);  // P_k, constante ainda a escolher
  if (pj.empty()) return false;
  const NePoly gp = ne_deriv(g);
  for (int j = k; j >= 1; --j) {
    const NePoly rem_p = ne_poly_rem(ne_mul(pj, gp), g);
    const NePoly rem_gp = ne_poly_rem(gp, g);  // deg(g') < deg(g): vale g'
    bool have_c = false;
    Rational c{Rational(0)};
    const std::size_t max_i = std::max(rem_p.size(), rem_gp.size());
    for (std::size_t i = 0; i < max_i; ++i) {
      const Rational ai = ne_coeff(rem_p, static_cast<int>(i));
      const Rational bi = ne_coeff(rem_gp, static_cast<int>(i));
      if (bi.is_zero()) {
        if (!ai.is_zero()) return false;
        continue;
      }
      const auto cand = canon_rat_div(canon_rat_neg(ai), bi);
      if (!cand) return false;
      if (!have_c) {
        have_c = true;
        c = *cand;
      } else if (*cand != c) {
        return false;
      }
    }
    if (!have_c) return false;  // g' nula: g constante, excluído acima
    pj = ne_poly_add_const(pj, c);
    const NeDivMod dm = ne_poly_divmod(ne_mul(pj, gp), g);
    if (!ne_is_zero(dm.remainder)) return false;
    if (j == 1) return true;  // P_0 livre: qualquer constante fecha
    NePoly scaled;
    for (const Rational& coeff : dm.quotient)
      scaled.push_back(canon_rat_mul(canon_rat_neg(Rational(static_cast<long long>(j))), coeff));
    scaled = ne_trim(scaled);
    pj = ne_antiderivative_zero(scaled);
    if (pj.empty()) return false;
  }
  return true;
}
NeDecision ne_try_log_general(const Expression& expression, const Expression& variable) {
  std::vector<Expression> factors;
  if (expression.type() == identity_of(AlgebraicNodeType::Mul))
    canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  else
    factors.push_back(expression);
  bool have_log = false;
  NePoly g;
  int total_k = 0;
  std::vector<Expression> rest;
  auto read_log_arg = [&](const Expression& arg) -> std::optional<NePoly> {
    return ne_poly_of(arg, variable);
  };
  for (const Expression& factor : factors) {
    if (factor.type() == identity_of(FunctionalNodeType::Fn)) {
      if (factor.fn_kind() != FnKind::Log || ast_arg_count(factor) != 1)
        return NeDecision::NoMatch;
      const auto gi_opt = read_log_arg(ast_arg_at(factor, 0));
      if (!gi_opt) return NeDecision::NoMatch;
      const NePoly& gi = *gi_opt;
      if (!have_log) {
        have_log = true;
        g = gi;
      } else if (!ne_poly_equal(g, gi)) {
        return NeDecision::NoMatch;
      }
      ++total_k;
      continue;
    }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        ast_arg_at(factor, 0).type() == identity_of(FunctionalNodeType::Fn) &&
        ast_arg_at(factor, 0).fn_kind() == FnKind::Log) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (!exponent || !exponent->is_integer() || !exponent->numerator().fits_long_long())
        return NeDecision::NoMatch;
      const long long n = exponent->numerator().to_long_long();
      if (n < 1 || n > 64) return NeDecision::NoMatch;
      const auto gi_opt = read_log_arg(ast_arg_at(ast_arg_at(factor, 0), 0));
      if (!gi_opt) return NeDecision::NoMatch;
      const NePoly& gi = *gi_opt;
      if (!have_log) {
        have_log = true;
        g = gi;
      } else if (!ne_poly_equal(g, gi)) {
        return NeDecision::NoMatch;
      }
      total_k += static_cast<int>(n);
      continue;
    }
    rest.push_back(factor);
  }
  if (!have_log || total_k == 0) return NeDecision::NoMatch;
  NePoly r{Rational(1)};
  if (!rest.empty()) {
    const Expression rest_expr = rest.size() == 1 ? rest.front() : make_mul(rest);
    const auto r_opt = ne_poly_of(rest_expr, variable);
    if (!r_opt) return NeDecision::NoMatch;
    r = *r_opt;
  }
  if (ne_is_zero(r)) return NeDecision::HasElementary;
  if (total_k == 1) return NeDecision::HasElementary;  // por partes + racional (ver cabeçalho)
  return ne_log_power_polynomial_ansatz(r, g, total_k) ? NeDecision::HasElementary
                                                       : NeDecision::NoMatch;
}
// [C-G02 torre logarítmica] log(log(x)) com coeficiente constante
// não nulo. Por partes: d/dx[x*log(log(x))] = log(log(x)) + 1/log(x),
// logo ∫log(log(x)) dx = x*log(log(x)) - ∫dx/log(x) = x*log(log(x)) -
// li(x). Se a primitiva fosse elementar, li(x) = x*log(log(x)) - F(x)
// seria elementar (diferença de funções elementares), contra o
// teorema de Liouville para a integral logarítmica ∫dx/log(x). Só
// coeficiente constante e exatamente Log(Log(x)): coeficiente não
// constante sai da redução (o resto ∫R/(x*log(x)) não é li), profundidade
// > 2, log(log(g)) com g != x e potências log(log(x))^k ficam fora =>
// false -> NotInClass no chamador.
bool ne_is_log_log_of_variable(const Expression& factor, const Expression& variable) {
  if (factor.type() != identity_of(FunctionalNodeType::Fn) || factor.fn_kind() != FnKind::Log ||
      ast_arg_count(factor) != 1)
    return false;
  const Expression& inner = ast_arg_at(factor, 0);
  return inner.type() == identity_of(FunctionalNodeType::Fn) && inner.fn_kind() == FnKind::Log &&
         ast_arg_count(inner) == 1 && expr_equal(ast_arg_at(inner, 0), variable);
}
bool ne_try_log_log_tower(const Expression& expression, const Expression& variable) {
  std::vector<Expression> factors;
  if (expression.type() == identity_of(AlgebraicNodeType::Mul))
    canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  else
    factors.push_back(expression);
  int tower_count = 0;
  std::vector<Expression> rest;
  for (const Expression& factor : factors) {
    if (ne_is_log_log_of_variable(factor, variable)) {
      ++tower_count;
      continue;
    }
    rest.push_back(factor);
  }
  if (tower_count != 1) return false;
  if (rest.empty()) return true;
  const Expression rest_expr = rest.size() == 1 ? rest.front() : make_mul(rest);
  NePoly r{Rational(1)};
  const auto r_opt = ne_poly_of(rest_expr, variable);
  return r_opt && ne_degree(*r_opt) == 0 && !ne_is_zero(*r_opt);
}

// Torres de exponenciais: argumento H de um Exp externo é "torre não
// constante" se H = exp(P) com P polinomial não constante, H é
// polinomial (Add/Mul/Pow inteiro >= 0) em um único átomo exp(P),
// ou H = exp(H') com H' torre/polinomial em átomo. exp(H) com H
// torre e coeficiente constante => ProvenNonElementary pelo teste
// de torre de Liouville (integrais de exp(polinômio não constante em
// exp(P)) reduzem, com u=exp(P), a ∫exp(Q(u))/u du, Q não constante,
// sem primitiva elementar; o caso Q afim é Ei). Coeficiente não
// constante, sin/cos de torre e expoentes mistos com x ficam fora.
struct NePolyInExpAtom {
  NePoly atom;          // só válida quando has_atom é true
  bool has_atom = false;
  int degree_atom = 0;
};
std::optional<NePolyInExpAtom> ne_poly_in_exp_atom(const Expression& expr,
                                                   const Expression& variable) {
  if (const auto literal = expr.try_rational()) {
    (void)literal;
    return NePolyInExpAtom{};   // has_atom=false, degree_atom=0
  }
  if (expr.type() == identity_of(FunctionalNodeType::Fn) && expr.fn_kind() == FnKind::Exp &&
      ast_arg_count(expr) == 1) {
    const auto p = ne_poly_of(ast_arg_at(expr, 0), variable);
    if (!p || ne_degree(*p) < 1) return std::nullopt;
    return NePolyInExpAtom{*p, true, 1};
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Add)) {
    std::optional<NePoly> atom;
    bool any_atom = false;
    int degree = 0;
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const auto part = ne_poly_in_exp_atom(ast_arg_at(expr, i), variable);
      if (!part) return std::nullopt;
      if (part->has_atom) {
        if (any_atom && !ne_poly_equal(*atom, part->atom)) return std::nullopt;
        if (!any_atom) atom = part->atom;
        any_atom = true;
      }
      degree = std::max(degree, part->degree_atom);
    }
    return NePolyInExpAtom{atom.value_or(NePoly{Rational(0)}), any_atom, degree};
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::optional<NePoly> atom;
    bool any_atom = false;
    int degree = 0;
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const auto part = ne_poly_in_exp_atom(ast_arg_at(expr, i), variable);
      if (!part) return std::nullopt;
      if (part->has_atom) {
        if (any_atom && !ne_poly_equal(*atom, part->atom)) return std::nullopt;
        if (!any_atom) atom = part->atom;
        any_atom = true;
      }
      degree += part->degree_atom;
    }
    return NePolyInExpAtom{atom.value_or(NePoly{Rational(0)}), any_atom, degree};
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
    const auto exponent = ast_arg_at(expr, 1).try_rational();
    if (!exponent || !exponent->is_integer() || !exponent->numerator().fits_long_long())
      return std::nullopt;
    const long long n = exponent->numerator().to_long_long();
    if (n < 0 || n > 64) return std::nullopt;
    if (n == 0) return NePolyInExpAtom{};
    const auto base = ne_poly_in_exp_atom(ast_arg_at(expr, 0), variable);
    if (!base) return std::nullopt;
    return NePolyInExpAtom{base->atom, base->has_atom,
                           base->degree_atom * static_cast<int>(n)};
  }
  return std::nullopt;
}
bool ne_is_exp_tower_function(const Expression& expr, const Expression& variable) {
  if (expr.type() != identity_of(FunctionalNodeType::Fn) || expr.fn_kind() != FnKind::Exp ||
      ast_arg_count(expr) != 1)
    return false;
  const Expression& inner = ast_arg_at(expr, 0);
  if (const auto p = ne_poly_of(inner, variable); p && ne_degree(*p) >= 1)
    return true;  // exp(P), P não constante
  if (const auto atom = ne_poly_in_exp_atom(inner, variable);
      atom && atom->has_atom && atom->degree_atom >= 1)
    return true;  // exp(polinômio não constante em exp(P))
  return ne_is_exp_tower_function(inner, variable);  // exp(torre)
}
bool ne_is_exp_tower_argument(const Expression& h, const Expression& variable) {
  if (ne_is_exp_tower_function(h, variable)) return true;
  const auto atom = ne_poly_in_exp_atom(h, variable);
  return atom && atom->has_atom && atom->degree_atom >= 1;
}
// Elíptica/hiperelíptica (fatia estreita): 1/sqrt(Q), Q livre de
// quadrados (mdc(Q, Q') constante), coeficiente constante não nulo.
// A curva y^2=Q é de gênero g = floor((deg(Q)-1)/2): deg 3 ou 4 =>
// gênero 1, deg 5 => gênero 2, deg 6 => gênero 2 e deg >= 7 =>
// gênero >= 3. Em todos, dx/y é um diferencial holomorfo não nulo
// sobre uma curva de gênero >= 1, logo sem primitiva elementar
// (redução elíptica/hiperelíptica). R não constante (ex.:
// x^2/sqrt(x^3+1) é elementar), expoente != -1/2, Q com fator
// repetido (gênero cai; ex.: 1/sqrt(x^4) é racional) e outros
// radicais ficam fora => NotInClass. Não é Hermite geral.
bool ne_try_inv_sqrt_squarefree(const Expression& expression, const Expression& variable,
                                int min_degree, int max_degree) {
  std::vector<Expression> factors;
  if (expression.type() == identity_of(AlgebraicNodeType::Mul))
    canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  else
    factors.push_back(expression);
  int sqrt_count = 0;
  NePoly quad;
  std::vector<Expression> rest;
  for (const Expression& factor : factors) {
    bool handled = false;
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && *exponent == Rational(-1, 2)) {
        if (const auto q_opt = ne_poly_of(ast_arg_at(factor, 0), variable); q_opt && ne_degree(*q_opt) >= min_degree && ne_degree(*q_opt) <= max_degree) { const NePoly& q = *q_opt;
          quad = q;
          handled = true;
        }
      } else if (exponent && *exponent == Rational(-1) &&
                 ast_arg_at(factor, 0).type() == identity_of(AlgebraicNodeType::Pow) &&
                 ast_arg_count(ast_arg_at(factor, 0)) == 2) {
        const auto inner_exp = ast_arg_at(ast_arg_at(factor, 0), 1).try_rational();
        if (const auto q_opt = ne_poly_of(ast_arg_at(ast_arg_at(factor, 0), 0), variable); inner_exp && *inner_exp == Rational(1, 2) && q_opt && ne_degree(*q_opt) >= min_degree && ne_degree(*q_opt) <= max_degree) { const NePoly& q = *q_opt;
          quad = q;
          handled = true;
        }
      }
    }
    if (handled) {
      if (sqrt_count > 0) return false;
      ++sqrt_count;
      continue;
    }
    if (factor.type() == identity_of(FunctionalNodeType::Fn)) return false;
    rest.push_back(factor);
  }
  if (sqrt_count == 0) return false;
  NePoly r{Rational(1)};
  if (!rest.empty()) {
    const Expression rest_expr = rest.size() == 1 ? rest.front() : make_mul(rest);
    const auto r_opt = ne_poly_of(rest_expr, variable);
    if (!r_opt) return false;
    r = *r_opt;
  }
  if (ne_is_zero(r) || ne_degree(r) != 0) return false;  // só coeficiente constante não nulo
  return ne_poly_gcd_degree(quad, ne_deriv(quad)) == 0;  // livre de quadrados
}
bool ne_try_elliptic_cubic(const Expression& expression, const Expression& variable) {
  return ne_try_inv_sqrt_squarefree(expression, variable, 3, 3);
}
// Graus 4-5: mesma prova de gênero >= 1, motivo nomeado distinto
// da cúbica elíptica (gênero 1 para deg 4; gênero 2 para deg 5).
bool ne_try_hyperelliptic_45(const Expression& expression, const Expression& variable) {
  return ne_try_inv_sqrt_squarefree(expression, variable, 4, 5);
}
// Graus >= 6: mesma prova de gênero (floor((deg-1)/2) >= 2; deg 6 =>
// gênero 2, deg >= 7 => gênero >= 3), motivo nomeado distinto dos
// graus 4-5. Teto kNeMaxDegree: o leitor de polinômios já impõe esse
// teto (Pow x^n com n > 16 não é lido), logo deg > 16 cai em
// NotInClass, nunca em prova. Não é Hermite geral.
bool ne_try_hyperelliptic_high_degree(const Expression& expression,
                                       const Expression& variable) {
  return ne_try_inv_sqrt_squarefree(expression, variable, 6, kNeMaxDegree);
}

// [C-G02 Hermite em extensão quadrática] int(R(x)/sqrt(Q), x) com Q
// livre de quadrados (mdc(Q, Q') constante) de grau 3 ou 4 e R
// polinomial em Q. O passo de Hermite aqui é a redução de grau do
// numerador: para y = sqrt(Q),
//     (U(x)*y)' = (2*Q*U' + Q'*U) / (2*y),
// logo R/y - (U*y)' = R0/y com R0 = R - (2*Q*U' + Q'*U)/2. Escolhendo
// deg(U) = deg(R) - deg(Q) + 1 (quando deg(R) >= deg(Q)-1) e
// resolvendo o sistema linear exato em Q para os coeficientes de U
// (equações dos graus deg(Q)-1 .. deg(R); o sistema é triangular com
// diagonal a_d*(2*deg(U)+deg(Q))/2 != 0), o grau cai para
// deg(R0) <= deg(Q)-2. O resto é a forma canônica: deg 3 => a + b*x;
// deg 4 => a + b*x + c*x^2. R0 = 0 => a primitiva é U*y (algébrica),
// HasElementaryForm. deg 3 com R0 != 0: a dx/y (holomorfo) e x dx/y
// (segunda espécie, polo de ordem 2 no infinito) são não-elementares
// sobre uma curva de gênero 1. deg 4 com a != 0 (holomorfo) ou
// c != 0 (segunda espécie) => ProvenNonElementary. Resto puro b*x em
// grau 4 é terceira espécie (só polos simples no infinito): NÃO se
// afirma não-elementaridade pelo argumento de gênero — para Q par
// (Q(x) = Q2(x^2), deg Q2 = 2) a substituição u = x^2 reduz a um
// radical quadrático, HasElementaryForm (ex.: x/sqrt(x^4+1) =
// (1/2) asinh(x^2)); para Q não par fica NoMatch (residual: a
// terceira espécie pode ser especial ou não). Só o expoente -1/2 é
// coberto (R*sqrt(Q) e expoentes != -1/2 ficam NoMatch); Q com fator
// repetido (mdc(Q,Q') não constante) também fica NoMatch. O caso de
// coeficiente constante já é decidido antes, pelos motivos
// elíptico/hiperelíptico, com precedência preservada.
enum class NeHermiteSqrtResult { NoMatch, HasElementary, ProvenNonElementary, Incomplete };
NeHermiteSqrtResult ne_try_hermite_sqrt_deg34(const Expression& expression,
                                              const Expression& variable) {
  std::vector<Expression> factors;
  if (expression.type() == identity_of(AlgebraicNodeType::Mul))
    canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  else
    factors.push_back(expression);
  int sqrt_count = 0;
  NePoly quad;
  std::vector<Expression> rest;
  for (const Expression& factor : factors) {
    bool handled = false;
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && *exponent == Rational(-1, 2)) {
        if (const auto q_opt = ne_poly_of(ast_arg_at(factor, 0), variable); q_opt && (ne_degree(*q_opt) == 3 || ne_degree(*q_opt) == 4)) { const NePoly& q = *q_opt;
          quad = q;
          handled = true;
        }
      } else if (exponent && *exponent == Rational(-1) &&
                 ast_arg_at(factor, 0).type() == identity_of(AlgebraicNodeType::Pow) &&
                 ast_arg_count(ast_arg_at(factor, 0)) == 2) {
        const auto inner_exp = ast_arg_at(ast_arg_at(factor, 0), 1).try_rational();
        if (const auto q_opt = ne_poly_of(ast_arg_at(ast_arg_at(factor, 0), 0), variable); inner_exp && *inner_exp == Rational(1, 2) && q_opt && (ne_degree(*q_opt) == 3 || ne_degree(*q_opt) == 4)) { const NePoly& q = *q_opt;
          quad = q;
          handled = true;
        }
      }
    }
    if (handled) {
      if (sqrt_count > 0) return NeHermiteSqrtResult::NoMatch;
      ++sqrt_count;
      continue;
    }
    if (factor.type() == identity_of(FunctionalNodeType::Fn)) return NeHermiteSqrtResult::NoMatch;
    rest.push_back(factor);
  }
  if (sqrt_count == 0) return NeHermiteSqrtResult::NoMatch;
  NePoly r{Rational(1)};
  if (!rest.empty()) {
    const Expression rest_expr = rest.size() == 1 ? rest.front() : make_mul(rest);
    const auto r_opt = ne_poly_of(rest_expr, variable);
    if (!r_opt) return NeHermiteSqrtResult::NoMatch;
    r = *r_opt;
  }
  if (ne_is_zero(r)) return NeHermiteSqrtResult::HasElementary;
  // Livre de quadrados: mdc(Q, Q') constante. Sem isso o gênero cai
  // (ex.: 1/sqrt(x^3) é racional em sqrt(x)) e o argumento não vale.
  if (ne_poly_gcd_degree(quad, ne_deriv(quad)) != 0) return NeHermiteSqrtResult::NoMatch;
  const int d = ne_degree(quad);
  NePoly remainder = r;
  if (ne_degree(r) >= d - 1) {
    const int m = ne_degree(r) - d + 1;
    const int rows = m + 1;
    detail::RatGrid matrix(static_cast<std::size_t>(rows),
                           detail::RatVec(static_cast<std::size_t>(rows), Rational(0)));
    detail::RatVec rhs(static_cast<std::size_t>(rows), Rational(0));
    for (int row = 0; row < rows; ++row) {
      const int k = d - 1 + row;
      rhs[static_cast<std::size_t>(row)] = ne_coeff(r, k);
      for (int j = 0; j <= m; ++j) {
        Rational term(Rational(0));
        if (j >= 1)
          term = canon_rat_add(term, canon_rat_mul(Rational(static_cast<long long>(j)),
                                                   ne_coeff(quad, k - j + 1)));
        term = canon_rat_add(term, canon_rat_mul(Rational(1, 2), ne_coeff(ne_deriv(quad), k - j)));
        matrix[static_cast<std::size_t>(row)][static_cast<std::size_t>(j)] = term;
      }
    }
    const detail::ExactGauss solved = detail::rat_gauss_solve(matrix, rhs);
    if (!solved.decided || !solved.consistent ||
        solved.particular.size() != static_cast<std::size_t>(rows))
      return NeHermiteSqrtResult::Incomplete;
    const NePoly u_poly = solved.particular;
    NePoly half_qp_u;
    for (const Rational& coeff : ne_mul(ne_deriv(quad), u_poly))
      half_qp_u.push_back(canon_rat_mul(coeff, Rational(1, 2)));
    half_qp_u = ne_trim(half_qp_u);
    remainder = ne_sub_poly(r, ne_add(ne_mul(quad, ne_deriv(u_poly)), half_qp_u));
    if (ne_degree(remainder) >= d - 1) return NeHermiteSqrtResult::Incomplete;
  }
  if (ne_is_zero(remainder)) return NeHermiteSqrtResult::HasElementary;
  if (d == 3) return NeHermiteSqrtResult::ProvenNonElementary;
  const Rational r0 = ne_coeff(remainder, 0);
  const Rational r1 = ne_coeff(remainder, 1);
  const Rational r2 = ne_coeff(remainder, 2);
  if (!r0.is_zero() || !r2.is_zero()) return NeHermiteSqrtResult::ProvenNonElementary;
  if (!r1.is_zero()) {
    bool q_even = true;
    for (std::size_t i = 1; i < quad.size(); i += 2)
      if (!quad[i].is_zero()) q_even = false;
    if (q_even) return NeHermiteSqrtResult::HasElementary;  // u = x^2 -> radical quadrático
    return NeHermiteSqrtResult::NoMatch;  // terceira espécie: não provado por gênero
  }
  return NeHermiteSqrtResult::HasElementary;
}

// [C-G02 potências fracionárias] Q^(-1/q) com q = 3 ou 4, Q livre de
// quadrados de grau >= 3 e coeficiente constante não nulo. A curva
// y^q = Q(x) tem gênero >= 1 (deg 3, q = 3: gênero 1; deg 4, q = 4:
// gênero 3; demais casos deg >= 3: (q-1)(deg-1)/2 >= 1 com a correção
// de mdc(q, deg), sempre >= 1). O diferencial dx/y é holomorfo em
// todo o lugar finito (raiz simples de Q: ordem q-2 >= 1) e, exceto
// (q, deg) = (3, 3), (4, 4) (polos simples no infinito com resíduos
// em razão uma raiz da unidade, não racionais) e (4, 3) (polo de
// ordem 2 no infinito, segunda espécie sobre gênero >= 1), é
// holomorfo também no infinito — em todos os casos não é soma de
// diferencial exato com diferenciais de logaritmo. Só p = -1 e q <= 4
// são cobertos; R não constante, Q com fator repetido, deg < 3,
// p != -1 ou q >= 5 ficam NoMatch (residual documentado em
// docs/C_G02_NON_ELEMENTARY_INTEGRALS.md §13).
bool ne_try_fractional_power(const Expression& expression, const Expression& variable) {
  std::vector<Expression> factors;
  if (expression.type() == identity_of(AlgebraicNodeType::Mul))
    canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  else
    factors.push_back(expression);
  int radical_count = 0;
  NePoly quad;
  std::vector<Expression> rest;
  for (const Expression& factor : factors) {
    bool handled = false;
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && (*exponent == Rational(-1, 3) || *exponent == Rational(-1, 4))) {
        if (const auto q_opt = ne_poly_of(ast_arg_at(factor, 0), variable); q_opt && ne_degree(*q_opt) >= 3) { const NePoly& q = *q_opt;
          quad = q;
          handled = true;
        }
      } else if (exponent && *exponent == Rational(-1) &&
                 ast_arg_at(factor, 0).type() == identity_of(AlgebraicNodeType::Pow) &&
                 ast_arg_count(ast_arg_at(factor, 0)) == 2) {
        const auto inner_exp = ast_arg_at(ast_arg_at(factor, 0), 1).try_rational();
        if (const auto q_opt = ne_poly_of(ast_arg_at(ast_arg_at(factor, 0), 0), variable); inner_exp && (*inner_exp == Rational(1, 3) || *inner_exp == Rational(1, 4)) && q_opt && ne_degree(*q_opt) >= 3) { const NePoly& q = *q_opt;
          quad = q;
          handled = true;
        }
      }
    }
    if (handled) {
      if (radical_count > 0) return false;
      ++radical_count;
      continue;
    }
    if (factor.type() == identity_of(FunctionalNodeType::Fn)) return false;
    rest.push_back(factor);
  }
  if (radical_count == 0) return false;
  NePoly r{Rational(1)};
  if (!rest.empty()) {
    const Expression rest_expr = rest.size() == 1 ? rest.front() : make_mul(rest);
    const auto r_opt = ne_poly_of(rest_expr, variable);
    if (!r_opt) return false;
    r = *r_opt;
  }
  if (ne_is_zero(r) || ne_degree(r) != 0) return false;  // só coeficiente constante não nulo
  return ne_poly_gcd_degree(quad, ne_deriv(quad)) == 0;  // livre de quadrados
}

// [C-G02 Hermite] Integrais racionais R = A/D em Q, denominador não
// constante. Redução de Hermite em um passo, construtiva:
//   1. divisão polinomial A = Q*D + A0 (parte polinomial Q, cuja
//      primitiva é polinomial; só o resto A0/D precisa de redução);
//   2. G = mdc(D, D') (monico) e S = D/G: D = G*S com S livre de
//      quadrados (se D = prod p_i^{e_i}, G = prod p_i^{e_i-1} e
//      S = prod p_i). "GCD reduction": a redução divide o
//      denominador pelo seu mdc com a derivada, deixando o núcleo
//      livre de quadrados S;
//   3. buscar polinômios U (deg < deg G) e A1 (deg < deg S) com
//          A0/D = (U/G)' + A1/S
//      ou seja, em polinômios (denominador comum G^2*S):
//          A0*G = S*(U'*G - U*G') + A1*G^2.
//      Sistema linear exato em Q (rat_gauss_solve). Consistente =>
//      o denominador foi reduzido a S livre de quadrados, cuja
//      primitiva é elementar por frações parciais (log de fatores
//      lineares e arctan de quadráticas sobre C); o termo (U/G)' já
//      é uma primitiva. Logo HasElementaryForm.
// NUNCA ProvenNonElementary aqui: toda função racional tem primitiva
// elementar sobre C (frações parciais). Sistema inconsistente (não
// esperado dentro dos tetos de grau) cai em Incomplete, nunca em
// prova de não-elementaridade. Denominador constante (polinômio puro)
// fica NoMatch para preservar o pin histórico de NotInClass.
NePoly ne_poly_monic(const NePoly& poly) {
  if (ne_is_zero(poly)) return NePoly{Rational(0)};
  const Rational lead = ne_coeff(poly, ne_degree(poly));
  NePoly out;
  for (const Rational& coeff : poly) {
    const auto divided = canon_rat_div(coeff, lead);
    if (!divided) return NePoly{Rational(0)};
    out.push_back(*divided);
  }
  return ne_trim(out);
}
NePoly ne_poly_gcd_poly(NePoly a, NePoly b) {
  if (ne_is_zero(a)) return ne_poly_monic(b);
  if (ne_is_zero(b)) return ne_poly_monic(a);
  while (!ne_is_zero(b)) {
    NePoly remainder = ne_poly_rem(a, b);
    a = b;
    b = remainder;
  }
  return ne_poly_monic(a);
}
std::optional<NePoly> ne_poly_exact_div(const NePoly& a, const NePoly& b) {
  if (ne_is_zero(b)) return std::nullopt;
  const NeDivMod dm = ne_poly_divmod(a, b);
  if (!ne_is_zero(dm.remainder)) return std::nullopt;
  return dm.quotient;
}
NeDecision ne_try_rational_hermite(const Expression& expression, const Expression& variable) {
  const auto r_opt = ne_rational_of(expression, variable);
  if (!r_opt) return NeDecision::NoMatch;
  const NeRat& r = *r_opt;
  if (ne_degree(r.den) < 1) return NeDecision::NoMatch;  // polinômio puro: pin histórico
  if (ne_degree(r.num) > kNeMaxDegree || ne_degree(r.den) > kNeMaxDegree)
    return NeDecision::Incomplete;
  if (ne_is_zero(r.num)) return NeDecision::HasElementary;
  const NePoly a0 = ne_poly_divmod(r.num, r.den).remainder;  // parte polinomial removida
  const NePoly g = ne_poly_gcd_poly(r.den, ne_deriv(r.den));
  if (ne_is_zero(g)) return NeDecision::Incomplete;
  const auto s_opt = ne_poly_exact_div(r.den, g);
  if (!s_opt) return NeDecision::Incomplete;
  const NePoly& s = *s_opt;
  const int dG = ne_degree(g);
  const int dS = ne_degree(s);
  if (dG < 0 || dS < 1 || dS > kNeMaxDegree) return NeDecision::Incomplete;
  const std::size_t nU = static_cast<std::size_t>(dG);   // coeficientes U_0..U_{dG-1}
  const std::size_t nA = static_cast<std::size_t>(dS);   // coeficientes A1_0..A1_{dS-1}
  const NePoly sg = ne_mul(s, g);
  const NePoly sgd = ne_mul(s, ne_deriv(g));
  const NePoly g2 = ne_mul(g, g);
  const NePoly rhs_poly = ne_mul(a0, g);
  const int max_k = std::max(ne_degree(rhs_poly), 2 * dG + dS);
  if (max_k > 64) return NeDecision::Incomplete;
  detail::RatGrid matrix(static_cast<std::size_t>(max_k + 1),
                         detail::RatVec(nU + nA, Rational(0)));
  detail::RatVec rhs(static_cast<std::size_t>(max_k + 1), Rational(0));
  for (int k = 0; k <= max_k; ++k) {
    rhs[static_cast<std::size_t>(k)] = ne_coeff(rhs_poly, k);
    // S*G*U': coeficiente k vem de j * (S*G)_{k-(j-1)} para U_j (j>=1).
    for (int j = 1; j < dG; ++j) {
      ne_add_entry(matrix, static_cast<std::size_t>(k), static_cast<std::size_t>(j),
                   canon_rat_mul(Rational(static_cast<long long>(j)), ne_coeff(sg, k - j + 1)));
    }
    // -S*G'*U: coeficiente k vem de -(S*G')_{k-j} para U_j.
    for (std::size_t j = 0; j < nU; ++j) {
      ne_add_entry(matrix, static_cast<std::size_t>(k), j,
                   canon_rat_neg(ne_coeff(sgd, k - static_cast<int>(j))));
    }
    // A1*G^2: coeficiente k vem de (G^2)_{k-j} para A1_j.
    for (std::size_t j = 0; j < nA; ++j) {
      ne_add_entry(matrix, static_cast<std::size_t>(k), nU + j,
                   ne_coeff(g2, k - static_cast<int>(j)));
    }
  }
  const detail::ExactGauss solved = detail::rat_gauss_solve(matrix, rhs);
  if (!solved.decided) return NeDecision::Incomplete;
  // Inconsistência não é prova de não-elementaridade (ver cabeçalho).
  return solved.consistent ? NeDecision::HasElementary : NeDecision::Incomplete;
}

}  // namespace

IntegralElementarityDecision decide_integral_elementarity(const Expression& expression,
                                                          const Expression& variable) {
  IntegralElementarityDecision decision;
  auto not_in_class = [&]() {
    decision.verdict = ElementarityVerdict::NotInClass;
    decision.reason = FailureDetail::NotInNonElementaryClass;
    return decision;
  };
  auto incomplete = [&]() {
    decision.verdict = ElementarityVerdict::Undecided;
    decision.reason = FailureDetail::NonElementaryDecisionIncomplete;
    return decision;
  };
  if (expression.is_null() || variable.is_null() ||
      variable.type() != identity_of(AtomicNodeType::Symbol)) {
    return incomplete();
  }
  // [C-G02 residual 30] Fatias algebrica/logaritmica antes do despacho
  // exp/trig/erf: R*log(x)^k (k>=0) e R/sqrt(Q) (Q quadratica ou afim)
  // decidem HasElementaryForm quando casam; NoMatch cai no fluxo antigo
  // (que devolve NotInClass para Log/Pow fora da fatia).
  switch (ne_try_log_power(expression, variable)) {
    case NeDecision::HasElementary:
      decision.verdict = ElementarityVerdict::HasElementaryForm;
      return decision;
    case NeDecision::Incomplete: return incomplete();
    case NeDecision::NoMatch: break;
  }
  switch (ne_try_sqrt_quadratic(expression, variable)) {
    case NeDecision::HasElementary:
      decision.verdict = ElementarityVerdict::HasElementaryForm;
      return decision;
    case NeDecision::Incomplete: return incomplete();
    case NeDecision::NoMatch: break;
  }
  // [C-G02 log(g)/torre/elíptica] log(g)^k com g polinomial (k=1 por
  // partes; k>=2 pela construção polinomial P_j) e 1/sqrt(cúbica livre
  // de quadrados) com coeficiente constante (elíptica de 1ª espécie).
  if (ne_try_log_general(expression, variable) == NeDecision::HasElementary) {
    decision.verdict = ElementarityVerdict::HasElementaryForm;
    return decision;
  }
  if (ne_try_elliptic_cubic(expression, variable)) {
    decision.verdict = ElementarityVerdict::ProvenNonElementary;
    decision.reason = FailureDetail::NonElementaryEllipticCubic;
    return decision;
  }
  // [C-G02 hiperelíptica] 1/sqrt(Q) livre de quadrados de grau 4 ou 5
  // (gênero 1 ou 2): mesmo diferencial holomorfo dx/y, motivo distinto.
  if (ne_try_hyperelliptic_45(expression, variable)) {
    decision.verdict = ElementarityVerdict::ProvenNonElementary;
    decision.reason = FailureDetail::NonElementaryHyperelliptic;
    return decision;
  }
  // [C-G02 hiperelíptica grau >= 6] 1/sqrt(Q) livre de quadrados,
  // deg(Q) 6..16 (gênero floor((deg-1)/2) >= 2; deg 6 => 2, deg >= 7
  // => >= 3): mesmo diferencial holomorfo dx/y, motivo distinto.
  if (ne_try_hyperelliptic_high_degree(expression, variable)) {
    decision.verdict = ElementarityVerdict::ProvenNonElementary;
    decision.reason = FailureDetail::NonElementaryHyperellipticHighDegree;
    return decision;
  }
  // [C-G02 Hermite em extensão] R/sqrt(Q) com Q livre de quadrados de
  // grau 3 ou 4: redução de grau por (U*y)' e sistema linear exato;
  // resto nulo / puro x com Q par => HasElementaryForm; resto com
  // parte holomorfa ou de segunda espécie => ProvenNonElementary;
  // resto puro x com Q não par => NoMatch (terceira espécie).
  switch (ne_try_hermite_sqrt_deg34(expression, variable)) {
    case NeHermiteSqrtResult::HasElementary:
      decision.verdict = ElementarityVerdict::HasElementaryForm;
      return decision;
    case NeHermiteSqrtResult::ProvenNonElementary:
      decision.verdict = ElementarityVerdict::ProvenNonElementary;
      decision.reason = FailureDetail::NonElementaryHermiteSqrt;
      return decision;
    case NeHermiteSqrtResult::Incomplete: return incomplete();
    case NeHermiteSqrtResult::NoMatch: break;
  }
  // [C-G02 potências fracionárias] Q^(-1/3) / Q^(-1/4) com Q livre de
  // quadrados, deg >= 3, coeficiente constante (gênero >= 1).
  if (ne_try_fractional_power(expression, variable)) {
    decision.verdict = ElementarityVerdict::ProvenNonElementary;
    decision.reason = FailureDetail::NonElementaryFractionalPower;
    return decision;
  }
  // [C-G02 torre logarítmica] log(log(x)) com coeficiente constante:
  // redução por partes a li(x) (não-elementar por Liouville).
  if (ne_try_log_log_tower(expression, variable)) {
    decision.verdict = ElementarityVerdict::ProvenNonElementary;
    decision.reason = FailureDetail::NonElementaryLogLogTower;
    return decision;
  }
  // [C-G02 Hermite] Racional puro A/D com denominador não constante:
  // redução de Hermite (parte polinomial + núcleo livre de quadrados).
  // Fechou => HasElementaryForm; teto de grau/inconsistente =>
  // Incomplete. Nunca ProvenNonElementary para racionais.
  switch (ne_try_rational_hermite(expression, variable)) {
    case NeDecision::HasElementary:
      decision.verdict = ElementarityVerdict::HasElementaryForm;
      return decision;
    case NeDecision::Incomplete: return incomplete();
    case NeDecision::NoMatch: break;
  }
  // Fatores: um ou dois fatores transcendentais (Fn Exp/Sin/Cos/Erf) e o
  // resto polinomial OU racional em Q. Dois fatores so sao decididos na
  // forma R*exp(P)*sin/cos(Q) (paired system); Erf com dois fatores fica
  // fora da classe.
  std::vector<Expression> factors;
  if (expression.type() == identity_of(AlgebraicNodeType::Mul))
    canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  else
    factors.push_back(expression);
  std::vector<Expression> transc_factors;
  std::vector<Expression> rest_factors;
  for (const Expression& factor : factors) {
    if (factor.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(factor) == 1 &&
        (factor.fn_kind() == FnKind::Exp || factor.fn_kind() == FnKind::Sin ||
         factor.fn_kind() == FnKind::Cos || factor.fn_kind() == FnKind::Erf)) {
      transc_factors.push_back(factor);
    } else if (factor.type() == identity_of(FunctionalNodeType::Fn)) {
      return not_in_class();
    } else {
      rest_factors.push_back(factor);
    }
  }
  if (transc_factors.empty()) return not_in_class();
  NePoly rest{Rational(1)};
  NeRat rest_rat;
  bool has_rest_poly = true;
  bool has_rest_rational = false;
  if (!rest_factors.empty()) {
    const Expression rest_expr = rest_factors.size() == 1 ? rest_factors.front()
                                                          : make_mul(rest_factors);
    const auto rest_opt = ne_poly_of(rest_expr, variable);
    has_rest_poly = rest_opt.has_value();
    if (has_rest_poly) rest = *rest_opt;
    if (!has_rest_poly) {
      const auto rest_rat_opt = ne_rational_of(rest_expr, variable);
      has_rest_rational = rest_rat_opt.has_value();
      if (has_rest_rational) rest_rat = *rest_rat_opt;
      if (!has_rest_rational) return not_in_class();
      // Denominador constante nao e o caso racional: ne_poly_of ja cobriu.
      if (ne_degree(rest_rat.den) < 1) return not_in_class();
    }
  } else {
    rest_rat = NeRat{NePoly{Rational(1)}, NePoly{Rational(1)}};
    has_rest_rational = true;
  }
  // [C-G02 >2 fatores] exceto exp*trig 1+1 (paired system abaixo): Erf
  // fora; exps fundem-se (exp(A)*exp(B)=exp(A+B), argumentos polinomiais)
  // e trigs reduzem por soma de produtos; cada somando decide pelo
  // sistema pareado de <=1 fator trig. Todos consistentes =>
  // HasElementaryForm; um somando inconsistente com deg>=2 =>
  // ProvenNonElementary; qualquer Undecided/deg<2 inconsistente =>
  // Undecided.
  if (transc_factors.size() >= 2) {
    int exp_count = 0, trig_count = 0, erf_count = 0;
    for (const Expression& f : transc_factors) {
      if (f.fn_kind() == FnKind::Exp) ++exp_count;
      else if (f.fn_kind() == FnKind::Sin || f.fn_kind() == FnKind::Cos) ++trig_count;
      else ++erf_count;
    }
    if (erf_count == 0 && !(exp_count == 1 && trig_count == 1)) {
      NePoly exp_sum{Rational(0)};
      bool has_exp = false;
      std::vector<NeTrigFactor> trig_factors;
      bool args_ok = true;
      for (const Expression& f : transc_factors) {
        if (f.fn_kind() == FnKind::Exp) {
          const auto p_opt = ne_poly_of(ast_arg_at(f, 0), variable);
          if (!p_opt) args_ok = false;
          else {
            const NePoly& p = *p_opt;
            exp_sum = ne_add(exp_sum, p);
            has_exp = true;
          }
        } else {
          const auto p_opt = ne_poly_of(ast_arg_at(f, 0), variable);
          if (!p_opt) args_ok = false;
          else trig_factors.push_back(NeTrigFactor{f.fn_kind() == FnKind::Sin, *p_opt});
        }
      }
      if (!args_ok) return not_in_class();
      const std::vector<NeTrigSummand> summands = ne_reduce_trig_products(trig_factors);
      if (summands.empty()) {
        decision.verdict = ElementarityVerdict::HasElementaryForm;  // sin(0) factor: integrando 0
        return decision;
      }
      bool any_proven = false;
      bool any_undecided = false;
      FailureDetail proven_reason = FailureDetail::None;
      for (const NeTrigSummand& summand : summands) {
        const NePoly* exp_ptr = has_exp ? &exp_sum : nullptr;
        const NeTrigFactor* trig_ptr =
            summand.factors.empty() ? nullptr : &summand.factors.front();
        switch (ne_solve_trig_term(has_rest_poly, rest, rest_rat, exp_ptr, trig_ptr)) {
          case NeSolve::Consistent: break;
          case NeSolve::Undecided: any_undecided = true; break;
          case NeSolve::Inconsistent:
            if (ne_trig_term_proven_threshold(exp_ptr, trig_ptr)) {
              any_proven = true;
              proven_reason = (exp_ptr != nullptr && trig_ptr != nullptr)
                                  ? FailureDetail::NonElementaryExpTrigPolynomial
                                  : (exp_ptr != nullptr ? FailureDetail::NonElementaryExpPolynomial
                                                        : FailureDetail::NonElementaryTrigPolynomial);
            } else {
              any_undecided = true;
            }
            break;
        }
      }
      if (any_proven) {
        decision.verdict = ElementarityVerdict::ProvenNonElementary;
        decision.reason = proven_reason;
        return decision;
      }
      if (any_undecided) return incomplete();
      decision.verdict = ElementarityVerdict::HasElementaryForm;
      return decision;
    }
  }
  if (transc_factors.size() == 2) {
    Expression exp_factor, trig_factor;
    int exp_count = 0, trig_count = 0;
    for (const Expression& f : transc_factors) {
      if (f.fn_kind() == FnKind::Exp) {
        ++exp_count;
        exp_factor = f;
      } else if (f.fn_kind() == FnKind::Sin || f.fn_kind() == FnKind::Cos) {
        ++trig_count;
        trig_factor = f;
      }
    }
    if (exp_count != 1 || trig_count != 1) return not_in_class();
    const auto p_opt = ne_poly_of(ast_arg_at(exp_factor, 0), variable);
    const auto q_opt = ne_poly_of(ast_arg_at(trig_factor, 0), variable);
    if (!p_opt || !q_opt) return not_in_class();
    const NePoly& p = *p_opt;
    const NePoly& q = *q_opt;
    const NeSolve solved = has_rest_poly
                               ? ne_solve_exp_trig(rest, p, q, trig_factor.fn_kind() == FnKind::Sin)
                               : ne_solve_exp_trig_rational(rest_rat, p, q,
                                                            trig_factor.fn_kind() == FnKind::Sin);
    switch (solved) {
      case NeSolve::Consistent:
        decision.verdict = ElementarityVerdict::HasElementaryForm;
        return decision;
      case NeSolve::Inconsistent:
        if (std::max(ne_degree(p), ne_degree(q)) >= 2) {
          decision.verdict = ElementarityVerdict::ProvenNonElementary;
          decision.reason = FailureDetail::NonElementaryExpTrigPolynomial;
          return decision;
        }
        return incomplete();
      case NeSolve::Undecided: return incomplete();
    }
  }
  if (transc_factors.size() != 1) return not_in_class();  // Erf com >1 fator e demais casos >2
  const Expression transc_factor = transc_factors.front();
  const FnKind kind = transc_factor.fn_kind();
  const Expression argument = ast_arg_at(transc_factor, 0);
  if (kind == FnKind::Exp) {
    if (const auto p_opt = ne_poly_of(argument, variable); p_opt) {
      const NePoly& p = *p_opt;
      switch (has_rest_poly ? ne_solve_exp(rest, p) : ne_solve_exp_rational(rest_rat, p)) {
        case NeSolve::Consistent:
          decision.verdict = ElementarityVerdict::HasElementaryForm;
          return decision;
        case NeSolve::Inconsistent:
          if (ne_degree(p) >= 2) {
            decision.verdict = ElementarityVerdict::ProvenNonElementary;
            decision.reason = FailureDetail::NonElementaryExpPolynomial;
            return decision;
          }
          return incomplete();
        case NeSolve::Undecided: return incomplete();
      }
    }
    // Torre exp(H), H não constante em exp(P): teste de torre de
    // Liouville, só com coeficiente constante racional.
    if (has_rest_poly && ne_degree(rest) == 0 && ne_is_exp_tower_argument(argument, variable)) {
      decision.verdict = ElementarityVerdict::ProvenNonElementary;
      decision.reason = FailureDetail::NonElementaryExpExpTower;
      return decision;
    }
    // P racional nao polinomial: ne_solve_exp_rational_p (ansatz S=U/D
    // completa, sem limiar de grau). P polinomial de grau > kNeMaxDegree
    // nao entra aqui (denominador constante).
    const auto p_rat_opt = ne_rational_of(argument, variable);
    if (!p_rat_opt || ne_degree(p_rat_opt->den) < 1) return not_in_class();
    const NeRat& p_rat = *p_rat_opt;
    const NeRat r_rat = has_rest_poly ? NeRat{rest, NePoly{Rational(1)}} : rest_rat;
    switch (ne_solve_exp_rational_p(r_rat, p_rat)) {
      case NeSolve::Consistent:
        decision.verdict = ElementarityVerdict::HasElementaryForm;
        return decision;
      case NeSolve::Inconsistent:
        decision.verdict = ElementarityVerdict::ProvenNonElementary;
        decision.reason = FailureDetail::NonElementaryExpRational;
        return decision;
      case NeSolve::Undecided: return incomplete();
    }
  }
  if (kind == FnKind::Sin || kind == FnKind::Cos) {
    // sin/cos(exp(P)): só coeficiente constante racional e deg(P) >= 2.
    if (argument.type() == identity_of(FunctionalNodeType::Fn) && argument.fn_kind() == FnKind::Exp &&
        ast_arg_count(argument) == 1) {
      const auto inner_opt = ne_poly_of(ast_arg_at(argument, 0), variable);
      if (!inner_opt) return not_in_class();
      const NePoly& inner = *inner_opt;
      if (has_rest_poly && ne_degree(rest) == 0 && ne_degree(inner) >= 2) {
        decision.verdict = ElementarityVerdict::ProvenNonElementary;
        decision.reason = FailureDetail::NonElementaryTrigExpPolynomial;
        return decision;
      }
      return not_in_class();
    }
    const auto p_opt = ne_poly_of(argument, variable);
    if (!p_opt) return not_in_class();
    const NePoly& p = *p_opt;
    switch (has_rest_poly ? ne_solve_trig(rest, p, kind == FnKind::Sin)
                          : ne_solve_trig_rational(rest_rat, p, kind == FnKind::Sin)) {
      case NeSolve::Consistent:
        decision.verdict = ElementarityVerdict::HasElementaryForm;
        return decision;
      case NeSolve::Inconsistent:
        if (ne_degree(p) >= 2) {
          decision.verdict = ElementarityVerdict::ProvenNonElementary;
          decision.reason = FailureDetail::NonElementaryTrigPolynomial;
          return decision;
        }
        return incomplete();
      case NeSolve::Undecided: return incomplete();
    }
  }
  // Erf(P), deg(P) >= 2: por partes, ∫R erf(P) = Q erf(P) - ∫ Q P' e^{-P^2}
  // (constante 2/√π irrelevante), com Q antiderivada de R. Reduz ao caso
  // exp(-P^2) quando Q e racional: coeficiente polinomial (Q polinomial) ou
  // coeficiente racional A/D cuja antiderivada racional U/D existe
  // (ne_rational_antiderivative). Se Q nao e racional (ex.: R = 1/x, Q =
  // log), a reducao por partes sai da classe racional => NotInClass. O
  // veredito Consistent do solver reduzido so e HasElementaryForm no caso
  // trivial coeficiente reduzido nulo (o termo Q*erf(P) em si nao e
  // elementar); qualquer outro Consistent seria inesperado e cai em
  // incomplete, nunca em palpite.
  const auto p_opt = ne_poly_of(argument, variable);
  if (!p_opt || ne_degree(*p_opt) < 2) return not_in_class();
  const NePoly& p = *p_opt;
  if (!has_rest_poly) {
    const NeAntiderivativeOutcome antiderivative = ne_rational_antiderivative(rest_rat);
    switch (antiderivative.solve) {
      case NeSolve::Undecided: return incomplete();
      case NeSolve::Inconsistent: return not_in_class();  // Q logaritmica
      case NeSolve::Consistent: break;
    }
    const NeRat& q_rat = antiderivative.q;
    NeRat reduced_r;
    reduced_r.num = ne_mul(q_rat.num, ne_deriv(p));
    reduced_r.den = q_rat.den;
    NePoly neg_p2 = ne_mul(p, p);
    for (Rational& c : neg_p2) c = canon_rat_neg(c);
    switch (ne_solve_exp_rational(reduced_r, neg_p2)) {
      case NeSolve::Consistent:
        if (ne_is_zero(reduced_r.num)) {
          decision.verdict = ElementarityVerdict::HasElementaryForm;
          return decision;
        }
        return incomplete();
      case NeSolve::Inconsistent:
        decision.verdict = ElementarityVerdict::ProvenNonElementary;
        decision.reason = FailureDetail::NonElementaryErfPolynomial;
        return decision;
      case NeSolve::Undecided: return incomplete();
    }
  }
  NePoly q{ Rational(0) };
  if (!ne_is_zero(rest)) {
    q.assign(rest.size() + 1, Rational(0));
    for (std::size_t i = 0; i < rest.size(); ++i) {
      const auto quotient = canon_rat_div(rest[i], Rational(static_cast<long long>(i + 1)));
      if (!quotient) return incomplete();
      q[i + 1] = *quotient;
    }
  }
  NePoly reduced_r = ne_mul(q, ne_deriv(p));
  NePoly neg_p2 = ne_mul(p, p);
  for (Rational& c : neg_p2) c = canon_rat_neg(c);
  switch (ne_solve_exp(reduced_r, neg_p2)) {
    case NeSolve::Consistent:
      decision.verdict = ElementarityVerdict::HasElementaryForm;
      return decision;
    case NeSolve::Inconsistent:
      decision.verdict = ElementarityVerdict::ProvenNonElementary;
      decision.reason = FailureDetail::NonElementaryErfPolynomial;
      return decision;
    case NeSolve::Undecided: return incomplete();
  }
  return not_in_class();
}

}  // namespace symmath
// [ROM-PAS-6] Out-of-line definitions of the public result/argument special members declared in
// calculus/integrate.hpp. Explicitly defaulted (not user-provided): layout, aggregate-init and
// observable behavior are unchanged; only the instantiation site moves into this unit so that a
// consumer copying or destroying an IntegrationResult/IteratedRange does not pull the member
// destructions of Expression, Assumptions and IdentifierGenerator into its own object file.
namespace symmath {

IntegrationResult::IntegrationResult() = default;
IntegrationResult::~IntegrationResult() = default;
IntegrationResult::IntegrationResult(const IntegrationResult&) = default;
IntegrationResult::IntegrationResult(IntegrationResult&&) noexcept = default;
IntegrationResult& IntegrationResult::operator=(const IntegrationResult&) = default;
IntegrationResult& IntegrationResult::operator=(IntegrationResult&&) noexcept = default;

// --- função inline extraída do header (declaração fica no .hpp) ---

}  // namespace symmath

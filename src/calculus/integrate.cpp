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


/**
 * @details Monta um resultado de integração ausente com status Unevaluated, carregando falha estruturada e causa tipada da recusa.
 * @param kind falha estrutural.
 * @param cause causa tipada da recusa (None quando genérica).
 * @return IntegrationResult ausente, nunca Unresolved silencioso.
 */
IntegrationResult missing(FailureKind kind, IntegrationRefusal cause) {
  IntegrationResult result;
  // "motor não resolveu" é o status documentado do header para ausência calculada; o motivo
  // estruturado (FailureKind) carrega o porquê. Nunca fica Unresolved silencioso.
  // [DEFNAMED] A causa tipada acompanha o kind: kind diz a CLASSE, refusal diz QUAL sitio recusou.
  result.status = IntegrationStatus::Unevaluated;
  result.failure = kind;
  result.refusal = cause;
  return result;
}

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
// [PRED-SIMPL] Ponto ÚNICO de publicação de Conditions de integrate(): simplifica// (core/assumptions.hpp::simplify_conditions) antes de devolver. Conjunção// contraditória (unsatisfiable) preserva as conditions ORIGINAIS — nunca reescreve// um conjunto contraditório em coleção vazia (vazia = sem restrição). Usado por// integrate()/integrate_definite()/integrate_iterated() via wrappers *_impl.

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
 * @details Separa um produto em numeradores e um único denominador recíproco, aceitando expoente negativo inteiro genérico quando nonzero está declarado.
 * @param e expressão a separar.
 * @param hypotheses hipóteses opcionais para o ramo genérico.
 * @return Forma com numeradores e denominador, ou nullopt para dois polos ou sem denominador.
 */

std::optional<ReciprocalShape> split_reciprocal(const Expression& e, const Assumptions* hypotheses) {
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
    if (const auto folded_arg = calc_detail::fold_exact(new_args[0]).try_rational()) {
      if (folded_arg->is_negative()) {
        /* (-1)·(negativo) dobra em racional positivo EXATO pela camada canônica compartilhada. */
        const Expression flipped = calc_detail::fold_exact(make_mul({number(-1), new_args[0]}));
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
using calc_detail::fold_exact;
using calc_detail::free_of;
using calc_detail::scale_by;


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
 * @details Tabela propõe, derivação confirma: só.publica quando o candidato sobrevive ao oráculo.
 * @return Outcome tipado (valor + FailureKind da recusa) em vez de nullopt mudo.
 * @note Preprocessamento canônico: colapso de torres ANTES das linhas; confirmação SEMPRE contra o
 * integrando original (collapse é identidade matemática sob expoente externo inteiro).
 */
VerifiedPrimitiveOutcome verified_primitive_outcome(const Expression& e, const Expression& x,
                                                    const IntegRun& options) {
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
                                             const IntegRun& options) {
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
}/**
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
}/**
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
}std::optional<Expression> integrate_node(const Expression& e_in, const Expression& x, int depth,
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
}namespace {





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

// Despacho unico: a forma do pedido decide a face (0/1/N faixas).
IntegrationResult integrate_call(const IntegrateCall& call) {
  if (call.ranges.empty())
    return integrate(call.expression, call.variable, call.assumptions, call.options);
  if (call.ranges.size() == 1u)
    return integrate_definite(call.expression, call.ranges[0], call.assumptions, call.options);
  return integrate_iterated(call.expression, call.ranges, call.assumptions, call.options);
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

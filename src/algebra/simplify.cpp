// Simplificacao guiada por ComplexityFunction (valor injetavel, sem regra escondida):
// candidate_forms gera variantes REAIS (canonica coletada, expandida, fatorada, juntas
// racionais) sobre a camada canonica unica; best_candidate escolhe o menor custo com
// structural_order como desempate deterministico. HONESTIDADE DE DOMINIO: uma cancelamento
// so entra como candidata quando as hipoteses cobrem todos os denominadores — caso
// contrario a forma permanece como esta (S05/D01). refine aplica regras sob hipoteses
// (abs/sqrt/cancelamento segurado). Tudo puro e deterministico (C1).
#include "symmath/algebra/simplify.hpp"
#include "algebra/arith_fold.hpp"   /* [LAMBERT] calc_detail::lambert_self_identity */

#include <algorithm>

#include "symmath/algebra/expand.hpp"
#include "symmath/algebra/factor.hpp"
#include "symmath/algebra/rational.hpp"
#include "symmath/algebra/trigonometric.hpp"  // [C-F16] powdenest candidata
#include "symmath/core/equivalence.hpp"
#include "internal/ast_args.hpp"
#include "internal/hold_scope.hpp"
#include "internal/nonzero_canon.hpp"   // detail::nonzero_item (versão única)
#include "algebra/simplify_detail.hpp"
#include "internal/node_build.hpp"
#include "internal/trig_identities.hpp"
#include "internal/simplify_candidate.hpp"  // gaussian_literal_candidate: post-pass Q(i)
#include "internal/special_values.hpp"  // [C-F20] special_value_rule: gammasimp de Gamma racional
#include "internal/trace.hpp"
#include "internal/small_sort.hpp"

namespace symmath {

namespace {

using algebra_detail::collect_atoms;
using algebra_detail::collect_denominators;
using algebra_detail::render_poly;

constexpr std::size_t kWorkBudget = 4096;

// --- Transformacoes predefinidas (cada uma uma funcao pura) ------------------------

/**
 * @details Aplica a canonicalização polinomial como transformação de simplificação.
 * @param expression Expressão canonicalizada.
 * @return Forma canonicalizada quando renderizável; entrada preservada fora do domínio.
 */
Expression collect_canonical_transform(const Expression& expression, void* /*context*/) {
  CanonBudget canon_budget{kWorkBudget};
  const auto poly = canon_polynomial(expression, Assumptions(), canon_budget);
  if (!poly) return expression;                  // fora do dominio polinomial: identidade
  CanonBudget atom_budget{kWorkBudget};
  const auto atoms = collect_atoms(expression, atom_budget);
  if (!atoms) return expression;
  const auto rendered = render_poly(*poly, *atoms);
  return rendered ? *rendered : expression;
}

/**
 * @details Dobra potências de base e expoente racionais exatos como transformação.
 * @param expression Expressão dobrada.
 * @return Resultado de fold_rational_powers; contexto ignorado.
 */
Expression fold_rational_power_transform(const Expression& expression, void* /*context*/) {
  return calc_detail::fold_rational_powers(expression);
}

/**
 * @details Aplica a expansão como transformação de simplificação.
 * @return Expressão expandida; o contexto de transformação é ignorado.
 */
Expression expand_transform(const Expression& expression, void* /*context*/) {
  return expand(expression);
}

/**
 * @details Aplica a fatoração sobre Q como transformação de simplificação.
 * @return Expressão fatorada; o contexto de transformação é ignorado.
 */
Expression factor_transform(const Expression& expression, void* /*context*/) {
  return factor(expression);
}

/**
 * @details Testa se o denominador de uma forma racional é o polinômio unitário.
 * @param form Forma racional consultada.
 * @return true somente quando o denominador é o monômio vazio de coeficiente 1.
 */
bool unit_denominator(const CanonRatForm& form) {
  return form.den.size() == 1 && form.den.begin()->first.empty() &&
         form.den.begin()->second.is_one();
}

/**
 * @details Detecta potência zero indeterminada com símbolo livre na base.
 * @param expression Expressão inspecionada.
 * @param assumptions Hipóteses de positividade.
 * @return true somente para Pow de expoente zero com símbolo livre e sem positive da base.
 */
bool contains_undetermined_zero_power(const Expression& expression,
                                      const Assumptions& assumptions) {
  if (expression.is_null()) return false;
  if (expression.type() == identity_of(AlgebraicNodeType::Pow)) {
    const auto exponent =
        ast_arg_count(expression) == 2 ? ast_arg_at(expression, 1).try_rational() : std::nullopt;
    // [BUG-21] Sob positive(u) DECLARADA a tela NÃO recusa: x>0 prova x≠0 e o domínio positivo
    // é exatamente onde u^0=1 é incondicional. O canal nonzero(u) SEGUUE recusado — pin
    // DEC-09=A intacto (reabrir só por DEC dedicado; assimetria honesta documentada).
    if (exponent && exponent->is_zero() && has_free_symbol(ast_arg_at(expression, 0)) &&
        !assumptions.has_positive(ast_arg_at(expression, 0)))
      return true;
  }
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
    if (contains_undetermined_zero_power(ast_arg_at(expression, i), assumptions)) return true;
  return false;
}

/**
 * @details Gera uma candidata de forma racional canônica com cancelamento de fatores comuns.
 * @param expression Expressão convertida.
 * @param assumptions Hipóteses usadas na normalização.
 * @return Candidata racional quando a forma é normalizável e não há potência zero indeterminada; nullopt caso contrário.
 */
std::optional<Expression> rational_form_candidate(const Expression& expression,
                                                  const Assumptions& assumptions) {
  // [DEC-09=A] Tela de honestidade: se a árvore contém u^0 com símbolo livre, a forma
  // racional normalizaria para 1 SEM Nonzero(u) — colapso que o contrato público proíbe.
  // A camada canônica histórica mantém u^0=1 para as provas internas; aqui a candidata
  // recusa (devolve identidade) em vez de publicar a decisão de ramo/zero.
  if (contains_undetermined_zero_power(expression, assumptions)) return std::nullopt;
  CanonBudget budget{kWorkBudget};
  CanonAtoms atoms;
  // [BUG-21] As hypothesis ENTRAM na normalização: fusão base^a·base^b→base^{a+b} só com
  // positive(base) DECLARADA (camada única poly_canon; sem hipótese nada funde — controles).
  auto form = canon_rational_form(expression, assumptions, budget, &atoms);
  if (!form) return std::nullopt;
  // Cancelamento monominal comum (mesma identidade de rf_reduce): (pi/e)*(e/pi) -> 1.
  const MonoKey common = mono_common_factor(poly_monomial_content(form->num), poly_monomial_content(form->den));
  if (!common.empty()) {
    form->num = poly_div_by_monomial(form->num, common);
    form->den = poly_div_by_monomial(form->den, common);
  }
  // Conteúdo constante comum: 6/(6*e) -> 1/e.
  const Rational const_common = rational_gcd(poly_constant_content(form->num),
                                             poly_constant_content(form->den));
  if (!const_common.is_zero() && !const_common.is_one()) {
    form->num = poly_div_by_constant(form->num, const_common);
    form->den = poly_div_by_constant(form->den, const_common);
  }
  const auto numerator = canon_render(form->num, atoms, CanonRenderOrder::DegreeDesc);
  if (!numerator) return std::nullopt;
  // [BUG-21] Zero com denominador não-unitário é 0 LITERAL: mul(0, den⁻¹) manteria a prova
  // aberta estruturalmente (expr_equal(0) falharia) — o numerador nulo já é prova de zero.
  const auto numer_value = numerator->try_rational();
  if (numer_value && numer_value->is_zero()) return number(0);
  if (unit_denominator(*form)) return numerator;
  const auto denominator = canon_render(form->den, atoms, CanonRenderOrder::DegreeDesc);
  if (!denominator) return std::nullopt;
  // Denominador constante: fator racional 1/d (custo menor que Pow(d,-1) e forma
  // limpa — sem isto, (3+√5)/2 empata em custo com a entrada e perde o desempate).
  if (const auto den_rat = denominator->try_rational(); den_rat && !den_rat->is_zero())
    return make_mul({*numerator, canon_rat_expr(Rational(den_rat->denominator(), den_rat->numerator()))});
  // Numerador unitário: 1/den -> den^(-1) direto (sem fator 1 — medido: solve(x*y==1,x)
  // publicava 1 * y^(-1)).
  if (const auto num_rat = numerator->try_rational(); num_rat && num_rat->is_one())
    return make_pow(*denominator, number(-1));
  return make_mul({*numerator, make_pow(*denominator, number(-1))});
}

/**
 * @details Aplica a forma racional canônica como transformação de simplificação.
 * @return Candidata racional quando gerada; entrada preservada caso contrário.
 */
Expression rational_canonical_transform(const Expression& expression, void* /*context*/) {
  const auto candidate = rational_form_candidate(expression, Assumptions{});
  return candidate ? *candidate : expression;
}

/**
 * @details Aplica together como transformação de simplificação.
 * @return Expressão colocada sobre denominador comum; o contexto de transformação é ignorado.
 */
Expression together_transform(const Expression& expression, void* /*context*/) {
  return together(expression);
}

/**
 * @details Aplica identidades transcendentais e de Lambert como transformação.
 * @param expression Expressão transformada.
 * @return Forma transformada pela primeira identidade aplicável; entrada preservada caso contrário.
 */
Expression identity_fn_transform(const Expression& expression, void* /*context*/) {
  // [LAMBERT] W(u·e^u) = u (guarda racional exata) antes do motor trig de identidades.
  if (expression.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(expression) == 1) {
    if (const auto folded =
            calc_detail::lambert_self_identity(expression.fn_kind(), {ast_arg_at(expression, 0)}))
      return *folded;
  }
  CanonBudget budget{kWorkBudget};
  const auto candidate = trig_id_candidate(expression, budget);
  return candidate ? *candidate : expression;
}

// --- Honestidade de dominio ---------------------------------------------------------

/**
 * @details Testa se todos os denominadores estruturais estão cobertos por hipóteses de não nulo ou positividade.
 * @param expression Expressão cujos denominadores são inspecionados.
 * @param assumptions Hipóteses de cobertura.
 * @return true quando cada denominador tem hipótese Nonzero ou Positive.
 */
bool guards_covered(const Expression& expression, const Assumptions& assumptions) {
  std::vector<Expression> denominators;
  collect_denominators(expression, denominators);
  for (const Expression& denominator : denominators)
    if (!assumptions.has_nonzero(denominator) && !assumptions.has_positive(denominator))
      return false;
  return true;
}

// --- Regras de refine sob hipoteses ---------------------------------------------------

/**
 * @details Testa se o produto de dois racionais é exatamente 1.
 * @param left Primeiro racional.
 * @param right Segundo racional.
 * @return true somente quando canon_rat_mul(left, right) é 1.
 */
bool unit_product(const Rational& left, const Rational& right) {
  return canon_rat_mul(left, right) == Rational(1);
}

/**
 * @details Obtém o valor racional de um literal, potência inteira ou produto de literais.
 * @param expr Expressão lida.
 * @return Valor racional quando a forma é literal racional, potência de literal ou produto de literais; nullopt caso contrário.
 */
std::optional<Rational> literal_rational(const Expression& expr) {
  if (const auto value = expr.try_rational()) return value;
  if (expr.type() == identity_of(AlgebraicNodeType::Mul)) {
    Rational product(1);
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const auto part = literal_rational(ast_arg_at(expr, i));
      if (!part.has_value()) return std::nullopt;
      product = Rational(product.numerator() * part->numerator(),
                         product.denominator() * part->denominator());
    }
    return product;
  }
  if (expr.type() != identity_of(AlgebraicNodeType::Pow)) return std::nullopt;
  if (ast_arg_count(expr) != 2u) return std::nullopt;
  const auto base = ast_arg_at(expr, 0).try_rational();
  const auto exponent = ast_arg_at(expr, 1).try_rational();
  if (!base.has_value() || !exponent.has_value() || !exponent->is_integer() || base->is_zero() ||
      !exponent->numerator().fits_long_long())
    return std::nullopt;
  const long long power = exponent->numerator().to_long_long();
  if (power > 64 || power < -64) return std::nullopt;   // teto igual ao de num_detail::exact_power
  Rational result(1);
  const Rational step = power < 0 ? Rational(base->denominator(), base->numerator())
                                  : *base;
  for (long long i = 0; i < (power < 0 ? -power : power); ++i)
    result = Rational(result.numerator() * step.numerator(),
                      result.denominator() * step.denominator());
  return result;
}

/**
 * @details Reescreve sqrt(x²) como x sob positividade declarada.
 * @param expr Nó Pow candidato.
 * @param assumptions Hipóteses de positividade.
 * @return Base quando expoentes são recíprocos unitários e a base é positiva; nullopt caso contrário.
 */
std::optional<Expression> power_radical_rule(const Expression& expr, const Assumptions& assumptions) {
  if (expr.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(expr) != 2 ||
      ast_arg_at(expr, 0).type() != identity_of(AlgebraicNodeType::Pow))
    return std::nullopt;
  const Expression inner = ast_arg_at(expr, 0);
  const auto inner_exp = ast_arg_count(inner) == 2u ? literal_rational(ast_arg_at(inner, 1))
                                                   : std::nullopt;
  const auto outer_exp = literal_rational(ast_arg_at(expr, 1));
  if (!inner_exp.has_value() || !outer_exp.has_value()) return std::nullopt;
  if (!unit_product(*inner_exp, *outer_exp)) return std::nullopt;
  if (!assumptions.has_positive(ast_arg_at(inner, 0))) return std::nullopt;
  return ast_arg_at(inner, 0);
}

/**
 * @details Reescreve sqrt(x·x) como x sob positividade declarada.
 * @param expr Nó Pow candidato.
 * @param assumptions Hipóteses de positividade.
 * @return Fator quando é produto de dois fatores iguais com expoente 1/2 e fator positivo; nullopt caso contrário.
 */
std::optional<Expression> product_square_rule(const Expression& expr, const Assumptions& assumptions) {
  if (expr.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(expr) != 2 ||
      ast_arg_at(expr, 0).type() != identity_of(AlgebraicNodeType::Mul))
    return std::nullopt;
  const auto outer_exp = literal_rational(ast_arg_at(expr, 1));
  if (!outer_exp.has_value() || *outer_exp != Rational(1, 2)) return std::nullopt;
  const Expression factors_parent = ast_arg_at(expr, 0);
  if (ast_arg_count(factors_parent) != 2 ||
      !(ast_arg_at(factors_parent, 0) == ast_arg_at(factors_parent, 1)))
    return std::nullopt;
  if (!assumptions.has_positive(ast_arg_at(factors_parent, 0))) return std::nullopt;
  return ast_arg_at(factors_parent, 0);
}

/**
 * @details Aplica a regra de radical sob hipóteses, priorizando potência e quadrado de produto.
 * @param expr Expressão candidata.
 * @param assumptions Hipóteses que habilitam a regra.
 * @return Forma reescrita quando uma regra de radical se aplica; nullopt caso contrário.
 */
std::optional<Expression> radical_rule(const Expression& expr, const Assumptions& assumptions) {
  if (auto hit = power_radical_rule(expr, assumptions)) return hit;
  return product_square_rule(expr, assumptions);
}

/**
 * @details Remove Abs de um argumento declarado positivo.
 * @param expr Nó Abs candidato.
 * @param assumptions Hipóteses de positividade.
 * @return Argumento quando positivo sob hipóteses; nullopt caso contrário.
 */
std::optional<Expression> absolute_fn_rule(const Expression& expr, const Assumptions& assumptions) {
  if (expr.type() != identity_of(FunctionalNodeType::Fn) || expr.fn_kind() != FnKind::Abs) return std::nullopt;
  if (ast_arg_count(expr) != 1 || !assumptions.has_positive(ast_arg_at(expr, 0)))
    return std::nullopt;
  return ast_arg_at(expr, 0);
}

/**
 * @details Extrai o núcleo de um produto mul(-1, v) como v.
 * @param u Produto consultado.
 * @return Outro operando quando um fator é -1; nullopt caso contrário.
 */
std::optional<Expression> negated_core(const Expression& u) {
  if (u.type() != identity_of(AlgebraicNodeType::Mul) || ast_arg_count(u) != 2) return std::nullopt;
  const Rational minus_one(-1);
  for (int slot = 0; slot < 2; ++slot)
    if (ast_arg_at(u, static_cast<std::size_t>(slot)).type() == identity_of(NumericNodeType::Rational) &&
        ast_arg_at(u, static_cast<std::size_t>(slot)).rational_value() == minus_one)
      return ast_arg_at(u, static_cast<std::size_t>(1 - slot));
  return std::nullopt;
}

/**
 * @details Testa se uma função tem hipóteses even e odd declaradas ao mesmo tempo.
 * @param f Função consultada.
 * @param assumptions Hipóteses inspecionadas.
 * @return true quando even(f) e odd(f) coexistem.
 */
bool parity_conflicted(const Expression& f, const Assumptions& assumptions) {
  return assumptions.has_even(f) && assumptions.has_odd(f);
}

/**
 * @details Reescreve f(−v) a partir de uma hipótese declarada de paridade de função customizada.
 * @param expr Aplicação customizada com argumento negado.
 * @param assumptions Hipóteses even ou odd.
 * @return f(v) para par ou −f(v) para ímpar; nullopt sem hipótese única ou com contradição declarada.
 */
std::optional<Expression> parity_rule(const Expression& expr, const Assumptions& assumptions) {
  if (!is_custom_function(expr)) return std::nullopt;
  if (parity_conflicted(expr, assumptions)) return std::nullopt;   // contradião => inerte
  if (ast_arg_count(expr) != 1) return std::nullopt;
  const auto core = negated_core(ast_arg_at(expr, 0));
  if (!core) return std::nullopt;
  const Expression folded = custom_function(custom_function_name(expr), {*core});
  if (assumptions.has_even(expr)) return folded;                 // f(-v) = f(v)
  if (assumptions.has_odd(expr)) return mul({number(-1), folded});  // f(-v) = -f(v)
  return std::nullopt;
}

/**
 * @details Testa se uma hipótese declara periodicidade para a função dada.
 * @param item Hipótese consultada.
 * @param f Função aplicada.
 * @return true quando item é Periodic de função customizada com o mesmo nome de f.
 */
bool periodic_declared_for(const Assumption& item, const Expression& f) {
  // Fábrica garante subject Fn-custom; match por identidade (declaração abstrata × uso aplicado).
  return item.kind == PredicateKind::Periodic && is_custom_function(item.subject) &&
         is_custom_function(f) && custom_function_name(item.subject) == custom_function_name(f);
}

/**
 * @details Reescreve f(x+T) como f(x) quando T é exatamente o período declarado.
 * @param expr Aplicação customizada com argumento somado.
 * @param assumptions Hipóteses de periodicidade.
 * @return Aplicação sem o período quando o termo corresponde exatamente; nullopt caso contrário.
 */
std::optional<Expression> periodic_fold_add_rule(const Expression& expr, const Assumptions& assumptions) {
  if (!is_custom_function(expr)) return std::nullopt;
  if (ast_arg_count(expr) != 1 || ast_arg_at(expr, 0).type() != identity_of(AlgebraicNodeType::Add)) return std::nullopt;
  const Expression parts_parent = ast_arg_at(expr, 0);
  if (ast_arg_count(parts_parent) != 2) return std::nullopt;
  for (int slot = 0; slot < 2; ++slot)
    for (const Assumption& item : assumptions.items())
      if (periodic_declared_for(item, expr) &&
          expr_equal(item.lhs, ast_arg_at(parts_parent, static_cast<std::size_t>(slot))))
        return custom_function(custom_function_name(expr),
                               {ast_arg_at(parts_parent, static_cast<std::size_t>(1 - slot))});
  return std::nullopt;
}

/**
 * @details Aplica as regras condicionais de radical, valor absoluto, paridade, periodicidade e identidades.
 * @param expr Expressão candidata.
 * @param assumptions Hipóteses que habilitam as regras.
 * @return Forma reescrita pela primeira regra aplicável; nullopt quando nenhuma se aplica.
 */
std::optional<Expression> hypothesis_rule(const Expression& expr, const Assumptions& assumptions) {
  if (auto hit = radical_rule(expr, assumptions)) return hit;
  if (auto hit = absolute_fn_rule(expr, assumptions)) return hit;
  if (auto hit = parity_rule(expr, assumptions)) return hit;   // [ABSTRACT] QV2-8
  if (auto hit = periodic_fold_add_rule(expr, assumptions)) return hit;   // [ABSTRACT-S2F] f(x+T)=f(x)
  // Regras condicionais do motor de identidades (log sob positive, inversas acotadas...).
  CanonBudget budget{kWorkBudget};
  return trig_id_node_rule(expr, assumptions, budget);
}

/**
 * @details Reescreve recursivamente uma expressão aplicando regras sob hipóteses até estabilizar.
 * @param expr Expressão reescrita.
 * @param assumptions Hipóteses das regras.
 * @return Expressão com as reescritas aplicadas nos filhos e no próprio nó.
 */
Expression rewrite_with_hypotheses(const Expression& expr, const Assumptions& assumptions) {
  if (expr.is_null()) return expr;
  const auto rule = hypothesis_rule(expr, assumptions);
  if (rule) return rewrite_with_hypotheses(*rule, assumptions);   // reprocessa o resultado
  if (ast_arg_count(expr) == 0) return expr;
  std::vector<Expression> rewritten;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    const Expression arg = ast_arg_at(expr, i);
    const auto next = rewrite_with_hypotheses(arg, assumptions);
    changed = changed || next != arg;
    rewritten.push_back(next);
  }
  return changed ? Expression(rebuild_node(expr, rewritten, "rewrite_with_hypotheses")) : expr;
}

// --- Geracao e ordenacao de candidatas ---------------------------------------------------

/**
 * @details Avalia o custo de uma expressão normalizando valores negativos de custo.
 * @param cost Função de complexidade.
 * @param expr Expressão avaliada.
 * @return Custo avaliado; -1 quando a avaliação devolve valor negativo.
 */
long long safe_cost(const ComplexityFunction& cost, const Expression& expr) {
  const long long value = evaluate_cost(cost, expr);
  return value < 0 ? -1 : value;
}

// --- Canal de tracing (toggle de build; custo zero fora dele — ver docs/trace_design.md).
// Os helpers calculam custos INTERNAMENTE para que os argumentos do call site não custem
// nada no caminho shipped (avaliar safe_cost em args seria O(n) por chamada).
#if defined(SYMMATH_TRACE) && SYMMATH_TRACE
/**
 * @details Registra no canal de tracing a geração de uma candidata de simplificação.
 * @param cost Função de complexidade.
 * @param index Índice da transformação.
 * @param base Forma base.
 * @param candidate Candidata gerada.
 * @return Nenhum valor; apenas emite o registro de tracing quando o canal está ativo.
 */
void trace_candidate(const ComplexityFunction& cost, long long index,
                     const Expression& base, const Expression& candidate) {
  TRACE_STEP("simplify/candidate", base, candidate,
             "transformacao#" + std::to_string(index) + ": custo " +
                 std::to_string(evaluate_cost(cost, base)) + " -> " +
                 std::to_string(evaluate_cost(cost, candidate)));
}

/**
 * @details Registra no canal de tracing a geração de uma candidata de cancelamento.
 * @param base Forma base.
 * @param cancelled Forma cancelada.
 * @return Nenhum valor; apenas emite o registro de tracing quando o canal está ativo.
 */
void trace_cancel_candidate(const Expression& base, const Expression& cancelled) {
  TRACE_STEP("simplify/cancel", base, cancelled, "candidata de cancelamento gerada");
}

/**
 * @details Registra no canal de tracing um cancelamento pulado por domínio não coberto.
 * @param expr Expressão cujo cancelamento foi pulado.
 * @return Nenhum valor; apenas emite o registro de tracing quando o canal está ativo.
 */
void trace_skipped_cancel(const Expression& expr) {
  TRACE_STEP("simplify/cancel_skipped", expr, Expression(),
             "dominio nao coberto por hypothesis: cancelamento proibido (S05/D01)");
}

/**
 * @details Registra no canal de tracing a decisão entre entrada e resultado de simplificação.
 * @param cost Função de complexidade.
 * @param input_form Forma de entrada.
 * @param result Resultado escolhido.
 * @param kept_input true quando a entrada foi mantida.
 * @return Nenhum valor; apenas emite o registro de tracing quando o canal está ativo.
 */
void trace_decision(const ComplexityFunction& cost, const Expression& input_form,
                    const Expression& result, bool kept_input) {
  TRACE_STEP("simplify/decision", input_form, result,
             std::string(kept_input ? "entrada mantida (menor custo): " : "candidata vence: ") +
                 std::to_string(safe_cost(cost, input_form)) + " -> " +
                 std::to_string(safe_cost(cost, result)));
}
#else
/**
 * @details No-op de tracing para candidata quando o canal de tracing está desativado.
 * @return Nenhum valor; sem efeito.
 */
inline void trace_candidate(const ComplexityFunction&, long long, const Expression&,
                            const Expression&) {}
/**
 * @details No-op de tracing para candidata de cancelamento quando o canal está desativado.
 * @return Nenhum valor; sem efeito.
 */
inline void trace_cancel_candidate(const Expression&, const Expression&) {}
/**
 * @details No-op de tracing para cancelamento pulado quando o canal está desativado.
 * @return Nenhum valor; sem efeito.
 */
inline void trace_skipped_cancel(const Expression&) {}
/**
 * @details No-op de tracing para decisão de simplificação quando o canal está desativado.
 * @return Nenhum valor; sem efeito.
 */
inline void trace_decision(const ComplexityFunction&, const Expression&, const Expression&,
                           bool) {}
#endif

/**
 * @details Testa se uma candidata já está na lista de formas geradas.
 * @param forms Formas já listadas.
 * @param candidate Candidata pesquisada.
 * @return true quando alguma forma é igual à candidata.
 */
bool already_listed(const std::vector<Expression>& forms, const Expression& candidate) {
  for (const Expression& existing : forms)
    if (existing == candidate) return true;
  return false;
}

// [COR-02] A busca de candidatas carrega seu próprio histórico: `truncated` fica true quando o
// ResourceLimits CORTOU uma candidata gerada. Sem esse sinal, a entrada volta como resposta
// final mesmo com a busca interrompida (trabalho cortado mascarado de sucesso).
struct CandidateSearch {
  Expression origin;        // referência do critério: a entrada RECEBIDA (não a mais barata)
  std::vector<Expression> forms;
  bool truncated = false;
};

/**
 * @details Acrescenta uma candidata à busca respeitando orçamento e unicidade.
 * @param search Busca de candidatas (por valor; a versão atualizada é devolvida).
 * @param candidate Candidata acrescentada.
 * @param options Opções com os limites de recursos.
 * @return Busca de candidatas atualizada; marca truncamento quando a candidata excede os limites e ignora duplicatas.
 */
CandidateSearch add_candidate(CandidateSearch search, const Expression& candidate,
                              const SimplifyOptions& options) {
  if (candidate.is_null()) return search;
  if (options.limits.exceeds(count_nodes(candidate))) {
    search.truncated = true;   // corte por orçamento NÃO é "nada melhor encontrado"
    return search;
  }
  if (!already_listed(search.forms, candidate)) search.forms.push_back(candidate);
  return search;
}

/**
 * @details Testa se o custo de uma forma é válido para ordenação.
 * @param cost Função de complexidade.
 * @param form Forma avaliada.
 * @return true somente quando o custo avaliado é não negativo.
 */
bool cost_sortable(const ComplexityFunction& cost, const Expression& form) {
  return evaluate_cost(cost, form) >= 0;
}

/**
 * @details Ordena as formas candidatas por custo crescente com desempate estrutural.
 * @param options Opções com a função de custo.
 * @param forms Formas candidatas.
 * @return Formas com custo válido ordenadas por custo e, em empate, por ordem estrutural.
 */
std::vector<Expression> ordered_candidates(const SimplifyOptions& options,
                                           std::vector<Expression> forms) {
  std::vector<Expression> filtered;
  for (const Expression& form : forms)
    if (cost_sortable(options.cost, form)) filtered.push_back(form);
  internal::small_sort(filtered.begin(), filtered.end(), [&](const Expression& left,
                                                         const Expression& right) {
    const long long cl = evaluate_cost(options.cost, left);
    const long long cr = evaluate_cost(options.cost, right);
    return cl != cr ? cl < cr : structural_less(left, right);
  });
  return filtered;
}

/**
 * @details Obtém o preset de transformações por escopo em cache estático.
 * @param scope Escopo do preset.
 * @return Referência ao vetor de RewriteFunctors do escopo, em ordem do preset histórico.
 */
const std::vector<RewriteFunctor>& default_rewrite_functors_cached(TransformationScope scope) {
  static const std::vector<RewriteFunctor> automatic{{fold_rational_power_transform, nullptr},
                                                     {collect_canonical_transform, nullptr},
                                                     {expand_transform, nullptr},
                                                     {factor_transform, nullptr},
                                                     {identity_fn_transform, nullptr},
                                                     {rational_canonical_transform, nullptr}};
  static const std::vector<RewriteFunctor> extended{{fold_rational_power_transform, nullptr},
                                                    {collect_canonical_transform, nullptr},
                                                    {expand_transform, nullptr},
                                                    {factor_transform, nullptr},
                                                    {identity_fn_transform, nullptr},
                                                    {rational_canonical_transform, nullptr},
                                                    {together_transform, nullptr}};
  return scope == TransformationScope::Extended ? extended : automatic;
}

/**
 * @details Dobra sign(u)·|u|^(-1) para u^(-1) num produto (identidade sign(u)/|u| = 1/u).
 * @param expr Nó Mul candidato.
 * @param assumptions Hipóteses que habilitam a regra.
 * @return Produto com os dois fatores fundidos em u^(-1), ou nullopt sem guarda de u != 0.
 * @note Guarda sobre a BASE: só sob nonzero(u) ou positive(u) declarado (ou u literal
 * racional não nulo). Sem guarda a forma fica intacta (mesma disciplina de x/x): no
 * ponto u = 0 ambos os lados são indefinidos, mas o fold publicaria uma forma que o
 * canal sem hipóteses não pode afirmar. Factores restantes do produto são preservados.
 */
std::optional<Expression> sign_abs_reciprocal_candidate(const Expression& expr,
                                                        const Assumptions& assumptions) {
  if (expr.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const std::vector<Expression> factors = flatten_mul(expr);
  std::size_t sign_slot = factors.size(), abs_slot = factors.size();
  Expression base;
  for (std::size_t i = 0; i < factors.size(); ++i) {
    const Expression& factor = factors[i];
    if (factor.type() == identity_of(FunctionalNodeType::Fn) && factor.fn_kind() == FnKind::Sign &&
        ast_arg_count(factor) == 1) {
      if (sign_slot != factors.size()) return std::nullopt;   // dois Sign: ambíguo
      // Simétrico ao ramo Abs: se o Abs já foi visto, a base de Sign deve ser a mesma.
      if (abs_slot != factors.size() && !expr_equal(ast_arg_at(factor, 0), base))
        return std::nullopt;   // Sign e Abs sobre bases distintas: não casa
      sign_slot = i;
      base = ast_arg_at(factor, 0);
    } else if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
               ast_arg_at(factor, 0).type() == identity_of(FunctionalNodeType::Fn) &&
               ast_arg_at(factor, 0).fn_kind() == FnKind::Abs && ast_arg_count(ast_arg_at(factor, 0)) == 1 &&
               ast_arg_at(factor, 1).try_rational() == std::optional<Rational>{Rational{-1}}) {
      if (abs_slot != factors.size()) return std::nullopt;
      abs_slot = i;
      if (sign_slot != factors.size() && !expr_equal(ast_arg_at(ast_arg_at(factor, 0), 0), base))
        return std::nullopt;   // Sign e Abs sobre bases distintas: não casa
      base = ast_arg_at(ast_arg_at(factor, 0), 0);
    }
  }
  if (sign_slot == factors.size() || abs_slot == factors.size()) return std::nullopt;
  const auto literal = base.try_rational();
  if (!assumptions.has_nonzero(base) && !assumptions.has_positive(base) &&
      !(literal && !literal->is_zero()))
    return std::nullopt;
  std::vector<Expression> rest;
  for (std::size_t i = 0; i < factors.size(); ++i)
    if (i != sign_slot && i != abs_slot) rest.push_back(factors[i]);
  rest.push_back(make_pow(base, number(-1)));
  return std::optional<Expression>{rest.size() == 1 ? rest.front() : make_mul(rest)};
}

/**
 * @details Gera, filtra e ordena as candidatas de simplificação para uma expressão.
 * @param expr Expressão de origem.
 * @param assumptions Hipóteses das transformações e do cancelamento.
 * @param options Opções com transformações e limites.
 * @return CandidateSearch com as formas ordenadas e a marca de truncamento por orçamento.
 */
CandidateSearch build_candidates(const Expression& expr, const Assumptions& assumptions,
                                 const SimplifyOptions& options) {
  CandidateSearch search;
  search.origin = expr;
  if (expr.is_null()) return search;
  const std::vector<RewriteFunctor>& transformations =
      options.transformations.empty() ? default_rewrite_functors_cached(options.scope)
                                      : options.transformations;
  search.forms.emplace_back(expr);
  // [PERF] As 4 transformações baseadas em CanonPoly (collect/expand/factor/
  // rational) são identidade para heads Fn (átomo: normalize->rebuild devolve
  // o próprio Fn) e Approximate/Extended (canon_polynomial recusa -> identidade).
  // Pular a canonicalização completa nesses heads não muda o resultado.
  const bool poly_head =
      expr.type().family == NodeFamily::Algebraic ||
      expr.type() == identity_of(NumericNodeType::Complex);
  const bool preset = options.transformations.empty();
  for (std::size_t i = 0; i < transformations.size(); ++i) {
    // Preset: 0=fold_rational_power, 1=collect, 2=expand, 3=factor,
    // 4=identity_fn, 5=rational_canonical. Só 1/2/3/5 dependem de CanonPoly.
    // Guard por índice só no preset (transformações customizadas têm índices
    // próprios e não são podadas).
    if (preset && !poly_head && (i == 1u || i == 2u || i == 3u || i == 5u)) continue;
    const auto produced = apply_rewrite(transformations[i], expr);
    if (produced != expr) {
      trace_candidate(options.cost, static_cast<long long>(i), expr, produced);
      search = add_candidate(std::move(search), produced, options);
    }
  }
  // [BUG-21] Candidata canônica SOB AS HYPOTESES DE ENTRADA: única rota em que fusões de
  // expoente fracionário (positive(base)) entram — a transformação preset não vê assumptions.
  if (!assumptions.empty()) {
    if (const auto hypothesized = rational_form_candidate(expr, assumptions))
      search = add_candidate(std::move(search), *hypothesized, options);
  }
  // [C-F16] powdenest como candidata: as guardas de positividade/integer vivem em
  // powdenest (power_tree + fusão de raízes positivas); aqui só entra na lista —
  // a escolha por custo decide se a forma deninhada vence a entrada.
  const Expression denested = powdenest(expr, assumptions);
  if (denested != expr) search = add_candidate(std::move(search), denested, options);
  // [C-F20 FU] fu como candidata: frações de Add de nível superior sobre
  // denominador comum (1/a + 1/b -> (a+b)/(a*b)); só entra na lista — a
  // escolha por custo decide (a forma Pow(-1) segue vencendo simplify).
  const Expression fu_joined = fu(expr);
  if (fu_joined != expr) search = add_candidate(std::move(search), fu_joined, options);
  // [C-F20 sqrtdenest] denest_radical como candidata: desaninhamento de
  // sqrt(a +/- b*sqrt(d)) / cbrt so com prova exata de sinal/ramo (DEC-02);
  // a escolha por custo decide se a forma deninhada vence a entrada.
  const Expression radical_denested = denest_radical(expr, assumptions);
  if (radical_denested != expr) search = add_candidate(std::move(search), radical_denested, options);
  // sign(u)/|u| = 1/u sob guarda sobre a base (nonzero/positive de u).
  if (const auto sign_abs = sign_abs_reciprocal_candidate(expr, assumptions))
    if (*sign_abs != expr) search = add_candidate(std::move(search), *sign_abs, options);
  // Cancelamento SEM hipoteses de dominio ampliaria o validity set: proibido aqui (S05).
  if (guards_covered(expr, assumptions)) {
    const auto cancelled = cancel(expr);
    if (cancelled != expr) {
      trace_cancel_candidate(expr, cancelled);
      search = add_candidate(std::move(search), cancelled, options);
    }
  } else {
    trace_skipped_cancel(expr);
  }
  search.forms = ordered_candidates(options, std::move(search.forms));
  return search;
}

/**
 * @details Testa se uma árvore é fechada em constantes sem Symbol ou Fn.
 * @param expr Árvore consultada.
 * @return true quando não há Symbol ou Fn em qualquer profundidade.
 */
bool is_closed_constant(const Expression& expr) {
  if (expr.is_null()) return false;
  if (expr.type() == identity_of(AtomicNodeType::Symbol) || expr.type() == identity_of(FunctionalNodeType::Fn)) return false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    if (!is_closed_constant(ast_arg_at(expr, i))) return false;
  return true;
}

/**
 * @details Escolhe entre entrada e candidatas ordenadas por custo com exceção de avaliação fechada.
 * @param expr Expressão de origem.
 * @param cost Função de complexidade.
 * @param sorted Formas já ordenadas.
 * @return Primeira candidata fechada em constantes quando aplicável; caso contrário, a primeira ordenada se melhorar o custo.
 */
Expression apply_choice(const Expression& expr, const ComplexityFunction& cost,
                        const std::vector<Expression>& sorted) {
  if (sorted.empty()) return expr;
  if (safe_cost(cost, expr) < 0) return sorted.front();   // entrada rejeitada: trocar
  // Exceção de AVALIAÇÃO: a primeira candidata fechada em constantes (ordem = custo
  // crescente) vence mesmo com custo maior — a entrada pode vir PRIMEIRA na ordenação
  // (arcsin(1): 2 nós < mul(1/2,pi): 3), logo olhar só sorted.front() nunca a alcançava.
  // Só quando a ENTRADA tem um Fn que a candidata avaliou (arcsin/exp/sin...): sem Fn,
  // uma candidata fechada pior (ex.: (3+√5)*1/2*1) não pode vencer por tamanho.
  if (!is_closed_constant(expr) && has_fn_node(expr))
    for (const Expression& candidate : sorted)
      if (is_closed_constant(candidate)) return candidate;
  if (sorted.front() == expr) return expr;
  if (safe_cost(cost, sorted.front()) >= safe_cost(cost, expr)) return expr;
  return sorted.front();
}

/**
 * @details Escolhe a melhor candidata ordenada registrando a decisão de tracing.
 * @param expr Expressão de origem.
 * @param cost Função de complexidade.
 * @param sorted Formas já ordenadas.
 * @return Candidata escolhida ou a entrada quando nada é melhor.
 */
Expression choose_best(const Expression& expr, const ComplexityFunction& cost,
                       const std::vector<Expression>& sorted) {
  const Expression chosen = apply_choice(expr, cost, sorted);
  trace_decision(cost, expr, chosen, chosen == expr);
  return chosen;
}

/**
 * @details Escolhe a melhor forma de uma busca de candidatas respeitando truncamento.
 * @param search Busca de candidatas.
 * @param cost Função de complexidade.
 * @return Melhor candidata quando a busca concluiu; Expression nula quando truncada ou sem formas.
 */
std::optional<Expression> choose_searched(const CandidateSearch& search,
                                          const ComplexityFunction& cost) {
  if (search.truncated) return std::nullopt;   // corte de orçamento: ausência (COR-02)
  // Sem formas (só entrada nula, forms vazio): choose_best devolve a origem intacta,
  // igual ao comportamento anterior de apply_choice com vetor vazio.
  return choose_best(search.origin, cost, search.forms);
}

}  // namespace

/**
 * @details Devolve o nome estável do escopo de transformações.
 * @param scope Escopo cuja designação é solicitada.
 * @return Nome ASCII do escopo, ou "?" para valor desconhecido.
 */

/**
 * @details Lista as transformações predefinidas por escopo na representação leve.
 * @param scope Escopo das transformações.
 * @return Cópia dos RewriteFunctors do preset do escopo.
 */
std::vector<RewriteFunctor> default_rewrite_functors(TransformationScope scope) {
  return default_rewrite_functors_cached(scope);
}

/**
 * @details Aplica um functor de reescrita a uma expressão.
 * @param functor Functor aplicado.
 * @param expression Expressão reescrita.
 * @return Resultado do functor; Expression nulo quando call é nulo.
 */
Expression apply_rewrite(const RewriteFunctor& functor, const Expression& expression) {
  return try_apply_rewrite(functor, expression).value_or(Expression());
}

std::optional<Expression> try_apply_rewrite(const RewriteFunctor& functor,
                                            const Expression& expression) {
  if (!functor.call) return std::nullopt;     // ausencia nomeada, nunca um palpite
  const Expression result = functor.call(expression, functor.context);
  return result.is_null() ? std::nullopt : std::optional<Expression>{result};
}

/**
 * @details Lista as transformações predefinidas por escopo na representação legada.
 * @param scope Escopo das transformações.
 * @return ExprFunctions adaptados do preset leve.
 */
std::vector<ExprFunction> default_transformations(TransformationScope scope) {
  std::vector<ExprFunction> preset;
  for (const RewriteFunctor& functor : default_rewrite_functors_cached(scope)) {
    Expression (*call)(const Expression&, void*) = functor.call;
    void* context = functor.context;
    preset.push_back([call, context](const Expression& expression) {
      return call(expression, context);
    });
  }
  return preset;
}

/**
 * @details Lista todas as formas candidatas geradas para uma expressão.
 * @param expression Expressão candidata.
 * @param assumptions Hipóteses das candidatas.
 * @param options Opções com critério e transformações.
 * @return Formas ordenadas da busca; o corte por orçamento é observável pelo tamanho da lista.
 */
std::vector<Expression> candidate_forms(const Expression& expression,
                                        const Assumptions& assumptions,
                                        const SimplifyOptions& options) {
  // API de LISTA: o corte por orçamento já é observável pelo TAMANHO (pin existente), logo a
  // lista continua devolvendo o que coube; o sinal de truncamento vale para as formas únicas.
  return build_candidates(expression, assumptions, options).forms;
}

/**
 * @details Escolhe a melhor candidata segundo o critério das opções.
 * @param expression Expressão de origem.
 * @param assumptions Hipóteses das candidatas.
 * @param options Opções com o critério.
 * @return Melhor candidata; entrada quando nada a supera.
 */
Expression best_candidate(const Expression& expression, const Assumptions& assumptions,
                          const SimplifyOptions& options) {
  return choose_searched(build_candidates(expression, assumptions, options), options.cost)
      .value_or(Expression());   // fronteira pública: truncamento vira Expression() nula (COR-02)
}

namespace {
// Extrai (sinal, magnitude) de um coeficiente: |c| sem o sinal, por
// racional (1/2 vs -1/2), fator -1 num Mul (-a vs a) e base negativa num
// Pow(-1) ((-2a)^-1 vs (2a)^-1). Sem recursão em simplify: só estrutura.
std::optional<std::pair<int, Expression>> split_sign(const Expression& c) {
  if (const auto r = c.try_rational()) {
    if (r->is_zero()) return std::nullopt;
    return std::pair<int, Expression>{r->sign(),
                                      canon_rat_expr(r->is_negative() ? canon_rat_neg(*r) : *r)};
  }
  if (c.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors;
    canon_flatten(c, identity_of(AlgebraicNodeType::Mul), factors);
    int sign = 1;
    std::vector<Expression> mag_factors;
    for (const Expression& f : factors) {
      if (const auto r = f.try_rational()) {
        if (r->is_zero()) return std::nullopt;
        sign *= r->sign();
        const Expression mag = canon_rat_expr(r->is_negative() ? canon_rat_neg(*r) : *r);
        if (!mag.try_rational()->is_one()) mag_factors.push_back(mag);
      } else {
        mag_factors.push_back(f);
      }
    }
    if (mag_factors.empty()) return std::pair<int, Expression>{sign, number(1)};
    return std::pair<int, Expression>{sign,
                                      mag_factors.size() == 1 ? mag_factors.front()
                                                              : calc_detail::fold_exact(make_mul(mag_factors))};
  }
  if (c.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(c) == 2) {
    if (const auto e = ast_arg_at(c, 1).try_rational(); e && *e == Rational{-1}) {
      if (const auto base = split_sign(ast_arg_at(c, 0)))
        return std::pair<int, Expression>{base->first, make_pow(base->second, number(-1))};
    }
  }
  return std::pair<int, Expression>{1, c};
}
}  // namespace

/**
 * @details Funde pares c·log|P| e −c·log|Q| (coeficientes exatamente opostos)
 * num único c·log|P/Q|. Somente termos com Abs dentro do Log (sem Abs, o sinal
 * de P/Q não é provável e a identidade não se aplica sem guarda). Sem expand
 * no quociente: fold_exact preserva a forma P * Q⁻¹.
 * @param add Nó Add a avaliar (filhos já canônicos).
 * @return Add com os pares fundidos, ou std::nullopt quando nenhum par casa.
 */
std::optional<Expression> merge_log_pairs(const Expression& add) {
  if (add.type() != identity_of(AlgebraicNodeType::Add) || ast_arg_count(add) < 2)
    return std::nullopt;
  std::vector<Expression> terms;
  canon_flatten(add, identity_of(AlgebraicNodeType::Add), terms);
  if (terms.size() < 2) return std::nullopt;
  struct LogTerm {
    int sign;             // sinal do coeficiente (+1/-1)
    Expression mag;       // magnitude do coeficiente
    Expression arg;       // argumento do Abs dentro do Log
  };
  const auto decompose = [](const Expression& term) -> std::optional<LogTerm> {
    const auto is_log_abs = [](const Expression& e) -> std::optional<Expression> {
      if (e.type() != identity_of(FunctionalNodeType::Fn) || e.fn_kind() != FnKind::Log ||
          ast_arg_count(e) != 1)
        return std::nullopt;
      const Expression inner = ast_arg_at(e, 0);
      if (inner.type() != identity_of(FunctionalNodeType::Fn) || inner.fn_kind() != FnKind::Abs ||
          ast_arg_count(inner) != 1)
        return std::nullopt;
      return ast_arg_at(inner, 0);
    };
    if (const auto arg = is_log_abs(term)) return LogTerm{1, number(1), *arg};
    if (term.type() == identity_of(AlgebraicNodeType::Mul)) {
      std::vector<Expression> factors;
      canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
      // Exatamente um fator log|·|; o resto compõe o coeficiente — cobre
      // -a*log|·| (fatores -1, a, log) e (2a)⁻¹*log|·| (fatores pow, log).
      const Expression* log_factor = nullptr;
      std::vector<Expression> coeff_factors;
      for (const Expression& f : factors) {
        if (is_log_abs(f)) {
          if (log_factor) return std::nullopt;   // dois logs: fora do padrão
          log_factor = &f;
        } else {
          coeff_factors.push_back(f);
        }
      }
      if (!log_factor || coeff_factors.empty()) return std::nullopt;
      const Expression coeff = coeff_factors.size() == 1
                                   ? coeff_factors.front()
                                   : calc_detail::fold_exact(make_mul(coeff_factors));
      const auto split = split_sign(coeff);
      if (!split) return std::nullopt;
      return LogTerm{split->first, split->second, *is_log_abs(*log_factor)};
    }
    return std::nullopt;
  };
  std::vector<Expression> out;
  std::vector<bool> used(terms.size(), false);
  bool merged_any = false;
  for (std::size_t i = 0; i < terms.size(); ++i) {
    if (used[i]) continue;
    const auto first = decompose(terms[i]);
    if (!first) { used[i] = true; out.push_back(terms[i]); continue; }
    bool merged = false;
    for (std::size_t j = i + 1; j < terms.size() && !merged; ++j) {
      if (used[j]) continue;
      const auto second = decompose(terms[j]);
      if (!second) continue;
      const bool opposite = first->sign == -second->sign && expr_equal(first->mag, second->mag) &&
                            !expr_equal(first->arg, second->arg);
      if (!opposite) continue;
      // P é o argumento do termo de sinal + (o outro vira o denominador).
      const LogTerm& pos = first->sign > 0 ? *first : *second;
      const LogTerm& neg = first->sign > 0 ? *second : *first;
      const Expression quotient = calc_detail::fold_exact(make_mul(
          {pos.arg, make_pow(neg.arg, number(-1))}));
      Expression merged_term = make_fn(FnKind::Log, {make_fn(FnKind::Abs, {quotient})});
      if (const auto r = pos.mag.try_rational(); !r || *r != Rational{1})
        merged_term = make_mul({pos.mag, merged_term});
      out.push_back(merged_term);
      used[i] = used[j] = true;
      merged = merged_any = true;
    }
    if (!merged) { used[i] = true; out.push_back(terms[i]); }
  }
  if (!merged_any) return std::nullopt;
  return calc_detail::fold_exact(make_add(out));
}

namespace {
// Sinal de um termo: negativo quando é racional negativo ou Mul com fator
// racional negativo à frente (forma canônica de -a: Mul{-1, a}).
bool term_is_negative(const Expression& e) {
  if (const auto r = e.try_rational()) return r->is_negative();
  if (e.type() == identity_of(AlgebraicNodeType::Mul) && ast_arg_count(e) >= 2) {
    if (const auto r = ast_arg_at(e, 0).try_rational()) return r->is_negative();
  }
  return false;
}

// Tenta log(|F1·F2⁻¹|) com F1,F2 Adds de 2 termos compartilhando u e com
// termos opostos ±c: vira ±2·arctanh(u/c) somente quando |u/c| < 1 é
// PROVÁVEL de literais racionais (sinal + quando o numerador carrega +c,
// - quando carrega -c). Sem essa prova a identidade falha para |u/c| >= 1:
// o arctanh principal ganha parte imaginária enquanto log|·| é real.
// nullopt fora do padrão.
std::optional<Expression> try_arctanh_quotient(const Expression& node) {
  if (node.type() != identity_of(FunctionalNodeType::Fn) || node.fn_kind() != FnKind::Log ||
      ast_arg_count(node) != 1)
    return std::nullopt;
  const Expression inner = ast_arg_at(node, 0);
  if (inner.type() != identity_of(FunctionalNodeType::Fn) || inner.fn_kind() != FnKind::Abs ||
      ast_arg_count(inner) != 1)
    return std::nullopt;
  const Expression quotient = ast_arg_at(inner, 0);
  if (quotient.type() != identity_of(AlgebraicNodeType::Mul) || ast_arg_count(quotient) != 2)
    return std::nullopt;
  const Expression first = ast_arg_at(quotient, 0);
  const Expression second = ast_arg_at(quotient, 1);
  const auto is_reciprocal = [](const Expression& e) -> std::optional<Expression> {
    if (e.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(e) != 2) return std::nullopt;
    const auto expo = ast_arg_at(e, 1).try_rational();
    if (!expo || *expo != Rational{-1}) return std::nullopt;
    return ast_arg_at(e, 0);
  };
  Expression num, den;  // cópias: &*d seria ponteiro para temporário destruído
  if (const auto d = is_reciprocal(first)) { num = second; den = *d; }
  else if (const auto d = is_reciprocal(second)) { num = first; den = *d; }
  else return std::nullopt;
  if (num.type() != identity_of(AlgebraicNodeType::Add) || ast_arg_count(num) != 2 ||
      den.type() != identity_of(AlgebraicNodeType::Add) || ast_arg_count(den) != 2)
    return std::nullopt;
  // Termo comum u; p (do numerador) e q (do denominador) opostos.
  std::size_t common_i = 2, common_j = 2;
  for (std::size_t i = 0; i < 2; ++i)
    for (std::size_t j = 0; j < 2; ++j)
      if (expr_equal(ast_arg_at(num, i), ast_arg_at(den, j))) { common_i = i; common_j = j; }
  if (common_i == 2) return std::nullopt;
  const Expression u = ast_arg_at(num, common_i);
  const Expression p = ast_arg_at(num, common_i == 0 ? 1 : 0);
  const Expression q = ast_arg_at(den, common_j == 0 ? 1 : 0);
  const Expression sum = calc_detail::fold_exact(make_add({p, q}));
  if (const auto r = sum.try_rational(); !r || !r->is_zero()) return std::nullopt;
  const bool p_neg = term_is_negative(p);
  const bool q_neg = term_is_negative(q);
  if (p_neg == q_neg) return std::nullopt;   // um positivo e um negado — senão, fora do padrão
  const Expression c = p_neg ? q : p;        // o termo positivo (±c)
  if (const auto r = c.try_rational(); r && r->is_zero()) return std::nullopt;
  const bool numerator_positive = !p_neg;    // numerador com +c -> +2·arctanh(u/c)
  // Guarda de domínio: só com u e c literais racionais e |u| < |c| estrito
  // a identidade log|(u+c)/(u-c)| = 2·arctanh(u/c) vale no ramo principal
  // (real); bases simbólicas não provam a cota, então ficam como log|·|.
  const auto u_rat = u.try_rational();
  const auto c_rat = c.try_rational();
  if (!u_rat || !c_rat || c_rat->is_zero()) return std::nullopt;
  const Rational u_abs = u_rat->is_negative() ? canon_rat_neg(*u_rat) : *u_rat;
  const Rational c_abs = c_rat->is_negative() ? canon_rat_neg(*c_rat) : *c_rat;
  if (!(u_abs < c_abs)) return std::nullopt;
  const Expression arg = calc_detail::fold_exact(make_mul({u, make_pow(c, number(-1))}));
  Expression built = make_fn(FnKind::ArcTanh, {arg});
  built = make_mul({numerator_positive ? number(2) : number(-2), built});
  return calc_detail::fold_exact(built);
}
}  // namespace

/**
 * @details Passe interno (só escopo Extended/full_simplify): reescreve log|·|
 * de quocientes (u+c)/(u-c) em ±2·arctanh(u/c) apenas quando |u/c| < 1 é
 * provável de literais racionais (ramo principal; o simplify padrão
 * preserva log|·|, ramo real do G&R).
 * @param expression Expressão a reescrever (recursiva, bottom-up).
 * @return Forma convertida, ou std::nullopt quando nenhum padrão casa.
 */
std::optional<Expression> arctanh_form_pass(const Expression& expression) {
  if (expression.is_null() || ast_arg_count(expression) == 0) return std::nullopt;
  std::vector<Expression> children;
  children.reserve(ast_arg_count(expression));
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
    const Expression child = ast_arg_at(expression, i);
    if (const auto rewritten = arctanh_form_pass(child)) {
      children.push_back(*rewritten);
      changed = true;
    } else {
      children.push_back(child);
    }
  }
  const Expression result = changed
                                ? Expression(rebuild_node(expression, children, "arctanh_form"))
                                : expression;
  if (const auto hit = try_arctanh_quotient(result)) return hit;
  return changed ? std::optional<Expression>{result} : std::nullopt;
}

// --- Recursão bottom-up (desenho adotado) ---------------------------------------
// simplify desce primeiro: filhos já simplificados entram na busca de candidatas do pai,
// e re-busca enquanto o custo ESTRICTAMENTE diminui (ou uma avaliação fechada em
// constantes aparece) — terminação por construção (custo não-negativo, teto de passes).
// Profundidade limitada: acima dela, passe único em vez de estourar a pilha.
// Custo medido: churn de ode_lin2 sobe de ~410 KB para ~1,02 MB (rebuild de filhos +
// re-buscas); otimização de tamanho fica para rodada própria, sem tocar a correção.
namespace {

// Rebuild com filhos novos via o helper compartilhado (node_build): cópia fiel do Node
// com payload preservado, validação de operando nulo e teto de profundidade.

/**
 * @details Simplifica recursivamente uma expressão rebuscando candidatas enquanto o custo diminui.
 * @param expression Expressão simplificada.
 * @param assumptions Hipóteses da simplificação.
 * @param options Opções com custo e transformações.
 * @param depth Profundidade atual da recursão.
 * @return Forma simplificada; entrada preservada para folhas e quando nenhuma candidata melhora.
 */
Expression simplify_recursive(const Expression& expression, const Assumptions& assumptions,
                              const SimplifyOptions& options, int depth) {
  if (expression.is_null()) return expression;
  // Inactive: nunca desce nos argumentos (inércia). Hold: desce só nas
  // posições avaliadas (First/Rest); All/None ficam intactos.
  if (is_kind(expression.type(), EvaluationNodeType::Inactive)) return expression;
  const bool is_hold = is_kind(expression.type(), EvaluationNodeType::Hold);
  // Folha (Rational/Constant/Symbol/Extended): nenhuma transformação a melhora;
  // pular a busca de candidatas inteira é a maior economia da recursão.
  if (ast_arg_count(expression) == 0) return expression;
  if (depth >= 32) return best_candidate(expression, assumptions, options);
  std::vector<Expression> children;
  children.reserve(ast_arg_count(expression));
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
    const Expression child = ast_arg_at(expression, i);
    Expression simplified = (!is_hold || hold_child_evaluated(expression, i))
                                ? simplify_recursive(child, assumptions, options, depth + 1)
                                : child;
    if (!simplified.is_null() && simplified != child) changed = true;
    children.push_back(simplified.is_null() ? child : simplified);
  }
  Expression result = changed ? Expression(rebuild_node(expression, children, "simplify"))
                              : expression;
  // Fusão de pares log|·| ANTES das candidatas: best_candidate fatoraria o
  // coeficiente comum e destruiria a estrutura de dois termos que a fusão lê.
  if (result.type() == identity_of(AlgebraicNodeType::Add) && ast_arg_count(result) >= 2)
    if (const auto merged = merge_log_pairs(result)) result = *merged;
  // Re-busca enquanto o custo ESTRICTAMENTE diminui (ou avaliação fechada aparece):
  // os gates de resíduo precisam de até 4 passes para compor folds de expoente/termos
  // (medido: 2 passes não fundem pow(pow(k,1/3),2) -> pow(k,2/3)). Terminação por
  // custo não-negativo + teto de passes. Churn medido no alloc_stress: ~1,02 MB
  // (vs ~410 KB pré-recursão) — otimização de tamanho em rodada própria.
  for (int pass = 0; pass < 4; ++pass) {
    const Expression next = best_candidate(result, assumptions, options);
    if (next == result || next.is_null()) break;
    if (is_closed_constant(next) && !is_closed_constant(result)) {
      result = next;
      continue;
    }
    const long long next_cost = safe_cost(options.cost, next);
    const long long current_cost = safe_cost(options.cost, result);
    if (next_cost < 0 || current_cost < 0 || next_cost >= current_cost) break;
    result = next;
  }
  // [C-F20] Normalizacoes que o criterio de custo nao ve: denest de radical
  // aninhado empata em node_count (sqrt(5-2*sqrt(6)) e sqrt(3)-sqrt(2) tem
  // 9 nos cada) e gammasimp EXPANDE (gamma(4/3) -> (1/3)*gamma(1/3), 2 -> 4
  // nos). Ambas sao normalizacoes incondicionais (denest so com prova
  // DEC-02; gamma pela recorrencia exata de special_values), nao escolhas
  // de forma por custo - por isso entram como post-pass, nao como candidata.
  if (result.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(result) == 2) {
    if (const auto exp = ast_arg_at(result, 1).try_rational();
        exp && (*exp == Rational(1, 2) || *exp == Rational(1, 3))) {
      const Expression denested = denest_radical(result, assumptions);
      if (!denested.is_null() && denested != result) {
        result = denested;
        const Expression polished = best_candidate(result, assumptions, options);
        if (!polished.is_null() && polished != result &&
            safe_cost(options.cost, polished) < safe_cost(options.cost, result))
          result = polished;
      }
    }
  }
  if (result.type() == identity_of(FunctionalNodeType::Fn) && result.fn_kind() == FnKind::Gamma &&
      ast_arg_count(result) == 1) {
    if (ast_arg_at(result, 0).try_rational())
      if (const auto hit = special_value_rule(result); hit && *hit != result && !hit->is_null())
        result = *hit;
  }
  // Log de Complex racional puro imaginário (0 ± q·I): a candidata expande em
  // log|q| ± I·pi/2 e o critério de custo a rejeita — normalização incondicional
  // (ramo principal, log_principal_constant_value), mesmo padrão do Gamma acima.
  if (result.type() == identity_of(FunctionalNodeType::Fn) && result.fn_kind() == FnKind::Log &&
      ast_arg_count(result) == 1 && is_complex_number(ast_arg_at(result, 0)) &&
      ast_arg_count(ast_arg_at(result, 0)) == 2) {
    const auto re = ast_arg_at(ast_arg_at(result, 0), 0).try_rational();
    const auto im = ast_arg_at(ast_arg_at(result, 0), 1).try_rational();
    if (re && im && re->is_zero() && !im->is_zero())
      if (const auto hit = special_value_rule(result); hit && *hit != result && !hit->is_null())
        result = *hit;
  }
  // Dobra gaussiana Q(i) como post-pass: exata e incondicional (mesma disciplina
  // de denest/gamma acima). O criterio de custo de best_candidate rejeita
  // empates -- Pow(I,-1) e Mul(-1,I) tem 3 nos cada, logo i^(-9007199254740993)
  // ficava intacto mesmo com a candidata presente em candidate_forms; aqui a
  // dobra e aplicada direto no no reconstruido (filhos ja simplificados).
  // DEC-13 preservado: gaussian_literal_candidate devolve nullopt p/ 0^0 e 0^neg.
  if (auto hit = gaussian_literal_candidate(result)) {
    if (!hit->is_null() && *hit != result) result = *hit;
  }
  // Fusão de pares log|·| (incondicional, como denest/gamma): c·log|P| − c·log|Q|
  // vira c·log|P/Q|. Só aqui — integrate/adapter não simplificam nada.
  if (result.type() == identity_of(AlgebraicNodeType::Add) && ast_arg_count(result) >= 2)
    if (const auto merged = merge_log_pairs(result)) result = *merged;
  // [ARCTANH-FORM] Só no escopo Extended (full_simplify): log|·| de quocientes
  // (u+c)/(u-c) vira ±2·arctanh(u/c) (ramo principal — o simplify padrão
  // preserva log|·|, ramo real do G&R).
  if (options.scope == TransformationScope::Extended)
    if (const auto converted = arctanh_form_pass(result)) result = *converted;
  return result;
}

}  // namespace

/**
 * @details Simplifica uma expressão recursivamente com opções explícitas.
 * @param expression Expressão simplificada.
 * @param assumptions Hipóteses da simplificação.
 * @param options Critério, transformações e limites.
 * @return Forma simplificada por simplify_recursive.
 */
Expression simplify(const Expression& expression, const Assumptions& assumptions,
                    const SimplifyOptions& options) {
  return simplify_recursive(expression, assumptions, options, 0);
}

/**
 * @details Simplifica uma expressão sob hipóteses com opções padrão.
 * @param expression Expressão simplificada.
 * @param assumptions Hipóteses da simplificação.
 * @return Resultado de simplify(expression, assumptions, SimplifyOptions{}).
 */
Expression simplify(const Expression& expression, const Assumptions& assumptions) {
  return simplify(expression, assumptions, SimplifyOptions{});
}

/**
 * @details Simplifica uma expressão com hipóteses e opções padrão.
 * @param expression Expressão simplificada.
 * @return Resultado de simplify(expression, Assumptions{}, SimplifyOptions{}).
 */
Expression simplify(const Expression& expression) {
  return simplify(expression, Assumptions{}, SimplifyOptions{});
}

namespace {

// nonzero_item: versão única em internal/nonzero_canon.hpp (detail::nonzero_item).

}  // namespace

/**
 * @details Simplifica uma expressão guardada consumindo suas condições como premissas.
 * @param guarded Expressão com condições de domínio.
 * @param premises Premissas adicionais.
 * @return GuardedExpression com a forma simplificada e as condições repropagadas; ausência explícita para entrada nula.
 */
GuardedExpression simplify(const GuardedExpression& guarded, const Assumptions& premises) {
  if (guarded.expression.is_null()) return GuardedExpression{};   // malformado: ausencia
  const Assumptions combined = conjunction(premises, guarded.conditions);
  const Expression result = best_candidate(guarded.expression, combined, SimplifyOptions{});
  std::vector<Expression> denominators;
  collect_denominators(result, denominators);
  Assumptions conditions = combined;
  for (const Expression& denominator : denominators)
    if (!conditions.has_nonzero(denominator) && !conditions.has_positive(denominator))
      conditions = conditions.with(detail::nonzero_item(denominator));
  // [PRED-SIMPL] Publicação simplificada: nonzero(x) de x/x permanece
  // (não é tautologia) — o simplificador nunca descarta restrição de domínio.
  const SimplifiedConditions simplified = simplify_conditions(conditions);
  if (!simplified.unsatisfiable) conditions = simplified.conditions;
  return GuardedExpression{result, conditions};
}

namespace {

// [C-F02] Gera Nonzero(d) para cada denominador de `expression` ainda não coberto
// por nonzero/positive declarados — GERADAS, não exigidas: habilitam guards_covered
// no pipeline sob a guarda que viaja no GuardedExpression de saída.
Assumptions generate_denominator_conditions(const Expression& expression,
                                           const Assumptions& assumptions) {
  Assumptions generated = assumptions;
  std::vector<Expression> denominators;
  collect_denominators(expression, denominators);
  for (const Expression& denominator : denominators)
    if (!generated.has_nonzero(denominator) && !generated.has_positive(denominator))
      generated = generated.with(detail::nonzero_item(denominator));
  return generated;
}

// [PRED-SIMPL] Publicação simplificada das Conditions de um GuardedExpression
// (unsatisfiable preserva o original — mesma disciplina de integrate/ode).
Assumptions simplified_or_original(const Assumptions& conditions) {
  const SimplifiedConditions simplified = simplify_conditions(conditions);
  return simplified.unsatisfiable ? conditions : simplified.conditions;
}

// [C-F02] Fecha a guarda sobre a forma produzida: denominadores remanescentes
// ainda não cobertos entram como Nonzero, como em simplify(GuardedExpression).
GuardedExpression guard_result(const Expression& result, Assumptions conditions) {
  if (result.is_null()) return GuardedExpression{};   // malformado/corte: ausencia
  std::vector<Expression> denominators;
  collect_denominators(result, denominators);
  for (const Expression& denominator : denominators)
    if (!conditions.has_nonzero(denominator) && !conditions.has_positive(denominator))
      conditions = conditions.with(detail::nonzero_item(denominator));
  return GuardedExpression{result, simplified_or_original(conditions)};
}

}  // namespace

/**
 * @details Simplifica com condições de domínio geradas sob opções explícitas.
 * @param expression Expressão simplificada.
 * @param assumptions Hipóteses declaradas.
 * @param options Critério, transformações e limites.
 * @return GuardedExpression com a forma simplificada e as condições geradas; entrada nula devolve GuardedExpression default.
 */
GuardedExpression simplify_with_domain(const Expression& expression, const Assumptions& assumptions,
                                       const SimplifyOptions& options) {
  if (expression.is_null()) return GuardedExpression{};   // malformado: ausencia
  // [C-F02] Duas passagens do MESMO pipeline da face pura (simplify_recursive):
  // a primeira normaliza os filhos (x+(-1·1) -> x-1), dobrando os denominadores
  // para a forma em que guards_covered os compara — uma condição gerada sobre a
  // forma crua da entrada NÃO casa com a forma dobrada (has_nonzero é estrutural).
  // Regenera-se então a guarda a partir da forma normalizada e roda-se o pipeline
  // de novo: o cancelamento entra como candidato sob a guarda que viaja na saída.
  const Assumptions generated_input = generate_denominator_conditions(expression, assumptions);
  const Expression normalized = simplify_recursive(expression, generated_input, options, 0);
  if (normalized.is_null()) return GuardedExpression{};
  // A guarda INTERNA da 2ª passagem usa a forma normalizada (é ela que guards_covered
  // compara); a guarda PUBLICADA volta à forma CRUA da entrada/resultado, como em
  // cancel_with_domain/simplify(GuardedExpression) — has_nonzero é estrutural e um
  // consumidor que monta `x - 1` com o operador não casaria com a forma dobrada.
  const Assumptions generated = generate_denominator_conditions(normalized, assumptions);
  const Assumptions published = generate_denominator_conditions(expression, assumptions);
  return guard_result(simplify_recursive(normalized, generated, options, 0), published);
}

/**
 * @details Simplifica com condições de domínio geradas e opções padrão.
 * @param expression Expressão simplificada.
 * @param assumptions Hipóteses declaradas.
 * @return Resultado de simplify_with_domain(expression, assumptions, SimplifyOptions{}).
 */
GuardedExpression simplify_with_domain(const Expression& expression, const Assumptions& assumptions) {
  return simplify_with_domain(expression, assumptions, SimplifyOptions{});
}

/**
 * @details Simplifica em escopo estendido com condições de domínio geradas e opções explícitas.
 * @param expression Expressão simplificada.
 * @param assumptions Hipóteses declaradas.
 * @param options Critério, transformações e limites.
 * @return GuardedExpression com a forma simplificada em escopo estendido e as condições geradas.
 */
GuardedExpression full_simplify_with_domain(const Expression& expression,
                                            const Assumptions& assumptions,
                                            const SimplifyOptions& options) {
  SimplifyOptions extended = options;
  if (extended.transformations.empty()) extended.scope = TransformationScope::Extended;
  return simplify_with_domain(expression, assumptions, extended);
}

/**
 * @details Simplifica em escopo estendido com condições de domínio geradas e opções padrão.
 * @param expression Expressão simplificada.
 * @param assumptions Hipóteses declaradas.
 * @return Resultado de full_simplify_with_domain(expression, assumptions, SimplifyOptions{}).
 */
GuardedExpression full_simplify_with_domain(const Expression& expression,
                                            const Assumptions& assumptions) {
  return full_simplify_with_domain(expression, assumptions, SimplifyOptions{});
}

/**
 * @details Simplifica uma expressão em escopo estendido com opções explícitas.
 * @param expression Expressão simplificada.
 * @param assumptions Hipóteses da simplificação.
 * @param options Critério, transformações e limites.
 * @return Forma simplificada em escopo estendido quando não há lista própria de transformações.
 */
Expression full_simplify(const Expression& expression, const Assumptions& assumptions,
                         const SimplifyOptions& options) {
  SimplifyOptions extended = options;
  // Escopo Extended só se o usuario nao trouxe lista propria (mesma criterio, mais buscas).
  if (extended.transformations.empty()) extended.scope = TransformationScope::Extended;
  return simplify_recursive(expression, assumptions, extended, 0);
}

/**
 * @details Simplifica uma expressão em escopo estendido sob hipóteses.
 * @param expression Expressão simplificada.
 * @param assumptions Hipóteses da simplificação.
 * @return Resultado de full_simplify(expression, assumptions, SimplifyOptions{}).
 */
Expression full_simplify(const Expression& expression, const Assumptions& assumptions) {
  return full_simplify(expression, assumptions, SimplifyOptions{});
}

/**
 * @details Simplifica uma expressão em escopo estendido com hipóteses e opções padrão.
 * @param expression Expressão simplificada.
 * @return Resultado de full_simplify(expression, Assumptions{}, SimplifyOptions{}).
 */
Expression full_simplify(const Expression& expression) {
  return full_simplify(expression, Assumptions{}, SimplifyOptions{});
}

/**
 * @details Aplica avaliação condicional sob hipóteses declaradas.
 * @param expression Expressão refinada.
 * @param assumptions Hipóteses das regras.
 * @return Forma refinada; sem hipóteses que cubram a forma tende à identidade.
 * @note Expressão nula entra e sai nula.
 */
Expression refine(const Expression& expression, const Assumptions& assumptions) {
  if (expression.is_null()) return expression;
  const Expression rewritten = rewrite_with_hypotheses(expression, assumptions);
  std::vector<Expression> forms{expression};
  // Sob hipoteses que cobrem os denominadores, o cancelamento tambem e permitido aqui.
  if (guards_covered(expression, assumptions)) {
    const auto cancelled = cancel(expression);
    if (cancelled != expression) forms.push_back(cancelled);
  }
  const SimplifyOptions options;
  const Expression chosen =
      choose_best(expression, options.cost, ordered_candidates(options, std::move(forms)));
  // [ABSTRACT-S2F P4] Transformação SANSIONADA pela hypothesis vence em empate de custo
  // exato (f(-x) vs -f(x) têm o mesmo multiset de nós; o seletor compartilhado prefere
  // a origem em empate por contrato). Só adotamos quando NÃO é mais cara — local, sem
  // tocar o chooser global; estritamente mais barata já venceria sozinha.
  if (rewritten != expression && rewritten != chosen) {
    const long long new_cost = evaluate_cost(options.cost, rewritten);
    const long long keep_cost = safe_cost(options.cost, chosen);
    if (new_cost >= 0 && (keep_cost < 0 || new_cost <= keep_cost)) return rewritten;
  }
  return chosen;
}

/**
 * @details Refina com condições de domínio geradas sob hipóteses declaradas.
 * @param expression Expressão refinada.
 * @param assumptions Hipóteses declaradas.
 * @return GuardedExpression com a forma refinada e as condições Nonzero geradas; entrada nula devolve GuardedExpression default.
 */
GuardedExpression refine_with_domain(const Expression& expression, const Assumptions& assumptions) {
  if (expression.is_null()) return GuardedExpression{};   // malformado: ausencia
  const Assumptions generated = generate_denominator_conditions(expression, assumptions);
  return guard_result(refine(expression, generated), generated);
}

/**
 * @details Detecta contradição even e odd declaradas para o mesmo sujeito.
 * @param assumptions Hipóteses inspecionadas.
 * @return Motivo "parity_conflict_even_odd" quando há sujeito com even e odd; nullopt caso contrário.
 */
std::optional<FailureDetail> parity_contradiction(const Assumptions& assumptions) {
  for (const Assumption& item : assumptions.items()) {
    if (item.kind != PredicateKind::Even || item.subject.is_null()) continue;
    if (assumptions.has_odd(item.subject)) return FailureDetail::ParityConflictEvenOdd;
  }
  return std::nullopt;
}

/**
 * @details Relata a simplificação com canal estruturado de recusa.
 * @param expression Expressão simplificada.
 * @param assumptions Hipóteses da simplificação.
 * @param options Critério, transformações e limites.
 * @return FrontierReport com a forma idêntica à API pura em sucesso; InvalidArgument para entrada nula ou contradição de paridade e ResourceLimit "candidate_search_truncated" ao cortar.
 */
FrontierReport simplify_report(const Expression& expression, const Assumptions& assumptions,
                               const SimplifyOptions& options) {
  if (expression.is_null())
    return FrontierReport{Expression(), FailureKind::InvalidArgument, FailureDetail::NullExpression};
  if (const auto conflict = parity_contradiction(assumptions))
    return FrontierReport{expression, FailureKind::InvalidArgument, *conflict};
  // Mesma recursão da face pura: o canal report não pode divergir da face.
  const Expression simplified = simplify_recursive(expression, assumptions, options, 0);
  if (!simplified.is_null())
    return FrontierReport{simplified, FailureKind::None, FailureDetail::None};
  // REVIEW(contract)[LIKELY]: simplify_report: when simplify_recursive returns null but the top-level build_candidates is not truncated, this returns choose_best instead; expected mirror the pure face (null/ResourceLimit) rather than diverge.
  const CandidateSearch search = build_candidates(expression, assumptions, options);
  if (search.truncated)
    return FrontierReport{expression, FailureKind::ResourceLimit, FailureDetail::CandidateSearchTruncated};
  return FrontierReport{choose_best(search.origin, options.cost, search.forms),
                        FailureKind::None, FailureDetail::None};
}

/**
 * @details Relata a simplificação em escopo estendido com canal estruturado de recusa.
 * @param expression Expressão simplificada.
 * @param assumptions Hipóteses da simplificação.
 * @return FrontierReport de simplify_report em escopo estendido.
 */
FrontierReport full_simplify_report(const Expression& expression,
                                    const Assumptions& assumptions) {
  SimplifyOptions extended;
  // Mesmo criterio do par antigo: escopo Extended só sem lista propria de transformações.
  extended.scope = TransformationScope::Extended;
  return simplify_report(expression, assumptions, extended);
}

}  // namespace symmath
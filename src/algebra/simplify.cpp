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
#include "symmath/core/equivalence.hpp"
#include "internal/ast_args.hpp"
#include "internal/nonzero_canon.hpp"   // detail::nonzero_item (versão única)
#include "algebra/simplify_detail.hpp"
#include "internal/node_build.hpp"
#include "internal/trig_identities.hpp"
#include "internal/trace.hpp"
#include "internal/small_sort.hpp"

namespace symmath {

namespace {

using algebra_detail::collect_atoms;
using algebra_detail::collect_denominators;
using algebra_detail::render_poly;

constexpr std::size_t kWorkBudget = 4096;

// --- Transformacoes predefinidas (cada uma uma funcao pura) ------------------------

// [ROM-PAS-2] Cada transformacao predefinida passa a ser uma funcao livre com assinatura
// (expressao, contexto-opaco). Sem captura e necessario: o contexto existe para consumidores
// que precisam de estado, nao para o preset.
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

// [A2] Potências de base/expoente racionais exatos (4^(1/2) -> 2): a dobra já existia em
// calc_detail::fold_exact (integração), mas nenhuma transformação do simplify a invocava —
// simplify/eq viam a forma bruta. Dobra só o que num_detail prova (potência perfeita).
Expression fold_rational_power_transform(const Expression& expression, void* /*context*/) {
  return calc_detail::fold_rational_powers(expression);
}

Expression expand_transform(const Expression& expression, void* /*context*/) {
  return expand(expression);
}

Expression factor_transform(const Expression& expression, void* /*context*/) {
  return factor(expression);
}

// [BUG-19/BUG-20] Candidata de forma racional canônica: normaliza via internal/poly_canon
// (canon_rational_form — ÚNICA verdade canônica num/den, com expoentes fracionários como
// átomos OPAcos e fusão de torres ((u^r)^n) só com n INTEIRO, regra já ratificada na camada).
// Efeito observável: p−p → 0 para p de expoente fracionário (cancelamento estrutural, sem
// hipótese — homomorfismo de substituição sobre átomos) e pow(pow(y,1/2),-1) → pow(y,-1/2).
// Sem custo de validade: é apenas mais uma candidata; o seletor de ComplexityFunction decide.
bool unit_denominator(const CanonRatForm& form) {
  return form.den.size() == 1 && form.den.begin()->first.empty() &&
         form.den.begin()->second.is_one();
}

// Símbolo livre na subárvore (espelho do critério DEC-09 da camada polinomial).
// pow(u, 0) com símbolo livre em u: zero indeterminado quando u pode ser 0 (DEC-09/EQU-002).
bool contains_undetermined_zero_power(const Expression& expression,
                                      const Assumptions& assumptions) {
  if (expression.is_null()) return false;
  if (expression.type() == NodeType::Pow) {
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

Expression rational_canonical_transform(const Expression& expression, void* /*context*/) {
  const auto candidate = rational_form_candidate(expression, Assumptions{});
  return candidate ? *candidate : expression;
}

Expression together_transform(const Expression& expression, void* /*context*/) {
  return together(expression);
}

// Pacote de identidades transcendentes (motor interno único): colapso piragráfico,
// valores especiais e regras incondicionais seguras. O custo de nós decide se vence.
Expression identity_transform(const Expression& expression, void* /*context*/) {
  // [LAMBERT] W(u·e^u) = u (guarda racional exata) antes do motor trig de identidades.
  if (expression.type() == NodeType::Fn && ast_arg_count(expression) == 1) {
    if (const auto folded =
            calc_detail::lambert_self_identity(expression.fn_kind(), {ast_arg_at(expression, 0)}))
      return *folded;
  }
  CanonBudget budget{kWorkBudget};
  const auto candidate = trig_id_candidate(expression, budget);
  return candidate ? *candidate : expression;
}

// --- Honestidade de dominio ---------------------------------------------------------

bool guards_covered(const Expression& expression, const Assumptions& assumptions) {
  std::vector<Expression> denominators;
  collect_denominators(expression, denominators);
  for (const Expression& denominator : denominators)
    if (!assumptions.has_nonzero(denominator) && !assumptions.has_positive(denominator))
      return false;
  return true;
}

// --- Regras de refine sob hipoteses ---------------------------------------------------

bool unit_product(const Rational& left, const Rational& right) {
  return canon_rat_mul(left, right) == Rational(1);
}

// Valor racional de um literal racional, de potencia de literal racional com
// expoente inteiro (2^(-1) -> 1/2) ou de produto de literais racionais
// (mul(1, 2^(-1)) -> 1/2, a forma que o REPL da a `1/2` digitada):
// try_rational() nao avalia essas formas — sem isto as regras de radical
// ficavam cegas a qualquer 1/n digitada no REPL.
std::optional<Rational> literal_rational(const Expression& expr) {
  if (const auto value = expr.try_rational()) return value;
  if (expr.type() == NodeType::Mul) {
    Rational product(1);
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const auto part = literal_rational(ast_arg_at(expr, i));
      if (!part.has_value()) return std::nullopt;
      product = Rational(product.numerator() * part->numerator(),
                         product.denominator() * part->denominator());
    }
    return product;
  }
  if (expr.type() != NodeType::Pow) return std::nullopt;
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

// sqrt(x^2) -> x somente com positive(x): sem ela o resultado correto seria |x|.
// Expoentes aceitos via literal_rational() (nao so no Rational): o REPL
// construi 1/2 como 2^(-1) (divisao vira potencia), e a regra tem de enxergar
// a forma do REPL tanto quanto a fabrica sqrt() da lib.
std::optional<Expression> power_radical_rule(const Expression& expr, const Assumptions& assumptions) {
  if (expr.type() != NodeType::Pow || ast_arg_count(expr) != 2 ||
      ast_arg_at(expr, 0).type() != NodeType::Pow)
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

// [ROAD-001] sqrt(x·x) -> x sob positive(x): a forma PRODUTO do mesmo quadrado perfeito.
// Mesma disciplina da forma pow: sem positive(x) o certo seria |x| — ausência honesta.
// Base com outro conteúdo (x·y, x³, coeficiente) NÃO casa: recusa nomeada pelo retorno nulo.
std::optional<Expression> product_square_rule(const Expression& expr, const Assumptions& assumptions) {
  if (expr.type() != NodeType::Pow || ast_arg_count(expr) != 2 ||
      ast_arg_at(expr, 0).type() != NodeType::Mul)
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

std::optional<Expression> radical_rule(const Expression& expr, const Assumptions& assumptions) {
  if (auto hit = power_radical_rule(expr, assumptions)) return hit;
  return product_square_rule(expr, assumptions);
}

std::optional<Expression> absolute_rule(const Expression& expr, const Assumptions& assumptions) {
  if (expr.type() != NodeType::Fn || expr.fn_kind() != FnKind::Abs) return std::nullopt;
  if (ast_arg_count(expr) != 1 || !assumptions.has_positive(ast_arg_at(expr, 0)))
    return std::nullopt;
  return ast_arg_at(expr, 0);
}

// [ABSTRACT] Fatia QV2-8: paridade sob hypothesis declarada. Convenção medida do dump:
// f(-x) chega como Fn custom com argumento mul(-1,x) — o núcleo v é extraído dessa forma.
// Sem hypothesis nada acontece (D-honesto: nenhuma propriedade é presumida).
std::optional<Expression> negated_core(const Expression& u) {
  if (u.type() != NodeType::Mul || ast_arg_count(u) != 2) return std::nullopt;
  const Rational minus_one(-1);
  for (int slot = 0; slot < 2; ++slot)
    if (ast_arg_at(u, static_cast<std::size_t>(slot)).type() == NodeType::Rational &&
        ast_arg_at(u, static_cast<std::size_t>(slot)).rational_value() == minus_one)
      return ast_arg_at(u, static_cast<std::size_t>(1 - slot));
  return std::nullopt;
}

// [ABSTRACT-S2F P4] Conflito DECLARADO: even(f) E odd(f) juntos implicam f≡0 classicamente —
// dois comportamentos silenciosos são proibidos; com o par presente a regra de paridade fica
// INERTE e o canal adjunto simplify_report publica a contradição NAMED.
bool parity_conflicted(const Expression& f, const Assumptions& assumptions) {
  return assumptions.has_even(f) && assumptions.has_odd(f);
}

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

// [ABSTRACT-S2F P4] Fold periódico: f(x+T) → f(x) quando T é EXATAMENTE o período declarado
// (structural em qualquer ordem de operandos). Múltiplos inteiros n·T exigem prova integer(n):
// permanecem AUSENTES até existir canal (nunca se fabrica); T/2 não muda (nenhuma regra).
bool periodic_declared_for(const Assumption& item, const Expression& f) {
  // Fábrica garante subject Fn-custom; match por identidade (declaração abstrata × uso aplicado).
  return item.kind == PredicateKind::Periodic && is_custom_function(item.subject) &&
         is_custom_function(f) && custom_function_name(item.subject) == custom_function_name(f);
}

std::optional<Expression> periodic_fold_rule(const Expression& expr, const Assumptions& assumptions) {
  if (!is_custom_function(expr)) return std::nullopt;
  if (ast_arg_count(expr) != 1 || ast_arg_at(expr, 0).type() != NodeType::Add) return std::nullopt;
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

std::optional<Expression> hypothesis_rule(const Expression& expr, const Assumptions& assumptions) {
  if (auto hit = radical_rule(expr, assumptions)) return hit;
  if (auto hit = absolute_rule(expr, assumptions)) return hit;
  if (auto hit = parity_rule(expr, assumptions)) return hit;   // [ABSTRACT] QV2-8
  if (auto hit = periodic_fold_rule(expr, assumptions)) return hit;   // [ABSTRACT-S2F] f(x+T)=f(x)
  // Regras condicionais do motor de identidades (log sob positive, inversas acotadas...).
  CanonBudget budget{kWorkBudget};
  return trig_id_node_rule(expr, assumptions, budget);
}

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
  return changed ? rebuild(expr.type(), rewritten) : expr;
}

// --- Geracao e ordenacao de candidatas ---------------------------------------------------

long long safe_cost(const ComplexityFunction& cost, const Expression& expr) {
  const long long value = evaluate_cost(cost, expr);
  return value < 0 ? -1 : value;
}

// --- Canal de tracing (toggle de build; custo zero fora dele — ver docs/trace_design.md).
// Os helpers calculam custos INTERNAMENTE para que os argumentos do call site não custem
// nada no caminho shipped (avaliar safe_cost em args seria O(n) por chamada).
#if defined(SYMMATH_TRACE) && SYMMATH_TRACE
void trace_candidate(const ComplexityFunction& cost, long long index,
                     const Expression& base, const Expression& candidate) {
  TRACE_STEP("simplify/candidate", base, candidate,
             "transformacao#" + std::to_string(index) + ": custo " +
                 std::to_string(evaluate_cost(cost, base)) + " -> " +
                 std::to_string(evaluate_cost(cost, candidate)));
}

void trace_cancel_candidate(const Expression& base, const Expression& cancelled) {
  TRACE_STEP("simplify/cancel", base, cancelled, "candidata de cancelamento gerada");
}

void trace_skipped_cancel(const Expression& expr) {
  TRACE_STEP("simplify/cancel_skipped", expr, Expression(),
             "dominio nao coberto por hypothesis: cancelamento proibido (S05/D01)");
}

void trace_decision(const ComplexityFunction& cost, const Expression& input_form,
                    const Expression& result, bool kept_input) {
  TRACE_STEP("simplify/decision", input_form, result,
             std::string(kept_input ? "entrada mantida (menor custo): " : "candidata vence: ") +
                 std::to_string(safe_cost(cost, input_form)) + " -> " +
                 std::to_string(safe_cost(cost, result)));
}
#else
inline void trace_candidate(const ComplexityFunction&, long long, const Expression&,
                            const Expression&) {}
inline void trace_cancel_candidate(const Expression&, const Expression&) {}
inline void trace_skipped_cancel(const Expression&) {}
inline void trace_decision(const ComplexityFunction&, const Expression&, const Expression&,
                           bool) {}
#endif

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

void add_candidate(CandidateSearch& search, const Expression& candidate,
                   const SimplifyOptions& options) {
  if (candidate.is_null()) return;
  if (options.limits.exceeds(count_nodes(candidate))) {
    search.truncated = true;   // corte por orçamento NÃO é "nada melhor encontrado"
    return;
  }
  if (!already_listed(search.forms, candidate)) search.forms.push_back(candidate);
}

bool cost_sortable(const ComplexityFunction& cost, const Expression& form) {
  return evaluate_cost(cost, form) >= 0;
}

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

// Cache do preset: os dois escopos sao constantes do programa (mesmo conteudo/ordem do
// preset historico). A rota quente (build_candidates) liga-se a referencia estatica em vez
// de reconstruir o vector a cada chamada; a face publica por valor copia deste cache.
const std::vector<RewriteFunctor>& default_rewrite_functors_cached(TransformationScope scope) {
  static const std::vector<RewriteFunctor> automatic{{fold_rational_power_transform, nullptr},
                                                     {collect_canonical_transform, nullptr},
                                                     {expand_transform, nullptr},
                                                     {factor_transform, nullptr},
                                                     {identity_transform, nullptr},
                                                     {rational_canonical_transform, nullptr}};
  static const std::vector<RewriteFunctor> extended{{fold_rational_power_transform, nullptr},
                                                    {collect_canonical_transform, nullptr},
                                                    {expand_transform, nullptr},
                                                    {factor_transform, nullptr},
                                                    {identity_transform, nullptr},
                                                    {rational_canonical_transform, nullptr},
                                                    {together_transform, nullptr}};
  return scope == TransformationScope::Extended ? extended : automatic;
}

CandidateSearch build_candidates(const Expression& expr, const Assumptions& assumptions,
                                 const SimplifyOptions& options) {
  CandidateSearch search;
  search.origin = expr;
  if (expr.is_null()) return search;
  const std::vector<RewriteFunctor>& transformations =
      options.transformations.empty() ? default_rewrite_functors_cached(options.scope)
                                      : options.transformations;
  search.forms.emplace_back(expr);
  for (std::size_t i = 0; i < transformations.size(); ++i) {
    const auto produced = apply_rewrite(transformations[i], expr);
    if (produced != expr) {
      trace_candidate(options.cost, static_cast<long long>(i), expr, produced);
      add_candidate(search, produced, options);
    }
  }
  // [BUG-21] Candidata canônica SOB AS HYPOTESES DE ENTRADA: única rota em que fusões de
  // expoente fracionário (positive(base)) entram — a transformação preset não vê assumptions.
  if (!assumptions.empty()) {
    if (const auto hypothesized = rational_form_candidate(expr, assumptions))
      add_candidate(search, *hypothesized, options);
  }
  // Cancelamento SEM hipoteses de dominio ampliaria o validity set: proibido aqui (S05).
  if (guards_covered(expr, assumptions)) {
    const auto cancelled = cancel(expr);
    if (cancelled != expr) {
      trace_cancel_candidate(expr, cancelled);
      add_candidate(search, cancelled, options);
    }
  } else {
    trace_skipped_cancel(expr);
  }
  search.forms = ordered_candidates(options, std::move(search.forms));
  return search;
}

// Forma FECHADA em constantes: nenhuma Symbol/Fn na subárvore (folhas Rational/Constant;
// Add/Mul/Pow só de constantes contam — pi/2 é Mul(1/2, pi), não uma folha) — uma
// avaliação completa (arcsin(1) -> pi/2, exp(0*x) -> 1), não um rearranjo.
bool is_closed_constant(const Expression& expr) {
  if (expr.is_null()) return false;
  if (expr.type() == NodeType::Symbol || expr.type() == NodeType::Fn) return false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    if (!is_closed_constant(ast_arg_at(expr, i))) return false;
  return true;
}

// Menor custo vence; empate já resolvido pela ordenação; nada melhor => entrada.
// Exceção de AVALIAÇÃO: candidata fechada em constantes vence mesmo com custo maior
// (arcsin(1): 2 nós -> mul(1/2, pi): 3 nós — rejeitar por tamanho deixava o valor
// especial não dobrado, medido). Só formas totalmente avaliadas entram nesta exceção.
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

Expression choose_best(const Expression& expr, const ComplexityFunction& cost,
                       const std::vector<Expression>& sorted) {
  const Expression chosen = apply_choice(expr, cost, sorted);
  trace_decision(cost, expr, chosen, chosen == expr);
  return chosen;
}

// Mesma escolha, mas com honestidade sobre a busca: se o orçamento CORTOU candidatas, o resultado
// não convergiu — devolve ausência em vez da entrada disfarçada de resposta.
Expression choose_searched(const CandidateSearch& search, const ComplexityFunction& cost) {
  if (search.truncated || search.forms.empty()) return Expression();
  return choose_best(search.origin, cost, search.forms);
}

}  // namespace

const char* transformation_scope_name(TransformationScope scope) {
  switch (scope) {
    case TransformationScope::Automatic: return "automatic";
    case TransformationScope::Extended: return "extended";
  }
  return "?";
}

// [ROM-PAS-2] Preset na representacao leve. `default_transformations` permanece como adapter
// legado; quem usa a face nova nunca instancia std::function. Face publica por valor:
// delega ao cache interno (a copia para chamadores externos e aceitavel).
std::vector<RewriteFunctor> default_rewrite_functors(TransformationScope scope) {
  return default_rewrite_functors_cached(scope);
}

Expression apply_rewrite(const RewriteFunctor& functor, const Expression& expression) {
  if (!functor.call) return Expression();     // ausencia nomeada, nunca um palpite
  return functor.call(expression, functor.context);
}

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

std::vector<Expression> candidate_forms(const Expression& expression,
                                        const Assumptions& assumptions,
                                        const SimplifyOptions& options) {
  // API de LISTA: o corte por orçamento já é observável pelo TAMANHO (pin existente), logo a
  // lista continua devolvendo o que coube; o sinal de truncamento vale para as formas únicas.
  return build_candidates(expression, assumptions, options).forms;
}

Expression best_candidate(const Expression& expression, const Assumptions& assumptions,
                          const SimplifyOptions& options) {
  return choose_searched(build_candidates(expression, assumptions, options), options.cost);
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

Expression simplify_recursive(const Expression& expression, const Assumptions& assumptions,
                              const SimplifyOptions& options, int depth) {
  if (expression.is_null()) return expression;
  // Folha (Rational/Constant/Symbol/Extended): nenhuma transformação a melhora;
  // pular a busca de candidatas inteira é a maior economia da recursão.
  if (ast_arg_count(expression) == 0) return expression;
  if (depth >= 32) return best_candidate(expression, assumptions, options);
  std::vector<Expression> children;
  children.reserve(ast_arg_count(expression));
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
    const Expression child = ast_arg_at(expression, i);
    Expression simplified = simplify_recursive(child, assumptions, options, depth + 1);
    if (!simplified.is_null() && simplified != child) changed = true;
    children.push_back(simplified.is_null() ? child : simplified);
  }
  Expression result = changed ? Expression(rebuild_node(expression, children, "simplify"))
                              : expression;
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
  return result;
}

}  // namespace

Expression simplify(const Expression& expression, const Assumptions& assumptions,
                    const SimplifyOptions& options) {
  return simplify_recursive(expression, assumptions, options, 0);
}

Expression simplify(const Expression& expression, const Assumptions& assumptions) {
  return simplify(expression, assumptions, SimplifyOptions{});
}

Expression simplify(const Expression& expression) {
  return simplify(expression, Assumptions{}, SimplifyOptions{});
}

namespace {

// nonzero_item: versão única em internal/nonzero_canon.hpp (detail::nonzero_item).

}  // namespace

// [DEC-05 fase 1 / COR-05] Consumidor receptivo: as condicoes do Guarded entram como
// PREMISSAS (cobrindo os denominadores => cancelamento guardado permitido, S05) e saem
// repropagadas na saida, acrescidas dos denominadores que sobreviverem na forma nova.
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
  return GuardedExpression{result, conditions};
}

Expression full_simplify(const Expression& expression, const Assumptions& assumptions,
                         const SimplifyOptions& options) {
  SimplifyOptions extended = options;
  // Escopo Extended só se o usuario nao trouxe lista propria (mesma criterio, mais buscas).
  if (extended.transformations.empty()) extended.scope = TransformationScope::Extended;
  return simplify_recursive(expression, assumptions, extended, 0);
}

Expression full_simplify(const Expression& expression, const Assumptions& assumptions) {
  return full_simplify(expression, assumptions, SimplifyOptions{});
}

Expression full_simplify(const Expression& expression) {
  return full_simplify(expression, Assumptions{}, SimplifyOptions{});
}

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

// [DES12-F] Canal adjunto de recusa ESTRUTURADA (contrato DES-12 §5). Em sucesso, a forma é
// IDÊNTICA à da API pura (mesmo build_candidates/choose_best — delegacao por construcao); o que
// muda é o sinal: corte por ResourceLimits (hoje ausência mudo via COR-02 choose_searched) sai
// NAMED como ResourceLimit e a entrada nula como InvalidArgument. A identidade legítima classe-L
// permanece None: "procurei e nada mudou" não é erro.
// [ABSTRACT-S2F P4] Contradição DECLARADA, nunca dois comportamentos silenciosos: even(f)+odd(f)
// implicam f≡0 classicamente — o canal adjunto publica InvalidArgument NAMED (parity_rule fica
// inerte na API pura; a report-aqui diz POR QUÊ nada aconteceu).
std::optional<const char*> parity_contradiction(const Assumptions& assumptions) {
  for (const Assumption& item : assumptions.items()) {
    if (item.kind != PredicateKind::Even || item.subject.is_null()) continue;
    if (assumptions.has_odd(item.subject)) return "parity_conflict_even_odd";
  }
  return std::nullopt;
}

FrontierReport simplify_report(const Expression& expression, const Assumptions& assumptions,
                               const SimplifyOptions& options) {
  if (expression.is_null())
    return FrontierReport{Expression(), FailureKind::InvalidArgument, "null_expression"};
  if (const auto conflict = parity_contradiction(assumptions))
    return FrontierReport{expression, FailureKind::InvalidArgument, *conflict};
  // Mesma recursão da face pura: o canal report não pode divergir da face.
  const Expression simplified = simplify_recursive(expression, assumptions, options, 0);
  if (!simplified.is_null())
    return FrontierReport{simplified, FailureKind::None, nullptr};
  const CandidateSearch search = build_candidates(expression, assumptions, options);
  if (search.truncated)
    return FrontierReport{expression, FailureKind::ResourceLimit, "candidate_search_truncated"};
  return FrontierReport{choose_best(search.origin, options.cost, search.forms),
                        FailureKind::None, nullptr};
}

FrontierReport full_simplify_report(const Expression& expression,
                                    const Assumptions& assumptions) {
  SimplifyOptions extended;
  // Mesmo criterio do par antigo: escopo Extended só sem lista propria de transformações.
  extended.scope = TransformationScope::Extended;
  return simplify_report(expression, assumptions, extended);
}

}  // namespace symmath
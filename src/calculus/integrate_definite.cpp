// integrate_definite.cpp — faces definidas e iteradas de integracao (extraidas de
// integrate.cpp): integrate_definite, integrate_iterated e seus helpers. A primitiva
// verificada vem de verified_primitive_outcome() (integrate_internal.hpp).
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

namespace symmath {

// Aliases de calc_detail que a seção B usava via bloco anônimo de integrate.cpp.
using calc_detail::AffineShape;
using calc_detail::affine_shape;
using calc_detail::confirms_antiderivative;
using calc_detail::fold_exact;
using calc_detail::free_of;
using calc_detail::proportional_scale;
using calc_detail::scale_by;
using solver_detail::DensePoly;  // alias que vivia no bloco anônimo de integrate.cpp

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
// Prólogo comum dos teoremas definidos de dois fatores (Beta, Euler–
// Mascheroni): intervalo aceito por `range_ok` e exatamente dois fatores
// do produto dobrado exato. nullopt = fora da forma/intervalo.
std::optional<std::vector<Expression>> definite_two_factors(
    const Expression& expression, const IteratedRange& range,
    std::function<bool(const IteratedRange&)> range_ok) {
  if (!range_ok(range)) return std::nullopt;
  return canon_flatten_range(fold_exact(expression), identity_of(AlgebraicNodeType::Mul), 2, 2);
}

std::optional<IntegrationResult> beta_definite(const Expression& expression, const Expression& var,
                                               const IteratedRange& range) {
  const auto factors_opt = definite_two_factors(
      expression, range, [](const IteratedRange& r) {
        return r.lower.try_rational() == std::optional<Rational>{Rational{0}} &&
               r.upper.try_rational() == std::optional<Rational>{Rational{1}};
      });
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
  const auto factors_opt = definite_two_factors(
      expression, range, [](const IteratedRange& r) {
        return r.lower.try_rational() == std::optional<Rational>{Rational{0}} && is_extended(r.upper) &&
               extended_kind_of(r.upper) == ExtendedKind::PosInfinity;
      });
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

}  // namespace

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

namespace {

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

}  // namespace symmath

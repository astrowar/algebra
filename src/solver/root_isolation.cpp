// root_isolation.cpp — [STORM] implementação: varredura de racionais + RUFFINI + cadeia de STURM
// com bisseção dyádica sobre o cofator irracional.
//
// MATEMÁTICA (uma verdade só, tudo sobre internal/dense_rat_poly + canon_rat_*):
//   1) raízes RACIONAIS primeiro: teorema da raíz racional (p | a₀, q | aₙ, cota nomeada
//      kMaxDivisorMagnitude do dono interno) + deflação por Ruffini de cada distinta;
//   2) o cofator residual g NÃO tem raiz racional — logo nenhum ponto médio dyádico da bisseção
//      pode ser raiz de g: a hipótese f(a)·f(b) ≠ 0 do Teorema de Sturm vale em TODO nó (correção
//      do pitsuri clássico "extremo que é raiz", medido no RED deste card como contagem fantasma);
//   3) cadeia p0=g, p1=g', p_{i+1} = −rem(p_{i−1}, p_i); V(t) = variações de sinal (zeros pulados)
//      avaliadas por Horner EXATO; raízes DISTINTAS em (a,b) aberto = V(a) − V(b) (Sturm);
//   4) cota de CAUCH B = 1 + max|c_i/c_n| confine as raízes de g; bisseção: contagem 0 poda,
//      1 isola (intervalo aberto), ≥2 divide no médio ∈ Q exato.
//
// HONESTIDADE DE RECURSO: tetos independentes (passos, bits dos coeficientes, unidades de
// avaliação, cota de divisores) estouram em recusa NOMEADA sturm_over_budget (ResourceLimit) —
// nunca truncamento silencioso nem aproximação. Determinismo total: sem relógio, sem heap-order.
#include "symmath/algebra/polynomial.hpp"  // degree() triestado (família antes da normalização)
#include "symmath/solver/root_isolation.hpp"

#include <algorithm>
#include <utility>
#include <vector>

#include "internal/atom_intern.hpp"     // AtomId da variável (chave do CanonPoly)
#include "internal/dense_rat_poly.hpp"  // Horner/divisão/scan/Ruffini densos EXATOS (dono único)
#include "internal/poly_canon.hpp"      // canon_polynomial/canon_rat_* (aritmética canônica única)
#include "internal/unreachable.hpp"     // fail-loud portátil dos invariantes deste módulo

namespace symmath {

const char* root_isolation_refusal_name(RootIsolationRefusal refusal) {
  switch (refusal) {
    case RootIsolationRefusal::None: return "none";
    case RootIsolationRefusal::NotAPolynomial: return "not_a_polynomial";
    case RootIsolationRefusal::ZeroPolynomial: return "zero_polynomial";
    case RootIsolationRefusal::SturmOverBudget: return "sturm_over_budget";
  }
  return "?";
}

namespace {

using densepoly::Dense;

/**
 * @details Indica se todos os coeficientes de um polinômio denso racionais estão dentro do teto de bits de numerador e denominador.
 * @param poly polinômio a verificar
 * @param bits teto de bits por numerador e denominador
 * @return true somente quando nenhum coeficiente excede o teto.
 */
bool poly_within_bits(const Dense& poly, int bits) {
  for (const Rational& coeff : poly) {
    if (coeff.numerator().bit_length() > bits || coeff.denominator().bit_length() > bits)
      return false;
  }
  return true;
}

/**
 * @details Nega todos os coeficientes de um polinômio denso.
 * @param poly polinômio a negar
 * @return polinômio com todos os coeficientes negados.
 */
Dense negated(Dense poly) {
  for (Rational& coeff : poly) coeff = canon_rat_neg(coeff);
  return poly;
}

/**
 * @details Monta um resultado de isolamento recusado, com causa, falha tipada e avaliações consumidas.
 * @param reason causa nomeada da recusa
 * @param kind falha tipada associada
 * @param evals unidades de avaliação consumidas
 * @return resultado sem raízes e sem completude.
 */
RootIsolationResult refused(RootIsolationRefusal reason, FailureKind kind, std::size_t evals) {
  RootIsolationResult result;
  result.refusal = reason;
  result.failure = kind;
  result.evaluations = evals;
  return result;
}

// Nó da bisseção: subproblema (intervalo ABERTO, profundidade). Pilha explícita — a profundidade
// É dado controlado pelo teto, não chamada de sistema.
struct SturmNode {
  Rational lo;
  Rational hi;
  long long depth = 0;
};

class Isolator {
 public:
  /**
   * @details Constrói um isolador de raízes para um polinômio denso, guardando seus coeficientes e os tetos de opções.
   * @param poly_in polinômio cujas raízes reais serão isoladas
   * @param options_in tetos de bisseção, bits de coeficiente e avaliações
   */
  Isolator(const Dense& poly_in, const RootIsolationOptions& options_in)
      : poly(poly_in), options(options_in) {}

  /**
   * @details Isola as raízes reais distintas do polinômio guardado: primeiro as raízes racionais por varredura completa com deflação, depois as irracionais do cofator por cadeia de Sturm e bisseção, fundindo tudo em ordem crescente.
   * @return raízes distintas com completude provada quando o orçamento fecha; recusa nomeada quando varredura, cota de Cauchy, profundidade ou avaliações estouram.
   */
  RootIsolationResult run() {
    // --- Fase 1: raízes RACIONAIS saem PRIMERO (varredura completa de divisores, cota nomeada ---
    // internal). Cada distinta é DEFLADA por Ruffini: o cofator residual NÃO carrega raiz racional.
    Dense copy = poly;
    const densepoly::RootScanResult scan = densepoly::scan_rational_roots(std::move(copy));
    if (scan.aborted) {
      // Divisores além da cota: a varredura certificadora NÃO fechou => recusa NOMEADA — o método
      // depende dela para garantir extremos-livres na bisseção; jamais bisseção "no escuro".
      return refused(RootIsolationRefusal::SturmOverBudget, FailureKind::ResourceLimit, evals);
    }
    Dense residual = poly;
    std::vector<Rational> rational_roots;   // distintas, ordem canônica crescente da varredura
    for (const auto& entry : scan.roots) {
      bool duplicate = false;
      for (const Rational& prior : rational_roots)
        if (prior == entry.first) duplicate = true;
      if (duplicate) continue;              // multiplicidade > 1: defla UMA vez (raiz distinta)
      rational_roots.push_back(entry.first);
      residual = densepoly::ruffini_deflate(residual, entry.first);
      densepoly::trim_high(residual);
    }

    // --- Fase 2: raízes IRRACIONAIS do cofator via Sturm+bisseção (extremos nunca-raiz por -------
    // construção: todo extremo dos nós é racional e g não tem raiz racional).
    densepoly::trim_high(residual);
    std::vector<IsolatedRealRoot> irrational_leaves;
    if (residual.size() >= 2u) {
      target = &residual;
      const auto bound = densepoly::cauchy_bound(*target);   // [R7] dona única da cota
      if (!bound) return refused(RootIsolationRefusal::SturmOverBudget, FailureKind::ResourceLimit, evals);
      Rational lower = canon_rat_neg(*bound);
      Rational upper = *bound;
      std::vector<SturmNode> stack;
      stack.push_back({lower, upper, 0});
      while (!stack.empty()) {
        const SturmNode node = stack.back();
        stack.pop_back();
        if (node.depth > options.max_bisection_steps)
          return refused(RootIsolationRefusal::SturmOverBudget, FailureKind::ResourceLimit, evals);
        const std::optional<std::size_t> count = count_checked(node.lo, node.hi);
        if (!count || budget_exhausted)
          return refused(RootIsolationRefusal::SturmOverBudget, FailureKind::ResourceLimit, evals);
        if (*count == 0u) continue;               // ramo sem raiz: poda certificada por Sturm
        if (*count == 1u) {                       // folha isolada: UMA raiz distinta no interior
          const std::optional<RationalInterval> interval = RationalInterval::build(node.lo, node.hi);
          if (!interval) internal::unreachable_named("root_isolation: localizacao mal-ordenada");
          IsolatedRealRoot leaf;
          leaf.interval = *interval;
          leaf.point_exact = false;               // raiz do cofator é IRRACIONAL por construção
          irrational_leaves.push_back(std::move(leaf));
          continue;
        }
        // >= 2 raízes: divide no ponto médio EXATO em Q (nunca raiz de g — ver cabeçalho).
        const Rational mid = half_of(canon_rat_add(node.lo, node.hi));
        stack.push_back({node.lo, mid, node.depth + 1});
        stack.push_back({mid, node.hi, node.depth + 1});
      }
      target = nullptr;
    }

    // --- Fusão ordenada: singletons racionais exatos + abertos irracionais, Crescente. -----------
    RootIsolationResult result;
    for (const Rational& r : rational_roots) {
      const std::optional<RationalInterval> point = RationalInterval::build(r, r);
      if (!point) internal::unreachable_named("root_isolation: singleton mal-formado");
      IsolatedRealRoot leaf;
      leaf.interval = *point;
      leaf.point_exact = true;
      result.roots.push_back(std::move(leaf));
    }
    for (IsolatedRealRoot& leaf : irrational_leaves) result.roots.push_back(std::move(leaf));
    std::sort(result.roots.begin(), result.roots.end(),
              [](const IsolatedRealRoot& a, const IsolatedRealRoot& b) {
                if (a.interval.lower() != b.interval.lower())
                  return a.interval.lower() < b.interval.lower();
                // Empate impossível MATEMATICAMENTE (localizações disjuntas); desempate apenas
                // determinístico: singleton antes do aberto que o tem à esquerda.
                return !a.point_exact && b.point_exact;
              });
    // Completude POR CONSTRUÇÃO: racionais exhaustivos pela varredura + toda massa do cofator
    // particionada até folhas de contagem 1 dentro da cota de Cauchy.
    result.complete = true;
    result.evaluations = evals;
    return result;
  }

 private:
  const Dense& poly;
  const RootIsolationOptions& options;
  const Dense* target = nullptr;      // cofator sob isolamento (fase 2)
  std::vector<Dense> chain;           // cadeia de Sturm construída sob demanda
  std::size_t evals = 0;
  bool chain_ready = false;

  /**
   * @details Divide um racional por 2 por aritmética canônica, com fallback defensivo ao próprio valor.
   * @param value racional a dividir por 2
   * @return metade do valor.
   */
  Rational half_of(const Rational& value) {
    const std::optional<Rational> half = canon_rat_div(value, Rational(2LL));
    return half.value_or(value);   // divisor 2 nunca é zero: fallback apenas defensivo
  }

  /**
   * @details Conta as variações de sinal da cadeia de Sturm de Sturm num ponto racional, pulando avaliações zero e registrando avaliações consumidas.
   * @param point ponto racional de avaliação
   * @return número de variações de sinal da cadeia no ponto.
   */
  std::size_t variations_at(const Rational& point) {
    ensure_chain();
    int last_sign = 0;
    std::size_t variations = 0;
    for (const Dense& member : chain) {
      ++evals;
      const int sign = densepoly::horner(member, point).sign();
      if (sign == 0) continue;   // zeros são PULADOS na contagem de variações (norma de Sturm)
      if (last_sign != 0 && sign != last_sign) ++variations;
      last_sign = sign;
    }
    return variations;
  }

  /**
   * @details Conta as raízes distintas do alvo no intervalo aberto (lo, hi) pela diferença de variações de sinal da cadeia de Sturm nos extremos.
   * @param lo extremo inferior aberto
   * @param hi extremo superior aberto
   * @return contagem de raízes distintas, ou nullopt quando o teto de avaliações foi queimado.
   */
  std::optional<std::size_t> count_checked(const Rational& lo, const Rational& hi) {
    if (evals > options.max_sturm_evaluations) return std::nullopt;
    const std::size_t at_lo = variations_at(lo);
    const std::size_t at_hi = variations_at(hi);
    return at_lo >= at_hi ? at_lo - at_hi : 0u;   // V(a)-V(b) nunca negativa (monotonicidade)
  }

  /**
   * @details Constrói a cadeia de Sturm do alvo uma única vez, por divisão polinomial sucessiva com remainders negados, sinalizando estouro de bits como ausência por orçamento.
   */
  void ensure_chain() {
    if (chain_ready) return;
    chain_ready = true;
    const Dense& g = *target;
    Dense derivative(g.size(), Rational(0LL));
    for (std::size_t k = 1; k < g.size(); ++k)
      derivative[k - 1] = canon_rat_mul(g[k], Rational(static_cast<long long>(k)));
    chain.push_back(g);
    chain.push_back(std::move(derivative));
    const std::size_t chain_cap = 4u * g.size() + 16u;   // parede contra ciclo patológico
    while (chain.size() < chain_cap) {
      Dense previous = chain[chain.size() - 2u];
      const Dense& current = chain.back();
      densepoly::trim_high(previous);
      Dense remainder;
      if (previous.size() >= current.size()) {
        const std::optional<densepoly::DivWithRemainder> division =
            densepoly::poly_div(previous, current);
        if (!division) break;   // current tem líder ≠ 0 (trim): divisão sempre definida aqui
        remainder = division->remainder;
      } else {
        remainder = previous;   // deg(a) < deg(b): quociente 0, resto é o próprio a
      }
      densepoly::trim_high(remainder);
      if (remainder.empty()) break;   // fim da cadeia: último termo ficou na lista
      remainder = negated(std::move(remainder));   // recursão canônica p_{i+1} = −rem(p_{i−1}, p_i)
      if (!poly_within_bits(remainder, options.max_coefficient_bits)) {
        chain.clear();
        chain_ready = false;         // estado inválido: o laço publica recusa nomeada
        budget_exhausted = true;
        break;
      }
      chain.push_back(std::move(remainder));
    }
  }

  bool budget_exhausted = false;
};

}  // namespace

/**
 * @details Isola as raízes reais distintas de um polinômio univariado racional: raízes racionais como singletons exatos e irracionais como intervalos racionais abertos certificados.
 * @param poly_expression polinômio a isolar
 * @param variable variável univariada
 * @param options tetos de bisseção, bits de coeficiente e avaliações
 * @return raízes em ordem crescente com completude provada; recusa nomeada para polinômio fora da família, nulo ou orçamento estourado.
 */
RootIsolationResult isolate_real_roots(const Expression& poly_expression,
                                       const Expression& variable,
                                       const RootIsolationOptions& options) {
  // Passo 1: família PRIMEIRO pela face triestada pública (degree) — NotAPolynomial não pode se
  // misturar com esgotamento de orçamento da normalização canônica.
  const DegreeResult degree = symmath::degree(poly_expression, variable);
  if (!degree.is_polynomial)
    return refused(RootIsolationRefusal::NotAPolynomial, FailureKind::InvalidArgument, 0);
  if (degree.is_zero)
    return refused(RootIsolationRefusal::ZeroPolynomial, FailureKind::InvalidArgument, 0);

  // Passo 2: normalização canônica -> denso ascendente na variável pedida. Fora do domínio
  // univariado é ausência honesta; esgotamento de orçamento aqui também é recusa NOMEADA.
  CanonBudget budget;
  const std::optional<CanonPoly> canon = canon_polynomial(poly_expression, Assumptions(), budget);
  if (!canon) return refused(RootIsolationRefusal::SturmOverBudget, FailureKind::ResourceLimit, 0);
  const std::optional<std::string> var_key = canon_atom_key(variable, budget);
  const std::optional<AtomId> var_atom = var_key ? atom_id_of(*var_key) : std::nullopt;
  if (!var_atom) return refused(RootIsolationRefusal::NotAPolynomial, FailureKind::InvalidArgument, 0);

  std::size_t max_degree = 0;
  bool any = false;
  for (const auto& entry : *canon) {
    const MonoKey& key = entry.first;
    if (key.empty()) { any = true; continue; }
    if (key.size() != 1u || key[0].first != *var_atom)
      return refused(RootIsolationRefusal::NotAPolynomial, FailureKind::InvalidArgument, 0);
    max_degree = std::max(max_degree, static_cast<std::size_t>(key[0].second));
    any = true;
  }
  Dense coeffs(max_degree + 1u, Rational(0LL));
  for (const auto& entry : *canon) {
    const MonoKey& key = entry.first;
    const std::size_t deg = key.empty() ? 0u : static_cast<std::size_t>(key[0].second);
    coeffs[deg] = entry.second;
  }
  densepoly::trim_high(coeffs);
  if (!any || coeffs.empty())
    return refused(RootIsolationRefusal::ZeroPolynomial, FailureKind::InvalidArgument, 0);
  if (coeffs.size() == 1u) {   // constante ≠ 0: PROVADO sem raiz real
    RootIsolationResult result;
    result.complete = true;
    return result;
  }
  if (!poly_within_bits(coeffs, options.max_coefficient_bits))
    return refused(RootIsolationRefusal::SturmOverBudget, FailureKind::ResourceLimit, 0);

  Isolator isolator(coeffs, options);
  RootIsolationResult result = isolator.run();
  return result;
}

}  // namespace symmath
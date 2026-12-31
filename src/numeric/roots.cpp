// Raízes por método numérico — implementações da FASE 5b. Ver include/symmath/numeric/roots.hpp.
//
// Caminho com PROVA: bisseção racional sobre bordas de sinal trocado (Bolzano: mudança de sinal +
// continuidade pressuposta e documentada dá cota RIGOROSA = meia-largura do intervalo final). Os
// demais caminhos são Unknown por construção: Newton devolve a testemunha com o último passo a
// título informativo e BoundKind::Unknown — sem cota posterior justificada não há Rigorous alegável
// (D10/D29). Zero EXATO encontrado em qualquer caminho é verificável por substituição direta e sai
// como cota zero Rigorous.
//
// RAÍZES MÚLTIPLAS (deflation): um toque (x-1)² NÃO troca sinal e some da varredura. Antes de
// amostrar, g = gcd(f, f′) (módulo algebra-poly-core, chamado sem edição) é calculado; se g é não
// trivial, a bisseção/varredura rodam sobre f/g (uma cópia por raiz múltipla vira simples com troca
// de sinal visível). A multiplicidade reportada vem de divisão sintética exata no polinômio ORIGINAL;
// completude vale quando Σ multiplicidades == grau. Limites honestos: witness aproximado (erro != 0)
// conta como simples — se a deflation falhou em expor todas as cópias, a soma fica < grau e a
// completude NÃO é alegada (nunca mágica).
//
// SISTEMAS (n_roots_system): redução a univariado coordenado — cada equação é lida na SUA variável
// (univariate_view exige monômio unitário), resolvida por n_roots interno e combinada por produto
// cartesiano com teto explícito. Completude só quando TODAS as coordenadas provaram distintas==grau
// e o produto coube no teto. Sistemas acoplados genuinely multivariados seguem fora (ausência tipada).
#include "symmath/numeric/roots.hpp"
#include "symmath/core/machine_precision.hpp"   // teto de dígitos derivado da config única

#include <utility>
#include <vector>

#include "internal/poly_canon.hpp"
#include "internal/rat_detail.hpp"
#include "internal/trace.hpp"
#include "num_detail.hpp"
#include "internal/gauss_rat.hpp"    // gauss_of: literais em Q(i) (re+im·I)
#include "internal/sqrt_detail.hpp"   // [D6-move] exact_sqrt migrated to shared internal code (called, not edited)
#include "internal/dense_rat_poly.hpp"   // [R7] densepoly::cauchy_bound (dona única da cota)
#include "symmath/algebra/expand.hpp"        // expand: forma expandida de (x-a)^2 em Q(i)
#include "symmath/algebra/polynomial.hpp"   // polynomial_gcd/polynomial_quotient (chamados, não editados)
#include "symmath/calculus/differentiate.hpp"
#include "symmath/core/assumptions.hpp"
#include "symmath/core/gaussian_value.hpp"   // [P1-b] reticulado Q(i): dona única da aritmética do par

namespace symmath {

namespace {

using num_detail::eval_exact;
using num_detail::equation_as_function;
using num_detail::free_symbol_ids;

// rat_abs: versão única em internal/rat_detail.hpp (detail::rat_abs).

/**
 * @details Monta uma testemunha real com parte imaginária exata zero.
 * @return ComplexApproximation com parte real no tipo de cota dado.
 */
ComplexApproximation real_witness(const Rational& value, const Rational& error, BoundKind kind) {
  const Approximation re{value, error, kind};
  const Approximation im{Rational(0), Rational(0), BoundKind::Rigorous};
  return ComplexApproximation{re, im};
}

/**
 * @details Monta um FindRootResult a partir de uma testemunha real.
 * @return FindRootResult com ponto, iterações, avaliações, status e falha.
 */
FindRootResult witness_result(const Rational& value, const Rational& error, BoundKind kind,
                              NumericStatus status, FailureKind failure, long long evaluations) {
  FindRootResult result;
  result.point.push_back(real_witness(value, error, kind));
  result.iterations = evaluations;
  result.evaluations = evaluations;
  result.status = status;
  result.failure = failure;
  return result;
}

/**
 * @details Monta um FindRootResult de ausência sem ponto.
 * @return FindRootResult vazio com status, falha e avaliações dadas.
 */
FindRootResult absent_root(FailureKind failure, NumericStatus status, long long evaluations) {
  FindRootResult result;
  result.status = status;
  result.failure = failure;
  result.evaluations = evaluations;
  return result;
}

/**
 * @details Monta um FindRootResult de ausência com motivo nomeado.
 * @return FindRootResult vazio com status, falha, avaliações e reason canônico.
 */
FindRootResult absent_named(FailureKind failure, NumericStatus status, long long evaluations,
                            FailureDetail reason) {
  FindRootResult result = absent_root(failure, status, evaluations);
  result.reason = reason;
  return result;
}

/**
 * @details Registra no canal de tracing um passo da bisseção.
 * @param on indica se o tracing está ativo.
 * @param fmid valor de f(mid) quando exato.
 * @note Compila para nada fora do build de tracing.
 */
#if defined(SYMMATH_TRACE) && SYMMATH_TRACE
void trace_bisection(bool on, const Rational& lo, const Rational& hi, const Rational& mid,
                     const std::optional<Rational>& fmid, const char* note) {
  if (!on) return;
  TRACE_STEP("numeric/bisection_step",
             list({internal::trace_expression(lo), internal::trace_expression(hi),
                   internal::trace_expression(mid)}),
             fmid ? internal::trace_expression(*fmid) : Expression(), note);
}
#else
inline void trace_bisection(bool, const Rational&, const Rational&, const Rational&,
                            const std::optional<Rational>&, const char*) {}
#endif

// Bisseção clássica com invariante f(lo)*f(hi) < 0 garantido pelo chamador. Zero exato encerra com
// cota zero (raiz EXATA). Orçamento esgotado preserva a cota (ainda é o intervalo corrente).
struct BracketWitness {
  Rational value;
  Rational error;                 // |raiz - value| <= error, PROVADO sob continuidade + sinal trocado
  long long evaluations = 0;
  bool budget_hit = false;
  long long remaining_budget = 0;  // orçamento de avaliações restante após a bisseção
};

/**
 * @details Executa bisseção racional sobre intervalo com sinal trocado.
 * @param tol tolerância de largura do intervalo.
 * @param budget orçamento de avaliações (por valor; o restante volta em remaining_budget).
 * @param traced indica se o tracing está ativo.
 * @return BracketWitness com valor, erro provado, avaliações, budget_hit e remaining_budget.
 * @note Zero exato encerra com erro zero.
 */
BracketWitness bisect(const Expression& func, const Expression& var, Rational lo, Rational hi,
                      Rational flo, const Rational& tol, long long budget, bool traced) {
  const Rational two(2);
  BracketWitness witness;
  witness.value = detail::rat_half(canon_rat_add(lo, hi));
  witness.error = detail::rat_half(detail::rat_sub(hi, lo));
  while (!(detail::rat_sub(hi, lo) <= tol) && budget > 0) {
    const Rational mid = detail::rat_half(canon_rat_add(lo, hi));
    const auto fmid = eval_exact(func, var, mid);
    --budget;
    witness.evaluations++;
    if (!fmid) { trace_bisection(traced, lo, hi, mid, std::nullopt, "nao-amostravel: para com cota atual"); witness.budget_hit = true; break; }     // não amostrável: para com a cota atual
    if (fmid->is_zero()) {
      trace_bisection(traced, lo, hi, mid, *fmid, "zero exato em mid: cotas zero Rigorous");
      // F1-fixforward ([SHC-176+177-ff], qa-s1fix): a testemunha publica a POSIÇÃO da raiz — `mid` —
      // nunca o VALOR-da-função (*fmid==0): defecto-medido-publicava-0-como-LOCAL-em-todo-bracket-que-
      //achasse-zero-exato-no-midpoint(H1:x²−1/[−2,0]→witness-0±0-Rigorous-em-vez-de−1; H6:n_roots-
      //contaminação-{0,1}-em-vez-de-{1/8,1}-com-complete-falso). Uma-palavra:`*fmid`→`mid`; o-resíduo-
      //gate-de-find_root_bracketed-CERTIFICAVA-o-defeito(capa×4-pontas-passava)| resíduo=f(0)=1≤cap=12. */
      return BracketWitness{mid, Rational(0), witness.evaluations, false, budget};
    }
    if (flo.is_negative() == fmid->is_negative()) {
      trace_bisection(traced, lo, hi, mid, *fmid, "mantem [mid,hi]: mesmo sinal em lo e mid");
      lo = mid;
      flo = *fmid;
    } else {
      trace_bisection(traced, lo, hi, mid, *fmid, "mantem [lo,mid]: sinal troca em mid");
      hi = mid;
    }
    witness.value = detail::rat_half(canon_rat_add(lo, hi));
    witness.error = detail::rat_half(detail::rat_sub(hi, lo));
  }
  witness.budget_hit = witness.budget_hit || !(detail::rat_sub(hi, lo) <= tol);
  witness.remaining_budget = budget;
  return witness;
}

/**
 * @details Lê um polinômio univariado pela camada canônica compartilhada.
 * @return Par grau e mapa expoente-coeficiente, ou std::nullopt para forma não univariada.
 */
std::optional<std::pair<long long, flat_ordered_map<long long, Rational>>>
univariate_view(const Expression& polynomial, const Expression& variable) {
  CanonBudget budget{4096};
  const auto key = canon_atom_key(variable, budget);
  if (!key) return std::nullopt;
  const auto poly = canon_polynomial(polynomial, Assumptions{}, budget);
  if (!poly) return std::nullopt;
  flat_ordered_map<long long, Rational> coeffs;
  for (const auto& entry : *poly) {
    const MonoKey& mono = entry.first;
    if (mono.empty()) { coeffs[0] = entry.second; continue; }   // termo constante
    // [ALLOC-R1] borda string<->id via tabela inversa do interner.
    if (mono.size() != 1 || atom_key_text(mono[0].first) != *key)
      return std::nullopt;   // multivariado: fora
    coeffs[static_cast<long long>(mono[0].second)] = entry.second;
  }
  if (coeffs.empty()) return std::nullopt;
  return std::make_pair(coeffs.rbegin()->first, coeffs);
}

/**
 * @details Calcula a cota de Cauchy dos coeficientes pelo núcleo denso único.
 * @return Cota racional de Cauchy, ou std::nullopt para grau ou expoente fora do teto.
 */
std::optional<Rational> cauchy_bound(long long degree, const flat_ordered_map<long long, Rational>& coeffs) {
  if (degree < 0 || degree > 4096) return std::nullopt;
  densepoly::Dense dense(static_cast<std::size_t>(degree) + 1, Rational(0LL));
  for (const auto& entry : coeffs) {
    if (entry.first < 0 || entry.first > degree) return std::nullopt;
    dense[static_cast<std::size_t>(entry.first)] = entry.second;
  }
  return densepoly::cauchy_bound(dense);
}

// ---- View polinomial para aritmética exata (deflation e multiplicidade) ----
using CoeffMap = flat_ordered_map<long long, Rational>;   // [MAP-VECTOR]

/**
 * @details Devolve o coeficiente de um expoente, ou zero quando ausente.
 * @return Coeficiente do expoente dado, ou Rational(0) quando não presente.
 */
Rational coeff_at(const CoeffMap& coeffs, long long exponent) {
  const auto found = coeffs.find(exponent);
  return found == coeffs.end() ? Rational() : found->second;
}

/**
 * @details Avalia um polinômio por Horner sobre o grau, tratando coeficientes ausentes como zero.
 * @return Valor exato do polinômio em x.
 */
Rational poly_value(const CoeffMap& coeffs, const Rational& x) {
  const long long top = coeffs.rbegin()->first;
  Rational acc = coeff_at(coeffs, top);
  for (long long k = top - 1; k >= 0; --k)
    acc = canon_rat_add(canon_rat_mul(acc, x), coeff_at(coeffs, k));
  return acc;
}

/**
 * @details Divide o polinômio por (x - r) por síntese de Ruffini.
 * @return Quociente exato, ou std::nullopt quando o resíduo não é zero.
 */
std::optional<CoeffMap> synth_divide(const CoeffMap& coeffs, const Rational& r) {
  const long long top = coeffs.rbegin()->first;
  if (top < 1) return std::nullopt;
  CoeffMap quotient;
  Rational prev;                        // q_k (q_top não existe: começa em zero)
  for (long long k = top; k >= 1; --k) {
    prev = canon_rat_add(coeff_at(coeffs, k), canon_rat_mul(r, prev));
    if (!prev.is_zero()) quotient[k - 1] = prev;
  }
  if (canon_rat_neg(canon_rat_mul(r, prev)) != coeff_at(coeffs, 0)) return std::nullopt;
  return quotient;                      // resto zero: divisão exata em Q
}

/**
 * @details Conta quantas vezes (x - r) divide o polinômio, com teto de 64 passos.
 * @return Multiplicidade da raiz exata, com mínimo 1.
 */
long long multiplicity_of(const CoeffMap& coeffs, const Rational& root) {
  CoeffMap current = coeffs;
  long long count = 0;
  // Parar por GRAU (rbegin = maior expoente), não por nº de entradas:
  // monômio x^n tem UMA entrada não-nula e o loop antigo nem rodava,
  // devolvendo mult 1 para qualquer x^n (roots(x^3) saía parcial).
  while (count < 64 && !current.empty() && current.rbegin()->first >= 1) {
    if (!poly_value(current, root).is_zero()) break;
    const auto next = synth_divide(current, root);
    if (!next) break;
    current = *next;
    ++count;
  }
  return count < 1 ? 1 : count;
}

// ===== [P1-b] Reticulado GAUSSIANO em Q(i) ================================================
// A grade REAL cega para pares complexos SEM MOTIVO declarado (gap R3 da análise §2). Este
// reticulado percorre a caixa de Cauchy nos eixos re/im com o MESMO passo 1/4 da grade real e
// avalia o polinômio EM Q(i) pela dona única da aritmética (gaussian_* sobre canon_rat_* — sem
// segunda verdade): zero-exato ⇒ testemunha Rigorous erro zero. O que fica FORA (partes não
// racionais) ganha causa tipada no chamador — ausência != palpite.

using GaussCoeffMap = flat_ordered_map<long long, GaussianValue>;   // [MAP-VECTOR]

/**
 * @details Devolve o coeficiente gaussiano de um expoente, ou zero gaussiano quando ausente.
 * @return Coeficiente gaussiano do expoente dado.
 */
GaussianValue gauss_coeff_at(const GaussCoeffMap& coeffs, long long exponent) {
  const auto found = coeffs.find(exponent);
  return found == coeffs.end() ? gaussian_value(Rational{}, Rational{}) : found->second;
}

/**
 * @details Avalia um polinômio gaussiano por Horner em Q(i).
 * @return Valor gaussiano exato no ponto.
 */
GaussianValue gauss_poly_value(const GaussCoeffMap& coeffs, const GaussianValue& point) {
  const long long top = coeffs.rbegin()->first;
  GaussianValue acc = gauss_coeff_at(coeffs, top);
  for (long long k = top - 1; k >= 0; --k)
    acc = gaussian_add(gaussian_mul(acc, point), gauss_coeff_at(coeffs, k));
  return acc;
}

/**
 * @details Avalia um polinômio de coeficientes racionais em um ponto gaussiano.
 * @return Valor gaussiano exato no ponto.
 */
GaussianValue gauss_poly_value_rational(const CoeffMap& coeffs, const GaussianValue& point) {
  GaussCoeffMap lifted;
  for (const auto& entry : coeffs) lifted[entry.first] = gaussian_value(entry.second, Rational{});
  return gauss_poly_value(lifted, point);
}

/**
 * @details Conta a multiplicidade de uma raiz gaussiana exata por síntese de Ruffini em Q(i).
 * @return Multiplicidade da raiz, com mínimo 1 e teto de 64 passos.
 */
long long multiplicity_of_gauss(const CoeffMap& coeffs, const GaussianValue& root) {
  GaussCoeffMap current;
  for (const auto& entry : coeffs)
    current[entry.first] = gaussian_value(entry.second, Rational{});
  long long count = 0;
  while (count < 64 && !current.empty() && current.rbegin()->first >= 1) {
    if (!gauss_poly_value(current, root).is_zero()) break;
    const long long top = current.rbegin()->first;
    GaussCoeffMap quotient;
    GaussianValue prev = gaussian_value(Rational{}, Rational{});
    for (long long k = top; k >= 1; --k) {
      prev = gaussian_add(gauss_coeff_at(current, k), gaussian_mul(root, prev));
      if (!prev.is_zero()) quotient[k - 1] = prev;
    }
    const GaussianValue residue = gaussian_neg(gaussian_mul(root, prev));
    if (residue != gauss_coeff_at(current, 0)) break;   // resto não-zero: para honestamente
    if (quotient.empty()) break;
    current.swap(quotient);
    ++count;
  }
  return count < 1 ? 1 : count;
}

struct GaussScanOutcome {
  std::vector<std::pair<Rational, Rational>> zeros;   // (re, im) exatos, cada ponto uma vez
  long long evaluations = 0;
  bool stopped = false;
  long long remaining_budget = 0;  // orçamento de avaliações restante após a varredura
};

/**
 * @details Varre o reticulado gaussiano de passo 1/4 dentro da caixa de Cauchy.
 * @param budget orçamento compartilhado (por valor; o restante volta em remaining_budget).
 * @return Zeros exatos encontrados, avaliações, flag de parada por orçamento e remaining_budget.
 */
GaussScanOutcome run_gauss_scan(long long degree, const CoeffMap& coeffs, const Rational& bound,
                                long long budget) {
  GaussScanOutcome outcome;
  outcome.remaining_budget = budget;
  if (degree < 3 || bound.numerator().bit_length() > 40) return outcome;   // política de run_scan
  const Rational step(1, 4);
  const long long cells = bound.numerator().to_long_long() * 8 / bound.denominator().to_long_long();
  for (long long p = -cells; p <= cells && budget > 0; ++p) {
    for (long long q = -cells; q <= cells && budget > 0; ++q) {
      const GaussianValue point =
          gaussian_value(canon_rat_mul(step, Rational(p)), canon_rat_mul(step, Rational(q)));
      const GaussianValue value = gauss_poly_value_rational(coeffs, point);
      --budget;
      outcome.evaluations++;
      if (value.is_zero())
        outcome.zeros.emplace_back(point.real_part(), point.imaginary_part());
    }
  }
  outcome.stopped = budget <= 0;
  outcome.remaining_budget = budget;
  return outcome;
}

/**
 * @details Remove o fator comum com a derivada para expor raízes múltiplas como simples.
 * @return Polinômio deflado quando o gcd é não trivial, ou o polinômio original em caso contrário.
 */
Expression multiple_root_deflation(const Expression& poly, const Expression& var) {
  const Expression derived = differentiate(poly, var);
  const Expression shared = polynomial_gcd(poly, derived);
  if (shared.is_null()) return poly;
  const auto shared_view = univariate_view(shared, var);
  if (!shared_view || shared_view->first < 1) return poly;   // gcd trivial: todas simples
  const auto deflated = polynomial_quotient(poly, shared, var);
  if (deflated.is_null()) return poly;
  const auto deflated_view = univariate_view(deflated, var);
  return deflated_view ? deflated : poly;
}

/**
 * @details Calcula as multiplicidades das raízes a partir do polinômio original.
 * @return Multiplicidades na mesma ordem das raízes de entrada.
 * @note Testemunha aproximada conta como simples; testemunha gaussiana exata usa síntese em Q(i).
 */
std::vector<long long> multiplicities_for(const std::vector<ComplexApproximation>& roots,
                                          const CoeffMap& original) {
  std::vector<long long> multiplicities;
  for (const auto& root : roots)
    // Multiplicidade real é PROVADA por substituição exata (multiplicity_of
    // só conta quando poly_value==0 e a divisão sintética fecha): o erro da
    // testemunha não é o critério — o valor racional candidato é verificado
    // diretamente. Ex.: x^3 (raiz 0) voltava parcial/mult 1 porque a
    // testemunha do scan trazia erro != 0; a verificação exata fecha 3.
    if (root.im.value.is_zero() && root.im.error.is_zero() &&
        root.im.bound == BoundKind::Rigorous) {
      multiplicities.push_back(multiplicity_of(original, root.re.value));
    } else if (!root.re.error.is_zero()) {
      multiplicities.push_back(1);   // aproximada: sem prova de multiplicidade maior
    } else {
      // [P1-b] Testemunha GAUSSIANA exata: multiplicidade por síntese de Ruffini em Q(i).
      multiplicities.push_back(
          multiplicity_of_gauss(original, gaussian_value(root.re.value, root.im.value)));
    }
  return multiplicities;
}

/**
 * @details Soma as multiplicidades registradas do resultado.
 * @return Soma das multiplicidades, ou 0 quando vazias.
 */
long long sum_multiplicities(const RootsResult& result) {
  long long total = 0;
  for (const long long multiplicity : result.multiplicities) total += multiplicity;
  return total;
}

struct ScanState {
  std::vector<ComplexApproximation> roots;
  Rational previous_value;
  Rational previous_x;
  int previous_sign = 0;
  bool have_previous = false;
  long long evaluations = 0;
  bool stopped = false;
};

struct ScanOutcome {
  std::vector<ComplexApproximation> roots;
  long long evaluations = 0;
  bool stopped = false;
  long long remaining_budget = 0;  // orçamento de avaliações restante após a varredura
};

/**
 * @details Monta uma raiz da varredura, deduplicando a mesma célula.
 * @return Testemunha quando nova, ou std::nullopt quando já presente.
 */
std::optional<ComplexApproximation> record_root(const std::vector<ComplexApproximation>& roots,
                                                const Rational& value, const Rational& error) {
  for (const auto& root : roots)
    if (root.re.value == value) return std::nullopt;     // célula vizinha do mesmo zero: deduplica
  return real_witness(value, error, BoundKind::Rigorous);
}

struct ConsumedSample {
  ScanState state;
  long long remaining_budget = 0;  // orçamento de avaliações restante após o consumo
};

/**
 * @details Consome uma amostra da grade: zero vira raiz exata e troca de sinal dispara bisseção.
 * @param budget orçamento de avaliações (por valor; o restante volta em remaining_budget).
 * @return Estado da varredura atualizado e orçamento restante.
 * @note A cadeia anterior é sempre atualizada, inclusive nos zeros.
 */
ConsumedSample consume_sample(const ScanState& input_state, const Expression& func,
                              const Expression& var, const Rational& x, const Rational& fx,
                              const Rational& tol, long long budget, bool traced) {
  ScanState state = input_state;
  const bool flip = state.have_previous && state.previous_sign != 0 && !fx.is_zero() &&
                    fx.sign() != state.previous_sign;
  if (flip && budget > 0) {
    const BracketWitness witness =
        bisect(func, var, state.previous_x, x, state.previous_value, tol, budget, traced);
    budget = witness.remaining_budget;
    state.evaluations += witness.evaluations;
    if (const auto added = record_root(state.roots, witness.value, witness.error))
      state.roots.push_back(*added);
    if (witness.budget_hit) state.stopped = true;
  }
  if (fx.is_zero()) {
    if (const auto added = record_root(state.roots, x, Rational(0)))
      state.roots.push_back(*added);
  }
  state.previous_value = fx;
  state.previous_x = x;
  state.previous_sign = fx.sign();
  state.have_previous = true;
  return ConsumedSample{std::move(state), budget};
}

/**
 * @details Varre sinais em grade racional de passo 1/4 dentro da caixa de Cauchy.
 * @param budget orçamento de avaliações (por valor; o restante volta em remaining_budget).
 * @return ScanOutcome com raízes encontradas, avaliações, flag de parada e remaining_budget.
 */
ScanOutcome run_scan(const Expression& func, const Expression& var, const Rational& bound,
                     const Rational& tol, long long budget, bool traced) {
  ScanState state;
  const Rational step(1, 4);                            // grade 1/4: pares próximos de raízes visíveis
  if (bound.numerator().bit_length() > 40) {             // caixa enorme: varredura inviável
    state.stopped = true;
    return ScanOutcome{{}, 0, true, budget};
  }
  const long long cells = bound.numerator().to_long_long() * 8 / bound.denominator().to_long_long();
  for (long long cell = -cells; cell <= cells; ++cell) {
    if (budget <= 0) { state.stopped = true; break; }
    const Rational x = canon_rat_mul(step, Rational(cell));
    const auto fx = eval_exact(func, var, x);
    --budget;
    state.evaluations++;
    if (!fx) { state.stopped = true; break; }            // forma não amostrável: para honestamente
    ConsumedSample consumed = consume_sample(state, func, var, x, *fx, tol, budget, traced);
    state = std::move(consumed.state);
    budget = consumed.remaining_budget;
  }
  return ScanOutcome{state.roots, state.evaluations, state.stopped || budget <= 0, budget};
}

/**
 * @details Calcula o par complexo conjugado de uma quadrática quando a raiz do discriminante é racional.
 * @return Par parte real e magnitude imaginária, ou std::nullopt para discriminante não negativo ou raiz irracional.
 */
std::optional<std::pair<Rational, Rational>> quadratic_complex_pair(const CoeffMap& coeffs) {
  const auto lead = coeffs.find(2);
  if (lead == coeffs.end() || lead->second.is_zero()) return std::nullopt;
  const Rational a = lead->second;
  const Rational b = coeff_at(coeffs, 1);   // ausente na forma canônica == zero
  const Rational c = coeff_at(coeffs, 0);
  const Rational disc = detail::rat_sub(canon_rat_mul(b, b),
                                canon_rat_mul(Rational(4), canon_rat_mul(a, c)));
  if (!disc.is_negative()) return std::nullopt;                     // só pares puramente complexos
  const auto square = detail::exact_sqrt(canon_rat_neg(disc));
  if (!square) return std::nullopt;                                 // √(-disc) fora de Q: ausência
  const auto denom = canon_rat_mul(a, Rational(2));
  const auto re = canon_rat_div(canon_rat_neg(b), denom);
  const auto im = canon_rat_div(*square, denom);
  if (!re || !im) return std::nullopt;
  return std::make_pair(*re, *im);
}

/**
 * @details Calcula o par complexo conjugado de uma quadrática.
 * @return Par em ordem +im, -im, ou vetor vazio quando não há par.
 */
std::vector<ComplexApproximation> quadratic_complex_roots(const CoeffMap& coeffs) {
  const auto pair = quadratic_complex_pair(coeffs);
  if (!pair) return {};
  std::vector<ComplexApproximation> roots;
  for (const Rational& sign : {Rational(1), Rational(-1)})
    roots.push_back(ComplexApproximation{
        Approximation{pair->first, Rational(0), BoundKind::Rigorous},
        Approximation{canon_rat_mul(sign, pair->second), Rational(0), BoundKind::Rigorous}});
  return roots;
}

// ===== Quadráticas com coeficientes em Q(i) (fallback quando univariate_view falha) =====
// O caminho racional acima fica intacto (bit-a-bit): só quando o polinômio tem
// coeficientes genuinamente gaussianos (ex.: 9*I) é que esta vista lê a²x²+bx+c
// com a,b,c ∈ Q(i). Bhaskara em Q(i): discriminante em Q(i); se for quadrado
// em Q(i), raízes EXATAS (erro zero, Rigorous); senão, raiz quadrada por
// intervalos racionais com cota RIGOROSA (erro > 0 pequeno, Rigorous) — nunca
// uma aproximação sem cota. Grau ≠ 2 ou coeficiente fora de Q(i): ausência.

struct GaussianQuadratic {
  GaussianValue a;
  GaussianValue b;
  GaussianValue c;
};

/**
 * @details Lê um termo (exponente ≤ 2, coeficiente em Q(i)) de um quadrático gaussiano.
 * @return Par (expoente, coeficiente), ou std::nullopt para qualquer outra forma.
 */
std::optional<std::pair<long long, GaussianValue>> parse_gaussian_term(
    const Expression& term, const Expression& variable) {
  auto to_gauss = [](const GaussRat& pair) { return gaussian_value(pair.first, pair.second); };
  auto var_exponent = [&](const Expression& factor) -> std::optional<long long> {
    if (expr_equal(factor, variable)) return 1LL;
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && factor.args().size() == 2u &&
        expr_equal(factor.args()[0], variable)) {
      const auto exp = factor.args()[1].try_rational();
      if (exp && exp->is_integer() && exp->numerator().fits_long_long()) {
        const long long value = exp->numerator().to_long_long();
        if (value >= 0 && value <= 2) return value;
      }
    }
    return std::nullopt;
  };
  if (term.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::optional<long long> exponent;
    std::optional<GaussianValue> coeff;
    std::vector<Expression> factors;
    std::vector<Expression> work{term};
    while (!work.empty()) {
      const Expression current = work.back();
      work.pop_back();
      if (current.type() == identity_of(AlgebraicNodeType::Mul))
        for (const Expression& child : current.args()) work.push_back(child);
      else
        factors.push_back(current);
    }
    for (const Expression& factor : factors) {
      if (const auto exp = var_exponent(factor)) {
        if (exponent) return std::nullopt;   // dois fatores na variável: fora
        exponent = *exp;
        continue;
      }
      const auto part = gauss_of(factor);
      if (!part) return std::nullopt;
      const GaussianValue value = to_gauss(*part);
      coeff = coeff ? gaussian_mul(*coeff, value) : value;
    }
    if (!coeff) return std::nullopt;
    return std::make_pair(exponent.value_or(0LL), *coeff);
  }
  if (const auto exp = var_exponent(term)) return std::make_pair(*exp, gaussian_value(Rational{1}, Rational{}));
  if (const auto part = gauss_of(term)) return std::make_pair(0LL, to_gauss(*part));
  return std::nullopt;
}

/**
 * @details Lê um polinômio de grau exatamente 2 com coeficientes em Q(i).
 * @return Coeficientes (a, b, c), ou std::nullopt fora do formato.
 */
std::optional<GaussianQuadratic> gaussian_quadratic_add_view(const Expression& polynomial,
                                                         const Expression& variable) {
  // Add pode vir aninhado (Add(Add(a,b),c) na borda): achata recursivamente.
  std::vector<Expression> terms;
  std::vector<Expression> work{polynomial};
  while (!work.empty()) {
    const Expression current = work.back();
    work.pop_back();
    if (current.type() == identity_of(AlgebraicNodeType::Add)) {
      for (const Expression& child : current.args()) work.push_back(child);
    } else {
      terms.push_back(current);
    }
  }
  GaussCoeffMap coeffs;
  for (const Expression& term : terms) {
    const auto parsed = parse_gaussian_term(term, variable);
    if (!parsed) return std::nullopt;
    coeffs[parsed->first] = coeffs[parsed->first].is_zero()
                                ? parsed->second
                                : gaussian_add(coeffs[parsed->first], parsed->second);
  }
  const auto a = coeffs.find(2);
  if (coeffs.size() > 3 || a == coeffs.end() || a->second.is_zero()) return std::nullopt;
  return GaussianQuadratic{a->second, gauss_coeff_at(coeffs, 1), gauss_coeff_at(coeffs, 0)};
}

/**
 * @details Raiz quadrada EXATA de um valor em Q(i), quando existe.
 * @return Raiz gaussiana, ou std::nullopt quando (p+qi)² = z não tem solução em Q(i).
 */
std::optional<GaussianValue> gaussian_sqrt_exact(const GaussianValue& z) {
  const Rational u = z.real_part();
  const Rational v = z.imaginary_part();
  const Rational norm_sq = canon_rat_add(canon_rat_mul(u, u), canon_rat_mul(v, v));
  const auto s = detail::exact_sqrt(norm_sq);
  if (!s) return std::nullopt;
  const auto p_sq = detail::exact_sqrt(canon_rat_mul(Rational{1, 2}, canon_rat_add(*s, u)));
  const auto q_sq = detail::exact_sqrt(canon_rat_mul(Rational{1, 2}, canon_rat_sub(*s, u)));
  if (!p_sq || !q_sq) return std::nullopt;
  const Rational q = v.is_zero() ? *q_sq : (v.is_negative() ? canon_rat_neg(*q_sq) : *q_sq);
  return gaussian_value(*p_sq, q);
}

/**
 * @details Maior racional m/S ≤ sqrt(r) (r ≥ 0), por raiz inteira de piso.
 * @return Piso escalado, ou std::nullopt para r negativo ou fora do teto de bits.
 */
std::optional<Rational> sqrt_floor_scaled(const Rational& r, const Integer& scale) {
  if (r.is_negative()) return std::nullopt;
  if (r.numerator().bit_length() > 1024 || r.denominator().bit_length() > 1024) return std::nullopt;
  const Integer scaled = r.numerator() * (scale * scale) / r.denominator();
  return Rational{detail::isqrt_floor(scaled), scale};
}

/**
 * @details Raiz quadrada aproximada em Q(i) com cota RIGOROSA em módulo.
 * @return Par (aproximação, cota em módulo), ou std::nullopt fora do teto de trabalho.
 * @note Fórmula p=sqrt((s+u)/2), q=sign(v)·sqrt((s-u)/2), s=sqrt(u²+v²): cada
 *       intervalo racional contém o valor exato (piso escalado e piso+1/S), logo
 *       a meia-largura é uma cota demonstrada para cada componente.
 */
std::optional<std::pair<GaussianValue, Rational>> gaussian_sqrt_interval(const GaussianValue& z) {
  const Integer scale = Integer{2}.pow(40);
  const Rational u = z.real_part();
  const Rational v = z.imaginary_part();
  const auto s_lo = sqrt_floor_scaled(canon_rat_add(canon_rat_mul(u, u), canon_rat_mul(v, v)), scale);
  if (!s_lo) return std::nullopt;
  const Rational unit{Integer{1}, scale};
  const Rational s_hi = canon_rat_add(*s_lo, unit);
  auto component_interval = [&](const Rational& lo_raw, const Rational& hi_raw) -> std::optional<std::pair<Rational, Rational>> {
    const Rational lo = lo_raw.is_negative() ? Rational{} : lo_raw;
    const auto p_lo = sqrt_floor_scaled(lo, scale);
    const auto p_hi_floor = sqrt_floor_scaled(hi_raw, scale);
    if (!p_lo || !p_hi_floor) return std::nullopt;
    return std::make_pair(*p_lo, canon_rat_add(*p_hi_floor, unit));
  };
  const Rational half{Integer{1}, Integer{2}};
  const auto p_interval = component_interval(canon_rat_mul(half, canon_rat_add(*s_lo, u)),
                                             canon_rat_mul(half, canon_rat_add(s_hi, u)));
  const auto q_interval = component_interval(canon_rat_mul(half, canon_rat_sub(*s_lo, u)),
                                             canon_rat_mul(half, canon_rat_sub(s_hi, u)));
  if (!p_interval || !q_interval) return std::nullopt;
  const Rational p_mid = canon_rat_mul(half, canon_rat_add(p_interval->first, p_interval->second));
  const Rational p_err = canon_rat_mul(half, canon_rat_sub(p_interval->second, p_interval->first));
  const Rational q_abs_mid = canon_rat_mul(half, canon_rat_add(q_interval->first, q_interval->second));
  const Rational q_err = canon_rat_mul(half, canon_rat_sub(q_interval->second, q_interval->first));
  const Rational q = v.is_negative() ? canon_rat_neg(q_abs_mid) : q_abs_mid;
  return std::make_pair(gaussian_value(p_mid, q), canon_rat_add(p_err, q_err));
}

struct GaussianQuadraticOutcome {
  std::vector<ComplexApproximation> roots;
  std::vector<long long> multiplicities;
};

/**
 * @details Resolve a²x²+bx+c=0 em Q(i) por Bhaskara, exato quando possível.
 * @return Raízes com multiplicidades, ou std::nullopt fora do teto de trabalho.
 */
std::optional<GaussianQuadraticOutcome> gaussian_quadratic_roots(const GaussianQuadratic& quad) {
  const GaussianValue four = gaussian_value(Rational{4}, Rational{});
  const GaussianValue disc = gaussian_add(
      gaussian_mul(quad.b, quad.b),
      gaussian_neg(gaussian_mul(four, gaussian_mul(quad.a, quad.c))));
  if (disc.is_zero()) {
    const auto root = gaussian_div(gaussian_neg(quad.b),
                                   gaussian_mul(quad.a, gaussian_value(Rational{2}, Rational{})));
    if (!root) return std::nullopt;
    return GaussianQuadraticOutcome{
        {ComplexApproximation{Approximation{root->real_part(), Rational{}, BoundKind::Rigorous},
                              Approximation{root->imaginary_part(), Rational{}, BoundKind::Rigorous}}},
        {2}};
  }
  std::optional<GaussianValue> sqrt_disc;
  Rational sqrt_err;
  if (const auto exact = gaussian_sqrt_exact(disc)) {
    sqrt_disc = exact;
    sqrt_err = Rational{};
  } else if (const auto interval = gaussian_sqrt_interval(disc)) {
    sqrt_disc = interval->first;
    sqrt_err = interval->second;
  } else {
    return std::nullopt;
  }
  const auto two_a = gaussian_mul(quad.a, gaussian_value(Rational{2}, Rational{}));
  const auto plus = gaussian_div(gaussian_add(gaussian_neg(quad.b), *sqrt_disc), two_a);
  const auto minus = gaussian_div(gaussian_sub(gaussian_neg(quad.b), *sqrt_disc), two_a);
  if (!plus || !minus) return std::nullopt;
  Rational bound{};
  if (!sqrt_err.is_zero()) {
    // |Δraiz| = |Δsqrt| / |2a| ≤ |Δsqrt| / (2·max(|a_re|,|a_im|)): cota em
    // módulo, portanto também cota para cada componente re/im.
    const Rational a_abs = quad.a.real_part().is_negative() ? canon_rat_neg(quad.a.real_part())
                                                            : quad.a.real_part();
    const Rational a_abs_im = quad.a.imaginary_part().is_negative() ? canon_rat_neg(quad.a.imaginary_part())
                                                                    : quad.a.imaginary_part();
    const Rational lower = a_abs > a_abs_im ? a_abs : a_abs_im;
    if (lower.is_zero()) return std::nullopt;
    const auto divided = canon_rat_div(sqrt_err, canon_rat_mul(Rational{2}, lower));
    if (!divided) return std::nullopt;
    bound = *divided;
  }
  auto witness = [&](const GaussianValue& root) {
    return ComplexApproximation{Approximation{root.real_part(), bound, BoundKind::Rigorous},
                                Approximation{root.imaginary_part(), bound, BoundKind::Rigorous}};
  };
  return GaussianQuadraticOutcome{{witness(*plus), witness(*minus)}, {1, 1}};
}

// Newton racional: iteratas exatas em Q; converge quando |passo| <= tol. O bound fica Unknown — o
// último passo é informativo, não é cota demonstrada (D10/D29). Teto de 64 iterações + guarda de
// crescimento de bits (divergência em Q explode o denominador).
enum class NewtonStep { Advance, Converged, ExactZero, Stalled };

struct NewtonState {
  Rational start;
  Rational last_step;
  long long iterations = 0;
  long long evaluations = 0;
};

struct NewtonOnceOutcome {
  NewtonStep step;
  NewtonState state;
  long long remaining_budget = 0;  // orçamento de avaliações restante após o passo
};

/**
 * @details Executa um passo de Newton racional exato.
 * @param state estado de entrada (por valor; o estado atualizado volta no resultado).
 * @param budget orçamento de avaliações (por valor; o restante volta em remaining_budget).
 * @return Passo indicando avanço, convergência, zero exato ou parada, com estado e orçamento restantes.
 */
NewtonOnceOutcome newton_once(NewtonState state, const Expression& func, const Expression& derived,
                              const Expression& var, const Rational& tol, long long budget) {
  const auto done = [&](NewtonStep step) { return NewtonOnceOutcome{step, state, budget}; };
  const auto fx = eval_exact(func, var, state.start);
  const auto dx = eval_exact(derived, var, state.start);
  state.evaluations += 2;
  budget -= 2;
  // Zero exato vale mesmo com derivada nula (raiz múltipla): fx == 0 é
  // verificado ANTES de dx, senão (x-1)² em start=1 parava como Stalled.
  if (!fx) return done(NewtonStep::Stalled);
  if (fx->is_zero()) return done(NewtonStep::ExactZero);
  if (!dx || dx->is_zero()) return done(NewtonStep::Stalled);
  const auto step = canon_rat_div(*fx, *dx);
  if (!step) return done(NewtonStep::Stalled);
  state.last_step = *step;
  state.start = detail::rat_sub(state.start, *step);
  state.iterations++;
  return done(detail::rat_abs(*step) <= tol ? NewtonStep::Converged : NewtonStep::Advance);
}

}  // namespace

RootsResult n_roots(const Expression& polynomial, const Expression& variable,
                   ClosedFormPolicy, const NumericOptions& options) {
  const auto view = univariate_view(polynomial, variable);
  if (!view) {
    // Fallback Q(i) só para quadráticas com coeficientes gaussianos: Bhaskara
    // em Q(i) (exato ou com cota Rigorous). O caminho racional acima fica intacto.
    auto quad = gaussian_quadratic_add_view(polynomial, variable);
    if (!quad) {   // forma não expandida, ex.: (x-(1+I))^2: tenta a forma expandida
      const Expression expanded = expand(polynomial);
      if (!expanded.is_null() && !expr_equal(expanded, polynomial))
        quad = gaussian_quadratic_add_view(expanded, variable);
    }
    if (quad) {
      if (const auto outcome = gaussian_quadratic_roots(*quad)) {
        RootsResult result;
        result.roots = outcome->roots;
        result.multiplicities = outcome->multiplicities;
        result.complete = sum_multiplicities(result) == 2;
        result.status = NumericStatus::Converged;
        result.failure = FailureKind::None;
        return result;
      }
      RootsResult refusal;
      refusal.reason = FailureDetail::NonGaussianRootPair;   // discriminante fora do teto de trabalho
      return refusal;
    }
    return RootsResult{};                           // não polinomial/univariado: ausência
  }
  const auto bound = cauchy_bound(view->first, view->second);
  if (!bound) return RootsResult{};
  long long budget = options.limits.max_evaluations;
  const Expression deflated_poly = multiple_root_deflation(polynomial, variable);
  const ScanOutcome scanned =
      run_scan(deflated_poly, variable, *bound,
               num_detail::decimal_unit(num_detail::effective_digits(options)), budget, options.record_trace);
  budget = scanned.remaining_budget;
  RootsResult result;
  result.roots = scanned.roots;
  if (view->first == 2) {  // D-complex-2: grau 2
    const auto extra = quadratic_complex_roots(view->second);
    result.roots.insert(result.roots.end(), extra.begin(), extra.end());
  }

  // [P1-b] Reticulado Q(i): quando a varredura REAL não fechou e o grau admite pares complexos,
  // a caixa de Cauchy é varrida nos eixos re/im com resíduo zero-exato em Q(i) (sobre o polinômio
  // DEFLADO — toques já simplificados). Orçamento compartilhado; pontos reais do reticulado que a
  // grade já viu são deduplicados (cada raiz entra UMA vez).
  const auto deflated_view = univariate_view(deflated_poly, variable);
  if (view->first >= 3 && !scanned.stopped && deflated_view && budget > 0) {
    const GaussScanOutcome gauss = run_gauss_scan(view->first, deflated_view->second, *bound, budget);
    budget = gauss.remaining_budget;
    for (const auto& zero : gauss.zeros) {
      bool ja_presente = false;
      for (const auto& raiz : result.roots)
        if (raiz.re.value == zero.first && raiz.im.value == zero.second) { ja_presente = true; break; }
      if (ja_presente) continue;
      result.roots.push_back(ComplexApproximation{
          Approximation{zero.first, Rational(0), BoundKind::Rigorous},
          Approximation{zero.second, Rational(0), BoundKind::Rigorous}});
    }
  }

  result.multiplicities = multiplicities_for(result.roots, view->second);
  result.complete = !result.roots.empty() && sum_multiplicities(result) == view->first;
  // Varredura concluída SEM nenhuma raiz (ex.: x²+2, constante 5): não é
  // convergência com testemunha — GoalNotReached distingue "scan completou,
  // sem raízes alcançáveis" de um witness publicado, e reason fica None:
  // nenhuma afirmação de par não-gaussiano é devida quando nada foi achado.
  // Com testemunhas, mas incompleto, vale a causa tipada [P1-b] abaixo.
  if (scanned.stopped) {
    result.status = NumericStatus::EvaluationLimit;
    result.failure = FailureKind::ResourceLimit;
  } else if (result.roots.empty()) {
    result.status = NumericStatus::GoalNotReached;
    result.failure = FailureKind::None;
  } else {
    result.status = NumericStatus::Converged;
    result.failure = FailureKind::None;
    if (!result.complete) result.reason = FailureDetail::NonGaussianRootPair;
  }
  return result;
}

namespace {

// Varredura coordenada de UMA equação na SUA variável (redução a univariado do sistema).
struct CoordinateSweep {
  std::vector<ComplexApproximation> witnesses;
  bool proved_complete = false;   // distintas == grau PROVADO nesta coordenada
  bool unsupported = false;       // equação fora da forma polinomial univariada amostrável
  long long remaining_budget = 0;  // orçamento de avaliações restante após a varredura
};

/**
 * @details Varre uma equação coordenada por varredura univariada com deflação.
 * @param budget orçamento compartilhado (por valor; o restante volta em remaining_budget).
 * @return CoordinateSweep com testemunhas, completude provada, flag de forma não suportada e remaining_budget.
 */
CoordinateSweep sweep_coordinate(const Expression& poly, const Expression& var,
                                 const NumericOptions& options, long long budget) {
  const auto view = univariate_view(poly, var);
  if (!view) return {{}, false, true, budget};
  const auto bound = cauchy_bound(view->first, view->second);
  if (!bound) return {{}, false, true, budget};
  const ScanOutcome scanned =
      run_scan(multiple_root_deflation(poly, var), var, *bound,
               num_detail::decimal_unit(num_detail::effective_digits(options)), budget, options.record_trace);
  CoordinateSweep coord;
  coord.witnesses = scanned.roots;
  coord.proved_complete = !scanned.roots.empty() &&
                          static_cast<long long>(scanned.roots.size()) == view->first;
  coord.remaining_budget = scanned.remaining_budget;
  return coord;
}

constexpr long long kMaxSystemPoints = 4096;

struct ProductOutcome {
  std::vector<std::vector<ComplexApproximation>> points;
  bool capped = false;
};

/**
 * @details Amplia o produto cartesiano incremental com teto explícito de pontos.
 * @param capped flag de teto de entrada (por valor; o valor atualizado volta no resultado).
 * @return Pontos ampliados e flag de teto atualizada.
 * @note Acima do teto, o chamador não alega completude.
 */
ProductOutcome extend_product(const std::vector<std::vector<ComplexApproximation>>& points,
                              const std::vector<ComplexApproximation>& coord, bool capped) {
  std::vector<std::vector<ComplexApproximation>> grown;
  for (const auto& point : points) {
    if (capped) break;
    for (const auto& witness : coord) {
      auto next = point;
      next.push_back(witness);
      grown.push_back(next);
      if (static_cast<long long>(grown.size()) >= kMaxSystemPoints) { capped = true; break; }
    }
  }
  return ProductOutcome{std::move(grown), capped};
}

}  // namespace

RootsResult n_roots_system(const std::vector<Expression>& polynomials,
                          const std::vector<Expression>& variables, const NumericOptions& options) {
  if (polynomials.empty() || polynomials.size() != variables.size()) return RootsResult{};
  if (polynomials.size() == 1)   // sistema de uma coordenada: delega ao caminho univariado completo
    return n_roots(polynomials.front(), variables.front(), ClosedFormPolicy::RootObjects, options);
  long long budget = options.limits.max_evaluations;
  std::vector<CoordinateSweep> coords;
  bool unsupported_any = false;
  for (std::size_t i = 0; i < polynomials.size(); ++i) {
    CoordinateSweep sweep = sweep_coordinate(polynomials[i], variables[i], options, budget);
    budget = sweep.remaining_budget;
    coords.push_back(std::move(sweep));
    unsupported_any = unsupported_any || coords.back().unsupported;
  }
  RootsResult result;
  bool capped = false;
  std::vector<std::vector<ComplexApproximation>> points{{}};
  for (const auto& coord : coords) {
    ProductOutcome grown_product = extend_product(points, coord.witnesses, capped);
    points = std::move(grown_product.points);
    capped = grown_product.capped;
  }
  result.points = points;
  bool all_proved = !capped && !points.empty();
  for (const auto& coord : coords) all_proved = all_proved && coord.proved_complete;
  result.complete = all_proved;
  result.status = capped || budget <= 0 ? NumericStatus::EvaluationLimit : NumericStatus::Converged;
  result.failure = unsupported_any ? FailureKind::NotSupported
                                   : (capped || budget <= 0 ? FailureKind::ResourceLimit
                                                            : FailureKind::None);
  return result;
}

namespace {

// Newton por componente de sistema DIAGONAL: iteratas exatas em Q, veredito honesto por
// componente. Cota segue Unknown exceto zero EXATO verificado (política D10/D29 do módulo).
struct ComponentNewton {
  ComplexApproximation witness;
  bool converged = false;   // convergiu (inclusive zero exato)
  bool exact = false;       // zero exato => cota zero Rigorous
  bool stalled = false;     // não amostrável/derivada nula: ausência honesta
  bool has_witness = false; // `witness` só é válida após ao menos um passo (ou zero exato)
  long long iterations = 0;
  long long evaluations = 0;
  long long remaining_budget = 0;  // orçamento de avaliações restante após a componente
};

/**
 * @details Executa Newton por componente a partir de um ponto racional.
 * @param budget orçamento de avaliações (por valor; o restante volta em remaining_budget).
 * @return ComponentNewton com testemunha, convergência, exatidão, flag de parada e remaining_budget.
 */
ComponentNewton newton_component(const Expression& func, const Expression& var, Rational start,
                                 const Rational& tol, long long budget) {
  ComponentNewton outcome;
  outcome.remaining_budget = budget;
  NewtonState state;
  state.start = start;
  const Expression derived = differentiate(func, var);
  while (budget > 0 && state.iterations < 64) {
    const NewtonOnceOutcome once = newton_once(state, func, derived, var, tol, budget);
    const NewtonStep step = once.step;
    state = once.state;
    budget = once.remaining_budget;
    outcome.remaining_budget = budget;
    if (step == NewtonStep::ExactZero) {
      outcome.witness = real_witness(state.start, Rational(0), BoundKind::Rigorous);
      outcome.exact = outcome.converged = true;
      outcome.has_witness = true;
      break;
    }
    if (step == NewtonStep::Converged) { outcome.converged = true; break; }
    if (step == NewtonStep::Stalled) { outcome.stalled = true; break; }
    if (state.start.numerator().bit_length() > 8192) break;   // divergência: Q explode, para honesto
  }
  outcome.iterations = state.iterations;
  outcome.evaluations = state.evaluations;
  // Sem passo, `last_step` é o default 0: publicar o start com erro 0
  // seria alegar exatidão sem nenhuma avaliação (ex.: max_evaluations=0).
  // Testemunha só nasce após ao menos um passo, com erro = |último passo|.
  if (!outcome.exact && !outcome.stalled && state.iterations > 0 && !state.last_step.is_zero()) {
    outcome.witness = real_witness(state.start, detail::rat_abs(state.last_step), BoundKind::Unknown);
    outcome.has_witness = true;
  }
  return outcome;
}

/**
 * @details Verifica se as equações formam um plano diagonal, uma por variável distinta.
 * @return Funções por equação quando cada equação depende só de sua variável e as variáveis
 *         são distintas; std::nullopt caso contrário.
 */
std::optional<std::vector<Expression>> diagonal_plan(
    const std::vector<Expression>& equations, const std::vector<StartPoint>& starts) {
  std::vector<Identifier> seen;
  std::vector<Expression> funcs;
  for (std::size_t i = 0; i < equations.size(); ++i) {
    const auto func = equation_as_function(equations[i]);
    // [Lote-0/§5.0] O PLANO não valida o ponto de partida: start NÃO-racional NÃO derruba a forma
    // (era aqui que a im era descartada); a recusa nomeada acontece no laço, uma por função.
    if (!func) return std::nullopt;   // forma não amostrável
    const auto ids = free_symbol_ids(*func);
    const Identifier var = starts[i].variable.symbol_identity();
    if (ids.size() != 1 || ids[0] != var) return std::nullopt;           // variável extra/diferente
    for (const Identifier& prior : seen)
      if (prior == var) return std::nullopt;             // variável reusada: equações podem conflitar
    seen.push_back(var);
    funcs.push_back(*func);
  }
  return funcs;
}

}  // namespace

FindRootResult find_root(const std::vector<Expression>& equations_or_functions,
                         const std::vector<StartPoint>& starts, const NumericOptions& options) {
  // Escopo: uma função escalar por chamada ou SISTEMA DIAGONAL (cada equação na sua variável,
  // resolvida por Newton racional independente). Transcendentes fora dos pontos notáveis não são
  // amostráveis — ausência honesta nesse caso. Equações acopladas: fora (gap declarado).
  if (equations_or_functions.empty() || starts.empty()) return FindRootResult{};
  std::vector<StartPoint> used_starts = starts;
  if (used_starts.size() != equations_or_functions.size()) {
    if (equations_or_functions.size() != 1) return FindRootResult{};   // forma desconhecida
    used_starts.resize(1);   // projeção legada: equação única usa o primeiro ponto de partida
  }
  const auto funcs_opt = diagonal_plan(equations_or_functions, used_starts);
  if (!funcs_opt) return FindRootResult{};
  const std::vector<Expression>& funcs = *funcs_opt;
  long long budget = options.limits.max_evaluations;
  const Rational tol = num_detail::decimal_unit(num_detail::effective_digits(options));
  FindRootResult result;
  bool all_converged = true;
  for (std::size_t i = 0; i < funcs.size(); ++i) {
    // [Lote-0/§5.0 docs/analise_complex_como_valor] Start NÃO-racional é RECUSA NOMEADA: o código
    // antigo fazia try_rational().value_or(Rational()) e descartava a parte imaginária EM SILÊNCIO
    // (medido evidence/cplx_route_probe.cpp R4: Newton partia de 0 como se o usuário digitara 0).
    // Ausência ≠ palpite vale também para ponto de partida; Newton em Q(i) é a fase P2b.
    const auto rational_start = used_starts[i].start.try_rational();
    if (!rational_start)
      return absent_named(FailureKind::InvalidArgument, NumericStatus::GoalNotReached,
                          result.evaluations, FailureDetail::FindRootStartNotRational);
    const ComponentNewton run =
        newton_component(funcs[i], used_starts[i].variable, *rational_start, tol, budget);
    budget = run.remaining_budget;
    if (run.stalled)
      return absent_root(FailureKind::NotSupported, NumericStatus::GoalNotReached,
                         result.evaluations + run.evaluations);
    if (!run.has_witness)   // laço nunca entrou (ex.: orçamento 0): nenhuma testemunha
      return absent_root(FailureKind::ResourceLimit, NumericStatus::EvaluationLimit,
                         result.evaluations + run.evaluations);
    all_converged = all_converged && run.converged;
    result.point.push_back(run.witness);
    result.iterations += run.iterations;
    result.evaluations += run.evaluations;
  }
  result.status = all_converged ? NumericStatus::Converged : NumericStatus::GoalNotReached;
  result.failure = FailureKind::None;
  return result;
}

FindRootResult find_root_bracketed(const Expression& function, const Expression& variable,
                                   const Rational& lower, const Rational& upper,
                                   const NumericOptions& options) {
  if (!(lower < upper))
    return absent_root(FailureKind::InvalidArgument, NumericStatus::NotConverged, 0);
  const auto flo = eval_exact(function, variable, lower);
  const auto fup = eval_exact(function, variable, upper);
  if (!flo || !fup) return absent_root(FailureKind::NotSupported, NumericStatus::NotConverged, 2);
  if (flo->is_zero() || fup->is_zero())
    return witness_result(flo->is_zero() ? lower : upper, Rational(0), BoundKind::Rigorous,
                          NumericStatus::Converged, FailureKind::None, 2);
  if (flo->sign() == fup->sign())
    // Sem troca de sinal não há bracket de Bolzano: ausência de raiz no
    // intervalo é fato do problema, não entrada inválida (InvalidArgument
    // é reservado a bordas não racionais / lower >= upper).
    return absent_named(FailureKind::NotSupported, NumericStatus::GoalNotReached, 2,
                        FailureDetail::NoSignChangeInBracket);
  long long budget = options.limits.max_evaluations;
  const BracketWitness witness =
      bisect(function, variable, lower, upper, *flo, num_detail::decimal_unit(num_detail::effective_digits(options)), budget,
             options.record_trace);
  // SHC-177: Bolzano exige CONTINUIDADE — a premissa nunca-verificada do caminho ('pressuposta e
  // documentada', cabeçalho deste TU) falha em POLOS internos: o flip-de-sinal de 1/(x-c) rotulava
  // testemunha como Rigorous/Converged sem que f(w)=0 (medido c33: f(witness)=3·2^51≈6.8e15 numa
  // equação SEM raiz). Verificação mínima-correta da CASA (precedente 'zero exato verificável por
  // substituição direta' na bisseção acima): substitui a testemunha na equação ORIGINAL e só rotula
  // prova quando o resíduo é zero-exato OU pequeno NA ESCALA DAS PRÓPRIAS PONTAS DO BRACKET (polos
  // divergem para lá; raízes contínuas ficam aquém). Falhando: testemunha preservada mas SEM prova —
  // Bound Unknown + GoalNotReached (nunca status>provado; faces polinomiais contínuas legítimas não
  // são tocadas POR CONSTRUÇÃO: resíduo-en-especial-menor-que-as-pontas). Limitação honesta registrada:
  // brackets já-já-apertados-em-torno-de-pollo são indistinguíveis-de-inclinação-extrema-por-valores
  // (fechar exigiria aritmética-de-intervalos/Kahan — maquinaria-nova-fora-deste-lote); FailureKind
  // dedicado-a-polo não existe no enum público (adição-é-request-compartilhado) — InvalidArgument é o
  // membro-existing-mais-próximo; nota-ao-dono-registrada-no-package.
  FindRootResult result;
  const auto residual = eval_exact(function, variable, witness.value);
  Rational ponta_cap = detail::rat_abs(*flo);
  if (detail::rat_abs(*fup) > ponta_cap) ponta_cap = detail::rat_abs(*fup);
  ponta_cap = canon_rat_mul(ponta_cap, Rational{4});   // margem-de-política documentada (×4)
  const bool residue_verificado =
      residual && (residual->is_zero() || detail::rat_abs(*residual) <= ponta_cap);
  if (!residue_verificado) {
    result.point.push_back(real_witness(witness.value, witness.error, BoundKind::Unknown));
    result.iterations = witness.evaluations;
    result.evaluations = witness.evaluations;
    result.status = NumericStatus::GoalNotReached;
    // REVIEW(contract)[LIKELY]: residual-gate failure on a well-formed bracket (e.g. a pole inside the interval) -> failure = InvalidArgument; expected NotSupported/ResourceLimit or a singularity kind, since the input bracket is valid.
    result.failure = FailureKind::InvalidArgument;
    return result;
  }
  result.point.push_back(real_witness(witness.value, witness.error, BoundKind::Rigorous));
  result.iterations = witness.evaluations;
  result.evaluations = witness.evaluations;
  result.status = witness.budget_hit ? NumericStatus::EvaluationLimit : NumericStatus::Converged;
  result.failure = witness.budget_hit ? FailureKind::ResourceLimit : FailureKind::None;
  return result;
}

}  // namespace symmath
// expand_factor_detail.cpp — helpers privados do módulo algebra-expand-factor (ver .hpp).
//
// Camadas:
//   1) aritmética racional ESCALAR privada (Rational/Integer não expõem operadores públicos);
//   2) normalização/reconstrução sobre internal/poly_canon (sem segunda verdade estrutural);
//   3) fatoração sobre Q: conteúdo de Gauss + divisão sintética por raízes racionais exatas +
//      diferença de quadrados para formas multivariadas de dois termos.
// Honestidade: limites NÃO-orçamento (grau, coeficientes fora de long long, teto de candidatos,
// profundidade de diferenças) interrompem a varredura e devolvem a forma remanescente como
// irredutível — cotas declaradas do algoritmo. JÁ A INTERRUPÇÃO POR ORÇAMENTO vira AUSÊNCIA
// estruturada ([ALG-BUDGET-PARTIAL]): factorize devolve nullopt quando o laço de raízes morre
// por canon_budget_spend, pois peça parcial rotulada completa é masking (precedente COR-02).
// Ausência, nunca palpite.
// [SHC-196] Divisor enumeration is charged against CanonBudget (one unit per trial division):
// worst-case O(sqrt(|coefficient|)) work can no longer spin free of the declared-work
// discipline; exceeding it yields the named budget-refusal channel instead of an unbounded loop.
#include "algebra/expand_factor_detail.hpp"

#include "internal/dense_rat_poly.hpp"   // densepoly::horner (dono único, R1/SC-43)
#include "internal/sqrt_detail.hpp"   // [REUSE] detail::exact_sqrt — raiz exata compartilhada

#include <cstddef>
#include <algorithm>
#include <iterator>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace symmath {
namespace ef {
// Declaracoes locais (uso so neste TU; removidas do header de detalhe).
FailureKind failure_kind_of(FactorRefusal refusal);

namespace {

// [owner request] Narrowed from `long long` to `long`: both use sites are width-insensitive
// (one casts explicitly to std::size_t; the other compares against a long long, which promotes
// `long` identically under LP64 and ILP32 usual arithmetic conversions), so behavior is
// unchanged while the embedded target (ESP32, xtensa ILP32) stores two small ceilings in 32 bits.
constexpr long kMaxFactorDegree = 512;     // grau máximo honesto para varrer raízes
constexpr long kMaxRootCandidates = 4096;  // teto de candidatos por estágio de try-division
constexpr int kMaxRecDepth = 8;                 // profundidade máxima da recursão de diferenças
// [SHC-196] Declared ceiling on divisor-generation trial divisions per rational-root scan
// stage (own work account, measured in trial divisions). Rationale: charging the shared
// CanonBudget (kDefaultBudget = 65536) provably refuses previously-completing pinned cases
// (the ALG-BUDGET adversarial golden needs >= 262144 divisor trials under strict legacy
// nesting order), so enumeration carries its own bounded account instead: every completion
// that fits under the ceiling keeps byte-identical behavior; above it the scan yields the
// named refusal channel rather than an unbounded spin. Worst-case work is now O(2^20)
// trial divisions per stage regardless of coefficient magnitude. Ceiling value is a
// tunable policy knob reserved to the owner.
constexpr std::size_t kDivisorEnumerationUnits = 1u << 20;

// [SHC-231] TOTAL cross-stage work ceiling for one factorization scan. The per-stage ceilings hold
// literally, but wall clock was measured unbounded across stages (qa-algabort finding N-2): random
// products of linear factors, degree 10-22, took 1.5 s - 78 s and one case ran over 300 s. Temporary
// instrumentation located the concentration precisely: ONE deflated stage of the freeze case spent
// ~64 s across ~3300 candidate evaluations of up to ~1 s each, while completed cheap scans evaluate
// a handful of candidates. The two measured drivers are therefore (evaluation count) x (polynomial
// size at evaluation time); this account charges every tested candidate its current degree and caps
// the SUM across ALL stages of one scan. Named refusal channel reused exactly like the SHC-196
// family: the interruption outcome marks budget truncation plus a named abort literal. The VALUE below is a
// Calibration history recorded here so the knob decision carries evidence: 512 units broke four
// shipped pins (ALG-BUDGET ladder needs deeper scans; the SHC-195/196 cap-craft cases expect their own
// named reasons to fire first), while 8192 keeps every pinned suite green AND converts the QA freeze
// shape into completed sequences with named refusals (worst single case ~54 s, previously >= 300 s
// without terminating). The residual wall exposure inside ONE evaluation (bignum rational latency up
// to ~1 s per candidate in coefficient-heavy stages) is beyond what count-based accounting can bind;
// it is registered as an observation for a bignum-performance follow-up, NOT silently absorbed here.
// Policy knob formally awaits owner coordination with SHC-224 — adjusting it later is a value change.
struct ScanWorkAccount {
  std::size_t limit = 1u << 13;   // 8192 candidate-degree units per whole scan (all stages combined)
  std::size_t used = 0;
};

/**
 * @details Desconta unidades de trabalho de uma varredura de fatoração respeitando o limite da conta.
 * @param account Conta de trabalho anterior (não modificada).
 * @param units Unidades a descontar.
 * @return Conta atualizada quando o desconto cabe no limite; nullopt quando excederia.
 */
std::optional<ScanWorkAccount> scan_work_spend(const ScanWorkAccount& account,
                                               std::size_t units) {
  if (account.used > account.limit || units > account.limit - account.used) return std::nullopt;
  ScanWorkAccount updated = account;
  updated.used += units;
  return updated;
}

// --- Aritmética racional escalar (exata; o construtor de Rational já pré-reduz) --------------

/**
 * @details Constrói um Rational a partir de um inteiro.
 * @param value Inteiro convertido.
 * @return Rational com o valor indicado.
 */
Rational rr(long long value) { return Rational(value); }

/**
 * @details Combina dois motivos nomeados de interrupção de varredura.
 * @param current Motivo já registrado.
 * @param incoming Motivo candidato.
 * @return current quando já nomeado; incoming caso contrário (primeiro motivo vence).
 */
FailureDetail first_abort(FailureDetail current, FailureDetail incoming) {
  return current == FailureDetail::None ? incoming : current;
}

/**
 * @details Calcula o inverso multiplicativo de um racional.
 * @param r Racional invertido.
 * @return 1/r.
 * @note Pré-condição: r != 0, garantido pelo chamador.
 */
Rational reciprocal_of(const Rational& r) { return Rational(r.denominator(), r.numerator()); }

// Raiz quadrada exata: versao UNICA e detail::exact_sqrt (internal/sqrt_detail.hpp).
// A copia local tinha chute inicial 2^(bits/2) que fica ABAIXO da raiz com bits impar:
// o Newton parava de imediato e o laco de correcao subia de 1 em 1 (factor(x^2 - 1.96e18*y^2)
// fazia ~326M iteracoes). O dono usa 2^ceil(bits/2) >= raiz e converge para baixo.

/**
 * @details Nega todos os coeficientes de um polinômio canônico.
 * @param poly Polinômio negado.
 * @return Polinômio com os coeficientes negados.
 */
CanonPoly negate_poly(const CanonPoly& poly) {
  CanonPoly out;
  for (const auto& entry : poly) out.emplace(entry.first, canon_rat_neg(entry.second));
  return out;
}

/**
 * @details Calcula o grau total de um monômio somando seus expoentes.
 * @param mono Monômio medido.
 * @return Soma dos expoentes do monômio.
 */
long long mono_degree(const MonoKey& mono) {
  long long total = 0;
  for (const auto& pair : mono) total += pair.second;
  return total;
}

/**
 * @details Testa se um termo candidato substitui o líder atual na ordem local.
 * @param current Termo líder atual.
 * @param candidate Termo candidato.
 * @return true quando o candidato tem maior grau total, ou grau igual com coeficiente positivo preferido, ou ordem lexicográfica maior.
 */
bool leader_is_replaced_by(const CanonPoly::value_type& current,
                           const CanonPoly::value_type& candidate) {
  const long long dc = mono_degree(current.first);
  const long long dd = mono_degree(candidate.first);
  if (dd != dc) return dd > dc;
  const bool current_positive = current.second.sign() > 0;
  const bool candidate_positive = candidate.second.sign() > 0;
  if (current_positive != candidate_positive) return candidate_positive;
  return candidate.first > current.first;
}

/**
 * @details Seleciona o monômio líder de um polinômio canônico pela ordem local de grau descendente.
 * @param poly Polinômio consultado.
 * @return Monômio líder e seu coeficiente; nullopt para polinômio vazio.
 */
std::optional<CanonPoly::value_type> select_leader(const CanonPoly& poly) {
  const CanonPoly::value_type* leader = nullptr;  // busca interna sobre o contêiner; ausência vira nullopt
  for (auto it = poly.begin(); it != poly.end(); ++it)
    if (!leader || leader_is_replaced_by(*leader, *it)) leader = &*it;
  if (!leader) return std::nullopt;
  return *leader;
}

/**
 * @details Separa um polinômio canônico em conteúdo de Gauss e parte primitiva com líder positivo.
 * @param poly Polinômio separado.
 * @return Par com o conteúdo e a parte primitiva; o sinal do líder fica no conteúdo.
 */
std::pair<Rational, CanonPoly> split_content_and_primitive(const CanonPoly& poly) {
  Rational content = content_of(poly);
  CanonPoly primitive = scale_poly(poly, reciprocal_of(content));
  // Convenção de sinal: o coeficiente do monômio líder fica positivo; o sinal vive no conteúdo.
  const auto lead = select_leader(primitive);
  if (lead && lead->second.sign() < 0) {
    content = canon_rat_neg(content);
    primitive = negate_poly(primitive);
  }
  return {content, primitive};
}

// --- Reconstrução concreta a partir do CanonPoly ----------------------------------------------



// --- Forma densa univariada -------------------------------------------------------------------

/**
 * @details Lista os átomos distintos de um polinômio canônico com seus graus.
 * @param poly Polinômio consultado.
 * @return Pares átomo/grau total em ordem léxica de chave.
 */
std::vector<std::pair<AtomId, long long>> distinct_atoms(const CanonPoly& poly) {
  // [MAP-VECTOR arbitragem do dono] vector ordenado de pairs da casa (ordem léxica idêntica à
  // árvore que substitui; determinismo byte-a-byte preservado).
  flat_ordered_map<AtomId, long long> atoms;
  for (const auto& entry : poly)
    for (const auto& pair : entry.first)
      if (pair.second > 0u) atoms[pair.first] += pair.second;
  std::vector<std::pair<AtomId, long long>> ordered(atoms.begin(), atoms.end());
  std::sort(ordered.begin(), ordered.end(),
            [](const auto& left, const auto& right) { return atom_key_less(left.first, right.first); });
  return ordered;
}

/**
 * @details Projeta um polinômio canônico univariado em vetor denso de coeficientes.
 * @param poly Polinômio projetado.
 * @param atom Átomo da variável.
 * @param out Destino dos coeficientes ascendentes.
 * @return true quando há apenas o átomo e o grau está dentro do teto; false para outro átomo ou grau acima do teto.
 */
std::optional<std::vector<Rational>> to_dense(const CanonPoly& poly, AtomId atom) {
  std::vector<Rational> out;
  long long max_exponent = 0;
  for (const auto& entry : poly) {
    long long position = 0;   // monômio constante (chave vazia) vive no índice 0
    for (const auto& pair : entry.first) {
      if (pair.first == atom)   // [POLÍTICA-STRINGS] comparação por id (igualdade unívoca)
        position = pair.second;
      else
        return std::nullopt;   // multivariado: este caminho é univariado puro
    }
    if (position > kMaxFactorDegree) return std::nullopt;
    if (static_cast<std::size_t>(position + 1) > out.size())
      out.resize(static_cast<std::size_t>(position + 1));
    out[static_cast<std::size_t>(position)] = entry.second;
    if (position > max_exponent) max_exponent = position;
  }
  out.resize(static_cast<std::size_t>(max_exponent) + 1);
  if (out.empty()) return std::nullopt;
  return out;
}

/**
 * @details Converte um vetor denso de coeficientes em polinômio canônico univariado.
 * @param atom Átomo da variável.
 * @param coeffs Coeficientes por índice de expoente.
 * @return CanonPoly omitindo coeficientes nulos.
 */
CanonPoly canon_from_dense(AtomId atom, const std::vector<Rational>& coeffs) {
  CanonPoly poly;
  for (std::size_t i = 0; i < coeffs.size(); ++i) {
    if (coeffs[i].is_zero()) continue;
    poly.emplace(i == 0 ? MonoKey{} : MonoKey{{atom, static_cast<std::uint32_t>(i)}},
                 coeffs[i]);   // [POLÍTICA-STRINGS] id transportado direto
  }
  return poly;
}

/**
 * @details Remove coeficientes nulos do fim de um vetor denso de coeficientes.
 * @param coeffs Vetor de entrada (não modificado).
 * @return Cópia terminando no último coeficiente não nulo, se houver.
 */
std::vector<Rational> strip_trailing_zeros(std::vector<Rational> coeffs) {
  while (!coeffs.empty() && coeffs.back().is_zero()) coeffs.pop_back();
  return coeffs;
}

// --- Lazy divisor streams [SHC-196] ---------------------------------------------------------

// Resumable ascending divisor stream: emits the positive divisors of m in exactly the legacy
// triangular-enumeration order (for each dividing i ascending, the pair (i, m/i)), charging one
// unit of the dedicated divisor-generation account (`used`, capped at kDivisorEnumerationUnits).
// `failed` marks ceiling exhaustion (an interruption); natural exhaustion (i past sqrt(m))
// leaves it false — distinct outcomes: cut vs no-more-divisors. Completed scans stay
// byte-identical to the legacy full-list scan because the emission order is preserved; only
// interrupted scans change outcome (named refusal instead of an unbounded spin).
struct DivisorCursor {
  long long m = 0;
  long long i = 1;
  std::size_t head = 0;          // consumed prefix of emitted
  std::size_t used = 0;          // trial divisions charged so far [SHC-196]
  std::vector<long long> emitted;   // generated divisor pairs in legacy order
  bool failed = false;           // ceiling exhausted during generation

  /**
   * @details Reinicia o fluxo preguiçoso de divisores para um novo valor.
   * @param value Inteiro cujos divisores serão enumerados.
   * @return Nenhum valor; o cursor volta ao início sem divisores emitidos.
   */
  void start(long long value) {
    m = value;
    i = 1;
    head = 0;
    used = 0;
    emitted.clear();
    failed = false;
  }

  /**
   * @details Rebobina o fluxo de divisores ao prefixo já gerado sem regenerar.
   * @return Nenhum valor; a geração já cobrada não é repetida.
   */
  void rewind() { head = 0; }

  /**
   * @details Emite o próximo divisor gerado pelo fluxo de divisores.
   * @return Próximo divisor na ordem legada; nullopt quando o fluxo termina ou o teto de geração é estourado.
   */
  std::optional<long long> next() {
    if (head < emitted.size()) return emitted[head++];
    while (i <= m / i) {
      if (used >= kDivisorEnumerationUnits) {
        failed = true;   // teto declarado de geração estourado [SHC-196]
        return std::nullopt;
      }
      ++used;
      if (m % i == 0) {
        emitted.push_back(i);
        if (i != m / i) emitted.push_back(m / i);
        ++i;
        return emitted[head++];
      }
      ++i;
    }
    return std::nullopt;
  }
};

/**
 * @details Testa se o produto dos prefixos de divisores cruza o teto de candidatos.
 * @param pc Cursor de divisores p.
 * @param qc Cursor de divisores q.
 * @return true quando o tamanho do produto excede kMaxRootCandidates.
 */
bool candidate_cap_crossed(const DivisorCursor& pc, const DivisorCursor& qc) {
  return static_cast<std::size_t>(pc.emitted.size()) * qc.emitted.size() * 2 >
         static_cast<std::size_t>(kMaxRootCandidates);
}

enum class RootScanVerdict { Found, NotFound, Interrupted };

// Resultado de uma passada de sinal: veredito, par encontrado (quando Found) e os
// canais de truncamento/motivo como valores, sem parâmetros de saída.
struct RootScanOutcome {
  RootScanVerdict verdict = RootScanVerdict::NotFound;
  std::optional<std::pair<long long, long long>> pq;
  bool truncated = false;
  FailureDetail abort = FailureDetail::None;
};

/**
 * @details Executa uma passada de sinal sobre os fluxos de divisores preservando a ordem legada.
 * @param trimmed Coeficientes sem zeros finais.
 * @param sign Sinal da passada.
 * @param pc Cursor de divisores p (estado de fluxo compartilhado).
 * @param qc Cursor de divisores q (estado de fluxo compartilhado).
 * @param budget Orçamento consumido.
 * @param work Conta de trabalho da varredura.
 * @return Found com pq definido, NotFound quando o fluxo p termina naturalmente, ou
 * Interrupted com truncated/abort nomeados (truncated sem abort em cortes puros por
 * canon_budget_spend e na divisão inalcançável).
 */
RootScanOutcome run_sign_pass(const std::vector<Rational>& trimmed, int sign, DivisorCursor& pc,
                              DivisorCursor& qc, CanonBudget& budget, ScanWorkAccount& work) {
  for (;;) {
    const auto p = pc.next();
    if (!p) {
      if (pc.failed) {
        return {RootScanVerdict::Interrupted, std::nullopt, true,
                FailureDetail::DivisorEnumerationOverBudget};
      }
      return {};
    }
    qc.rewind();   // legacy nesting: every p replays the full q list
    while (const auto q = qc.next()) {
      if (candidate_cap_crossed(pc, qc)) {
        // [SHC-195] named count-cap class: a count cap IS a budget cut, so it sets
        // `truncated` (via the returned outcome) like every other budget interruption —
        // the typed channel (factorize_outcome) then reports BudgetExhausted instead
        // of misclassifying a cap cut as a domain-limit partial.
        return {RootScanVerdict::Interrupted, std::nullopt, true,
                FailureDetail::RootCandidateCapExceeded};
      }
      if (!canon_budget_spend(budget, 1)) {
        return {RootScanVerdict::Interrupted, std::nullopt, true, FailureDetail::None};
      }
      // [SHC-231] Cross-stage work ceiling via DYNAMIC charging inside the evaluation itself:
      // exceeding the declared total binds every stage together through the named channel family.
      // [SHC-231] Cross-stage ceiling: each tested candidate spends its current polynomial degree;
      // exceeding the declared total yields the SAME honest channels as every sibling cut.
      const auto updated_work = scan_work_spend(work, trimmed.size());
      if (!updated_work) {
        return {RootScanVerdict::Interrupted, std::nullopt, true,
                FailureDetail::TotalScanWorkOverBudget};
      }
      work = std::move(*updated_work);
      const auto root_opt = canon_rat_div(rr(static_cast<long long>(sign) * *p), rr(*q));
      if (!root_opt) return {RootScanVerdict::Interrupted, std::nullopt, false, FailureDetail::None};  // q > 0 por construção: inalcançável
      const Rational root = *root_opt;
      if (densepoly::horner(trimmed, root).is_zero()) {
        return {RootScanVerdict::Found, std::make_pair(sign * *p, *q), false, FailureDetail::None};
      }
    }
    if (qc.failed) {
      return {RootScanVerdict::Interrupted, std::nullopt, true,
              FailureDetail::DivisorEnumerationOverBudget};
    }
  }
}

// Resultado da procura de raiz racional: raiz encontrada (quando há) e os canais
// de truncamento/motivo como valores, sem parâmetros de saída.
struct RationalRootOutcome {
  std::optional<std::pair<long long, long long>> root;
  bool truncated = false;
  FailureDetail abort = FailureDetail::None;
};

/**
 * @details Procura uma raiz racional de um polinômio univariado pelo teorema da raiz racional.
 * @param coeffs Coeficientes ascendentes.
 * @param budget Orçamento consumido.
 * @param work Conta de trabalho da varredura.
 * @return Raiz p/q quando encontrada; root vazio quando não há raiz ou a varredura é
 * interrompida, com truncated/abort propagados (truncamento por orçamento é distinto
 * de ausência de raiz).
 * @note Exige coeficientes inteiros.
 */
RationalRootOutcome find_rational_root(const std::vector<Rational>& coeffs, CanonBudget& budget,
                                       ScanWorkAccount& work) {
  const std::vector<Rational> trimmed = strip_trailing_zeros(coeffs);
  if (trimmed.empty()) return {};
  if (trimmed.front().is_zero()) return {std::make_pair(0LL, 1LL), false, FailureDetail::None};
  for (const Rational& coeff : trimmed)
    if (!coeff.is_integer()) return {};   // limite honesto: varredor exige inteiros
  const Integer a0 = trimmed.front().numerator();
  const Integer an = trimmed.back().numerator();
  if (!a0.fits_long_long() || !an.fits_long_long()) {
    // [SHC-195] named wall class
    return {std::nullopt, false, FailureDetail::CoefficientOutsideLongLong};
  }
  DivisorCursor pc;   // p-stream over |constant term|
  DivisorCursor qc;   // q-stream over leading coefficient
  pc.start(a0.abs().to_long_long());
  // REVIEW(contract)[UNCERTAIN]: find_rational_root with a negative leading coefficient -> qc.start(negative) enumerates nothing and the scan reports NotFound; expected the divisor stream over |leading| (currently unreachable from factorize, which flips the leader positive first).
  qc.start(an.to_long_long());
  for (const int sign : {1, -1}) {
    pc.rewind();
    qc.rewind();
    const RootScanOutcome pass = run_sign_pass(trimmed, sign, pc, qc, budget, work);
    if (pass.verdict == RootScanVerdict::Found) return {pass.pq, pass.truncated, pass.abort};
    if (pass.verdict == RootScanVerdict::Interrupted) return {std::nullopt, pass.truncated, pass.abort};   // stops the whole scan
  }
  return {};
}

/**
 * @details Divide sinteticamente um polinômio pelo fator linear q*x - p.
 * @param coeffs Coeficientes ascendentes.
 * @param q Coeficiente da variável.
 * @param p Termo constante do fator.
 * @return Quociente quando a divisão é exata; nullopt para resto não nulo ou grau < 1.
 */
std::optional<std::vector<Rational>> divide_linear(const std::vector<Rational>& coeffs,
                                                   long long q, long long p) {
  const long long n = static_cast<long long>(coeffs.size()) - 1;
  if (n < 1) return std::nullopt;
  std::vector<Rational> quotient(static_cast<std::size_t>(n));
  const Rational qr = rr(q);
  const auto top_opt = canon_rat_div(coeffs[static_cast<std::size_t>(n)], qr);
  if (!top_opt) return std::nullopt;  // q != 0 por construção: inalcançável
  quotient[static_cast<std::size_t>(n - 1)] = *top_opt;
  for (long long k = n - 1; k >= 1; --k) {
    const auto idx = static_cast<std::size_t>(k);
    const auto stepped_opt =
        canon_rat_div(canon_rat_add(coeffs[idx], canon_rat_mul(rr(p), quotient[idx])), qr);
    if (!stepped_opt) return std::nullopt;  // inalcançável (q != 0)
    quotient[idx - 1] = *stepped_opt;
  }
  if (!canon_rat_add(coeffs[0], canon_rat_mul(rr(p), quotient[0])).is_zero()) return std::nullopt;
  return quotient;
}

// --- Diferença de quadrados (dois termos, ambos monômios quadrados perfeitos) -----------------

struct SquarePair {
  MonoKey left;
  Rational left_coeff;
  MonoKey right;
  Rational right_coeff;
};

/**
 * @details Extrai a raiz quadrada exata de um monômio quando expoentes e coeficiente são quadrados perfeitos.
 * @param mono Monômio decomposto.
 * @param coeff Coeficiente do monômio.
 * @return Par com o monômio e o coeficiente reduzidos à metade; nullopt quando não é quadrado perfeito.
 */
std::optional<std::pair<MonoKey, Rational>> square_monomial(const MonoKey& mono,
                                                            const Rational& coeff) {
  MonoKey half = mono;
  for (auto& pair : half) {
    if (pair.second % 2 != 0) return std::nullopt;
    pair.second /= 2;
  }
  const auto exact = detail::exact_sqrt(coeff);
  if (!exact) return std::nullopt;
  return std::make_pair(std::move(half), *exact);
}

struct FactorPiecesOutcome;
FactorPiecesOutcome recurse_factor(const CanonPoly& poly, CanonBudget& budget,
                                   ScanWorkAccount& work, int depth);

/* Raiz cúbica exata de um Integer não negativo por busca binária (Integer::pow). */
std::optional<Integer> exact_cube_root_integer(const Integer& value) {
  if (value.is_zero()) return Integer{0};
  if (value < Integer{0}) return std::nullopt;
  Integer lo{1}, hi{1};
  while (hi.pow(3) < value) hi = hi + hi;
  while (lo < hi) {
    const Integer mid = (lo + hi) / Integer{2};
    if (mid.pow(3) < value) lo = mid + Integer{1};
    else hi = mid;
  }
  return lo.pow(3) == value ? std::optional<Integer>{lo} : std::nullopt;
}

/* Raiz cúbica exata de um Rational, com sinal (cubo preserva o sinal). */
std::optional<Rational> exact_cube_root(const Rational& value) {
  const Integer num = value.numerator();
  const Integer den = value.denominator();
  const auto rn = exact_cube_root_integer(num.is_negative() ? -num : num);
  const auto rd = exact_cube_root_integer(den);
  if (!rn || !rd) return std::nullopt;
  Rational out(Rational(*rn, *rd));
  if (num.is_negative()) out = canon_rat_neg(out);
  return out;
}

/* Divide um monômio pelo líder: expoentes componente a componente, ou nullopt
 * quando o líder não divide (átomo ausente no dividendo ou expoente menor). */
std::optional<MonoKey> mono_divide(const MonoKey& dividend, const MonoKey& divisor) {
  MonoKey quotient;
  std::size_t i = 0, j = 0;
  while (i < dividend.size() || j < divisor.size()) {
    if (j < divisor.size() && (i >= dividend.size() || divisor[j].first < dividend[i].first))
      return std::nullopt;  // átomo do divisor ausente no dividendo
    if (i < dividend.size() && (j >= divisor.size() || dividend[i].first < divisor[j].first)) {
      quotient.emplace_back(dividend[i]);
      ++i;
      continue;
    }
    if (dividend[i].second < divisor[j].second) return std::nullopt;
    if (dividend[i].second != divisor[j].second)
      quotient.emplace_back(dividend[i].first, dividend[i].second - divisor[j].second);
    ++i;
    ++j;
  }
  return quotient;
}

/**
 * @details Extrai a raiz quadrada exata de um polinômio: devolve S com S² = poly,
 * ou nullopt quando poly não é um quadrado perfeito sobre Q.
 * Algoritmo: o termo de maior grau de S² é o quadrado do termo de maior grau de
 * S (expoentes pares, coeficiente quadrado perfeito); cada resíduo de maior
 * grau é 2·(líder de S)·(novo termo), cuja divisão resolve o coeficiente do
 * novo termo. Termina com verificação S² == poly via canon_poly_mul.
 * @param poly Polinômio a testar.
 * @param budget Orçamento consumido pela multiplicação de verificação.
 * @return Raiz quadrada S quando poly é um quadrado perfeito; nullopt caso contrário.
 */
std::optional<CanonPoly> extract_square_root(const CanonPoly& poly, CanonBudget& budget) {
  if (poly.empty() || canon_is_zero(poly)) return std::nullopt;
  const CanonPoly::value_type* lead_entry = nullptr;
  MonoKeyNumericLess less;
  for (auto it = poly.begin(); it != poly.end(); ++it) {
    if (!lead_entry || mono_degree(it->first) > mono_degree(lead_entry->first) ||
        (mono_degree(it->first) == mono_degree(lead_entry->first) &&
         less(lead_entry->first, it->first)))
      lead_entry = &*it;
  }
  MonoKey half;
  for (const auto& pair : lead_entry->first) {
    if (pair.second % 2u != 0u) return std::nullopt;
    half.emplace_back(pair.first, pair.second / 2u);
  }
  const auto root_coeff = detail::exact_sqrt(lead_entry->second);
  if (!root_coeff || root_coeff->sign() <= 0) return std::nullopt;
  CanonPoly root;
  root.emplace(half, *root_coeff);
  const auto first_square = canon_poly_mul(root, root, budget);
  if (!first_square) return std::nullopt;
  CanonPoly residual = canon_poly_sub(poly, *first_square);
  // Guarda anti-laço: cada iteração consome um termo de resíduo estritamente
  // menor em grau que o anterior; o teto é o número de termos de poly.
  for (std::size_t guard = 0; guard <= poly.size(); ++guard) {
    if (residual.empty()) return root;
    const CanonPoly::value_type* top = nullptr;
    const auto is_square_monomial = [](const MonoKey& mono) {
      for (const auto& pair : mono)
        if (pair.second % 2u != 0u) return false;
      return true;
    };
    for (auto it = residual.begin(); it != residual.end(); ++it) {
      if (!top || mono_degree(it->first) > mono_degree(top->first) ||
          (mono_degree(it->first) == mono_degree(top->first) &&
           (is_square_monomial(it->first) != is_square_monomial(top->first)
                ? is_square_monomial(it->first)
                : less(top->first, it->first))))
        top = &*it;
    }
    if (mono_degree(top->first) == 2 * mono_degree(half)) {
      // Termo de mesmo grau que o líder: pode ser termo cruzado com o
      // líder (2·líder·novo) ou outro termo de S como monômio quadrado
      // perfeito (ex.: x² ao lado de y²). Divide-se pelo líder primeiro;
      // só sem divisibilidade se tenta a forma quadrada.
      if (const auto quotient = mono_divide(top->first, half)) {
        const auto coeff = canon_rat_div(
            top->second, canon_rat_mul(Rational(static_cast<long long>(2)), *root_coeff));
        if (!coeff) return std::nullopt;
        // O monômio pode já existir em S (ex.: x em y+x-2x): soma coeficientes.
        root[*quotient] = canon_rat_add(root[*quotient], *coeff);
      } else {
        MonoKey squared;
        bool square = true;
        for (const auto& pair : top->first) {
          if (pair.second % 2u != 0u) square = false;
          else squared.emplace_back(pair.first, pair.second / 2u);
        }
        const auto sq_coeff = square ? detail::exact_sqrt(top->second) : std::nullopt;
        if (!sq_coeff || sq_coeff->sign() <= 0) return std::nullopt;
        root[squared] = canon_rat_add(root[squared], *sq_coeff);
      }
    } else {
      const auto quotient = mono_divide(top->first, half);
      if (!quotient) return std::nullopt;
      const auto coeff = canon_rat_div(
          top->second, canon_rat_mul(Rational(static_cast<long long>(2)), *root_coeff));
      if (!coeff) return std::nullopt;
      root.emplace(*quotient, *coeff);
    }
    const auto squared = canon_poly_mul(root, root, budget);
    if (!squared) return std::nullopt;
    residual = canon_poly_sub(poly, *squared);
  }
  return std::nullopt;
}

/**
 * @details Reconhece um polinômio de dois termos como diferença de quadrados perfeitos.
 * @param poly Polinômio canônico com exatamente dois termos.
 * @return SquarePair com os dois lados reduzidos; nullopt fora da forma a² − b².
 */
std::optional<SquarePair> try_diff_squares(const CanonPoly& poly) {
  if (poly.size() != 2) return std::nullopt;
  const CanonPoly::value_type* positive = nullptr;
  const CanonPoly::value_type* negative = nullptr;
  for (auto it = poly.begin(); it != poly.end(); ++it) {
    if (it->second.sign() > 0)
      positive = &*it;
    else if (it->second.sign() < 0)
      negative = &*it;
    else
      return std::nullopt;
  }
  if (positive == nullptr || negative == nullptr) return std::nullopt;
  const auto left = square_monomial(positive->first, positive->second);
  if (!left) return std::nullopt;
  // o termo negativo entra como (−v²): a raiz é de|magnitude|; o sinal vive em diff_minus.
  const Rational magnitude = canon_rat_neg(negative->second);
  const auto right = square_monomial(negative->first, magnitude);
  if (!right) return std::nullopt;
  return SquarePair{left->first, left->second, right->first, right->second};
}

/**
 * @details Monta a soma dos quadrados correspondentes a um par de diferença de quadrados.
 * @param sq Par com os lados reduzidos.
 * @return Polinômio com os dois coeficientes positivos.
 */
CanonPoly diff_plus(const SquarePair& sq) {
  CanonPoly poly;
  poly.emplace(sq.left, sq.left_coeff);
  poly.emplace(sq.right, sq.right_coeff);
  return poly;
}

/**
 * @details Monta a diferença dos quadrados correspondentes a um par de diferença de quadrados.
 * @param sq Par com os lados reduzidos.
 * @return Polinômio com o segundo termo de coeficiente negativo.
 */
CanonPoly diff_minus(const SquarePair& sq) {
  CanonPoly poly;
  poly.emplace(sq.left, sq.left_coeff);
  poly.emplace(sq.right, canon_rat_neg(sq.right_coeff));
  return poly;
}

// --- Recursão de fatoração ---------------------------------------------------------------------

/**
 * @details Constrói a peça linear inteira primitiva q·x − p.
 * @param atom Átomo da variável.
 * @param q Coeficiente da variável.
 * @param p Termo constante, com sinal já invertido na construção.
 * @return CanonPoly univariado q·x − p.
 */
CanonPoly linear_piece(AtomId atom, long long q, long long p) {
  CanonPoly piece;   // q*x - p (forma inteira primitiva; gcd(p,q)=1 por construção dos divisores)
  piece.emplace(MonoKey{{atom, 1u}}, rr(q));   // [POLÍTICA-STRINGS] id transportado direto
  piece.emplace(MonoKey{}, rr(-p));
  return piece;
}

// Resultado de uma fatoração recursiva: peças encontradas e os canais de
// truncamento/motivo como valores, sem parâmetros de saída.
struct FactorPiecesOutcome {
  std::vector<FactorPiece> pieces;
  bool truncated = false;
  FailureDetail abort = FailureDetail::None;
};

/* a³ ± b³ de dois monômios cúbicos perfeitos: (a±b)(a² ∓ ab + b²),
 * recursando na quadrática (irredutível sobre Q no escopo). */
std::optional<FactorPiecesOutcome> try_cubes(const CanonPoly& poly, CanonBudget& budget,
                                             ScanWorkAccount& work, int depth) {
  if (poly.size() != 2) return std::nullopt;
  const CanonPoly::value_type* positive = nullptr;
  const CanonPoly::value_type* negative = nullptr;
  for (const auto& entry : poly) {
    if (entry.second.sign() > 0) positive = &entry;
    else if (entry.second.sign() < 0) negative = &entry;
    else return std::nullopt;
  }
  if (!positive) return std::nullopt;
  const auto cube_monomial = [](const CanonPoly::value_type& entry,
                                bool want_negative) -> std::optional<std::pair<MonoKey, Rational>> {
    MonoKey third;
    for (const auto& pair : entry.first) {
      if (pair.second % 3u != 0u) return std::nullopt;
      third.emplace_back(pair.first, pair.second / 3u);
    }
    const auto root = exact_cube_root(want_negative ? canon_rat_neg(entry.second) : entry.second);
    if (!root || root->sign() <= 0) return std::nullopt;
    return std::make_pair(std::move(third), *root);
  };
  const auto a = cube_monomial(*positive, false);
  if (!a) return std::nullopt;
  // Monômio ao quadrado (A^2): expoentes dobrados — usar a->first aqui daria
  // A (grau 1) em vez de A^2, e x^3-a^3 voltaria (x-a)*(ax+x+a) errado.
  const auto squared_monomial = [](const MonoKey& m) {
    MonoKey squared;
    for (const auto& pair : m) squared.emplace_back(pair.first, pair.second * 2u);
    return squared;
  };
  if (!negative) {
    // Soma de cubos: ambos os coeficientes positivos.
    const CanonPoly::value_type* other = nullptr;
    for (const auto& entry : poly)
      if (&entry != positive) other = &entry;
    if (!other) return std::nullopt;
    const auto b = cube_monomial(*other, false);
    if (!b) return std::nullopt;
    FactorPiecesOutcome outcome;
    CanonPoly linear;
    linear.emplace(a->first, a->second);
    linear.emplace(b->first, b->second);
    outcome.pieces.push_back({linear, 1});
    CanonPoly quad;
    quad.emplace(squared_monomial(a->first), canon_rat_mul(a->second, a->second));
    MonoKey ab;
    for (const auto& pair : a->first) ab.emplace_back(pair.first, pair.second);
    for (const auto& pair : b->first) {
      bool merged = false;
      for (auto& existing : ab)
        if (existing.first == pair.first) {
          existing.second += pair.second;
          merged = true;
        }
      if (!merged) ab.emplace_back(pair.first, pair.second);
    }
    quad.emplace(ab, canon_rat_neg(canon_rat_mul(a->second, b->second)));
    quad.emplace(squared_monomial(b->first), canon_rat_mul(b->second, b->second));
    FactorPiecesOutcome inner = recurse_factor(quad, budget, work, depth + 1);
    outcome.pieces.insert(outcome.pieces.end(), std::make_move_iterator(inner.pieces.begin()),
                          std::make_move_iterator(inner.pieces.end()));
    outcome.truncated = inner.truncated;
    outcome.abort = inner.abort;
    return outcome;
  }
  const auto b = cube_monomial(*negative, true);
  if (!b) return std::nullopt;
  FactorPiecesOutcome outcome;
  CanonPoly linear;
  linear.emplace(a->first, a->second);
  linear.emplace(b->first, canon_rat_neg(b->second));
  outcome.pieces.push_back({linear, 1});
  CanonPoly quad;
  quad.emplace(squared_monomial(a->first), canon_rat_mul(a->second, a->second));
  MonoKey ab;
  for (const auto& pair : a->first) ab.emplace_back(pair.first, pair.second);
  for (const auto& pair : b->first) {
    bool merged = false;
    for (auto& existing : ab)
      if (existing.first == pair.first) {
        existing.second += pair.second;
        merged = true;
      }
    if (!merged) ab.emplace_back(pair.first, pair.second);
  }
  quad.emplace(ab, canon_rat_mul(a->second, b->second));
  quad.emplace(squared_monomial(b->first), canon_rat_mul(b->second, b->second));
  FactorPiecesOutcome inner = recurse_factor(quad, budget, work, depth + 1);
  outcome.pieces.insert(outcome.pieces.end(), std::make_move_iterator(inner.pieces.begin()),
                        std::make_move_iterator(inner.pieces.end()));
  outcome.truncated = inner.truncated;
  outcome.abort = inner.abort;
  return outcome;
}


/**
 * @details Fatora um polinômio univariado por raízes racionais acumulando as peças encontradas.
 * @param poly Polinômio univariado a fatorar.
 * @param atom Átomo da variável.
 * @param budget Orçamento consumido pela fatoração.
 * @param work Conta de trabalho da varredura.
 * @return Peças encontradas e truncamento/motivo nomeados quando ocorrem.
 */
FactorPiecesOutcome univariate_factor(const CanonPoly& poly, AtomId atom, CanonBudget& budget,
                                      ScanWorkAccount& work) {
  FactorPiecesOutcome outcome;
  const auto coeffs_opt = to_dense(poly, atom);
  if (!coeffs_opt) {
    outcome.abort = first_abort(outcome.abort, FailureDetail::DegreeCeilingExceeded);   // [SHC-195] named degree-wall class
    outcome.pieces.push_back({poly, 1});
    return outcome;
  }
  // Fator puro x^low primeiro: o deslocamento NÃO pode ser descartado (x³+x = x·(x²+1)).
  long long low = 0;
  std::vector<Rational> coeffs = *coeffs_opt;
  while (low < static_cast<long long>(coeffs.size()) && coeffs[static_cast<std::size_t>(low)].is_zero()) ++low;
  if (low > 0) {
    CanonPoly pure_var;
    pure_var.emplace(MonoKey{{atom, static_cast<std::uint32_t>(low)}},
                     Rational(static_cast<long long>(1)));   // [POLÍTICA-STRINGS] id direto
    outcome.pieces.push_back({pure_var, 1});
    coeffs.erase(coeffs.begin(), coeffs.begin() + low);
  }
  while (true) {
    coeffs = strip_trailing_zeros(std::move(coeffs));
    if (coeffs.size() <= 2) break;                          // linear: converge honestamente
    if (!canon_budget_spend(budget, 1)) {                   // corte por orçamento: declara-se
      outcome.truncated = true;
      break;
    }
    const RationalRootOutcome root_outcome = find_rational_root(coeffs, budget, work);
    outcome.truncated = outcome.truncated || root_outcome.truncated;
    outcome.abort = first_abort(outcome.abort, root_outcome.abort);
    if (!root_outcome.root) break;   // sem raiz OU corte: para
    const auto& pq = *root_outcome.root;
    outcome.pieces.push_back({linear_piece(atom, pq.second, pq.first), 1});
    const auto next = divide_linear(coeffs, pq.second, pq.first);
    if (!next) break;     // defensivo: nunca ocorre
    coeffs = std::move(*next);
    // Sem strip de frente aqui: se o quociente começar com zero, find_rational_root devolve
    // raiz 0 e o laço trata — sem nunca descartar expoentes silenciosamente.
  }
  const CanonPoly remainder = canon_from_dense(atom, coeffs);
  if (!remainder.empty()) outcome.pieces.push_back({remainder, 1});
  return outcome;
}

/**
 * @details Fatora recursivamente um polinômio por univariada ou diferença de quadrados.
 * @param poly Polinômio a fatorar.
 * @param budget Orçamento consumido pela recursão.
 * @param work Conta de trabalho da varredura.
 * @param depth Profundidade atual da recursão.
 * @return Peças fatoradas e truncamento/motivo nomeados quando ocorrem; polinômios
 * irredutíveis no escopo são mantidos como peças únicas.
 */
FactorPiecesOutcome recurse_factor(const CanonPoly& poly, CanonBudget& budget, ScanWorkAccount& work,
                                   int depth) {
  if (canon_is_zero(poly)) return {};
  const std::vector<std::pair<AtomId, long long>> atoms = distinct_atoms(poly);
  if (depth < kMaxRecDepth && poly.size() >= 2) {
    if (const auto root = extract_square_root(poly, budget)) {
      // Quadrado perfeito (inclusive univariado: (x²+x)²+2(x²+x)+1 ->
      // (x²+x+1)², que a varredura de raízes racionais não refatora).
      FactorPiecesOutcome inner = recurse_factor(*root, budget, work, depth + 1);
      for (FactorPiece& piece : inner.pieces) piece.exponent *= 2;
      return inner;
    }
  }
  if (atoms.size() == 1) {
    return univariate_factor(poly, atoms.front().first, budget, work);
  }
  if (depth < kMaxRecDepth) {
    if (const auto root = extract_square_root(poly, budget)) {
      // Quadrado perfeito: fatora a raiz e dobra as multiplicidades.
      FactorPiecesOutcome inner = recurse_factor(*root, budget, work, depth + 1);
      for (FactorPiece& piece : inner.pieces) piece.exponent *= 2;
      return inner;
    }
    if (const auto sq = try_diff_squares(poly)) {
      // Ambas as metades são sempre exploradas, mesmo após truncamento/motivo da primeira.
      FactorPiecesOutcome outcome;
      FactorPiecesOutcome plus = recurse_factor(diff_plus(*sq), budget, work, depth + 1);
      outcome.pieces.insert(outcome.pieces.end(), std::make_move_iterator(plus.pieces.begin()),
                            std::make_move_iterator(plus.pieces.end()));
      outcome.truncated = outcome.truncated || plus.truncated;
      outcome.abort = first_abort(outcome.abort, plus.abort);
      FactorPiecesOutcome minus = recurse_factor(diff_minus(*sq), budget, work, depth + 1);
      outcome.pieces.insert(outcome.pieces.end(), std::make_move_iterator(minus.pieces.begin()),
                            std::make_move_iterator(minus.pieces.end()));
      outcome.truncated = outcome.truncated || minus.truncated;
      outcome.abort = first_abort(outcome.abort, minus.abort);
      return outcome;
    }
    if (const auto cubes = try_cubes(poly, budget, work, depth)) return *cubes;
  }
  FactorPiecesOutcome outcome;
  outcome.pieces.push_back({poly, 1});   // irredutível sobre Q dentro deste escopo: forma honesta
  return outcome;
}

/**
 * @details Mescla peças fatoradas idênticas somando suas multiplicidades.
 * @param pieces Peças fatoradas recebidas.
 * @return Lista com uma peça por polinômio distinto, preservando a ordem de primeira aparição.
 */
std::vector<FactorPiece> merge_multiplicities(const std::vector<FactorPiece>& pieces) {   // [CONSTREF] só lê
  std::vector<FactorPiece> merged;
  for (const FactorPiece& piece : pieces) {
    bool seen = false;
    for (FactorPiece& existing : merged)
      if (existing.poly == piece.poly) { existing.exponent += piece.exponent; seen = true; break; }
    if (!seen) merged.push_back(piece);
  }
  return merged;
}

}  // namespace

/**
 * @details Calcula o conteúdo de Gauss de um polinômio canônico.
 * @param poly Polinômio consultado.
 * @return Conteúdo racional positivo para polinômio não nulo.
 */
Rational content_of(const CanonPoly& poly) { return poly_constant_content(poly); }

/**
 * @details Escala todos os coeficientes de um polinômio canônico.
 * @param poly Polinômio escalado.
 * @param factor Fator racional aplicado.
 * @return Polinômio com coeficientes multiplicados pelo fator.
 */
CanonPoly scale_poly(const CanonPoly& poly, const Rational& factor) {
  CanonPoly out;
  for (const auto& entry : poly) out.emplace(entry.first, canon_rat_mul(entry.second, factor));
  return out;
}

/**
 * @details Calcula o inverso multiplicativo de um racional.
 * @param r Racional invertido.
 * @return 1/r.
 * @note Pré-condição: r != 0, garantido pelo chamador.
 */
Rational reciprocal(const Rational& r) { return reciprocal_of(r); }

/**
 * @details Escala um coeficiente racional por um fator racional.
 * @param coeff Coeficiente escalado.
 * @param factor Fator aplicado.
 * @return Produto dos dois racionais.
 */
Rational scale_coefficient(const Rational& coeff, const Rational& factor) {
  return canon_rat_mul(coeff, factor);
}

/**
 * @details Canonicaliza uma expressão em polinômio com registro de átomos.
 * @param expr Expressão canonicalizada.
 * @param assumptions Hipóteses da canonicalização.
 * @return NormalizedPolynomial quando canonicalizável dentro do orçamento; nullopt caso contrário.
 */
std::optional<NormalizedPolynomial> normalize(const Expression& expr, const Assumptions& assumptions) {
  CanonBudget budget{kDefaultBudget};
  CanonAtoms atoms;
  const auto poly = canon_polynomial(expr, assumptions, budget, &atoms);
  if (!poly) return std::nullopt;
  NormalizedPolynomial out{*poly, std::move(atoms)};
  return out;
}

/**
 * @details Reconstrói a expressão concreta de um polinômio canônico por grau decrescente.
 * @param poly Polinômio reconstruído.
 * @param atoms Registro de átomos.
 * @return Expressão reconstruída; Expression nula quando uma chave de átomo não está no registro.
 */
std::optional<Expression> rebuild(const CanonPoly& poly, const CanonAtoms& atoms) {
  // Renderização canônica por GRAU DECRESCENTE (prioridade): sin^3 antes de sin^2,
  // x^2 + 2*x + 1 — a forma que o matcher/unify e a leitura humana esperam.
  return canon_render(poly, atoms, CanonRenderOrder::DegreeDesc);
}

/**
 * @details Mapeia um FactorRefusal para o FailureKind normativo (E-01).
 * @param refusal Recusa de fatoração mapeada.
 * @return None para busca completa; NotSupported para NotApplicable; BudgetExhausted
 * para corte de orçamento; Incomplete para parcial de domínio.
 */
FailureKind failure_kind_of(FactorRefusal refusal) {
  switch (refusal) {
    case FactorRefusal::None: return FailureKind::None;
    case FactorRefusal::NotApplicable: return FailureKind::NotSupported;
    case FactorRefusal::BudgetExhausted: return FailureKind::BudgetExhausted;
    case FactorRefusal::DomainLimit: return FailureKind::Incomplete;
  }
  return FailureKind::NotSupported;
}

/**
 * @details Fatora um polinômio canônico sobre Q por conteúdo, raízes racionais e diferença de quadrados.
 * @param poly Polinômio fatorado.
 * @param budget Orçamento consumido.
 * @return FactorOutcome com result+complete em busca completa; result parcial com
 * refusal DomainLimit / failure Incomplete em limite de domínio; result ausente com
 * refusal BudgetExhausted / failure BudgetExhausted em corte de orçamento; e
 * refusal NotApplicable para polinômio nulo.
 * @note Limites não orçamentários devolvem a forma remanescente como irredutível,
 * marcada como parcial (complete == false) em vez de disfarçada de completa.
 */
FactorOutcome factorize_outcome(const CanonPoly& poly, CanonBudget& budget) {
  if (canon_is_zero(poly)) {
    FactorOutcome outcome;
    outcome.refusal = FactorRefusal::NotApplicable;
    outcome.failure = failure_kind_of(outcome.refusal);
    return outcome;
  }
  FactorResult result;
  const auto [content, primitive] = split_content_and_primitive(poly);
  result.content = content;
  const bool unit = primitive.size() == 1 && primitive.begin()->first.empty() &&
                    primitive.begin()->second.is_one();
  if (unit) {
    FactorOutcome outcome;
    outcome.result = result;
    outcome.complete = true;
    return outcome;
  }
  ScanWorkAccount work;   // [SHC-231] one account per whole factorization scan, all stages
  const FactorPiecesOutcome factored = recurse_factor(primitive, budget, work, 0);
  const std::vector<FactorPiece>& pieces = factored.pieces;
  const bool truncated = factored.truncated;
  const FailureDetail abort = factored.abort;
  FactorOutcome outcome;
  if (truncated) {
    // [ALG-BUDGET-PARTIAL / COR-02] busca interrompida POR ORÇAMENTO nunca se publica como
    // fatoração completa: ausência tipada (BudgetExhausted) e o consumidor cai na identidade
    // fiel (factor/trig_factor já mapeiam ausência -> entrada intacta). Ausência > palpite.
    // O motivo nomeado de abort (quando há, ex. divisor/candidate cap) viaja em `reason`;
    // cortes puros por canon_budget_spend não têm motivo nomeado (nullptr).
    outcome.refusal = FactorRefusal::BudgetExhausted;
    outcome.failure = failure_kind_of(outcome.refusal);
    outcome.reason = abort;
    return outcome;
  }
  result.pieces = merge_multiplicities(pieces);
  outcome.result = result;
  if (abort != FailureDetail::None) {
    // Limite de domínio (coefficient_outside_long_long / degree_ceiling_exceeded): a forma
    // remanescente foi publicada como irredutível, mas a busca não é completa — parcial
    // nomeada (Incomplete), nunca sucesso disfarçado.
    outcome.refusal = FactorRefusal::DomainLimit;
    outcome.failure = failure_kind_of(outcome.refusal);
    outcome.reason = abort;
    outcome.complete = false;
    return outcome;
  }
  outcome.complete = true;
  return outcome;
}

/**
 * @details Fatora um polinômio canônico sobre Q (face legada de compatibilidade).
 * @param poly Polinômio fatorado.
 * @param budget Orçamento consumido.
 * @param abort_reason Destino opcional do primeiro motivo nomeado de interrupção não orçamentária.
 * @return FactorResult com conteúdo e peças; nullopt para polinômio nulo ou busca interrompida por orçamento.
 * @note Wrapper fino sobre factorize_outcome(): preserva byte-a-byte a semântica legada
 * (result presente em limite de domínio, com *abort_reason nomeado; nullopt sem tocar
 * *abort_reason para polinômio nulo; nullopt com *abort_reason = motivo nomeado ou
 * nullptr em corte de orçamento).
 */
std::optional<FactorResult> factorize(const CanonPoly& poly, CanonBudget& budget,
                                      FailureDetail* abort_reason) {
  const FactorOutcome outcome = factorize_outcome(poly, budget);
  if (outcome.refusal == FactorRefusal::NotApplicable) return std::nullopt;
  if (abort_reason != nullptr) *abort_reason = outcome.reason;
  if (!outcome.result) return std::nullopt;
  return *outcome.result;
}

}  // namespace ef
}  // namespace symmath

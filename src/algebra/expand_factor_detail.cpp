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

#include <cstddef>
#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace symmath {
namespace ef {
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
// family: fail_scan marks budget truncation plus a named abort literal. The VALUE below is a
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

bool scan_work_spend(ScanWorkAccount& account, std::size_t units) {
  if (account.used > account.limit || units > account.limit - account.used) return false;
  account.used += units;
  return true;
}

// --- Aritmética racional escalar (exata; o construtor de Rational já pré-reduz) --------------

Rational rr(long long value) { return Rational(value); }

// Records the first named scan-abort reason; first abort wins [SHC-195].
void mark_abort(const char** slot, const char* reason) {
  if (slot != nullptr && *slot == nullptr) *slot = reason;
}

// Divisão exata em rationais: versão ÚNICA é canon_rat_div (poly_canon). A cópia local
// (mesmo corpo) foi removida — chamadores garantem divisor != 0 (q > 0 / r != 0) e tratam o
// nullopt inalcançável como recusa honesta, nunca como palpite.
Rational reciprocal_of(const Rational& r) { return Rational(r.denominator(), r.numerator()); }

// --- Raiz quadrada exata de Inteiro >= 0 (Newton inteira; sem ponto flutuante) ---------------

Integer isqrt_floor(const Integer& n) {
  if (n.is_zero()) return Integer();
  Integer x = Integer(2).pow(static_cast<unsigned>(n.bit_length() / 2));  // x >= raiz real
  while (true) {
    const Integer next = (x + n / x) / Integer(2);
    if (!(next < x)) break;
    x = next;
  }
  while (x * x > n) x = x - Integer(1);          // correções finais exatas
  while ((x + Integer(1)) * (x + Integer(1)) <= n) x = x + Integer(1);
  return x;
}

bool int_square_root(const Integer& n, Integer* out) {
  const Integer root = isqrt_floor(n);
  if (root * root != n) return false;
  *out = root;
  return true;
}

// Quadrado perfeito racional: fração reduzida => numerador E denominador quadrados perfeitos.
bool rat_square_root(const Rational& r, Rational* out) {
  if (r.sign() <= 0) return false;
  Integer rn, rd;
  if (!int_square_root(r.numerator(), &rn)) return false;
  if (!int_square_root(r.denominator(), &rd)) return false;
  *out = Rational(rn, rd);
  return true;
}

// --- Conteúdo de Gauss e escala ------------------------------------------------
CanonPoly negate_poly(const CanonPoly& poly) {
  CanonPoly out;
  for (const auto& entry : poly) out.emplace(entry.first, canon_rat_neg(entry.second));
  return out;
}

long long mono_degree(const MonoKey& mono) {
  long long total = 0;
  for (const auto& pair : mono) total += pair.second;
  return total;
}

// Ordem canônica-local de "líder": grau total descendente; empate prefere coeficiente positivo
// (evita gerar conteúdo -1 artificial em formas simétricas como x²−y²), depois lexicográfica.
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

const CanonPoly::value_type* select_leader(const CanonPoly& poly) {
  const CanonPoly::value_type* leader = nullptr;
  for (auto it = poly.begin(); it != poly.end(); ++it)
    if (leader == nullptr || leader_is_replaced_by(*leader, *it)) leader = &*it;
  return leader;
}

void split_content_and_primitive(const CanonPoly& poly, Rational* content, CanonPoly* primitive) {
  const Rational c = content_of(poly);
  *content = c;
  *primitive = scale_poly(poly, reciprocal_of(c));
  // Convenção de sinal: o coeficiente do monômio líder fica positivo; o sinal vive no conteúdo.
  const CanonPoly::value_type* lead = select_leader(*primitive);
  if (lead != nullptr && lead->second.sign() < 0) {
    *content = canon_rat_neg(*content);
    *primitive = negate_poly(*primitive);
  }
}

// --- Reconstrução concreta a partir do CanonPoly ----------------------------------------------



// --- Forma densa univariada -------------------------------------------------------------------

// [POLÍTICA-STRINGS docs/politica_strings.md] átomos distintos por ID internado, devolvidos na
// ORDEM LÉXICA histórica (atom_key_less ≡ operador< das strings — determinismo de escolha da
// variável univariada preservado byte-a-byte; sem materializar texto).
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

// Projeta CanonPoly -> vetor denso de coeficientes na variável `atom`; false se há outro átomo ou
// grau acima do teto (limites honestos do varredor de raízes).
bool to_dense(const CanonPoly& poly, AtomId atom, std::vector<Rational>* out) {
  long long max_exponent = 0;
  for (const auto& entry : poly) {
    long long position = 0;   // monômio constante (chave vazia) vive no índice 0
    for (const auto& pair : entry.first) {
      if (pair.first == atom)   // [POLÍTICA-STRINGS] comparação por id (igualdade unívoca)
        position = pair.second;
      else
        return false;   // multivariado: este caminho é univariado puro
    }
    if (position > kMaxFactorDegree) return false;
    if (static_cast<std::size_t>(position + 1) > out->size())
      out->resize(static_cast<std::size_t>(position + 1));
    (*out)[static_cast<std::size_t>(position)] = entry.second;
    if (position > max_exponent) max_exponent = position;
  }
  out->resize(static_cast<std::size_t>(max_exponent) + 1);
  return !out->empty();
}

CanonPoly canon_from_dense(AtomId atom, const std::vector<Rational>& coeffs) {
  CanonPoly poly;
  for (std::size_t i = 0; i < coeffs.size(); ++i) {
    if (coeffs[i].is_zero()) continue;
    poly.emplace(i == 0 ? MonoKey{} : MonoKey{{atom, static_cast<std::uint32_t>(i)}},
                 coeffs[i]);   // [POLÍTICA-STRINGS] id transportado direto
  }
  return poly;
}

void strip_trailing_zeros(std::vector<Rational>* coeffs) {
  while (!coeffs->empty() && coeffs->back().is_zero()) coeffs->pop_back();
}

Rational horner(const std::vector<Rational>& coeffs, const Rational& x) {
  Rational acc;   // zero
  for (auto it = coeffs.rbegin(); it != coeffs.rend(); ++it) acc = canon_rat_add(canon_rat_mul(acc, x), *it);
  return acc;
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

  void start(long long value) {
    m = value;
    i = 1;
    head = 0;
    used = 0;
    emitted.clear();
    failed = false;
  }

  // Replays the generated prefix without regenerating: legacy reuses each full list once per
  // sign pass and once per p; generation cost is charged only when newly generated.
  void rewind() { head = 0; }

  bool next(long long* out) {
    if (head < emitted.size()) {
      *out = emitted[head++];
      return true;
    }
    while (i <= m / i) {
      if (used >= kDivisorEnumerationUnits) {
        failed = true;   // teto declarado de geração estourado [SHC-196]
        return false;
      }
      ++used;
      if (m % i == 0) {
        emitted.push_back(i);
        if (i != m / i) emitted.push_back(m / i);
        ++i;
        *out = emitted[head++];
        return true;
      }
      ++i;
    }
    return false;
  }
};

// Finalizes a scan interruption through the two honest channels: the budget-truncation flag
// (ALG-BUDGET-PARTIAL) plus the named abort literal (SHC-195/SHC-196).
void fail_scan(bool* truncated, const char** abort, const char* reason) {
  if (truncated != nullptr) *truncated = true;
  mark_abort(abort, reason);
}

// Cap verdict over GENERATED PREFIXES: prefix sizes never exceed the legacy full-list sizes,
// so a crossing here implies the legacy final-size check would have aborted too
// (verdict-equivalent for the abort decision itself).
bool candidate_cap_crossed(const DivisorCursor& pc, const DivisorCursor& qc) {
  return static_cast<std::size_t>(pc.emitted.size()) * qc.emitted.size() * 2 >
         static_cast<std::size_t>(kMaxRootCandidates);
}

enum class RootScanVerdict { Found, NotFound, Interrupted };

// One sign pass over the two divisor streams, preserving the legacy nesting order
// (sign outermost, then p, then q). Returns Found with *pq set, NotFound when the p-stream
// ends naturally, or Interrupted with the failing class named through the honest channels.
RootScanVerdict run_sign_pass(const std::vector<Rational>& trimmed, int sign, DivisorCursor& pc,
                              DivisorCursor& qc, CanonBudget& budget, ScanWorkAccount& work,
                              std::pair<long long, long long>* pq, bool* truncated,
                              const char** abort) {
  for (;;) {
    long long p = 0;
    if (!pc.next(&p)) {
      if (pc.failed) {
        fail_scan(truncated, abort, "divisor_enumeration_over_budget");
        return RootScanVerdict::Interrupted;
      }
      return RootScanVerdict::NotFound;
    }
    qc.rewind();   // legacy nesting: every p replays the full q list
    long long q = 0;
    while (qc.next(&q)) {
      if (candidate_cap_crossed(pc, qc)) {
        mark_abort(abort, "root_candidate_cap_exceeded");   // [SHC-195] named count-cap class
        return RootScanVerdict::Interrupted;
      }
      if (!canon_budget_spend(budget, 1)) {
        if (truncated != nullptr) *truncated = true;   // corte por orçamento ≠ ausência de raiz
        return RootScanVerdict::Interrupted;
      }
      // [SHC-231] Cross-stage work ceiling via DYNAMIC charging inside the evaluation itself:
      // exceeding the declared total binds every stage together through the named channel family.
      // [SHC-231] Cross-stage ceiling: each tested candidate spends its current polynomial degree;
      // exceeding the declared total yields the SAME honest channels as every sibling cut.
      if (!scan_work_spend(work, trimmed.size())) {
        fail_scan(truncated, abort, "total_scan_work_over_budget");
        return RootScanVerdict::Interrupted;
      }
      const auto root_opt = canon_rat_div(rr(static_cast<long long>(sign) * p), rr(q));
      if (!root_opt) return RootScanVerdict::Interrupted;  // q > 0 por construção: inalcançável
      const Rational root = *root_opt;
      if (horner(trimmed, root).is_zero()) {
        *pq = {sign * p, q};
        return RootScanVerdict::Found;
      }
    }
    if (qc.failed) {
      fail_scan(truncated, abort, "divisor_enumeration_over_budget");
      return RootScanVerdict::Interrupted;
    }
  }
}

// Teorema da raiz racional: p | termo constante, q | coeficiente líder (coeficientes inteiros).
// `truncated` (opcional) registra que a varredura MORREU POR ORÇAMENTO antes de concluir —
// distinto de "não há raiz": quem chama não pode publicar a forma remanescente como completa.
// [SHC-195] `abort` (opcional) names the non-budget abort class that stopped the scan early.
bool find_rational_root(const std::vector<Rational>& coeffs, CanonBudget& budget,
                        ScanWorkAccount& work, std::pair<long long, long long>* pq,
                        bool* truncated = nullptr, const char** abort = nullptr) {
  std::vector<Rational> trimmed = coeffs;
  strip_trailing_zeros(&trimmed);
  if (trimmed.empty()) return false;
  if (trimmed.front().is_zero()) { *pq = {0, 1}; return true; }
  for (const Rational& coeff : trimmed)
    if (!coeff.is_integer()) return false;   // limite honesto: varredor exige inteiros
  const Integer a0 = trimmed.front().numerator();
  const Integer an = trimmed.back().numerator();
  if (!a0.fits_long_long() || !an.fits_long_long()) {
    mark_abort(abort, "coefficient_outside_long_long");   // [SHC-195] named wall class
    return false;
  }
  DivisorCursor pc;   // p-stream over |constant term|
  DivisorCursor qc;   // q-stream over leading coefficient
  pc.start(a0.abs().to_long_long());
  qc.start(an.to_long_long());
  for (const int sign : {1, -1}) {
    pc.rewind();
    qc.rewind();
    const RootScanVerdict verdict =
        run_sign_pass(trimmed, sign, pc, qc, budget, work, pq, truncated, abort);
    if (verdict == RootScanVerdict::Found) return true;
    if (verdict == RootScanVerdict::Interrupted) return false;   // stops the whole scan
  }
  return false;
}

// Divisão sintética exata pelo fator linear (q*x - p); resto não nulo => falso.
bool divide_linear(const std::vector<Rational>& coeffs, long long q, long long p,
                   std::vector<Rational>* out) {
  const long long n = static_cast<long long>(coeffs.size()) - 1;
  if (n < 1) return false;
  std::vector<Rational> quotient(static_cast<std::size_t>(n));
  const Rational qr = rr(q);
  const auto top_opt = canon_rat_div(coeffs[static_cast<std::size_t>(n)], qr);
  if (!top_opt) return false;  // q != 0 por construção: inalcançável
  quotient[static_cast<std::size_t>(n - 1)] = *top_opt;
  for (long long k = n - 1; k >= 1; --k) {
    const auto idx = static_cast<std::size_t>(k);
    const auto stepped_opt =
        canon_rat_div(canon_rat_add(coeffs[idx], canon_rat_mul(rr(p), quotient[idx])), qr);
    if (!stepped_opt) return false;  // inalcançável (q != 0)
    quotient[idx - 1] = *stepped_opt;
  }
  if (!canon_rat_add(coeffs[0], canon_rat_mul(rr(p), quotient[0])).is_zero()) return false;
  *out = quotient;
  return true;
}

// --- Diferença de quadrados (dois termos, ambos monômios quadrados perfeitos) -----------------

struct SquarePair {
  MonoKey left;
  Rational left_coeff;
  MonoKey right;
  Rational right_coeff;
};

bool square_monomial(const MonoKey& mono, const Rational& coeff, MonoKey* half, Rational* root) {
  *half = mono;
  for (auto& pair : *half) {
    if (pair.second % 2 != 0) return false;
    pair.second /= 2;
  }
  return rat_square_root(coeff, root);
}

bool try_diff_squares(const CanonPoly& poly, SquarePair* out) {
  if (poly.size() != 2) return false;
  const CanonPoly::value_type* positive = nullptr;
  const CanonPoly::value_type* negative = nullptr;
  for (auto it = poly.begin(); it != poly.end(); ++it) {
    if (it->second.sign() > 0)
      positive = &*it;
    else if (it->second.sign() < 0)
      negative = &*it;
    else
      return false;
  }
  if (positive == nullptr || negative == nullptr) return false;
  Rational lc, rc;
  if (!square_monomial(positive->first, positive->second, &out->left, &lc)) return false;
  // o termo negativo entra como (−v²): a raiz é de|magnitude|; o sinal vive em diff_minus.
  const Rational magnitude = canon_rat_neg(negative->second);
  if (!square_monomial(negative->first, magnitude, &out->right, &rc)) return false;
  out->left_coeff = lc;
  out->right_coeff = rc;
  return true;
}

CanonPoly diff_plus(const SquarePair& sq) {
  CanonPoly poly;
  poly.emplace(sq.left, sq.left_coeff);
  poly.emplace(sq.right, sq.right_coeff);
  return poly;
}

CanonPoly diff_minus(const SquarePair& sq) {
  CanonPoly poly;
  poly.emplace(sq.left, sq.left_coeff);
  poly.emplace(sq.right, canon_rat_neg(sq.right_coeff));
  return poly;
}

// --- Recursão de fatoração ---------------------------------------------------------------------

CanonPoly linear_piece(AtomId atom, long long q, long long p) {
  CanonPoly piece;   // q*x - p (forma inteira primitiva; gcd(p,q)=1 por construção dos divisores)
  piece.emplace(MonoKey{{atom, 1u}}, rr(q));   // [POLÍTICA-STRINGS] id transportado direto
  piece.emplace(MonoKey{}, rr(-p));
  return piece;
}

void univariate_factor(const CanonPoly& poly, AtomId atom, CanonBudget& budget,
                       ScanWorkAccount& work, std::vector<FactorPiece>* pieces, bool* truncated,
                       const char** abort = nullptr) {
  std::vector<Rational> coeffs;
  if (!to_dense(poly, atom, &coeffs)) {
    mark_abort(abort, "degree_ceiling_exceeded");   // [SHC-195] named degree-wall class
    pieces->push_back({poly, 1});
    return;
  }
  // Fator puro x^low primeiro: o deslocamento NÃO pode ser descartado (x³+x = x·(x²+1)).
  long long low = 0;
  while (low < static_cast<long long>(coeffs.size()) && coeffs[static_cast<std::size_t>(low)].is_zero()) ++low;
  if (low > 0) {
    CanonPoly pure_var;
    pure_var.emplace(MonoKey{{atom, static_cast<std::uint32_t>(low)}},
                     Rational(static_cast<long long>(1)));   // [POLÍTICA-STRINGS] id direto
    pieces->push_back({pure_var, 1});
    coeffs.erase(coeffs.begin(), coeffs.begin() + low);
  }
  while (true) {
    strip_trailing_zeros(&coeffs);
    if (coeffs.size() <= 2) break;                          // linear: converge honestamente
    if (!canon_budget_spend(budget, 1)) {                   // corte por orçamento: declara-se
      if (truncated != nullptr) *truncated = true;
      break;
    }
    std::pair<long long, long long> pq;
    if (!find_rational_root(coeffs, budget, work, &pq, truncated, abort)) break;   // sem raiz OU corte: para
    pieces->push_back({linear_piece(atom, pq.second, pq.first), 1});
    std::vector<Rational> next;
    if (!divide_linear(coeffs, pq.second, pq.first, &next)) break;     // defensivo: nunca ocorre
    coeffs.swap(next);
    // Sem strip de frente aqui: se o quociente começar com zero, find_rational_root devolve
    // raiz 0 e o laço trata — sem nunca descartar expoentes silenciosamente.
  }
  const CanonPoly remainder = canon_from_dense(atom, coeffs);
  if (!remainder.empty()) pieces->push_back({remainder, 1});
}

void recurse_factor(const CanonPoly& poly, CanonBudget& budget, ScanWorkAccount& work,
                    std::vector<FactorPiece>* pieces,
                    int depth, bool* truncated, const char** abort = nullptr) {
  if (canon_is_zero(poly)) return;
  const std::vector<std::pair<AtomId, long long>> atoms = distinct_atoms(poly);
  if (atoms.size() == 1) {
    univariate_factor(poly, atoms.front().first, budget, work, pieces, truncated, abort);
    return;
  }
  SquarePair sq;
  if (depth < kMaxRecDepth && try_diff_squares(poly, &sq)) {
    recurse_factor(diff_plus(sq), budget, work, pieces, depth + 1, truncated, abort);
    recurse_factor(diff_minus(sq), budget, work, pieces, depth + 1, truncated, abort);
    return;
  }
  pieces->push_back({poly, 1});   // irredutível sobre Q dentro deste escopo: forma honesta
}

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

Rational content_of(const CanonPoly& poly) {
  Integer common(1);
  for (const auto& entry : poly)
    common = common / igcd(common, entry.second.denominator()) * entry.second.denominator();
  Integer numer;
  for (const auto& entry : poly) {
    const Integer scaled = entry.second.numerator() * (common / entry.second.denominator());
    numer = igcd(numer, scaled);
  }
  return Rational(numer, common);
}

CanonPoly scale_poly(const CanonPoly& poly, const Rational& factor) {
  CanonPoly out;
  for (const auto& entry : poly) out.emplace(entry.first, canon_rat_mul(entry.second, factor));
  return out;
}

Rational reciprocal(const Rational& r) { return reciprocal_of(r); }

Rational scale_coefficient(const Rational& coeff, const Rational& factor) {
  return canon_rat_mul(coeff, factor);
}

std::optional<NormalizedPolynomial> normalize(const Expression& expr, const Assumptions& assumptions) {
  CanonBudget budget{kDefaultBudget};
  CanonAtoms atoms;
  const auto poly = canon_polynomial(expr, assumptions, budget, &atoms);
  if (!poly) return std::nullopt;
  NormalizedPolynomial out{*poly, std::move(atoms)};
  return out;
}

Expression rebuild(const CanonPoly& poly, const CanonAtoms& atoms) {
  // Renderização canônica por GRAU DECRESCENTE (prioridade): sin^3 antes de sin^2,
  // x^2 + 2*x + 1 — a forma que o matcher/unify e a leitura humana esperam.
  const std::optional<Expression> rendered = canon_render(poly, atoms, CanonRenderOrder::DegreeDesc);
  return rendered ? *rendered : Expression();
}

std::optional<FactorResult> factorize(const CanonPoly& poly, CanonBudget& budget,
                                      const char** abort_reason) {
  FactorResult result;
  if (canon_is_zero(poly)) return std::nullopt;
  CanonPoly primitive;
  split_content_and_primitive(poly, &result.content, &primitive);
  const bool unit = primitive.size() == 1 && primitive.begin()->first.empty() &&
                    primitive.begin()->second.is_one();
  if (!unit) {
    std::vector<FactorPiece> pieces;
    bool truncated = false;
    const char* abort = nullptr;
    ScanWorkAccount work;   // [SHC-231] one account per whole factorization scan, all stages
    recurse_factor(primitive, budget, work, &pieces, 0, &truncated, &abort);
    // [SHC-195] The named abort class (if any) is published through the optional channel even
    // on the truncation path below, so the report sibling can name budget-class cuts too.
    if (abort_reason != nullptr) *abort_reason = abort;
    // [ALG-BUDGET-PARTIAL / COR-02] busca interrompida POR ORÇAMENTO nunca se publica como
    // fatoração completa: devolve-se AUSÊNCIA estruturada e o consumidor cai na identidade
    // fiel (factor/trig_factor já mapeiam nullopt -> entrada intacta). Ausência > palpite.
    if (truncated) return std::nullopt;
    result.pieces = merge_multiplicities(pieces);
  }
  return result;
}

}  // namespace ef
}  // namespace symmath
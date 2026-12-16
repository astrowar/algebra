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
#include "algebra/expand_factor_detail.hpp"

#include <cstddef>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace symmath {
namespace ef {
namespace {

constexpr long long kMaxFactorDegree = 512;     // grau máximo honesto para varrer raízes
constexpr long long kMaxRootCandidates = 4096;  // teto de candidatos por estágio de try-division
constexpr int kMaxRecDepth = 8;                 // profundidade máxima da recursão de diferenças

// --- Aritmética racional escalar (exata; o construtor de Rational já pré-reduz) --------------

Rational rr(long long value) { return Rational(value); }

// Records the first named scan-abort reason; first abort wins [SHC-195].
void mark_abort(const char** slot, const char* reason) {
  if (slot != nullptr && *slot == nullptr) *slot = reason;
}

// Divisão exata em rationais; pressupõe divisor != 0 (chamadores garantem q > 0 / r != 0).
Rational rat_div(const Rational& a, const Rational& b) {
  return Rational(a.numerator() * b.denominator(), a.denominator() * b.numerator());
}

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

std::map<std::string, long long> distinct_atoms(const CanonPoly& poly) {
  std::map<std::string, long long> atoms;
  for (const auto& entry : poly)
    for (const auto& pair : entry.first)
      if (pair.second > 0) atoms[pair.first] += pair.second;
  return atoms;
}

// Projeta CanonPoly -> vetor denso de coeficientes na variável `atom`; false se há outro átomo ou
// grau acima do teto (limites honestos do varredor de raízes).
bool to_dense(const CanonPoly& poly, const std::string& atom, std::vector<Rational>* out) {
  long long max_exponent = 0;
  for (const auto& entry : poly) {
    long long position = 0;   // monômio constante (chave vazia) vive no índice 0
    for (const auto& pair : entry.first) {
      if (pair.first == atom)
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

CanonPoly canon_from_dense(const std::string& atom, const std::vector<Rational>& coeffs) {
  CanonPoly poly;
  for (std::size_t i = 0; i < coeffs.size(); ++i) {
    if (coeffs[i].is_zero()) continue;
    poly.emplace(i == 0 ? MonoKey{} : MonoKey{{atom, static_cast<int>(i)}}, coeffs[i]);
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

// Divisores positivos de m >= 1 (triangular; m vem de coeficiente que cabe em long long).
std::vector<long long> divisors(long long m) {
  std::vector<long long> result;
  for (long long i = 1; i <= m / i; ++i)
    if (m % i == 0) {
      result.push_back(i);
      if (i != m / i) result.push_back(m / i);
    }
  return result;
}

// Teorema da raiz racional: p | termo constante, q | coeficiente líder (coeficientes inteiros).
// `truncated` (opcional) registra que a varredura MORREU POR ORÇAMENTO antes de concluir —
// distinto de "não há raiz": quem chama não pode publicar a forma remanescente como completa.
// [SHC-195] `abort` (opcional) names the non-budget abort class that stopped the scan early.
bool find_rational_root(const std::vector<Rational>& coeffs, CanonBudget& budget,
                        std::pair<long long, long long>* pq, bool* truncated = nullptr,
                        const char** abort = nullptr) {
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
  const std::vector<long long> dp = divisors(a0.abs().to_long_long());
  const std::vector<long long> dq = divisors(an.to_long_long());
  if (dp.size() * dq.size() * 2 > static_cast<std::size_t>(kMaxRootCandidates)) {
    mark_abort(abort, "root_candidate_cap_exceeded");   // [SHC-195] named count-cap class
    return false;
  }
  for (const int sign : {1, -1})
    for (const long long p : dp)
      for (const long long q : dq) {
        if (!canon_budget_spend(budget, 1)) {
          if (truncated != nullptr) *truncated = true;   // corte por orçamento ≠ ausência de raiz
          return false;
        }
        const Rational root = rat_div(rr(static_cast<long long>(sign) * p), rr(q));
        if (horner(trimmed, root).is_zero()) { *pq = {sign * p, q}; return true; }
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
  quotient[static_cast<std::size_t>(n - 1)] = rat_div(coeffs[static_cast<std::size_t>(n)], qr);
  for (long long k = n - 1; k >= 1; --k) {
    const auto idx = static_cast<std::size_t>(k);
    const Rational stepped = rat_div(canon_rat_add(coeffs[idx], canon_rat_mul(rr(p), quotient[idx])), qr);
    quotient[idx - 1] = stepped;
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

CanonPoly linear_piece(const std::string& atom, long long q, long long p) {
  CanonPoly piece;   // q*x - p (forma inteira primitiva; gcd(p,q)=1 por construção dos divisores)
  piece.emplace(MonoKey{{atom, 1}}, rr(q));
  piece.emplace(MonoKey{}, rr(-p));
  return piece;
}

void univariate_factor(const CanonPoly& poly, const std::string& atom, CanonBudget& budget,
                       std::vector<FactorPiece>* pieces, bool* truncated,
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
    pure_var.emplace(MonoKey{{atom, static_cast<int>(low)}}, Rational(static_cast<long long>(1)));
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
    if (!find_rational_root(coeffs, budget, &pq, truncated, abort)) break;   // sem raiz OU corte: para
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

void recurse_factor(const CanonPoly& poly, CanonBudget& budget, std::vector<FactorPiece>* pieces,
                    int depth, bool* truncated, const char** abort = nullptr) {
  if (canon_is_zero(poly)) return;
  const std::map<std::string, long long> atoms = distinct_atoms(poly);
  if (atoms.size() == 1) {
    univariate_factor(poly, atoms.begin()->first, budget, pieces, truncated, abort);
    return;
  }
  SquarePair sq;
  if (depth < kMaxRecDepth && try_diff_squares(poly, &sq)) {
    recurse_factor(diff_plus(sq), budget, pieces, depth + 1, truncated, abort);
    recurse_factor(diff_minus(sq), budget, pieces, depth + 1, truncated, abort);
    return;
  }
  pieces->push_back({poly, 1});   // irredutível sobre Q dentro deste escopo: forma honesta
}

std::vector<FactorPiece> merge_multiplicities(std::vector<FactorPiece> pieces) {
  std::vector<FactorPiece> merged;
  for (FactorPiece& piece : pieces) {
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
  // Renderização única: poly_canon::canon_render na ordem histórica deste módulo (MonoKey).
  const std::optional<Expression> rendered = canon_render(poly, atoms, CanonRenderOrder::AtomKey);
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
    recurse_factor(primitive, budget, &pieces, 0, &truncated, &abort);
    // [ALG-BUDGET-PARTIAL / COR-02] busca interrompida POR ORÇAMENTO nunca se publica como
    // fatoração completa: devolve-se AUSÊNCIA estruturada e o consumidor cai na identidade
    // fiel (factor/trig_factor já mapeiam nullopt -> entrada intacta). Ausência > palpite.
    if (truncated) return std::nullopt;
    // [SHC-195] non-budget abort classes are reported through the optional channel without
    // changing any legacy return value (the pure APIs keep publishing the honest remainder).
    if (abort_reason != nullptr) *abort_reason = abort;
    result.pieces = merge_multiplicities(pieces);
  }
  return result;
}

}  // namespace ef
}  // namespace symmath
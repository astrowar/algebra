// Autovalores: caminho caracteristico EXATO. O polinomio caracteristico e obtido por
// interpolacao Lagrange sobre avaliacoes det(tI - A) com Bareiss racional (sem segunda verdade:
// tudo em linalg/rat_detail.hpp). Raizes de grau <= 2 saem pelo MESMO machinery do solver
// simbolico (solver/solve_detail.hpp).
// SLD-01: grau >= 3 RACIONAL fecha pelo mesmo charpoly geral -> deflacao Ruffini
// (probe_rational_root/deflate_by_root) -> residuos cubicos/quarticos via cardano_detail
// (bicustrata ou Ferrari com resolvente quadrada). Publicacao somente com prova de residues;
// demais casos seguem ausência honesta documentada na secao SLD-01 abaixo.
// MAT-05: entradas Racional|Symbol ativam o caminho PARAMETRICO de grau <= 2 — raizes via
// Bhaskara parametrico (parametric_quadratic_roots) e autovetores publicados SOMENTE apos prova
// simbolica A*v - lambda*v == 0 (igualdade canonica direta, ou reducao modular s^2 = disc quando
// ha radical). Qualquer falha de prova => ausencia estruturada honesta, nunca palpite.
#include "internal/ast_args.hpp"
#include "symmath/linalg/eigen.hpp"

#include <algorithm>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "internal/poly_canon.hpp"
#include "internal/rat_detail.hpp"
#include "internal/sqrt_detail.hpp"   // [D6-move] shared exact-sqrt primitive (migrated call site)
#include "solver/cardano_detail.hpp"   // SLD-01: deflacao Ruffini + Cardano/Ferrari (REUSO)
#include "solver/solve_detail.hpp"
#include "symmath/core/trap.hpp"
#include "symmath/core/symbol.hpp"      // [SHC-097] symbol_of: leitura do nome-do-texto do binder
#include "symmath/linalg/solve.hpp"    // DEC-51: determinant() e o DONO UNICO da aritmetica de cofator
#include "internal/small_sort.hpp"

namespace symmath {

namespace {

using detail::RatGrid;
using detail::RatVec;

EigenResult unsupported() {
  EigenResult result;
  result.failure = FailureKind::NotSupported;   // grau >= 3 / entrada nao racional: ausencia honesta
  return result;
}

// det(t*I - A) para t inteiro: matriz de entrada racional -> Bareiss exato.
Rational charpoly_at(const RatGrid& matrix, long long t) {
  const std::size_t n = matrix.size();
  RatGrid shifted(n, RatVec(n, Rational{}));
  for (std::size_t row = 0; row < n; ++row)
    for (std::size_t column = 0; column < n; ++column) {
      Rational entry = canon_rat_neg(matrix[row][column]);
      if (row == column) entry = canon_rat_add(entry, Rational{t});
      shifted[row][column] = entry;
    }
  return detail::rat_determinant(shifted).value_or(Rational{});
}

Expression horner_tree(const std::vector<Rational>& coefficients, const Expression& variable) {
  Expression accumulator = canon_rat_expr(coefficients.back());
  for (long long index = static_cast<long long>(coefficients.size()) - 2; index >= 0; --index)
    accumulator = (accumulator * variable)
                  + canon_rat_expr(coefficients[static_cast<std::size_t>(index)]);
  return accumulator;
}

// Autovetor por construcao: para [[a,b],[c,d]] e raiz lambda do polinomio caracteristico,
// (b, lambda - a) satisfaz Av = lambda v quando b != 0; com b = 0 e c != 0 usa-se (lambda - d, c).
// Fato algebrico direto da forma 2x2 — nada de palpite nem verificacao silenciosa.
Vector eigen_vector_2x2(const RatGrid& matrix, const Expression& eigenvalue) {
  if (!matrix[0][1].is_zero())
    return Vector{canon_rat_expr(matrix[0][1]), eigenvalue - canon_rat_expr(matrix[0][0])};
  return Vector{eigenvalue - canon_rat_expr(matrix[1][1]), canon_rat_expr(matrix[1][0])};
}

bool diagonal_matrix(const RatGrid& matrix) {
  return matrix[0][1].is_zero() && matrix[1][0].is_zero();
}

Eigenpair pair_for(const Expression& eigenvalue, long long multiplicity,
                   std::vector<Vector> basis) {
  Eigenpair pair;
  pair.value = eigenvalue;
  pair.algebraic_multiplicity = multiplicity;
  pair.eigenspace_basis = std::move(basis);
  return pair;
}

// Diagonal pura (b = c = 0): autovetores sao os eixos; repeticao total tem espaco todo.
std::vector<Vector> diagonal_basis(const RatVec& diagonal, const Expression& eigenvalue) {
  const bool matches_first = eigenvalue == canon_rat_expr(diagonal[0]);
  if (!matches_first) return {Vector{number(0), number(1)}};
  if (diagonal[0] != diagonal[1]) return {Vector{number(1), number(0)}};
  return {Vector{number(1), number(0)}, Vector{number(0), number(1)}};
}

std::vector<Eigenpair> two_by_two_pairs(const RatGrid& matrix) {
  const auto roots = solver_detail::quadratic_roots(
      Rational{1}, canon_rat_neg(canon_rat_add(matrix[0][0], matrix[1][1])),
      detail::rat_determinant(matrix).value_or(Rational{}));
  const bool repeated = roots.size() == 1;
  std::vector<Eigenpair> pairs;
  for (const Expression& root : roots) {
    std::vector<Vector> basis = diagonal_matrix(matrix)
        ? diagonal_basis({matrix[0][0], matrix[1][1]}, root)
        : std::vector<Vector>{eigen_vector_2x2(matrix, root)};
    pairs.push_back(pair_for(root, repeated ? 2 : 1, std::move(basis)));
  }
  return pairs;
}

// ============ MAT-05 — coeficientes paramétricos (grau <= 2) ============
// Dominio: cada entrada e literal Rational ou Symbol (parametro livre generico/independente).
// Semantica de multiplicity nos casos com parametros livres: valores canonicamente IGUAIS fundem
// em raiz dupla; parametros distintos assume-se independentes (nao ha prova de desigualdade — a
// equivalencia generica e o contrato deste caminho).
// Prova de autovetor A*v - lambda*v == 0 em dois canais:
//   * sem radical no lambda -> igualdade racional canonica (canon_rat_functions_equal), EXATA;
//   * com radical s = sqrt(disc) -> reducao do polinomio residual modulo (s^2 - disc): modulo
//     MONICO em s, resto zero <=> pertinencia ao ideal (sound porque s^2 = disc vale por
//     definicao do no sqrt). Resto nao nulo ou teto de passos => ausencia, nunca palpite.

// [POLÍTICA-STRINGS docs/politica_strings.md] identidade de átomo é o AtomId internado
// (o DONO internal/atom_intern.hpp); nenhum texto transitório neste subsistema.
using AtomKey = AtomId;

bool entry_is_parameter(const Expression& entry) {
  return entry.type() == NodeType::Symbol || entry.type() == NodeType::Rational;
}

bool is_literal_zero(const Expression& value) {
  return value.type() == NodeType::Rational && value.rational_value().is_zero();
}

Expression entry_at(const Matrix& matrix, std::size_t row, std::size_t column) {
  return matrix.try_at(static_cast<long long>(row + 1), static_cast<long long>(column + 1))
      .value_or(Expression());
}

bool canonically_same(const Expression& left, const Expression& right, CanonBudget& budget) {
  const auto lhs = canon_polynomial(left, Assumptions{}, budget);
  const auto rhs = canon_polynomial(right, Assumptions{}, budget);
  return lhs.has_value() && rhs.has_value() && *lhs == *rhs;
}

int mono_exponent(const MonoKey& mono, AtomKey atom) {
  for (const auto& pair : mono)
    // [POLÍTICA-STRINGS] comparação por ID internado (igualdade unívoca na tabela do dono).
    if (pair.first == atom) return static_cast<int>(pair.second);
  return 0;
}

MonoKey mono_without(const MonoKey& mono, const AtomKey& atom, int amount) {
  // [POLÍTICA-STRINGS] comparação por id; a chave reduzida preserva o id canônico.
  MonoKey reduced;
  for (const auto& pair : mono) {
    if (pair.first != atom) reduced.push_back(pair);
    else if (static_cast<long long>(pair.second) > amount)
      reduced.emplace_back(pair.first,
                           static_cast<std::uint32_t>(pair.second - amount));
  }
  return reduced;
}

// Produto de dois monômios ordenados (fusao por chave; chaves já vêm ordenadas da canonização).
MonoKey mono_merge(const MonoKey& left, const MonoKey& right) {
  MonoKey merged;
  std::size_t i = 0;
  std::size_t j = 0;
  while (i < left.size() && j < right.size()) {
    // [ALLOC-R1] ordem por CONTEUDO de chave (ids sao identidade, nao ordena sozinhos).
    if (atom_key_before(left[i].first, right[j].first)) merged.push_back(left[i++]);
    else if (atom_key_before(right[j].first, left[i].first)) merged.push_back(right[j++]);
    else {
      const long long exponent = static_cast<long long>(left[i].second) + right[j].second;
      if (exponent != 0)
        merged.emplace_back(left[i].first, static_cast<std::uint32_t>(exponent));
      ++i;
      ++j;
    }
  }
  while (i < left.size()) merged.push_back(left[i++]);
  while (j < right.size()) merged.push_back(right[j++]);
  return merged;
}

bool denominator_is_constant(const CanonPoly& den) {
  for (const auto& entry : den)
    if (!entry.first.empty()) return false;
  return true;   // canon_rational_form garante den nao-nulo; constante != 0 preserva identidades
}

// Chave-atom de um átomo qualquer (inclusive Pow fracionário opaco) LENDO a propria forma
// canonica: canon_atom_key rejeita Pow, mas canon_rational_form devolve {s:1}/{1} para atoms.
std::optional<AtomKey> atom_key_of(const Expression& atom, CanonBudget& budget) {
  const auto form = canon_rational_form(atom, Assumptions{}, budget);
  if (!form || !denominator_is_constant(form->den) || form->num.size() != 1) return std::nullopt;
  const auto& entry = *form->num.begin();
  if (entry.first.size() != 1 || entry.second != Rational{1}) return std::nullopt;
  // [POLÍTICA-STRINGS] o AtomId JÁ vive na chave canônica: devolvido direto, sem round-trip texto.
  return entry.first.front().first;
}

bool is_half_power(const Expression& node) {
  if (node.type() != NodeType::Pow) return false;
  const auto exponent = ast_arg_at(node, 1).try_rational();
  return exponent.has_value() && *exponent == Rational{1, 2};
}

Expression first_radical(const Expression& node) {
  if (is_half_power(node)) return node;
  for (std::size_t i = 0; i < ast_arg_count(node); ++i) {
    const Expression found = first_radical(ast_arg_at(node, i));
    if (!found.is_null()) return found;
  }
  return Expression();
}

struct SquareProof {
  Expression radical;           // nulo quando lambda nao traz radical (canal de igualdade direta)
  CanonPoly disc;               // radicando canonizado (preenchido somente com radical)
  AtomKey radical_key{};         // chave-átom (AtomId) do nó radical na forma canônica
  CanonBudget budget{4096};
};

std::optional<SquareProof> square_proof(const Expression& lambda) {
  SquareProof proof;
  proof.radical = first_radical(lambda);
  if (proof.radical.is_null()) return proof;
  const auto key = atom_key_of(proof.radical, proof.budget);
  if (!key) return std::nullopt;
  proof.radical_key = *key;
  const auto radicand = canon_polynomial(ast_arg_at(proof.radical, 0), Assumptions{}, proof.budget);
  if (!radicand) return std::nullopt;
  proof.disc = *radicand;
  for (const auto& entry : proof.disc)   // radical aninhado no radicando: fail-closed
    if (mono_exponent(entry.first, proof.radical_key) != 0) return std::nullopt;
  return proof;
}

// Termo de expoente maximal em `atom` (>= 2); ordem deterministica via std::map.
std::optional<std::pair<MonoKey, Rational>> top_square_term(const CanonPoly& poly,
                                                            const AtomKey& atom) {
  std::optional<std::pair<MonoKey, Rational>> best;
  int best_exponent = 1;
  for (const auto& entry : poly) {
    const int exponent = mono_exponent(entry.first, atom);
    if (exponent > best_exponent) {
      best = entry;
      best_exponent = exponent;
    }
  }
  return best;
}

// Passo de divisão por s²: poly ← poly − coeff·quotient·(s² − disc), aplicado como REMOÇÃO do
// monômio vitimado + ACÚMULO de +coeff·quotient·disc (o termo q·s² cancela exatamente a vítima).
CanonPoly accumulate_product(CanonPoly poly, const MonoKey& quotient, const CanonPoly& factor,
                             const Rational& coeff) {
  for (const auto& entry : factor) {
    const MonoKey target = mono_merge(quotient, entry.first);
    const Rational delta = canon_rat_mul(coeff, entry.second);
    auto slot = poly.find(target);
    if (slot == poly.end()) { poly.emplace(target, delta); continue; }
    const Rational merged = canon_rat_add(slot->second, delta);
    if (merged.is_zero()) poly.erase(slot);
    else slot->second = merged;
  }
  return poly;
}

// Resto de `poly`modulo (s^2 - disc) por substituição iterativa s² ↦ disc no expoente máximo.
// Os produtos introduzem só expoentes de s estritamente menores: o máximo decresce e termina.
// Falso = teto de passos excedido ou resto nao nulo (ausencia honesta, nunca palpite).
bool reduce_modulo_square(CanonPoly poly, const AtomKey& atom, const CanonPoly& disc) {
  for (int step = 0; step <= 256; ++step) {
    const auto victim = top_square_term(poly, atom);
    if (!victim) return canon_is_zero(poly);
    const Rational coeff = victim->second;
    const MonoKey quotient = mono_without(victim->first, atom, 2);
    poly.erase(victim->first);
    poly = accumulate_product(poly, quotient, disc, coeff);
  }
  return false;
}

bool residual_proven_zero(const Expression& residual, SquareProof& proof) {
  if (proof.radical.is_null())
    return canon_rat_functions_equal(residual, number(0), Assumptions{}, proof.budget);
  const auto form = canon_rational_form(residual, Assumptions{}, proof.budget);
  if (!form || !denominator_is_constant(form->den)) return false;
  return reduce_modulo_square(form->num, proof.radical_key, proof.disc);
}

Expression row_dot(const Matrix& matrix, std::size_t row, const Vector& vector) {
  Expression accumulator;
  const auto& line = matrix.rows_data()[row];
  for (std::size_t column = 0; column < line.size(); ++column) {
    const Expression term = line[column] * vector[column];
    accumulator = accumulator.is_null() ? term : accumulator + term;
  }
  return accumulator;
}

bool vector_proven(const Matrix& matrix, const Expression& lambda, const Vector& vector,
                   SquareProof& proof) {
  if (vector.size() != static_cast<std::size_t>(matrix.cols())) return false;
  for (std::size_t row = 0; row < static_cast<std::size_t>(matrix.rows()); ++row) {
    const Expression residual = row_dot(matrix, row, vector) - lambda * vector[row];
    if (!residual_proven_zero(residual, proof)) return false;
  }
  return true;
}

std::optional<Vector> verified_vector(const Matrix& matrix, const Expression& lambda,
                                      const Vector& candidate) {
  auto proof = square_proof(lambda);
  if (!proof || !vector_proven(matrix, lambda, candidate, *proof)) return std::nullopt;
  return candidate;
}

std::optional<Eigenpair> verify_pair(const Matrix& matrix, Eigenpair pair) {
  for (const Vector& vector : pair.eigenspace_basis) {
    const auto proven = verified_vector(matrix, pair.value, vector);
    if (!proven) return std::nullopt;
  }
  return pair;
}

std::optional<EigenResult> assemble_pairs(const Matrix& matrix, std::vector<Eigenpair> pairs) {
  EigenResult result;
  for (Eigenpair& pair : pairs) {
    const auto verified = verify_pair(matrix, pair);
    if (!verified) return std::nullopt;   // prova fechou em algum vetor: nada é publicado
    result.pairs.push_back(std::move(*verified));
  }
  result.failure = FailureKind::None;
  return result;
}

std::optional<EigenResult> parametric_diagonal(const Matrix& matrix) {
  if (!is_literal_zero(entry_at(matrix, 0, 1)) || !is_literal_zero(entry_at(matrix, 1, 0)))
    return std::nullopt;
  const Expression first = entry_at(matrix, 0, 0);
  const Expression second = entry_at(matrix, 1, 1);
  CanonBudget budget{4096};
  std::vector<Eigenpair> pairs;
  if (canonically_same(first, second, budget)) {
    const std::vector<Vector> plane{Vector{number(1), number(0)}, Vector{number(0), number(1)}};
    pairs.push_back(pair_for(first, 2, plane));
  } else {
    pairs.push_back(pair_for(first, 1, std::vector<Vector>{Vector{number(1), number(0)}}));
    pairs.push_back(pair_for(second, 1, std::vector<Vector>{Vector{number(0), number(1)}}));
  }
  return assemble_pairs(matrix, std::move(pairs));
}

std::optional<EigenResult> parametric_triangular(const Matrix& matrix) {
  const Expression b = entry_at(matrix, 0, 1);
  const Expression c = entry_at(matrix, 1, 0);
  const bool upper = !is_literal_zero(b) && is_literal_zero(c);
  const bool lower = is_literal_zero(b) && !is_literal_zero(c);
  if (!upper && !lower) return std::nullopt;
  const Expression first = entry_at(matrix, 0, 0);
  const Expression second = entry_at(matrix, 1, 1);
  CanonBudget budget{4096};
  const bool repeated = canonically_same(first, second, budget);
  // Eixos pertencem ao valor da diagonalia correspondente; fora do eixo usa a construcao clas-
  // sica (b, lambda-a) / (lambda-d, c) — validada pela mesma prova modular dos demais casos.
  const Vector off_axis = upper ? Vector{b, second - first} : Vector{first - second, c};
  const Vector axis_first = Vector{number(1), number(0)};
  const Vector axis_second = Vector{number(0), number(1)};
  std::vector<Eigenpair> pairs;
  if (repeated)
    pairs.push_back(pair_for(first, 2, std::vector<Vector>{upper ? axis_first : axis_second}));
  else if (upper) {
    pairs.push_back(pair_for(first, 1, std::vector<Vector>{axis_first}));
    pairs.push_back(pair_for(second, 1, std::vector<Vector>{off_axis}));
  } else {
    pairs.push_back(pair_for(first, 1, std::vector<Vector>{off_axis}));
    pairs.push_back(pair_for(second, 1, std::vector<Vector>{axis_second}));
  }
  return assemble_pairs(matrix, std::move(pairs));
}

Expression parametric_charpoly(const Matrix& matrix, const Expression& variable) {
  const Expression trace = entry_at(matrix, 0, 0) + entry_at(matrix, 1, 1);
  const Expression det = entry_at(matrix, 0, 0) * entry_at(matrix, 1, 1)
                       - entry_at(matrix, 0, 1) * entry_at(matrix, 1, 0);
  return variable * variable - trace * variable + det;
}

// Autovetor por construcao no caso geral: prefere o slot (0,1) quando nao-literalmente nulo,
// senao (1,0); publica somente sob prova modular A*v - lambda*v == 0.
std::optional<Vector> proven_candidate(const Matrix& matrix, const Expression& lambda) {
  const Expression b = entry_at(matrix, 0, 1);
  const Expression c = entry_at(matrix, 1, 0);
  std::optional<Vector> candidate;
  if (!is_literal_zero(b)) candidate = Vector{b, lambda - entry_at(matrix, 0, 0)};
  else if (!is_literal_zero(c)) candidate = Vector{lambda - entry_at(matrix, 1, 1), c};
  if (!candidate) return std::nullopt;   // diagonais puras sao caso proprio
  return verified_vector(matrix, lambda, *candidate);
}

std::optional<EigenResult> parametric_general(const Matrix& matrix) {
  const Expression variable = symbol("__mat05_charvar__");
  for (std::size_t row = 0; row < 2; ++row)
    for (std::size_t column = 0; column < 2; ++column)
      if (entry_at(matrix, row, column) == variable) return std::nullopt;   // colisao: ausencia
  const auto roots = solver_detail::parametric_quadratic_roots(
      parametric_charpoly(matrix, variable), variable);
  if (!roots || roots->size() != 2) return std::nullopt;
  CanonBudget budget{4096};
  const bool repeated = canonically_same((*roots)[0], (*roots)[1], budget);
  std::vector<Eigenpair> pairs;
  for (std::size_t index = 0; index < roots->size() && !(repeated && index == 1); ++index) {
    const Expression lambda = (*roots)[index];
    const auto vector = proven_candidate(matrix, lambda);
    if (!vector) return std::nullopt;
    pairs.push_back(pair_for(lambda, repeated ? 2 : 1, std::vector<Vector>{*vector}));
  }
  return assemble_pairs(matrix, std::move(pairs));
}

std::optional<EigenResult> parametric_one_by_one(const Matrix& matrix) {
  const Eigenpair pair =
      pair_for(entry_at(matrix, 0, 0), 1, std::vector<Vector>{Vector{number(1)}});
  const auto verified = verify_pair(matrix, pair);
  if (!verified) return std::nullopt;
  EigenResult result;
  result.pairs.push_back(std::move(*verified));
  result.failure = FailureKind::None;
  return result;
}

EigenResult parametric_fallback(const Matrix& matrix) {
  for (std::size_t row = 0; row < static_cast<std::size_t>(matrix.rows()); ++row)
    for (std::size_t column = 0; column < static_cast<std::size_t>(matrix.cols()); ++column)
      if (!entry_is_parameter(entry_at(matrix, row, column))) return unsupported();
  if (matrix.rows() == 1) return parametric_one_by_one(matrix).value_or(unsupported());
  if (matrix.rows() != 2) return unsupported();
  const std::optional<EigenResult> diagonal = parametric_diagonal(matrix);
  if (diagonal) return *diagonal;
  const std::optional<EigenResult> triangular = parametric_triangular(matrix);
  if (triangular) return *triangular;
  return parametric_general(matrix).value_or(unsupported());
}

// ============ SLD-01 — grau >= 3 racional: charpoly geral + deflacao + Cardano/Ferrari ============
// Caminho: det(tI-A) interpolado por Lagrange/Bareiss -> DensePoly MONICO -> deflacao Ruffini
// (probe_rational_root + deflate_by_root, solver_detail — MESMO padrao de find_roots do solver)
// -> residuos de grau 3/4 fechados por cardano_detail (bicustrata; Ferrari exige resolvente com
// raiz racional QUADRADA). Cada valor lambda publicado passa por prova INDEPENDENTE dupla:
//   (i)  p(lambda) ≡ 0 por canonicalizacao EXATA — reusa o canal de resíduo do MAT-05
//        (residual_proven_zero: igualdade racional direta ou reducao modular s^2 = disc);
//   (ii) multiplicidade certificada por divisao EXATA repetida pelo polinomio minimo
//        t^2 - 2u*t + (u^2 - w^2*d) de lambda = u + w*sqrt(d) — aritmetica puramente racional.
//        (Teste por derivadas NAO e sound aqui: pow(2,3/2) e pow(2,1/2) sao atomos OPAcos
//        distintos na canonizacao, logo p'(raiz) pode falhar como Zero indevido.)
// Autovalor RACIONAL ganha base do nucleO (A - lambda*I)x = 0 via rat_gauss_solve (mesmo nucleo
// exato do solve.cpp); autovalues radicais publicam eigenspace_basis VAZIA = ausencia
// geometrica honesta (construcao de vetores sobre Q(sqrt d) sem prova fecha fora deste front).
// Fronteiras barradas (ausencia estruturada, nunca palpite):
//   * cubico preso: casus irreducibilis (trig) / Cardano-cubo — o resíduo tem DOIS atomos de
//     radical interagentes (t1^3=r1, t2^3=r2), reducao mono-atomica nao e sound;
//   * autovalor COMPLEXO em grau >= 3: par conjugado = familia do gap D28 (extensao complexa);
//   * grau >= 5: Abel-Ruffini; RootOf coerente end-to-end = gap SLD-03;
//   * sonda de divisores capped => ResourceLimit (ausencia por recurso, nao por math).
// STURM: dentro dos ramos entregues a realidade ja e decidida pelo discriminante (quadraticas/
// bicustratas); motor pleno de Sturm permanece GAP FORMAL para isolamento de raizes grau>=5.

using solver_detail::DensePoly;

constexpr std::size_t kSld01ProbeLimit = 64;   // teto de sondagem de divisores por estagio

struct CertifiedRoot {
  Expression value;
  long long multiplicity = 0;
  std::vector<Vector> basis;   // nao vazia somente quando o valor e racional e o nucleo provou
};

EigenResult resource_limited() {
  EigenResult result;
  result.failure = FailureKind::ResourceLimit;   // sonda capped: limite honesto, nao ausencia matematica
  return result;
}

// Charpoly denso CRESCENTE e monico:Leading de det(tI-A) e exatamente 1 — desvio = ausencia.
std::optional<DensePoly> charpoly_dense(const RatGrid& grid) {
  const std::size_t n = grid.size();
  detail::RatVec xs;
  detail::RatVec ys;
  for (long long point = 0; point <= static_cast<long long>(n); ++point) {
    xs.push_back(Rational{point});
    ys.push_back(charpoly_at(grid, point));
  }
  const DensePoly coeffs = detail::lagrange_coefficients(xs, ys);
  if (coeffs.size() != n + 1 || coeffs.back() != Rational{1}) return std::nullopt;
  return coeffs;
}

enum class DeflateOutcome { Complete, Capped, Broken };

// Deflacao Ruffini: sonda racional + divisao sintetica ate o residuo ter grau <= 2
// (mesma estrutura do find_roots do solver — sem segunda verdade de algoritmo).
DeflateOutcome deflate_rationals(DensePoly& poly, solver_detail::RationalTriedSet& tried,
                                 std::vector<Rational>& found) {
  while (poly.size() >= 4) {
    const solver_detail::RationalProbe probe =
        solver_detail::probe_rational_root(poly, tried, kSld01ProbeLimit);
    if (!probe.root) {
      // [SHC-210] Multiplicity-completing retry for pure-power characteristic polynomials
      // ((t-r)^n, n >= 4): the tried-set discipline cannot RE-discover an already-probed root,
      // so the deflation stalls on a cubic residual whose remaining roots are copies of one
      // already-found value. When the restricted probe exhausts WITHOUT hitting the budget cap
      // and something was already found, retry ONCE per iteration with an EMPTY tried set —
      // read-only reuse of the solver-side ownership (cycle-40 dedup registration; the file is
      // NOT modified here). Each accepted retry requires an exact synthetic division, so the
      // loop shrinks the polynomial every accepted step and terminates within the initial degree;
      // a failed division still fails closed (Broken). Publication invariants are untouched:
      // total multiplicity == degree and the per-root kernel proofs downstream guard everything.
      if (tried.empty() || found.empty())
        return probe.capped ? DeflateOutcome::Capped : DeflateOutcome::Complete;
      const solver_detail::RationalProbe repeat =
          solver_detail::probe_rational_root(poly, {}, kSld01ProbeLimit);
      if (!repeat.root) return probe.capped ? DeflateOutcome::Capped : DeflateOutcome::Complete;
      const auto repeated = solver_detail::deflate_by_root(poly, *repeat.root);
      if (!repeated) return DeflateOutcome::Broken;
      found.push_back(*repeat.root);   // NO second insert into tried: this IS the repeat
      poly = std::move(*repeated);
      continue;
    }
    const auto deflated = solver_detail::deflate_by_root(poly, *probe.root);
    if (!deflated) return DeflateOutcome::Broken;
    tried.insert({*probe.root, *probe.root});
    found.push_back(*probe.root);
    poly = std::move(*deflated);
  }
  return DeflateOutcome::Complete;
}

// Base do nucleos de (A - lambda*I): Gauss racional exato (detail::rat_gauss_solve, o mesmo
// nucleo consumido pelo linear_solve). Indecidido/inconsistente => ausencia (fail-closed).
std::vector<Vector> kernel_basis(const RatGrid& grid, const Rational& lambda) {
  const std::size_t n = grid.size();
  RatGrid shifted(n, RatVec(n, Rational{}));
  for (std::size_t row = 0; row < n; ++row)
    for (std::size_t column = 0; column < n; ++column) {
      Rational entry = grid[row][column];
      if (row == column) entry = canon_rat_add(entry, canon_rat_neg(lambda));
      shifted[row][column] = entry;
    }
  const detail::ExactGauss gauss = detail::rat_gauss_solve(shifted, RatVec(n, Rational{}));
  if (!gauss.decided || !gauss.consistent) return {};
  std::vector<Vector> basis;
  for (const RatVec& vector : gauss.null_space) {
    Vector line;
    for (const Rational& entry : vector) line.push_back(canon_rat_expr(entry));
    basis.push_back(std::move(line));
  }
  return basis;
}

struct RadicalSplit { Rational u; Rational w; Rational d; };   // lambda = u + w*sqrt(d), d nao-quadrado

// Classifica um termo aditivo como (racional) ou coef*sqrt(m) com m racional >= 0 e UNICO
// entre os termos (multi-atomico => recusa: a reducao mono-atomica nao seria sound).
bool classify_split_term(const Expression& term, Rational& u, Rational& w, Rational& d,
                         bool& radical_seen) {
  const auto value = detail::try_rational_entry(term);
  if (value) {
    u = canon_rat_add(u, *value);
    return true;
  }
  std::vector<Expression> factors;
  canon_flatten(term, NodeType::Mul, factors);
  Rational coeff{1};
  Expression inner;
  for (const Expression& factor : factors) {
    const auto coefficient = detail::try_rational_entry(factor);
    if (coefficient) coeff = canon_rat_mul(coeff, *coefficient);
    else if (inner.is_null()) inner = factor;
    else return false;
  }
  if (!is_half_power(inner)) return false;
  const auto base = ast_arg_at(inner, 0).try_rational();
  if (!base) return false;
  if (radical_seen && d != *base) return false;
  d = *base;
  radical_seen = true;
  w = canon_rat_add(w, coeff);
  return true;
}

std::optional<RadicalSplit> split_radical(const Expression& lambda) {
  std::vector<Expression> terms;
  canon_flatten(lambda, NodeType::Add, terms);
  Rational u;
  Rational w;
  Rational d;
  bool radical_seen = false;
  const std::vector<Expression> single{lambda};
  for (const Expression& term : terms.empty() ? single : terms)
    if (!classify_split_term(term, u, w, d, radical_seen)) return std::nullopt;
  if (!radical_seen || w.is_zero()) return std::nullopt;   // forma racional: outro canal
  if (detail::exact_sqrt(d)) return std::nullopt;   // d quadrado => lambda racional ([D6-move] migrated qualifier)
  return RadicalSplit{u, w, d};
}

// Divisao por t^2 + B*t + C MONICO (ordem crescente); devolve {quociente, resto}. Sem nullopt
// util: o guard de grau minimo esta no chamador (poly.size() >= 3 mantido pelo laco).
std::pair<DensePoly, DensePoly> divide_by_monic_quad(const DensePoly& poly, const Rational& big_b,
                                                     const Rational& big_c) {
  std::vector<Rational> working(poly.rbegin(), poly.rend());   // ordem decrescente
  std::vector<Rational> quot(working.size() - 2, Rational{});
  for (std::size_t step = 0; step < quot.size(); ++step) {
    const Rational leader = working[step];                     // divisor monico: lider passa
    quot[step] = leader;
    if (leader.is_zero()) continue;
    working[step + 1] = canon_rat_add(working[step + 1], canon_rat_neg(canon_rat_mul(leader, big_b)));
    working[step + 2] = canon_rat_add(working[step + 2], canon_rat_neg(canon_rat_mul(leader, big_c)));
  }
  const std::size_t n = working.size();
  return {DensePoly(quot.rbegin(), quot.rend()), DensePoly{working[n - 1], working[n - 2]}};
}

// Multiplicidade de lambda = u + w*sqrt(d) em poly: divisoes EXATAS repetidas pelo polinomio
// minimo t^2 - 2u*t + (u^2 - w^2*d) (d nao-quadrado => irreducivel sobre Q; a raiz conjugada
// herda a multiplicidade — fatos de Galois, nada de palpite). Aritmetica puramente racional.
std::optional<long long> certified_multiplicity(const DensePoly& poly, const RadicalSplit& split) {
  const Rational middle = canon_rat_neg(canon_rat_mul(split.u, Rational{2}));   // -2u
  const Rational wd = canon_rat_mul(canon_rat_mul(split.w, split.w), split.d);
  const Rational constant = canon_rat_add(canon_rat_mul(split.u, split.u), canon_rat_neg(wd));
  DensePoly current = poly;
  long long count = 0;
  while (current.size() >= 3) {
    const auto step = divide_by_monic_quad(current, middle, constant);
    if (!step.second[0].is_zero() || !step.second[1].is_zero()) break;
    current = step.first;
    ++count;
  }
  return count;
}

// Prova (i) do VALOR: p(lambda) ≡ 0 EXATO. Usa o RESIDUO (pos-deflacao): dividir por fatores
// (t - r) com r racional diferente de lambda preserva raizes e multiplicidades das restantes.
bool root_value_proven(const DensePoly& residual, const Expression& lambda) {
  auto established = square_proof(lambda);   // nao-const: residual_proven_zero consome por referencia
  if (!established) return false;
  return residual_proven_zero(solver_detail::dense_to_expression(residual, lambda),
                              *established);
}

// Entrada para um autovalor RADICAL de residuo: valor PROVADO (i) via canonicalização;
// multiplicidade certificada por divisao pelo polinomio minimo; complexos/formas estranhas
// recusados. eigenspace_basis permanece VAZIA = ausência geometrica honesta.
std::optional<CertifiedRoot> residual_root_entry(const DensePoly& residual,
                                                const Expression& lambda) {
  if (!root_value_proven(residual, lambda)) return std::nullopt;
  if (is_complex_number(lambda)) return std::nullopt;   // complexo grau>=3: familia D28
  const auto split = split_radical(lambda);
  if (!split) return std::nullopt;                      // multiatomico/forma estranha
  const auto multiplicity = certified_multiplicity(residual, *split);
  if (!multiplicity || *multiplicity < 1) return std::nullopt;
  CertifiedRoot entry;
  entry.value = lambda;
  entry.multiplicity = *multiplicity;
  return entry;                                        // basis vazia: gap geometrico declarado
}

// Residuos fechaveis: quadratico direto; quartico bicustrato ou Ferrari com resolvente
// racional-quadrada. Cubico preso (trig/Cardano-cubo) e grau >= 5 permanecem ausentes.
std::optional<std::vector<Expression>> closed_residual_roots(const DensePoly& residual) {
  if (residual.size() == 3)
    return solver_detail::quadratic_roots(residual[2], residual[1], residual[0]);
  if (residual.size() == 5 && solver_detail::is_even_quartic(residual))
    return solver_detail::even_quartic_roots(residual, false);
  if (residual.size() == 5)
    return solver_detail::ferrari_rational_factorization(residual, kSld01ProbeLimit);
  return std::nullopt;
}

// Pares racionais coletados da deflacao: contagem de multiplicidade por agrupamento exato,
// ordem crescente deterministica; nucleos vazios (contradição) => fail-closed.
std::optional<std::vector<CertifiedRoot>> rational_entries(const RatGrid& grid,
                                                           std::vector<Rational> found) {
  internal::small_sort(found.begin(), found.end());
  std::vector<CertifiedRoot> entries;
  std::vector<Rational> emitted;
  for (const Rational& lambda : found) {
    if (std::find(emitted.begin(), emitted.end(), lambda) != emitted.end()) continue;
    const long long multiplicity = std::count(found.begin(), found.end(), lambda);
    const std::vector<Vector> basis = kernel_basis(grid, lambda);
    if (basis.empty()) return std::nullopt;
    CertifiedRoot entry;
    entry.value = canon_rat_expr(lambda);
    entry.multiplicity = multiplicity;
    entry.basis = basis;
    entries.push_back(entry);
    emitted.push_back(lambda);
  }
  return entries;
}

bool route_residual_rational(const DensePoly& residual, const Expression& lambda,
                             std::vector<Rational>* found);

bool append_residual_entries(const DensePoly& residual,
                             std::vector<Rational>* found, std::vector<CertifiedRoot>* roots) {
  if (residual.size() < 2) return true;                 // split total: nada restante
  const auto tail = closed_residual_roots(residual);
  if (!tail) return false;
  for (const Expression& lambda : *tail) {
    if (detail::try_rational_entry(lambda)) {           // racional defensivo de residuo:
      if (!route_residual_rational(residual, lambda, found)) return false;   // contagem certificada
      continue;
    }
    const auto entry = residual_root_entry(residual, lambda);
    if (!entry) return false;
    roots->push_back(*entry);
  }
  return true;
}

// Fechamento: soma das multiplicidades PRECISA ser o grau (invariante contra sub-contagens);
// valores duplicados entre canais => inconsistencia => ausencia.
std::optional<EigenResult> finish_higher(const std::vector<CertifiedRoot>& roots, long long degree) {
  long long total = 0;
  for (const CertifiedRoot& root : roots) total += root.multiplicity;
  if (total != degree) return std::nullopt;
  for (std::size_t i = 0; i < roots.size(); ++i)
    for (std::size_t j = i + 1; j < roots.size(); ++j)
      if (roots[i].value == roots[j].value) return std::nullopt;
  EigenResult result;
  for (const CertifiedRoot& root : roots)
    result.pairs.push_back(pair_for(root.value, root.multiplicity, root.basis));
  result.failure = FailureKind::None;
  return result;
}

// Residuo linear (grau 1 apos deflacao): raiz unica por divisao exata em Q — as candidatas
// por divisores do termo constante podem nao incluir fracoes (ex.: t - 3/2).
bool absorb_linear_residual(DensePoly& residual, std::vector<Rational>& found) {
  if (residual.size() != 2) return true;
  const auto root = canon_rat_div(canon_rat_neg(residual[0]), residual[1]);
  if (!root) return false;
  found.push_back(*root);
  residual = DensePoly{Rational{}};
  return true;
}

// Raiz RACIONAL de residuo (defensivo — ex.: raiz dupla sobrevivente ate o residuo quadratico):
// a multiplicidade e CONTADA por divisoes sinteticas exatas e o valor volta a `found`, onde
// rational_entries agrupa tudo com uma unica verdade de contagem.
bool route_residual_rational(const DensePoly& residual, const Expression& lambda,
                             std::vector<Rational>* found) {
  const auto value = detail::try_rational_entry(lambda);
  if (!value) return false;
  DensePoly current = residual;
  long long count = 0;
  while (true) {
    const auto deflated = solver_detail::deflate_by_root(current, *value);
    if (!deflated) break;
    current = std::move(*deflated);
    ++count;
  }
  if (count < 1) return false;
  while (count-- > 0) found->push_back(*value);
  return true;
}

std::optional<EigenResult> attempt_higher_degree(long long degree, const RatGrid& grid) {
  const auto dense = charpoly_dense(grid);
  if (!dense) return std::nullopt;
  DensePoly residual = *dense;
  std::vector<Rational> found;
  solver_detail::RationalTriedSet tried;   // [MAP-VECTOR]
  const DeflateOutcome outcome = deflate_rationals(residual, tried, found);
  if (outcome == DeflateOutcome::Broken) return std::nullopt;
  if (outcome == DeflateOutcome::Capped) return resource_limited();
  if (!absorb_linear_residual(residual, found)) return std::nullopt;
  std::vector<CertifiedRoot> symbolic;
  if (!append_residual_entries(residual, &found, &symbolic)) return std::nullopt;
  auto entries = rational_entries(grid, found);   // racionais da deflacao + residuo, agrupados
  if (!entries) return std::nullopt;
  entries->insert(entries->end(), symbolic.begin(), symbolic.end());
  return finish_higher(*entries, degree);
}

}  // namespace

EigenResult eigensystem(const Matrix& matrix, ClosedFormPolicy) {
  if (matrix.rows() != matrix.cols()) {
    EigenResult refused;
    refused.failure = FailureKind::InvalidArgument;
    return refused;
  }
  /* [SPRINT-2/F1]chokepoint local: pares publicados com failure==None saíram de charpoly+Bareiss
   * /Cardano/Ruffini (aritmética exata em Q, sem segunda verdade) => ExactComputation; recusas
   * tipadas (unsupported/parametric fallback sem prova) ficam no default Unverified. */
  auto finished = [](EigenResult r) {
    if (r.failure == FailureKind::None) r.origin = ProofOrigin::ExactComputation;
    return r;
  };
  // [SHC-209] Matriz 0x0: antes caia em indexacao fora de faixa CRUA dentro de two_by_two_pairs
  // (matriz vazia indexada como se fosse 2x2; medido: assert std::vector abortava o processo).
  // Semantica escolhida: RECUSA NOMEADA fail-closed (NotSupported), nao sucesso silencioso com
  // pares vazios — embora det(tI - A_vazio) = 1 (produto vazio) nao tenha autovalores, a casa nao
  // publica exito de maquinaria que nunca provou nada neste tamanho; ausencia estruturada explicita
  // e auditavel. Consumers distinguem "sem autovalores" (pares vazios + None) desta recusa.
  if (matrix.rows() == 0 || matrix.cols() == 0) return finished(unsupported());
  if (matrix.rows() > 2) {   // SLD-01: grau >= 3 racional fecha por charpoly + Cardano/Ferrari
    const auto grid = detail::try_rational_grid(matrix);
    if (!grid) return finished(unsupported());       // entradas nao racionais: fronteira MAT-05 intacta
    return finished(attempt_higher_degree(matrix.rows(), *grid).value_or(unsupported()));
  }
  const auto grid = detail::try_rational_grid(matrix);
  if (!grid) return finished(parametric_fallback(matrix));   // MAT-05: coeficientes paramétricos simples
  EigenResult result;
  if (matrix.rows() == 1) {
    result.pairs.push_back(pair_for(canon_rat_expr((*grid)[0][0]), 1,
                                    std::vector<Vector>{Vector{number(1)}}));
    result.failure = FailureKind::None;
    return finished(result);
  }
  result.pairs = two_by_two_pairs(*grid);
  result.failure = FailureKind::None;
  return finished(result);
}

// [SHC-056/DEC-51] Gate de dominio Q(atomos-livres) do charpoly simbolico: um elemento
// PARTICIPA se for Rational EXATO ou contiver ao menos um token Symbol livre (Fn-opacos como
// sin(x) herdam o precedente SLD-05 + o determinante que ja os publica como atomos OPAcos).
// Irracionais puramente NUMERICOS (radicais, pi/e, Numeric) PERMANECEM em recusa — alinhamento
// com a politica decimal da casa; consumidor-medido pedindo isso volta ao arbitro.
bool dec51_entry_participates(const Expression& entry) {
  if (entry.is_null()) return false;
  std::vector<Expression> pending{entry};
  while (!pending.empty()) {
    const Expression head = pending.back();
    pending.pop_back();
    if (head.type() == NodeType::Symbol) return true;
    for (std::size_t i = 0; i < ast_arg_count(head); ++i) pending.push_back(ast_arg_at(head, i));
  }
  return entry.type() == NodeType::Rational;
}

// [SHC-056/DEC-51] det(tI - A) sobre a machinery canonica do DONO UNICO: determinant() roteia
// para symbolic_determinant/mat03_det — teto kMat03MaxDim e orcamento VIAJAM com ela, nada aqui
// reimprime algebra de cofator/Bareiss (padrao SLD-05). Fora do dominio => nullopt => ausencia.
std::optional<Expression> symbolic_charpoly(const Matrix& matrix, const Expression& variable) {
  const long long n = matrix.rows();
  for (long long row = 1; row <= n; ++row)
    for (long long column = 1; column <= n; ++column)
      if (!dec51_entry_participates(value_of(matrix.at(row, column)))) return std::nullopt;
  std::vector<Vector> shifted(static_cast<std::size_t>(n),
                              Vector(static_cast<std::size_t>(n)));
  for (long long row = 0; row < n; ++row)
    for (long long column = 0; column < n; ++column)
      shifted[static_cast<std::size_t>(row)][static_cast<std::size_t>(column)] =
          (row == column) ? variable - value_of(matrix.at(row + 1, column + 1))
                          : -value_of(matrix.at(row + 1, column + 1));
  const DetResult det_result = determinant(value_of(Matrix::from_rows(shifted)));
  if (!det_result.value.is_null() && det_result.failure == FailureKind::None)
    return det_result.value;
  return std::nullopt;
}

// [SHC-097] Guarda de colisao de binder (consumida por characteristic_polynomial abaixo): varre
// TODOS os tokens Symbol da matriz — a mesma traversal conservadora do gate Q(atomos-livres)
// DEC-51 — e responde true se algum carrega o nome-da-texto da variavel (comparacao por texto,
// nao por Identifier completo: conservador contra variantes de Origin, ausencia sobre suposicao).
bool shc097_binder_collides(const Matrix& matrix, const Expression& variable) {
  // Local nomeado: Identifier temporario morre ao fim da expressao (string_view dangling,
  // mesmo padrao medido sob ASan em ode_special.cpp).
  const Identifier identity = symbol_of(variable);
  const std::string_view target = identity.text();
  std::vector<Expression> pending;
  for (long long row = 1; row <= matrix.rows(); ++row)
    for (long long column = 1; column <= matrix.cols(); ++column)
      pending.push_back(value_of(matrix.at(row, column)));
  while (!pending.empty()) {
    const Expression head = pending.back();
    pending.pop_back();
    if (head.type() == NodeType::Symbol) {
      if (symbol_of(head).text() == target) return true;
      continue;
    }
    for (std::size_t i = 0; i < ast_arg_count(head); ++i) pending.push_back(ast_arg_at(head, i));
  }
  return false;
}

Result<Expression> characteristic_polynomial(const Matrix& matrix, const Expression& variable) {
  if (matrix.rows() != matrix.cols())
    return Error{FailureKind::InvalidArgument, "characteristic_polynomial: exige matriz quadrada"};
  if (variable.is_null() || variable.type() != NodeType::Symbol)
    return Error{FailureKind::InvalidArgument,
                 "characteristic_polynomial: a variavel precisa ser um Symbol"};
  // [SHC-097] Colisao de binder: charpoly(A;t) pressupoem entradas CONSTANTES relativas a t.
  // Um token Symbol com o MESMO nome de t colapsa var-var -> 0 dentro de det(tI-A) e publicava
  // literalmente 0 (S1 false-silent medido PRE-fix; o proprio sympy tambem publica 0 para
  // det(xI-A) colidente — a entrada e mal-posta, nao um gap de capacidade). Sem tecnica limpa
  // de alfa-renome para a variavel do chamador (renomear mudaria o objeto devolvido), a colisao
  // vira RECUSA NOMEADA: ausencia sobre suposicao (DEC-04/DEC-10).
  if (shc097_binder_collides(matrix, variable))
    return Error{FailureKind::InvalidArgument,
                 "characteristic_polynomial: variavel colide com simbolo da matriz"};
  const auto grid = detail::try_rational_grid(matrix);
  if (!grid) {
    // [SHC-056/DEC-51] rota Q(atomos-livres): det(tI-A) via machinery canonico; fora do dominio
    // (irracionais puramente numericos / teto MAT-03) segue a ausencia honesta anterior.
    if (const auto symbolic = symbolic_charpoly(matrix, variable)) return *symbolic;
    return Error{FailureKind::NotSupported,
                 "characteristic_polynomial: fora do dominio racional/simbolico"};
  }
  // Interpolação densa via charpoly_dense (dono único): aqui só resta a renderização.
  const auto coeffs = charpoly_dense(*grid);
  if (coeffs) return horner_tree(*coeffs, variable);
  return Error{FailureKind::NotSupported, "characteristic_polynomial: charpoly fora do teto"};
}

}  // namespace symmath
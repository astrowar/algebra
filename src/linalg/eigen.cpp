// Autovalores: caminho caracteristico EXATO. O polinomio caracteristico e obtido por
// interpolacao Lagrange sobre avaliacoes det(tI - A) com Bareiss racional (sem segunda verdade:
// tudo em linalg/rat_detail.hpp). Raizes de grau <= 2 saem pelo MESMO machinery do solver
// simbolico (solver/solve_detail.hpp); grau >= 3 e gap honesto, nao fabricado.
// MAT-05: entradas Racional|Symbol ativam o caminho PARAMETRICO de grau <= 2 — raizes via
// Bhaskara parametrico (parametric_quadratic_roots) e autovetores publicados SOMENTE apos prova
// simbolica A*v - lambda*v == 0 (igualdade canonica direta, ou reducao modular s^2 = disc quando
// ha radical). Qualquer falha de prova => ausencia estruturada honesta, nunca palpite.
#include "symmath/linalg/eigen.hpp"

#include <optional>
#include <string>
#include <utility>

#include "internal/poly_canon.hpp"
#include "linalg/rat_detail.hpp"
#include "solver/solve_detail.hpp"
#include "symmath/core/trap.hpp"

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

using AtomKey = std::string;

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

int mono_exponent(const MonoKey& mono, const AtomKey& atom) {
  for (const auto& pair : mono)
    if (pair.first == atom) return pair.second;
  return 0;
}

MonoKey mono_without(const MonoKey& mono, const AtomKey& atom, int amount) {
  MonoKey reduced;
  for (const auto& pair : mono) {
    if (pair.first != atom) reduced.push_back(pair);
    else if (pair.second > amount) reduced.push_back(std::pair<std::string, int>{atom, pair.second - amount});
  }
  return reduced;
}

// Produto de dois monômios ordenados (fusao por chave; chaves já vêm ordenadas da canonização).
MonoKey mono_merge(const MonoKey& left, const MonoKey& right) {
  MonoKey merged;
  std::size_t i = 0;
  std::size_t j = 0;
  while (i < left.size() && j < right.size()) {
    if (left[i].first < right[j].first) merged.push_back(left[i++]);
    else if (right[j].first < left[i].first) merged.push_back(right[j++]);
    else {
      const int exponent = left[i].second + right[j].second;
      if (exponent != 0) merged.push_back(std::pair<std::string, int>{left[i].first, exponent});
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
  return entry.first.front().first;
}

bool is_half_power(const Expression& node) {
  if (node.type() != NodeType::Pow) return false;
  const auto exponent = node.args()[1].try_rational();
  return exponent.has_value() && *exponent == Rational{1, 2};
}

Expression first_radical(const Expression& node) {
  if (is_half_power(node)) return node;
  for (const Expression& child : node.args()) {
    const Expression found = first_radical(child);
    if (!found.is_null()) return found;
  }
  return Expression();
}

struct SquareProof {
  Expression radical;           // nulo quando lambda nao traz radical (canal de igualdade direta)
  CanonPoly disc;               // radicando canonizado (preenchido somente com radical)
  AtomKey radical_key;          // chave-atom do no radical na forma canonica
  CanonBudget budget{4096};
};

std::optional<SquareProof> square_proof(const Expression& lambda) {
  SquareProof proof;
  proof.radical = first_radical(lambda);
  if (proof.radical.is_null()) return proof;
  const auto key = atom_key_of(proof.radical, proof.budget);
  if (!key) return std::nullopt;
  proof.radical_key = *key;
  const auto radicand = canon_polynomial(proof.radical.args()[0], Assumptions{}, proof.budget);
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

}  // namespace

EigenResult eigensystem(const Matrix& matrix, ClosedFormPolicy) {
  if (matrix.rows() != matrix.cols()) reject("eigensystem: exige matriz quadrada");
  if (matrix.rows() > 2) return unsupported();   // grau >= 3: gap documentado, nada de fabricacao
  const auto grid = detail::try_rational_grid(matrix);
  if (!grid) return parametric_fallback(matrix);   // MAT-05: coeficientes paramétricos simples
  EigenResult result;
  if (matrix.rows() == 1) {
    result.pairs.push_back(pair_for(canon_rat_expr((*grid)[0][0]), 1,
                                    std::vector<Vector>{Vector{number(1)}}));
    result.failure = FailureKind::None;
    return result;
  }
  result.pairs = two_by_two_pairs(*grid);
  result.failure = FailureKind::None;
  return result;
}

Expression characteristic_polynomial(const Matrix& matrix, const Expression& variable) {
  if (matrix.rows() != matrix.cols()) reject("characteristic_polynomial: exige matriz quadrada");
  if (variable.is_null() || variable.type() != NodeType::Symbol)
    reject("characteristic_polynomial: a variavel precisa ser um Symbol");
  const auto grid = detail::try_rational_grid(matrix);
  if (!grid) return Expression();   // ausencia honesta: Bareiss/Lagrange exigem racionais exatos
  const long long degree = matrix.rows();
  detail::RatVec xs;
  detail::RatVec ys;
  for (long long point = 0; point <= degree; ++point) {
    xs.push_back(Rational{point});
    ys.push_back(charpoly_at(*grid, point));
  }
  return horner_tree(detail::lagrange_coefficients(xs, ys), variable);
}

}  // namespace symmath
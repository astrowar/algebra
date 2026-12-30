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

/**
 * @details Cria um EigenResult de recusa NotSupported (ausência honesta).
 * @return EigenResult com failure NotSupported.
 */
EigenResult unsupported() {
  EigenResult result;
  result.failure = FailureKind::NotSupported;   // grau >= 3 / entrada nao racional: ausencia honesta
  return result;
}

/**
 * @details Cria um EigenResult de prova não fechada (T-06/E-01).
 * @return EigenResult com failure NotProven: um caminho de prova foi tentado
 * (gate de resíduo, determinante, deflação) e não fechou — distinto de
 * NotSupported (domínio fora do alcance) e de BudgetExhausted (teto).
 */
EigenResult not_proven() {
  EigenResult result;
  result.failure = FailureKind::NotProven;
  return result;
}

/**
 * @details Avalia det(tI − A) para t inteiro em matriz racional.
 * @param t Ponto inteiro de avaliação.
 * @return Valor exato do determinante, ou nullopt se Bareiss não provar um valor.
 * @note Usa Bareiss racional. Nunca dobra falha para Rational{} (0): um
 * determinante indisponível invalida a interpolação, não vira coeficiente 0.
 */
std::optional<Rational> charpoly_at(const RatGrid& matrix, long long t) {
  const std::size_t n = matrix.size();
  RatGrid shifted(n, RatVec(n, Rational{}));
  for (std::size_t row = 0; row < n; ++row)
    for (std::size_t column = 0; column < n; ++column) {
      Rational entry = canon_rat_neg(matrix[row][column]);
      if (row == column) entry = canon_rat_add(entry, Rational{t});
      shifted[row][column] = entry;
    }
  return detail::rat_determinant(shifted);
}

/**
 * @details Monta o polinômio como árvore a partir de coeficientes crescentes.
 * @param coefficients Coeficientes em ordem crescente.
 * @param variable Variável do polinômio.
 * @return Expressão polinomial.
 */
Expression horner_tree(const std::vector<Rational>& coefficients, const Expression& variable) {
  Expression accumulator = canon_rat_expr(coefficients.back());
  for (long long index = static_cast<long long>(coefficients.size()) - 2; index >= 0; --index)
    accumulator = (accumulator * variable)
                  + canon_rat_expr(coefficients[static_cast<std::size_t>(index)]);
  return accumulator;
}

/**
 * @details Constrói um autovetor de matriz 2×2 para um autovalor.
 * @return Autovetor (b, λ−a) ou (λ−d, c), conforme a entrada não nula.
 */
Vector eigen_vector_2x2(const RatGrid& matrix, const Expression& eigenvalue) {
  if (!matrix[0][1].is_zero())
    return Vector{canon_rat_expr(matrix[0][1]), eigenvalue - canon_rat_expr(matrix[0][0])};
  return Vector{eigenvalue - canon_rat_expr(matrix[1][1]), canon_rat_expr(matrix[1][0])};
}

/**
 * @details Indica se a matriz 2×2 é diagonal (entradas fora da diagonal zero).
 * @return true se as entradas fora da diagonal são zero.
 */
bool diagonal_matrix(const RatGrid& matrix) {
  return matrix[0][1].is_zero() && matrix[1][0].is_zero();
}

/**
 * @details Monta um Eigenpair a partir de valor, multiplicidade e base.
 * @return Eigenpair com valor, multiplicidade e base.
 */
Eigenpair pair_for(const Expression& eigenvalue, long long multiplicity,
                   std::vector<Vector> basis) {
  Eigenpair pair;
  pair.value = eigenvalue;
  pair.algebraic_multiplicity = multiplicity;
  pair.eigenspace_basis = std::move(basis);
  return pair;
}

/**
 * @details Dá a base de autovetores de uma matriz diagonal 2×2.
 * @return Eixos correspondentes ao autovalor; se ambos os valores coincidem, os dois eixos.
 */
std::vector<Vector> diagonal_basis(const RatVec& diagonal, const Expression& eigenvalue) {
  const bool matches_first = eigenvalue == canon_rat_expr(diagonal[0]);
  if (!matches_first) return {Vector{number(0), number(1)}};
  if (diagonal[0] != diagonal[1]) return {Vector{number(1), number(0)}};
  return {Vector{number(1), number(0)}, Vector{number(0), number(1)}};
}

/**
 * @details Computa os pares autovalor/base para matriz racional 2×2.
 * @return Vetor de Eigenpair, com multiplicidade 2 quando a raiz é repetida,
 * ou nullopt se o determinante não for provado (nunca dobra falha para 0).
 */
std::optional<std::vector<Eigenpair>> two_by_two_pairs(const RatGrid& matrix) {
  const auto determinant = detail::rat_determinant(matrix);
  if (!determinant) return std::nullopt;
  const auto roots = solver_detail::quadratic_roots(
      Rational{1}, canon_rat_neg(canon_rat_add(matrix[0][0], matrix[1][1])), *determinant);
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

/**
 * @details Indica se uma entrada é parâmetro (símbolo ou racional).
 * @return true se a entrada é Symbol ou Rational.
 */
bool entry_is_parameter(const Expression& entry) {
  return entry.type() == identity_of(AtomicNodeType::Symbol) || entry.type() == identity_of(NumericNodeType::Rational);
}

/**
 * @details Indica se um valor é literal racional zero.
 * @return true se o valor é Rational zero.
 */
bool is_literal_rational_zero(const Expression& value) {
  return value.type() == identity_of(NumericNodeType::Rational) && value.rational_value().is_zero();
}

/**
 * @details Lê uma entrada por índices 0-based.
 * @param row Linha, base 0.
 * @param column Coluna, base 0.
 * @return Entrada, ou nullopt fora do alcance / entrada nula guardada — nunca
 * Expression() nula vazando para aritmética.
 */
std::optional<Expression> entry_at(const Matrix& matrix, std::size_t row, std::size_t column) {
  return matrix.try_at(static_cast<long long>(row + 1), static_cast<long long>(column + 1));
}

/**
 * @details Testa a igualdade canônica de polinômios.
 * @return true somente se ambos são canonizáveis e iguais.
 */
bool canonically_same(const Expression& left, const Expression& right, CanonBudget& budget) {
  const auto lhs = canon_polynomial(left, Assumptions{}, budget);
  const auto rhs = canon_polynomial(right, Assumptions{}, budget);
  return lhs.has_value() && rhs.has_value() && *lhs == *rhs;
}

/**
 * @details Devolve o expoente de um átomo em um monômio.
 * @return Expoente do átomo, ou 0 se ausente.
 */
int mono_exponent(const MonoKey& mono, AtomKey atom) {
  for (const auto& pair : mono)
    // [POLÍTICA-STRINGS] comparação por ID internado (igualdade unívoca na tabela do dono).
    if (pair.first == atom) return static_cast<int>(pair.second);
  return 0;
}

/**
 * @details Remove até amount do expoente de um átomo em um monômio.
 * @param amount Quantidade a remover do expoente.
 * @return Monômio reduzido, preservando a ordem.
 */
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

/**
 * @details Multiplica dois monômios ordenados.
 * @return Monômio mesclado, fundindo expoentes de átomos comuns.
 */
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

/**
 * @details Indica se um denominador é constante (sem átomos).
 * @return true se nenhuma entrada tem monômio não vazio.
 */
bool denominator_is_constant(const CanonPoly& den) {
  for (const auto& entry : den)
    if (!entry.first.empty()) return false;
  return true;   // canon_rational_form garante den nao-nulo; constante != 0 preserva identidades
}

/**
 * @details Extrai a chave-átomo de uma expressão.
 * @return Chave, ou nullopt se a forma canônica não for monômio unitário com denominador constante.
 */
std::optional<AtomKey> atom_key_of(const Expression& atom, CanonBudget& budget) {
  const auto form = canon_rational_form(atom, Assumptions{}, budget);
  if (!form || !denominator_is_constant(form->den) || form->num.size() != 1) return std::nullopt;
  const auto& entry = *form->num.begin();
  if (entry.first.size() != 1 || entry.second != Rational{1}) return std::nullopt;
  // [POLÍTICA-STRINGS] o AtomId JÁ vive na chave canônica: devolvido direto, sem round-trip texto.
  return entry.first.front().first;
}

/**
 * @details Indica se um nó é Pow de expoente 1/2 (radical).
 * @return true se o nó é Pow com expoente 1/2.
 */
bool is_half_power(const Expression& node) {
  if (node.type() != identity_of(AlgebraicNodeType::Pow)) return false;
  const auto exponent = ast_arg_at(node, 1).try_rational();
  return exponent.has_value() && *exponent == Rational{1, 2};
}

/**
 * @details Encontra o primeiro radical (Pow de expoente 1/2) na árvore.
 * @return Nó radical, ou nullopt se nenhum existir.
 */
std::optional<Expression> first_radical(const Expression& node) {
  if (is_half_power(node)) return node;
  for (std::size_t i = 0; i < ast_arg_count(node); ++i) {
    if (const auto found = first_radical(ast_arg_at(node, i))) return found;
  }
  return std::nullopt;
}

struct SquareProof {
  std::optional<Expression> radical;   // vazio quando lambda nao traz radical (canal de igualdade direta)
  CanonPoly disc;               // radicando canonizado (preenchido somente com radical)
  AtomKey radical_key{};         // chave-átom (AtomId) do nó radical na forma canônica
  CanonBudget budget{4096};
};

/**
 * @details Prepara uma prova modular para autovalor com radical.
 * @return Prova com radical e radicando, ou nullopt se radical aninhado ou não atomizável.
 * @note Sem radical, devolve prova vazia (canal de igualdade direta).
 */
std::optional<SquareProof> square_proof(const Expression& lambda) {
  SquareProof proof;
  proof.radical = first_radical(lambda);
  if (!proof.radical) return proof;
  const auto key = atom_key_of(*proof.radical, proof.budget);
  if (!key) return std::nullopt;
  proof.radical_key = *key;
  const auto radicand = canon_polynomial(ast_arg_at(*proof.radical, 0), Assumptions{}, proof.budget);
  if (!radicand) return std::nullopt;
  proof.disc = *radicand;
  for (const auto& entry : proof.disc)   // radical aninhado no radicando: fail-closed
    if (mono_exponent(entry.first, proof.radical_key) != 0) return std::nullopt;
  return proof;
}

/**
 * @details Encontra o termo de maior expoente >= 2 em um átomo.
 * @return Par (monômio, coeficiente), ou nullopt se nenhum expoente maior que 1.
 */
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

/**
 * @details Acumula coeff·quotient·factor em um polinômio, anulando entradas que zeram.
 * @return Polinômio atualizado.
 */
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

// Desfecho tipado do gate de resíduo (T-06): um `bool` fundia três causas —
// resíduo provado não-zero, denominador não constante e teto de passos — e
// impedia E-01 de nomear a recusa. O teto de 256 passos é BudgetExhausted;
// resto não nulo é Refuted; forma sem denominador constante é Undecided.
enum class ResidualOutcome { Proven, Refuted, BudgetExhausted, Undecided };

/**
 * @details Reduz um polinômio módulo (s² − disc), substituindo s² por disc no maior expoente.
 * @return Proven se o resto é zero dentro de 256 passos; Refuted se o resto é não nulo;
 * BudgetExhausted se o teto de 256 passos é excedido.
 */
ResidualOutcome reduce_modulo_square(CanonPoly poly, const AtomKey& atom, const CanonPoly& disc) {
  for (int step = 0; step <= 256; ++step) {
    const auto victim = top_square_term(poly, atom);
    if (!victim) return canon_is_zero(poly) ? ResidualOutcome::Proven : ResidualOutcome::Refuted;
    const Rational coeff = victim->second;
    const MonoKey quotient = mono_without(victim->first, atom, 2);
    poly.erase(victim->first);
    poly = accumulate_product(poly, quotient, disc, coeff);
  }
  return ResidualOutcome::BudgetExhausted;
}

/**
 * @details Testa se um resíduo é zero como função, direto ou módulo s² = disc.
 * @return Proven se o zero é provado; Undecided quando a igualdade canônica não
 * fecha ou a forma não é módulo-constante (a API booleana de canon_rat_* não
 * distingue teto de refutação, logo Undecided é a leitura honesta);
 * Refuted/BudgetExhausted vêm da redução modular.
 */
ResidualOutcome residual_proven_zero(const Expression& residual, SquareProof& proof) {
  if (!proof.radical)
    return canon_rat_functions_equal(residual, number(0), Assumptions{}, proof.budget)
               ? ResidualOutcome::Proven
               : ResidualOutcome::Undecided;
  const auto form = canon_rational_form(residual, Assumptions{}, proof.budget);
  if (!form || !denominator_is_constant(form->den)) return ResidualOutcome::Undecided;
  return reduce_modulo_square(form->num, proof.radical_key, proof.disc);
}

/**
 * @details Calcula o produto interno da linha 0-based com um vetor.
 * @param row Linha, base 0.
 * @return Soma dos produtos da linha com o vetor.
 */
Expression row_dot(const Matrix& matrix, std::size_t row, const Vector& vector) {
  std::optional<Expression> accumulator;   // vazio = nenhum termo somado ainda (não Expression() nula)
  const auto& line = matrix.rows_data()[row];
  for (std::size_t column = 0; column < line.size(); ++column) {
    const Expression term = line[column] * vector[column];
    accumulator = accumulator ? *accumulator + term : term;
  }
  return accumulator.value_or(number(0));   // linha vazia: soma vazia é zero exato, não nula
}

/**
 * @details Verifica Av = λv linha a linha.
 * @return Proven se todos os resíduos são provados zero; o primeiro desfecho
 * não-proven encontrado (tamanho errado é Refuted).
 */
ResidualOutcome vector_proven(const Matrix& matrix, const Expression& lambda, const Vector& vector,
                              SquareProof& proof) {
  if (vector.size() != static_cast<std::size_t>(matrix.cols())) return ResidualOutcome::Refuted;
  for (std::size_t row = 0; row < static_cast<std::size_t>(matrix.rows()); ++row) {
    const Expression residual = row_dot(matrix, row, vector) - lambda * vector[row];
    const ResidualOutcome outcome = residual_proven_zero(residual, proof);
    if (outcome != ResidualOutcome::Proven) return outcome;
  }
  return ResidualOutcome::Proven;
}

/**
 * @details Devolve um candidato a autovetor somente após prová-lo.
 * @return Vetor, ou nullopt se a prova falhar.
 */
std::optional<Vector> verified_vector(const Matrix& matrix, const Expression& lambda,
                                      const Vector& candidate) {
  auto proof = square_proof(lambda);
  if (!proof || vector_proven(matrix, lambda, candidate, *proof) != ResidualOutcome::Proven)
    return std::nullopt;
  return candidate;
}

/**
 * @details Verifica cada vetor da base de um par.
 * @return Par, ou nullopt se algum vetor não for provado.
 */
std::optional<Eigenpair> verify_pair(const Matrix& matrix, Eigenpair pair) {
  for (const Vector& vector : pair.eigenspace_basis) {
    const auto proven = verified_vector(matrix, pair.value, vector);
    if (!proven) return std::nullopt;
  }
  return pair;
}

/**
 * @details Verifica pares e monta um EigenResult com failure None e canal de prova.
 * @return Resultado, ou nullopt se algum par não for verificado ou houver valor duplicado.
 * @note Cada vetor passa por verify_pair (gate ResidualZero) e os valores dos
 * pares são conferidos distintos (gate Distinctness): os gates registrados
 * em `result.proof` são exatamente as checagens executadas aqui — é deles
 * que `eigensystem()` deriva `origin`, não de `failure == None`.
 */
std::optional<EigenResult> assemble_pairs(const Matrix& matrix, std::vector<Eigenpair> pairs) {
// REVIEW(defect)[likely]: assemble_pairs pushes a ResidualZero Proven gate for a pair with an empty eigenspace_basis, because verify_pair loops over no vectors; expected at least one verified vector before recording Proven.
  EigenResult result;
  for (Eigenpair& pair : pairs) {
    const auto verified = verify_pair(matrix, pair);
    if (!verified) return std::nullopt;   // prova fechou em algum vetor: nada é publicado
    result.pairs.push_back(std::move(*verified));
    result.proof.gates.push_back(EigenGate{EigenGateKind::ResidualZero, EigenGateOutcome::Proven});
  }
  for (std::size_t i = 0; i < result.pairs.size(); ++i)
    for (std::size_t j = i + 1; j < result.pairs.size(); ++j)
      if (result.pairs[i].value == result.pairs[j].value) return std::nullopt;   // gate Distinctness refutado
  result.proof.gates.push_back(EigenGate{EigenGateKind::Distinctness, EigenGateOutcome::Proven});
  result.failure = FailureKind::None;
  return result;
}

/**
 * @details Calcula os pares de uma matriz diagonal 2×2 paramétrica.
 * @return Resultado verificado, ou nullopt se não diagonal ou se a prova falhar.
 */
std::optional<EigenResult> parametric_diagonal(const Matrix& matrix) {
  const auto off_diagonal_1 = entry_at(matrix, 0, 1);
  const auto off_diagonal_2 = entry_at(matrix, 1, 0);
  const auto first_opt = entry_at(matrix, 0, 0);
  const auto second_opt = entry_at(matrix, 1, 1);
  if (!off_diagonal_1 || !off_diagonal_2 || !first_opt || !second_opt) return std::nullopt;
  if (!is_literal_rational_zero(*off_diagonal_1) || !is_literal_rational_zero(*off_diagonal_2))
    return std::nullopt;
  const Expression first = *first_opt;
  const Expression second = *second_opt;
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

/**
 * @details Calcula os pares de uma matriz triangular 2×2 paramétrica.
 * @return Resultado verificado, ou nullopt se não triangular.
 */
std::optional<EigenResult> parametric_triangular(const Matrix& matrix) {
  const auto b_opt = entry_at(matrix, 0, 1);
  const auto c_opt = entry_at(matrix, 1, 0);
  const auto first_opt = entry_at(matrix, 0, 0);
  const auto second_opt = entry_at(matrix, 1, 1);
  if (!b_opt || !c_opt || !first_opt || !second_opt) return std::nullopt;
  const Expression b = *b_opt;
  const Expression c = *c_opt;
  const bool upper = !is_literal_rational_zero(b) && is_literal_rational_zero(c);
  const bool lower = is_literal_rational_zero(b) && !is_literal_rational_zero(c);
  if (!upper && !lower) return std::nullopt;
  const Expression first = *first_opt;
  const Expression second = *second_opt;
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

/**
 * @details Monta x² − tr(x) + det(x) de uma matriz 2×2 paramétrica.
 * @return Polinômio característico como árvore.
 */
std::optional<Expression> parametric_charpoly(const Matrix& matrix, const Expression& variable) {
  const auto a_opt = entry_at(matrix, 0, 0);
  const auto b_opt = entry_at(matrix, 0, 1);
  const auto c_opt = entry_at(matrix, 1, 0);
  const auto d_opt = entry_at(matrix, 1, 1);
  if (!a_opt || !b_opt || !c_opt || !d_opt) return std::nullopt;
  const Expression trace = *a_opt + *d_opt;
  const Expression det = *a_opt * *d_opt - *b_opt * *c_opt;
  return variable * variable - trace * variable + det;
}

/**
 * @details Constrói e verifica um candidato a autovetor no caso geral 2×2.
 * @return Vetor verificado, ou nullopt se diagonal pura ou se a prova falhar.
 */
std::optional<Vector> proven_candidate(const Matrix& matrix, const Expression& lambda) {
  const auto b_opt = entry_at(matrix, 0, 1);
  const auto c_opt = entry_at(matrix, 1, 0);
  const auto a_opt = entry_at(matrix, 0, 0);
  const auto d_opt = entry_at(matrix, 1, 1);
  if (!b_opt || !c_opt || !a_opt || !d_opt) return std::nullopt;
  const Expression b = *b_opt;
  const Expression c = *c_opt;
  std::optional<Vector> candidate;
  if (!is_literal_rational_zero(b)) candidate = Vector{b, lambda - *a_opt};
  else if (!is_literal_rational_zero(c)) candidate = Vector{lambda - *d_opt, c};
  if (!candidate) return std::nullopt;   // diagonais puras sao caso proprio
  return verified_vector(matrix, lambda, *candidate);
}

/**
 * @details Calcula os pares de uma matriz 2×2 paramétrica pelo polinômio característico.
 * @return Resultado, ou nullopt se colisão de binder, raízes inesperadas ou prova falhar.
 */
std::optional<EigenResult> parametric_general(const Matrix& matrix) {
  const Expression variable = symbol("__mat05_charvar__");
  for (std::size_t row = 0; row < 2; ++row)
    for (std::size_t column = 0; column < 2; ++column) {
      const auto entry = entry_at(matrix, row, column);
      if (!entry || *entry == variable) return std::nullopt;   // colisao/ausencia: ausencia
    }
  const auto charpoly = parametric_charpoly(matrix, variable);
  if (!charpoly) return std::nullopt;
  const auto roots = solver_detail::parametric_quadratic_roots(*charpoly, variable);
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

/**
 * @details Calcula o único par de uma matriz 1×1 paramétrica.
 * @return Resultado verificado, ou nullopt se a prova falhar.
 */
std::optional<EigenResult> parametric_one_by_one(const Matrix& matrix) {
  const auto entry = entry_at(matrix, 0, 0);
  if (!entry) return std::nullopt;
  return assemble_pairs(matrix, {pair_for(*entry, 1,
                                            std::vector<Vector>{Vector{number(1)}})});
}

/**
 * @details Tenta os caminhos paramétricos 1×1/2×2 (diagonal, triangular, geral).
 * @return Resultado, ou unsupported quando entradas não paramétricas ou dimensão fora do alcance.
 */
EigenResult parametric_fallback(const Matrix& matrix) {
  for (std::size_t row = 0; row < static_cast<std::size_t>(matrix.rows()); ++row)
    for (std::size_t column = 0; column < static_cast<std::size_t>(matrix.cols()); ++column) {
      const auto entry = entry_at(matrix, row, column);
      if (!entry || !entry_is_parameter(*entry)) return unsupported();
    }
  if (matrix.rows() == 1) return parametric_one_by_one(matrix).value_or(not_proven());
  if (matrix.rows() != 2) return unsupported();
  const std::optional<EigenResult> diagonal = parametric_diagonal(matrix);
  if (diagonal) return *diagonal;
  const std::optional<EigenResult> triangular = parametric_triangular(matrix);
  if (triangular) return *triangular;
  return parametric_general(matrix).value_or(not_proven());   // domínio paramétrico OK; gate não fechou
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

/**
 * @details Cria um EigenResult de orçamento esgotado na sonda de deflação.
 * @return Resultado com failure BudgetExhausted (E-01: teto cortou o
 * trabalho, retentável com maior teto — não é ausência matemática).
 */
EigenResult resource_limited() {
  EigenResult result;
  result.failure = FailureKind::BudgetExhausted;
  return result;
}

/**
 * @details Computa o polinômio característico denso crescente por interpolação em pontos inteiros.
 * @return Coeficientes crescentes mônicos, ou nullopt se grau ou termo líder inválido.
 */
std::optional<DensePoly> charpoly_dense(const RatGrid& grid) {
  const std::size_t n = grid.size();
  detail::RatVec xs;
  detail::RatVec ys;
  for (long long point = 0; point <= static_cast<long long>(n); ++point) {
    const auto value = charpoly_at(grid, point);
    if (!value) return std::nullopt;   // avaliação não provada invalida a interpolação
    xs.push_back(Rational{point});
    ys.push_back(*value);
  }
  const DensePoly coeffs = detail::lagrange_coefficients(xs, ys);
  if (coeffs.size() != n + 1 || coeffs.back() != Rational{1}) return std::nullopt;
  return coeffs;
}

enum class DeflateOutcome { Complete, Capped, Broken };

struct DeflatedRationals {
  DeflateOutcome outcome;
  DensePoly poly;
  std::vector<Rational> found;
};

/**
 * @details Deflaciona raízes racionais do polinômio por Ruffini até grau <= 2.
 * @param poly Polinômio a deflacionar, consumido por valor.
 * @return Desfecho (Complete se deflacionado, Capped se a sonda atinge o teto e
 * Broken se a divisão falhar), polinômio restante e raízes coletadas. O conjunto
 * de raízes já sondadas é estado interno desta função.
 * @note Re-tenta com tried vazio para potências puras (t−r)^n.
 */
DeflatedRationals deflate_rationals(DensePoly poly) {
  solver_detail::RationalTriedSet tried;
  std::vector<Rational> found;
  const auto finish = [&found, &poly](DeflateOutcome outcome) {
    return DeflatedRationals{outcome, std::move(poly), std::move(found)};
  };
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
        return finish(probe.capped ? DeflateOutcome::Capped : DeflateOutcome::Complete);
      const solver_detail::RationalProbe repeat =
          solver_detail::probe_rational_root(poly, {}, kSld01ProbeLimit);
      if (!repeat.root) return finish(probe.capped ? DeflateOutcome::Capped : DeflateOutcome::Complete);
      const auto repeated = solver_detail::deflate_by_root(poly, *repeat.root);
      if (!repeated) return finish(DeflateOutcome::Broken);
      found.push_back(*repeat.root);   // NO second insert into tried: this IS the repeat
      poly = std::move(*repeated);
      continue;
    }
    const auto deflated = solver_detail::deflate_by_root(poly, *probe.root);
    if (!deflated) return finish(DeflateOutcome::Broken);
    tried.insert({*probe.root, *probe.root});
    found.push_back(*probe.root);
    poly = std::move(*deflated);
  }
  return finish(DeflateOutcome::Complete);
}

/**
 * @details Calcula uma base do núcleo de A − λI em racionais.
 * @return Base, ou vazia se o Gauss é indecidido ou inconsistente.
 */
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

struct SplitAccumulator {
  Rational u;
  Rational w;
  Rational d;
  bool radical_seen = false;
};

/**
 * @details Classifica um termo aditivo como racional ou coef·√m.
 * @param accumulator Acumulador corrente, consumido por valor.
 * @return Acumulador atualizado, ou nullopt se multi-átomo ou forma estranha
 * (inclui segundo radical com radicando distinto).
 */
std::optional<SplitAccumulator> classify_split_mul_term(const Expression& term,
                                                        SplitAccumulator accumulator) {
  const auto value = detail::try_rational_entry(term);
  if (value) {
    accumulator.u = canon_rat_add(accumulator.u, *value);
    return accumulator;
  }
  std::vector<Expression> factors;
  canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
  Rational coeff{1};
  Expression inner;
  for (const Expression& factor : factors) {
    const auto coefficient = detail::try_rational_entry(factor);
    if (coefficient) coeff = canon_rat_mul(coeff, *coefficient);
    else if (inner.is_null()) inner = factor;
    else return std::nullopt;
  }
  if (!is_half_power(inner)) return std::nullopt;
  const auto base = ast_arg_at(inner, 0).try_rational();
  if (!base) return std::nullopt;
  if (accumulator.radical_seen && accumulator.d != *base) return std::nullopt;
  accumulator.d = *base;
  accumulator.radical_seen = true;
  accumulator.w = canon_rat_add(accumulator.w, coeff);
  return accumulator;
}

/**
 * @details Decompõe um autovalor como u + w√d.
 * @return Decomposição, ou nullopt se racional, d quadrado, w zero ou forma multi-átomo.
 */
std::optional<RadicalSplit> split_add_radical(const Expression& lambda) {
  std::vector<Expression> terms;
  canon_flatten(lambda, identity_of(AlgebraicNodeType::Add), terms);
  SplitAccumulator accumulator;
  const std::vector<Expression> single{lambda};
  for (const Expression& term : terms.empty() ? single : terms) {
    const auto next = classify_split_mul_term(term, accumulator);
    if (!next) return std::nullopt;
    accumulator = std::move(*next);
  }
  if (!accumulator.radical_seen || accumulator.w.is_zero()) return std::nullopt;   // forma racional: outro canal
  if (detail::exact_sqrt(accumulator.d)) return std::nullopt;   // d quadrado => lambda racional ([D6-move] migrated qualifier)
  return RadicalSplit{accumulator.u, accumulator.w, accumulator.d};
}

/**
 * @details Divide um polinômio por t² + Bt + C mônico.
 * @param big_b Coeficiente de t.
 * @param big_c Termo constante.
 * @return Par {quociente, resto} em ordem crescente.
 */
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

/**
 * @details Certifica a multiplicidade de u + w√d por divisões exatas pelo polinômio mínimo.
 * @return Contagem de divisões exatas.
 * @note Irredutível sobre Q quando d não é quadrado.
 */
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

/**
 * @details Prova que λ é raiz do resíduo pós-deflação.
 * @return true se p(λ) ≡ 0 é provado.
 */
bool root_value_proven(const DensePoly& residual, const Expression& lambda) {
  auto established = square_proof(lambda);   // nao-const: residual_proven_zero consome por referencia
  if (!established) return false;
  return residual_proven_zero(solver_detail::dense_to_expression(residual, lambda), *established) ==
         ResidualOutcome::Proven;
}

/**
 * @details Monta uma entrada certificada para autovalor radical de resíduo.
 * @return Entrada, ou nullopt se valor, decomposição ou multiplicidade não provados.
 * @note A base permanece vazia: ausência geométrica honesta.
 */
std::optional<CertifiedRoot> residual_root_entry(const DensePoly& residual,
                                                const Expression& lambda) {
  if (!root_value_proven(residual, lambda)) return std::nullopt;
  if (is_complex_number(lambda)) return std::nullopt;   // complexo grau>=3: familia D28
  const auto split = split_add_radical(lambda);
  if (!split) return std::nullopt;                      // multiatomico/forma estranha
  const auto multiplicity = certified_multiplicity(residual, *split);
  if (!multiplicity || *multiplicity < 1) return std::nullopt;
  CertifiedRoot entry;
  entry.value = lambda;
  entry.multiplicity = *multiplicity;
  return entry;                                        // basis vazia: gap geometrico declarado
}

/**
 * @details Fecha as raízes de resíduos quadráticos, biquadrados ou quartos de Ferrari.
 * @return Raízes, ou nullopt se cubo preso ou grau >= 5.
 */
// REVIEW(unhandled)[confirmed]: closed_residual_roots returns nullopt for residual.size() == 4 (cubic) with no Cardano call in eigen.cpp, although the file header promises cubic residuals via cardano_detail; expected Cardano roots or a documented cubic gap in the public header.
std::optional<std::vector<Expression>> closed_residual_roots(const DensePoly& residual) {
  if (residual.size() == 3)
    return solver_detail::quadratic_roots(residual[2], residual[1], residual[0]);
  if (residual.size() == 5 && solver_detail::is_even_quartic(residual))
    return solver_detail::even_quartic_roots(residual, false);
  if (residual.size() == 5)
    return solver_detail::ferrari_rational_factorization(residual, kSld01ProbeLimit);
  return std::nullopt;
}

/**
 * @details Agrupa raízes racionais deflacionadas com multiplicidades e núcleos.
 * @return Entradas certificadas ordenadas, ou nullopt se algum núcleo é vazio.
 */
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

std::optional<std::vector<Rational>> route_residual_rational(const DensePoly& residual,
                                                             const Expression& lambda);

struct ResidualAppend {
  std::vector<Rational> found;
  std::vector<CertifiedRoot> roots;
};

/**
 * @details Coleta as raízes do resíduo fechado, racionais e radicais.
 * @return Raízes racionais (com multiplicidade) e entradas radicais, ou
 * nullopt se o resíduo não fechar ou alguma raiz não for certificada.
 * Um resíduo com menos de 2 coeficientes (split total) devolve listas vazias.
 */
std::optional<ResidualAppend> append_residual_entries(const DensePoly& residual) {
  ResidualAppend appended;
  if (residual.size() < 2) return appended;                 // split total: nada restante
  const auto tail = closed_residual_roots(residual);
  if (!tail) return std::nullopt;
  for (const Expression& lambda : *tail) {
    if (detail::try_rational_entry(lambda)) {           // racional defensivo de residuo:
      const auto routed = route_residual_rational(residual, lambda);   // contagem certificada
      if (!routed) return std::nullopt;
      appended.found.insert(appended.found.end(), routed->begin(), routed->end());
      continue;
    }
    const auto entry = residual_root_entry(residual, lambda);
    if (!entry) return std::nullopt;
    appended.roots.push_back(*entry);
  }
  return appended;
}

/**
 * @details Fecha um resultado de grau >= 3 verificando a soma das multiplicidades.
 * @return EigenResult, ou nullopt se a soma difere do grau ou há valores duplicados.
 */
std::optional<EigenResult> finish_higher(const std::vector<CertifiedRoot>& roots, long long degree) {
  long long total = 0;
  for (const CertifiedRoot& root : roots) total += root.multiplicity;
  if (total != degree) return std::nullopt;   // gate Multiplicity refutado: soma != grau
  for (std::size_t i = 0; i < roots.size(); ++i)
    for (std::size_t j = i + 1; j < roots.size(); ++j)
      if (roots[i].value == roots[j].value) return std::nullopt;   // gate Distinctness refutado
  EigenResult result;
  // Gates executados aqui (soma das multiplicidades e ausência de duplicatas);
  // a prova residual de cada raiz já fechou em append_residual_entries/rational_entries.
  result.proof.gates.push_back(EigenGate{EigenGateKind::Multiplicity, EigenGateOutcome::Proven});
  result.proof.gates.push_back(EigenGate{EigenGateKind::Distinctness, EigenGateOutcome::Proven});
  for (const CertifiedRoot& root : roots)
    result.pairs.push_back(pair_for(root.value, root.multiplicity, root.basis));
  result.failure = FailureKind::None;
  return result;
}

struct AbsorbedLinearResidual {
  DensePoly residual;
  std::optional<Rational> root;   // preenchido somente quando um resíduo linear foi absorvido
};

/**
 * @details Absorve um resíduo linear (grau 1) como raiz racional exata.
 * @return Resíduo restante (vazio quando linear absorvido, inalterado quando
 * não linear) e a raiz absorvida, se houver; nullopt se a divisão falhar.
 */
std::optional<AbsorbedLinearResidual> absorb_linear_residual(const DensePoly& residual) {
  if (residual.size() != 2) return AbsorbedLinearResidual{residual, std::nullopt};
  const auto root = canon_rat_div(canon_rat_neg(residual[0]), residual[1]);
  if (!root) return std::nullopt;
  return AbsorbedLinearResidual{DensePoly{Rational{}}, *root};
}

/**
 * @details Conta a multiplicidade de uma raiz racional por divisões sintéticas exatas.
 * @return Cópias da raiz, uma por divisão exata, ou nullopt se não racional
 * ou sem nenhuma divisão exata.
 */
std::optional<std::vector<Rational>> route_residual_rational(const DensePoly& residual,
                                                             const Expression& lambda) {
  const auto value = detail::try_rational_entry(lambda);
  if (!value) return std::nullopt;
  DensePoly current = residual;
  long long count = 0;
  while (true) {
    const auto deflated = solver_detail::deflate_by_root(current, *value);
    if (!deflated) break;
    current = std::move(*deflated);
    ++count;
  }
  if (count < 1) return std::nullopt;
  return std::vector<Rational>(static_cast<std::size_t>(count), *value);
}

/**
 * @details Resolve o caso racional de grau >= 3 por charpoly, deflação e fechamento.
 * @return Resultado, ou nullopt quando charpoly, deflação ou fechamento falham.
 * @note ResourceLimit quando a sonda atinge o teto.
 */
std::optional<EigenResult> attempt_higher_degree(long long degree, const RatGrid& grid) {
  const auto dense = charpoly_dense(grid);
  if (!dense) return std::nullopt;
  DensePoly residual = *dense;
  std::vector<Rational> found;
  const DeflatedRationals deflated = deflate_rationals(std::move(residual));
  if (deflated.outcome == DeflateOutcome::Broken) return std::nullopt;
  if (deflated.outcome == DeflateOutcome::Capped) return resource_limited();
  residual = deflated.poly;
  found = deflated.found;
  const auto absorbed = absorb_linear_residual(residual);
  if (!absorbed) return std::nullopt;
  residual = absorbed->residual;
  if (absorbed->root) found.push_back(*absorbed->root);
  std::vector<CertifiedRoot> symbolic;
  const auto appended = append_residual_entries(residual);
  if (!appended) return std::nullopt;
  found.insert(found.end(), appended->found.begin(), appended->found.end());
  symbolic.insert(symbolic.end(), appended->roots.begin(), appended->roots.end());
  auto entries = rational_entries(grid, found);   // racionais da deflacao + residuo, agrupados
  if (!entries) return std::nullopt;
  entries->insert(entries->end(), symbolic.begin(), symbolic.end());
  return finish_higher(*entries, degree);
}

}  // namespace

bool EigenProof::all_proven() const {
  if (gates.empty()) return false;
  for (const EigenGate& gate : gates)
    if (gate.outcome != EigenGateOutcome::Proven) return false;
  return true;
}

// REVIEW(contract)[confirmed]: eigensystem ignores ClosedFormPolicy entirely; the companion matrix of x^3-2 returns NotProven with RootObjects (and by default), although the header promises degree >= 3 via Ruffini or RootOf according to the policy; expected RootOf values under RootObjects/Auto or a Cardano result under Radicals.
EigenResult eigensystem(const Matrix& matrix, ClosedFormPolicy) {
  if (matrix.rows() != matrix.cols()) {
    EigenResult refused;
    refused.failure = FailureKind::InvalidArgument;
    return refused;
  }
  /* [T-06/P-01] chokepoint local: `origin` é DERIVADO do canal de prova
   * (proof.all_proven()), nunca de `failure == None`. Todo caminho que publica
   * passa por assemble_pairs (gate ResidualZero por vetor) ou finish_higher
   * (gates Multiplicity/Distinctness); um None sem gates registrados fica
   * Unverified. Recusas tipadas ficam no default Unverified. */
  auto finished = [](EigenResult r) {
    r.origin = (r.failure == FailureKind::None && r.proof.all_proven())
                   ? ProofOrigin::ExactComputation
                   : ProofOrigin::Unverified;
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
    // Tentativa SLD-01 feita e sem fechamento: NotProven (BudgetExhausted já vem
    // tipado de resource_limited(); nullopt aqui é falha de prova/deflação).
    return finished(attempt_higher_degree(matrix.rows(), *grid).value_or(not_proven()));
  }
  const auto grid = detail::try_rational_grid(matrix);
  if (!grid) return finished(parametric_fallback(matrix));   // MAT-05: coeficientes paramétricos simples
  // Caminhos racionais 1×1/2×2: MESMO gate de resíduo (assemble_pairs) dos
  // demais — antes publicavam `failure = None` sem nenhuma checagem de A·v = λ·v.
  if (matrix.rows() == 1) {
    const Eigenpair pair = pair_for(canon_rat_expr((*grid)[0][0]), 1,
                                    std::vector<Vector>{Vector{number(1)}});
    return finished(assemble_pairs(matrix, {pair}).value_or(not_proven()));
  }
  const auto pairs = two_by_two_pairs(*grid);
  if (!pairs) return finished(not_proven());   // determinante não provado
  return finished(assemble_pairs(matrix, *pairs).value_or(not_proven()));
}

/**
 * @details Testa se uma entrada participa do domínio Q(átomos livres) do charpoly simbólico.
 * @return true se racional exato ou contém símbolo livre.
 * @note Irracionais puramente numéricos não participam.
 */
bool dec51_entry_participates(const Expression& entry) {
  if (entry.is_null()) return false;
  std::vector<Expression> pending{entry};
  while (!pending.empty()) {
    const Expression head = pending.back();
    pending.pop_back();
    if (head.type() == identity_of(AtomicNodeType::Symbol)) return true;
    for (std::size_t i = 0; i < ast_arg_count(head); ++i) pending.push_back(ast_arg_at(head, i));
  }
  return entry.type() == identity_of(NumericNodeType::Rational);
}

/**
 * @details Calcula det(tI − A) simbólico via determinant() como dono único.
 * @return Polinômio, ou nullopt fora do domínio Q(átomos) ou do teto.
 * @note Nenhuma álgebra de cofator/Bareiss é reimplementada aqui.
 */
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

/**
 * @details Testa se algum símbolo da matriz tem o mesmo nome de texto que a variável.
 * @return true se há colisão.
 * @note Comparação por texto, conservadora.
 */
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
    if (head.type() == identity_of(AtomicNodeType::Symbol)) {
      if (symbol_of(head).text() == target) return true;
      continue;
    }
    for (std::size_t i = 0; i < ast_arg_count(head); ++i) pending.push_back(ast_arg_at(head, i));
  }
  return false;
}

Result<Expression> characteristic_polynomial(const Matrix& matrix, const Expression& variable) {
  if (matrix.rows() != matrix.cols())
    return Error{FailureKind::InvalidArgument, FailureDetail::CharacteristicPolynomialExigeMatrizQuadrada};
  if (variable.is_null() || variable.type() != identity_of(AtomicNodeType::Symbol))
    return Error{FailureKind::InvalidArgument,
                 FailureDetail::CharacteristicPolynomialAVariavelPrecisaSerUmSymbol};
  // [SHC-097] Colisao de binder: charpoly(A;t) pressupoem entradas CONSTANTES relativas a t.
  // Um token Symbol com o MESMO nome de t colapsa var-var -> 0 dentro de det(tI-A) e publicava
  // literalmente 0 (S1 false-silent medido PRE-fix; o proprio sympy tambem publica 0 para
  // det(xI-A) colidente — a entrada e mal-posta, nao um gap de capacidade). Sem tecnica limpa
  // de alfa-renome para a variavel do chamador (renomear mudaria o objeto devolvido), a colisao
  // vira RECUSA NOMEADA: ausencia sobre suposicao (DEC-04/DEC-10).
  if (shc097_binder_collides(matrix, variable))
    return Error{FailureKind::InvalidArgument,
                 FailureDetail::CharacteristicPolynomialVariavelColideComSimboloDaMatriz};
  // REVIEW(unhandled)[confirmed]: characteristic_polynomial([[2+3]], t) -> try_rational_grid rejects the non-literal rational entry and dec51_entry_participates rejects it too, so NotSupported; expected t - 5 from the canonical polynomial route.
  const auto grid = detail::try_rational_grid(matrix);
  if (!grid) {
    // [SHC-056/DEC-51] rota Q(atomos-livres): det(tI-A) via machinery canonico; fora do dominio
    // (irracionais puramente numericos / teto MAT-03) segue a ausencia honesta anterior.
    if (const auto symbolic = symbolic_charpoly(matrix, variable)) return *symbolic;
    return Error{FailureKind::NotSupported,
                 FailureDetail::CharacteristicPolynomialForaDoDominioRacionalSimbolico};
  }
  // Interpolação densa via charpoly_dense (dono único): aqui só resta a renderização.
  const auto coeffs = charpoly_dense(*grid);
  if (coeffs) return horner_tree(*coeffs, variable);
  return Error{FailureKind::NotSupported, FailureDetail::CharacteristicPolynomialCharpolyForaDoTeto};
}

// REVIEW(contract)[confirmed]: diagonalize never assigns report.conditions, so it stays empty even for parametric matrices such as diag(a, b) published as diagonalizable; expected the conditions under which the eigensystem result holds, or the conditions field removed from the report.
DiagonalizationReport diagonalize(const Matrix& matrix) {
  DiagonalizationReport report;
  const EigenResult eigen = eigensystem(matrix);
  if (eigen.failed()) {
    report.failure = eigen.failure;
    report.reason = FailureDetail::EigensystemFailed;
    return report;   // decided=false: ausência do eigensystem não é prova de não-diagonalizável
  }
  for (const Eigenpair& pair : eigen.pairs)
    if (is_complex_number(pair.value)) {
      // Real-only: autovalor complexo (par conjugado) diagonaliza sobre ℂ, não sobre ℝ.
      report.decided = true;
      report.reason = FailureDetail::DiagonalizeRealOnly;
      return report;
    }
  std::size_t total_basis = 0;
  bool any_empty_basis = false;
  for (const Eigenpair& pair : eigen.pairs) {
    total_basis += pair.eigenspace_basis.size();
    if (pair.eigenspace_basis.empty()) any_empty_basis = true;
  }
  if (eigen.pairs.empty()) {
    // Real-only: sem par real (ex. rotação [[0,-1],[1,0]], autovalores ±i) — sobre ℂ é
    // diagonalizável, sobre ℝ não há diagonalização real.
    report.decided = true;
    report.reason = FailureDetail::DiagonalizeRealOnly;
    return report;
  }
  if (static_cast<long long>(total_basis) == matrix.rows()) {
    for (const Eigenpair& pair : eigen.pairs)
      for (const Vector& vector : pair.eigenspace_basis)
        if (static_cast<long long>(vector.size()) != matrix.rows()) {
          report.reason = FailureDetail::EigensystemBasisIncomplete;
          return report;   // decided=false: vetor fora da dimensão não prova nada
        }
    std::vector<Vector> columns;
    Vector diagonal_entries;
    for (const Eigenpair& pair : eigen.pairs)
      for (const Vector& vector : pair.eigenspace_basis) {
        columns.push_back(vector);
        diagonal_entries.push_back(pair.value);
      }
    std::vector<Vector> rows(static_cast<std::size_t>(matrix.rows()));
    for (std::size_t row = 0; rows.size() > row; ++row)
      for (std::size_t col = 0; columns.size() > col; ++col) rows[row].push_back(columns[col][row]);
    const auto p = Matrix::from_rows(rows);
    if (!ok(p)) { report.failure = FailureKind::InvalidArgument; report.reason = FailureDetail::EigensystemFailed; return report; }
    report.p = value_of(p);
    report.d = Matrix::diagonal(diagonal_entries);
    report.diagonalizable = true;
    report.decided = true;
    return report;
  }
  if (any_empty_basis) {
    // Base incompleta (RootOf sem prova / ausência geométrica): falso false proibido (N7.6).
    report.reason = FailureDetail::EigensystemBasisIncomplete;
    return report;   // decided=false
  }
  report.decided = true;
  report.reason = FailureDetail::NotDiagonalizable;   // Σ dim E_λ < n com bases provadas não vazias (ex. shear)
  return report;
}

}  // namespace symmath

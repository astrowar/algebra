// Programacao linear EXATA por simplex em aritmética racional (lp_detail.hpp).
// Ver include/symmath/linalg/linear_programming.hpp: sentido por enum, dominios explicitos no
// tipo e status Optimal/Infeasible/Unbounded em vez de valor mudo.
//
// Convencao documentada: o custo é MINIMIZADO (convencao LinearProgramming da Wolfram).
//
// MAT-01 — VARIÁVEIS LIMITADAS via SUBSTITUIÇÃO PADRÃO DE BOUNDED VARIABLE, na camada do driver
// (lp_detail permanece agnóstico de domínio): cada variável de decisão é transformada na forma
// canônica não-negativa que build_standard_form já espera:
//   * lower bound finito l (explícito ou default de assume_nonnegative=true): x = l + y, y >= 0.
//     O rhs absorve -A*l, o custo absorve a constante c*l; upper bound finito u vira linha extra
//     y <= u - l (AtMost, com flip de rhs tratado por build_standard_form); variável FIXA
//     (l == u) degenera nessa linha com rhs 0, sem machinery adicional.
//   * sem lower bound (só possível com assume_nonnegative = false): variável LIVRE é separada em
//     diferença x = p - q, p, q >= 0 (colunas expandidas). A degeneracidade resultante
//     (p e q básicos simultâneos em zero) é coberta pela regra de Bland já existente.
// Bound explícito SOBRESCRVE o default de assume_nonnegative para aquela variável; entradas
// duplicadas para a mesma variável: última vence (determinística). lb > ub => reject (D8/D17).
//
// CERTIFICADOS (herdados sem mudança do machinery de fase):
//   * Infeasible — residual das artificiais > 0 ao fim da fase 1 (combinação de Farkas implícita
//     sobre as linhas); bounds negativos/fixed só deslocam rhs, não enfraquecem a prova.
//   * Unbounded — coluna melhorante sem razão positiva (ray explicito no espaço expandido; sua
//     pré-imagem pela substituição é direção de descida verdadeira: e_j -> e_j ou e_p - e_q).
// FRONTIER coberta DEPOIS de MAT-01 (assume_nonnegative × tipo de bound):
//   true  × bounds vazias ......................... suportado (como antes; caminho trivial intacto)
//   true  × lb finito (qualquer sinal), ub ausente/finito, lb==ub ... suportado
//   false × lb explícito por variável ............. suportado
//   false × variável sem lb (livre) ............... suportado via split p - q
//
// MAT-02 — ENTRADAS SIMBÓLICAS CONTROLADAS, reaproveitando o DONO ÚNICO do canonical-kernel
// (canon_polynomial/CanonPoly/CanonAtoms/canon_render de internal/poly_canon.hpp; zero quarta
// representação de aritmética). Cada entrada é normalizada como polinômio canônico em átomos
// livres com coeficientes Racionais EXATOS. Domínio paramétrico publicado (PROVADO, nunca chute):
//   * constraints/rhs/bounds precisam REDUZIR a racionais constantes após normalização (símbolo
//     livre neles exigiria decidir sinais/pivôs indecidíveis => ausência honesta);
//   * o custo pode ser polinômio nos símbolos, mas só se publica quando CADA monômio do custo está
//     no rowspace RACIONAL das linhas de IGUALDADE do sistema (linhas Equal + bounds fixas lb==ub):
//     g_M = lambda_M . A_eq com lambda_M racional EXATO => o custo é CONSTANTE no conjunto viável
//     (c.d = lambda.(A_eq.d) = 0 para todo deslocamento viável d — certificado Farkas-racional);
//     logo qualquer ponto viável é ótimo e o valor obj = sum_M (lambda_M . b_eq) . M é um polinômio
//     em símbolos construído por canon_render. VERIFICAÇÃO DUPLA interna: delta avaliado no ponto
//     publicado deve ser EXATAMENTE lambda_M . b_row senão a publicação cai para ausência.
//     GUARDA DE CHAVE (sonoridade): além disso cada monômio precisa ter chave vazia (constante) ou
//     UM único átomo com expoente 1 — a API liga decisão por posição, não por nome, então chaves
//     ambíguas (x·y, a²) têm leitura dupla parâmetro-vs-variável e caem em ausência (ver repro do
//     revisor pinado abaixo: min x·y s.a. x==3 com y livre NÃO pode publicar Optimal).
//   * Infeasible continua PROVADO pela fase 1 independentemente do custo simbólico (pinado em teste).
// Continua NotSupported (ausência honesta, nunca palpite/double): símbolo-livre em constraints/rhs/
// bounds; formas não polynomializáveis (divisão por átomo, Lambda/List/Piecewise/etc.); monômios de
// custo fora do rowspace das igualdades (o ótimo passa a depender do SINAL dos símbolos); Unbounded
// sob custo simbólico não-monômico-certificado (exigiria decisão de sinal). Sem campo público novo:
// dual/ray publicado continuaria gap (LpResult não tem onde hospedar).
#include "symmath/linalg/linear_programming.hpp"

#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "internal/poly_canon.hpp"
#include "linalg/lp_detail.hpp"
#include "internal/rat_detail.hpp"
#include "symmath/core/trap.hpp"

namespace symmath {

namespace {

using RatVec = detail::RatVec;
using RatGrid = detail::RatGrid;

/**
 * @details Cria um LpResult de recusa NotSupported (ausência honesta).
 * @return LpResult com status Unknown e failure NotSupported.
 */
LpResult unsupported(const char* reason) {
  LpResult result;
  result.status = LpStatus::Unknown;
  result.failure = FailureKind::NotSupported;   // motivo explicito: nada de "otimo" silencioso
  (void)reason;
  return result;
}

/**
 * @details Devolve a unidade com sinal conforme sign.
 * @return 1 se sign > 0, senão −1.
 */
Rational signed_unit(int sign) {
  return sign > 0 ? Rational{1} : canon_rat_neg(Rational{1});
}

/**
 * @details Resolve o caso sem restrições a partir dos custos expandidos.
 * @return LpResult Optimal com objetivo 0, ou Unbounded sem solução/objetivo.
 * @note Sem restrições, o domínio é todo o cone não negativo (ou split).
 */
// REVIEW(defect)[confirmed]: trivial_no_constraints for cost {1, 2} with no constraints returns status Optimal, objective 0 and an empty solution; expected the zero vector of length n ({0, 0}), as solve_without_rows returns for the expanded path.
LpResult trivial_no_constraints(const detail::RatVec& values) {
  LpResult result;
  bool unbounded_direction = false;
  for (const Rational& entry : values)
    if (entry.is_negative()) unbounded_direction = true;
  result.status = unbounded_direction ? LpStatus::Unbounded : LpStatus::Optimal;
  if (!unbounded_direction) result.objective = canon_rat_expr(Rational{});
  result.failure = FailureKind::None;
  return result;
}

// ---------------------------------------------------------------------------
// MAT-02: leitura canonica das entradas (dono unico: poly_canon; budget LOCAL, contrato C1).
struct ParsedProgram {
  std::size_t n = 0;
  bool fully_rational = true;                   // falso => ramo paramétrico MAT-02
  detail::RatGrid matrix;                       // restricoes SEMPRE racionais (fronteira R1)
  detail::RatVec rhs;                          // idem
  detail::RatVec cost;                         // projeção racional do custo (usada só se fully_rational)
  std::vector<CanonPoly> cost_polys;           // custo: poligonios em atomos livres
  CanonBudget budget;                          // scratch local desta chamada (sem estado global)
  CanonAtoms atoms;                            // registro atomos->Expression p/ canon_render
};

/**
 * @details Canonicaliza uma entrada como CanonPoly.
 * @return true se polynomializável; false caso contrário.
 * @note Acumula orçamento e átomos em parsed.
 */
bool parse_entry(const Expression& entry, ParsedProgram& parsed, CanonPoly& out) {
  const auto poly = canon_polynomial(entry, Assumptions{}, parsed.budget, &parsed.atoms);
  if (!poly) return false;                      // nao polynomializavel: ausencia honesta
  out = std::move(*poly);
  return true;
}

/**
 * @details Extrai a parte constante de um CanonPoly.
 * @return Racional se o polinômio é constante (vazio é 0), senão nullopt.
 */
std::optional<Rational> constant_part(const CanonPoly& poly) {
  if (poly.size() == 1 && poly.begin()->first.empty()) return poly.begin()->second;
  if (poly.empty()) return Rational{};          // identicamente nulo
  return std::nullopt;                         // contem atomo livre: nao e constante
}

/**
 * @details Lê uma entrada que precisa ser racional constante.
 * @return Racional, ou nullopt se contém símbolo livre ou não é polynomializável.
 */
std::optional<Rational> rational_of_entry(const Expression& entry, ParsedProgram& parsed) {
  if (const auto direct = detail::try_rational_entry(entry)) return *direct;
  CanonPoly poly;
  if (!parse_entry(entry, parsed, poly)) return std::nullopt;
  return constant_part(poly);
}

/**
 * @details Parseia um programa em matriz/rhs/custos racionais e polinômios de custo.
 * @return ParsedProgram, ou nullopt se restrição/rhs não racionais ou entrada não polynomializável.
 * @note O custo pode ser simbólico (fully_rational = false).
 */
std::optional<ParsedProgram> parse_program(const LinearProgram& program) {
  ParsedProgram parsed;
  parsed.n = program.cost.size();
  for (const Expression& entry : program.cost) {
    CanonPoly poly;
    if (!parse_entry(entry, parsed, poly)) return std::nullopt;
    const auto constant = constant_part(poly);
    parsed.fully_rational = parsed.fully_rational && constant.has_value();
    parsed.cost.push_back(constant.value_or(Rational{}));   // usado apenas no caminho racional
    parsed.cost_polys.push_back(std::move(poly));
  }
  const long long rows = program.constraints.rows();
  parsed.matrix.reserve(static_cast<std::size_t>(rows));
  for (long long row = 1; row <= rows; ++row) {
    detail::RatVec line;
    for (long long column = 1; column <= program.constraints.cols(); ++column) {
      const auto value = rational_of_entry(value_of(program.constraints.at(row, column)), parsed);
      if (!value) return std::nullopt;   // simbolo em restricao = pivô indecidível: fronteira R1
      line.push_back(*value);
    }
    parsed.matrix.push_back(std::move(line));
  }
  for (const Expression& entry : program.rhs) {
    const auto value = rational_of_entry(entry, parsed);
    if (!value) return std::nullopt;
    parsed.rhs.push_back(*value);
  }
  return parsed;
}

// ---------------------------------------------------------------------------
// MAT-01: leitura dos bounds por variável (agora via leitura canônica compartilhada).
struct BoundSet {
  std::vector<std::optional<Rational>> lower;
  std::vector<std::optional<Rational>> upper;
};

/**
 * @details Resolve os limites por variável aplicando o default de assume_nonnegative.
 * @param n Número de variáveis.
 * @return BoundSet, ou nullopt se índice fora do alcance, símbolo no bound ou lb > ub.
 */
std::optional<BoundSet> resolve_bounds(const LinearProgram& program, ParsedProgram& parsed,
                                       long long n) {
  BoundSet resolved;
  const std::size_t count = static_cast<std::size_t>(n);
  resolved.lower.assign(count, std::nullopt);
  resolved.upper.assign(count, std::nullopt);
  if (program.assume_nonnegative)
    for (auto& entry : resolved.lower) entry = Rational{0};
  auto absorb = [&](const std::optional<Expression>& side, std::optional<Rational>& slot) -> bool {
    if (!side) return true;                       // nullopt: mantem o default (ou ausência)
    const auto value = rational_of_entry(*side, parsed);
    if (!value) return false;                     // MAT-02: símbolo/opaco no bound => ausencia
    slot = *value;
    return true;
  };
  for (const VariableBounds& bound : program.bounds) {
    if (bound.variable_index < 1 || bound.variable_index > n)
      return std::nullopt;   // índice fora de alcance: ausência (chamador marca failure)
    const auto index = static_cast<std::size_t>(bound.variable_index - 1);
    if (!absorb(bound.lower, resolved.lower[index]) || !absorb(bound.upper, resolved.upper[index]))
      return std::nullopt;
  }
  for (std::size_t index = 0; index < count; ++index)
    if (resolved.lower[index] && resolved.upper[index] &&
        *resolved.upper[index] < *resolved.lower[index])
      return std::nullopt;   // bound inconsistency: ausência (chamador marca failure)
  return resolved;
}

// ---------------------------------------------------------------------------
// MAT-01: plano de colunas expandidas e montagem do problema equivalente.
struct VariablePlan {
  std::size_t variable = 0;       // indice original (0-based)
  std::size_t first_column = 0;   // coluna expandida de y (shift) ou p (par split)
  bool split = false;             // true: x = p - q com p, q >= 0
  Rational shift;                 // soma de volta nos shiftados (irrelevante em split)
};

struct ColumnRef {
  std::size_t variable = 0;
  int sign = 1;
};

struct Expansion {
  detail::RatGrid matrix;
  detail::RatVec rhs;
  std::vector<ConstraintSense> senses;
  detail::RatVec cost;
  Rational constant;                        // c . l acumulado dos shiftados
  std::vector<ColumnRef> columns;           // coluna expandida -> (variavel, sinal)
  std::vector<VariablePlan> plan;           // variavel original -> coluna(s) expandida(s)
};

/**
 * @details Planeja as colunas expandidas (shift/split) e o custo expandido.
 * @param bounds Limites por variável.
 * @param cost Custo original.
 * @param n Número de variáveis.
 * @param expansion Expansão acumulada, por referência.
 * @note Variável livre vira p − q; shift soma c·l na constante.
 */
void plan_and_cost(const BoundSet& bounds, const detail::RatVec& cost,
                   std::size_t n, Expansion& expansion) {
  for (std::size_t index = 0; index < n; ++index) {
    const std::optional<Rational>& lower = bounds.lower[index];
    if (!lower) {   // livre: split x = p - q, duas colunas nao-negativas
      expansion.plan.push_back({index, expansion.columns.size(), true, Rational{}});
      expansion.columns.push_back({index, 1});
      expansion.columns.push_back({index, -1});
      continue;
    }
    expansion.plan.push_back({index, expansion.columns.size(), false, *lower});
    expansion.columns.push_back({index, 1});
    expansion.constant = canon_rat_add(expansion.constant, canon_rat_mul(cost[index], *lower));
  }
  for (const ColumnRef& column : expansion.columns)
    expansion.cost.push_back(canon_rat_mul(cost[column.variable], signed_unit(column.sign)));
}

/**
 * @details Expande as restrições para as colunas expandidas e ajusta rhs pelos shifts.
 * @param senses Sentidos por linha.
 */
void expand_matrix(const detail::RatGrid& matrix, const detail::RatVec& rhs,
                   const std::vector<ConstraintSense>& senses, Expansion& expansion) {
  expansion.senses = senses;
  for (std::size_t row = 0; row < matrix.size(); ++row) {
    detail::RatVec line(expansion.columns.size(), Rational{});
    for (std::size_t column = 0; column < line.size(); ++column) {
      const ColumnRef& reference = expansion.columns[column];
      line[column] = canon_rat_mul(matrix[row][reference.variable], signed_unit(reference.sign));
    }
    Rational right = rhs[row];
    for (const VariablePlan& variable : expansion.plan)
      if (!variable.split)
        right = detail::rat_sub(right, canon_rat_mul(matrix[row][variable.variable], variable.shift));
    expansion.matrix.push_back(std::move(line));
    expansion.rhs.push_back(right);
  }
}

/**
 * @details Adiciona uma linha AtMost para cada upper bound finito.
 */
void append_upper_bound_rows(const BoundSet& bounds, Expansion& expansion) {
  for (std::size_t index = 0; index < bounds.upper.size(); ++index) {
    if (!bounds.upper[index]) continue;
    const VariablePlan& variable = expansion.plan[index];
    detail::RatVec line(expansion.columns.size(), Rational{});
    line[variable.first_column] = Rational{1};
    Rational right = *bounds.upper[index];
    if (!variable.split)
      right = detail::rat_sub(right, variable.shift);            // y <= u - l
    else
      line[variable.first_column + 1] = canon_rat_neg(Rational{1});   // p - q <= u
    expansion.matrix.push_back(std::move(line));
    expansion.rhs.push_back(right);
    expansion.senses.push_back(ConstraintSense::AtMost);
  }
}

/**
 * @details Monta o programa expandido completo (plano, matriz e upper bounds).
 * @return Expansion.
 */
Expansion expand_program(const detail::RatGrid& matrix, const detail::RatVec& rhs,
                         const detail::RatVec& cost, const BoundSet& bounds,
                         const std::vector<ConstraintSense>& senses, std::size_t n) {
  Expansion expansion;
  expansion.constant = Rational{};
  plan_and_cost(bounds, cost, n, expansion);
  expand_matrix(matrix, rhs, senses, expansion);
  append_upper_bound_rows(bounds, expansion);
  return expansion;
}

/**
 * @details Reconstrói o vetor original x a partir de valores expandidos.
 * @return Vetor original x = y + l (shift) ou p − q (split).
 */
detail::RatVec reconstruct(const detail::RatVec& values, const std::vector<VariablePlan>& plan) {
  detail::RatVec original;
  for (const VariablePlan& variable : plan) {
    if (variable.split) {
      original.push_back(detail::rat_sub(values[variable.first_column], values[variable.first_column + 1]));
      continue;
    }
    original.push_back(canon_rat_add(variable.shift, values[variable.first_column]));
  }
  return original;
}

/**
 * @details Monta um LpResult ótimo a partir do tableau final.
 * @return LpResult Optimal, ou unsupported se a leitura da base falhar.
 */
LpResult assemble_bounded_optimal(const detail::SimplexTableau& tableau, const Expansion& expansion) {
  const auto solution = detail::read_solution(tableau);
  if (!solution) return unsupported("leitura da base final falhou");
  LpResult result;
  result.solution = detail::grid_to_vector(reconstruct(*solution, expansion.plan));
  const Rational direct = detail::evaluate_objective(tableau, expansion.cost);
  result.objective = canon_rat_expr(canon_rat_add(expansion.constant, direct));
  result.status = LpStatus::Optimal;
  result.failure = FailureKind::None;
  return result;
}

/**
 * @details Soma as artificiais básicas restantes na base final da fase 1.
 * @return Soma; > 0 é prova de infactibilidade.
 */
Rational residual_artificials(const detail::SimplexTableau& tableau) {
  Rational total;
  for (std::size_t row = 0; row < tableau.rows.size(); ++row)
    if (tableau.basis[row] >= tableau.first_artificial)
      total = canon_rat_add(total, tableau.rows[row].back());
  return total;
}

/**
 * @details Cria um LpResult de status Infeasible.
 */
LpResult infeasible_result() {
  LpResult result;
  result.status = LpStatus::Infeasible;   // prova: nenhuma base sem artificiais positivas
  result.failure = FailureKind::None;
  return result;
}

/**
 * @details Cria um LpResult de status Unbounded.
 */
LpResult unbounded_result() {
  LpResult result;
  result.status = LpStatus::Unbounded;   // prova: coluna melhorante sem limite superior
  result.failure = FailureKind::None;
  return result;
}

/**
 * @details Resolve um programa expandido sem restrições.
 * @return Unbounded se algum custo expandido é negativo; senão Optimal na origem.
 */
LpResult solve_without_rows(const Expansion& expansion) {
  for (const Rational& entry : expansion.cost)
    if (entry.is_negative()) return unbounded_result();
  LpResult result;
  const detail::RatVec origin(expansion.columns.size(), Rational{});
  result.solution = detail::grid_to_vector(reconstruct(origin, expansion.plan));
  result.objective = canon_rat_expr(expansion.constant);
  result.status = LpStatus::Optimal;
  result.failure = FailureKind::None;
  return result;
}

/**
 * @details Resolve um programa expandido por simplex em duas fases.
 * @return LpResult ótimo/infactível/ilimitado, ou unsupported se a fase 1 não concluir.
 * @note A fase 1 minimiza as artificiais; residual > 0 é infactibilidade.
 */
LpResult solve_expanded(const Expansion& expansion) {
  if (expansion.matrix.empty()) return solve_without_rows(expansion);
  detail::SimplexTableau tableau =
      detail::build_standard_form(expansion.matrix, expansion.rhs, expansion.senses);
  const std::size_t width = tableau.rows.empty() ? 0 : tableau.rows[0].size();
  detail::RatVec phase_one(width, Rational{});
  for (std::size_t column = tableau.first_artificial; column < width; ++column)
    phase_one[column] = Rational{1};   // fase 1: minimizar a soma das artificiais
  if (detail::run_simplex(tableau, phase_one) != detail::LpOutcome::Optimal)
    return unsupported("fase 1 nao concluiu (imprevisto: objetivo limitado inferiormente por 0)");
  if (!residual_artificials(tableau).is_zero()) return infeasible_result();
  detail::remove_artificials(tableau);
  detail::RatVec phase_two(width, Rational{});
  for (std::size_t index = 0; index < expansion.cost.size(); ++index)
    phase_two[index] = expansion.cost[index];
  if (detail::run_simplex(tableau, phase_two) == detail::LpOutcome::Unbounded)
    return unbounded_result();
  return assemble_bounded_optimal(tableau, expansion);
}

// ---------------------------------------------------------------------------
// MAT-02: ramo paramétrico PROBADO (custo simbolico certificado pelo rowspace das igualdades).
struct EquiSystem {
  detail::RatGrid rows;              // linhas de igualdade racionais (Equal + bounds fixas)
  detail::RatVec rhs;
};

/**
 * @details Coleta o sistema de igualdades (linhas Equal e bounds fixas).
 * @return EquiSystem.
 */
EquiSystem collect_equality_system(const ParsedProgram& parsed, const BoundSet& bounds,
                                   const std::vector<ConstraintSense>& senses) {
  EquiSystem equi;
  for (std::size_t row = 0; row < parsed.matrix.size(); ++row)
    if (senses[row] == ConstraintSense::Equal) {
      equi.rows.push_back(parsed.matrix[row]);
      equi.rhs.push_back(parsed.rhs[row]);
    }
  for (std::size_t index = 0; index < bounds.lower.size(); ++index)
    if (bounds.lower[index] && bounds.upper[index] && *bounds.lower[index] == *bounds.upper[index]) {
      detail::RatVec line(parsed.n, Rational{});   // bound fixa lb==ub e equality forcada
      line[index] = Rational{1};
      equi.rows.push_back(std::move(line));
      equi.rhs.push_back(*bounds.lower[index]);
    }
  return equi;
}

// Mapa monomio -> vetor de coeficientes nas variaveis de decisao.
// Mesma ordem NUMÉRICA histórica de MonoKey (ver MonoKeyNumericLess).
using MonomialVectors = flat_ordered_map<MonoKey, RatVec, MonoKeyNumericLess>;   // [MAP-VECTOR] vector de pairs da casa

/**
 * @details Agrega os monômios do custo em vetores de coeficientes por variável.
 * @return Mapa monômio -> vetor de coeficientes.
 */
MonomialVectors collect_cost_monomials(const std::vector<CanonPoly>& cost_polys) {
  MonomialVectors vectors;
  for (std::size_t variable = 0; variable < cost_polys.size(); ++variable)
    for (const auto& term : cost_polys[variable]) {
      RatVec& column = vectors[term.first];
      if (column.empty()) column.assign(cost_polys.size(), Rational{});
      column[variable] = canon_rat_add(column[variable], term.second);
    }
  return vectors;
}

/**
 * @details Certifica que um vetor direção está no rowspace racional das igualdades.
 * @return Multiplicador λ exato (A^T λ = g), ou nullopt se fora do rowspace ou indecidido.
 */
std::optional<RatVec> constancy_multiplier(const RatVec& direction, const EquiSystem& equi) {
  if (equi.rows.empty()) {
    for (const Rational& component : direction)
      if (!component.is_zero()) return std::nullopt;
    return RatVec{};
  }
  RatGrid transposed(direction.size());
  for (std::size_t column = 0; column < direction.size(); ++column)
    for (const auto& row : equi.rows) transposed[column].push_back(row[column]);
  const auto solved = detail::rat_gauss_solve(transposed, direction);
  if (!solved.decided || !solved.consistent) return std::nullopt;   // pivô ambíguo nunca chuta
  return solved.particular;
}

enum class PhaseOneOutcome { Unknown, Infeasible, Feasible };

struct FeasibleSolution {
  PhaseOneOutcome outcome = PhaseOneOutcome::Unknown;
  detail::RatVec point;               // vértice viável no espaço ORIGINAL (pré-imagem MAT-01)
};

/**
 * @details Encontra um ponto viável por fase 1 com custo zero.
 * @return FeasibleSolution com outcome Feasible/Infeasible/Unknown e ponto no espaço original.
 */
FeasibleSolution phase_one_feasible_point(const Expansion& expansion) {
  if (expansion.matrix.empty())
    return {PhaseOneOutcome::Feasible, detail::RatVec(expansion.columns.size(), Rational{})};
  detail::SimplexTableau tableau =
      detail::build_standard_form(expansion.matrix, expansion.rhs, expansion.senses);
  const std::size_t width = tableau.rows.empty() ? 0 : tableau.rows[0].size();
  detail::RatVec objective(width, Rational{});
  for (std::size_t column = tableau.first_artificial; column < width; ++column)
    objective[column] = Rational{1};
  if (detail::run_simplex(tableau, objective) != detail::LpOutcome::Optimal)
    return {PhaseOneOutcome::Unknown, {}};
  if (!residual_artificials(tableau).is_zero()) return {PhaseOneOutcome::Infeasible, {}};
  detail::remove_artificials(tableau);
  const auto solution = detail::read_solution(tableau);
  if (!solution) return {PhaseOneOutcome::Unknown, {}};
  return {PhaseOneOutcome::Feasible, reconstruct(*solution, expansion.plan)};
}

/**
 * @details Testa se uma chave de monômio é sonora para o ramo paramétrico.
 * @return true se a chave é vazia ou um único átomo de expoente 1.
 * @note Chaves ambíguas (x·y, a²) são recusadas.
 */
// REVIEW(unhandled)[confirmed]: sound_parametric_key rejects cost monomial a^2, so min a^2*x with x == 3 returns NotSupported although the cost is constant (3a^2) on the feasible set; expected a certified Optimal result or a documented restriction to degree <= 1.
bool sound_parametric_key(const MonoKey& key) {
  return key.empty() || (key.size() == 1 && key[0].second == 1);
}

/**
 * @details Resolve custo simbólico certificado constante no conjunto viável.
 * @return LpResult Optimal com ponto viável e valor, ou unsupported se infactível ou certificado divergir.
 * @note Verificação dupla de delta contra λ·b.
 */
LpResult solve_parametric(const ParsedProgram& parsed, const BoundSet& bounds,
                          const std::vector<ConstraintSense>& senses) {
  const detail::RatVec zero_cost(parsed.n, Rational{});
  const Expansion zeroed = expand_program(parsed.matrix, parsed.rhs, zero_cost, bounds, senses,
                                          parsed.n);
  const FeasibleSolution feasible = phase_one_feasible_point(zeroed);
  if (feasible.outcome == PhaseOneOutcome::Infeasible) return infeasible_result();
  if (feasible.outcome == PhaseOneOutcome::Unknown)
    return unsupported("fase 1 imprevista no ramo paramétrico");
  const EquiSystem equi = collect_equality_system(parsed, bounds, senses);
  CanonPoly value;
  for (const auto& [monomial, direction] : collect_cost_monomials(parsed.cost_polys)) {
    if (!sound_parametric_key(monomial))
      return unsupported("monômio ambíguo entre parâmetro e variável-decisão (grau/átomos na chave)");
    const auto multiplier = constancy_multiplier(direction, equi);
    if (!multiplier)
      return unsupported("monômio do custo fora do rowspace das igualdades: otimo dependeria do sinal");
    Rational scalar;
    for (std::size_t row = 0; row < equi.rows.size(); ++row)
      scalar = canon_rat_add(scalar, canon_rat_mul((*multiplier)[row], equi.rhs[row]));
    Rational delta;
    for (std::size_t variable = 0; variable < direction.size(); ++variable)
      delta = canon_rat_add(delta, canon_rat_mul(direction[variable], feasible.point[variable]));
    if (!(scalar == delta))   // VERIFICAÇÃO DUPLA: certificado divergente => ausência, nunca palpite
      return unsupported("certificado de constância divergiu da avaliacao no ponto");
    if (!delta.is_zero()) value[monomial] = delta;
  }
  const auto rendered = canon_render(value, parsed.atoms, CanonRenderOrder::DegreeDesc);
  if (!rendered) return unsupported("renderização do objetivo paramétrico falhou");
  LpResult result;
  result.solution = detail::grid_to_vector(feasible.point);
  result.objective = *rendered;
  result.status = LpStatus::Optimal;   // custo CONSTANTE no viável: todo ponto viável é ótimo
  result.failure = FailureKind::None;
  return result;
}

}  // namespace

// REVIEW(contract)[confirmed]: linear_programming ignores its LinalgOptions argument (unnamed); a program still returns Optimal with limits.max_nodes == 1 and with a lying zero_test, although the other linalg faces enforce these options; expected limits/zero_test to be honoured or the parameter removed from the signature.
LpResult linear_programming(const LinearProgram& program, const LinalgOptions&) {
  const long long n = static_cast<long long>(program.cost.size());
  if ((!program.constraints.empty() && program.constraints.cols() != n) ||
      static_cast<long long>(program.rhs.size()) != program.constraints.rows() ||
      static_cast<long long>(program.senses.size()) != program.constraints.rows()) {
    LpResult refused;
    refused.failure = FailureKind::InvalidArgument;
    return refused;
  }
  auto parsed = parse_program(program);
  if (!parsed) return unsupported("entrada não polynomializável ou símbolo-livre: fronteira MAT-02");
  const auto bounds = resolve_bounds(program, *parsed, n);
// REVIEW(contract)[confirmed]: resolve_bounds returning nullopt for lb > ub or a bound index out of range is reported here as NotSupported/Unknown, although the input is invalid or the program is infeasible; expected InvalidArgument for a bad index and LpStatus::Infeasible for contradictory bounds.
  if (!bounds) return unsupported("bound com símbolo-livre ou forma opaca: fronteira MAT-02");
  const bool legacy_shape = program.bounds.empty() && program.assume_nonnegative;
  if (program.constraints.empty() && legacy_shape && parsed->fully_rational)
    return trivial_no_constraints(parsed->cost);
  if (!parsed->fully_rational) return solve_parametric(*parsed, *bounds, program.senses);
  const Expansion expansion = expand_program(parsed->matrix, parsed->rhs, parsed->cost,
                                            *bounds, program.senses, parsed->n);
  return solve_expanded(expansion);
}

}  // namespace symmath

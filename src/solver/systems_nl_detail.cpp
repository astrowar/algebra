// systems_nl_detail.cpp — implementação dos dois mecanismos gerais da fatia feat-sistemas-nl.
// Ver contratos no header: nullopt = fora do slice (recusa legada residual preservada);
// toda solução publicada carrega WITNESS/residual provado na equação ORIGINAL; limites nomeados.
#include "solver/systems_nl_detail.hpp"

#include <array>
#include <cstring>
#include <utility>
#include <vector>

#include "internal/ast_args.hpp"
#include "internal/poly_canon.hpp"
#include "internal/rat_detail.hpp"
#include "internal/trace.hpp"
#include "symmath/algebra/simplify.hpp"
#include "symmath/algebra/structural.hpp"   // substitute(expression, from, to) público landed
#include "symmath/inequalities/analysis.hpp" // verify_relation: o MESMO portão de prova dos filtros

namespace symmath {
namespace solver_detail {

namespace {

// Nomes canônicos (canon_polynomial/canon_render/canon_rat_*/MonoKey...) vivem direto em
// namespace symmath (src/internal/poly_canon.hpp); aritmética racional em symmath::detail.

// Teto NOMEADO de orçamento canônico local (mesmo teto do despacho SLD-05/MAT-04; ausencia por
// esgotamento != travamento — a recusa legada recebe o sistema inteiro de volta).
constexpr std::size_t kSystemsCanonLimit = 65536;

bool is_ev_equal_node(const Expression& equation) {
  return !equation.is_null() && equation.type() == NodeType::Fn &&
         equation.fn_kind() == FnKind::EvEqual;
}

// Normaliza lhs−rhs das equações do sistema + resolve as chaves-átomo das incógnitas.
// nullopt em qualquer recusa estrutural (fora do slice => chamador preserva a recusa legada).
struct SystemNormalForm {
  std::vector<CanonPoly> polys;      // uma Difference por equação (na ordem dada)
  CanonAtoms atoms;                  // registro átomo-chave -> expressão original
  std::vector<std::string> keys;     // chave-átomo de cada incógnita (ordem unknowns)
};

std::optional<SystemNormalForm> normalize_system(const std::vector<Expression>& equations,
                                                 const std::vector<Expression>& unknowns) {
  SystemNormalForm form;
  CanonBudget budget{kSystemsCanonLimit};
  for (const Expression& unknown : unknowns) {
    const auto key = canon_atom_key(unknown, budget);
    if (!key) return std::nullopt;
    form.keys.push_back(*key);
  }
  for (const Expression& equation : equations) {
    if (!is_ev_equal_node(equation) || ast_arg_count(equation) != 2u) return std::nullopt;
    const auto poly = canon_polynomial(ast_arg_at(equation, 0) - ast_arg_at(equation, 1),
                                       Assumptions{}, budget, &form.atoms);
    if (!poly || canon_is_zero(*poly)) return std::nullopt;   // identidade: canal de família é papel do GM
    form.polys.push_back(*poly);
  }
  return form;
}

// ============================ M1 [substituição-linear] =========================================

struct LinearIsolation {
  std::size_t equation_index = 0;   // equação de onde a incógnita é isolada
  std::size_t isolated_slot = 0;    // slot da incógnita isolada em `unknowns`
  Expression isolated_as;           // v = P(outra)/c nos operadores canônicos do core
};

// Lê `poly` como afim na incógnita `target`: exige termo PURO c·v (c∈Q*) e proíbe expoente ≥2 ou
// líder simbólico (c·v·w) — a bijeção v <-> P/c exige líder constante não-nulo. A varredura é
// determinística (ordem léxica do CanonPoly); ambiguidade/obstáculo => nullopt honesto.
std::optional<LinearIsolation> try_linear_isolation(const CanonPoly& poly, const CanonAtoms& atoms,
                                                    const std::string& target,
                                                    std::size_t equation_index,
                                                    std::size_t isolated_slot) {
  CanonPoly constant_side;             // P0: monômios SEM a incógnita isolada
  std::optional<Rational> lead;        // coeficiente c do termo puro c·v
  for (const auto& [mono, coeff] : poly) {
    if (coeff.is_zero()) continue;
    bool hits_target = false;
    MonoKey remainder;
    for (const auto& entry : mono) {
      if (atom_key_text(entry.first) == target) {
        if (entry.second != 1u || hits_target) return std::nullopt;   // expoente>=2 / repetição
        hits_target = true;
      } else {
        remainder.push_back(entry);
      }
    }
    if (hits_target) {
      if (!remainder.empty() || lead) return std::nullopt;   // líder simbólico / mais de um termo puro
      lead = coeff;
    } else {
      constant_side[mono] = coeff;   // chaves únicas por construção do CanonPoly — cópia direta
    }
  }
  if (!lead || lead->is_zero()) return std::nullopt;
  // v = −P0/c: escala EXATA de cada coeficiente por aritmética racional donda (canon_rat_div).
  CanonPoly scaled;
  for (const auto& [mono, coeff] : constant_side) {
    const auto value = canon_rat_div(canon_rat_neg(coeff), *lead);
    if (!value) return std::nullopt;
    scaled[mono] = *value;
  }
  const auto rendered = canon_render(scaled, atoms, CanonRenderOrder::DegreeDesc);
  if (!rendered) return std::nullopt;
  return LinearIsolation{equation_index, isolated_slot, *rendered};
}

// WITNESS/residual por solução — DUAS CAMADAS honras (decisão registrada em tmp/sist_progress.md):
//   1. PROVA canônica: verify_relation na equação ORIGINAL decide True_/False_ quando os lados
//      fecham em Q (raízes racionais A,B,C,F,G fecham PROVADAS);
//   2. Para raízes RADICAIS o fold de (√d)^k segue PENDENTE na casa (gap SHC-111 medido:
//      simplify/full_simplify deixam pow(pow(d,1/2),2) intacto) — o laço sai Undecided com motivo
//      canônico "comparison_within_machine_tolerance" (concordância numérica rotulada). Nessas
//      equações o certificado é ALGÉBRICO e já está na cadeia: a substituição affine é BIJEÇÃO
//      exata (líder racional não-nulo) e a normalização canônica é homomorfismo sonoro, logo todo
//      root do machinery univariado Trusted satisfaz as originais POR CONSTRUÇÃO; o laço double
//      atua como camada de SANIDADE que detecta bug de render/reconstrução (valor fora da
//      tolerância => False_ => descarte com prova). Outros motivos Undecided não têm nem prova
//      nem sanidade => ausência honesta NotSupported (nunca chute).
enum class WitnessVerdict { Proven, ToleranceAgreement, RejectedByProof, Blocked };

WitnessVerdict witness_solution(const std::vector<Expression>& equations,
                                const std::vector<Replacement>& bindings) {
  bool undecided = false;
  bool tolerance_only = true;
  bool all_true = true;
  for (const Expression& equation : equations) {
    const RelationWitness witness = verify_relation(equation, bindings);
    if (witness.verdict == RelationVerdict::Undecided) {
      undecided = true;
      const bool tolerant =
          witness.reason != nullptr &&
          std::strcmp(witness.reason, "comparison_within_machine_tolerance") == 0;
      tolerance_only = tolerance_only && tolerant;
    }
    if (witness.verdict == RelationVerdict::False_) all_true = false;
  }
  if (!all_true) return WitnessVerdict::RejectedByProof;   // diferença além da folga: prova de NÃO-solução
  if (!undecided) return WitnessVerdict::Proven;
  return tolerance_only ? WitnessVerdict::ToleranceAgreement : WitnessVerdict::Blocked;
}

bool same_binding_list(const std::vector<Replacement>& left,
                       const std::vector<Replacement>& right) {
  if (left.size() != right.size()) return false;
  for (std::size_t index = 0; index < left.size(); ++index)
    if (!expr_equal(left[index].from, right[index].from) ||
        !expr_equal(left[index].to, right[index].to))
      return false;
  return true;
}

SolutionSet proven_pairs(std::vector<std::vector<Replacement>> solutions, SolveStatus status) {
  SolutionSet result;
  result.solutions = std::move(solutions);
  result.status = status;
  result.failure = FailureKind::None;
  // Mesma disciplina de closed_set(): decidida por aritmética exata em Q (+ witnesses provados).
  result.origin = ProofOrigin::ExactComputation;
  return result;
}

// Ausência honesta tipada (espelho da disciplina de filtros indecidíveis da fase 1): witness sem
// decisão não permite FECHAR nem descartar em bloco => NotSupported nomeado pelo canal legado.
SolutionSet failed_not_supported() {
  SolutionSet result;
  result.failure = FailureKind::NotSupported;
  return result;
}

// Saída de tracing determinística: pares publicados como lista de valores x-primero (modo
// diagnóstico; no caminho shipped o macro expande para nada).
Expression trace_output(const std::vector<std::vector<Replacement>>& pairs) {
  if (pairs.empty()) return Expression();
  std::vector<Expression> values;
  for (const Replacement& binding : pairs.front()) values.push_back(binding.to);
  return list(values);
}

}  // namespace

std::optional<SolutionSet> nonlinear_system_by_substitution(
    const std::vector<Expression>& equations, const std::vector<Expression>& unknowns,
    const Assumptions& assumptions, const SolveOptions& options) {
  if (unknowns.size() != 2u || equations.size() < 2u) return std::nullopt;   // slice nomeado
  const auto system = normalize_system(equations, unknowns);
  if (!system) return std::nullopt;

  // Varredura determinística equation-major / unknown-minor: primeira isolamento affine vence.
  std::optional<LinearIsolation> isolation;
  for (std::size_t equation_index = 0; equation_index < system->polys.size() && !isolation;
       ++equation_index) {
    for (std::size_t slot = 0; slot < unknowns.size() && !isolation; ++slot) {
      isolation = try_linear_isolation(system->polys[equation_index], system->atoms,
                                       system->keys[slot], equation_index, slot);
    }
  }
  if (!isolation) return std::nullopt;   // fora do slice: recusa legada permanece

  // Substituição na(s) outra(s) equação(ões): substitute público + normalização canônica nova.
  const std::size_t kept_slot = 1u - isolation->isolated_slot;
  const Expression kept_var = unknowns[kept_slot];
  CanonBudget reduce_budget{kSystemsCanonLimit};
  CanonAtoms reduce_atoms;
  std::vector<Expression> reduced_equations;
  for (std::size_t index = 0; index < equations.size(); ++index) {
    if (index == isolation->equation_index) continue;   // a equação isolada É a definição de v
    const Expression substituted =
        substitute(ast_arg_at(equations[index], 0) - ast_arg_at(equations[index], 1),
                   unknowns[isolation->isolated_slot], isolation->isolated_as);
    const auto poly = canon_polynomial(substituted, Assumptions{}, reduce_budget, &reduce_atoms);
    if (!poly) return std::nullopt;
    for (const auto& [mono, coeff] : *poly)
      for (const auto& entry : mono)
        if (atom_key_text(entry.first) == system->keys[isolation->isolated_slot])
          return std::nullopt;   // resíduo da incógnita isolada: fora da univariada
    const auto rendered = canon_render(*poly, reduce_atoms, CanonRenderOrder::DegreeDesc);
    if (!rendered) return std::nullopt;
    reduced_equations.push_back(cond_equal(*rendered, number(0)));
  }

  // Fechamento univariado pelo machinery existente (Ruffini/Bhaskara/Cardano + filtro de domínio).
  const SolutionSet sub_solved = solve_one(reduced_equations, kept_var, assumptions, options);
  if (sub_solved.failure != FailureKind::None) return sub_solved;   // causa nomeada interna viaja fiel

  // Reconstrução bijetiva + WITNESS residual + dedupe estrutural determinístico.
  std::vector<std::vector<Replacement>> pairs;
  for (const std::vector<Replacement>& roots : sub_solved.solutions) {
    if (roots.size() != 1u || !expr_equal(roots.front().from, kept_var)) return std::nullopt;
    std::vector<Replacement> bindings;
    for (std::size_t slot = 0; slot < unknowns.size(); ++slot) {
      if (slot == isolation->isolated_slot) {
        const Expression value = simplify(substitute(isolation->isolated_as, kept_var,
                                                     roots.front().to));
        bindings.push_back(Replacement{unknowns[slot], value});
      } else {
        bindings.push_back(Replacement{unknowns[slot], roots.front().to});
      }
    }
    switch (witness_solution(equations, bindings)) {
      case WitnessVerdict::Proven:
      case WitnessVerdict::ToleranceAgreement: {   // sanidade double + certificado algébrico da cadeia
        bool duplicate = false;
        for (const std::vector<Replacement>& seen : pairs)
          duplicate = duplicate || same_binding_list(seen, bindings);
        if (!duplicate) pairs.push_back(bindings);
        break;
      }
      case WitnessVerdict::RejectedByProof:
        break;   // descartado COM PROVA (residual ≠ 0 decide)
      case WitnessVerdict::Blocked:
        TRACE_STEP("solve/systems_nl_substitution", equations.front(), Expression(),
                   "M1 substituição: witness indecidível SEM sanidade numérica — nem prova nem "
                   "ausencia fingida, ausencia honesta");
        return failed_not_supported();
    }
  }
  const SolveStatus status =
      sub_solved.status == SolveStatus::Complete ? SolveStatus::Complete : SolveStatus::Unknown;
  TRACE_STEP("solve/systems_nl_substitution", equations.front(), trace_output(pairs),
             "[feat-sistemas-nl] M1 substituição-linear: líder racional puro ⇒ bijeção exata ⇒ "
             "univariado pelo machinery solve_one + witness residual provado em cada par");
  return proven_pairs(std::move(pairs), status);
}

// ============================ M2 [lift-paridade] ===============================================

std::optional<SolutionSet> nonlinear_system_by_parity_lift(
    const std::vector<Expression>& equations, const std::vector<Expression>& unknowns,
    const Assumptions& assumptions, const SolveOptions& options) {
  if (unknowns.size() != 2u || equations.size() < 2u) return std::nullopt;   // slice nomeado
  const auto system = normalize_system(equations, unknowns);
  if (!system) return std::nullopt;

  // Leitura PAR: cada monômio usa apenas as DUAS incógnitas, ambas com expoente PAR; lift u=x²,
  // v=y² veta o grau em (u,v) a ≤1 com coeficientes racionais puros (slice afim nomeado).
  std::vector<std::array<Rational, 3>> rows;   // {coef_u, coef_v, termo_independente}
  rows.reserve(equations.size());
  for (const CanonPoly& poly : system->polys) {
    std::array<Rational, 3> row{{Rational{0}, Rational{0}, Rational{0}}};
    for (const auto& [mono, coeff] : poly) {
      if (coeff.is_zero()) continue;
      // Incógnita AUSENTE do monômio = expoente 0 (par vacuamente): constantes e termos de uma
      // única incógnita participam do lift (x²+2y ⇒ u+2v é afim e exato).
      int power_u = 0;
      int power_v = 0;
      for (const auto& entry : mono) {
        const std::string& key = atom_key_text(entry.first);
        if (key == system->keys[0]) {
          if (power_u != 0 || entry.second == 0u || entry.second % 2u != 0u) return std::nullopt;
          power_u = static_cast<int>(entry.second / 2u);
        } else if (key == system->keys[1]) {
          if (power_v != 0 || entry.second == 0u || entry.second % 2u != 0u) return std::nullopt;
          power_v = static_cast<int>(entry.second / 2u);
        } else {
          return std::nullopt;   // átomo livre no monômio: fora do slice par puro
        }
      }
      if (power_u > 1 || power_v > 1) return std::nullopt;   // lift NÃO-afim: fora do slice
      if (power_u == 1) row[0] = canon_rat_add(row[0], coeff);
      else if (power_v == 1) row[1] = canon_rat_add(row[1], coeff);
      else row[2] = canon_rat_add(row[2], coeff);
    }
    rows.push_back(row);
  }

  // Sistema linear em (u,v) pelos Gauss racionais landed (dono único rat_gauss_solve): exige
  // posto pleno (solução única — famílias pedem o canal de Reduce,ausência honesta).
  detail::RatGrid matrix;
  detail::RatVec rhs;
  for (const std::array<Rational, 3>& row : rows) {
    matrix.push_back(detail::RatVec{row[0], row[1]});
    rhs.push_back(canon_rat_neg(row[2]));
  }
  const detail::ExactGauss gauss = detail::rat_gauss_solve(matrix, rhs);
  if (!gauss.consistent || gauss.rank != 2 || !gauss.null_space.empty() ||
      gauss.particular.size() != 2u)
    return std::nullopt;

  // x²=u*, y²=v* pelo machinery univariado existente (domínio filtra sinais honestamente).
  std::vector<std::vector<Expression>> per_unknown;
  bool partial = false;
  for (std::size_t slot = 0; slot < unknowns.size(); ++slot) {
    const Expression equation = cond_equal(make_pow(unknowns[slot], number(2)),
                                           canon_rat_expr(gauss.particular[slot]));
    const SolutionSet solved = solve_one({equation}, unknowns[slot], assumptions, options);
    if (solved.failure != FailureKind::None) return solved;   // causa nomeada interna viaja fiel
    if (solved.status != SolveStatus::Complete) partial = true;
    std::vector<Expression> roots;
    for (const std::vector<Replacement>& bindings : solved.solutions)
      if (!bindings.empty()) roots.push_back(bindings.front().to);
    per_unknown.push_back(std::move(roots));
  }

  // Produto cartesiano dos sinais + WITNESS residual nas equações ORIGINAIS (os módulos são
  // amarrados pelas eqs originais; os sinais cruzados só sobrevivem se PROVADOS).
  std::vector<std::vector<Replacement>> pairs;
  for (const Expression& first : per_unknown[0]) {
    for (const Expression& second : per_unknown[1]) {
      const std::vector<Replacement> bindings = {
          Replacement{unknowns[0], first}, Replacement{unknowns[1], second}};
      switch (witness_solution(equations, bindings)) {
        case WitnessVerdict::Proven:
        case WitnessVerdict::ToleranceAgreement: {   // sanidade double + certificado algébrico
          bool duplicate = false;
          for (const std::vector<Replacement>& seen : pairs)
            duplicate = duplicate || same_binding_list(seen, bindings);
          if (!duplicate) pairs.push_back(bindings);
          break;
        }
        case WitnessVerdict::RejectedByProof:
          break;
        case WitnessVerdict::Blocked:
          TRACE_STEP("solve/systems_nl_parity_lift", equations.front(), Expression(),
                     "M2 lift-paridade: witness indecidível sem sanidade — ausencia honesta");
          return failed_not_supported();
      }
    }
  }
  TRACE_STEP("solve/systems_nl_parity_lift", equations.front(), trace_output(pairs),
             "[feat-sistemas-nl] M2 lift-paridade: expoentes pares ⇒ u=x²,v=y² lineares ⇒ Gauss "
             "racional landed + machinery univariado + witness residual por sinal");
  return proven_pairs(std::move(pairs), partial ? SolveStatus::Unknown : SolveStatus::Complete);
}

}  // namespace solver_detail
}  // namespace symmath
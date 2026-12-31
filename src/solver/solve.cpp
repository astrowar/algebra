// Resolucao EXATA de equacoes polinomiais: o nucleo `solve` devolve SolutionSet com ligacoes
// prontas para substitute(); as demais funcoes do header sao projeções finas deste mesmo nucleo.
//
// Escopo desta unidade (gaps documentados no relatorio da missao):
//   * uma incognita: qualquer grau — raizes racionais exatas + deflacao (Ruffini); residuo
//     quadratico pela formula; CUBICAS por Cardano (depressegamento + discriminante: casus
//     irreducibilis trigometrico, um-real por radicais de cubo, multiplas racionais);
//     QUARTICAS por forma bicadrática (radicais aninhados) ou Ferrari com resolvente racional
//     quadrada (duas quadraticas); redutiveis sem raiz racional fecham pela fatoração-Q
//     explícita + duas Bhaskara [GAP-AJ/SHC-065]; irredutiveis fecham em root_of(p,k) sob ClosedFormPolicy::
//     RootObjects (dominio nao-Real) — enumeração formal completa, indices 0..grau-1;
//   * sob SolveDomain::Real raizes complexas são filtradas; um caso um-real fecha COMPLETO,
//     enquanto o par complexo conjugado vira status Unknown (parcial honesto — gap D28);
//   * multiplas incognitas: sistemas LINEARES com coeficientes racionais (via
//     coefficient_arrays + Gauss exato de linalg) ou QUADRADOS E NAO-SINGULARES sobre
//     Q(átomos-livres) fecha pelo dispatch paramétrico [SLD-05/DEC-27] (Cramer/RREF landed
//     em linalg sob nonzero(det) publicada em conditions); familias parametricas exigem a
//     forma logica de Reduce, ainda nao implementada;
//   * coeficientes parametricos (simbolos alem da incognita): QUADRATICAS fecham pela formula
//     simbolica de Bhaskara (SLD-02, lider nao-nulo estrutural); demais graus -> NotSupported;
//   * dominio Integer -> NotSupported (isolamento de raizes inteiras não existe aqui);
//   * grau >= 5 sem politica RootObjects, ou quartica cuja resolvente exige a extensao
//     Q(√z), ou classificacao REAL de RootOf (Sturm): ausencia honesta, nunca fabricada.
#include "internal/ast_args.hpp"
#include "internal/node_build.hpp"
#include "symmath/solver/solve.hpp"

#include <algorithm>
#include <array>
#include <optional>
#include <utility>

#include "internal/poly_canon.hpp"
#include "internal/fn_catalog.hpp"
#include "symmath/inequalities/analysis.hpp"   /* [DESIG-FASE3] verify_relation: filtro por instanciação */
#include "internal/trace.hpp"
#include "internal/rat_detail.hpp"
#include "solver/cardano_detail.hpp"
#include "solver/solve_detail.hpp"
#include "solver/trig_solve.hpp"   // F2 sub-lotes B+C: famílias trig n∈ℤ (unidade privada)
#include "symmath/algebra/expand.hpp"   /* [SOLV-PREEXPAND] retry do canon sobre a forma expandida */
#include "calculus/calc_detail.hpp"   /* [LAMBERT] calc_detail::fold_exact p/ coeficientes afins */
#include "symmath/algebra/structural.hpp"   /* [SOLV-PARTIAL] substitute p/ verificação exata */
#include "symmath/algebra/simplify.hpp"     /* [LAMBERT] dedup dos ramos no ponto de ramificação */
#include "symmath/core/constants.hpp"     /* imaginary_unit: RHS complexo das rotas de raiz/abs */
#include "symmath/core/equivalence.hpp"   /* [SOLV-PARTIAL] equivalent p/ prova de raiz */
#include "symmath/linalg/solve.hpp"
#include "internal/small_sort.hpp"
#include "internal/nonzero_canon.hpp"   /* [CANON-NONZERO] forma canônica do sujeito nonzero(...) */

namespace symmath {

namespace {

using detail::RatVec;
using solver_detail::CubicCase;
using solver_detail::DensePoly;
using solver_detail::RationalProbe;
using solver_detail::RootFinding;
using solver_detail::cubic_multiple_roots;
using solver_detail::cubic_one_real_root;
using solver_detail::cubic_roots_one_real;
using solver_detail::cubic_three_real_roots;
using solver_detail::classify_cubic;
using solver_detail::dense_to_expression;
using solver_detail::depress_cubic;
using solver_detail::even_quartic_roots;
using solver_detail::ferrari_rational_factorization;
using solver_detail::is_even_quartic;
using solver_detail::probe_rational_root;
using solver_detail::rational_quartic_factor_roots;

/**
 * @details Valida a lista de incógnitas: não vazia, cada uma um símbolo não nulo e sem duplicatas.
 * @param unknowns incógnitas a validar
 * @return true somente quando a lista é válida.
 */
bool valid_unknowns(const std::vector<Expression>& unknowns) {
  if (unknowns.empty()) return false;
  for (std::size_t index = 0; index < unknowns.size(); ++index) {
    if (unknowns[index].is_null() || unknowns[index].type() != identity_of(AtomicNodeType::Symbol)) return false;
    for (std::size_t other = index + 1; other < unknowns.size(); ++other)
      if (unknowns[index] == unknowns[other]) return false;
  }
  return true;
}

/**
 * @details Indica se uma expressão é uma equação, isto é, um nó de igualdade (Logic::Relation) não nulo.
 * @param equation expressão a testar
 * @return true somente para nó de igualdade.
 */
bool is_equation(const Expression& equation) {
  return relation_kind_of(equation) == RelationKind::Equal;
}

/**
 * @details Indica se um nó relacional não igual serve como filtro de desigualdade de um sistema, incluindo NotEqual.
 * @param constraint restrição a testar
 * @return true para menor, menor ou igual, maior, maior ou igual e diferente; false para igual e demais formas.
 */
bool is_inequality_filter(const Expression& constraint) {
  const auto kind = relation_kind_of(constraint);
  return kind == RelationKind::Less || kind == RelationKind::LessEq ||
         kind == RelationKind::Greater || kind == RelationKind::GreaterEq ||
         kind == RelationKind::NotEqual;
}

/**
 * @details Monta um conjunto de soluções fechado e completo, com origem em computação exata.
 * @param solutions soluções decididas por aritmética exata
 * @return SolutionSet com status completo e sem falha.
 */
SolutionSet closed_set(std::vector<std::vector<Replacement>> solutions) {
  SolutionSet result;
  result.solutions = std::move(solutions);
  result.status = SolveStatus::Complete;
  result.failure = FailureKind::None;
  /* [SPRINT-2/F1] Toda solução que chega aqui foi DECIDIDA por aritmética exata em Q
   * (Bareiss/canon_rat/Ruffini/Cardano — sem segunda verdade); a completude alegada é do motor,
   * logo a origem publicada é ExactComputation. Recusas/parciais passam por failed_set e ficam
   * no default Unverified (ausência != palpite). */
  result.origin = ProofOrigin::ExactComputation;
  return result;
}

/**
 * @details Monta um conjunto de soluções recusado com a falha tipada dada, sem soluções publicadas.
 * @param kind falha tipada da recusa
 * @return SolutionSet apenas com a falha.
 */
SolutionSet failed_set(FailureKind kind, SolveRefusal refusal = SolveRefusal::None) {
  SolutionSet result;
  result.failure = kind;
  result.refusal = refusal;  // preserva a causa tipada da sub-rota (nunca descartada)
  return result;
}

/**
 * @details Monta o desfecho honesto para um sistema identicamente satisfeito: status desconhecido, sem falha, com as tautologias publicadas em condições em vez de alegar vazio provado.
 * @param equations equações identicamente nulas
 * @return conjunto sem soluções e sem completude, com condições tautológicas.
 */
SolutionSet identity_system_set(const std::vector<Expression>& equations) {
  SolutionSet result;   // status fica no default Unknown; solutions vazio; failure None
  std::vector<Assumption> tautologies;
  for (const Expression& equation : equations)
    tautologies.push_back(equal(ast_arg_at(equation, 0), ast_arg_at(equation, 1)));
  result.conditions = Assumptions(std::move(tautologies));
  TRACE_STEP("solve/identity_system", equations.empty() ? Expression() : equations.front(),
             Expression(),
             "SOLV-D1: sistema identicamente nulo (ou sem equações) — todo x satisfaz; sem canal "
             "de família, tautologia publicada em conditions e status Unknown (proven_empty fica false)");
  return result;
}

/**
 * @details Monta um resultado de busca de raízes recusado com a falha tipada dada.
 * @param kind falha tipada da recusa
 * @return RootFinding apenas com a falha.
 */
RootFinding root_failed(FailureKind kind) {
  RootFinding result;
  result.failure = kind;
  return result;
}

/**
 * @details Calcula as raízes de um polinômio de grau até 2 pela fórmula direta, descartando complexas sob domínio real.
 * @param coeffs coeficientes em grau crescente
 * @param var variável do polinômio
 * @param domain domínio de resolução
 * @return raízes lineares ou quadráticas exatas; vazio para constante não nula.
 */
std::vector<Expression> low_degree_roots(const DensePoly& coeffs, const Expression& var,
                                         SolveDomain domain) {
  (void)var;   // só o canal de tracing consome (evapora quando SYMMATH_TRACE está off)
  if (coeffs.size() <= 1) return {};   // constante nao-nula: nenhuma raiz
  if (coeffs.size() == 2) {
    std::vector<Expression> linear_roots;
    const auto quotient = canon_rat_div(coeffs[0], coeffs[1]);
    if (quotient) linear_roots.push_back(canon_rat_expr(canon_rat_neg(*quotient)));
    TRACE_STEP("solve/quadratic_formula", dense_to_expression(coeffs, var), list(linear_roots),
               "linear: raiz unica por divisao exata em Q");
    return linear_roots;
  }
  std::vector<Expression> roots = solver_detail::quadratic_roots(coeffs[2], coeffs[1], coeffs[0]);
  if (domain == SolveDomain::Real)
    roots.erase(std::remove_if(roots.begin(), roots.end(),
                               [](const Expression& root) { return is_complex_number(root); }),
                roots.end());
  TRACE_STEP("solve/quadratic_formula", dense_to_expression(coeffs, var), list(roots),
             "quadratica: formula direta (dominio Real descarta complexos)");
  return roots;
}

/**
 * @details Funde raízes racionais e demais raízes em ordem determinística: racionais crescentes primeiro, depois radicais e complexas na ordem gerada, sem duplicatas.
 * @param rationals raízes racionais encontradas
 * @param rest demais raízes, incluindo possivelmente racionais
 * @return raízes mescladas em ordem determinística.
 */
std::vector<Expression> ordered_merge(const std::vector<Rational>& rationals,
                                      const std::vector<Expression>& rest) {
  std::vector<Rational> all_rationals = rationals;
  std::vector<Expression> symbolic;
  for (const Expression& extra : rest) {
    const auto value = detail::try_rational_entry(extra);
    const bool known = value && std::find(all_rationals.begin(), all_rationals.end(), *value)
                               != all_rationals.end();
    if (!value) {
      // Dedup de RootOf pela família (NI-19): mesmo polinômio mônico + mesmo
      // índice publicado duas vezes (ex.: resíduo + ramo fechado) colapsa.
      bool duplicate_root = false;
      switch (extra.type().family) {
        case NodeFamily::Algebraic:
          switch (static_cast<AlgebraicNodeType>(extra.type().subtype)) {
            case AlgebraicNodeType::RootOf:
              for (const Expression& seen : symbolic)
                if (solver_detail::compare_root_of_families(extra, seen) ==
                    solver_detail::RootOfComparison::Identical) {
                  duplicate_root = true;
                  break;
                }
              break;
            case AlgebraicNodeType::Add:
            case AlgebraicNodeType::Mul:
            case AlgebraicNodeType::Pow:
            case AlgebraicNodeType::Count: break;
          }
          break;
        case NodeFamily::Numeric:
        case NodeFamily::Atomic:
        case NodeFamily::Functional:
        case NodeFamily::Evaluation:
        case NodeFamily::Structural:
        case NodeFamily::Calculus:
        case NodeFamily::LinearAlgebra:
        case NodeFamily::Logic:
        case NodeFamily::Quantum:
        case NodeFamily::Count: break;
      }
      if (!duplicate_root) symbolic.push_back(extra);
    } else if (!known) all_rationals.push_back(*value);
  }
  internal::small_sort(all_rationals.begin(), all_rationals.end());
  all_rationals.erase(std::unique(all_rationals.begin(), all_rationals.end()), all_rationals.end());
  std::vector<Expression> roots;
  for (const Rational& value : all_rationals) roots.push_back(canon_rat_expr(value));
  roots.insert(roots.end(), symbolic.begin(), symbolic.end());
  return roots;
}

/**
 * @details Enumera formalmente todas as raízes de um polinômio mônico canônico como objetos root_of(p, k) para k de 0 a grau menos 1.
 * @param original polinômio original
 * @param var variável do polinômio
 * @return enumeração completa formal; InvalidArgument quando o líder é zero.
 */
RootFinding root_object_set(const DensePoly& original, const Expression& var) {
  RootFinding result;
  const auto monic = solver_detail::normalize_monic(original);
  if (!monic) return root_failed(FailureKind::InvalidArgument);
  const Expression polynomial = dense_to_expression(*monic, var);
  const long long degree = static_cast<long long>(monic->size()) - 1;
  TRACE_STEP("solve/rootof_fallback", polynomial, Expression(),
             "ClosedFormPolicy::RootObjects: enumeracao formal root_of(p,k), k=0..grau-1");
  for (long long index = 0; index < degree; ++index)
    result.roots.push_back(root_of(polynomial, index));
  return result;
}

/**
 * @details Calcula as raízes de um resíduo cúbico sem raízes racionais conforme o ramo do discriminante: trigonométrico, múltiplas racionais ou Cardano de uma raiz real.
 * @param coeffs coeficientes da cúbica
 * @param var variável do polinômio
 * @param domain domínio de resolução
 * @return raízes do ramo; sob Complex, o caso de uma raiz real é marcado parcial pelo par conjugado ausente.
 */
RootFinding cubic_stuck_set(const DensePoly& coeffs, const Expression& var, SolveDomain domain) {
  (void)var;   // só o canal de tracing consome (evapora quando SYMMATH_TRACE está off)
  const auto form = depress_cubic(coeffs);
  if (!form) return root_failed(FailureKind::InvalidArgument);
  TRACE_STEP("solve/cardano_cubic", dense_to_expression(coeffs, var), Expression(),
             "resíduo cúbico sem raízes racionais: ramo Cardano (discriminante classifica o casus)");
  RootFinding result;
  switch (classify_cubic(*form)) {
    case CubicCase::ThreeRealTrig:
      result.roots = cubic_three_real_roots(*form);
      return result;
    case CubicCase::MultipleRational:
      result.roots = cubic_multiple_roots(*form);
      return result;
    case CubicCase::OneRealRadical: {
      if (domain == SolveDomain::Complex) {
        // [D28] Par conjugado fechado via ω sobre os mesmos termos de Cardano.
        if (const auto all = cubic_roots_one_real(*form)) {
          result.roots = *all;
          return result;   // completo: sem parcial
        }
      }
      const auto real_root = cubic_one_real_root(*form);
      if (!real_root) return root_failed(FailureKind::NotSupported);
      result.roots.push_back(*real_root);
      result.partial = domain != SolveDomain::Real;
      return result;
    }
  }
  return root_failed(FailureKind::NotSupported);
}

/**
 * @details Remove as raízes complexas de uma lista de raízes.
 * @param roots raízes a filtrar
 * @return raízes não complexas.
 */
std::vector<Expression> without_complex_numbers(std::vector<Expression> roots) {
  roots.erase(std::remove_if(roots.begin(), roots.end(),
                             [](const Expression& root) { return is_complex_number(root); }),
              roots.end());
  return roots;
}

/**
 * @details Calcula as raízes de um resíduo quártico: bicadráticas por radicais aninhados, Ferrari com resolvente racional quadrada ou fatoração explícita em duas quadráticas inteiras.
 * @param coeffs coeficientes da quártica
 * @param var variável do polinômio
 * @param domain domínio de resolução
 * @param trial_limit teto de tentativas de sondagem
 * @return raízes encontradas; NotSupported quando nenhum ramo fecha.
 */
RootFinding quartic_stuck_set(const DensePoly& coeffs, const Expression& var, SolveDomain domain,
                              std::size_t trial_limit) {
  (void)var;   // só o canal de tracing consome (evapora quando SYMMATH_TRACE está off)
  RootFinding result;
  TRACE_STEP("solve/ferrari_quartic", dense_to_expression(coeffs, var), Expression(),
             "resíduo quártico: bicustrata por radicais aninhados ou Ferrari com resolvente");
  if (is_even_quartic(coeffs)) {
    const auto even = even_quartic_roots(coeffs, domain == SolveDomain::Real);
    if (even) {
      result.roots = *even;
      return result;
    }
  } else {
    const auto ferrari = ferrari_rational_factorization(coeffs, trial_limit);
    if (ferrari) {
      result.roots = domain == SolveDomain::Real ? without_complex_numbers(*ferrari) : *ferrari;
      return result;
    }
  }
  const auto factored = rational_quartic_factor_roots(coeffs, trial_limit);
  if (!factored) return root_failed(FailureKind::NotSupported);
  TRACE_STEP("solve/q_factor_quartic", dense_to_expression(coeffs, var), list(*factored),
             "[GAP-AJ] quartica redutivel em Q sem raizes racionais: duas Bhaskara sobre"
             " fatoracao inteira verificada por expansao");
  result.roots = domain == SolveDomain::Real ? without_complex_numbers(*factored) : *factored;
  return result;
}

/**
 * @details Decide o desfecho quando a sondagem de raízes racionais esgota sem sucesso no resíduo, conforme a política de forma fechada: Cardano/Ferrari fechados, enumeração root_of ou recusa nomeada.
 * @param original polinômio original
 * @param residual resíduo após deflações
 * @param var variável do polinômio
 * @param found raízes racionais já encontradas
 * @param domain domínio de resolução
 * @param policy política de forma fechada
 * @param trial_limit teto de tentativas
 * @return raízes mescladas com as encontradas, ou recusa nomeada.
 */
RootFinding stuck_dispatch([[maybe_unused]] const DensePoly& original, const DensePoly& residual,
                           const Expression& var, const std::vector<Rational>& found,
                           SolveDomain domain, ClosedFormPolicy policy, std::size_t trial_limit) {
  if (policy == ClosedFormPolicy::Auto && domain != SolveDomain::Real) {
    RootFinding closed;
    if (residual.size() == 4) {
      closed = cubic_stuck_set(residual, var, domain);
    } else if (residual.size() == 5) {
      closed = quartic_stuck_set(residual, var, domain, trial_limit);
    } else {
      closed = root_failed(FailureKind::NotSupported);   // grau >= 5: sem fechado, cai p/ rootof
    }
    // Só aceita o fechado COMPLETO: OneRealRadical sob Complex devolve só a raiz real
    // (partial, gap D28) — pior que a enumeração rootof completa de RootObjects.
    if (closed.failure == FailureKind::None && !closed.partial) {
      RootFinding merged;
      merged.roots = ordered_merge(found, closed.roots);
      merged.partial = closed.partial;
      return merged;
    }
    // Fechado falhou ou parcial: cai para a enumeração rootof completa abaixo
    // (a condição de entrada inclui Auto exatamente para este fallback).
  }
  if ((policy == ClosedFormPolicy::RootObjects || policy == ClosedFormPolicy::Auto) &&
      domain != SolveDomain::Real) {
    // Quártica par/fechável por radicais (y=x^2, Ferrari, fatoração Q) fecha COMPLETA
    // com 4 raízes — tenta antes da enumeração formal (ex.: x^4-30/11 -> ±√(±√(30/11))
    // em vez de rootof). Só quando o ramo quártico falha é que a enumeração root_of
    // assume (completude garantida nos dois caminhos). Cúbica NÃO entra aqui:
    // cubic_stuck_set sob Complex só fecha o ramo real (gap D28, pinado por teste).
    if (residual.size() == 5) {
      RootFinding closed = quartic_stuck_set(residual, var, domain, trial_limit);
      if (closed.failure == FailureKind::None) {
        RootFinding merged;
        merged.roots = ordered_merge(found, closed.roots);
        merged.partial = closed.partial;
        return merged;
      }
    }
    // Enumera sobre o RESÍDUO (não o original): as raízes racionais já deflacionadas
    // entram via `found` — sobre o original, o rootof re-publicava a raiz achada
    // (ex.: x^5==0 devolvia 5 rootof em vez de x=0 único).
    RootFinding tail = root_object_set(residual, var);
    if (tail.failure != FailureKind::None) return tail;
    RootFinding merged;
    merged.roots = ordered_merge(found, tail.roots);
    merged.partial = tail.partial;
    return merged;
  }
  RootFinding tail;
  if (residual.size() == 4) tail = cubic_stuck_set(residual, var, domain);
  else if (residual.size() == 5)
    tail = quartic_stuck_set(residual, var, domain, trial_limit);
  else {
    TRACE_STEP("solve/not_supported", dense_to_expression(residual, var), Expression(),
               "grau >= 5 sob Radicals: Abel-Ruffini — ausencia honesta (gap declarado)");
    return root_failed(FailureKind::NotSupported);
  }
  if (tail.failure != FailureKind::None) return tail;
  RootFinding merged;
  merged.roots = ordered_merge(found, tail.roots);   // racionais exatos primeiro, depois simbolicos
  merged.partial = tail.partial;
  return merged;
}

/**
 * @details Fecha um polinômio de grau até 2 pela fórmula direta, empacotando o resultado em RootFinding.
 * @param coeffs coeficientes em grau crescente
 * @param var variável do polinômio
 * @param domain domínio de resolução
 * @return raízes de grau até 2.
 */
RootFinding low_degree_result(const DensePoly& coeffs, const Expression& var, SolveDomain domain) {
  RootFinding result;
  result.roots = low_degree_roots(coeffs, var, domain);
  return result;
}

/**
 * @details Encontra as raízes de um polinômio racional: graus até 2 pela fórmula direta; graus maiores por sondagem de raízes racionais com deflação de Ruffini, e o resíduo pelo despacho de política de forma fechada.
 * @param coeffs coeficientes do polinômio
 * @param var variável do polinômio
 * @param domain domínio de resolução
 * @param policy política de forma fechada
 * @param trial_limit teto de tentativas de sondagem
 * @return raízes encontradas; ResourceLimit quando a sondagem estoura o teto.
 */
RootFinding find_roots(DensePoly coeffs, const Expression& var, SolveDomain domain,
                       ClosedFormPolicy policy, std::size_t trial_limit) {
  const DensePoly original = coeffs;
  if (coeffs.size() <= 3) return low_degree_result(coeffs, var, domain);   // grau <= 2: fórmula
  std::vector<Rational> found;
  while (coeffs.size() >= 4) {   // grau >= 3: sondagem por raizes racionais + deflacao
    // [RAIZ-MULTIPLA] `tried` é POR-POLINÔMIO: sondar o resíduo deflado exige
    // retestar candidatos que falharam (ou já foram removidos) no polinômio
    // anterior. Acumular `tried` entre deflações fazia uma raiz racional
    // múltipla ser removida UMA vez só e o resíduo cair em Cardano/rootof
    // (medido: (r-1)^2(r^2+1)(r-3) devolvia a raiz 1 também em forma de
    // Cardano e o dsolve constcoef recusava por multiplicidade não provada).
    solver_detail::RationalTriedSet tried;   // [MAP-VECTOR] conjunto como par {chave,chave} — mesma ordem, sem _Rb_tree
    const RationalProbe probe = probe_rational_root(coeffs, tried, trial_limit);
    if (!probe.root) {
      if (probe.capped) return root_failed(FailureKind::ResourceLimit);
      return stuck_dispatch(original, coeffs, var, found, domain, policy, trial_limit);
    }
    const auto deflated = solver_detail::deflate_by_root(coeffs, *probe.root);
    if (!deflated) return root_failed(FailureKind::InvalidArgument);
    TRACE_STEP("solve/ruffini_deflation", dense_to_expression(coeffs, var),
               dense_to_expression(*deflated, var),
               "raiz racional sondada e removida por divisao sintetica (deflação Ruffini)");
    found.push_back(*probe.root);
    coeffs = *deflated;
  }
  RootFinding result;
  result.roots = ordered_merge(found, low_degree_roots(coeffs, var, domain));
  return result;
}

/**
 * @details Normaliza uma equação como polinômio univariado na variável dada, a partir da diferença dos lados.
 * @param equation equação a normalizar
 * @param var variável do polinômio
 * @param assumptions hipóteses de normalização
 * @return coeficientes densos em grau crescente, ou nullopt quando não é polinomial na variável.
 */
std::optional<DensePoly> normalize_equation(const Expression& equation, const Expression& var,
                                            const Assumptions& assumptions) {
  const Expression difference = ast_arg_at(equation, 0) - ast_arg_at(equation, 1);
  return solver_detail::univariate_coeffs(difference, var, assumptions);
}

// [F1-1] Substituição estrutural var→value (ponte privada; o público é algebra/substitute —
// camada de solver não depende de algebra). Usada só para AVALIAR candidatos contra os polos.
std::vector<std::vector<Replacement>> wrap(const Expression& var,
                                           const std::vector<Expression>& values);

/**
 * @details Substitui estruturalmente uma ocorrência da variável por um valor em toda a árvore, reconstruindo apenas os nós alterados.
 * @param node árvore a substituir
 * @param var variável a substituir
 * @param value valor substituto
 * @return árvore com a variável substituída.
 */
Expression replace_variable_node(const Expression& node, const Expression& var,
                                 const Expression& value) {
  if (node == var) return value;
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
    const Expression child = ast_arg_at(node, ast_arg_i);
    const Expression next = replace_variable_node(child, var, value);
    changed = changed || next != child;
    children.push_back(next);
  }
  return changed ? Expression(rebuild_node(node, children, "replace_variable_node")) : node;
}

/**
 * @details Testa se um denominador é identicamente zero ao substituir uma raiz candidata pela variável, provando que ela está fora do domínio.
 * @param root raiz candidata
 * @param denom denominador a avaliar
 * @param var variável a substituir
 * @return true somente quando o denominador é identicamente zero no candidato; nullopt quando indecidido.
 */
std::optional<bool> root_at_pole(const Expression& root, const Expression& denom,
                                 const Expression& var) {
  CanonBudget budget{4096};
  const auto form = canon_rational_form(replace_variable_node(denom, var, root), Assumptions{},
                                        budget);
  if (!form) return std::nullopt;
  return canon_is_zero(form->num);
}

/**
 * @details Publica a condição de domínio nonzero de um denominador original coletado, na forma canônica dos zeros, sem ruído para literais não nulos.
 * @param conditions hipóteses já coletadas
 * @param denom denominador original
 * @return hipóteses com a condição de domínio acrescentada quando aplicável.
 */
Assumptions publish_domain_condition(Assumptions conditions, const Expression& denom) {
  if (denom.type() == identity_of(NumericNodeType::Rational)) return conditions;
  // dedup compara pela MESMA forma publicada: variantes que pelejam para b não duplicam.
  if (conditions.has_nonzero(detail::peel_nonzero_subject(denom))) return conditions;
  return conditions.with(detail::nonzero_canonical(denom));
}

/**
 * @details Filtra candidatos que caem identicamente no locus de polo de algum denominador, reportando se todos os polos foram decididos.
 * @param roots raízes candidatas
 * @param denominators denominadores originais
 * @param var variável a substituir
 * @return raízes mantidas e flag indicando se todos os polos foram decididos.
 */
std::pair<std::vector<Expression>, bool> exclude_poles(
    const std::vector<Expression>& roots, const std::vector<Expression>& denominators,
    const Expression& var) {
  std::vector<Expression> kept;
  bool all_decided = true;
  for (const Expression& root : roots) {
    bool pole = false;
    for (const Expression& denom : denominators) {
      const auto decided = root_at_pole(root, denom, var);
      if (!decided) all_decided = false;
      else if (*decided) pole = true;
    }
    if (!pole) kept.push_back(root);
  }
  return std::make_pair(std::move(kept), all_decided);
}

/**
 * @details Decide o desfecho de uma equação racional pelo seu numerador P(x): identidade quando P é identicamente zero, vazio legítimo quando P é constante não nulo e, para grau maior ou igual a 1, raízes de P com filtro de polos e condições de domínio.
 * @param form forma racional da equação
 * @param equation equação original
 * @param var variável
 * @param options domínio, política de forma fechada e limites
 * @return conjunto de soluções com condições de domínio publicadas.
 */
SolutionSet rational_numerator_set(const solver_detail::RationalEquationForm& form,
                                   const Expression& equation, const Expression& var,
                                   const SolveOptions& options) {
  SolutionSet outcome;
  if (!form.numerator || form.numerator->empty()) {
    outcome = identity_system_set({equation});   // P≡0: todo x sob os domínios (proven_empty false)
  } else if (form.numerator->size() == 1) {
    outcome = closed_set({});                    // constante ≠ 0: conjunto realmente vazio
  } else {
    const std::size_t trial_limit = static_cast<std::size_t>(
        std::max<long long>(options.limits.max_nodes, 64));
    const RootFinding found =
        find_roots(*form.numerator, var, options.domain, options.closed_form, trial_limit);
    if (found.failure != FailureKind::None) return failed_set(found.failure);
    const auto [kept, all_decided] = exclude_poles(found.roots, form.denominators, var);
    outcome = closed_set(wrap(var, kept));
    if (!all_decided || found.partial)   // domínio indecidido em algum polo: ausência ≠ fato
      outcome.status = SolveStatus::Unknown;
  }
  for (const Expression& denom : form.denominators)
    outcome.conditions = publish_domain_condition(outcome.conditions, denom);
  TRACE_STEP("solve/rational_reduce", equation, Expression(),
             "F1-1: redução common-denominator exata ⇒ igualdade de numeradores P(x)=0 com "
             "domínios nonzero(denom_i) publicados (anti-SOLV-003)");
  return outcome;
}

/**
 * @details Tenta resolver uma equação racional univariada por redução ao numerador comum, recusando explicitamente denominador literalmente zero.
 * @param equation equação a reduzir
 * @param var variável
 * @param options domínio, política de forma fechada e limites
 * @return conjunto de soluções quando a redução se aplica; nullopt quando a forma não é redutível.
 */
std::optional<SolutionSet> rational_equation_set(const Expression& equation, const Expression& var,
                                                 const SolveOptions& options) {
  const Expression difference = ast_arg_at(equation, 0) - ast_arg_at(equation, 1);
  const auto form = solver_detail::rational_equation_form(difference, var);
  if (!form) return std::nullopt;   // fora do alcance reducente: camadas anteriores intactas
  if (form->zero_denominator)
    return failed_set(FailureKind::InvalidArgument);   // 1/0-like: recusa EXPLÍCITA, nunca silêncio
  if (!form->numerator) return std::nullopt;           // não redutível a polinômio em var
  return rational_numerator_set(*form, equation, var, options);
}

/**
 * @details Empacota valores em substituições da variável, uma solução por valor.
 * @param var variável das soluções
 * @param values valores a empacotar
 * @return lista de soluções com uma ligação por valor.
 */
std::vector<std::vector<Replacement>> wrap(const Expression& var,
                                           const std::vector<Expression>& values) {
  std::vector<std::vector<Replacement>> solutions;
  for (const Expression& value : values) solutions.push_back({Replacement{var, value}});
  return solutions;
}

SolutionSet intersect_rational_roots(const std::vector<DensePoly>& polys, const Expression& var,
                                     SolveDomain domain, std::size_t trial_limit);

}  // namespace

// [SPRINT-0/RECUSAS-CRUAS] ponto ÚNICO dos literais canônicos do canal tipado (política de
// strings docs/politica_strings.md + failure_matrix regra 4): consumers publicam daqui, nunca
// inventam texto próprio. Literais ASCII snake_case ≤ SYM_UI_MAX_QUAL; nunca renumerar (DEC-35).

namespace {

/**
 * @details Resolve pow(u, r) = 0 com r racional positivo e radicando polinomial, reduzindo exatamente às raízes de u.
 * @param equation equação a resolver
 * @param var variável
 * @param options domínio, política de forma fechada e limites
 * @return raízes do radicando; nullopt para expoente não positivo, lado direito não nulo ou radicando não polinomial.
 */
std::optional<SolutionSet> radical_zero_pow_set(const Expression& equation, const Expression& var,
                                            const SolveOptions& options) {
  if (ast_arg_count(equation) != 2) return std::nullopt;
  const auto rhs = ast_arg_at(equation, 1).try_rational();
  if (!rhs || !rhs->is_zero()) return std::nullopt;   // so zero-set literal (outros RHS: ausente)
  const Expression lhs = ast_arg_at(equation, 0);
  if (lhs.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(lhs) != 2) return std::nullopt;
  const auto exponent = ast_arg_at(lhs, 1).try_rational();
  if (!exponent || exponent->sign() <= 0) return std::nullopt;
  const auto coeffs = solver_detail::univariate_coeffs(ast_arg_at(lhs, 0), var, Assumptions{});
  if (!coeffs || coeffs->empty()) return std::nullopt;
  const std::size_t trial_limit = static_cast<std::size_t>(
      std::max<long long>(options.limits.max_nodes, 64));
  const RootFinding found = find_roots(*coeffs, var, options.domain, options.closed_form,
                                       trial_limit);
  if (found.failure != FailureKind::None) return failed_set(found.failure);
  SolutionSet solved = closed_set(wrap(var, found.roots));
  if (found.partial) solved.status = SolveStatus::Unknown;   // par conjugado pendente: sem Complete
  TRACE_STEP("solve/radical_zero_pow_set", equation, list(found.roots),
             "BUG-22: pow(u,r)=0 (r racional>0) <=> u=0 sem hipotese de base (|u^r|=|u|^r ne 0 "
             "para u!=0 em qualquer ramo): raizes do radicando completas por prova");
  return solved;
}

// [RAD-01] RAIZ COM RHS LITERAL NAO-NULO: pow(u,1/q)=c com u POLINOMIAL racional em var e
// c ∈ Q literal >= 0. Prova (ramo principal; nenhuma hipotese livre sobra):
//   (=>) elevando ambos os lados a q: (u^{1/q})^q = u vale no ramo principal, logo TODA solucao
//        satisfaz o polinomio deslocado u - c^q;
//   (<=) a raiz q-ésima principal de c^q com c >= 0 devolve EXATAMENTE c (aritmetica rational
//        exata: toda raiz de u - c^q confere na equacao ORIGINAL por substituicao em Q).
// A hipotese c>=0 e DECIDIDA POR ARITMETICA (c é literal — como no zero-set BUG-22, que tambem
// dispensa positive/nonneg): conditions ficam VAZIAS, o que é MAIS forte que publicar hypothese
// redundante. c simbolico (sinal indecidivel) ou c<0 literal => AUSENCIA NOMEADA: nunca publicar
// valor sob hypothese de signo nao declarada (DEC-04/DEC-10).
// [SLD-08.a] Generalizacao p/q (Rational normalizado garante gcd(p,q)=1): pow(u,p/q)=c com
// p>=2 fecha pela MESMA porta via t = raiz p-esima nao-negativa de c^q EXATA em Q — nos dois
// sentidos por monotonicidade de k↦k^{p/q} em [0,∞) (base negativa cai fora do ramo principal:
// valor nao-real != c real). t irracional/inexato em Q => recusa nomeada; sob dominio Complex o
// status rebaixa para Unknown (ramos complexos de y^{p/q}=c existe alem das raizes reais).
struct PureRootCase {
  DensePoly radicand;            // u denso em grau crescente (coeficientes todos racionais)
  std::optional<Rational> rhs;   // c literal se legivel; nullopt => simbolo (sinal indecidivel)
  long long index;               // expoente == numerator/index >= 1/2 (Rational normalizado: gcd=1)
  long long numerator;           // [SLD-08.a] p do expoente p/q (p==1: porta RAD-01 pura intacta)
};

// [SLD-08c] Outcome of the shape read above, so the caller can name the one blocking condition that
// is a declared resource ceiling instead of letting it fall into the anonymous generic route.
enum class PureRootRead { NotPureRoot, IndexAboveIterationCeiling };

// Result of read_pure_root_pow_case: the matched case when readable, plus (when
// nothing matched) whether the ONLY blocker was the iteration ceiling.
struct PureRootPowRead {
  std::optional<PureRootCase> matched;
  PureRootRead read = PureRootRead::NotPureRoot;
};

/**
 * @details Lê um expoente racional literal de um nó, incluindo torres racionais Pow(q, m) e produtos com uma única torre não racional.
 * @param node nó de expoente a ler
 * @return valor racional do expoente; nullopt fora dessas formas literais.
 */
std::optional<Rational> literal_rational_exponent(const Expression& node) {
  if (const auto direct = node.try_rational()) return direct;
  // Divisão 1/q dentro de ^ chega como Mul(1, Pow(q, -1)) (o parser não dobra o 1):
  // produto de fatores racionais == 1 com UMA torre literal Pow(q, inteiro) restante.
  if (node.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors;
    canon_flatten(node, identity_of(AlgebraicNodeType::Mul), factors);
    const std::optional<Expression> non_rational = [&] {
      const Expression* only = nullptr;
      Rational product(1);
      for (const Expression& factor : factors) {
        if (const auto rat = factor.try_rational()) {
          product = canon_rat_mul(product, *rat);
        } else if (only == nullptr) {
          only = &factor;
        } else {
          return std::optional<Expression>{};
        }
      }
      return (!only || !product.is_one()) ? std::optional<Expression>{} : std::optional<Expression>{*only};
    }();
    if (non_rational) return literal_rational_exponent(*non_rational);
    return std::nullopt;
  }
  if (node.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(node) != 2) return std::nullopt;
  const auto base = ast_arg_at(node, 0).try_rational();
  const auto power = ast_arg_at(node, 1).try_rational();
  if (!base || !power || !power->is_integer() || !power->numerator().fits_long_long())
    return std::nullopt;
  const long long exponent = power->numerator().to_long_long();
  if (base->is_zero() && exponent < 0) return std::nullopt;
  const unsigned magnitude = static_cast<unsigned>(exponent < 0 ? -exponent : exponent);
  const Integer num = base->numerator().pow(magnitude);
  const Integer den = base->denominator().pow(magnitude);
  return exponent < 0 ? Rational(den, num) : Rational(num, den);
}

/**
 * @details Lê um caso puro de raiz fracionária pow(u, p/q) = c, com radicando polinomial e índice q dentro do teto de iterações declarado.
 * @param equation equação a ler
 * @param var variável
 * @param limits limites de recurso
 * @return caso lido quando se encaixa (com `read` marcando teto de iterações se for o único bloqueio); matched nullopt caso contrário.
 */
PureRootPowRead read_pure_root_pow_case(const Expression& equation, const Expression& var,
                                        const ResourceLimits& limits) {
  if (ast_arg_count(equation) != 2) return {};
  const Expression lhs = ast_arg_at(equation, 0);
  if (lhs.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(lhs) != 2) return {};
  const auto exponent = literal_rational_exponent(ast_arg_at(lhs, 1));
  if (!exponent || exponent->sign() <= 0) return {};   // expoente nao-fracionario positivo
  const Integer denominator = exponent->denominator();
  if (denominator < Integer{2} || !denominator.fits_long_long()) return {};
  const Integer numerator = exponent->numerator();
  if (!numerator.fits_long_long()) return {};   // p gigante: ausencia honesta, sem palpite
  const auto coeffs = solver_detail::univariate_coeffs(ast_arg_at(lhs, 0), var, Assumptions{});
  if (!coeffs || coeffs->empty()) return {};   // radicando nao-polinomial: fluxo intacto
  const long long budget = std::max<long long>(limits.iterations, 2);
  if (denominator.to_long_long() > budget) {
    // The index is the ONLY blocker here: every other RAD-01 condition was readable. Reporting the
    // ceiling lets the caller publish a NAMED refusal; the matched case stays nullopt either way,
    // so no solution is ever fabricated and neighbouring shapes keep their previous route.
    return PureRootPowRead{std::nullopt, PureRootRead::IndexAboveIterationCeiling};
  }
  PureRootCase matched;
  matched.radicand = *coeffs;
  // '1/2' chega como Mul/Pow: dobra constantes antes de ler o RHS racional.
  matched.rhs = calc_detail::fold_exact(ast_arg_at(equation, 1)).try_rational();
  matched.index = denominator.to_long_long();   // seguro: fits_long_long+orcamento ja conferidos
  matched.numerator = numerator.to_long_long();   // seguro: fits_long_long conferido acima
  return PureRootPowRead{std::move(matched), PureRootRead::NotPureRoot};
}

/**
 * @details Recusa uma equação de raiz com lado direito fora do escopo, com falha NotSupported e motivo apenas para tracing.
 * @param equation equação recusada
 * @param reason motivo da recusa
 * @return conjunto recusado com NotSupported.
 */
SolutionSet refuse_radical_rhs(const Expression& equation, const char* reason) {
  (void)equation;
  (void)reason;   // só o canal de tracing consome (evapora quando SYMMATH_TRACE está off)
  TRACE_STEP("solve/radical_rhs_refusal", equation, Expression(), reason);
  return failed_set(FailureKind::NotSupported);
}

/**
 * @details Publica as raízes de u − value, tratando identidade como todo x satisfazendo e rebaixando completude quando há par conjugado pendente ou potência fracionária fora do domínio real.
 * @param radicand coeficientes do radicando
 * @param value valor alvo
 * @param equation equação original
 * @param var variável
 * @param options domínio, política de forma fechada e limites
 * @param fractional_power se o expoente é fracionário com numerador maior que 1
 * @return conjunto de soluções do deslocado; nullopt nunca — falha nomeada quando a busca falha.
 */
std::optional<SolutionSet> shifted_root_set(const DensePoly& radicand, const Rational& value,
                             const Expression& equation, const Expression& var,
                             const SolveOptions& options, bool fractional_power) {
  DensePoly poly = radicand;
  poly[0] = canon_rat_add(poly[0], canon_rat_neg(value));
  if (std::all_of(poly.begin(), poly.end(), [](const Rational& coef) { return coef.is_zero(); }))
    return identity_system_set({equation});   // u == value identico: todo x satisfaz (SOLV-D1)
  const RootFinding found = find_roots(std::move(poly), var, options.domain, options.closed_form,
                                       static_cast<std::size_t>(
                                           std::max<long long>(options.limits.max_nodes, 64)));
  if (found.failure != FailureKind::None) return failed_set(found.failure);
  SolutionSet solved = closed_set(wrap(var, found.roots));
  if (found.partial) solved.status = SolveStatus::Unknown;   // par pendente: sem Complete
  if (fractional_power && options.domain != SolveDomain::Real)
    solved.status = SolveStatus::Unknown;   // [SLD-08.a] pontos de ramo complexos: sem Complete
  TRACE_STEP("solve/radical_nonzero_rhs", equation, list(found.roots),
             "RAD-01/SLD-08: pow(u,p/q)=c com c∈Q>=0 decidido por aritmetica <=> raizes de u-t "
             "(t = raiz p-esima racional de c^q quando p>=2; equivalencia provada no cabecalho)");
  return solved;
}

/**
 * @details Indica se um radicando é exatamente a incógnita, isto é, o monômio x.
 * @param radicand coeficientes em grau crescente
 * @return true somente para o monômio x.
 */
bool radicand_is_unknown(const DensePoly& radicand) {
  return radicand.size() == 2 && radicand[0].is_zero() && radicand[1].is_one();
}

/**
 * @details Copia apenas as hipóteses declaradas sobre um símbolo, para viajar com a solução sem inferência adicional.
 * @param assumptions hipóteses declaradas
 * @param symbol símbolo do lado direito
 * @return subconjunto das hipóteses sobre o símbolo.
 */
Assumptions traveling_symbol_hypotheses(const Assumptions& assumptions, const Expression& symbol) {
  std::vector<Assumption> items;
  for (const Assumption& item : assumptions.items())
    if (expr_equal(item.subject, symbol) || expr_equal(item.lhs, symbol)) items.push_back(item);
  return Assumptions(std::move(items));
}

/**
 * @details Resolve pow(y, 1/q) = a com a positivo declarado, publicando y = a^q com a hipótese viajante em condições.
 * @param matched caso puro de raiz lido
 * @param equation equação original
 * @param var variável
 * @param assumptions hipóteses declaradas
 * @return solução completa com hipótese viajante; nullopt sem numerador 1, radicando igual à incógnita ou positividade declarada.
 */
std::optional<SolutionSet> symbolic_hypothesis_root_set(const PureRootCase& matched,
                                                        const Expression& equation,
                                                        const Expression& var,
                                                        const Assumptions& assumptions) {
  if (matched.numerator != 1 || !radicand_is_unknown(matched.radicand)) return std::nullopt;
  const Expression rhs = ast_arg_at(equation, 1);
  if (!assumptions.has_positive(rhs)) return std::nullopt;   // sem declaração: recusa segue intacta
  const Expression value = make_pow(rhs, number(matched.index));
  SolutionSet solved = closed_set(wrap(var, {value}));
  solved.conditions = traveling_symbol_hypotheses(assumptions, rhs);
  TRACE_STEP("solve/radical_symbolic_positive", equation, list({value}),
             "SLD-08.b: pow(y,1/q)=a com positive(a)/greater(a,c>=0) DECLARADO => y=a^q com a "
             "hipotese viajante em conditions (unicidade do ramo principal; prova no cabecalho)");
  return solved;
}

/**
 * @details Resolve uma raiz fracionária pow(u, p/q) = c com lado direito racional não negativo por aritmética, com redução de radicandos quando ambos os lados são potências do mesmo expoente, e recusas nomeadas para lado direito negativo ou simbólico sem positividade declarada.
 * @param equation equação a resolver
 * @param var variável
 * @param assumptions hipóteses declaradas
 * @param options domínio, política de forma fechada e limites
 * @return conjunto de soluções quando decidível por aritmética; recusa nomeada caso contrário.
 */
/* Constante gaussiana literal (re + im·I, re/im ∈ Q): racional puro, nó Complex
 * canônico, I puro ou Add/Mul com um único fator I e coeficientes racionais.
 * nullopt fora dessas formas literais (símbolo livre, transcedente, raiz…). */
std::optional<std::pair<Rational, Rational>> complex_constant_parts(const Expression& node) {
  if (const auto r = node.try_rational()) return std::make_pair(*r, Rational{0});
  if (is_complex_number(node)) {
    const auto re = complex_real_part(node);
    const auto im = complex_imaginary_part(node);
    if (re && im) {
      const auto re_r = re->try_rational();
      const auto im_r = im->try_rational();
      if (re_r && im_r) return std::make_pair(*re_r, *im_r);
    }
    return std::nullopt;
  }
  if (expr_equal(node, imaginary_unit())) return std::make_pair(Rational{0}, Rational{1});
  if (node.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors;
    canon_flatten(node, identity_of(AlgebraicNodeType::Mul), factors);
    Rational coeff{1};
    bool saw_i = false;
    for (const Expression& factor : factors) {
      if (expr_equal(factor, imaginary_unit())) {
        if (saw_i) return std::nullopt;
        saw_i = true;
      } else if (const auto r = factor.try_rational()) {
        coeff = canon_rat_mul(coeff, *r);
      } else {
        return std::nullopt;
      }
    }
    if (!saw_i) return std::nullopt;
    return std::make_pair(Rational{0}, coeff);
  }
  if (node.type() == identity_of(AlgebraicNodeType::Add)) {
    std::vector<Expression> terms;
    canon_flatten(node, identity_of(AlgebraicNodeType::Add), terms);
    Rational re{0}, im{0};
    for (const Expression& term : terms) {
      if (const auto r = term.try_rational()) {
        re = canon_rat_add(re, *r);
      } else if (const auto parts = complex_constant_parts(term)) {
        if (!parts->first.is_zero()) return std::nullopt;
        im = canon_rat_add(im, parts->second);
      } else {
        return std::nullopt;
      }
    }
    return std::make_pair(re, im);
  }
  return std::nullopt;
}

/* Potência inteira de uma constante gaussiana, com a forma canônica de saída
 * (racional puro, I puro, -I ou nó Complex re/im). */
Expression gaussian_power_expression(const Rational& re, const Rational& im, long long exponent) {
  Rational cur_re{1}, cur_im{0};
  const long long count = exponent < 0 ? -exponent : exponent;
  for (long long k = 0; k < count; ++k) {
    const Rational next_re = canon_rat_sub(canon_rat_mul(cur_re, re), canon_rat_mul(cur_im, im));
    const Rational next_im = canon_rat_add(canon_rat_mul(cur_re, im), canon_rat_mul(cur_im, re));
    cur_re = next_re;
    cur_im = next_im;
  }
  if (exponent < 0) {
    const Rational norm = canon_rat_add(canon_rat_mul(cur_re, cur_re), canon_rat_mul(cur_im, cur_im));
    if (norm.is_zero()) return Expression();
    const auto inv = canon_rat_div(Rational{1}, norm);
    if (!inv) return Expression();
    cur_re = canon_rat_mul(canon_rat_mul(*inv, cur_re), Rational{1});
    cur_im = canon_rat_mul(canon_rat_neg(*inv), cur_im);
  }
  if (cur_im.is_zero()) return canon_rat_expr(cur_re);
  if (cur_re.is_zero() && cur_im == Rational{1}) return imaginary_unit();
  if (cur_re.is_zero() && cur_im == Rational{-1}) return make_mul({number(-1), imaginary_unit()});
  return complex_number(canon_rat_expr(cur_re), canon_rat_expr(cur_im));
}

std::optional<SolutionSet> radical_rhs_set(const Expression& equation, const Expression& var,
                                           const Assumptions& assumptions,
                                           const SolveOptions& options) {
  const PureRootPowRead read_result = read_pure_root_pow_case(equation, var, options.limits);
  const std::optional<PureRootCase>& matched = read_result.matched;
  if (!matched) {
    // [SLD-08c] Index above the declared iteration ceiling: route through the established named
    // refusal family (same stage and same FailureKind as the other RAD-01 refusals, no new channel),
    // instead of dropping into the generic NotSupported route that records nothing.
    if (read_result.read == PureRootRead::IndexAboveIterationCeiling)
      return refuse_radical_rhs(
          equation,
          "RAD-01/SLD-08.c: pow(u,1/q)=c with q > limits.iterations: the index exceeds the declared "
          "iteration ceiling, so the exact q-th root of c^q is not attempted => named absence (no "
          "solution published; raise SolveOptions::limits.iterations to widen the ceiling)");
    return std::nullopt;   // outra forma: desfecho anterior permanece intacto
  }
  if (!matched->rhs) {
    // Injetividade da raiz principal: pow(u,r)=pow(w,r) ⇔ u=w (mesmo expoente fracionario
    // positivo). Reduz para a igualdade dos radicandos pelo canon polinomial (mesma porta
    // aditiva). RHS nao-Pow ou expoente diferente: fluxo de hypothesis abaixo intacto.
    const Expression rhs_expr = ast_arg_at(equation, 1);
    if (rhs_expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(rhs_expr) == 2) {
      const auto rhs_exponent = literal_rational_exponent(ast_arg_at(rhs_expr, 1));
      if (rhs_exponent && *rhs_exponent == Rational(matched->numerator, matched->index)) {
// REVIEW(defect)[confirmed]: pow(x,3/2)==pow(-1,3/2) under Complex returns only x=-1 Complete; expected also x=1/2-i*sqrt(3)/2, principal power is not injective for exponent > 1.
        const Expression reduced =
            cond_equal(ast_arg_at(ast_arg_at(equation, 0), 0), ast_arg_at(rhs_expr, 0));
        if (const auto poly = normalize_equation(reduced, var, assumptions)) {
          if (poly->empty()) return identity_system_set({equation});
          const std::size_t trial_limit = static_cast<std::size_t>(
              std::max<long long>(options.limits.max_nodes, 64));
          const RootFinding found = find_roots(*poly, var, options.domain, options.closed_form,
                                               trial_limit);
          if (found.failure == FailureKind::None) {
            SolutionSet solved = closed_set(wrap(var, found.roots));
            if (found.partial) solved.status = SolveStatus::Unknown;
            return solved;
          }
        }
        return std::nullopt;   // radicandos nao-polinomiais: recusa generica, sem palpite
      }
    }
    /* [COMPLEX-RHS] pow(u,1/q)=c com c constante gaussiana de parte imaginaria != 0,
     * sob dominio Complexo: u=c^q (potencia multivaluada; c^q calculado em Q(i)).
     * Restrito a radicando == var (raiz direta, sem polinomio de coeficientes complexos);
     * radicando geral com c complexo segue recusado, sem palpite. */
    if (matched->numerator == 1 && options.domain == SolveDomain::Complex &&
        radicand_is_unknown(matched->radicand)) {
      if (const auto parts = complex_constant_parts(rhs_expr)) {
        if (!parts->second.is_zero()) {
          const Expression target =
              gaussian_power_expression(parts->first, parts->second, matched->index);
          if (!target.is_null()) {
            TRACE_STEP("solve/radical_complex_rhs", equation, list({target}),
                       "pow(var,1/q)=c complexo (dominio Complexo): var=c^q em Q(i)");
            return closed_set(wrap(var, {target}));
          }
        }
      }
    }
    const auto hypothesized = symbolic_hypothesis_root_set(*matched, equation, var, assumptions);
    if (hypothesized) return *hypothesized;
    return refuse_radical_rhs(
        equation,
        "RAD-01/SLD-08.b: pow(u,r)=c com c SIMBOLICO sem positive/greater(c,c>=0) declarado: "
        "sinal indecidivel => ausencia nomeada (nao publica raizes de u=c^q sob hypothese de "
        "signo do RHS nao declarada no canal de conditions)");
  }
  if (matched->rhs->is_negative() && !(matched->numerator == 1 &&
                                        options.domain == SolveDomain::Complex))
    return refuse_radical_rhs(
        equation,
        "RAD-01: pow(u,1/q)=c com c NEGATIVO literal: a raiz principal nunca vale c<0 => ausencia "
        "nomeada (sem publicacao de valor; c=0 cai no irmao zero-set BUG-22)");
  /* [COMPLEX-RHS] c<0 literal, numerador 1, dominio Complexo: potencia multivaluada,
   * u=c^q (ex.: pow(x,1/2)==-2 => x=4, ramo nao-principal). O fluxo c>=0 abaixo
   * trata target racional e shifted_root_set (dominio Real mantem a recusa). */
  // c >= 0 aritmeticamente decidido: publica as raizes de u - t (prova no cabecalho do tipo).
  const Rational target(matched->rhs->numerator().pow(static_cast<unsigned>(matched->index)),
                        matched->rhs->denominator().pow(static_cast<unsigned>(matched->index)));
  if (matched->numerator == 1)   // porta RAD-01 pura: t = c^q direto (bytes semanticos intactos)
    return shifted_root_set(matched->radicand, target, equation, var, options, false);
  // [SLD-08.a] p >= 2: u^{p/q}=c <=> u = t com t = raiz p-esima NAO-NEGATIVA de c^q em Q
  // (monotonicidade de k↦k^{p/q} em [0,∞) fecha os dois sentidos; base<0 cai fora do ramo).
  const auto root = detail::rational_nth_root(target, static_cast<unsigned>(matched->numerator),
                                      std::max<long long>(options.limits.iterations, 2));
  if (!root)
    return refuse_radical_rhs(
        equation,
        "SLD-08.a: pow(u,p/q)=c com p>=2 e raiz p-esima de c^q NAO-EXATA em Q => ausencia nomeada "
        "(a solucao real pode ser irracional; sem fabricacao de radical simbolico)");
  return shifted_root_set(matched->radicand, *root, equation, var, options, true);
}

/* |u| = c com u polinomial em var e c racional literal: c<0 => vazio provado;
 * c==0 => raizes de u; c>0 => uniao das raizes de u-c e u+c (duas saidas,
 * ex.: abs(x)==2 => x=2, x=-2). c simbolico/complexo: nullopt (fluxo intacto). */
std::optional<SolutionSet> abs_rhs_set(const Expression& equation, const Expression& var,
                                       const SolveOptions& options) {
  if (ast_arg_count(equation) != 2) return std::nullopt;
  const Expression sides[2] = {ast_arg_at(equation, 0), ast_arg_at(equation, 1)};
  const Expression* abs_side = nullptr;
  const Expression* other_side = nullptr;
  for (int i = 0; i < 2; ++i) {
    const Expression& side = sides[i];
    if (side.type() == identity_of(FunctionalNodeType::Fn) && side.fn_kind() == FnKind::Abs &&
        ast_arg_count(side) == 1) {
      if (abs_side) return std::nullopt;
      abs_side = &side;
      other_side = &sides[1 - i];
    }
  }
  if (!abs_side || !other_side) return std::nullopt;
  // '1/2' chega como Mul/Pow, nao como no Rational: dobra constantes antes de ler c.
  const auto c = calc_detail::fold_exact(*other_side).try_rational();
  if (!c) return std::nullopt;
  const auto coeffs = solver_detail::univariate_coeffs(ast_arg_at(*abs_side, 0), var, Assumptions{});
  if (!coeffs || coeffs->empty()) return std::nullopt;
  if (c->is_negative()) return closed_set({});  // |u| >= 0 sempre: vazio provado
  if (c->is_zero())
    return shifted_root_set(*coeffs, Rational{0}, equation, var, options, false);
  std::vector<std::vector<Replacement>> solutions;
  for (const Rational& target : {*c, canon_rat_neg(*c)}) {
    const auto part = shifted_root_set(*coeffs, target, equation, var, options, false);
    if (!part) return std::nullopt;
    if (part->failure != FailureKind::None) return *part;
    for (const auto& sol : part->solutions) {
      bool duplicate = false;
      for (const auto& kept : solutions)
        if (kept.size() == sol.size() && expr_equal(kept.front().to, sol.front().to)) duplicate = true;
      if (!duplicate) solutions.push_back(sol);
    }
  }
  SolutionSet solved = closed_set(solutions);
  TRACE_STEP("solve/abs_rhs", equation, Expression(), "|u|=c (c>0 racional): uniao de u=c e u=-c");
  return solved;
}

/**
 * @details Resolve uma equação paramétrica por casus do discriminante sob hipóteses explícitas de sinal, publicando as hipóteses consumidas e provando vazio sob domínio real quando o discriminante é negativo.
 * @param equation equação a resolver
 * @param var variável
 * @param assumptions hipóteses declaradas
 * @param domain domínio de resolução
 * @return par classificado quando uma hipótese de sinal se aplica; nullopt caso contrário.
 */
std::optional<SolutionSet> cased_parametric_set(const Expression& equation, const Expression& var,
                                               const Assumptions& assumptions, SolveDomain domain) {
  const auto cased = solver_detail::cased_quadratic_roots(equation, var, assumptions);
  if (!cased) return std::nullopt;
  const bool conj_under_real = domain == SolveDomain::Real && !cased->roots.empty() &&
                               is_complex_number(cased->roots.front());
  SolutionSet solved = conj_under_real ? closed_set({}) : closed_set(wrap(var, cased->roots));
  solved.conditions = cased->conditions;
  TRACE_STEP("solve/cased_bhaskara", equation, list(cased->roots),
             "N1=B: casus por sign-do-discriminant sob hypotheses (D≷/=0 + Nonzero(A) + Real)");
  return solved;
}

// [MONOMIAL-PARAM] c·x^n + d = 0 (n >= 3), c,d livres de var e não-nulos: sobre ℂ
// as n raízes são (-d/c)^(1/n)·ω^k, ω = exp(2πi/n) = cos(2πk/n) + I·sin(2πk/n).
// Porta APENAS sobre Complex: sobre Real o sinal de -d/c é indecidível (existe uma
// raiz real sse n é ímpar ou -d/c >= 0), logo a recusa honesta é preservada.
// Nonzero(c) viaja em conditions quando c tem símbolo livre ou payload aproximado
// (precedente parametric_formal_conditions / parametric_linear_root); c literal
// não-nulo dispensa a condição por aritmética. Cap de grau 32: publicar mais que
// isso é consulta de recurso, não fechamento (ausência nomeada fora do teto).
namespace {
bool monomial_has_symbol_or_approx(const Expression& node) {
  if (node.type() == identity_of(AtomicNodeType::Symbol)) return true;
  if (node.type() == identity_of(NumericNodeType::Approximate)) return true;
  for (std::size_t i = 0; i < ast_arg_count(node); ++i)
    if (monomial_has_symbol_or_approx(ast_arg_at(node, i))) return true;
  return false;
}
bool monomial_is_rational_zero(const Expression& node) {
  const auto rat = node.try_rational();
  return rat.has_value() && rat->is_zero();
}
// Um somando como coeff·x^degree (degree inteiro >= 0): exatamente UM fator com var,
// seja a própria var ou Pow(var, inteiro). Demais fatores formam o coeficiente.
std::optional<std::pair<long long, Expression>> monomial_term_read(const Expression& term,
                                                                    const Expression& var) {
  std::vector<Expression> factors;
  if (term.type() == identity_of(AlgebraicNodeType::Mul)) canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
  else factors.push_back(term);
  long long degree = 0;
  std::vector<Expression> coeff_factors;
  for (const Expression& factor : factors) {
    if (factor == var) { ++degree; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        ast_arg_at(factor, 0) == var) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (!exponent || !exponent->is_integer() || exponent->is_negative() ||
          !exponent->numerator().fits_long_long())
        return std::nullopt;
      degree += exponent->numerator().to_long_long();
      continue;
    }
    if (mentions(factor, var)) return std::nullopt;
    coeff_factors.push_back(factor);
  }
  if (mentions(term, var) && degree == 0) return std::nullopt;
  const Expression coeff = coeff_factors.empty() ? number(1)
                         : coeff_factors.size() == 1 ? coeff_factors.front()
                                                     : make_mul(coeff_factors);
  if (mentions(coeff, var)) return std::nullopt;
  return std::pair{degree, coeff};
}
}  // namespace
std::optional<SolutionSet> parametric_monomial_add_set(const Expression& difference,
                                                    const Expression& var,
                                                    SolveDomain domain) {
  if (domain != SolveDomain::Complex) return std::nullopt;  // Real: sinal indecidível
  constexpr long long kMaxMonomialDegree = 32;
  std::vector<Expression> terms;
  canon_flatten(difference, identity_of(AlgebraicNodeType::Add), terms);
  if (terms.empty()) terms.push_back(difference);
  // Acumula por grau; só graus 0 e n (>= 3) são aceitos no total.
  std::optional<std::pair<long long, Expression>> head;   // (n, c)
  std::optional<Expression> constant;                     // d
  for (const Expression& term : terms) {
    // Dobra antes de ler: 'a*x^3 - 0' chega como Add(..., Mul(-1,0)), não zero racional.
    const Expression folded_term = calc_detail::fold_exact(term);
    if (monomial_is_rational_zero(folded_term)) continue;
    const auto read = monomial_term_read(folded_term, var);
    if (!read) return std::nullopt;
    if (read->first == 0) {
      constant = constant.has_value() ? calc_detail::fold_exact(make_add({*constant, read->second}))
                                      : read->second;
    } else {
      if (read->first < 3 || read->first > kMaxMonomialDegree) return std::nullopt;
      if (head && head->first != read->first) return std::nullopt;  // dois graus de var
      head = head.has_value() ? std::pair{head->first, calc_detail::fold_exact(make_add({head->second, read->second}))}
                              : *read;
    }
  }
  if (!head) return std::nullopt;
  const Expression& c = head->second;
  if (monomial_is_rational_zero(c)) return std::nullopt;   // líder degenerada: ausência
  const long long n = head->first;
  if (!constant || monomial_is_rational_zero(*constant)) {
    // c·x^n = 0 com c ≠ 0: raiz única x = 0 (multiplicidade n não se publica aqui).
    SolutionSet solved = closed_set(wrap(var, {number(0)}));
    if (monomial_has_symbol_or_approx(c))
      solved.conditions = Assumptions{}.with(detail::nonzero_canonical(c));
    return solved;
  }
  const Expression& d = *constant;
  const Expression base = calc_detail::fold_exact(make_mul({number(-1), d}) / c);   // -d/c
  const Expression principal = make_pow(base, canon_rat_expr(Rational(1, n)));
  std::vector<Expression> roots;
  roots.reserve(static_cast<std::size_t>(n));
  for (long long k = 0; k < n; ++k) {
    if (k == 0) { roots.push_back(principal); continue; }
    const Expression angle = calc_detail::fold_exact(
        make_mul({canon_rat_expr(Rational(2 * k, n)), pi()}));
    const Expression omega_k = make_add({make_fn(FnKind::Cos, {angle}),
                                        make_mul({imaginary_unit(), make_fn(FnKind::Sin, {angle})})});
    roots.push_back(make_mul({principal, omega_k}));
  }
  SolutionSet solved = closed_set(wrap(var, roots));
  if (monomial_has_symbol_or_approx(c))
    solved.conditions = Assumptions{}.with(detail::nonzero_canonical(c));
  TRACE_STEP("solve/parametric_monomial", difference, list(roots),
             "monomial parametrico Complex: c*x^n+d=0 => (-d/c)^(1/n)*omega^k, k=0..n-1, "
             "com Nonzero(c) publicado quando a lider tem simbolo/aproximado");
  return solved;
}

// [PARAM-CUBIC] Cubica parametrica A*x^3+B*x^2+C*x+D=0 (D != 0, A != 0) sobre Complex:
// depressegamento formal x = t - shift (shift = B/3A) e Cardano com v DERIVADO,
// v = -p/(3u) — nao a segunda raiz cubica principal. A derivacao garante u*v = -p/3
// por construcao, logo as tres raizes (u+v, omega*u+omega^2*v, omega^2*u+omega*v)
// satisfazem t^3+pt+q=0 para TODO p != 0 (o risco documentado em exp_complex_family
// p!=0 — trocar de folha ao tomar duas raizes principais — nao existe aqui). u=0
// implicaria p=0 (u^3 = -q/2+sqrt(q^2/4+p^3/27) = 0 => p^3=0 por quadratura), por
// isso p racional zero cai fora (monomial/quadratica em x) e p simbolico publica
// nonzero(p) — que cobre o degenerado. Somente Complex: sob Real o sinal do
// discriminante depende do parametro e nao e decidivel simbolicamente.
std::optional<SolutionSet> parametric_cubic_set(const Expression& difference,
                                                const Expression& var, SolveDomain domain) {
  if (domain != SolveDomain::Complex) return std::nullopt;
  std::array<Expression, 4> coeffs{};
  std::array<bool, 4> present{};
  std::vector<Expression> terms;
  canon_flatten(difference, identity_of(AlgebraicNodeType::Add), terms);
  if (terms.empty()) terms.push_back(difference);
  for (const Expression& term : terms) {
    const Expression folded_term = calc_detail::fold_exact(term);
    if (monomial_is_rational_zero(folded_term)) continue;
    const auto read = monomial_term_read(folded_term, var);
    if (!read || read->first < 0 || read->first > 3) return std::nullopt;
    const auto degree = static_cast<std::size_t>(read->first);
    coeffs[degree] = present[degree]
                         ? calc_detail::fold_exact(make_add({coeffs[degree], read->second}))
                         : read->second;
    present[degree] = true;
  }
  if (!present[3] || !present[0]) return std::nullopt;
  const Expression A = coeffs[3];
  const Expression B = present[2] ? coeffs[2] : number(0);
  const Expression C = present[1] ? coeffs[1] : number(0);
  const Expression D = coeffs[0];
  if (monomial_is_rational_zero(A) || monomial_is_rational_zero(D)) return std::nullopt;
  const auto div_by = [&](const Expression& numerator, const Expression& denominator) {
    return calc_detail::fold_exact(numerator / denominator);
  };
  const Expression b = div_by(B, A);
  const Expression c = div_by(C, A);
  const Expression d = div_by(D, A);
  const Expression shift = div_by(b, number(3));
  const Expression p = calc_detail::fold_exact(
      c - div_by(make_mul({b, b}), number(3)));
  const Expression q = calc_detail::fold_exact(
      d - div_by(make_mul({b, c}), number(3)) +
          div_by(make_mul({number(2), make_mul({b, b, b})}), number(27)));
  if (monomial_is_rational_zero(p)) return std::nullopt;   // p=0: monomial em t (outras rotas)
  const Expression disc = calc_detail::fold_exact(
      make_add({div_by(make_mul({q, q}), number(4)), div_by(make_mul({p, p, p}), number(27))}));
  const Expression u = make_pow(
      calc_detail::fold_exact(number(0) - div_by(q, number(2)) + make_pow(disc, rational(1, 2))),
      rational(1, 3));
  const Expression v = calc_detail::fold_exact(number(0) - div_by(p, make_mul({number(3), u})));
  const Expression sqrt3 = make_pow(number(3), rational(1, 2));
  const Expression imag = imaginary_unit();
  const auto root_t = [&](const Expression& first, const Expression& second) {
    return calc_detail::fold_exact(make_add({first, second}));
  };
  // omega/omega^2 DISTRIBUIDOS em somas de produtos simples (-1/2*z ± sqrt(3)*z*I):
  // com omega como fator Add dentro de Mul, o dump imprimia 'mul(-1/2+pow(3,1/2)I,...)'
  // por justaposição e o render_pretty do REPL caía em fallback verbatim (medido:
  // solve((a*x+5*x^3-1)==0,x) imprimia as raizes 2/3 cruas). Distribuir preserva o
  // valor e deixa as tres raizes na mesma forma legivel.
  const Expression half_neg = rational(-1, 2);
  const auto omega_term = [&](const Expression& z, bool positive_imag) {
    // omega = -1/2 ± i*sqrt(3)/2 (raiz cúbica primitiva da unidade): o coeficiente
    // imaginário é sqrt(3)/2, NÃO sqrt(3) — com sqrt(3) o módulo seria sqrt(13)/2 e
    // omega^3 != 1, e as raízes publicadas não satisfariam o cúbico.
    return calc_detail::fold_exact(make_add(
        {make_mul({half_neg, z}),
         positive_imag ? make_mul({sqrt3, rational(1, 2), z, imag})
                       : make_mul({number(-1), sqrt3, rational(1, 2), z, imag})}));
  };
  std::vector<Expression> roots;
  for (const Expression& t : {root_t(u, v), root_t(omega_term(u, true), omega_term(v, false)),
                              root_t(omega_term(u, false), omega_term(v, true))})
    roots.push_back(calc_detail::fold_exact(number(0) - shift + t));
  // nonzero(p): fator racional != 0 do Mul nao afeta os zeros de p — canonizar para
  // o unico fator nao-racional (ex.: p=a/5 -> nonzero(a), nao nonzero(a/5)).
  const auto nonzero_subject_of = [&](const Expression& subject) {
    if (subject.type() != identity_of(AlgebraicNodeType::Mul)) return subject;
    std::vector<Expression> factors;
    canon_flatten(subject, identity_of(AlgebraicNodeType::Mul), factors);
    std::vector<Expression> symbolic_factors;
    for (const Expression& factor : factors)
      if (!factor.try_rational().has_value()) symbolic_factors.push_back(factor);
    return symbolic_factors.size() == 1 ? symbolic_factors.front() : subject;
  };
  SolutionSet solved = closed_set(wrap(var, roots));
  if (monomial_has_symbol_or_approx(A))
    solved.conditions = solved.conditions.with(detail::nonzero_canonical(A));
  if (monomial_has_symbol_or_approx(p))
    solved.conditions = solved.conditions.with(detail::nonzero_canonical(nonzero_subject_of(p)));
  TRACE_STEP("solve/parametric_cubic", difference, list(roots),
             "cubica parametrica Complex: depressegamento formal + Cardano v=-p/(3u) "
             "(u*v=-p/3 por construcao) => 3 raizes enumeradas sob nonzero(A), nonzero(p)");
  return solved;
}

/**
 * @details Resolve uma única recusa paramétrica por casus, Bhaskara formal ou caso linear degenerado, publicando condições de nonzero da líder conforme o domínio.
 * @param refused recusas do canon polinomial
 * @param var variável
 * @param assumptions hipóteses declaradas
 * @param domain domínio de resolução
 * @return conjunto completo sob Complex; status desconhecido sob domínio real para Bhaskara formal; nullopt para mais de uma recusa.
 */
std::optional<SolutionSet> parametric_refusal_set(const std::vector<Expression>& refused,
                                                  const Expression& var,
                                                  const Assumptions& assumptions,
                                                  SolveDomain domain) {
  if (refused.size() != 1) return std::nullopt;
  const auto cased = cased_parametric_set(refused.front(), var, assumptions, domain);
  if (cased) return cased;
  const auto roots = solver_detail::parametric_quadratic_roots(refused.front(), var);
  if (!roots) {
    // [F1-2 sub-lote POLY] Grau-1 paramétrico: caso degenerado da Bhaskara formal — a·x+b=0 ⇒
    // x→−b/a sob Nonzero(a) PUBLICADA (DEC-09=A coerente; precedentes SOLV-002/4cc3b5c). Sem
    // símbolos na lider as conditions ficam vazias (não-nulidade provada por aritmética).
    const auto linear = solver_detail::parametric_linear_root(refused.front(), var);
    if (linear) {
      SolutionSet solved = closed_set(wrap(var, {linear->root}));
      solved.conditions = linear->conditions;
      TRACE_STEP("solve/parametric_linear", refused.front(), list({linear->root}),
                 "F1-2: linear paramétrica a·x+b=0 ⇒ −b/a com Nonzero(lider) cobrindo o "
                 "degenerado (contrato Complete do header)");
      return solved;
    }
    // [MONOMIAL-PARAM] c·x^n + d = 0 (n >= 3) sobre Complex: todas as n raízes
    // (-d/c)^(1/n)·ω^k. Real cai fora (sinal indecidível) — helper devolve nullopt.
    if (const auto monomial = parametric_monomial_add_set(refused.front(), var, domain))
      return monomial;
    // [PARAM-CUBIC] cubica parametrica geral (A*x^3+B*x^2+C*x+D) sobre Complex:
    // Cardano v=-p/(3u) apos depressegamento formal. Real cai fora (sinal do
    // discriminante indecidivel) — helper devolve nullopt.
    if (const auto cubic = parametric_cubic_set(refused.front(), var, domain)) return cubic;
    return std::nullopt;
  }
  SolutionSet solved = closed_set(wrap(var, *roots));
  // SOLV-002: sob Complex o par fecha Complete — logo publica Nonzero(lider) quando há símbolos
  // livres em A (o caso degenerado A=0 passa a estar coberto pelas conditions, contrato do header).
  // Sob Real cai em Unknown mais abaixo e não publica conditions (golden adversarial: nada vaza).
  if (domain != SolveDomain::Real) {
    const auto formal_conditions = solver_detail::parametric_formal_conditions(refused.front(), var);
    if (formal_conditions) solved.conditions = *formal_conditions;
  }
  TRACE_STEP("solve/parametric_bhaskara", refused.front(), list(*roots),
             "quadratica parametrica: Bhaskara formal (-b±sqrt(b²−4ac))/(2a) com lider generico "
             "nao-nulo (realidade do discriminante indecidivel fora de Complex)");
  if (domain == SolveDomain::Real)
    solved.status = SolveStatus::Unknown;   // sinal de b²−4ac depende do parametro: sem Sturm
  return solved;
}

// [DEC-04=B] AMBIGUIDADE DE RAMO GENUÍNA: equação g(x)=c com g ∈ {sin,cos,tan} aplicada
// diretamente à INCÓGNITA x e c livre de x. As soluções dependem da escolha do ramo inverso
// e da periodicidade (ex.: sin x = c admite arcsin(c)+2kπ e π−arcsin(c)+2kπ): família infinita
// que a enumeração polinomial NÃO fecha. O solver publica só o diagnóstico, nunca palpite:
// status BranchLimited com conjunto VAZIO (proven_empty() segue false — ausência ≠ vazio).
// mentions_unknown: versão única mentions() em internal/ast_args.hpp.

/**
 * @details Indica se um termo é uma função circular sin, cos ou tan aplicada diretamente à incógnita nua.
 * @param term termo a testar
 * @param unknown incógnita
 * @return true somente para função circular de argumento igual à incógnita.
 */
bool principal_trig_fn_of(const Expression& term, const Expression& unknown) {
  if (term.type() != identity_of(FunctionalNodeType::Fn) || ast_arg_count(term) != 1 || ast_arg_at(term, 0) != unknown)
    return false;
  // [CAT-C] pertinência via CATÁLOGO (TRA-42): solver-trig3 = kCircularOnly {Sen,cos,tan},
  // declarado UMA vez em src/internal/fn_catalog.cpp (mesmo conjunto do gate antigo).
  return internal::fn_in_family(term.fn_kind(), internal::kCircularOnly);
}

/**
 * @details Indica se uma diferença é ambígua de ramo: contém uma função circular aplicada diretamente à incógnita e nenhum outro termo menciona a incógnita.
 * @param difference diferença normalizada
 * @param unknown incógnita
 * @return true somente para forma de ramo genuinamente ambígua.
 */
bool branch_ambiguous_add_equation(const Expression& difference, const Expression& unknown) {
  std::vector<Expression> terms;
  canon_flatten(difference, identity_of(AlgebraicNodeType::Add), terms);
  bool trig_found = false;
  for (const Expression& term : terms) {
    if (principal_trig_fn_of(term, unknown)) { trig_found = true; continue; }
    if (mentions(term, unknown)) return false;   // forma não-reconhecida: NotSupported
  }
  return trig_found;
}

// ==================== SOLV-F3 fatia-1 (DEC-28): ROTEADOR EXP/LOG sobre argumento afim ==========
// Uma única equação com exp/log aplicados a argumento AFIM na incógnita fecha pelo grau-1
// parametric_linear_root JÁ LANEADO (card DEC-28 — zero API pública nova):
//   R1 exp(A)=c      ⇒ A−log(c)=0 sob positive(c) declarado (símblico, hipótese viajante)
//                      ou c∈Q>0 decidido por aritmética (precedente RAD-01). c∈Q<0: AUSÊNCIA
//                      NOMEADA; c=0: exp nunca anula ⇒ PROVA de vazias em qualquer domínio.
//   R2 exp(A)=exp(B) ⇒ A=B sob Real; sob Complex, diferença afim ⇒ família x = −c0/c1 +
//                      2πi·k/c1 (núcleo 2πiℤ do exp, geradores + integer(k), Complete);
//                      diferença não-afim sob Complex ⇒ recusa nomeada.
//   R3 log(A)=c      ⇒ A−exp(c)=0: c literal real dispensa positive(A) (exp(c)>0 por
//                      aritmética, log principal injetivo); c simbólico exige positive(A)
//                      DECLARADO, que viaja fiel em conditions (precedente SLD-08.b).
//   R4 log(A)=log(B) ⇒ A=B sob positive(A)∧positive(B) declarados (injeção do log).
//   R5 (fatia-2) pow(a,n)=c ⇒ n=log(c)/log(a) sob positive(a)∧nonzero(a−1); casuística de
//        base NOMEADA: base-1 decide por aritmética, base-0/base-negativa recusam nomeadamente.
// Corpus adversarial: positive NÃO-declarado/negativo ⇒ AUSÊNCIA NOMEADA, jamais valor
// silencioso (F10); publicação de valor nunca alega Complete fora de Real (famílias de ramo);
// fallback bounded_roots NÃO é consumido aqui (estimatório rotulado nunca promovido).
namespace {

/**
 * @details Indica se um nó é uma função da família dada com exatamente um argumento.
 * @param node nó a testar
 * @param kind família de função
 * @return true somente para nó Fn de um argumento daquela família.
 */
bool is_outer_fn(const Expression& node, FnKind kind) {
  return node.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(node) == 1 && node.fn_kind() == kind;
}

/**
 * @details Recusa uma rota exponencial ou logarítmica com falha NotSupported e motivo apenas para tracing.
 * @param equation equação recusada
 * @param reason motivo da recusa
 * @return conjunto recusado com NotSupported.
 */
SolutionSet refuse_exp_log_route(const Expression& equation, const char* reason) {
  (void)equation;
  (void)reason;   // só o canal de tracing consome (evapora quando SYMMATH_TRACE está off)
  TRACE_STEP("solve/exp_log_refusal", equation, Expression(), reason);
  return failed_set(FailureKind::NotSupported);
}

/**
 * @details Recusa exp(trig(A)) == exp(trig(B)) com a causa tipada ExpTrigNoClosedForm: a
 * redução trig(A) - trig(B) = 2πik (Complex) não tem forma fechada em k na inversa circular.
 * @param equation equação recusada
 * @return conjunto recusado com NotSupported e refusal ExpTrigNoClosedForm.
 */
SolutionSet refuse_exp_trig_kernel(const Expression& equation) {
  TRACE_STEP("solve/exp_trig_refusal", equation, Expression(),
             "C-G03: exp(trig(A))=exp(trig(B)) reduz a trig(A)-trig(B)=2*pi*i*k "
             "(Complex) ou =0 (Real); a inversa circular de (constante+2*pi*i*k) "
             "não tem forma fechada em k => recusa nomeada ExpTrigNoClosedForm, "
             "sem publicar só a raiz k=0");
  SolutionSet refused = failed_set(FailureKind::NotSupported);
  refused.refusal = SolveRefusal::ExpTrigNoClosedForm;
  return refused;
}

/**
 * @details Indica se um nó é uma chamada circular de um argumento (sin/cos/tan), via catálogo.
 * @param node nó a testar
 * @return true somente para Fn circular de um argumento.
 */
bool is_circular_call(const Expression& node) {
  return node.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(node) == 1 &&
         internal::fn_in_family(node.fn_kind(), internal::kCircularOnly);
}

/**
 * @details Funde hipóteses viajantes em um conjunto de condições alvo, item a item.
 * @param target conjunto de condições a acrescentar
 * @param extra hipóteses a fundir
 * @return conjunto alvo com as hipóteses fundidas.
 */
Assumptions merge_travel_conditions(Assumptions target, const Assumptions& extra) {
  for (const Assumption& item : extra.items()) target = target.with(item);
  return target;
}

/**
 * @details Resolve um alvo afim de grau 1 pela leitura paramétrica linear, publicando nonzero da líder quando ela contém símbolos.
 * @param difference diferença afim a resolver
 * @param var variável
 * @return raiz única completa com condições; nullopt fora do grau 1.
 */
std::optional<SolutionSet> affine_target_set(const Expression& difference, const Expression& var) {
  const auto linear = solver_detail::parametric_linear_root(difference, var);
  if (!linear) return std::nullopt;   // fora do grau-1 afim: fluxo legado permanece intacto
  SolutionSet solved = closed_set(wrap(var, {linear->root}));
  solved.conditions = linear->conditions;
  return solved;
}

/**
 * @details Resolve exp(A) = c com c literal zero ou positivo decididos por aritmética, ou c simbólico com positividade declarada viajando, reduzindo a A − log(c) = 0.
 * @param equation equação original
 * @param var variável
 * @param arg argumento A da exponencial
 * @param value valor c do lado direito
 * @param assumptions hipóteses declaradas
 * @return solução completa; recusa nomeada para c negativo ou simbólico sem positividade declarada.
 */
std::optional<SolutionSet> exp_value_route(const Expression& equation, const Expression& var,
                                           const Expression& arg, const Expression& value,
                                           const Assumptions& assumptions,
                                           [[maybe_unused]] SolveDomain domain) {
  // Dobrar o valor antes do teste de literal: bindings textuais do REPL inserem
  // expressões não-avaliadas (solve(exp(x)==1+1) chegava como Add, não Rational).
  const Expression folded_value = expand(value);
  const auto literal = folded_value.try_rational();
  if (literal && literal->is_zero()) {
    TRACE_STEP("solve/exp_nonzero_rhs", equation, Expression(),
               "SOLV-F3: exp(A)=0 não tem solução em NENHUM domínio — exp nunca anula "
               "(prova de vacuidade, completa)");
    return closed_set({});
  }
  if (literal && literal->is_negative())
    return refuse_exp_log_route(
        equation,
        "SOLV-F3: exp(A)=c com c NEGATIVO literal: exp é positiva em toda parte real => "
        "ausencia nomeada (nao ha logaritmo real de negativo; nenhum valor publicado)");
  if (!literal && !assumptions.has_positive(folded_value))
    return refuse_exp_log_route(
        equation,
        "SOLV-F3: exp(A)=c com c SIMBOLICO sem positive(c) declarado: sinal indecidivel => "
        "ausencia nomeada (nunca valor silencioso sob hypothese nao declarada)");
  if (domain != SolveDomain::Real) {
    // Família completa sobre ℂ: A afim a1·x + a0 (a1, a0 ∈ ℚ, a1 ≠ 0) ⇒
    // x = (log(c) − a0 + 2πi·k)/a1, k ∈ ℤ — exp(log(c)+2πik) = c enumera
    // TODAS as raízes (mesmo padrão de exp_sum_route/injetividade).
    const auto coeffs = solver_detail::univariate_coeffs(arg, var, Assumptions{});
    if (coeffs && coeffs->size() == 2 && !(*coeffs)[1].is_zero()) {
      const Expression param = (var == symbol("k")) ? symbol("n") : symbol("k");
      const Expression period = number(2) * pi() * imaginary_unit() * param;
      SolutionSet family;
      family.solutions = wrap(var, {(make_fn(FnKind::Log, {folded_value}) -
                                     canon_rat_expr((*coeffs)[0]) + period) /
                                    canon_rat_expr((*coeffs)[1])});
      family.conditions = Assumptions{}.with(integer(param));
      if (!literal)
        family.conditions = merge_travel_conditions(
            family.conditions, traveling_symbol_hypotheses(assumptions, folded_value));
      family.status = SolveStatus::Complete;
      TRACE_STEP("solve/exp_value_route", equation, list({family.solutions.front()[0].to}),
                 "SOLV-F3 R1/Complex: exp(a1·x+a0)=c ⇒ (log(c)−a0+2πik)/a1, k∈ℤ (família completa)");
      return family;
    }
  }
  auto solved = affine_target_set(arg - make_fn(FnKind::Log, {folded_value}), var);
  if (!solved) return std::nullopt;
  if (!literal)
    solved->conditions = merge_travel_conditions(solved->conditions,
                                                 traveling_symbol_hypotheses(assumptions, folded_value));
  TRACE_STEP("solve/exp_value_route", equation, list({solved->solutions.front()[0].to}),
             "SOLV-F3 R1: exp(A)=c ⇒ A−log(c)=0 pelo grau-1 parametric_linear_root landed "
             "(positive(c) declarado viaja; c∈Q>0 decidido por aritmetica)");
  return solved;
}

/**
 * @details Resolve log(A) = c sob o log principal, exigindo positividade declarada de A para c simbólico e reduzindo a A − exp(c) = 0.
 * @param equation equação original
 * @param var variável
 * @param arg argumento A do logaritmo
 * @param value valor c do lado direito
 * @param assumptions hipóteses declaradas
 * @return solução completa com hipótese de domínio viajando quando simbólica; recusa nomeada sem positividade declarada.
 */
std::optional<SolutionSet> log_value_route(const Expression& equation, const Expression& var,
                                           const Expression& arg, const Expression& value,
                                           const Assumptions& assumptions, SolveDomain domain) {
  // Dobrar o valor antes do teste de literal (bindings textuais: log(x)==1+1).
  const Expression folded_value = expand(value);
  const bool literal_value = folded_value.try_rational().has_value();
  if (!literal_value && !assumptions.has_positive(arg)) {
    // [C-G03] Sob dominio Real o log principal e real: log(A)=c com c simbolico
    // resolve como A - exp(c) = 0 sob as condicoes publicadas real(c) e positive(A)
    // (c real e dominio do log viajam no conjunto; sem dominio real, recusa DEC-28).
    if (domain != SolveDomain::Real)
      return refuse_exp_log_route(
          equation,
          "SOLV-F3: log(A)=c com c SIMBOLICO sem positive(A) DECLARADO: o dominio do log e hipotese "
          "que precisa viajar (DEC-28 fatia-1) => ausencia nomeada, nunca valor sob dominio presumido");
    auto solved = affine_target_set(arg - make_fn(FnKind::Exp, {folded_value}), var);
    if (!solved) return std::nullopt;
    solved->conditions = Assumptions{}.with(real(folded_value)).with(positive(arg));
    TRACE_STEP("solve/log_value_route", equation, list({solved->solutions.front()[0].to}),
               "C-G03: log(A)=c sob Real => A-exp(c)=0 sob real(c) e positive(A) publicados");
    return solved;
  }
  auto solved = affine_target_set(arg - make_fn(FnKind::Exp, {folded_value}), var);
  if (!solved) return std::nullopt;
  if (!literal_value)
    solved->conditions = merge_travel_conditions(
        solved->conditions, traveling_symbol_hypotheses(assumptions, arg));
  TRACE_STEP("solve/log_value_route", equation, list({solved->solutions.front()[0].to}),
             "SOLV-F3 R3: log(A)=c ∧ positive(A) ⇒ A−exp(c)=0 (grau-1 landed; dominio do log "
             "viaja fiel em conditions — precedentes SLD-08.b)");
  return solved;
}

/**
 * @details Resolve uma diferença polinomial genuína de grau maior ou igual a 2 por enumeração polinomial, herdando status parcial e condições verbatim.
 * @param equation equação original
 * @param var variável
 * @param coeffs coeficientes da diferença
 * @param traveled hipóteses viajantes
 * @param options domínio, política de forma fechada e limites
 * @return raízes enumeradas; Unknown quando a enumeração é parcial.
 */
std::optional<SolutionSet> polynomial_difference_set(const Expression& equation,
                                                     const Expression& var,
                                                     const solver_detail::DensePoly& coeffs,
                                                     const Assumptions& traveled,
                                                     const SolveOptions& options) {
  (void)equation;   // só o canal de tracing consome (evapora quando SYMMATH_TRACE está off)
  const std::size_t trial_limit = static_cast<std::size_t>(
      std::max<long long>(options.limits.max_nodes, 64));
  const RootFinding found =
      find_roots(coeffs, var, options.domain, options.closed_form, trial_limit);
  if (found.failure != FailureKind::None) return failed_set(found.failure);
  SolutionSet solved = closed_set(wrap(var, found.roots));
  if (found.partial) solved.status = SolveStatus::Unknown;   // parcialidade herdada, nunca promovida
  solved.conditions = merge_travel_conditions(solved.conditions, traveled);
  TRACE_STEP("solve/injectivity_poly_difference", equation, Expression(),
             "DEC-37: injetividade colapsa para g−h polinomial genuíno — conjunto completo "
             "enumera pelo machinery poly existente (status/conditions herdados verbatim)");
  return solved;
}

/**
 * @details Coleta as hipóteses de positividade declaradas sobre os dois argumentos de um log, para viajar com a solução de injetividade.
 * @param assumptions hipóteses declaradas
 * @param arg_a primeiro argumento
 * @param arg_b segundo argumento
 * @return hipóteses viajantes quando ambos os positivos são declarados; nullopt caso contrário.
 */
std::optional<Assumptions> log_domain_travel(const Assumptions& assumptions,
                                             const Expression& arg_a, const Expression& arg_b) {
  if (!assumptions.has_positive(arg_a) || !assumptions.has_positive(arg_b)) return std::nullopt;
  Assumptions traveled;
  traveled = merge_travel_conditions(traveled, traveling_symbol_hypotheses(assumptions, arg_a));
  traveled = merge_travel_conditions(traveled, traveling_symbol_hypotheses(assumptions, arg_b));
  return traveled;
}

/**
 * @details Resolve casos degenerados de diferença racional com prova: identidade quando A ≡ B e vazio provado quando a diferença é constante não nula.
 * @param equation equação original
 * @param coeffs coeficientes opcionais da diferença
 * @param traveled hipóteses viajantes
 * @return identidade ou vazio provado; nullopt para diferença genuína de grau maior ou igual a 1.
 */
std::optional<SolutionSet> rational_degenerate_set(
    const Expression& equation,
    const std::optional<solver_detail::DensePoly>& coeffs, const Assumptions& traveled) {
  if (!coeffs) return std::nullopt;
  if (coeffs->empty()) {   // A ≡ B: todo x satisfaz (sem canal de família — SOLV-D1)
    SolutionSet identity = identity_system_set({equation});
    identity.conditions = merge_travel_conditions(identity.conditions, traveled);
    TRACE_STEP("solve/injectivity_identity", equation, Expression(),
               "SOLV-F3: injetividade colapsa A−B≡0 — identidade sob as hypothesis viajantes");
    return identity;
  }
  if (coeffs->size() == 1) {   // diferença CONSTANTE ≠ 0: A≠B ⇒ vazio PROVAado
    SolutionSet empty = closed_set({});
    empty.conditions = traveled;
    TRACE_STEP("solve/injectivity_constant_gap", equation, Expression(),
               "SOLV-F3: A−B constante ≠ 0 — injetividade separa os lados: PROVA de conjunto "
               "vazio (complete; hypothesis de dominio se houver viajam)");
    return empty;
  }
  return std::nullopt;
}

/**
 * @details Publica a família complexa de injetividade para diferença afim, quadrática ou cúbica depressa com p = 0, parametrizada por k inteiro com período dado.
 * @param equation equação original
 * @param var variável
 * @param coeffs coeficientes da diferença
 * @param period período do núcleo da função
 * @return família completa parametrizada por k; nullopt para cúbica com p não nulo ou outra forma.
 */
std::optional<SolutionSet> exp_complex_family([[maybe_unused]] const Expression& equation, const Expression& var,
                                              const solver_detail::DensePoly& coeffs,
                                              const Expression& period) {
  const Expression param = (var == symbol("k")) ? symbol("n") : symbol("k");
  if (coeffs.size() == 2 && !coeffs[1].is_zero()) {
    const auto quotient = canon_rat_div(coeffs[0], coeffs[1]);
    if (!quotient) return std::nullopt;
    const Expression base = canon_rat_expr(canon_rat_neg(*quotient));
    const Expression step = (period * param) / canon_rat_expr(coeffs[1]);
    SolutionSet family;
    family.solutions = wrap(var, {base + step});
    family.conditions = Assumptions{}.with(integer(param));
    family.status = SolveStatus::Complete;   // rede 2πiℤ/c1 enumera TODAS as raízes sobre ℂ
    TRACE_STEP("solve/injectivity_exp_complex", equation, list({family.solutions.front()[0].to}),
               "SOLV-F3 R2/Complex: exp(A)=exp(B) afim ⇒ raiz + 2πi·k/c1 (núcleo do exp sobre ℂ)");
    return family;
  }
  if (coeffs.size() == 3 && !coeffs[2].is_zero()) {
    const Expression a = canon_rat_expr(coeffs[2]);
    const Expression b = canon_rat_expr(coeffs[1]);
    const Expression c_shifted = canon_rat_expr(coeffs[0]) - period * param;
    const Expression discriminant = b * b - number(4) * a * c_shifted;
    const Expression half = canon_rat_expr(Rational(1, 2));
    const Expression root = (-b + (discriminant ^ half)) / (number(2) * a);
    const Expression root_neg = (-b - (discriminant ^ half)) / (number(2) * a);
    SolutionSet family;
    family.solutions = wrap(var, {root, root_neg});
    family.conditions = Assumptions{}.with(integer(param));
    family.status = SolveStatus::Complete;   // Bhaskara em k enumera as duas raízes p/ cada k
    TRACE_STEP("solve/injectivity_exp_complex_quad", equation,
               list({family.solutions.front()[0].to}),
               "SOLV-F3 R2/Complex: exp(A)=exp(B) quadrática ⇒ Bhaskara com c−2πik (núcleo do exp)");
    return family;
  }
  /* [B3] Cúbica deprimida com p == 0 (x = t − shift ⇒ t³ + q' = 0, q' = q − period·k/a):
   * as três raízes são ω^j·(−q')^(1/3) com ω = e^{2πi/3} — enumeração EXATA via raiz cúbica
   * principal vezes as raízes da unidade. Somente p==0: para p≠0, Cardano com ramos principais
   * pode trocar de folha (u·v ≠ −p/3) e publicar raiz errada — segue recusa nomeada. */
  if (coeffs.size() == 4 && !coeffs[3].is_zero()) {
    const auto form = depress_cubic(coeffs);
    if (!form || !form->p.is_zero()) return std::nullopt;
    const Expression a = canon_rat_expr(coeffs[3]);
    const Expression shift = canon_rat_expr(form->shift);
    const Expression base = calc_detail::fold_exact(make_add(
        {canon_rat_expr(canon_rat_neg(form->q)), period * param / a}));
    const Expression cube_root = make_pow(base, rational(1, 3));
    const Expression sqrt3 = make_pow(number(3), rational(1, 2));
    // omega = -1/2 ± i*sqrt(3)/2 (complex_number toma o COEFICIENTE de i): sqrt(3) puro
    // daria módulo sqrt(13)/2 e omega^3 != 1. Mesmo erro que parametric_cubic_set corrigiu.
    const Expression omega = complex_number(rational(-1, 2),
                                            calc_detail::fold_exact(make_mul({rational(1, 2), sqrt3})));
    const Expression omega_sq = complex_number(rational(-1, 2),
                                               calc_detail::fold_exact(make_mul({rational(-1, 2), sqrt3})));
    SolutionSet family;
    family.solutions = wrap(var, {calc_detail::fold_exact(cube_root - shift),
                                  calc_detail::fold_exact(omega * cube_root - shift),
                                  calc_detail::fold_exact(omega_sq * cube_root - shift)});
    family.conditions = Assumptions{}.with(integer(param));
    family.status = SolveStatus::Complete;
    TRACE_STEP("solve/injectivity_exp_complex_cubic_p0", equation,
               list({family.solutions.front()[0].to}),
               "B3: exp(A)=exp(B) cúbica deprimida p=0 ⇒ ω^j·(−q−2πik/a)^(1/3) − shift, k∈ℤ");
    return family;
  }
  return std::nullopt;
}

/**
 * @details Resolve f(A) = f(B) por injetividade de exp ou log, tratando degenerados, famílias complexas por período e diferenças polinomiais genuínas.
 * @param equation equação original
 * @param var variável
 * @param arg_a argumento f(A)
 * @param arg_b argumento f(B)
 * @param assumptions hipóteses declaradas
 * @param options domínio, política de forma fechada e limites
 * @param log_injection se a função é log
 * @return conjunto de soluções da injetividade; recusa nomeada quando a forma está fora da fatia.
 */
std::optional<SolutionSet> injectivity_route(const Expression& equation, const Expression& var,
                                             const Expression& arg_a, const Expression& arg_b,
                                             const Assumptions& assumptions,
                                             const SolveOptions& options, bool log_injection) {
  const Expression difference = arg_a - arg_b;
  const auto coeffs = solver_detail::univariate_coeffs(difference, var, Assumptions{});
  Assumptions traveled;
  if (!log_injection) {
    // Casos degenerados (A≡B identidade; A−B constante ≠ 0 ⇒ vazio) valem em qualquer domínio.
    if (const auto degenerate = rational_degenerate_set(equation, coeffs, traveled))
      return *degenerate;
    // [C-G03] exp(trig(A)) == exp(trig(B)) na incógnita: sem forma fechada em k na
    // inversa circular (ex.: exp(sin(x)) == exp(sin(1))). Recusa nomeada ANTES das
    // rotas afim/polimial e ANTES do fallback de raízes-parciais (que publicaria
    // só x=1 sob Real, incompleto). Casos degenerados acima já saíram.
    if (is_circular_call(arg_a) && is_circular_call(arg_b) &&
        (mentions(arg_a, var) || mentions(arg_b, var)))
      return refuse_exp_trig_kernel(equation);
    if (options.domain != SolveDomain::Real) {
      if (coeffs) {
        if (const auto family =
                exp_complex_family(equation, var, *coeffs, number(2) * pi() * imaginary_unit()))
          return *family;
      }
      return refuse_exp_log_route(
          equation,
          "SOLV-F3: injetividade exp(A)=exp(B) com diferença não-afim sob Complex: o núcleo "
          "2·pi·k exige raízes em k => ausência nomeada (fatia afim fechada; demais ficam fora)");
    }
  } else {
    const auto domain = log_domain_travel(assumptions, arg_a, arg_b);
    if (!domain)
      return refuse_exp_log_route(
          equation,
          "SOLV-F3: log(A)=log(B) sem positive(A)∧positive(B) declarados: a injecao do log "
          "exige dominio => ausencia nomeada (DEC-09 coerencia: sem hypothesis nao colapsa)");
    traveled = *domain;
    if (const auto degenerate = rational_degenerate_set(equation, coeffs, traveled))
      return *degenerate;
  }
  if (coeffs && coeffs->size() >= 2)
    return polynomial_difference_set(equation, var, *coeffs, traveled, options);   // DEC-37
  auto solved = affine_target_set(difference, var);
  if (!solved) return std::nullopt;
  solved->conditions = merge_travel_conditions(solved->conditions, traveled);
  TRACE_STEP("solve/injectivity_route", equation, list({solved->solutions.front()[0].to}),
             "SOLV-F3 R2/R4: f(A)=f(B) com f injective no contexto declarado ⇒ A=B pelo "
             "grau-1 parametric_linear_root landed");
  return solved;
}

// Rota lateral de exp/log: se o RHS é o próprio Fn, injeta (injectivity_route); senão exige
// RHS livre da incógnita e delega à rota de valor. Só diferem o kind, o flag log_injection e
// a rota de valor (pré-condições distintas — mantidas separadas). Único esqueleto.
using ValueRoute = std::optional<SolutionSet> (*)(const Expression&, const Expression&,
                                                  const Expression&, const Expression&,
                                                  const Assumptions&, SolveDomain);
/**
 * @details Despacha um lado com função externa: quando o outro lado tem a mesma função, aplica injetividade; quando o outro lado não menciona a incógnita, aplica a rota de valor.
 * @param equation equação original
 * @param var variável
 * @param lhs lado com a função externa
 * @param rhs lado oposto
 * @param assumptions hipóteses declaradas
 * @param options domínio, política de forma fechada e limites
 * @param kind família exp ou log
 * @param log_injection se a função é log
 * @param value_route rota de valor a aplicar
 * @return resultado da injetividade ou da rota de valor; nullopt quando o lado oposto menciona a incógnita.
 */
std::optional<SolutionSet> outer_fn_side_route(const Expression& equation, const Expression& var,
                                               const Expression& lhs, const Expression& rhs,
                                               const Assumptions& assumptions,
                                               const SolveOptions& options, FnKind kind,
                                               bool log_injection, ValueRoute value_route) {
  if (is_outer_fn(rhs, kind))
    return injectivity_route(equation, var, ast_arg_at(lhs, 0), ast_arg_at(rhs, 0), assumptions, options,
                             log_injection);
  if (mentions(rhs, var)) return std::nullopt;   // RHS com a incógnita: fora da fatia
  return value_route(equation, var, ast_arg_at(lhs, 0), rhs, assumptions, options.domain);
}

/**
 * @details Roteia um lado exp(A) para injetividade quando o outro lado também é exponencial, e para a rota de valor exp(A) = c caso contrário.
 * @param equation equação original
 * @param var variável
 * @param lhs lado exponencial
 * @param rhs lado oposto
 * @param assumptions hipóteses declaradas
 * @param options domínio, política de forma fechada e limites
 * @return resultado da injetividade exponencial ou da rota de valor.
 */
std::optional<SolutionSet> exp_side_route(const Expression& equation, const Expression& var,
                                          const Expression& lhs, const Expression& rhs,
                                          const Assumptions& assumptions,
                                          const SolveOptions& options) {
  return outer_fn_side_route(equation, var, lhs, rhs, assumptions, options, FnKind::Exp, false,
                             &exp_value_route);
}

/**
 * @details Roteia um lado log(A) para injetividade quando o outro lado também é logaritmo, e para a rota de valor log(A) = c caso contrário.
 * @param equation equação original
 * @param var variável
 * @param lhs lado logarítmico
 * @param rhs lado oposto
 * @param assumptions hipóteses declaradas
 * @param options domínio, política de forma fechada e limites
 * @return resultado da injetividade logarítmica ou da rota de valor.
 */
std::optional<SolutionSet> log_side_route(const Expression& equation, const Expression& var,
                                          const Expression& lhs, const Expression& rhs,
                                          const Assumptions& assumptions,
                                          const SolveOptions& options) {
  return outer_fn_side_route(equation, var, lhs, rhs, assumptions, options, FnKind::Log, true,
                             &log_value_route);
}

/**
 * @details Decide a equação 1^n = c por aritmética: identidade para c = 1, vazio provado para c literal diferente de 1 e recusa nomeada para c simbólico sem declaração.
 * @param equation equação original
 * @param value valor c do lado direito
 * @return identidade, vazio provado ou recusa nomeada.
 */
std::optional<SolutionSet> power_unit_base_set(const Expression& equation,
                                               const Expression& value) {
  const auto literal = value.try_rational();
  if (!literal)
    return refuse_exp_log_route(
        equation,
        "SOLV-F3 fatia-2: 1^n=c com c SIMBOLICO sem declaracao: 1^n identicamente 1 logo a "
        "decisao exige c==1, indecidivel por contrato no-inference => ausencia nomeada");
  if (literal->is_one()) {
    TRACE_STEP("solve/power_unit_identity", equation, Expression(),
               "SOLV-F3 fatia-2: 1^n=1 vale para todo expoente — identidade publicada como "
               "tautologia (SOLV-D1); proven_empty permanece false (ausencia != identidade)");
    return identity_system_set({equation});
  }
  TRACE_STEP("solve/power_unit_gap", equation, Expression(),
             "SOLV-F3 fatia-2: 1^n ≡ 1 != c literal => conjunto vazio PROVADO por aritmetica "
             "(vale em qualquer dominio — nenhum ramo usa a base unidade)");
  return closed_set({});
}

/**
 * @details Decide casos do lado direito sob base positiva: zero é vazio provado; negativo e simbólico sem positividade declarada são recusas nomeadas.
 * @param equation equação original
 * @param value valor do lado direito
 * @param assumptions hipóteses declaradas
 * @return vazio provado ou recusa nomeada; nullopt para seguir ao fecho formal.
 */
std::optional<SolutionSet> power_rhs_decision(const Expression& equation, const Expression& value,
                                              const Assumptions& assumptions) {
  const auto literal = value.try_rational();
  if (literal && literal->is_zero()) {
    TRACE_STEP("solve/power_nonzero_range", equation, Expression(),
               "SOLV-F3 fatia-2: a^n=0 com positive(a)∧a!=1: potência de base positiva nunca "
               "anula ⇒ PROVA de conjunto vazio (qualquer dominio)");
    return closed_set({});
  }
  if (literal && literal->is_negative())
    return refuse_exp_log_route(
        equation,
        "SOLV-F3 fatia-2: a^n=c com c NEGATIVO literal e positive(a)∧a!=1: imagem de a^n esta "
        "em (0,+inf) em toda parte real => ausencia nomeada (nenhum valor publicado)");
  if (!literal && !assumptions.has_positive(value))
    return refuse_exp_log_route(
        equation,
        "SOLV-F3 fatia-2: a^n=c com c SIMBOLICO sem positive(c) declarado: sinal indecidivel => "
        "ausencia nomeada (hypothese nao declarada nunca publica valor — corpus adversarial)");
  return std::nullopt;
}

/**
 * @details Resolve a^u = a^v por injetividade de potência, com gates de base 1, 0 ou negativa e de positividade simbólica declarada, e famílias complexas por período 2πi/ln(a).
 * @param equation equação original
 * @param var variável
 * @param base base a
 * @param exponent expoente u
 * @param rhs_exponent expoente v
 * @param assumptions hipóteses declaradas
 * @param options domínio, política de forma fechada e limites
 * @return conjunto de soluções da injetividade; recusa nomeada para base fora do escopo.
 */
std::optional<SolutionSet> power_injectivity_route(const Expression& equation, const Expression& var,
                                                   const Expression& base, const Expression& exponent,
                                                   const Expression& rhs_exponent,
                                                   const Assumptions& assumptions,
                                                   const SolveOptions& options) {
  const auto base_literal = base.try_rational();
  Assumptions traveled;
  if (base_literal) {
    if (base_literal->is_zero() || base_literal->is_negative())
      return refuse_exp_log_route(
          equation,
          "SOLV-F3: a^u==a^v com base literal 0 ou negativa: domínio multivalorado => "
          "recusa nomeada (mesmos gates da rota de valor)");
    if (base_literal->is_one()) return identity_system_set({equation});   // 1^u ≡ 1^v ≡ 1
  } else {
    if (!assumptions.has_positive(base) || !assumptions.has_nonzero(base - number(1)))
      return refuse_exp_log_route(
          equation,
          "SOLV-F3: a^u==a^v com base SIMBOLICA exige positive(a)∧nonzero(a-1) DECLARADOS "
          "(mesmo contrato da rota de valor; nada inferido)");
    traveled = merge_travel_conditions(traveled, traveling_symbol_hypotheses(assumptions, base));
    traveled = merge_travel_conditions(
        traveled, Assumptions({detail::nonzero_canonical(base - number(1))}));
  }
  const Expression difference = exponent - rhs_exponent;
  const auto coeffs = solver_detail::univariate_coeffs(difference, var, Assumptions{});
  if (const auto degenerate = rational_degenerate_set(equation, coeffs, traveled))
    return *degenerate;
  if (options.domain != SolveDomain::Real) {
    if (coeffs) {
      const Expression period =
          (number(2) * pi() * imaginary_unit()) / make_fn(FnKind::Log, {base});
      if (const auto family = exp_complex_family(equation, var, *coeffs, period)) return *family;
    }
    return refuse_exp_log_route(
        equation,
        "SOLV-F3: a^u==a^v com diferença não-afim/quadrática sob Complex: raízes em "
        "period·k fora desta fatia => ausência nomeada");
  }
  if (coeffs && coeffs->size() >= 2)
    return polynomial_difference_set(equation, var, *coeffs, traveled, options);
  auto solved = affine_target_set(difference, var);
  if (!solved) return std::nullopt;
  solved->conditions = merge_travel_conditions(solved->conditions, traveled);
  return solved;
}

/**
 * @details Resolve a^n = c com expoente afim na variável, tratando injetividade quando o outro lado é potência da mesma base e recusando bases 0, 1 ou negativas fora dos casos decididos por aritmética.
 * @param equation equação original
 * @param var variável
 * @param lhs lado a^n
 * @param rhs lado direito
 * @param assumptions hipóteses declaradas
 * @param options domínio, política de forma fechada e limites
 * @return solução completa sob gates de base; recusa nomeada para base fora do escopo.
 */
std::optional<SolutionSet> power_value_route(const Expression& equation, const Expression& var,
                                             const Expression& lhs, const Expression& rhs,
                                             const Assumptions& assumptions,
                                             const SolveOptions& options) {
  const Expression base = ast_arg_at(lhs, 0);
  const Expression exponent = ast_arg_at(lhs, 1);
  // RHS Pow da MESMA base: injetividade a^u==a^v (antes do gate de RHS livre da incógnita:
  // ambos os expoentes podem conter var).
  if (rhs.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(rhs) == 2 &&
      expr_equal(ast_arg_at(rhs, 0), base))
    return power_injectivity_route(equation, var, base, exponent, ast_arg_at(rhs, 1), assumptions,
                                   options);
  // Fora da fatia: RHS com a incógnita ou expoente constante (igualdade numérica, não exponencial).
  if (mentions(rhs, var) || !mentions(exponent, var)) return std::nullopt;
  const auto base_literal = base.try_rational();
  // Base Euler e: constante positiva conhecida (log(e)=1 por definição) —
  // modo canônico escreve exp como e^(...); aceitar sem hipótese declarada.
  const bool is_euler_base = is_constant_named(base, "e");
  if (base_literal) {
    if (base_literal->is_zero())
      return refuse_exp_log_route(
          equation,
          "SOLV-F3 fatia-2: 0^n=c: dominio de 0^n depende do sinal do expoente (0 para n>0, "
          "indefinido para n<0, indeterminado em 0) => recusa nomeada; sem hypothesis sobre n "
          "nao ha fecho nem familia publicavel");
    if (base_literal->is_one()) return power_unit_base_set(equation, rhs);
    if (base_literal->is_negative())
      return refuse_exp_log_route(
          equation,
          "SOLV-F3 fatia-2: base RACIONAL NEGATIVA: (-b)^n e multivalorado fora dos inteiros "
          "(classe S1: fronteira e o sinal da base) => ausencia nomeada, jamais ramos fabricados");
  } else if (!is_euler_base && (!assumptions.has_positive(base) ||
             !assumptions.has_nonzero(base - number(1)))) {
    return refuse_exp_log_route(
        equation,
        "SOLV-F3 fatia-2: a^n=c com base SIMBOLICA exige positive(a)∧nonzero(a-1) DECLARADOS: "
        "positive garante imagem em (0,+inf), a!=1 garante log(a)!=0 na divisao => ausencia "
        "nomeada (contrato DEC-28; nenhuma inferencia de nonzero/real puros)");
  }
  if (const auto decided = power_rhs_decision(equation, rhs, assumptions)) return *decided;
  if (options.domain != SolveDomain::Real) {
    // Família completa sobre ℂ: expoente afim a1·x+a0 (a1 ∈ ℚ≠0) e c literal
    // positivo ⇒ x = (log(c)−a0+2πik)/ (a1·log(a)) — exp(log(c)+2πik)=c
    // enumera todas as raízes (mesmo padrão de exp_value_route).
    const auto rhs_literal = rhs.try_rational();
    const auto coeffs = solver_detail::univariate_coeffs(exponent, var, Assumptions{});
    if (rhs_literal && rhs_literal->sign() > 0 && coeffs && coeffs->size() == 2 &&
        !(*coeffs)[1].is_zero()) {
      const Expression param = (var == symbol("k")) ? symbol("n") : symbol("k");
      const Expression period = number(2) * pi() * imaginary_unit() * param;
      SolutionSet family;
      const Expression log_base = is_euler_base ? number(1) : make_fn(FnKind::Log, {base});
      family.solutions = wrap(var, {(make_fn(FnKind::Log, {rhs}) - canon_rat_expr((*coeffs)[0]) +
                                     period) /
                                    (canon_rat_expr((*coeffs)[1]) * log_base)});
      family.conditions = Assumptions{}.with(integer(param));
      family.status = SolveStatus::Complete;
      TRACE_STEP("solve/power_value_route", equation, list({family.solutions.front()[0].to}),
                 "SOLV-F3 fatia-2/Complex: a^(a1·x+a0)=c ⇒ família (log(c)−a0+2πik)/(a1·log(a)), k∈ℤ");
      return family;
    }
  }
  const Expression target = make_fn(FnKind::Log, {rhs}) /
                             (is_euler_base ? number(1) : make_fn(FnKind::Log, {base}));
  auto solved = affine_target_set(exponent - target, var);
  if (!solved) return std::nullopt;   // leitura paramétrica fora do grau-1: fluxo legado intacto
  Assumptions traveled;
  if (!base_literal) {
    traveled = merge_travel_conditions(traveled, traveling_symbol_hypotheses(assumptions, base));
    traveled = merge_travel_conditions(
        traveled, Assumptions({detail::nonzero_canonical(base - number(1))}));
  }
  if (!rhs.try_rational())
    traveled = merge_travel_conditions(traveled, traveling_symbol_hypotheses(assumptions, rhs));
  solved->conditions = merge_travel_conditions(solved->conditions, traveled);
  TRACE_STEP("solve/power_value_route", equation, list({solved->solutions.front()[0].to}),
             "SOLV-F3 fatia-2 R5: a^n=c sob positive(a)∧nonzero(a-1) => n-log(c)/log(a)=0 pelo "
             "grau-1 parametric_linear_root landed (bases racionais decididas por aritmetica; "
             "hipoteses simbolicas viajam em conditions)");
  return solved;
}

/**
 * @details Resolve exp(A) + exp(−A) = c com A afim de coeficientes racionais, usando Bhaskara em t = exp(A) para família complexa com período 2πik e prova de vazio real para c menor que 2.
 * @param equation equação original
 * @param var variável
 * @param lhs lado esquerdo com a soma
 * @param rhs valor c do lado direito
 * @param options domínio e limites
 * @return família completa sob Complex; raízes reais únicas sob domínio real; nullopt para c simbólico ou A não afim.
 */
std::optional<SolutionSet> exp_sum_route([[maybe_unused]] const Expression& equation, const Expression& var,
                                         const Expression& lhs, const Expression& rhs,
                                         const SolveOptions& options) {
  std::vector<Expression> terms;
  canon_flatten(lhs, identity_of(AlgebraicNodeType::Add), terms);
  if (terms.size() != 2 || mentions(rhs, var)) return std::nullopt;
  const Expression* exp_a = nullptr;
  const Expression* exp_b = nullptr;
  if (is_outer_fn(terms[0], FnKind::Exp) && is_outer_fn(terms[1], FnKind::Exp)) {
    exp_a = &terms[0];
    exp_b = &terms[1];
  } else {
    return std::nullopt;
  }
  const Expression arg_a = ast_arg_at(*exp_a, 0);
  const Expression arg_b = ast_arg_at(*exp_b, 0);
  // exp_b deve ser exp(−arg_a): prova por expand(arg_a + arg_b) ≡ 0 (forma canonica de −A).
  if (expand(make_add({arg_a, arg_b})) != number(0)) return std::nullopt;
  const auto coeffs = solver_detail::univariate_coeffs(arg_a, var, Assumptions{});
  if (!coeffs || coeffs->size() != 2 || (*coeffs)[1].is_zero()) return std::nullopt;   // A afim
  const Expression slope = canon_rat_expr((*coeffs)[1]);
  const auto c_literal = rhs.try_rational();
  if (!c_literal) return std::nullopt;   // c simbolico: log(t_±) exigiria positive(c²−4) etc.
  const Rational disc = canon_rat_add(canon_rat_mul(*c_literal, *c_literal), Rational(-4));
  const Expression sqrt_disc = canon_rat_expr(disc) ^ canon_rat_expr(Rational(1, 2));
  const Expression t_plus = (rhs + sqrt_disc) / number(2);
  const Expression t_minus = (rhs - sqrt_disc) / number(2);
  const Expression intercept = canon_rat_expr((*coeffs)[0]);
  if (options.domain != SolveDomain::Real) {
    const Expression param = (var == symbol("k")) ? symbol("n") : symbol("k");
    const Expression period = number(2) * pi() * imaginary_unit() * param;
    SolutionSet family;
    if (disc.is_zero())   // c=±2: t único (raiz dupla) — um gerador basta
      family.solutions = wrap(var, {(make_fn(FnKind::Log, {t_plus}) + period - intercept) / slope});
    else
      family.solutions = wrap(var, {(make_fn(FnKind::Log, {t_plus}) + period - intercept) / slope,
                                    (make_fn(FnKind::Log, {t_minus}) + period - intercept) / slope});
    family.conditions = Assumptions{}.with(integer(param));
    family.status = SolveStatus::Complete;
    return family;
  }
  if (c_literal->is_negative() || c_literal->is_zero() || *c_literal < Rational(2)) {
    SolutionSet empty;
    empty.status = SolveStatus::Complete;   // prova: t>0 exige c≥2 (ver cabecalho)
    return empty;
  }
  // c ≥ 2: dois ramos reais positivos (t_± > 0); A = log(t_±) unico por ramo.
  SolutionSet solved = closed_set(wrap(var, {(make_fn(FnKind::Log, {t_plus}) - intercept) / slope,
                                             (make_fn(FnKind::Log, {t_minus}) - intercept) / slope}));
  return solved;
}

/**
 * @details Lê coeficientes afins em expressões livres da variável: (slope, intercepto) com slope não nulo, aceitando somas e produtos com um único fator carregando a variável.
 * @param expr expressão a ler
 * @param var variável
 * @return par (slope, intercepto); nullopt para forma não afim.
 */
std::optional<std::pair<Expression, Expression>> affine_expr_coeffs(const Expression& expr,
                                                                    const Expression& var) {
  if (!mentions(expr, var)) return std::make_pair(number(0), expr);
  if (expr_equal(expr, var)) return std::make_pair(number(1), number(0));
  if (expr.type() == identity_of(AlgebraicNodeType::Add)) {
    std::vector<Expression> terms;
    canon_flatten(expr, identity_of(AlgebraicNodeType::Add), terms);
    Expression slope = number(0), intercept = number(0);
    for (const Expression& term : terms) {
      const auto part = affine_expr_coeffs(term, var);
      if (!part) return std::nullopt;
      slope = calc_detail::fold_exact(make_add({slope, part->first}));
      intercept = calc_detail::fold_exact(make_add({intercept, part->second}));
    }
    return std::make_pair(slope, intercept);
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors;
    canon_flatten(expr, identity_of(AlgebraicNodeType::Mul), factors);
    const Expression* var_factor = nullptr;
    Expression const_product = number(1);
    for (const Expression& factor : factors) {
      if (mentions(factor, var)) {
        if (var_factor) return std::nullopt;   // mais de um fator com var: não-afim
        var_factor = &factor;
      } else {
        const_product = calc_detail::fold_exact(make_mul({const_product, factor}));
      }
    }
    if (!var_factor) return std::nullopt;
    const auto part = affine_expr_coeffs(*var_factor, var);
    if (!part) return std::nullopt;
    return std::make_pair(calc_detail::fold_exact(make_mul({const_product, part->first})),
                          calc_detail::fold_exact(make_mul({const_product, part->second})));
  }
  return std::nullopt;
}

/**
 * @details Resolve log(a·x + b) = c·x + d e exp(a·x + b) = c·x + d pela função de Lambert, publicando o ramo principal W₀ e, sob Complex, também W₋₁, com status desconhecido.
 * @param equation equação original
 * @param var variável
 * @param lhs lado com log ou exp afim
 * @param rhs lado afim
 * @param options domínio
 * @param is_log se a função externa é log
 * @return raízes em termos de W; nullopt para coeficientes afins ausentes ou nulos.
 */
std::optional<SolutionSet> lambert_route([[maybe_unused]] const Expression& equation, const Expression& var,
                                         const Expression& lhs, const Expression& rhs,
                                         const SolveOptions& options, bool is_log) {
  const auto arg_coeffs = affine_expr_coeffs(ast_arg_at(lhs, 0), var);
  const auto rhs_coeffs = affine_expr_coeffs(rhs, var);
  if (!arg_coeffs || !rhs_coeffs) return std::nullopt;
  const Expression A = arg_coeffs->first, B = arg_coeffs->second;
  const Expression C = rhs_coeffs->first, D = rhs_coeffs->second;
// REVIEW(contract)[likely]: symbolic A or C can be zero, but only literal zero is rejected and no nonzero(A)/nonzero(C) condition is published; expected publish those conditions or refuse.
  if (A.is_null() || B.is_null() || C.is_null() || D.is_null() ||
      expr_equal(A, number(0)) || expr_equal(C, number(0)))
    return std::nullopt;
  Expression w_arg;
  Expression root;
  if (is_log) {
    w_arg = (-C / A) * make_fn(FnKind::Exp, {D - (C / A) * B});
    root = -make_fn(FnKind::LambertW, {w_arg}) / C;
    if (!expr_equal(B, number(0))) root = root - B / A;
  } else {
    w_arg = (-A / C) * make_fn(FnKind::Exp, {B - (A / C) * D});
    root = -make_fn(FnKind::LambertW, {w_arg}) / A;
    if (!expr_equal(D, number(0))) root = root - D / C;
  }
  std::vector<Expression> roots{root};
  // Segundo ramo W_−1: sobre ℂ é raiz genuína; sob Real só existe quando
  // w_arg ∈ [−1/e, 0) — publicar com a guarda no conjunto (C-G03), sem
  // inferir faixa de w_arg simbólico.
  {
    Expression root_m1 = is_log ? -make_fn(FnKind::LambertWm1, {w_arg}) / C
                                : -make_fn(FnKind::LambertWm1, {w_arg}) / A;
    if (is_log && !expr_equal(B, number(0))) root_m1 = root_m1 - B / A;
    if (!is_log && !expr_equal(D, number(0))) root_m1 = root_m1 - D / C;
    // Ponto de ramificação (w_arg = −1/e): W_0 e W_−1 coincidem, logo as duas
    // formas dobram para a MESMA raiz — publicar uma só (senão o mesmo valor
    // aparece duplicado na lista de resultados).
    if (!expr_equal(simplify(root), simplify(root_m1))) {
      roots.push_back(root_m1);
      if (options.domain == SolveDomain::Real) {
        SolutionSet guarded = closed_set(wrap(var, roots));
        guarded.conditions = Assumptions{}
                                 .with(greater(w_arg,
                                                make_mul({number(-1), make_fn(FnKind::Exp, {number(-1)})})))
                                 .with(less(w_arg, number(0)));
        guarded.status = SolveStatus::Unknown;
        return guarded;
      }
    }
  }
  SolutionSet solved = closed_set(wrap(var, roots));
  solved.status = SolveStatus::Unknown;   // réplicas complexas infinitas: completude não provada
  TRACE_STEP(is_log ? "solve/lambert_log_affine" : "solve/lambert_exp_affine", equation,
             list({root}), "LAMBERT: log/exp afim vs afim ⇒ ramo principal W_0 (demais ramos fora)");
  return solved;
}

/**
 * @details Porta única do roteador exp/log/potência sobre uma equação simples, despachando por função externa do lado esquerdo e rebaixando completude fora de domínio real quando não há família parametrizada.
 * @param equation equação a rotear
 * @param var variável
 * @param assumptions hipóteses declaradas
 * @param options domínio, política de forma fechada e limites
 * @return conjunto de soluções quando uma rota se aplica; nullopt para formas fora das rotas.
 */
std::optional<SolutionSet> exp_log_equation_set(const Expression& equation, const Expression& var,
                                                const Assumptions& assumptions,
                                                const SolveOptions& options) {
  if (ast_arg_count(equation) != 2) return std::nullopt;
  const Expression lhs = ast_arg_at(equation, 0);
  const Expression rhs = ast_arg_at(equation, 1);
  std::optional<SolutionSet> routed;
  if (lhs.type() == identity_of(AlgebraicNodeType::Add))
    routed = exp_sum_route(equation, var, lhs, rhs, options);   // exp(A)+exp(−A)=c
  else if (is_outer_fn(lhs, FnKind::Exp)) {
    routed = exp_side_route(equation, var, lhs, rhs, assumptions, options);
    if (!routed) routed = lambert_route(equation, var, lhs, rhs, options, false);
  } else if (is_outer_fn(lhs, FnKind::Log)) {
    routed = log_side_route(equation, var, lhs, rhs, assumptions, options);
    if (!routed) routed = lambert_route(equation, var, lhs, rhs, options, true);
  }
  else if (lhs.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(lhs) == 2)
    routed = power_value_route(equation, var, lhs, rhs, assumptions, options);   // [SOLV-F3 fatia-2]
  if (!routed.has_value()) return std::nullopt;
  SolutionSet solved = *routed;
  // Degradação Complete→Unknown sob não-Real vale para rotas de VALOR (ex.: x=log(2) é o
  // ramo principal; as demais réplicas 2πik ficam fora). Famílias com integer(k) já
  // enumeram TODOS os ramos (ex.: exp(A)=exp(B) afim sob Complex) — completude preservada.
  // log(A)=c com c literal real também é COMPLETO sob ℂ: log principal é injetiva e
  // A=exp(c) é a única solução (assimetria real vs exp: exp tem núcleo 2πiℤ, log não).
  bool is_family = false;
  for (const Assumption& item : solved.conditions.items())
    if (item.kind == PredicateKind::Integer) is_family = true;
  const bool log_literal = is_outer_fn(lhs, FnKind::Log) &&
                           (rhs.try_rational().has_value() || expand(rhs).try_rational().has_value());
  if (!solved.solutions.empty() && solved.status == SolveStatus::Complete &&
      options.domain != SolveDomain::Real && !is_family && !log_literal)
    solved.status = SolveStatus::Unknown;
  return solved;
}

}  // namespace

/**
 * @details Resolve recusas do canon polinomial por Bhaskara paramétrico, dobras trigonométricas ou diagnóstico de ramo limitado, senão recusa honesta NotSupported.
 * @param refused diferenças recusadas pelo canon
 * @param var variável
 * @param assumptions hipóteses declaradas
 * @param options domínio, política de forma fechada e limites
 * @return conjunto de soluções ou diagnóstico de ramo limitado; NotSupported quando nada se aplica.
 */
SolutionSet refusal_solution(const std::vector<Expression>& refused, const Expression& var,
                             const Assumptions& assumptions, const SolveOptions& options) {
  const auto closed = parametric_refusal_set(refused, var, assumptions, options.domain);
  if (closed) return *closed;
  // F2 sub-lotes B+C+D ([follow-up dono]): as dobras trig NÃO dependem mais do domain Complex/Real.
  // Motivo medido e registrado: o adaptador chama solve() com o domínio PADRÃO (Complex), e o gate
  // antigo (só Real) deixava sin(2^(1/2)*x)==0 e irmãos CAÍREM em NotSupported mesmo com a machinery
  // pronta — read_symbolic_linear já aceita qualquer slope (√2 incluso) e cada pasta se autocerta
  // internamente (devolve nullopt quando não prova). Zeros de sin/cos/tan são os MESMES sobre ℂ
  // (kπ é real); famílias que exigem ramo ficam atrás das próprias checagens internas das pastas.
  if (refused.size() == 1) {
    const auto family =
        solver_detail::trig_family_solution(refused.front(), var, options.domain);
    if (family) return *family;
  }
  if (refused.size() == 1 && branch_ambiguous_add_equation(refused.front(), var)) {
    TRACE_STEP("solve/branch_limited", refused.front(), Expression(),
               "DEC-04=B: sin/cos/tan = c depende de ramo inverso + periodicidade: "
               "status BranchLimited sem publicar valores (hipoteses de intervalo destravam "
               "a prova no motor de identidades, nao aqui)");
    SolutionSet limited;
    limited.status = SolveStatus::BranchLimited;
    return limited;   // failure None por default; solutions vazio: ausência != prova de vazias
  }
  return failed_set(FailureKind::NotSupported);
}

/**
 * @details Publica raízes verificadas parcialmente por substituição exata em uma equação única, testando constantes da própria equação e um catálogo pequeno de valores, com status desconhecido.
 * @param equation equação a testar
 * @param var variável
 * @param options opções ignoradas
 * @return raízes verificadas quando ao menos um candidato zera exatamente; nullopt caso contrário.
 */
std::optional<SolutionSet> verified_partial_roots(const Expression& equation, const Expression& var,
                                                  const SolveOptions& options) {
  (void)options;
  if (ast_arg_count(equation) != 2) return std::nullopt;
  std::vector<Expression> candidates;
  const auto consider = [&](const Expression& c) {
    if (c.is_null() || expr_equal(c, var)) return;
    for (const Expression& existing : candidates)
      if (expr_equal(existing, c)) return;
    candidates.push_back(c);
  };
  std::function<void(const Expression&)> walk = [&](const Expression& node) {
    if (node.type() == identity_of(AtomicNodeType::Constant)) consider(node);
    for (std::size_t i = 0; i < ast_arg_count(node); ++i) walk(ast_arg_at(node, i));
  };
  walk(equation);
  for (const Expression& c : {number(0), number(1), number(-1), number(2), number(-2),
                              canon_rat_expr(Rational(1, 2)), canon_rat_expr(Rational(-1, 2)),
                              constant("e"), pi(), number(-1) * pi()})
    consider(c);
  const Expression difference = ast_arg_at(equation, 0) - ast_arg_at(equation, 1);
  std::vector<Expression> roots;
  for (const Expression& candidate : candidates) {
    const Expression value = substitute(difference, var, candidate);
    if (!value.is_null() && equivalent(value, number(0))) roots.push_back(candidate);
  }
  if (roots.empty()) return std::nullopt;
  SolutionSet partial = closed_set(wrap(var, roots));
  partial.status = SolveStatus::Unknown;   // parcial: completude não provada
  TRACE_STEP("solve/verified_partial", equation, list(roots),
             "SOLV-PARTIAL: raiz verificada por substituição exata; completude não provada (Unknown)");
  return partial;
}

/**
 * @details Resolve equações univariadas por normalização polinomial com deflação, tentando para equações únicas racional, zero-set de radicais, raízes com lado direito, exp/log e raízes verificadas parcialmente, senão recusas paramétricas.
 * @param equations equações a resolver
 * @param var variável
 * @param assumptions hipóteses declaradas
 * @param options domínio, política de forma fechada e limites
 * @return conjunto de soluções ou recusa nomeada.
 */
SolutionSet solve_single_unknown(const std::vector<Expression>& equations, const Expression& var,
                                 const Assumptions& assumptions, const SolveOptions& options) {
  std::vector<DensePoly> active;
  std::vector<Expression> refused;   // SLD-02: recusas do canon polinomial (candidatas parametricas)
  Expression expanded_difference;    // [SOLV-PREEXPAND] diferença expandida pendente p/ refused
  for (const Expression& equation : equations) {
    auto poly = normalize_equation(equation, var, assumptions);
    if (!poly && equations.size() == 1) {
      // [SOLV-PREEXPAND] Forma nao-canonizavel pode ser polinomial apos expand:
      // (√2·x)^2-1 nao entra no canon (fator 2^(1/2)), mas expand distribui a
      // potencia inteira sobre o produto -> 2x²-1. expand é preservador de
      // semantica (contrato da API); sistemas multi-equacao mantem o fluxo legado.
      // expand() não desce em relações (Logic::Relation cai no default), logo os lados
      // são expandidos separadamente e a igualdade remontada.
      if (is_equation(equation) && ast_arg_count(equation) == 2) {
        const Expression lhs = expand(ast_arg_at(equation, 0), assumptions);
        const Expression rhs = expand(ast_arg_at(equation, 1), assumptions);
        if (lhs != ast_arg_at(equation, 0) || rhs != ast_arg_at(equation, 1)) {
          poly = normalize_equation(cond_equal(lhs, rhs), var, assumptions);
          // Sem canon mesmo expandido, a Bhaskara paramétrica pode fechar a diferença
          // EXPANDIDA (coeficientes radicais, ex.: 3x²+2√3·x) — empurra-se ela, não a crua.
          if (!poly) expanded_difference = lhs - rhs;
        }
      }
    }
    if (!poly) {   // parametrica/transcendental: adiado para a camada quadratica parametrica abaixo
      refused.push_back(expanded_difference.is_null()
                            ? ast_arg_at(equation, 0) - ast_arg_at(equation, 1)
                            : expanded_difference);
      expanded_difference = Expression();
      continue;
    }
    if (!poly->empty()) active.push_back(*poly);   // 0 = 0 nao impoe restricao
  }
  if (!refused.empty()) {
    if (!active.empty()) return failed_set(FailureKind::NotSupported);
    // [F1-1 sub-lote POLY] Equações RACIONAIS simples: tenta a redução common-denominator
    // exata ANTES das recusas gerais (única equação; sistema misto permanece como estava).
    if (equations.size() == 1) {
      const auto reduced = rational_equation_set(equations.front(), var, options);
      if (reduced.has_value()) return *reduced;
      // [BUG-22] Zero-set de radicais (mesma porta aditiva da redução racional única):
      // pow(u,r)=0 ⇒ raizes de u, sem hipótese de base (prova no cabeçalho do helper).
      const auto radical = radical_zero_pow_set(equations.front(), var, options);
      if (radical.has_value()) return *radical;
      // [RAD-01] Raiz com RHS literal não-nulo: pow(u,1/q)=c ⇒ raízes de u−c^q para c∈Q≥0
      // (hipótese decidida por aritmética; ausência nomeada caso contrário — ver helper).
      const auto with_rhs = radical_rhs_set(equations.front(), var, assumptions, options);
      if (with_rhs.has_value()) return *with_rhs;
      const auto abs_route = abs_rhs_set(equations.front(), var, options);
      if (abs_route.has_value()) return *abs_route;
      // [SOLV-F3 fatia-1/DEC-28] Roteador exp/log sobre argumento afim (porta ADITIVA: fora
      // das quatro rotas devolve nullopt e o fluxo de recusa legado permanece intacto).
      const auto transcendental =
          exp_log_equation_set(equations.front(), var, assumptions, options);
      if (transcendental.has_value()) return *transcendental;
      // Inversão: função no RHS (1==log(x), 4==sqrt(x), 0==sqrt(x)) — as rotas leem o
      // LHS como lado funcional. Tenta a equação com os lados trocados somente quando
      // o fluxo direto devolveu nullopt; recusas nomeadas do fluxo direto ficam intactas.
      if (is_equation(equations.front()) && ast_arg_count(equations.front()) == 2) {
        const Expression swapped =
            cond_equal(ast_arg_at(equations.front(), 1), ast_arg_at(equations.front(), 0));
        if (const auto r = radical_zero_pow_set(swapped, var, options)) return *r;
        if (const auto r = radical_rhs_set(swapped, var, assumptions, options)) return *r;
        if (const auto r = exp_log_equation_set(swapped, var, assumptions, options)) return *r;
      }
      // Última porta: raízes verificadas-parciais (Unknown) — só quando a recusa
      // genérica é NotSupported; famílias trig/Bhaskara paramétrica (failure None)
      // já fecham COMPLETAMENTE e nunca devem ser preemptadas por um chute parcial.
      SolutionSet refusal = refusal_solution(refused, var, assumptions, options);
      if (refusal.failure == FailureKind::None) return refusal;
      if (const auto partial = verified_partial_roots(equations.front(), var, options))
        return *partial;
      return refusal;
    }
    return refusal_solution(refused, var, assumptions, options);
  }
  if (active.empty()) return identity_system_set(equations);   // SOLV-D1: TODO x satisfaz
  const std::size_t trial_limit = static_cast<std::size_t>(std::max<long long>(
      options.limits.max_nodes, 64));
  if (active.size() == 1) {
    const RootFinding found =
        find_roots(active[0], var, options.domain, options.closed_form, trial_limit);
    if (found.failure != FailureKind::None) return failed_set(found.failure);
    SolutionSet solved = closed_set(wrap(var, found.roots));
    if (found.partial)   // ex.: Cardano delta<0 sob Complex: par conjugado pendente (gap D28)
      solved.status = SolveStatus::Unknown;
    return solved;
  }
  return intersect_rational_roots(active, var, options.domain, trial_limit);
}

/**
 * @details Resolve um sistema de equações univariadas pela interseção de raízes racionais exatas, verificando cada candidata nos demais polinômios por Horner.
 * @param polys polinômios das equações
 * @param var variável
 * @param domain domínio de resolução
 * @param trial_limit teto de tentativas de sondagem
 * @return raízes racionais comuns; NotSupported quando alguma equação tem raiz não racional ou parcial.
 */
SolutionSet intersect_rational_roots(const std::vector<DensePoly>& polys, const Expression& var,
                                     SolveDomain domain, std::size_t trial_limit) {
  std::vector<std::vector<Rational>> per_equation;
  for (const DensePoly& poly : polys) {
    // Interseção só exige raizes RACIONAIS: Radicals evita construir root_of descartado.
    const RootFinding found =
        find_roots(poly, var, domain, ClosedFormPolicy::Radicals, trial_limit);
    if (found.failure != FailureKind::None || found.partial) return failed_set(FailureKind::NotSupported);
    std::vector<Rational> values;
    for (const Expression& root : found.roots) {
      const auto value = detail::try_rational_entry(root);
// REVIEW(unhandled)[likely]: a non-rational root (e.g. sqrt(2) in x^2-2=0) discards the whole intersection instead of intersecting full root sets; expected intersect all roots or a named partial refusal.
      if (!value) return failed_set(FailureKind::NotSupported);
      values.push_back(*value);
    }
    internal::small_sort(values.begin(), values.end());
    values.erase(std::unique(values.begin(), values.end()), values.end());
    per_equation.push_back(std::move(values));
  }
  std::vector<Expression> shared;
  for (const Rational& candidate : per_equation[0]) {
    bool satisfies_all = true;
    for (std::size_t index = 1; index < polys.size() && satisfies_all; ++index)
      satisfies_all = solver_detail::poly_value(polys[index], candidate).is_zero();
    if (satisfies_all) shared.push_back(canon_rat_expr(candidate));
  }
  return closed_set(wrap(var, shared));
}

// ===================== SLD-05/DEC-27: despacho paramétrico de sistemas QUADRADOS ==============
// Fatia vinculante: coeficientes em Q(átomos-livres), matriz QUADRADA e det não-nulo fecham
// COMPLETE sob nonzero(det) no canal conditions existente; posto-deficiente/família/não-linear/
// retangular seguem com a recusa estruturada LEGADA EXATA (drift mínimo fora do slice).
// A álgebra é REUSADA, nunca reimplementada: determinante por cofatores canônicos (ROAD-007)
// e solução Cramer/RREF augmentada com prova por oráculo (MAT-04/SLD-05 em linalg) chegam
// pelas APIs públicas determinant()/linear_solve() — dono único.
namespace {

// Mesmo teto de operações canônicas da camada SLD-05/MAT-04 em linalg (ausencia, nao travamento).
constexpr std::size_t kSld05SolverCanonLimit = 65536;

/**
 * @details Renderiza um polinômio canônico sem termos nulos, em ordem decrescente de grau, pela camada racional única.
 * @param poly polinômio canônico
 * @param atoms tabela de átomos
 * @return expressão renderizada, ou nullopt quando a renderização falha.
 */
std::optional<Expression> sld05_render(const CanonPoly& poly, const CanonAtoms& atoms) {
  CanonPoly clean;
  for (const auto& [mono, coeff] : poly)
    if (!coeff.is_zero()) clean[mono] = coeff;
  return canon_render(clean, atoms, CanonRenderOrder::DegreeDesc);
}

struct Sld05RowSplit {
  std::vector<CanonPoly> coefficients;
  CanonPoly free_side;
};

/**
 * @details Classifica os monômios de uma diferença: fator-incógnita de expoente 1 vira coluna, átomo livre vira parte do coeficiente e monômio sem incógnita vai ao lado direito.
 * @param poly polinômio canônico da diferença
 * @param keys chaves das incógnitas
 * @return coeficientes por coluna e lado livre; nullopt quando um monômio tem duas incógnitas ou expoente diferente de 1, isto é, não é linear.
 */
std::optional<Sld05RowSplit> sld05_split_row(const CanonPoly& poly,
                                             const std::vector<std::string>& keys) {
  Sld05RowSplit split;
  split.coefficients.resize(keys.size());
  for (const auto& [mono, coeff] : poly) {
    MonoKey free_part;
    int column = -1;
    for (const auto& [atom, exponent] : mono) {
      // [ALLOC-R1] chaves seguem strings na borda desta funcao; o monomio guarda AtomId:
      // copia nomeada: captura de membro de structured binding nao e suportada pelo Clang 14.
      const auto atom_id = atom;
      const auto hit = std::find_if(keys.begin(), keys.end(),
                                     [&atom_id](const std::string& key) { return atom_key_text(atom_id) == key; });
      if (hit == keys.end()) {
        free_part.push_back({atom, exponent});
        continue;
      }
      const int candidate = static_cast<int>(hit - keys.begin());
      // Expoente EXATAMENTE 1: grau maior na incógnita é NÃO-LINEAR (fatia DEC-27 é linear).
      if (exponent != 1u || (column >= 0 && column != candidate)) return std::nullopt;   // [ALLOC-R1] u32
      column = candidate;
    }
    CanonPoly& target = column < 0 ? split.free_side
                                   : split.coefficients[static_cast<std::size_t>(column)];
    Rational& slot = target[free_part];
    slot = canon_rat_add(slot, coeff);
  }
  return split;
}

/**
 * @details Converte uma equação de igualdade em uma linha de coeficientes e termo independente com sinal trocado, A·x = −F.
 * @param equation equação de igualdade
 * @param keys chaves das incógnitas
 * @param atoms tabela de átomos a preencher
 * @param budget orçamento de canonicalização
 * @return linha de coeficientes e lado direito; nullopt quando a forma não é linear.
 */
std::optional<std::pair<Vector, Expression>> sld05_one_row(const Expression& equation,
                                                           const std::vector<std::string>& keys,
                                                           CanonAtoms& atoms, CanonBudget& budget) {
  const auto poly = canon_polynomial(ast_arg_at(equation, 0) - ast_arg_at(equation, 1), Assumptions{},
                                     budget, &atoms);
  if (!poly) return std::nullopt;
  const auto split = sld05_split_row(*poly, keys);
  if (!split) return std::nullopt;
  Vector entries;
  for (const CanonPoly& coefficient : split->coefficients) {
    const auto rendered = sld05_render(coefficient, atoms);
    if (!rendered) return std::nullopt;
    entries.push_back(*rendered);
  }
  // A·x = −F: o lado direito carrega o termo livre da diferença COM SINAL TROcado.
  CanonPoly rhs_poly;
  for (const auto& [mono, coeff] : split->free_side) rhs_poly[mono] = canon_rat_neg(coeff);
  const auto rhs = sld05_render(rhs_poly, atoms);
  if (!rhs && !canon_is_zero(rhs_poly)) return std::nullopt;
  return std::make_pair(entries, rhs.value_or(number(0)));
}

struct Sld05LinearForm {
  Matrix a;
  Vector b;
};

/**
 * @details Extrai um sistema quadrado linear sobre átomos livres, exigindo uma equação por incógnita, linearidade pura e coeficientes livres das incógnitas.
 * @param equations equações do sistema
 * @param unknowns incógnitas do sistema
 * @return matriz e lado direito extraídos; nullopt para sistema retangular, não linear ou com incógnita escondida em coeficiente.
 */
std::optional<Sld05LinearForm> sld05_linear_form(const std::vector<Expression>& equations,
                                                 const std::vector<Expression>& unknowns) {
  CanonBudget budget{kSld05SolverCanonLimit};
  std::vector<std::string> keys;
  for (const Expression& unknown : unknowns) {
    const auto key = canon_atom_key(unknown, budget);
    if (!key) return std::nullopt;
    keys.push_back(*key);
  }
  CanonAtoms atoms;
  std::vector<Vector> rows;
  Vector rhs;
  for (const Expression& equation : equations) {
    auto row = sld05_one_row(equation, keys, atoms, budget);
    if (!row) return std::nullopt;
    rows.push_back(row->first);
    rhs.push_back(row->second);
  }
  if (rows.size() != keys.size()) return std::nullopt;
  // DEC-27 é linear sobre ÁTOMOS LIVRES (parâmetros), nunca sobre as incógnitas: o canon
  // trata sin(y) como átomo, mas y é incógnita — sem este gate, x==sin(y), y==cos(x) "fecha"
  // com o particular [sin(y), cos(x)], que é a identidade rearranjada, não solução.
  for (const Vector& row : rows)
    for (const Expression& entry : row)
      for (const Expression& unknown : unknowns)
        if (mentions(entry, unknown)) return std::nullopt;
  for (const Expression& entry : rhs)
    for (const Expression& unknown : unknowns)
      if (mentions(entry, unknown)) return std::nullopt;
  return Sld05LinearForm{value_of(Matrix::from_rows(rows)), rhs};
}

/**
 * @details Indica se uma árvore contém algum símbolo livre em qualquer profundidade.
 * @param node árvore a inspecionar
 * @return true somente quando há folha de símbolo.
 */
bool sld05_has_symbol(const Expression& node) {
  if (node.type() == identity_of(AtomicNodeType::Symbol)) return true;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
    const Expression child = ast_arg_at(node, ast_arg_i);
    if (sld05_has_symbol(child)) return true;
  }
  return false;
}

/**
 * @details Publica um sistema quadrado paramétrico sobre átomos livres somente quando o determinante é não nulo, a solução é consistente e única com núcleo vazio, publicando nonzero(det) quando há símbolo livre.
 * @param equations equações do sistema
 * @param unknowns incógnitas do sistema
 * @return solução completa sob condição; nullopt quando a extração, o determinante ou a unicidade não fecham.
 */
std::optional<SolutionSet> sld05_parametric_square(const std::vector<Expression>& equations,
                                                   const std::vector<Expression>& unknowns) {
  const auto form = sld05_linear_form(equations, unknowns);
  if (!form) return std::nullopt;                        // não-linear/não-polynomializável: legado
  const DetResult det = determinant(form->a);            // cofatores canônicos (dono único)
  if (det.failure != FailureKind::None || det.value.is_null()) return std::nullopt;
  const auto literal = detail::try_rational_entry(det.value);
  if (literal && literal->is_zero()) return std::nullopt;   // det ≡ 0: recusa nomeada de posto
  const LinearSolution solved = linear_solve(form->a, form->b);
  if (solved.failure != FailureKind::None || solved.consistency != Consistency::Consistent)
    return std::nullopt;
  if (solved.particular.size() != unknowns.size() || !solved.null_space.empty())
    return std::nullopt;
  std::vector<std::vector<Replacement>> solution(1);
  for (std::size_t index = 0; index < unknowns.size(); ++index)
    solution[0].push_back(Replacement{unknowns[index], solved.particular[index]});
  SolutionSet result = closed_set(std::move(solution));
  // nonzero(det) só quando há símbolo livre (precedente parametric_linear_root: lider literal
  // tem não-nulidade já PROVADA por aritmética — nada a publicar).
  if (sld05_has_symbol(det.value)) result.conditions = Assumptions{}.with(detail::nonzero_canonical(det.value));
  TRACE_STEP("solve/sld05_parametric_square", equations.front(), list(solved.particular),
             "[DEC-27] sistema quadrado Q(atomos) fecha sob Cramer/RREF landed com nonzero(det)");
  return result;
}

}  // namespace

/**
 * @details Resolve um sistema linear multi-desconhecido por Gauss exato sobre racionais, com despacho aditivo para quadrados paramétricos sob condições e recusa tipada para sistemas fora da fatia linear.
 * @param equations equações do sistema
 * @param unknowns incógnitas do sistema
 * @return solução completa quando determinada; vazio provado quando inconsistente; recusa nomeada para não linear ou não racional.
 */
SolutionSet solve_linear_system(const std::vector<Expression>& equations,
                                const std::vector<Expression>& unknowns) {
  const LinearSystem arrays = coefficient_arrays(equations, unknowns);
  if (arrays.failure != FailureKind::None) {
    // [SLD-05/DEC-27] despacho ADITIVO: quadrados não-singulares em Q(átomos-livres) fecham sob
    // conditions; tudo que ele não cobre recebe EXATAMENTE a recusa estruturada anterior.
    if (const auto square = sld05_parametric_square(equations, unknowns)) return *square;
    /* [SPRINT-0/RECUSAS-CRUAS] causa tipada append-only no sítio da recusa anterior:
     * extração linear falhou => o sistema está FORA da fatia linear+quadrados-paramétricos do
     * núcleo exato (ex.: x*y==1). Antes a recusa chegava CRUA ('entrada invalida para esta
     * operacao', audit §6.2/b7). Acionável: sistema LINEAR nas incógnitas, ou equação univariada
     * pela rota solve_one, ou face numérica (find_root por componente). */
    SolutionSet refused = failed_set(arrays.failure);
    refused.refusal = SolveRefusal::NonlinearSystemOutsideSlice;
    return refused;
  }
  const auto grid = detail::try_rational_grid(arrays.a);
  const auto rhs = detail::try_rational_vector(arrays.b);
  if (!grid || !rhs) return failed_set(FailureKind::NotSupported);
  const detail::ExactGauss gauss = detail::rat_gauss_solve(*grid, *rhs);
  if (!gauss.consistent) return closed_set({});   // PROVA de inconsistência: proven_empty legítimo
  if (gauss.rank != static_cast<long long>(unknowns.size()))
    return failed_set(FailureKind::NotSupported);   // família paramétrica pede a forma de Reduce
  std::vector<std::vector<Replacement>> solution;
  solution.push_back({});
  for (std::size_t index = 0; index < unknowns.size(); ++index)
    solution[0].push_back(Replacement{unknowns[index], canon_rat_expr(gauss.particular[index])});
  return closed_set(std::move(solution));
}

/**
 * @details Combina relações binárias em uma árvore lógica determinística, esquerda-aninhada, por conjunção ou disjunção.
 * @param terms relações a combinar
 * @param disjunctive true para disjunção, false para conjunção
 * @return árvore lógica combinada.
 */
Expression fold_relations(const std::vector<Expression>& terms, bool disjunctive) {
  Expression accumulator;
  for (const Expression& term : terms) {
    if (accumulator.is_null()) { accumulator = term; continue; }
    accumulator = disjunctive ? cond_or({accumulator, term}) : cond_and({accumulator, term});
  }
  return accumulator;
}

/**
 * @details Projeta um conjunto de soluções resolvido na forma lógica completa do estilo Reduce: disjunção das raízes para uma incógnita e conjunção das ligações para sistema único.
 * @param solved conjunto de soluções resolvido
 * @param unknowns incógnitas do sistema
 * @return declaração lógica; nula quando não há projeção bem formada.
 */
std::optional<Expression> build_statement(const SolutionSet& solved,
                                          const std::vector<Expression>& unknowns) {
  if (unknowns.size() == 1) {
    std::vector<Expression> terms;
    for (const std::vector<Replacement>& bindings : solved.solutions)
      if (!bindings.empty()) terms.push_back(cond_equal(unknowns[0], bindings.front().to));
    return fold_relations(terms, true);
  }
  if (solved.solutions.size() != 1) return std::nullopt;
  std::vector<Expression> terms;
  for (const Replacement& binding : solved.solutions[0])
    terms.push_back(cond_equal(binding.from, binding.to));
  return fold_relations(terms, false);
}

}  // namespace (solve_linear_system vive aqui: visível no namespace symmath após este fechamento)

LinearPairSolution solve_linear(const std::vector<Expression>& equations,
                                const std::vector<Expression>& unknowns) {
  LinearPairSolution result;
  const SolutionSet solved = solve_linear_system(equations, unknowns);
  result.failure = solved.failure;
  result.refusal = solved.refusal;
  result.conditions = solved.conditions;
  // [PRED-SIMPL] Publicação simplificada (unsatisfiable preserva o original).
  const SimplifiedConditions simplified_linear = simplify_conditions(result.conditions);
  if (!simplified_linear.unsatisfiable) result.conditions = simplified_linear.conditions;
  if (solved.failure != FailureKind::None) return result;
  if (solved.solutions.size() != 1) return result;   // vazio (inconsistente) ou família: sem pares
  const auto& bindings = solved.solutions.front();
  if (bindings.size() != unknowns.size()) return result;
  for (const Replacement& binding : bindings) {
    bool known = false;
    for (const Expression& unknown : unknowns)
      if (expr_equal(binding.from, unknown)) known = true;
    if (!known) return result;
  }
  result.pairs.reserve(bindings.size());
  for (const Replacement& binding : bindings) result.pairs.emplace_back(binding.from, binding.to);
  result.unique = true;
  return result;
}

/**
 * @details Valida equações e domínio compartilhados entre solve e solve_one, na mesma ordem: primeiro equações ou filtros de desigualdade, depois domínio inteiro fora de escopo.
 * @param equations equações a validar
 * @param domain domínio de resolução
 * @return falha tipada quando inválidas; nullopt quando válidas.
 */
std::optional<FailureKind> validate_solve_equations(const std::vector<Expression>& equations,
                                                    SolveDomain domain) {
  for (const Expression& equation : equations) {
    if (is_equation(equation) || is_inequality_filter(equation)) continue;
    // Recusa nomeada por espécie: LogicalOp (Not/And/Or) e Boolean não são
    // equações nem filtros — NotSupported, distinto de InvalidArgument genérico.
    switch (equation.type().family) {
      case NodeFamily::Logic:
        switch (static_cast<LogicNodeType>(equation.type().subtype)) {
          case LogicNodeType::LogicalOp:
          case LogicNodeType::Boolean: return FailureKind::NotSupported;
          case LogicNodeType::Relation:
          case LogicNodeType::Count: break;
        }
        break;
      case NodeFamily::Numeric:
      case NodeFamily::Atomic:
      case NodeFamily::Algebraic:
      case NodeFamily::Functional:
      case NodeFamily::Evaluation:
      case NodeFamily::Structural:
      case NodeFamily::Calculus:
      case NodeFamily::LinearAlgebra:
      case NodeFamily::Quantum:
      case NodeFamily::Count: break;
    }
    return FailureKind::InvalidArgument;
  }
  if (domain == SolveDomain::Integer)
    return FailureKind::NotSupported;   // isolamento de INTEIRAS fora do escopo
  return std::nullopt;
}

/**
 * @details Filtra soluções candidatas por instanciação: cada solução deve satisfazer todos os filtros de desigualdade, com falso descartando e indecidível recusando.
 * @param solved conjunto de soluções a filtrar
 * @param filters filtros de desigualdade
 * @return conjunto filtrado fechado; NotSupported quando algum filtro é indecidível.
 */
SolutionSet apply_solution_filters(SolutionSet solved, const std::vector<Expression>& filters) {
  if (filters.empty() || solved.failure != FailureKind::None) return solved;
  std::vector<std::vector<Replacement>> kept;
  for (std::vector<Replacement>& bindings : solved.solutions) {
    bool survives = true;
    bool undecided = false;
    for (const Expression& filter : filters) {
      const RelationWitness witness = verify_relation(filter, bindings);
      if (witness.verdict == RelationVerdict::False_) {
        survives = false;
        TRACE_STEP("solve/inequality_filter", filter, bindings.empty() ? Expression() : bindings.front().to,
                   "filtro FALSO por verificacao exata/rotulada: solucao descartada (com prova)");
        break;
      }
      if (witness.verdict == RelationVerdict::Undecided) {
        undecided = true;
        TRACE_STEP("solve/inequality_filter", filter, Expression(),
                   "filtro INDECIDIVELE: nao se fecha o problema sem prova nem ausencia fingida");
        break;
      }
    }
    if (undecided) return failed_set(FailureKind::NotSupported);
    if (survives) kept.push_back(bindings);
  }
  TRACE_STEP("solve/inequality_filter", filters.front(), Expression(),
             "filtros aplicados solucao-a-solucao por verify_relation (fase 1): resultado fechado");
// REVIEW(defect)[likely]: kept solutions are re-wrapped with closed_set, discarding solved.status (Unknown/partial) and solved.conditions; expected preserve status and conditions after filtering.
  return closed_set(std::move(kept));
}

/**
 * @details Resolve um sistema de equações simbólicas, separando igualdades de filtros de desigualdade, roteando uma incógnita para o caminho escalar e sistemas multi-desconhecidos para o linear.
 * @param equations equações e filtros do sistema
 * @param unknowns incógnitas a resolver
 * @param assumptions hipóteses sobre parâmetros
 * @param options modo, domínio e política de forma fechada
 * @return conjunto de soluções com status e condições; recusa nomeada para desigualdade pura ou entrada inválida.
 */
// [PRED-SIMPL] Ponto ÚNICO de publicação de Conditions do solve(): simplifica
// antes de devolver; unsatisfiable preserva as conditions originais.
SolutionSet publish_conditions(SolutionSet result) {
  const SimplifiedConditions simplified = simplify_conditions(result.conditions);
  if (!simplified.unsatisfiable) result.conditions = simplified.conditions;
  return result;
}

SolutionSet solve(const std::vector<Expression>& equations, const std::vector<Expression>& unknowns,
                  const Assumptions& assumptions, const SolveOptions& options) {
  if (!valid_unknowns(unknowns)) return failed_set(FailureKind::InvalidArgument);
  if (const auto invalid = validate_solve_equations(equations, options.domain))
    return failed_set(*invalid);
  /* [DESIG-FASE3] Separação equações×filtros: o caminho escalar resolve as EQUAÇÕES e aplica os
   * FILTROS por instanciação (Solve[x²-2==0&&x>0,x]→{{√2}} medido no WM). Desigualdade PURA
   * (sem equação) espelha a recusa medida do WM (Solve devolve nsmet; intervalos são papel do
   * Reduce/isolate — rota normalize_linear já publica 'k>-1/2' no REPL). Sistemas multi-desconhecido
   * com filtro: [ADIADO] documentado em docs/desigualdades.md (spec §14 passo 12 parcial). */
  std::vector<Expression> equalities;
  std::vector<Expression> filters;
  for (const Expression& entry : equations) {
    if (is_equation(entry)) equalities.push_back(entry);
    else filters.push_back(entry);
  }
  if (!equalities.empty() && !filters.empty() && unknowns.size() > 1u)
    return failed_set(FailureKind::NotSupported);
  if (equalities.empty()) {
    if (!filters.empty()) {
      TRACE_STEP("solve/pure_inequality", filters.front(), Expression(),
                 "desigualdade pura sem equacao: Solve do WM medido RECUSA (nsmet); ausente != palpite");
      /* [SPRINT-0/RECUSAS-CRUAS] causa tipada append-only: a recusa espelhando nsmet agora NOMEIA
       * o que chegou (relação sem equação) — antes chegava CRUA na porta ('operacao nao suportada'
       * sem literal, audit §6.2). Acionável: enviar igualdades (==); desigualdade pura é papel das
       * faces de inequalities / Reduce-isolate (docs/desigualdades.md). */
      SolutionSet refused = failed_set(FailureKind::NotSupported);
      refused.refusal = SolveRefusal::RelationNotAnEquation;
      return refused;
    }
    // SOLV-FOLLOWUP pinado pelo mesmo contrato da identidade: zero equações = zero restrições,
    // logo TODO valor satisfaz — nunca Complete+vazio (proven_empty=false). Sem conditions a
    // publicar (nenhuma equação); o canal pleno de família infinita continua sendo papel do GM.
    return identity_system_set(equations);
  }
  if (unknowns.size() == 1)
    return publish_conditions(apply_solution_filters(
        solve_single_unknown(equalities, unknowns[0], assumptions, options), filters));
  return publish_conditions(solve_linear_system(equalities, unknowns));
}

/**
 * @details Resolve equações com exatamente um desconhecido explícito, com a mesma validação e separação de filtros do núcleo vetorial e roteamento direto para o caminho escalar.
 * @param equations equações e filtros
 * @param unknown único desconhecido explícito
 * @param assumptions hipóteses sobre parâmetros
 * @param options modo, domínio e política de forma fechada
 * @return conjunto de soluções para o desconhecido.
 */
SolutionSet solve_one(const std::vector<Expression>& equations, const Expression& unknown,
                      const Assumptions& assumptions, const SolveOptions& options) {
  if (unknown.is_null() || unknown.type() != identity_of(AtomicNodeType::Symbol))
    return failed_set(FailureKind::InvalidArgument);
  if (const auto invalid = validate_solve_equations(equations, options.domain))
    return failed_set(*invalid);
  /* [DESIG-FASE3] Mesma separação equações×filtros do solve() vetorial (contrato único). */
  std::vector<Expression> equalities;
  std::vector<Expression> filters;
  for (const Expression& entry : equations) {
    if (is_equation(entry)) equalities.push_back(entry);
    else filters.push_back(entry);
  }
  if (equalities.empty()) {
    if (!filters.empty()) {
      TRACE_STEP("solve/pure_inequality", filters.front(), Expression(),
                 "desigualdade pura sem equacao (solve_one): recusa espelhando Solve::nsmet do WM");
      /* [SPRINT-0/RECUSAS-CRUAS] mesmo motivo tipado do solve() vetorial (contrato único). */
      SolutionSet refused = failed_set(FailureKind::NotSupported);
      refused.refusal = SolveRefusal::RelationNotAnEquation;
      return refused;
    }
    return identity_system_set(equations);
  }
  return publish_conditions(apply_solution_filters(
      solve_single_unknown(equalities, unknown, assumptions, options), filters));
}

/**
 * @details Mapeia um conjunto resolvido para seu canal de procedência: valores publicados, ausência provada, recusa estruturada ou busca parcial.
 * @param solved conjunto resolvido a classificar
 * @return procedência do conjunto resolvido.
 */
SolveProvenance fill_provenance(const SolutionSet& solved) {
  SolveProvenance provenance;
  provenance.failure = solved.failure;
  provenance.conditions = solved.conditions;
  provenance.refusal = solved.refusal;
  if (!solved.solutions.empty()) provenance.status = ProjectionStatus::Values;
  else if (solved.proven_empty()) provenance.status = ProjectionStatus::ProvenEmpty;
  else if (solved.failure != FailureKind::None)
    provenance.status = ProjectionStatus::NotSupported;
  else
    provenance.status = ProjectionStatus::Partial;
  return provenance;
}

/**
 * @details Projeta um conjunto resolvido apenas nos valores encontrados, um por solução.
 * @param solved conjunto resolvido a projetar
 * @return valores projetados.
 */
std::vector<std::vector<Expression>> project_values(const SolutionSet& solved) {
  std::vector<std::vector<Expression>> values;
  for (const std::vector<Replacement>& bindings : solved.solutions)
    if (!bindings.empty()) values.push_back({bindings.front().to});
  return values;
}
/**
 * @details Projeta um conjunto resolvido em uma única testemunha, a primeira solução publicada.
 * @param solved conjunto resolvido a projetar
 * @return primeira solução; nullopt quando não há soluções.
 */
std::optional<std::vector<Replacement>> project_instance(const SolutionSet& solved) {
  if (solved.solutions.empty()) return std::nullopt;
  return solved.solutions.front();
}

std::vector<std::vector<Expression>> solve_values_report(
    const std::vector<Expression>& equations, const std::vector<Expression>& unknowns,
    const Assumptions& assumptions, const SolveOptions& options, SolveProvenance& provenance) {
  const SolutionSet solved = solve(equations, unknowns, assumptions, options);
  provenance = fill_provenance(solved);
  return project_values(solved);
}

/**
 * @details Projeção legada de solve_values_report(): devolve só os valores.
 * @param equations equações a resolver
 * @param unknowns incógnitas a resolver
 * @param assumptions hipóteses sobre parâmetros
 * @param options modo, domínio e política de forma fechada
 * @return valores por solução; vazio cobre prova de ausência e busca parcial.
 * @note Espelha deserialize_expression() sobre deserialize_report(): uma única
 *       chamada a solve(), via o canal de procedência (descartado aqui).
 */
std::vector<std::vector<Expression>> solve_values(const std::vector<Expression>& equations,
                                                  const std::vector<Expression>& unknowns,
                                                  const Assumptions& assumptions,
                                                  const SolveOptions& options) {
  SolveProvenance provenance;
  return solve_values_report(equations, unknowns, assumptions, options, provenance);
}

/**
 * @details Reduz um sistema de equações à condição lógica completa projetada do mesmo conjunto resolvido por solve, no estilo de Reduce.
 * @param equations equações a reduzir
 * @param unknowns incógnitas da redução
 * @param assumptions hipóteses sobre parâmetros
 * @param options modo, domínio e política de forma fechada
 * @return declaração lógica completa; falha espelhada quando solve falha.
 */
ReductionResult reduce_equations(const std::vector<Expression>& equations,
                                 const std::vector<Expression>& unknowns,
                                 const Assumptions& assumptions, const SolveOptions& options) {
  ReductionResult result;
  const SolutionSet solved = solve(equations, unknowns, assumptions, options);
  if (solved.failure != FailureKind::None) {
    result.failure = solved.failure;
    return result;
  }
  const auto statement = build_statement(solved, unknowns);
  if (!statement) {
    result.statement = Expression();   // fronteira do canal público: ausência vira Expression() nula
    result.failure = FailureKind::NotSupported;   // disjuncao vazia nao tem nó-falso no nucleo
    return result;
  }
  result.statement = *statement;
  if (result.statement.is_null()) {
    result.failure = FailureKind::NotSupported;   // disjuncao vazia nao tem nó-falso no nucleo
    return result;
  }
  result.status = SolveStatus::Complete;
  result.conditions = assumptions;
  result.failure = FailureKind::None;
// REVIEW(contract)[likely]: status/conditions ignore solved.status and solved.conditions (e.g. Unknown or nonzero(det)); expected propagate the underlying solve status and conditions.
  /* [SPRINT-2/F1] O statement é construído sobre as ligações já DECIDIDAS pelo solve subjacente
   * (mesmo canal exato): espelha ExactComputation; caminhos de recusa saem antes com Unverified. */
  result.origin = ProofOrigin::ExactComputation;
  return result;
}

std::optional<std::vector<Replacement>> find_instance_report(
    const std::vector<Expression>& equations, const std::vector<Expression>& unknowns,
    const Assumptions& assumptions, const SolveOptions& options, SolveProvenance& provenance) {
  const SolutionSet solved = solve(equations, unknowns, assumptions, options);
  provenance = fill_provenance(solved);
  return project_instance(solved);
}

/**
 * @details Projeção legada de find_instance_report(): devolve só a testemunha.
 * @param equations equações a satisfazer
 * @param unknowns incógnitas da testemunha
 * @param assumptions hipóteses sobre parâmetros
 * @param options modo, domínio e política de forma fechada
 * @return uma testemunha quando encontrada; nullopt cobre prova de ausência e ausência de decisão.
 * @note Espelha deserialize_expression() sobre deserialize_report(): uma única
 *       chamada a solve(), via o canal de procedência (descartado aqui).
 */
std::optional<std::vector<Replacement>> find_instance(
    const std::vector<Expression>& equations, const std::vector<Expression>& unknowns,
    const Assumptions& assumptions, const SolveOptions& options) {
  SolveProvenance provenance;
  return find_instance_report(equations, unknowns, assumptions, options, provenance);
}

// [ROM-PAS-6] Out-of-line definitions of the public result special members declared in
// include/symmath/calculus/limit.hpp and include/symmath/solver/solve.hpp.

SolutionSet::SolutionSet() = default;
SolutionSet::~SolutionSet() = default;
SolutionSet::SolutionSet(const SolutionSet&) = default;
SolutionSet::SolutionSet(SolutionSet&&) noexcept = default;
SolutionSet& SolutionSet::operator=(const SolutionSet&) = default;
SolutionSet& SolutionSet::operator=(SolutionSet&&) noexcept = default;

ReductionResult::ReductionResult() = default;
ReductionResult::~ReductionResult() = default;
ReductionResult::ReductionResult(const ReductionResult&) = default;
ReductionResult::ReductionResult(ReductionResult&&) noexcept = default;
ReductionResult& ReductionResult::operator=(const ReductionResult&) = default;
ReductionResult& ReductionResult::operator=(ReductionResult&&) noexcept = default;

}  // namespace symmath

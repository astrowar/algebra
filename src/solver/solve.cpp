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
#include "symmath/solver/solve.hpp"

#include <algorithm>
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
using solver_detail::cubic_three_real_roots;
using solver_detail::classify_cubic;
using solver_detail::dense_to_expression;
using solver_detail::depress_cubic;
using solver_detail::even_quartic_roots;
using solver_detail::ferrari_rational_factorization;
using solver_detail::is_even_quartic;
using solver_detail::probe_rational_root;
using solver_detail::rational_quartic_factor_roots;

bool valid_unknowns(const std::vector<Expression>& unknowns) {
  if (unknowns.empty()) return false;
  for (std::size_t index = 0; index < unknowns.size(); ++index) {
    if (unknowns[index].is_null() || unknowns[index].type() != NodeType::Symbol) return false;
    for (std::size_t other = index + 1; other < unknowns.size(); ++other)
      if (unknowns[index] == unknowns[other]) return false;
  }
  return true;
}

bool is_equation(const Expression& equation) {
  return !equation.is_null() && equation.type() == NodeType::Fn
         && equation.fn_kind() == FnKind::EvEqual;
}

/* [DESIG-FASE3/spec §14 passo 12] Filtro de desigualdade: nó relacional NÃO-equal usado como
 * RESTRIVIÇÃO de um sistema (Solve[x²-2==0 && x>0,x] do Wolfram medido pelo dono fecha SOMENTE
 * √2). Equal/NotEqual não são filtros: Equal é equação (rota histórica); NotEqual entra como
 * filtro decidível pela mesma verificação por instanciação da fase 1. */
bool is_inequality_filter(const Expression& constraint) {
  if (constraint.is_null() || constraint.type() != NodeType::Fn) return false;
  switch (constraint.fn_kind()) {
    case FnKind::EvLess:
    case FnKind::EvLessEq:
    case FnKind::EvGreater:
    case FnKind::EvGreaterEq:
    case FnKind::EvNotEqual:
      return true;
    default:
      return false;
  }
}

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

SolutionSet failed_set(FailureKind kind) {
  SolutionSet result;
  result.failure = kind;
  return result;
}

// [REGRESSAO SOLV-D1 — auditoria de soundness] Quando TODAS as equações polinomiais normatizam
// para zero IDÊNTICO (ex.: x²+2x+1=(x+1)²), o conjunto-solução são TODOS os x — família infinita
// que o SolutionSet NÃO tem canal para expressar ("identemente satisfeita" é pré-requisito
// nomeado do General Solution Manager / Bloco 5 de docs/TODO.md §SLD-SOLV-F3..F5; decisão
// vinculante do usuário: nenhum símbolo público novo nesta correção). Fechar com Complete+vazio
// publicaria proven_empty()==true — falsa completude alegando ausência onde a identidade é
// satisfeita. Desfecho honesto: status Unknown (não-fechado ⇒ ausência ≠ fato), sem failure (a
// entrada FOI processável) e a tautologia publicada via PredicateKind::Equal — mecanismo público
// existente (restringe nada: vale para todo o espaço). O vazio-legítimo de verdade (contradição,
// disc<0 sob Real) continua saindo por closed_set({}) intacto.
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

RootFinding root_failed(FailureKind kind) {
  RootFinding result;
  result.failure = kind;
  return result;
}

// Grau <= 2 fecha com formula direta; dominio Real descarta complexos (analise completa).
// DensePoly e em grau CRESCENTE: size - 1 == grau (size 3 => quadratica).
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

// Ordenacao deterministica: racionais em ordem crescente, depois os radicais/complexos na
// ordem gerada. Raizationais repetidos (deflacao + resíduo quadrático) são descartados uma vez.
std::vector<Expression> ordered_merge(const std::vector<Rational>& rationals,
                                      const std::vector<Expression>& rest) {
  std::vector<Rational> all_rationals = rationals;
  std::vector<Expression> symbolic;
  for (const Expression& extra : rest) {
    const auto value = detail::try_rational_entry(extra);
    const bool known = value && std::find(all_rationals.begin(), all_rationals.end(), *value)
                               != all_rationals.end();
    if (!value) symbolic.push_back(extra);
    else if (!known) all_rationals.push_back(*value);
  }
  internal::small_sort(all_rationals.begin(), all_rationals.end());
  all_rationals.erase(std::unique(all_rationals.begin(), all_rationals.end()), all_rationals.end());
  std::vector<Expression> roots;
  for (const Rational& value : all_rationals) roots.push_back(canon_rat_expr(value));
  roots.insert(roots.end(), symbolic.begin(), symbolic.end());
  return roots;
}

// Enumeracao formal COMPLETA sob ClosedFormPolicy::RootObjects: root_of(p_canonico, k) para
// todo k em 0..grau-1. CONVENÇÃO SLD-03: o polinomio armazenado e a forma CANONICA MÔNICA do
// original (normalizacao exata por canon_rat_div; escalares nao alteram raizes — representacoes
// escaladas do mesmo polinomio caem na MESMA familia, dedup por compare_root_of_families).
// O indice k e a ENUMERACAO FORMAL dos ramos sobre o polinomio monico canonico, deterministica
// por construcao; a atribuicao SEMANTICA (qual raiz algebraica real corresponde a qual indice —
// ordenacao real, ramo principal) permanece GAP ate existir motor de isolamento (STURM/CPL-03):
// nada de "a raiz k e a maior" sem prova. Raizes racionais ja encontradas estao entre elas, sem
// duplicidade: a enumeração cobre TODAS as raizes complexas do polinomio, redutiveis ou nao —
// a completude nao depende de irreducibilidade (que e um claim SEPARADO, certificado por
// certify_polynomial_structure quando decidivel).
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

// Ramo cubico de um resíduo SEM raizes racionais: classifica pelo discriminante e devolve o
// conjunto daquele ramo. Sob Real o caso um-real fecha completo; sob Complex o par conjugado
// falta (gap D28) => partial=true reportado ao chamador.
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
      const auto real_root = cubic_one_real_root(*form);
      if (!real_root) return root_failed(FailureKind::NotSupported);
      result.roots.push_back(*real_root);
      result.partial = domain != SolveDomain::Real;
      return result;
    }
  }
  return root_failed(FailureKind::NotSupported);
}

std::vector<Expression> without_complex_numbers(std::vector<Expression> roots) {
  roots.erase(std::remove_if(roots.begin(), roots.end(),
                             [](const Expression& root) { return is_complex_number(root); }),
              roots.end());
  return roots;
}

// Ramo quartico: bicadraticas fecham por radicais aninhados; Demais tentam Ferrari com
// resolvente racional quadrada. Quando os dois ramos acima falham, a fatoracao Q explicita
// [GAP-AJ/SHC-065] fecha as redutiveis sem raiz racional (duas Bhaskara sobre fatores inteiros
// verificados por expansao). Sem nada disso (ou sob Real sem classificacao de realidade — Sturm)
// a ausencia e honesta: NotSupported, nunca palpite.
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

// Decisao unica quando a sondagem de Raiz Racional esgota sem sucesso no resíduo:
// RootObjects (nao-Real) enumera o polinomio ORIGINAL; casos fechaveis (cubico/quartico)
// usam Cardano/Ferrari; o resto permanece NotSupported (Abel-Ruffini/gap declarado).
// Auto: tenta o fechado primeiro (cúbica/quártica) e só cai para a enumeração
// rootof quando o fechado falha — melhor resultado quando existe, completude
// garantida quando não. Radicals explícito nunca enumera (gap declarado).
RootFinding stuck_dispatch(const DensePoly& original, const DensePoly& residual,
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

// Fechamento direto de grau <= 2 (o passo de tracing da fórmula vive em low_degree_roots).
RootFinding low_degree_result(const DensePoly& coeffs, const Expression& var, SolveDomain domain) {
  RootFinding result;
  result.roots = low_degree_roots(coeffs, var, domain);
  return result;
}

RootFinding find_roots(DensePoly coeffs, const Expression& var, SolveDomain domain,
                       ClosedFormPolicy policy, std::size_t trial_limit) {
  const DensePoly original = coeffs;
  if (coeffs.size() <= 3) return low_degree_result(coeffs, var, domain);   // grau <= 2: fórmula
  solver_detail::RationalTriedSet tried;   // [MAP-VECTOR] conjunto como par {chave,chave} — mesma ordem, sem _Rb_tree
  std::vector<Rational> found;
  while (coeffs.size() >= 4) {   // grau >= 3: sondagem por raizes racionais + deflacao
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
    tried.insert({*probe.root, *probe.root});
    found.push_back(*probe.root);
    coeffs = *deflated;
  }
  RootFinding result;
  result.roots = ordered_merge(found, low_degree_roots(coeffs, var, domain));
  return result;
}

std::optional<DensePoly> normalize_equation(const Expression& equation, const Expression& var,
                                            const Assumptions& assumptions) {
  const Expression difference = ast_arg_at(equation, 0) - ast_arg_at(equation, 1);
  return solver_detail::univariate_coeffs(difference, var, assumptions);
}

// [F1-1] Substituição estrutural var→value (ponte privada; o público é algebra/substitute —
// camada de solver não depende de algebra). Usada só para AVALIAR candidatos contra os polos.
std::vector<std::vector<Replacement>> wrap(const Expression& var,
                                           const std::vector<Expression>& values);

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
  return changed ? rebuild(node.type(), children) : node;
}

// Polo IDENTICAMENTE zero em root (como função racional nos átomos restantes): prova que o
// candidato está fora do domínio publicado. nullopt do canon ⇒ indecidido (nullopt — o
// chamador degrada o status, nunca sobrepinta).
std::optional<bool> root_at_pole(const Expression& root, const Expression& denom,
                                 const Expression& var) {
  CanonBudget budget{4096};
  const auto form = canon_rational_form(replace_variable_node(denom, var, root), Assumptions{},
                                        budget);
  if (!form) return std::nullopt;
  return canon_is_zero(form->num);
}

// Domínio da solução: nonzero(denom_i) por denominador ORIGINAL coletado (anti-SOLV-003:
// coletado via AST, jamais hardcode). Literais ≠ 0 já são não-nulos por aritmética (sem ruído).
// [CANON-NONZERO] o sujeito VIAJA na forma canônica dos zeros: denom = b^e (e racional ≠ 0)
// publica nonzero(b), mesma regra do calculus (integ_detail.cpp peel_power_base, 632e9c6) —
// medido antes: solve(sin(sqrt(k)*x)==0,x) publicava nonzero(k^(1/2)).
void publish_domain_condition(Assumptions* conditions, const Expression& denom) {
  if (denom.type() == NodeType::Rational) return;
  // dedup compara pela MESMA forma publicada: variantes que pelejam para b não duplicam.
  if (conditions->has_nonzero(detail::peel_nonzero_subject(denom))) return;
  *conditions = conditions->with(detail::nonzero_canonical(denom));
}

// Filtra candidatos que caem IDENTICAMENTE no locus polo de algum denominador (raiz estranha
// de domínio). Devolve {mantidos, todos decididos}: indecidido em algum polo ⇒ false
// (quem chama degrada p/ Unknown).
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

// Desfecho único do numerador P(x): vazio ⇒ identidade racional (canal SOLV-D1 intacto +
// domínios); constante ≠ 0 ⇒ vazio LEGÍTIMO; grau ≥ 1 ⇒ fluxo existente de find_roots + filtro
// de polos + condições de domínio publicadas.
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
  for (const Expression& denom : form.denominators) publish_domain_condition(&outcome.conditions, denom);
  TRACE_STEP("solve/rational_reduce", equation, Expression(),
             "F1-1: redução common-denominator exata ⇒ igualdade de numeradores P(x)=0 com "
             "domínios nonzero(denom_i) publicados (anti-SOLV-003)");
  return outcome;
}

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

std::vector<std::vector<Replacement>> wrap(const Expression& var,
                                           const std::vector<Expression>& values) {
  std::vector<std::vector<Replacement>> solutions;
  for (const Expression& value : values) solutions.push_back({Replacement{var, value}});
  return solutions;
}

SolutionSet intersect_rational_roots(const std::vector<DensePoly>& polys, const Expression& var,
                                     SolveDomain domain, std::size_t trial_limit);

}  // namespace

const char* solve_domain_name(SolveDomain domain) {
  switch (domain) {
    case SolveDomain::Complex: return "complex";
    case SolveDomain::Real: return "real";
    case SolveDomain::Integer: return "integer";
  }
  return "?";
}

const char* solve_status_name(SolveStatus status) {
  switch (status) {
    case SolveStatus::Complete: return "complete";
    case SolveStatus::Generic: return "generic";
    case SolveStatus::BranchLimited: return "branch-limited";
    case SolveStatus::Unknown: return "unknown";
  }
  return "?";
}

// [SPRINT-0/RECUSAS-CRUAS] ponto ÚNICO dos literais canônicos do canal tipado (política de
// strings docs/politica_strings.md + failure_matrix regra 4): consumers publicam daqui, nunca
// inventam texto próprio. Literais ASCII snake_case ≤ SYM_UI_MAX_QUAL; nunca renumerar (DEC-35).
const char* solve_refusal_name(SolveRefusal refusal) {
  switch (refusal) {
    case SolveRefusal::None: return "none";
    case SolveRefusal::NonlinearSystemOutsideSlice: return "nonlinear_system_out_of_slice";
    case SolveRefusal::RelationNotAnEquation: return "relation_not_an_equation";
  }
  return "unclassified_solve_refusal";   // fora de faixa: nome honesto, nunca string nula
}

const char* closed_form_policy_name(ClosedFormPolicy policy) {
  switch (policy) {
    case ClosedFormPolicy::Radicals: return "radicals";
    case ClosedFormPolicy::RootObjects: return "root-objects";
    case ClosedFormPolicy::Auto: return "auto";
  }
  return "?";
}

namespace {

// [BUG-22] ZERO-SET DE RADICAIS: pow(u, r) = 0 com r RACIONAL > 0 e u polinomial na incognita
// equivale a u = 0 SEM hipotese sobre a base — para u != 0 vale |u^r| = |u|^r != 0 em QUALQUER
// ramo (log definido no nao-nulo); logo as raizes de u sao exatamente os zeros, completa por
// prova. Expoente <= 0 (0^-n explode; u^0 pertence a DEC-09/DEC-13), RHS != 0 literal ou
// radicando nao-polinomial seguem o fluxo anterior intacto (ausencia honesta).
std::optional<SolutionSet> radical_zero_set(const Expression& equation, const Expression& var,
                                            const SolveOptions& options) {
  if (ast_arg_count(equation) != 2) return std::nullopt;
  const auto rhs = ast_arg_at(equation, 1).try_rational();
  if (!rhs || !rhs->is_zero()) return std::nullopt;   // so zero-set literal (outros RHS: ausente)
  const Expression lhs = ast_arg_at(equation, 0);
  if (lhs.type() != NodeType::Pow || ast_arg_count(lhs) != 2) return std::nullopt;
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
  TRACE_STEP("solve/radical_zero_set", equation, list(found.roots),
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

// Expoente racional de um nó: Rational direto (sqrt(x) desugariza p/ 1/2) OU torre
// literal Pow(q, m) com q, m racionais e m inteiro (x^(1/2) chega como Pow(2, -1)
// pela convenção divisão=potência −1 — CONS-01). Sem isto, x^(1/2)==2 recusava
// enquanto sqrt(x)==2 fechava: mesmo termo, duas representações do expoente.
std::optional<Rational> literal_rational_exponent(const Expression& node) {
  if (const auto direct = node.try_rational()) return direct;
  // Divisão 1/q dentro de ^ chega como Mul(1, Pow(q, -1)) (o parser não dobra o 1):
  // produto de fatores racionais == 1 com UMA torre literal Pow(q, inteiro) restante.
  if (node.type() == NodeType::Mul) {
    std::vector<Expression> factors;
    canon_flatten(node, NodeType::Mul, factors);
    const Expression non_rational = [&] {
      const Expression* only = nullptr;
      Rational product(1);
      for (const Expression& factor : factors) {
        if (const auto rat = factor.try_rational()) {
          product = canon_rat_mul(product, *rat);
        } else if (only == nullptr) {
          only = &factor;
        } else {
          return Expression();
        }
      }
      return (!only || !product.is_one()) ? Expression() : *only;
    }();
    if (!non_rational.is_null()) return literal_rational_exponent(non_rational);
    return std::nullopt;
  }
  if (node.type() != NodeType::Pow || ast_arg_count(node) != 2) return std::nullopt;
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

std::optional<PureRootCase> read_pure_root_case(const Expression& equation, const Expression& var,
                                                const ResourceLimits& limits,
                                                PureRootRead* ceiling = nullptr) {
  if (ceiling != nullptr) *ceiling = PureRootRead::NotPureRoot;
  if (ast_arg_count(equation) != 2) return std::nullopt;
  const Expression lhs = ast_arg_at(equation, 0);
  if (lhs.type() != NodeType::Pow || ast_arg_count(lhs) != 2) return std::nullopt;
  const auto exponent = literal_rational_exponent(ast_arg_at(lhs, 1));
  if (!exponent || exponent->sign() <= 0) return std::nullopt;   // expoente nao-fracionario positivo
  const Integer denominator = exponent->denominator();
  if (denominator < Integer{2} || !denominator.fits_long_long()) return std::nullopt;
  const Integer numerator = exponent->numerator();
  if (!numerator.fits_long_long()) return std::nullopt;   // p gigante: ausencia honesta, sem palpite
  const auto coeffs = solver_detail::univariate_coeffs(ast_arg_at(lhs, 0), var, Assumptions{});
  if (!coeffs || coeffs->empty()) return std::nullopt;   // radicando nao-polinomial: fluxo intacto
  const long long budget = std::max<long long>(limits.iterations, 2);
  if (denominator.to_long_long() > budget) {
    // The index is the ONLY blocker here: every other RAD-01 condition was readable. Reporting the
    // ceiling lets the caller publish a NAMED refusal; the returned value stays nullopt either way,
    // so no solution is ever fabricated and neighbouring shapes keep their previous route.
    if (ceiling != nullptr) *ceiling = PureRootRead::IndexAboveIterationCeiling;
    return std::nullopt;
  }
  PureRootCase matched;
  matched.radicand = *coeffs;
  matched.rhs = ast_arg_at(equation, 1).try_rational();
  matched.index = denominator.to_long_long();   // seguro: fits_long_long+orcamento ja conferidos
  matched.numerator = numerator.to_long_long();   // seguro: fits_long_long conferido acima
  return matched;
}

// [SLD-08.a] Raiz n-esima EXATA de inteiro nao-negativo por busca binaria monotona (k^n é
// crescente em k>=1): devolve o nullo quando nao existe raiz exata ou o orcamento esgota.
// Aritmetica inteira arbitraria via Integer::pow — nenhuma segunda verdade, nenhum float.
std::optional<Integer> integer_nth_root(const Integer& value, unsigned degree, long long budget) {
  if (value.is_zero()) return Integer{0};
  if (value.is_negative() || degree < 2) return std::nullopt;
  Integer low{1}, high = value;
  for (long long spent = 0; low <= high && spent <= budget; ++spent) {
    const Integer mid = (low + high) / Integer{2};
    const Integer power = mid.pow(degree);
    if (power == value) return mid;
    if (power < value) low = mid + Integer{1};
    else high = mid - Integer{1};
  }
  return std::nullopt;   // orcamento esgotado ou raiz nao-exata: ausencia honesta, nao truncamento
}

// [SLD-08.a] Raiz n-esima racional de Rational >= 0 normalizado (par num/den exato); nullopt
// quando qualquer lado nao extrai em Q (a real pode existir irracional — recusa nomeada depois).
std::optional<Rational> rational_nth_root(const Rational& value, unsigned degree, long long budget) {
  if (value.is_negative()) return std::nullopt;   // defensivo: caller so passa c^q com c>=0
  const auto num = integer_nth_root(value.numerator(), degree, budget);
  const auto den = integer_nth_root(value.denominator(), degree, budget);
  if (!num || !den) return std::nullopt;
  return Rational(*num, *den);
}

SolutionSet refuse_radical_rhs(const Expression& equation, const char* reason) {
  (void)equation;
  (void)reason;   // só o canal de tracing consome (evapora quando SYMMATH_TRACE está off)
  TRACE_STEP("solve/radical_rhs_refusal", equation, Expression(), reason);
  return failed_set(FailureKind::NotSupported);
}

// Cauda compartilhada RAD-01/SLD-08.a: publica as raizes de u - value. Com fractional_power
// (expoente p/q com p>=2) o ramo principal abriga pontos de ramo complexos FORA de Q (ex.:
// y^{3/2}=8 tambem vale em -2±2√3·i sob ramo principal), logo apenas domain Real fecha
// COMPLETE; nos demais dominios os valores publicados seguem PROVADOS por substituicao e o
// status rebaixa para Unknown (ausencia de completude, nunca valor sob hypothese).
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

// [SLD-08.b] RHS SIMBÓLICO sob hipótese DECLARADA no canal de Assumptions (precedente BUG-21
// simplify / DEC-04): pow(y,1/q)=a com positive(a)/greater(a,c≥0) declarado ⇒ y=a^q.
// Prova nos dois sentidos SOB a hipótese viajante:
//   (=>) ramo principal: (y^{1/q})^q = y vale para todo y (exp(q·(1/q)·Log y) = y), elevar dá
//        y = a^q sem ambiguidade de sinal — a unicidade vale até em ℂ (ramo principal é unívoco);
//   (<=) y = a^q com a>0 real: (a^q)^{1/q} = exp((1/q)(q·ln a)) = a (identidade da fusão de
//        torre BUG-21/canal positive — mesmo parâmetro que o motor já folda).
// Escopo mínimo do card: radicando EXATAMENTE a incógnita e numerador p==1 (extrair a^q com q
// ímpar/par para base positiva não exige machinery adicional). Sem declaração de positividade
// (ou com nonzero/real puros) mantém-se a recusa nomeada RAD-01 — nenhuma segunda verdade:
// o canal é o MESMO Assumptions que entra em solve(), encaminhado sem cópia semântica.
bool radicand_is_unknown(const DensePoly& radicand) {
  return radicand.size() == 2 && radicand[0].is_zero() && radicand[1].is_one();
}

// Conjunto viajante: copia os itens declarados SOBRE o símbolo do RHS (Positive/Greater/...);
// nada além do declarado viaja (sem inferência — contrato do próprio Assumptions).
Assumptions traveling_symbol_hypotheses(const Assumptions& assumptions, const Expression& symbol) {
  std::vector<Assumption> items;
  for (const Assumption& item : assumptions.items())
    if (expr_equal(item.subject, symbol) || expr_equal(item.lhs, symbol)) items.push_back(item);
  return Assumptions(std::move(items));
}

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

std::optional<SolutionSet> radical_rhs_set(const Expression& equation, const Expression& var,
                                           const Assumptions& assumptions,
                                           const SolveOptions& options) {
  PureRootRead read = PureRootRead::NotPureRoot;
  const auto matched = read_pure_root_case(equation, var, options.limits, &read);
  if (!matched) {
    // [SLD-08c] Index above the declared iteration ceiling: route through the established named
    // refusal family (same stage and same FailureKind as the other RAD-01 refusals, no new channel),
    // instead of dropping into the generic NotSupported route that records nothing.
    if (read == PureRootRead::IndexAboveIterationCeiling)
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
    if (rhs_expr.type() == NodeType::Pow && ast_arg_count(rhs_expr) == 2) {
      const auto rhs_exponent = literal_rational_exponent(ast_arg_at(rhs_expr, 1));
      if (rhs_exponent && *rhs_exponent == Rational(matched->numerator, matched->index)) {
        const Expression reduced =
            make_fn(FnKind::EvEqual, {ast_arg_at(ast_arg_at(equation, 0), 0), ast_arg_at(rhs_expr, 0)});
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
    const auto hypothesized = symbolic_hypothesis_root_set(*matched, equation, var, assumptions);
    if (hypothesized) return *hypothesized;
    return refuse_radical_rhs(
        equation,
        "RAD-01/SLD-08.b: pow(u,r)=c com c SIMBOLICO sem positive/greater(c,c>=0) declarado: "
        "sinal indecidivel => ausencia nomeada (nao publica raizes de u=c^q sob hypothese de "
        "signo do RHS nao declarada no canal de conditions)");
  }
  if (matched->rhs->is_negative())
    return refuse_radical_rhs(
        equation,
        "RAD-01: pow(u,1/q)=c com c NEGATIVO literal: a raiz principal nunca vale c<0 => ausencia "
        "nomeada (sem publicacao de valor; c=0 cai no irmao zero-set BUG-22)");
  // c >= 0 aritmeticamente decidido: publica as raizes de u - t (prova no cabecalho do tipo).
  const Rational target(matched->rhs->numerator().pow(static_cast<unsigned>(matched->index)),
                        matched->rhs->denominator().pow(static_cast<unsigned>(matched->index)));
  if (matched->numerator == 1)   // porta RAD-01 pura: t = c^q direto (bytes semanticos intactos)
    return shifted_root_set(matched->radicand, target, equation, var, options, false);
  // [SLD-08.a] p >= 2: u^{p/q}=c <=> u = t com t = raiz p-esima NAO-NEGATIVA de c^q em Q
  // (monotonicidade de k↦k^{p/q} em [0,∞) fecha os dois sentidos; base<0 cai fora do ramo).
  const auto root = rational_nth_root(target, static_cast<unsigned>(matched->numerator),
                                      std::max<long long>(options.limits.iterations, 2));
  if (!root)
    return refuse_radical_rhs(
        equation,
        "SLD-08.a: pow(u,p/q)=c com p>=2 e raiz p-esima de c^q NAO-EXATA em Q => ausencia nomeada "
        "(a solucao real pode ser irracional; sem fabricacao de radical simbolico)");
  return shifted_root_set(matched->radicand, *root, equation, var, options, true);
}

// SLD-02: uma ÚNICA recusa do canon fecha quando a camada quadrática paramétrica a aceita.
// Sistemas mistos ou multiplas recusas permanecem NotSupported (interseção de radicais
// simbolicos exigiria avaliar equalidade — sem canal de conditions, gap declarado).
//
// N1/OPCAO_B: com hypotheses explicitas (Nonzero(A) + Real(coeficientes) + claim de sinal sobre
// o discriminante) o MESMO par fecha CLASSIFICADO por casus, publicando as hypothesis em
// `conditions` com status Complete. Sob Real, o casus D<0 prova que nao ha raiz real (par
// conjugado => conjunto completo vazio). Sem claim aplicavel cai no par formal+Unknown de f1bea52.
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

bool principal_trig_of(const Expression& term, const Expression& unknown) {
  if (term.type() != NodeType::Fn || ast_arg_count(term) != 1 || ast_arg_at(term, 0) != unknown)
    return false;
  // [CAT-C] pertinência via CATÁLOGO (TRA-42): solver-trig3 = kCircularOnly {Sen,cos,tan},
  // declarado UMA vez em src/internal/fn_catalog.cpp (mesmo conjunto do gate antigo).
  return internal::fn_in_family(term.fn_kind(), internal::kCircularOnly);
}

bool branch_ambiguous_equation(const Expression& difference, const Expression& unknown) {
  std::vector<Expression> terms;
  canon_flatten(difference, NodeType::Add, terms);
  bool trig_found = false;
  for (const Expression& term : terms) {
    if (principal_trig_of(term, unknown)) { trig_found = true; continue; }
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

bool is_outer_fn(const Expression& node, FnKind kind) {
  return node.type() == NodeType::Fn && ast_arg_count(node) == 1 && node.fn_kind() == kind;
}

SolutionSet refuse_exp_log_route(const Expression& equation, const char* reason) {
  (void)equation;
  (void)reason;   // só o canal de tracing consome (evapora quando SYMMATH_TRACE está off)
  TRACE_STEP("solve/exp_log_refusal", equation, Expression(), reason);
  return failed_set(FailureKind::NotSupported);
}

void merge_travel_conditions(Assumptions* target, const Assumptions& extra) {
  for (const Assumption& item : extra.items()) *target = target->with(item);
}

// Grau-1 subjacente (DEC-28): A − target = 0 fecha por parametric_linear_root landed. O leitor
// paramétrico já garante grau ≤ 1 (grau ≥ 2 cai na Bhaskara de SLD-02, fora daqui); líder
// literal ⇒ não-nulidade PROVADA por aritmética (sem condição); líder com símbolo ⇒
// nonzero(líder) publicada cobrindo o degenerado (contrato do card: positive(c)∧nonzero(a)).
std::optional<SolutionSet> affine_target_set(const Expression& difference, const Expression& var) {
  const auto linear = solver_detail::parametric_linear_root(difference, var);
  if (!linear) return std::nullopt;   // fora do grau-1 afim: fluxo legado permanece intacto
  SolutionSet solved = closed_set(wrap(var, {linear->root}));
  solved.conditions = linear->conditions;
  return solved;
}

// R1: exp(A)=c — ver cabeçalho da seção. Cero/negativo literais decididos por aritmética;
// símbolo exige positive declarado e a hipótese MESMA declaração viaja (sem segunda verdade).
std::optional<SolutionSet> exp_value_route(const Expression& equation, const Expression& var,
                                           const Expression& arg, const Expression& value,
                                           const Assumptions& assumptions) {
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
  auto solved = affine_target_set(arg - make_fn(FnKind::Log, {folded_value}), var);
  if (!solved) return std::nullopt;
  if (!literal)
    merge_travel_conditions(&solved->conditions, traveling_symbol_hypotheses(assumptions, folded_value));
  TRACE_STEP("solve/exp_value_route", equation, list({solved->solutions.front()[0].to}),
             "SOLV-F3 R1: exp(A)=c ⇒ A−log(c)=0 pelo grau-1 parametric_linear_root landed "
             "(positive(c) declarado viaja; c∈Q>0 decidido por aritmetica)");
  return solved;
}

// R3: log(A)=c — sob o log PRINCIPAL da casa (convenção log: log(exp(1))→1, exp(log(2))→2),
// log é injetiva em ℂ\{0}: log(A)=c ⇔ A=exp(c) UNICAMENTE. Para c RACIONAL literal (real),
// exp(c)>0 é decidido por ARITMÉTICA (precedente RAD-01) — o domínio é provado, não presumido,
// logo o gate de positive(A) NÃO se aplica. Para c simbólico, Im(c)∈(−π,π] é indecidível:
// mantém-se o gate DEC-28 (positive(A) declarado viaja em conditions).
std::optional<SolutionSet> log_value_route(const Expression& equation, const Expression& var,
                                           const Expression& arg, const Expression& value,
                                           const Assumptions& assumptions) {
  // Dobrar o valor antes do teste de literal (bindings textuais: log(x)==1+1).
  const Expression folded_value = expand(value);
  const bool literal_value = folded_value.try_rational().has_value();
  if (!literal_value && !assumptions.has_positive(arg))
    return refuse_exp_log_route(
        equation,
        "SOLV-F3: log(A)=c com c SIMBOLICO sem positive(A) DECLARADO: o dominio do log e hipotese "
        "que precisa viajar (DEC-28 fatia-1) => ausencia nomeada, nunca valor sob dominio presumido");
  auto solved = affine_target_set(arg - make_fn(FnKind::Exp, {folded_value}), var);
  if (!solved) return std::nullopt;
  if (!literal_value)
    merge_travel_conditions(&solved->conditions, traveling_symbol_hypotheses(assumptions, arg));
  TRACE_STEP("solve/log_value_route", equation, list({solved->solutions.front()[0].to}),
             "SOLV-F3 R3: log(A)=c ∧ positive(A) ⇒ A−exp(c)=0 (grau-1 landed; dominio do log "
             "viaja fiel em conditions — precedentes SLD-08.b)");
  return solved;
}

// [DEC-37 GAP-I] Diferença POLINOMIAL GENUÍNA de grau >= 2 com coeficientes racionais (g,h
// polinomiais): a publicação é EXATAMENTE o que o machinery poly enumera sobre g−h —
// find_roots (fórmula fechada grau ≤ 2; sondagem racional + deflação Ruffini e Cardano/root_of
// conforme a política do chamador). Status/conditions/provenance são HERDADOS VERBATIM do
// RootFinding (partial permanece Unknown — gap D28); jamais raiz-principal nem upgrade de
// status além do herdado (classe S1 explicitamente fora desta fatia).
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
  merge_travel_conditions(&solved.conditions, traveled);
  TRACE_STEP("solve/injectivity_poly_difference", equation, Expression(),
             "DEC-37: injetividade colapsa para g−h polinomial genuíno — conjunto completo "
             "enumera pelo machinery poly existente (status/conditions herdados verbatim)");
  return solved;
}

// Pré-condição da injetividade do log: positive(A)∧positive(B) DECLARADOS e as MESMAS
// hipóteses viajam em conditions (DEC-09=A). nullopt quando falta qualquer positivo — quem
// chama mantém a ausência nomeada intacta.
std::optional<Assumptions> log_domain_travel(const Assumptions& assumptions,
                                             const Expression& arg_a, const Expression& arg_b) {
  if (!assumptions.has_positive(arg_a) || !assumptions.has_positive(arg_b)) return std::nullopt;
  Assumptions traveled;
  merge_travel_conditions(&traveled, traveling_symbol_hypotheses(assumptions, arg_a));
  merge_travel_conditions(&traveled, traveling_symbol_hypotheses(assumptions, arg_b));
  return traveled;
}

// Casos DEGENERADOS da diferença racional com prova: A≡B ⇒ identidade (SOLV-D1, jamais vaziedade
// falsa); constante ≠ 0 ⇒ vazio PROVAado. nullopt fora dos dois casos (grau ≥ 1 genuíno segue
// o fluxo próprio da porta — grau-1 landed ou machinery poly [DEC-37]).
std::optional<SolutionSet> rational_degenerate_set(
    const Expression& equation,
    const std::optional<solver_detail::DensePoly>& coeffs, const Assumptions& traveled) {
  if (!coeffs) return std::nullopt;
  if (coeffs->empty()) {   // A ≡ B: todo x satisfaz (sem canal de família — SOLV-D1)
    SolutionSet identity = identity_system_set({equation});
    merge_travel_conditions(&identity.conditions, traveled);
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

// Desfecho compartilhado de injetividade f(A)=f(B) ⇔ A=B (f injective no contexto declarado):
// diferença puramente racional classifica os casos DEGENERADOS com prova (A≡B identidade; A−B
// constante ≠ 0 ⇒ vazio provado); grau ≥ 2 genuíno herda o machinery poly por completo
// [DEC-37]; grau-1 segue o fast-path landed intacto. Para o log os positivos declarados nos
// DOIS argumentos são pré-condição e viagem em conditions.
// Família de injetividade sob Complex (R2 estendida): f(A)=f(B) ⇔ A−B ∈ period·ℤ
// (f = exp: period = 2πi, núcleo do exp; f = a^·: period = 2πi/ln(a), núcleo de a^·).
// Diferença afim c1·var+c0 (c1,c0 ∈ Q, c1≠0) ⇒ x = −c0/c1 + period·k/c1 (k∈ℤ); diferença
// quadrática a·var²+b·var+c ⇒ Bhaskara parametrizada por k: x = (−b ± √(b²−4a(c−period·k)))/(2a)
// — ambos geradores + integer(k), Complete sob coeficientes racionais. Cúbica deprimida com
// p==0 ⇒ ω^j·(−q−period·k/a)^(1/3) − shift. Cúbica com p≠0 ou diferença não-polinomial
// (ex.: exp(sin x)=exp(sin 1)) ⇒ recusa nomeada (Cardano com ramos principais inseguro).
std::optional<SolutionSet> exp_complex_family(const Expression& equation, const Expression& var,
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
    const Expression omega = complex_number(rational(-1, 2), sqrt3);
    const Expression omega_sq = complex_number(rational(-1, 2),
                                               calc_detail::fold_exact(make_mul({number(-1), sqrt3})));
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
  merge_travel_conditions(&solved->conditions, traveled);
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
                                                  const Assumptions&);
std::optional<SolutionSet> outer_fn_side_route(const Expression& equation, const Expression& var,
                                               const Expression& lhs, const Expression& rhs,
                                               const Assumptions& assumptions,
                                               const SolveOptions& options, FnKind kind,
                                               bool log_injection, ValueRoute value_route) {
  if (is_outer_fn(rhs, kind))
    return injectivity_route(equation, var, ast_arg_at(lhs, 0), ast_arg_at(rhs, 0), assumptions, options,
                             log_injection);
  if (mentions(rhs, var)) return std::nullopt;   // RHS com a incógnita: fora da fatia
  return value_route(equation, var, ast_arg_at(lhs, 0), rhs, assumptions);
}

std::optional<SolutionSet> exp_side_route(const Expression& equation, const Expression& var,
                                          const Expression& lhs, const Expression& rhs,
                                          const Assumptions& assumptions,
                                          const SolveOptions& options) {
  return outer_fn_side_route(equation, var, lhs, rhs, assumptions, options, FnKind::Exp, false,
                             &exp_value_route);
}

std::optional<SolutionSet> log_side_route(const Expression& equation, const Expression& var,
                                          const Expression& lhs, const Expression& rhs,
                                          const Assumptions& assumptions,
                                          const SolveOptions& options) {
  return outer_fn_side_route(equation, var, lhs, rhs, assumptions, options, FnKind::Log, true,
                             &log_value_route);
}

// R5: pow(a,n)=c — rota exponencial com CASUÍSTICA DE BASE (SOLV-F3 fatia-2 / DEC-28):
//   base 1 literal  ⇒ decisão NOMEADA por aritmética: c=1 ⇒ identidade (todo n satisfaz;
//                     tautologia SOLV-D1, jamais proven_empty falsa); c≠1 literal ⇒ vazio
//                     PROVAado (1^n ≡ 1 ≠ c); c simbólico sem declaração ⇒ AUSÊNCIA NOMEADA.
//   base 0 literal  ⇒ domínio dependente do sinal do expoente (0^n vale 0 para n>0, é
//                     indefinido para n<0 e indeterminado em n=0): sem hypothesis sobre n não
//                     há fecho nem canal de família ⇒ RECUSA nomeada (tratamento declarado).
//   base racional negativa ⇒ potências reais multivaloradas/dependentes de ramo (classe S1:
//                     fronteira é o SINAL DA BASE) ⇒ RECUSA nomeada.
//   base simbólica   ⇒ exige positive(a)∧nonzero(a−1) DECLARADOS no canal de hypotheses; as
//                     MESMAS declarações viajam em conditions (sem segunda verdade, DEC-09=A).
// Depois do gate: a^n=c ⇔ n − log(c)/log(a)=0 fecha pelo grau-1 parametric_linear_root landed
// (expoente possivelmente afim em var; nonzero(líder) cobre o degenerado, coerente DEC-S2).
// RHS sob o gate positivo (imagem de a^n ⊆ (0,+∞)): c=0 ⇒ vazio PROVAado (a^n nunca anula);
// c<0 ⇒ AUSÊNCIA NOMEADA; c simbólico sem positive(c) ⇒ AUSÊNCIA NOMEADA.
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

// Casos do RHS sob o gate de base positiva: zero ⇒ prova de vacuidade; negativo e simbólico-sem-
// declaração ⇒ ausência nomeada. nullopt ⇒ seguir ao fecho formal.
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

// Injetividade de potência: a^u == a^v ⇔ u−v ∈ (2πi/ln a)·ℤ (núcleo de a^· sob Complex;
// sob Real, a>0 injetiva ⇒ u==v). Mesmos gates de base da rota de valor (base 1 ⇒ identidade;
// 0/negativa ⇒ recusa nomeada; simbólica ⇒ positive(a)∧nonzero(a−1) declarados e viajantes).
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
    merge_travel_conditions(&traveled, traveling_symbol_hypotheses(assumptions, base));
    merge_travel_conditions(&traveled, Assumptions({detail::nonzero_canonical(base - number(1))}));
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
  merge_travel_conditions(&solved->conditions, traveled);
  return solved;
}

std::optional<SolutionSet> power_value_route(const Expression& equation, const Expression& var,
                                             const Expression& lhs, const Expression& rhs,
                                             const Assumptions& assumptions,
                                             const SolveOptions& options) {
  const Expression base = ast_arg_at(lhs, 0);
  const Expression exponent = ast_arg_at(lhs, 1);
  // RHS Pow da MESMA base: injetividade a^u==a^v (antes do gate de RHS livre da incógnita:
  // ambos os expoentes podem conter var).
  if (rhs.type() == NodeType::Pow && ast_arg_count(rhs) == 2 &&
      expr_equal(ast_arg_at(rhs, 0), base))
    return power_injectivity_route(equation, var, base, exponent, ast_arg_at(rhs, 1), assumptions,
                                   options);
  // Fora da fatia: RHS com a incógnita ou expoente constante (igualdade numérica, não exponencial).
  if (mentions(rhs, var) || !mentions(exponent, var)) return std::nullopt;
  const auto base_literal = base.try_rational();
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
  } else if (!assumptions.has_positive(base) ||
             !assumptions.has_nonzero(base - number(1))) {
    return refuse_exp_log_route(
        equation,
        "SOLV-F3 fatia-2: a^n=c com base SIMBOLICA exige positive(a)∧nonzero(a-1) DECLARADOS: "
        "positive garante imagem em (0,+inf), a!=1 garante log(a)!=0 na divisao => ausencia "
        "nomeada (contrato DEC-28; nenhuma inferencia de nonzero/real puros)");
  }
  if (const auto decided = power_rhs_decision(equation, rhs, assumptions)) return *decided;
  const Expression target = make_fn(FnKind::Log, {rhs}) / make_fn(FnKind::Log, {base});
  auto solved = affine_target_set(exponent - target, var);
  if (!solved) return std::nullopt;   // leitura paramétrica fora do grau-1: fluxo legado intacto
  Assumptions traveled;
  if (!base_literal) {
    merge_travel_conditions(&traveled, traveling_symbol_hypotheses(assumptions, base));
    merge_travel_conditions(&traveled, Assumptions({detail::nonzero_canonical(base - number(1))}));
  }
  if (!rhs.try_rational())
    merge_travel_conditions(&traveled, traveling_symbol_hypotheses(assumptions, rhs));
  merge_travel_conditions(&solved->conditions, traveled);
  TRACE_STEP("solve/power_value_route", equation, list({solved->solutions.front()[0].to}),
             "SOLV-F3 fatia-2 R5: a^n=c sob positive(a)∧nonzero(a-1) => n-log(c)/log(a)=0 pelo "
             "grau-1 parametric_linear_root landed (bases racionais decididas por aritmetica; "
             "hipoteses simbolicas viajam em conditions)");
  return solved;
}

// Soma exp(A)+exp(−A)=c com A afim c1·var+c0 (c1,c0 ∈ Q, c1≠0) e c livre de var:
// t=exp(A) satisfaz t+1/t=c ⇔ t²−c·t+1=0, Bhaskara t_±=(c±√(c²−4))/2.
// Sob Complex: A = log(t_±)+2πik (periodo do exp) — família com integer(k), Complete.
// Sob Real: t>0 é necessário (imagem de exp); c<2 ⇒ conjunto vazio PROVADO (c<−2: t_±<0;
// |c|<2: discriminante <0); c≥2 ⇒ A=log(t_±) único por ramo.
std::optional<SolutionSet> exp_sum_route(const Expression& equation, const Expression& var,
                                         const Expression& lhs, const Expression& rhs,
                                         const SolveOptions& options) {
  std::vector<Expression> terms;
  canon_flatten(lhs, NodeType::Add, terms);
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

// Coeficientes afins em EXPRESSIONS livres de var: (slope, intercepto), slope ≠ 0.
// Aceita Add/Mul com um único fator carregando var — cobre (x+1)/(e+1) =
// (x+1)·(e+1)^(−1), cuja constante não é racional (univariate_coeffs exige Q).
std::optional<std::pair<Expression, Expression>> affine_expr_coeffs(const Expression& expr,
                                                                    const Expression& var) {
  if (!mentions(expr, var)) return std::make_pair(number(0), expr);
  if (expr_equal(expr, var)) return std::make_pair(number(1), number(0));
  if (expr.type() == NodeType::Add) {
    std::vector<Expression> terms;
    canon_flatten(expr, NodeType::Add, terms);
    Expression slope = number(0), intercept = number(0);
    for (const Expression& term : terms) {
      const auto part = affine_expr_coeffs(term, var);
      if (!part) return std::nullopt;
      slope = calc_detail::fold_exact(make_add({slope, part->first}));
      intercept = calc_detail::fold_exact(make_add({intercept, part->second}));
    }
    return std::make_pair(slope, intercept);
  }
  if (expr.type() == NodeType::Mul) {
    std::vector<Expression> factors;
    canon_flatten(expr, NodeType::Mul, factors);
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

// [LAMBERT] log(a·x+b) == c·x+d  e  exp(a·x+b) == c·x+d  (a,b,c,d livres de var, a≠0, c≠0):
//   log: a·x+b = e^(c·x+d)  ⇒  x = −W(−(c/a)·e^(d−(c/a)·b))/c − b/a
//   exp: e^(a·x+b) = c·x+d  ⇒  x = −W(−(a/c)·e^(b−(a/c)·d))/a − d/c
// Sob Complex, publicam-se os dois ramos REAIS (W_0 e W_−1: qualquer ramo de W dá raiz
// genuína da equação); sob Real, só W_0 — decidir se o argumento está em [−1/e, 0)
// (existência do ramo W_−1 real) é indecidível em geral. Status Unknown nos dois casos
// (réplicas complexas infinitas fora). c==0 cai nas rotas de valor.
std::optional<SolutionSet> lambert_route(const Expression& equation, const Expression& var,
                                         const Expression& lhs, const Expression& rhs,
                                         const SolveOptions& options, bool is_log) {
  const auto arg_coeffs = affine_expr_coeffs(ast_arg_at(lhs, 0), var);
  const auto rhs_coeffs = affine_expr_coeffs(rhs, var);
  if (!arg_coeffs || !rhs_coeffs) return std::nullopt;
  const Expression A = arg_coeffs->first, B = arg_coeffs->second;
  const Expression C = rhs_coeffs->first, D = rhs_coeffs->second;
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
  if (options.domain != SolveDomain::Real) {
    // Segundo ramo real W_−1: raiz genuína sobre ℂ (argumento nunca é 0: c≠0).
    Expression root_m1 = is_log ? -make_fn(FnKind::LambertWm1, {w_arg}) / C
                                : -make_fn(FnKind::LambertWm1, {w_arg}) / A;
    if (is_log && !expr_equal(B, number(0))) root_m1 = root_m1 - B / A;
    if (!is_log && !expr_equal(D, number(0))) root_m1 = root_m1 - D / C;
    // Ponto de ramificação (w_arg = −1/e): W_0 e W_−1 coincidem, logo as duas
    // formas dobram para a MESMA raiz — publicar uma só (senão o mesmo valor
    // aparece duplicado na lista de resultados).
    if (!expr_equal(simplify(root), simplify(root_m1))) roots.push_back(root_m1);
  }
  SolutionSet solved = closed_set(wrap(var, roots));
  solved.status = SolveStatus::Unknown;   // réplicas complexas infinitas: completude não provada
  TRACE_STEP(is_log ? "solve/lambert_log_affine" : "solve/lambert_exp_affine", equation,
             list({root}), "LAMBERT: log/exp afim vs afim ⇒ ramo principal W_0 (demais ramos fora)");
  return solved;
}

// Porta ÚNICA do roteador (chamada só para equação simples): dispatch por função externa do
// LHS; qualquer forma fora das quatro rotas devolve nullopt e o desfecho legado permanece
// byte-idêntico. Real-first honesto: publicação de valor fora de Real rebaixa Complete →
// Unknown (famílias de ramo: periodicidade 2πk do exp, multivalorado do log complexo).
std::optional<SolutionSet> exp_log_equation_set(const Expression& equation, const Expression& var,
                                                const Assumptions& assumptions,
                                                const SolveOptions& options) {
  if (ast_arg_count(equation) != 2) return std::nullopt;
  const Expression lhs = ast_arg_at(equation, 0);
  const Expression rhs = ast_arg_at(equation, 1);
  std::optional<SolutionSet> routed;
  if (lhs.type() == NodeType::Add)
    routed = exp_sum_route(equation, var, lhs, rhs, options);   // exp(A)+exp(−A)=c
  else if (is_outer_fn(lhs, FnKind::Exp)) {
    routed = exp_side_route(equation, var, lhs, rhs, assumptions, options);
    if (!routed) routed = lambert_route(equation, var, lhs, rhs, options, false);
  } else if (is_outer_fn(lhs, FnKind::Log)) {
    routed = log_side_route(equation, var, lhs, rhs, assumptions, options);
    if (!routed) routed = lambert_route(equation, var, lhs, rhs, options, true);
  }
  else if (lhs.type() == NodeType::Pow && ast_arg_count(lhs) == 2)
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

// Desfecho único das recusas do canon: Bhaskara paramétrico (SLD-02), depois diagnóstico de
// ramo DEC-04=B, senão NotSupported honesto.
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
    const auto family = solver_detail::trig_family_solution(refused.front(), var);
    if (family) return *family;
  }
  if (refused.size() == 1 && branch_ambiguous_equation(refused.front(), var)) {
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

// Última porta aditiva (equação única): raízes VERIFICADAS-PARCIALMENTE. Candidatos =
// constantes da própria equação (Constant) ∪ {0, ±1, ±2, ±1/2, e, π, −π}; publica só
// quando a substituição no lado esquerdo − direito decide EXATAMENTE 0 (equivalent) —
// não é adivinhação de forma famosa: cada raiz publicada é um fato verificado. Status
// Unknown (completude NÃO provada: ex. log(x)=(x+1)/(e+1) tem segunda raiz via W, fora
// do catálogo) — precedente exp(x)==2 → <unknown> x=log(2). Sem candidato verificado,
// o fluxo de recusa legado permanece intacto.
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
    if (node.type() == NodeType::Constant) consider(node);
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
      // expand() não desce em relações (Fn/EvEqual cai no default), logo os lados
      // são expandidos separadamente e a igualdade remontada.
      if (is_equation(equation) && ast_arg_count(equation) == 2) {
        const Expression lhs = expand(ast_arg_at(equation, 0), assumptions);
        const Expression rhs = expand(ast_arg_at(equation, 1), assumptions);
        if (lhs != ast_arg_at(equation, 0) || rhs != ast_arg_at(equation, 1)) {
          poly = normalize_equation(make_fn(FnKind::EvEqual, {lhs, rhs}), var, assumptions);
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
      const auto radical = radical_zero_set(equations.front(), var, options);
      if (radical.has_value()) return *radical;
      // [RAD-01] Raiz com RHS literal não-nulo: pow(u,1/q)=c ⇒ raízes de u−c^q para c∈Q≥0
      // (hipótese decidida por aritmética; ausência nomeada caso contrário — ver helper).
      const auto with_rhs = radical_rhs_set(equations.front(), var, assumptions, options);
      if (with_rhs.has_value()) return *with_rhs;
      // [SOLV-F3 fatia-1/DEC-28] Roteador exp/log sobre argumento afim (porta ADITIVA: fora
      // das quatro rotas devolve nullopt e o fluxo de recusa legado permanece intacto).
      const auto transcendental =
          exp_log_equation_set(equations.front(), var, assumptions, options);
      if (transcendental.has_value()) return *transcendental;
      // Inversão: função no RHS (1==log(x), 4==sqrt(x), 0==sqrt(x)) — as rotas leem o
      // LHS como lado funcional. Tenta a equação com os lados trocados somente quando
      // o fluxo direto devolveu nullopt; recusas nomeadas do fluxo direto ficam intactas.
      if (is_equation(equations.front()) && ast_arg_count(equations.front()) == 2) {
        const Expression swapped = make_fn(FnKind::EvEqual, {ast_arg_at(equations.front(), 1),
                                                              ast_arg_at(equations.front(), 0)});
        if (const auto r = radical_zero_set(swapped, var, options)) return *r;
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

// Interseção de varias equações: só viável quando TODAS fecham em raizes racionais — a
// satisfacao cruzada exige avaliacao exata (Horner), impossivel em raizes simbolicas ainda.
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

void sld05_accumulate(CanonPoly& target, MonoKey key, const Rational& coeff) {
  Rational& slot = target[key];
  slot = canon_rat_add(slot, coeff);
}

// Renderização sem termos nulos (dono único: canon_render com ordem da camada racional).
std::optional<Expression> sld05_render(const CanonPoly& poly, const CanonAtoms& atoms) {
  CanonPoly clean;
  for (const auto& [mono, coeff] : poly)
    if (!coeff.is_zero()) clean[mono] = coeff;
  return canon_render(clean, atoms, CanonRenderOrder::DegreeDesc);
}

// Classifica os monômios de uma diferença: fator-incógnita vira coluna, átomo livre vira parte
// do coeficiente (Q-átomos) e o monômio sem NENHUMA incógnita vai ao lado direito COM sua parte
// livre preservada (ex.: −a contribui com b_i += +a). Dois átomos-incógnita no
// MESMO monômio (ou expoente inválido) é NÃO-LINEAR => fora do slice DEC-27 (nullopt honesto).
bool sld05_split_row(const CanonPoly& poly, const std::vector<std::string>& keys,
                     std::vector<CanonPoly>& coefficients, CanonPoly& free_side) {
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
      if (exponent != 1u || (column >= 0 && column != candidate)) return false;   // [ALLOC-R1] u32
      column = candidate;
    }
    if (column < 0) sld05_accumulate(free_side, free_part, coeff);
    else sld05_accumulate(coefficients[static_cast<std::size_t>(column)], free_part, coeff);
  }
  return true;
}

// Uma equação EvEqual -> linha de coeficientes + termo independente com sinal trocado:
// diff = lhs−rhs = Σ A_ij·x_j + F_i  =>  A·x = −F_i (mesma convenção de coefficient_arrays).
std::optional<std::pair<Vector, Expression>> sld05_one_row(const Expression& equation,
                                                           const std::vector<std::string>& keys,
                                                           CanonAtoms& atoms, CanonBudget& budget) {
  const auto poly = canon_polynomial(ast_arg_at(equation, 0) - ast_arg_at(equation, 1), Assumptions{},
                                     budget, &atoms);
  if (!poly) return std::nullopt;
  std::vector<CanonPoly> coefficients(keys.size());
  CanonPoly free_side;
  if (!sld05_split_row(*poly, keys, coefficients, free_side)) return std::nullopt;
  Vector entries;
  for (CanonPoly& coefficient : coefficients) {
    const auto rendered = sld05_render(coefficient, atoms);
    if (!rendered) return std::nullopt;
    entries.push_back(*rendered);
  }
  // A·x = −F: o lado direito carrega o termo livre da diferença COM SINAL TROcado.
  CanonPoly rhs_poly;
  for (const auto& [mono, coeff] : free_side) rhs_poly[mono] = canon_rat_neg(coeff);
  const auto rhs = sld05_render(rhs_poly, atoms);
  if (!rhs && !canon_is_zero(rhs_poly)) return std::nullopt;
  return std::make_pair(entries, rhs.value_or(number(0)));
}

struct Sld05LinearForm {
  Matrix a;
  Vector b;
};

// Extração completa: exige QUADRADO (retangular está fora da fatia DEC-27) e linearidade pura.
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

bool sld05_has_symbol(const Expression& node) {
  if (node.type() == NodeType::Symbol) return true;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
    const Expression child = ast_arg_at(node, ast_arg_i);
    if (sld05_has_symbol(child)) return true;
  }
  return false;
}

// Publicação sob condição: só quando determinant() falha NO CAMINHO legítimo e o par
// (matriz, lado direito) fecha Consistent com núcleo vazio pela machinery landed.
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

// Combina relacoes binarias em uma arvore logica deterministica (esquerda-aninhada).
Expression fold_relations(const std::vector<Expression>& terms, bool disjunctive) {
  Expression accumulator;
  for (const Expression& term : terms) {
    if (accumulator.is_null()) { accumulator = term; continue; }
    accumulator = disjunctive ? cond_or({accumulator, term}) : cond_and({accumulator, term});
  }
  return accumulator;
}

// Forma logica completa (análogo de Reduce) projetada do mesmo SolutionSet:
// uma incógnita -> disjunção das raízes; sistema linear único -> conjunção das ligações.
Expression build_statement(const SolutionSet& solved, const std::vector<Expression>& unknowns) {
  if (unknowns.size() == 1) {
    std::vector<Expression> terms;
    for (const std::vector<Replacement>& bindings : solved.solutions)
      if (!bindings.empty()) terms.push_back(cond_equal(unknowns[0], bindings.front().to));
    return fold_relations(terms, true);
  }
  if (solved.solutions.size() != 1) return Expression();
  std::vector<Expression> terms;
  for (const Replacement& binding : solved.solutions[0])
    terms.push_back(cond_equal(binding.from, binding.to));
  return fold_relations(terms, false);
}

}  // namespace

// [ROM-06] Validacao compartilhada das equacoes + dominio entre solve() e solve_one():
// mesma ordem (equacoes primeiro, dominio inteiro depois) e mesmos motivos de recusa.
// [DESIG-FASE3] Aceita tambem FILTROS de desigualdade (relacionais ≠ Equal): entradas que nem
// equação nem filtro seguem recusadas com InvalidArgument (contrato histórico intacto).
std::optional<FailureKind> validate_solve_equations(const std::vector<Expression>& equations,
                                                    SolveDomain domain) {
  for (const Expression& equation : equations)
    if (!is_equation(equation) && !is_inequality_filter(equation))
      return FailureKind::InvalidArgument;
  if (domain == SolveDomain::Integer)
    return FailureKind::NotSupported;   // isolamento de INTEIRAS fora do escopo
  return std::nullopt;
}

/* [DESIG-FASE3] Filtro por INSTANCIÁÇÃO (machinery da fase 1): cada solução candidata passa por
 * TODOS os filtros via verify_relation — Verdadeiro mantém, Falso descarta (prova), Indecidível
 * impede FECHAR o problema: publicar a solução seria alegar algo não-provado e descartá-la em
 * bloco seria ausência fingida ⇒ recusa NotSupported tipada (espelho do Solve::nsmet do WM
 * medido: Solve[Sin[k]>0,k] REFUSED — ausência ≠ palpite). Quando sobrevive ZERO soluções, o
 * vazio sai por closed_set({}) — proven_empty()==true é PROVA de insatisfabilidade, fato e não
 * silêncio. Traço registra cada decisão de filtro. */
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
  return closed_set(std::move(kept));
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
    return apply_solution_filters(
        solve_single_unknown(equalities, unknowns[0], assumptions, options), filters);
  return solve_linear_system(equalities, unknowns);
}

// [ROM-06] Caminho escalar: mesmo contrato de validacao de solve() para um unico desconhecido.
SolutionSet solve_one(const std::vector<Expression>& equations, const Expression& unknown,
                      const Assumptions& assumptions, const SolveOptions& options) {
  if (unknown.is_null() || unknown.type() != NodeType::Symbol)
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
  return apply_solution_filters(
      solve_single_unknown(equalities, unknown, assumptions, options), filters);
}

// [DEC-15] Mapeamento da procedência (contrato no header público): única fonte entre as duas
// projeções com-status; nada aqui inventa completude — Values registra o que foi PUBLICADO.
void fill_provenance(SolveProvenance& out, const SolutionSet& solved) {
  out.failure = solved.failure;
  out.conditions = solved.conditions;
  if (!solved.solutions.empty()) out.status = ProjectionStatus::Values;
  else if (solved.proven_empty()) out.status = ProjectionStatus::ProvenEmpty;
  else if (solved.failure != FailureKind::None)
    out.status = ProjectionStatus::NotSupported;
  else
    out.status = ProjectionStatus::Partial;
}

// Projeções sobre um SolutionSet já resolvido (únicas): as faces *_report só acrescentam
// fill_provenance() antes de projetar — sem segunda passada sobre as soluções.
std::vector<std::vector<Expression>> project_values(const SolutionSet& solved) {
  std::vector<std::vector<Expression>> values;
  for (const std::vector<Replacement>& bindings : solved.solutions)
    if (!bindings.empty()) values.push_back({bindings.front().to});
  return values;
}
std::optional<std::vector<Replacement>> project_instance(const SolutionSet& solved) {
  if (solved.solutions.empty()) return std::nullopt;
  return solved.solutions.front();
}

std::vector<std::vector<Expression>> solve_values(const std::vector<Expression>& equations,
                                                  const std::vector<Expression>& unknowns,
                                                  const Assumptions& assumptions,
                                                  const SolveOptions& options) {
  return project_values(solve(equations, unknowns, assumptions, options));
}

ReductionResult reduce_equations(const std::vector<Expression>& equations,
                                 const std::vector<Expression>& unknowns,
                                 const Assumptions& assumptions, const SolveOptions& options) {
  ReductionResult result;
  const SolutionSet solved = solve(equations, unknowns, assumptions, options);
  if (solved.failure != FailureKind::None) {
    result.failure = solved.failure;
    return result;
  }
  result.statement = build_statement(solved, unknowns);
  if (result.statement.is_null()) {
    result.failure = FailureKind::NotSupported;   // disjuncao vazia nao tem nó-falso no nucleo
    return result;
  }
  result.status = SolveStatus::Complete;
  result.conditions = assumptions;
  result.failure = FailureKind::None;
  /* [SPRINT-2/F1] O statement é construído sobre as ligações já DECIDIDAS pelo solve subjacente
   * (mesmo canal exato): espelha ExactComputation; caminhos de recusa saem antes com Unverified. */
  result.origin = ProofOrigin::ExactComputation;
  return result;
}

std::optional<std::vector<Replacement>> find_instance(
    const std::vector<Expression>& equations, const std::vector<Expression>& unknowns,
    const Assumptions& assumptions, const SolveOptions& options) {
  return project_instance(solve(equations, unknowns, assumptions, options));
}

std::vector<std::vector<Expression>> solve_values_report(
    const std::vector<Expression>& equations, const std::vector<Expression>& unknowns,
    const Assumptions& assumptions, const SolveOptions& options, SolveProvenance& provenance) {
  const SolutionSet solved = solve(equations, unknowns, assumptions, options);
  fill_provenance(provenance, solved);
  return project_values(solved);
}

std::optional<std::vector<Replacement>> find_instance_report(
    const std::vector<Expression>& equations, const std::vector<Expression>& unknowns,
    const Assumptions& assumptions, const SolveOptions& options, SolveProvenance& provenance) {
  const SolutionSet solved = solve(equations, unknowns, assumptions, options);
  fill_provenance(provenance, solved);
  return project_instance(solved);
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

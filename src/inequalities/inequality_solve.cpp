// inequality_solve.cpp — resolução exata de desigualdades polinomiais/racionais
// univariadas (Reduce sobre funções racionais em ℝ). Motor movido VERBATIM do
// adaptador do REPL (ui/adapter/adapter_ineq.cpp, `solve_inequality_core`, ~700
// linhas) para a API pública da lib: a matemática, os literais de recusa e a
// disciplina de amostragem exata entre críticos certificados não mudaram —
// só o canal de saída: o impl interno mantém o plumbing `const char** refusal`
// histórico e `reduce_inequality` (abaixo) traduz cada literal para
// FailureKind + `reason` no InequalityReductionResult. As dependências são
// todas públicas: solve (solver/solve.hpp), isolate_real_roots
// (solver/root_isolation.hpp), degree (algebra/polynomial.hpp), together
// (algebra/rational.hpp), substitute/n_evaluate (algebra/structural.hpp —
// n_evaluate NÃO vive em numeric/, apesar do prefixo `n_`), expand/simplify
// (algebra/), compare_values (core/equivalence.hpp) e
// constraint_from_expression (inequalities/inequality.hpp). O único ajuste
// semântico da migração: a checagem de falha do solver via o canal do
// adaptador virou `roots.failure != FailureKind::None`, equivalente para os
// quatro valores de FailureKind.
#include "internal/ast_args.hpp"
#include "internal/free_symbols.hpp"  // coleta de símbolos livres (dono único)
#include "internal/poly_canon.hpp"   // canon_rat_* (aritmética canônica única)
#include "symmath/inequalities/inequality_solve.hpp"

#include <algorithm>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
#include <variant>
#include <vector>

#include "symmath/algebra/expand.hpp"
#include "symmath/algebra/polynomial.hpp"
#include "symmath/algebra/rational.hpp"
#include "symmath/algebra/simplify.hpp"
#include "symmath/algebra/structural.hpp"
#include "symmath/core/equivalence.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/core/rational_value.hpp"
#include "symmath/inequalities/inequality.hpp"
#include "symmath/numeric/transcendent.hpp"   // numv_eval: sinal rigoroso de constantes
#include "symmath/solver/root_isolation.hpp"
#include "symmath/solver/solve.hpp"

namespace symmath {

namespace {

/**
 * @details Coleta, sem duplicatas, os símbolos livres de uma expressão.
 * @param expression Expressão a varrer.
 * @return Símbolos livres encontrados, sem duplicatas, em ordem de primeira aparição.
 * @note Entrada nula devolve vetor vazio.
 */
std::vector<Expression> ineq_collect_symbols(const Expression& expression) {
  // Versao unica binder-aware em internal::free_symbols_of (antes: varredura
  // ingênua sem respeito a binders de Lambda).
  std::vector<Expression> symbols;
  for (const Identifier& id : internal::free_symbols_of(expression)) {
    const Expression expr = symbol(id);
    if (std::find(symbols.begin(), symbols.end(), expr) == symbols.end()) symbols.push_back(expr);
  }
  return symbols;
}

/**
 * @details Indica se uma expressão menciona um símbolo específico.
 * @param root Expressão a varrer.
 * @param needle Símbolo procurado.
 * @return true quando `needle` aparece como símbolo livre em `root`.
 */
bool ineq_mentions(const Expression& root, const Expression& needle) {
  for (const Expression& s : ineq_collect_symbols(root))
    if (s == needle) return true;
  return false;
}

/**
 * @details Converte um Rational canônico para um nó Expression canônico.
 * @param value Racional a converter.
 * @return Expressão canônica equivalente a `value`.
 * @note Passa por divisão fechada e simplify, restrita a ℚ.
 */
Expression rational_to_expr(const Rational& value) {
  return simplify(number(value.numerator()) / number(value.denominator()));
}

/**
 * @details Indica se uma relação é satisfeita por um segmento aberto de sinal dado.
 * @param relation Relação a testar.
 * @param sign Sinal do segmento (-1, 0 ou +1).
 * @return true quando o sinal satisfaz a relação.
 * @note Pressupõe segmento aberto sem raízes; Equal e NotEqual devolvem false (gateados antes da chamada).
 */
bool relation_accepts_sign(Relation relation, int sign) {
  switch (relation) {
    case Relation::Less:
    case Relation::LessEqual:
      return sign < 0;
    case Relation::Greater:
    case Relation::GreaterEqual:
      return sign > 0;

    case Relation::Equal:

    case Relation::NotEqual:
    default:
      return false; /* Equal/NotEqual gateados antes desta função */
  }
}

/**
 * @details Indica se uma relação é satisfeita por f(r)=0.
 * @param relation Relação a testar.
 * @return true apenas para LessEqual e GreaterEqual.
 */
bool relation_includes_zero(Relation relation) {
  return relation == Relation::LessEqual || relation == Relation::GreaterEqual;
}

/**
 * @details Constrói a peça que representa todos os reais para uma variável.
 * @param variable Variável da peça.
 * @return Conjunção de variável maior que -infinity e menor que +infinity.
 */
Expression ineq_full_line_piece(const Expression& variable) {
  return cond_and({cond_greater(variable, negative_infinity()),
                   cond_less(variable, positive_infinity())});
}

/**
 * @details Converte um Rational para double verificando overflow.
 * @param value Racional a converter.
 * @return Valor em double, ou nullopt quando numerador/denominador não cabem em long long
 * (recusa FailureDetail::CriticalIsolMatchOverflow no chamador).
 */
std::optional<double> rat_to_double_checked(const Rational& value) {
  if (!value.numerator().fits_long_long() || !value.denominator().fits_long_long()) {
    return std::nullopt;
  }
  return static_cast<double>(value.numerator().to_long_long()) /
         static_cast<double>(value.denominator().to_long_long());
}

/**
 * @details Soma um deslocamento inteiro a um Rational.
 * @param value Racional base.
 * @param delta Deslocamento a somar.
 * @return `value + delta`, fechado em ℚ.
 * @note Usa a aritmética canônica de racionais.
 */
Rational rat_shift(const Rational& value, long long delta) {
  return canon_rat_add(value, Rational(Integer(delta)));
}

/**
 * @details Calcula o ponto médio de dois racionais.
 * @param left Extremidade esquerda.
 * @param right Extremidade direita.
 * @return `(left + right) / 2`, fechado em ℚ.
 */
Rational rat_midpoint(const Rational& left, const Rational& right) {
  // Divisor 2 nunca é zero: value_or é só o canal de ausência (inalcançável aqui).
  return canon_rat_div(canon_rat_add(left, right), Rational(Integer(2LL)))
      .value_or(Rational{});
}

/* Fronteira crítica certificada: intervalo racional [sort_lo, sort_hi] que
 * localiza a raiz (singleton sse point_exact), a expressão canônica publicada
 * (racional ou radical exato do solver) e a marca de descontinuidade.
 * [REDUCE-DISCONT] raiz do DENOMINADOR: a função é indefinida aqui — nunca
 * ponto de solução isolado e nunca fusão de runs (divide o eixo). */
struct CriticalBoundary {
  Rational sort_lo;
  Rational sort_hi;
  Expression expr;
  bool point_exact = false;
  bool discontinuity = false;
};

/**
 * @details Ordena fronteiras críticas por posição certificada.
 * @param a Primeira fronteira.
 * @param b Segunda fronteira.
 * @return true quando `a` precede `b`.
 * @note Desempate determinístico: para igual sort_lo, fronteira não exata precede exata.
 */
bool boundary_less(const CriticalBoundary& a, const CriticalBoundary& b) {
  if (a.sort_lo != b.sort_lo) return a.sort_lo < b.sort_lo;
  return !a.point_exact && b.point_exact;   // desempate deterministico defensivo
}

struct CriticalBoundariesResult {
  std::vector<CriticalBoundary> boundaries;  // válido sse ok()
  FailureDetail refusal = FailureDetail::None;

  bool ok() const { return refusal == FailureDetail::None; }

  static CriticalBoundariesResult refused(FailureDetail reason) {
    CriticalBoundariesResult result;
    result.refusal = reason;
    return result;
  }
};

/**
 * @details Coleta as fronteiras críticas exatas de um polinômio univariado.
 * @param poly Polinômio univariado.
 * @param variable Variável do polinômio.
 * @return Fronteiras ordenadas e sem duplicatas, ou recusa nomeada em `refusal`.
 * @note Usa solve() com prova de rootness, re-rodada incremental com Radicals e isolamento Sturm para irracionais; raízes do denominador são tratadas pelo chamador como descontinuidades.
 */
CriticalBoundariesResult collect_critical_boundaries(const Expression& poly,
                                                       const Expression& variable) {
  std::vector<CriticalBoundary> boundaries;
  /* Passo 4 [STORM]: pontos críticos EXATOS via solve() da casa; completidade exigida. Racionais
   * seguem a rota histórica; reais-irracionais (±√d) ganham ISOLAMENTO CERTIFICADO
   * (isolate_real_roots) + expressão radical publicada pelo solver — antes desta fatia a ausência
   * era <critical_points_not_rational> (gap uiA, corpus 226). */
  std::vector<Rational> critical;
  std::vector<Expression> algebraic_irrational;   // valores radiciais reais (na ordem do solver)
  {
    SolutionSet roots;
    roots = solve({cond_equal(poly, number(0))}, std::vector<Expression>{variable},
                  Assumptions(), SolveOptions());
    if (roots.failure != FailureKind::None) {
      return CriticalBoundariesResult::refused(FailureDetail::InequalityRootsAbsent);
    }
    /* [STORM] Coleta das soluções do solver em três classes: racionais (Q), complexos
     * genuínos (ignorados no eixo real — pin do dono) e algébricos NÃO-racionais candidatos.
     * Candidato só vira fronteira com rootness PROVADA; os não provados vão para `unverified`
     * e disparam UMA re-rodada incremental com ClosedFormPolicy::Radicals (superfície de
     * regressão zero: dispara somente onde antes se recusava critical_points_not_rational). */
    // Não-real provado: Complex com im racional ≠ 0, ou forma simplificada pura
    // imaginária (Constant I / mul(racional, I)) — simplify(0+1I) vira Constant I,
    // que o filtro Complex abaixo não reconheceria (medido: x²+1 passa a ter
    // raízes ±i verificadas e vazava para algebraic_irrational).
    auto is_provably_imaginary = [](const Expression& v) -> bool {
      if (v.type() == identity_of(AtomicNodeType::Constant) && is_constant_named(v, "I")) return true;
      if (v.type() == identity_of(AlgebraicNodeType::Mul)) {
        bool saw_i = false;
        std::vector<Expression> factors;
        canon_flatten(v, identity_of(AlgebraicNodeType::Mul), factors);
        for (const Expression& f : factors) {
          if (f.type() == identity_of(AtomicNodeType::Constant) && is_constant_named(f, "I")) saw_i = true;
          else if (!f.try_rational()) return false;
        }
        return saw_i;
      }
      return false;
    };
    struct CollectedRoots {
      std::vector<Rational> rational;
      std::vector<Expression> irrational;
      std::vector<Expression> unverified;
    };
    auto collect = [&](const SolutionSet& roots) -> CollectedRoots {
      CollectedRoots result;
      for (const auto& assignment_set : roots.solutions) {
        for (const auto& rule : assignment_set) {
          // Filtro no valor BRUTO (antes de simplify, que reescreve 0±1I como
          // Constant I): Complex com im racional ≠ 0 nunca cruza o eixo real.
          if (is_complex_number(rule.to) && ast_arg_count(rule.to) == 2u) {
            const std::optional<Rational> im_raw = ast_arg_at(rule.to, 1).try_rational();
            if (im_raw && !im_raw->is_zero()) continue;
          }
          const Expression value = simplify(rule.to);
          if (is_provably_imaginary(value)) continue;
          if (value.try_rational()) {
            result.rational.push_back(*value.try_rational());
            continue;
          }
          if (is_complex_number(value)) {
            /* par estritamente complexo: NÃO cruza o eixo real — não divide sinais em ℝ.
             * Parte imaginária zero (=real disfarçado) volta ao mundo racional. */
            if (ast_arg_count(value) == 2u) {
              const std::optional<Rational> im = ast_arg_at(value, 1).try_rational();
              if (im && im->is_zero()) {
                const std::optional<Rational> re = ast_arg_at(value, 0).try_rational();
                if (re) {
                  result.rational.push_back(*re);
                  continue;
                }
              } else if (im) {
                continue; /* complexa genuína: ignorada POR CONSTRUTO do eixo real */
              }
            }
          }
          /* rootness por substituição simbólica: f(c)=0 dobrando em Q (f PRIMEIRO expandido —
           * pow(fator,2) aninhado não dobra; medido nos probes do card; a torre (√d)²->d exige
           * simplify∘expand∘simplify). Sem prova => UNVERIFIED
           * (recusa nomeada após a re-rodada de radicais): grau ≥ 5 sem forma fechada continua
           * fora — RootOf não dobra em zero, recusa honesta (não-Sturm-brute-force silencioso). */
          const Expression fe = expand(poly);
          const Expression substituted =
              simplify(expand(simplify(substitute(fe, std::vector<Replacement>{Replacement{variable, value}}))));
          if (!(substituted == number(0))) {
            result.unverified.push_back(value);
            continue;
          }
          bool duplicate = false;
          for (const Expression& prior : result.irrational)
            if (prior == value) duplicate = true;
          if (!duplicate) result.irrational.push_back(value);
        }
      }
      return result;
    };
    if (!roots.proven_empty()) {
      if (roots.status != SolveStatus::Complete) {
        return CriticalBoundariesResult::refused(FailureDetail::CriticalPointsNotComplete);
      }
      auto collected = collect(roots);
      critical = std::move(collected.rational);
      algebraic_irrational = std::move(collected.irrational);
      if (!collected.unverified.empty()) {
        /* Re-rodada INCREMENTAL: mesma equação, política Radicals (Solve vs Roots da Wolfram).
         * Só roda onde a rota default publicaria objeatos RootOf — antes desta fatia, recusa. */
        SolveOptions radical_policy;
        radical_policy.closed_form = ClosedFormPolicy::Radicals;
        SolutionSet radicals;
        radicals = solve({cond_equal(poly, number(0))}, std::vector<Expression>{variable},
                         Assumptions(), radical_policy);
        if (radicals.failure != FailureKind::None ||
            (!radicals.proven_empty() && radicals.status != SolveStatus::Complete)) {
          return CriticalBoundariesResult::refused(FailureDetail::CriticalPointsNotComplete);
        }
        auto recollected = collect(radicals);  // a re-rodada SUBSTITUI a lista: candidatos da rota default não herdam
        critical = std::move(recollected.rational);
        algebraic_irrational = std::move(recollected.irrational);
        if (!recollected.unverified.empty()) {
          return CriticalBoundariesResult::refused(FailureDetail::CriticalRootNotVerified);
        }
      }
    }
  }

  /* Fronteiras com certificado de localização (passo 4b, só quando há irracionais). */
  for (const Rational& r : critical)
    boundaries.push_back({r, r, rational_to_expr(r), true});
  if (!algebraic_irrational.empty()) {
    const RootIsolationResult iso = isolate_real_roots(poly, variable);
    if (!iso.ok()) {
      return CriticalBoundariesResult::refused(
          iso.refusal == RootIsolationRefusal::SturmOverBudget
              ? FailureDetail::CriticalIsolationOverBudget
              : FailureDetail::CriticalIsolationRefused);
    }
    if (!iso.complete) {
      return CriticalBoundariesResult::refused(FailureDetail::CriticalIsolationIncomplete);
    }
    /* Folhas ABERTAS = raízes irracionais certificadas; os singletons do isolamento já estão na
     * lista racional (mesma varredura de raíz racional por baixo) — contagem tem de CASAR com as
     * expressões radiciais provadas acima; divergência => mismatch NOMEADO (nunca chute). */
    std::vector<const IsolatedRealRoot*> open_leaves;
    for (const IsolatedRealRoot& leaf : iso.roots)
      if (!leaf.point_exact) open_leaves.push_back(&leaf);
    if (open_leaves.size() != algebraic_irrational.size()) {
      return CriticalBoundariesResult::refused(FailureDetail::CriticalIsolCountMismatch);
    }
    /* Matching por chave aproximada ~ (ORDEM entre raízes não existe como álgebra em Q; a
     * certificação vem de rootness simbólica + disjunção dos certificados — o double indexa,
     * nunca publica). Ambiguidade/ausência => recusa nomeada. */
    std::vector<size_t> leaf_user(open_leaves.size(), std::size_t(-1));   // USO por folha (não por candidato)
    std::vector<size_t> assignment(algebraic_irrational.size(), std::size_t(-1));
    for (size_t i = 0; i < algebraic_irrational.size(); i++) {
      const Expression approximated = n_evaluate(algebraic_irrational[i]);
      if (approximated.type() != identity_of(NumericNodeType::Approximate)) {
        return CriticalBoundariesResult::refused(FailureDetail::CriticalValueNotDigitizable);
      }
      const double probe = approximated.numeric_payload();
      size_t found = SIZE_MAX;
      size_t hits = 0;
      for (size_t j = 0; j < open_leaves.size(); j++) {
        const auto lo_opt = rat_to_double_checked(open_leaves[j]->interval.lower());
        if (!lo_opt) return CriticalBoundariesResult::refused(FailureDetail::CriticalIsolMatchOverflow);
        const auto hi_opt = rat_to_double_checked(open_leaves[j]->interval.upper());
        if (!hi_opt) return CriticalBoundariesResult::refused(FailureDetail::CriticalIsolMatchOverflow);
        if (probe > *lo_opt && probe < *hi_opt) { found = j; ++hits; }
      }
      if (hits != 1u || found == std::size_t(-1) || leaf_user[found] != std::size_t(-1)) {
        return CriticalBoundariesResult::refused(FailureDetail::CriticalIsolMatchAmbiguous);
      }
      leaf_user[found] = i;
      assignment[i] = found;
    }
    for (size_t i = 0; i < algebraic_irrational.size(); i++) {
      const IsolatedRealRoot& leaf = *open_leaves[assignment[i]];
      boundaries.push_back({leaf.interval.lower(), leaf.interval.upper(),
                           algebraic_irrational[i], false});
    }
  }
  /* ordem determinística + dedupe por posição certificada (raízes múltiplas não duplicam fronteira;
   * localizações disjuntas tornam a ordenação total e livre de ambiguidade). */
  std::sort(boundaries.begin(), boundaries.end(), boundary_less);
  {
    std::vector<CriticalBoundary> unique;
    for (const CriticalBoundary& boundary : boundaries) {
      bool duplicate = false;
      for (const CriticalBoundary& prior : unique)
        if (prior.sort_lo == boundary.sort_lo && prior.sort_hi == boundary.sort_hi) duplicate = true;
      if (!duplicate) unique.push_back(boundary);
    }
    boundaries.swap(unique);
  }

  return CriticalBoundariesResult{std::move(boundaries), FailureDetail::None};
}

/* Fracao unica p/q extraida de uma forma together(): Pow(base, inteiro < 0)
 * vira fator de denominador; expoente negativo nao inteiro => nao racional. */
struct RationalForm {
  Expression numerator;
  Expression denominator;
};

/**
 * @details Separa uma forma racional em numerador e denominador.
 * @param f Expressão na forma de fração única.
 * @return Numerador e denominador, ou nullopt para expoente negativo não inteiro.
 * @note Potências de expoente negativo inteiro viram fatores do denominador.
 */
// REVIEW(defect)[confirmed]: split_rational_form(pow(x, -10^30) < 0) aborts — negative_integer_exp calls to_long_long() without fits_long_long (unlike interval_split_rational_form); expected nullopt/refusal for out-of-range exponents.
std::optional<RationalForm> split_rational_form(const Expression& f) {
  auto negative_integer_exp = [](const Expression& e) -> std::optional<long long> {
    const auto v = e.try_rational();
    if (!v.has_value() || !v->is_integer()) return std::nullopt;
    return v->numerator().to_long_long();
  };
  if (f.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(f) == 2u) {
    if (const auto e = negative_integer_exp(ast_arg_at(f, 1)); e && *e < 0)
      return RationalForm{number(1), pow(ast_arg_at(f, 0), number(-*e))};
    return RationalForm{f, number(1)};  /* expoente >= 0 ou nao inteiro: numerador (degree decide) */
  }
  if (f.type() != identity_of(AlgebraicNodeType::Mul)) return RationalForm{f, number(1)};
  std::vector<Expression> num_factors, den_bases;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(f); ++ast_arg_i) {
    const Expression factor = ast_arg_at(f, ast_arg_i);
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2u) {
      if (const auto e = negative_integer_exp(ast_arg_at(factor, 1))) {
        if (*e < 0) {
          den_bases.push_back(pow(ast_arg_at(factor, 0), number(-*e)));
          continue;
        }
      } else if (const auto v = ast_arg_at(factor, 1).try_rational(); v && v->sign() < 0) {
        return std::nullopt;  /* expoente negativo nao inteiro: fora da familia racional */
      }
    }
    num_factors.push_back(factor);
  }
  return RationalForm{
      num_factors.empty() ? number(1)
                          : (num_factors.size() == 1u ? num_factors[0] : make_mul(num_factors)),
      den_bases.empty() ? number(1)
                        : (den_bases.size() == 1u ? den_bases[0] : make_mul(den_bases))};
}

/**
 * @details Resolve internamente uma desigualdade atômica e devolve resultado ou literal de recusa.
 * @param relation_node Nó relacional binário a resolver.
 * @param variable Variável da desigualdade.
 * @return Resultado da redução, ou literal de recusa nomeado.
 * @note Motor interno: igualdades e != recusam; a tradução para FailureKind fica em reduce_inequality.
 */
/* Fronteira estendida (±∞): qualquer expressão finita é < +∞ e > -∞ sempre.
 * Relação decidível direto, sem amostragem (Wolfram: Reduce[x<Infinity,x]
 * -> Element[x, Reals]; x>Infinity -> False). -∞ chega também como mul(-1,+∞)
 * (o parser nega o alias inf/oo); reconhecida localmente. ComplexInfinity/
 * Indeterminate não têm ordem total: fora daqui (recusa nomeada mais abaixo). */
std::optional<std::variant<InequalityReductionResult, FailureDetail>> inequality_solve_extended_boundary(
    const InequalityConstraint& constraint, Relation relation, const Expression& variable) {
  if (!constraint.lhs || !constraint.rhs) return std::nullopt;
  InequalityReductionResult result;
  auto neg_infinity_bound = [](const Expression& bound) {
    if (is_extended(bound)) return extended_kind_of(bound) == ExtendedKind::NegInfinity;
    if (bound.type() != identity_of(AlgebraicNodeType::Mul)) return false;
    std::vector<Expression> factors;
    canon_flatten(bound, identity_of(AlgebraicNodeType::Mul), factors);
    bool saw_infinity = false;
    Rational product(1);
    for (const Expression& factor : factors) {
      if (is_extended(factor) && extended_kind_of(factor) == ExtendedKind::PosInfinity) {
        if (saw_infinity) return false;
        saw_infinity = true;
        continue;
      }
      const auto piece = factor.try_rational();
      if (!piece) return false;
      product = canon_rat_mul(product, *piece);
    }
    return saw_infinity && product == Rational(-1);
  };
  // Um lado é "finito" só se NÃO contém nó Extended em nenhuma profundidade
  // (x + inf não é finito: dobra para +∞ na engine de fold; sem dobra aqui,
  // tratá-lo como finito daria x+inf < inf = verdadeiro errado).
  // (função local recursiva declarada antes do uso para auto-referência.)
  auto side_is_finite_impl = [](const Expression& side, auto&& self) -> bool {
    if (is_extended(side)) return false;
    for (const auto& child : side.args())
      if (!self(child, self)) return false;
    return true;
  };
  auto side_is_finite = [&](const Expression& side) { return side_is_finite_impl(side, side_is_finite_impl); };
  // Rank de ordem: -∞ < finito < +∞. -1 = "não é fronteira estendida ordenável".
  auto extended_rank = [&](const Expression& side) -> int {
    if (neg_infinity_bound(side)) return 0;
    if (is_extended(side) && extended_kind_of(side) == ExtendedKind::PosInfinity) return 2;
    if (side_is_finite(side)) return 1;
    return -1;   // ComplexInfinity / Indeterminate / Extended aninhado
  };
  const int lhs_rank = extended_rank(*constraint.lhs);
  const int rhs_rank = extended_rank(*constraint.rhs);
  // Pega quando há fronteira estendida ordenável (-∞ ou +∞) de um lado e o
  // outro lado é finito ou estendido ordenável; rank -1 (ComplexInfinity/
  // Indeterminate) ou dois lados finitos ficam fora (caminho normal/recusa).
  if (lhs_rank != -1 && rhs_rank != -1 && (lhs_rank != 1 || rhs_rank != 1)) {
    bool holds = false;
    switch (relation) {
      case Relation::Less: holds = lhs_rank < rhs_rank; break;
      case Relation::LessEqual: holds = lhs_rank <= rhs_rank; break;
      case Relation::Greater: holds = lhs_rank > rhs_rank; break;
      case Relation::GreaterEqual: holds = lhs_rank >= rhs_rank; break;

      case Relation::Equal:

      case Relation::NotEqual:
      default: holds = false; break;
    }
    if (holds) {
      result.pieces.push_back(ineq_full_line_piece(variable));
    } else {
      result.empty_proven = true;
    }
    return result;
  }
  if (is_extended(*constraint.lhs) || is_extended(*constraint.rhs))
    return std::variant<InequalityReductionResult, FailureDetail>(FailureDetail::NonPolynomialInequality);
  return std::nullopt;
}

/* Fronteira constante: variável isolada de um lado e expressão sem a
 * variável do outro (x < c, c > x, ...). A solução é a própria relação
 * normalizada (variável à esquerda) — sem amostragem: vale para qualquer
 * constante, inclusive transcendentes (x < √2, x > π), que a máquina de
 * forma racional recusaria por não serem polinomiais. */
std::optional<std::variant<InequalityReductionResult, FailureDetail>> inequality_solve_constant_boundary(
    const Expression& relation_node, const InequalityConstraint& constraint, Relation relation,
    const Expression& variable) {
  if (!constraint.lhs || !constraint.rhs) return std::nullopt;
  InequalityReductionResult result;
  auto has_variable_impl = [](const Expression& side, const Expression& var, auto&& self) -> bool {
    if (expr_equal(side, var)) return true;
    for (const auto& child : side.args())
      if (self(child, var, self)) return true;
    return false;
  };
  auto has_variable = [&](const Expression& side) {
    return has_variable_impl(side, variable, has_variable_impl);
  };
  // REVIEW(defect)[confirmed]: constant_boundary accepts any non-variable right side, so reduce_inequality(x < 1+I, x) returns piece x<1+I; expected refusal (real domain R, complex bound has no order).
  if (expr_equal(*constraint.lhs, variable) && !has_variable(*constraint.rhs)) {
    result.pieces.push_back(relation_node);
    return result;
  }
  if (expr_equal(*constraint.rhs, variable) && !has_variable(*constraint.lhs)) {
    // Inverte a relação para a forma canônica (variável à esquerda).
    Relation flipped = Relation::Less;
    switch (relation) {
      case Relation::Less: flipped = Relation::Greater; break;
      case Relation::LessEqual: flipped = Relation::GreaterEqual; break;
      case Relation::Greater: flipped = Relation::Less; break;
      case Relation::GreaterEqual: flipped = Relation::LessEqual; break;

      case Relation::Equal:

      case Relation::NotEqual:
      default: flipped = Relation::Less; break;
    }
    const auto normalized = relation_to_expression(flipped, variable, *constraint.lhs);
    if (!normalized) return std::variant<InequalityReductionResult, FailureDetail>(FailureDetail::RelationFormLost);
    result.pieces.push_back(*normalized);
    return result;
  }
  return std::nullopt;
}

/* Passo 1b: SEM símbolos livres => relação constante: decidida POR EVALUAÇÃO EXATA
 * (compare_values, racionais) e, quando a ordem não é exata (transcendentes),
 * por avaliação NUMÉRICA RIGOROSA com cota de erro (numv_eval): o sinal só é
 * decidido se [valor - cota, valor + cota] exclui 0 — nunca palpite de double. */
std::optional<std::variant<InequalityReductionResult, FailureDetail>> inequality_solve_constant_relation(
    const Expression& f, Relation relation, const Expression& variable) {
  InequalityReductionResult result;
  const Expression diff = simplify(f);
  OrderResult order = compare_values(diff, number(0));
  if (order == OrderResult::NotComparable) {
    const NumvEvaluated eval = numv_eval(diff, 20);
    if (eval.available && !eval.is_complex && eval.value.is_machine()) {
      const auto v = eval.value.to_double();
      if (v && std::fabs(*v) > eval.absolute_error_bound)
        order = *v < 0.0 ? OrderResult::Less : OrderResult::Greater;
    }
  }
  bool holds;
  switch (order) {
    case OrderResult::Less:
      holds = (relation == Relation::Less || relation == Relation::LessEqual);
      break;
    case OrderResult::Greater:
      holds = (relation == Relation::Greater || relation == Relation::GreaterEqual);
      break;
    case OrderResult::Equal:
      holds = relation_includes_zero(relation);
      break;
    case OrderResult::NotComparable:
    default:
      return std::variant<InequalityReductionResult, FailureDetail>(FailureDetail::ConstantOrderNotDecidable);
  }
  if (holds) {
    result.pieces.push_back(ineq_full_line_piece(variable));
  } else {
    result.empty_proven = true;
  }
  return result;
}

std::variant<InequalityReductionResult, FailureDetail> inequality_solve_impl(
    const Expression& relation_node, const Expression& variable) {
  InequalityReductionResult result;

  const auto constraint_opt = constraint_from_expression(relation_node);
  if (!constraint_opt) return FailureDetail::RelationNotAnAtom;
  const InequalityConstraint& constraint = *constraint_opt;
  const Relation relation = constraint.relation;
  if (relation == Relation::Equal) {
    /* forma de EQUAÇÃO segue a rota solve histórica (nunca interceptada por engano) */
    return FailureDetail::RelationIsEquationUseSolve;
  }
  if (relation == Relation::NotEqual) {
    /* != é complemento — fora da fatia 1; ausência HONESTA nomeada (gramática nem emite '!') */
    return FailureDetail::RelationNeqUnsupported;
  }

  if (const auto extended = inequality_solve_extended_boundary(constraint, relation, variable))
    return *extended;
  if (const auto constant = inequality_solve_constant_boundary(relation_node, constraint, relation,
                                                              variable))
    return *constant;
  /* Passo 1: f = together(lhs - rhs). SEM simplify: simplify cancela fatores
   * comuns (x/x -> 1) e apaga descontinuidades; together coleta para uma
   * fracao unica SEM cancelar. */
  Expression f = together(add({*constraint.lhs, mul({number(-1), *constraint.rhs})}));
  if (f.is_null()) {
    return FailureDetail::RelationFormLost;
  }

  if (ineq_collect_symbols(f).empty())
    if (const auto constant = inequality_solve_constant_relation(f, relation, variable))
      return *constant;
  /* Passo 2: a desconhecida PEDIDA precisa aparecer na relação (ausência nomeada). */
  if (!ineq_mentions(f, variable)) {
    return FailureDetail::VariableNotInRelation;
  }

  /* Passo 3: família = FUNÇÃO RACIONAL univariada (numerador e denominador
   * polinomiais). together() já coletou; split_rational_form separa p/q.
   * Zeros do denominador viram fronteiras de descontinuidade (Passo 4): nunca
   * ponto de solução, nunca fusão de runs — a descontinuidade divide o eixo. */
  const auto form = split_rational_form(f);
  if (!form) {
    return FailureDetail::NonPolynomialInequality;
  }
  const DegreeResult num_deg = degree(form->numerator, variable);
  const DegreeResult den_deg = degree(form->denominator, variable);
  if (!num_deg.is_polynomial || !den_deg.is_polynomial) {
    return FailureDetail::NonPolynomialInequality;
  }
  if (den_deg.is_zero) {
    /* denominador identicamente zero: f indefinida em todo o eixo */
    result.empty_proven = true;
    return result;
  }
  const bool numerator_zero = num_deg.is_zero;
  const bool denominator_const = den_deg.degree == 0;

  /* Passo 4: fronteiras críticas do numerador (+ denominador, se houver). */
  std::vector<CriticalBoundary> boundaries;
  if (!numerator_zero) {
    auto collected = collect_critical_boundaries(form->numerator, variable);
    if (!collected.ok()) return collected.refusal;
    boundaries = std::move(collected.boundaries);
  }
  if (!denominator_const) {
    auto collected = collect_critical_boundaries(form->denominator, variable);
    if (!collected.ok()) return collected.refusal;
    std::vector<CriticalBoundary> den_boundaries = std::move(collected.boundaries);
    for (CriticalBoundary& b : den_boundaries) b.discontinuity = true;
    boundaries.insert(boundaries.end(), den_boundaries.begin(), den_boundaries.end());
    std::sort(boundaries.begin(), boundaries.end(), boundary_less);
    std::vector<CriticalBoundary> unique;
    for (const CriticalBoundary& boundary : boundaries) {
      bool merged = false;
      for (CriticalBoundary& prior : unique) {
        if (prior.sort_lo == boundary.sort_lo && prior.sort_hi == boundary.sort_hi) {
          prior.discontinuity = prior.discontinuity || boundary.discontinuity;
          merged = true;
          break;
        }
      }
      if (!merged) unique.push_back(boundary);
    }
    boundaries.swap(unique);
  }
  /* Passo 5: fronteiras como nós canônicos (racionais ou radicais EXATOS do solver). */
  std::vector<Expression> bounds;
  bounds.reserve(boundaries.size());
  for (const CriticalBoundary& boundary : boundaries) bounds.push_back(boundary.expr);
  const size_t k = bounds.size();
  const bool include_roots = relation_includes_zero(relation);

  /* Amostragem EXATA por segmento: k+1 intervalos abertos separados pelas fronteiras. Cada amostra
   * é um RACIONAL derivado dos CERTIFICADOS (nunca das raízes): raia esquerda = lo₀−1, entre
   * fronteiras adjacentes = (hiᵢ+loᵢ₊₁)/2 ∈ Q, raia direita = hi_{k−1}+1. Como cada raiz vive
   * estritamente no seu certificado, t satisfaz rᵢ < t < rᵢ₊₁ e f(t) dobra exato em Q. */
  std::vector<bool> selected(k + 1u, false);
  for (size_t i = 0; i <= k; i++) {
    Rational sample_rat;
    if (boundaries.empty()) {
      /* SEM fronteiras (zero reais): um único segmento (a reta inteira); qualquer ponto
       * decide seu sinal — 0 é canônico e sempre exato em Q. */
      sample_rat = Rational(0LL);
    } else if (i == 0u) {
      sample_rat = rat_shift(boundaries[0].sort_lo, -1); /* raio esquerdo: lo₀ − 1 */
    } else if (i == k) {
      sample_rat = rat_shift(boundaries[k - 1].sort_hi, 1); /* raio direito: hi_{k−1} + 1 */
    } else {
      sample_rat = rat_midpoint(boundaries[i - 1].sort_hi, boundaries[i].sort_lo);
    }
    const Expression sample = rational_to_expr(sample_rat);
    const Expression at_sample =
        simplify(substitute(f, std::vector<Replacement>{Replacement{variable, sample}}));
    const std::optional<Rational> value = expand(at_sample).try_rational();
    if (!value) {
      /* impossível para polinômio sobre Q — defesa honesta: ausência tipada, nunca chute */
      return FailureDetail::SampleSignNotDecidable;
    }
    /* numerador identicamente zero: f ≡ 0 onde definida — todos os segmentos
     * valem sse a relacao inclui zeros (pontos de descontinuidade excluidos). */
    // REVIEW(defect)[confirmed]: reduce_inequality(0/x >= 0, x) -> full-line piece (together erases the denominator, no boundary at 0); expected x<0 or x>0 (0 is a pole, not a solution).
    selected[i] = numerator_zero ? include_roots
                                 : relation_accepts_sign(relation, value->sign());
  }

  /* Solutions isoladas: raiz cujos dois lados vizinhos NÃO foram selecionados e a relação
   * inclui zeros (ex.: (x-1)^2<=0 => {1}) — átomo x==r reparseável. */
  if (include_roots && !selected.empty()) {
    for (size_t t = 0; t < k; t++) {
      /* descontinuidade nunca e ponto isolado: f e indefinida ali */
      if (!boundaries[t].discontinuity && !selected[t] && !selected[t + 1]) {
        result.pieces.push_back(cond_equal(variable, bounds[t]));
      }
    }
  }

  /* Runs de segmentos selecionados contíguos; fusão através da raiz intermediária SOMENTE
   * quando a relação a inclui (>=/<=). Raiz exclusiva (<,>) separa runs — correto mesmo em
   * raiz de multiplicidade par (a União fica com o furo, ex.: x^2>0 => x<0 ou x>0). */
  size_t i = 0;
  while (i <= k) {
    if (!selected[i]) {
      i++;
      continue;
    }
    size_t end = i;
    while (end < k && include_roots && !boundaries[end].discontinuity && selected[end + 1]) end++;
    const bool lo_ray = (i == 0u);
    const bool hi_ray = (end == k);
    Expression piece;
    if (lo_ray && hi_ray) {
      piece = ineq_full_line_piece(variable);
    } else {
      Expression conj_a;
      Expression conj_b;
      bool has_a = false;
      bool has_b = false;
      if (!lo_ray) {
        /* orientação canônica de leitura: a desconhecida à ESQUERDA ('x > a', 'x >= a').
         * Descontinuidade é SEMPRE estrita: f é indefinida na fronteira, mesmo
         * com relacao nao-estrita (1/x>=1 => 0<x, nao x>=0). */
        conj_a = (boundaries[i - 1].discontinuity || !include_roots)
                     ? cond_greater(variable, bounds[i - 1])
                     : cond_geq(variable, bounds[i - 1]);
        has_a = true;
      }
      if (!hi_ray) {
        conj_b = (boundaries[end].discontinuity || !include_roots)
                     ? cond_less(variable, bounds[end])
                     : cond_leq(variable, bounds[end]);
        has_b = true;
      }
      if (has_a && has_b) {
        piece = cond_and({conj_a, conj_b});
      } else {
        piece = has_a ? conj_a : conj_b;
      }
    }
    result.pieces.push_back(piece);
    i = end + 1;
  }

  if (result.pieces.empty()) {
    /* nenhum segmento selecionado e nenhuma raiz isolada: conjunto vazio provado pela
     * partição completa (cada ponto da reta foi coberto por algum teste acima). */
    result.empty_proven = true;
  }
  return result;
}

}  // namespace

namespace {

/**
 * @details Especie (FailureKind) de um motivo do motor interno — FailureDetail
 * ja carrega (family, kind, code); nenhum mapeamento paralelo e necessario.
 * @param reason Motivo do motor interno.
 * @return FailureKind do motivo (None para FailureDetail::None).
 */
FailureKind failure_kind_for_reason(FailureDetail reason) { return reason.kind; }

}  // namespace

namespace {

// Interseção de conjunções de desigualdades: cada peça do motor é um átomo
// `x < b` / `x <= b` / `x > b` / `x >= b` (variável à esquerda, fronteira
// racional ou ±∞ à direita) ou `cond_and` de um limite inferior + um
// superior. A interseção de duas peças é o limite inferior mais apertado
// (máximo) com o superior mais apertado (mínimo); estrita se QUALQUER dos
// lados for estrito. Fronteiras ±∞ viram "sem limite" (raio).
struct PieceBound {
  Expression value;  // fronteira (racional ou constante transcendente); válida sse present
  bool present = false;  // false = raio (fronteira ±∞)
  bool strict = false;
};
struct PieceInterval {
  PieceBound lower;  // x > value / x >= value
  PieceBound upper;  // x < value / x <= value
};

/**
 * @details Compara duas fronteiras de peças de intervalo.
 * @param a Primeira fronteira.
 * @param b Segunda fronteira.
 * @return -1, 0 ou 1 conforme a<b, a==b ou a>b; nullopt quando a ordem não é decidível.
 * @note Racionais decidem exatamente; outras fronteiras usam avaliação numérica com cota de erro.
 */
std::optional<int> compare_piece_bounds(const Expression& a, const Expression& b) {
  if (const auto ra = a.try_rational(); ra) {
    if (const auto rb = b.try_rational(); rb) {
      if (*ra < *rb) return -1;
      if (*rb < *ra) return 1;
      return 0;
    }
  }
  const NumvEvaluated eval = numv_eval(add({a, mul({number(-1), b})}), 20);
  if (eval.available && !eval.is_complex && eval.value.is_machine()) {
    const auto v = eval.value.to_double();
    if (v && std::fabs(*v) > eval.absolute_error_bound)
      return *v < 0.0 ? -1 : 1;
  }
  return std::nullopt;
}

struct AtomRelationBound {
  PieceBound bound;  // válido sse ok()
  bool is_lower = false;  // true = limite inferior; false = superior

  bool ok() const { return bound.present; }
};

/**
 * @details Extrai um limite de um átomo relacional com a variável à esquerda.
 * @param atom Átomo relacional binário a inspecionar.
 * @param variable Variável esperada no lado esquerdo.
 * @return Limite extraído com `is_lower` (true para maior/maior-ou-igual, false para menor/menor-ou-igual); ok() é false para outros kinds, variável à direita ou fronteiras ±∞.
 */
AtomRelationBound atom_relation_bound(const Expression& atom, const Expression& variable) {
  if (!is_kind(atom.type(), LogicNodeType::Relation) || ast_arg_count(atom) != 2u) return {};
  if (!expr_equal(ast_arg_at(atom, 0), variable)) return {};
  const Expression bound = ast_arg_at(atom, 1);
  const auto kind = relation_kind_of(atom);
  AtomRelationBound result;
  if (kind == RelationKind::Greater || kind == RelationKind::GreaterEq) {
    result.is_lower = true;
    result.bound.strict = kind == RelationKind::Greater;
  } else if (kind == RelationKind::Less || kind == RelationKind::LessEq) {
    result.is_lower = false;
    result.bound.strict = kind == RelationKind::Less;
  } else {
    return {};
  }
  // REVIEW(unhandled)[confirmed]: atom_relation_bound returns {} for ±∞ bounds, so flatten_pieces refuses full-line pieces (x>-inf, x<+inf) and reduce_inequality_system(x<+inf, x<0) fails IntersectionUnreadable; expected present=false (unbounded ray) instead of unreadable.
  if (is_extended(bound)) return {};   // fronteira ±∞: raio, sem limite finito
  result.bound.value = bound;
  result.bound.present = true;
  return result;
}

/**
 * @details Converte uma peça (átomo ou conjunção de átomos) em intervalo.
 * @param piece Peça a achatar.
 * @param variable Variável dos átomos.
 * @return Intervalo representado pela peça, ou nullopt quando a peça não é átomo nem conjunção de átomos válidos.
 */
// União (Or): cada disjunção vira um intervalo; And dentro de Or é achatado
// por disjunção. And contendo Or não distribui aqui (recusa nomeada).
std::optional<std::vector<PieceInterval>> flatten_pieces(const Expression& piece,
                                                         const Expression& variable) {
  if (logic_op_of(piece) == RelationKind::Or) {
    std::vector<PieceInterval> out;
    for (std::size_t i = 0; i < ast_arg_count(piece); ++i) {
      const auto sub = flatten_pieces(ast_arg_at(piece, i), variable);
      if (!sub) return std::nullopt;
      out.insert(out.end(), sub->begin(), sub->end());
    }
    return out;
  }
  PieceInterval interval;
  if (logic_op_of(piece) == RelationKind::And) {
    for (std::size_t i = 0; i < ast_arg_count(piece); ++i) {
      if (logic_op_of(ast_arg_at(piece, i)) == RelationKind::Or) return std::nullopt;
      const AtomRelationBound parsed = atom_relation_bound(ast_arg_at(piece, i), variable);
      if (!parsed.ok()) return std::nullopt;
      if (parsed.is_lower) interval.lower = parsed.bound; else interval.upper = parsed.bound;
    }
    return std::vector<PieceInterval>{interval};
  }
  const AtomRelationBound parsed = atom_relation_bound(piece, variable);
  if (!parsed.ok()) return std::nullopt;
  if (parsed.is_lower) interval.lower = parsed.bound; else interval.upper = parsed.bound;
  return std::vector<PieceInterval>{interval};
}

/**
 * @details Intersecta dois intervalos de peças de desigualdade.
 * @param a Primeiro intervalo.
 * @param b Segundo intervalo.
 * @return Interseção, ou nullopt quando a interseção é vazia ou fronteiras não comparáveis.
 * @note Inferior mais apertado é o maior valor e superior mais apertado é o menor valor; empate adota estrito se algum lado for estrito.
 */
std::optional<PieceInterval> intersect_intervals(const PieceInterval& a, const PieceInterval& b) {
  PieceInterval out;
  // Inferior mais apertado: o MAIOR valor; empate ⇒ estrito se algum for.
  if (a.lower.present && b.lower.present) {
    const auto cmp = compare_piece_bounds(a.lower.value, b.lower.value);
    if (!cmp) return std::nullopt;   // fronteiras não comparáveis: interseção não decidível
    if (*cmp < 0) out.lower = b.lower;
    else if (*cmp > 0) out.lower = a.lower;
    else out.lower = a.lower;
    out.lower.strict = a.lower.strict || b.lower.strict;
  } else if (a.lower.present) {
    out.lower = a.lower;
  } else if (b.lower.present) {
    out.lower = b.lower;
  }
  // Superior mais apertado: o MENOR valor; empate ⇒ estrito se algum for.
  if (a.upper.present && b.upper.present) {
    const auto cmp = compare_piece_bounds(a.upper.value, b.upper.value);
    if (!cmp) return std::nullopt;
    if (*cmp < 0) out.upper = a.upper;
    else if (*cmp > 0) out.upper = b.upper;
    else out.upper = a.upper;
    out.upper.strict = a.upper.strict || b.upper.strict;
  } else if (a.upper.present) {
    out.upper = a.upper;
  } else if (b.upper.present) {
    out.upper = b.upper;
  }
  if (out.lower.present && out.upper.present) {
    const auto cmp = compare_piece_bounds(out.lower.value, out.upper.value);
    if (!cmp) return std::nullopt;
    if (*cmp > 0) return std::nullopt;          // inferior acima do superior: vazio
    if (*cmp == 0 && (out.lower.strict || out.upper.strict))
      return std::nullopt;                      // ponto excluído por estrita
  }
  return out;
}

/**
 * @details Reconstrói uma peça de desigualdade a partir de um intervalo.
 * @param interval Intervalo a reconstruir.
 * @param variable Variável da peça.
 * @return Peça relacional correspondente; sem limites, devolve a peça de todos os reais.
 */
Expression rebuild_piece(const PieceInterval& interval, const Expression& variable) {
  const bool has_lower = interval.lower.present;
  const bool has_upper = interval.upper.present;
  if (!has_lower && !has_upper)
    return cond_and({cond_greater(variable, negative_infinity()),
                     cond_less(variable, positive_infinity())});
  if (has_lower && has_upper) {
    const Expression lower_atom = interval.lower.strict
                                      ? cond_greater(variable, interval.lower.value)
                                      : cond_geq(variable, interval.lower.value);
    const Expression upper_atom = interval.upper.strict
                                      ? cond_less(variable, interval.upper.value)
                                      : cond_leq(variable, interval.upper.value);
    return cond_and({lower_atom, upper_atom});
  }
  if (has_lower)
    return interval.lower.strict ? cond_greater(variable, interval.lower.value)
                                 : cond_geq(variable, interval.lower.value);
  return interval.upper.strict ? cond_less(variable, interval.upper.value)
                               : cond_leq(variable, interval.upper.value);
}

}  // namespace

InequalityReductionResult reduce_inequality_system(
    const std::vector<Expression>& relations, const Expression& variable) {
  InequalityReductionResult result;
  if (relations.empty()) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::RelationNotAnAtom;
    return result;
  }
  // Resolve cada relação e mantém a lista corrente de intervalos (começa com
  // a reta inteira: um raio duplo). Uma relação Or é UMA restrição: a
  // interseção com a união é a união das interseções — as disjunções são
  // coletadas juntas antes de intersectar com `current`.
  std::vector<PieceInterval> current{PieceInterval{}};
  for (const Expression& relation : relations) {
    std::vector<Expression> leaves;
    const auto expand_or = [&](const Expression& r, auto&& self) -> void {
      if (logic_op_of(r) == RelationKind::Or) {
        for (std::size_t i = 0; i < ast_arg_count(r); ++i) self(ast_arg_at(r, i), self);
      } else {
        leaves.push_back(r);
      }
    };
    expand_or(relation, expand_or);
    std::vector<PieceInterval> flats_all;
    for (const Expression& leaf : leaves) {
      const InequalityReductionResult each = reduce_inequality(leaf, variable);
      if (each.failure != FailureKind::None) return each;   // propaga a recusa nomeada
      // REVIEW(defect)[confirmed]: reduce_inequality_system({Or(x<0, x^2+1<0)}) -> empty_proven; expected the non-empty disjunct x<0 (an empty disjunct must not empty an Or, only a conjunct).
      if (each.empty_proven) {
        result.empty_proven = true;
        return result;
      }
      for (const Expression& piece : each.pieces) {
        const auto flats = flatten_pieces(piece, variable);
        if (!flats) {
          result.failure = FailureKind::NotSupported;
          result.reason = FailureDetail::InequalityIntersectionUnreadable;
          result.pieces.clear();
          return result;
        }
        flats_all.insert(flats_all.end(), flats->begin(), flats->end());
      }
    }
    std::vector<PieceInterval> next;
    for (const PieceInterval& flat : flats_all)
      for (const PieceInterval& cur : current)
        if (const auto hit = intersect_intervals(cur, flat)) next.push_back(*hit);
    // REVIEW(defect)[confirmed]: reduce_inequality_system({x<y, x>z}) -> empty_proven (intersect_intervals returns nullopt for undecidable bound order, conflated with proven-empty); expected the parametric piece z<x<y or a refusal, not proven emptiness.
    if (next.empty()) {
      result.empty_proven = true;   // interseção vazia PROVADA pelas peças
      return result;
    }
    current = std::move(next);
  }
  for (const PieceInterval& interval : current) result.pieces.push_back(rebuild_piece(interval, variable));
  result.failure = FailureKind::None;
  result.reason = FailureDetail::None;
  return result;
}

InequalityReductionResult reduce_inequality(const Expression& relation, const Expression& variable) {
  auto outcome = inequality_solve_impl(relation, variable);
  if (const auto* found = std::get_if<InequalityReductionResult>(&outcome)) {
    InequalityReductionResult result = *found;
    result.failure = FailureKind::None;
    result.reason = FailureDetail::None;
    return result;
  }
  // Recusa: o impl nomeia o motivo; aqui o literal vira FailureKind tipado.
  // reason nunca fica nulo sob recusa (toda variante de falha nomeia um literal).
  const FailureDetail refusal = std::get<FailureDetail>(outcome);
  InequalityReductionResult result;
  result.failure = failure_kind_for_reason(refusal);
  result.reason = refusal != FailureDetail::None ? refusal : FailureDetail::InequalitySolveRefused;
  return result;
}

}  // namespace symmath

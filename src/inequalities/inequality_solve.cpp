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
#include "internal/poly_canon.hpp"   // canon_rat_* (aritmética canônica única)
#include "symmath/inequalities/inequality_solve.hpp"

#include <algorithm>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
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

/* Varredura própria de símbolos livres (o helper collect_free_symbols do adapter vive mais
 * abaixo e tem outro escopo; aqui o nome distingue para evitar colisões de merge). */
void ineq_collect_symbols(const Expression& expression, std::vector<Expression>& acc) {
  if (expression.is_null()) return;
  if (expression.type() == NodeType::Symbol) {
    for (const Expression& seen : acc)
      if (seen == expression) return;
    acc.push_back(expression);
    return;
  }
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
    const Expression child = ast_arg_at(expression, ast_arg_i);
    ineq_collect_symbols(child, acc);
  }
}

bool ineq_mentions(const Expression& root, const Expression& needle) {
  std::vector<Expression> acc;
  ineq_collect_symbols(root, acc);
  for (const Expression& s : acc)
    if (s == needle) return true;
  return false;
}

/* Rational canônico -> nó Expression canônico (divisão fechada + simplify; Q puro). */
Expression rational_to_expr(const Rational& value) {
  return simplify(number(value.numerator()) / number(value.denominator()));
}

/* Semântica de UM segmento aberto: o interior nunca contém raiz, logo o sinal da amostra
 * é Negative(=-1)/Positive(=+1) e Zero impossible por construção. */
bool relation_accepts_sign(Relation relation, int sign) {
  switch (relation) {
    case Relation::Less:
    case Relation::LessEqual:
      return sign < 0;
    case Relation::Greater:
    case Relation::GreaterEqual:
      return sign > 0;
    default:
      return false; /* Equal/NotEqual gateados antes desta função */
  }
}

/* A relação inclui zeros (f(r)=0 satisfaz)? Só as NÃO-ESTRITAS. */
bool relation_includes_zero(Relation relation) {
  return relation == Relation::LessEqual || relation == Relation::GreaterEqual;
}

/* Peça "todos os reais": x está entre -infinity e +infinity (nós Extended da casa). */
Expression ineq_full_line_piece(const Expression& variable) {
  return cond_and({cond_greater(variable, negative_infinity()),
                   cond_less(variable, positive_infinity())});
}

double rat_to_double_checked(const Rational& value,
                                    const char** overflow_reason) {
  if (!value.numerator().fits_long_long() || !value.denominator().fits_long_long()) {
    *overflow_reason = "critical_isol_match_overflow";
    return 0.0;
  }
  return static_cast<double>(value.numerator().to_long_long()) /
         static_cast<double>(value.denominator().to_long_long());
}

/* Rational(a,b) − c e (hi+lo)/2 fechado em Q (mesma disciplina das amostras racionais).
 * Delegam a canon_rat_* (aritmética canônica única) — a forma cruzada anterior era a mesma
 * conta sem normalização explícita (o construtor de Rational já reduz). */
Rational rat_shift(const Rational& value, long long delta) {
  return canon_rat_add(value, Rational(Integer(delta)));
}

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

// Ordem total deterministica das fronteiras criticas (dedupe por posicao
// certificada: localizacoes disjuntas tornam a ordenacao total). Versao unica:
// os dois sitios de ordenacao (numerador e denominador) chamam esta funcao.
bool boundary_less(const CriticalBoundary& a, const CriticalBoundary& b) {
  if (a.sort_lo != b.sort_lo) return a.sort_lo < b.sort_lo;
  return !a.point_exact && b.point_exact;   // desempate deterministico defensivo
}

/* Fronteiras criticas EXATAS de um POLINOMIO univariado (Passo 4 da face de
 * desigualdades): solve() da casa + prova de rootness por substituicao, com
 * re-rodada incremental Radicals e isolamento Sturm certificado para
 * irracionais. Usado para o numerador E para o denominador (raizes do
 * denominador viram fronteiras de descontinuidade: nunca ponto de solucao,
 * nunca fusao de runs). Devolve false com *refusal nomeado em qualquer falha. */
bool collect_critical_boundaries(const Expression& poly,
                                        const Expression& variable,
                                        std::vector<CriticalBoundary>* out,
                                        const char** refusal) {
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
      *refusal = "inequality_roots_absent";
      return false;
    }
    /* [STORM] Coleta das soluções do solver em três classes: racionais (Q), complexos
     * genuínos (ignorados no eixo real — pin do dono) e algébricos NÃO-racionais candidatos.
     * Candidato só vira fronteira com rootness PROVADA; os não provados vão para `unverified`
     * e disparam UMA re-rodada incremental com ClosedFormPolicy::Radicals (superfície de
     * regressão zero: dispara somente onde antes se recusava critical_points_not_rational). */
    auto collect = [&](const SolutionSet& roots,
                       std::vector<Rational>& rational_out,
                       std::vector<Expression>& irrational_out,
                       std::vector<Expression>& unverified_out) -> bool {
      for (const auto& assignment_set : roots.solutions) {
        for (const auto& rule : assignment_set) {
          const Expression value = simplify(rule.to);
          if (value.try_rational()) {
            rational_out.push_back(*value.try_rational());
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
                  rational_out.push_back(*re);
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
            unverified_out.push_back(value);
            continue;
          }
          bool duplicate = false;
          for (const Expression& prior : irrational_out)
            if (prior == value) duplicate = true;
          if (!duplicate) irrational_out.push_back(value);
        }
      }
      return true;
    };
    if (!roots.proven_empty()) {
      if (roots.status != SolveStatus::Complete) {
        *refusal = "critical_points_not_complete";
        return false;
      }
      std::vector<Expression> unverified;
      if (!collect(roots, critical, algebraic_irrational, unverified)) return false;
      if (!unverified.empty()) {
        /* Re-rodada INCREMENTAL: mesma equação, política Radicals (Solve vs Roots da Wolfram).
         * Só roda onde a rota default publicaria objeatos RootOf — antes desta fatia, recusa. */
        critical.clear();
        algebraic_irrational.clear();
        SolveOptions radical_policy;
        radical_policy.closed_form = ClosedFormPolicy::Radicals;
        SolutionSet radicals;
        radicals = solve({cond_equal(poly, number(0))}, std::vector<Expression>{variable},
                         Assumptions(), radical_policy);
        if (radicals.failure != FailureKind::None ||
            (!radicals.proven_empty() && radicals.status != SolveStatus::Complete)) {
          *refusal = "critical_points_not_complete";
          return false;
        }
        unverified.clear();   // a re-rodada SUBSTITUI a lista: candidatos da rota default não herdam
        if (!collect(radicals, critical, algebraic_irrational, unverified)) return false;
        if (!unverified.empty()) {
          *refusal = "critical_root_not_verified";
          return false;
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
      *refusal = iso.refusal == RootIsolationRefusal::SturmOverBudget
                     ? "critical_isolation_over_budget"
                     : "critical_isolation_refused";
      return false;
    }
    if (!iso.complete) {
      *refusal = "critical_isolation_incomplete";
      return false;
    }
    /* Folhas ABERTAS = raízes irracionais certificadas; os singletons do isolamento já estão na
     * lista racional (mesma varredura de raíz racional por baixo) — contagem tem de CASAR com as
     * expressões radiciais provadas acima; divergência => mismatch NOMEADO (nunca chute). */
    std::vector<const IsolatedRealRoot*> open_leaves;
    for (const IsolatedRealRoot& leaf : iso.roots)
      if (!leaf.point_exact) open_leaves.push_back(&leaf);
    if (open_leaves.size() != algebraic_irrational.size()) {
      *refusal = "critical_isol_count_mismatch";
      return false;
    }
    /* Matching por chave aproximada ~ (ORDEM entre raízes não existe como álgebra em Q; a
     * certificação vem de rootness simbólica + disjunção dos certificados — o double indexa,
     * nunca publica). Ambiguidade/ausência => recusa nomeada. */
    std::vector<size_t> leaf_user(open_leaves.size(), std::size_t(-1));   // USO por folha (não por candidato)
    std::vector<size_t> assignment(algebraic_irrational.size(), std::size_t(-1));
    for (size_t i = 0; i < algebraic_irrational.size(); i++) {
      const Expression approximated = n_evaluate(algebraic_irrational[i]);
      if (approximated.type() != NodeType::Numeric) {
        *refusal = "critical_value_not_digitizable";
        return false;
      }
      const double probe = approximated.numeric_payload();
      size_t found = SIZE_MAX;
      size_t hits = 0;
      for (size_t j = 0; j < open_leaves.size(); j++) {
        const char* overflow = nullptr;
        const double lo = rat_to_double_checked(open_leaves[j]->interval.lower(), &overflow);
        if (overflow) { *refusal = overflow; return false; }
        const double hi = rat_to_double_checked(open_leaves[j]->interval.upper(), &overflow);
        if (overflow) { *refusal = overflow; return false; }
        if (probe > lo && probe < hi) { found = j; ++hits; }
      }
      if (hits != 1u || found == std::size_t(-1) || leaf_user[found] != std::size_t(-1)) {
        *refusal = "critical_isol_match_ambiguous";
        return false;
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

  *out = std::move(boundaries);
  return true;
}

/* Fracao unica p/q extraida de uma forma together(): Pow(base, inteiro < 0)
 * vira fator de denominador; expoente negativo nao inteiro => nao racional. */
struct RationalForm {
  Expression numerator;
  Expression denominator;
};

bool split_rational_form(const Expression& f, RationalForm* out) {
  auto negative_integer_exp = [](const Expression& e, long long* exp_out) -> bool {
    const auto v = e.try_rational();
    if (!v.has_value() || !v->is_integer()) return false;
    *exp_out = v->numerator().to_long_long();
    return true;
  };
  if (f.type() == NodeType::Pow && ast_arg_count(f) == 2u) {
    long long e = 0;
    if (negative_integer_exp(ast_arg_at(f, 1), &e) && e < 0) {
      out->numerator = number(1);
      out->denominator = pow(ast_arg_at(f, 0), number(-e));
      return true;
    }
    out->numerator = f;  /* expoente >= 0 ou nao inteiro: numerador (degree decide) */
    out->denominator = number(1);
    return true;
  }
  if (f.type() != NodeType::Mul) {
    out->numerator = f;
    out->denominator = number(1);
    return true;
  }
  std::vector<Expression> num_factors, den_bases;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(f); ++ast_arg_i) {
    const Expression factor = ast_arg_at(f, ast_arg_i);
    if (factor.type() == NodeType::Pow && ast_arg_count(factor) == 2u) {
      long long e = 0;
      if (negative_integer_exp(ast_arg_at(factor, 1), &e)) {
        if (e < 0) {
          den_bases.push_back(pow(ast_arg_at(factor, 0), number(-e)));
          continue;
        }
      } else if (const auto v = ast_arg_at(factor, 1).try_rational(); v && v->sign() < 0) {
        return false;  /* expoente negativo nao inteiro: fora da familia racional */
      }
    }
    num_factors.push_back(factor);
  }
  out->numerator = num_factors.empty() ? number(1)
                    : (num_factors.size() == 1u ? num_factors[0] : make_mul(num_factors));
  out->denominator = den_bases.empty() ? number(1)
                     : (den_bases.size() == 1u ? den_bases[0] : make_mul(den_bases));
  return true;
}

bool inequality_solve_impl(const Expression& relation_node, const Expression& variable,
                           InequalityReductionResult* out_sol, const char** refusal) {
  *refusal = nullptr;
  out_sol->pieces.clear();
  out_sol->empty_proven = false;

  InequalityConstraint constraint;
  if (!constraint_from_expression(relation_node, &constraint)) {
    *refusal = "relation_not_an_atom";
    return false;
  }
  const Relation relation = constraint.relation;
  if (relation == Relation::Equal) {
    /* forma de EQUAÇÃO segue a rota solve histórica (nunca interceptada por engano) */
    *refusal = "relation_is_equation_use_solve";
    return false;
  }
  if (relation == Relation::NotEqual) {
    /* != é complemento — fora da fatia 1; ausência HONESTA nomeada (gramática nem emite '!') */
    *refusal = "relation_neq_unsupported";
    return false;
  }

  /* Fronteira estendida (±∞): qualquer expressão finita é < +∞ e > -∞ sempre.
   * Relação decidível direto, sem amostragem (Wolfram: Reduce[x<Infinity,x]
   * -> Element[x, Reals]; x>Infinity -> False). -∞ chega também como mul(-1,+∞)
   * (o parser nega o alias inf/oo); reconhecida localmente. ComplexInfinity/
   * Indeterminate não têm ordem total: fora daqui (recusa nomeada mais abaixo). */
  auto neg_infinity_bound = [](const Expression& bound) {
    if (is_extended(bound)) return extended_kind_of(bound) == ExtendedKind::NegInfinity;
    if (bound.type() != NodeType::Mul) return false;
    std::vector<Expression> factors;
    canon_flatten(bound, NodeType::Mul, factors);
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
  const int lhs_rank = extended_rank(constraint.lhs);
  const int rhs_rank = extended_rank(constraint.rhs);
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
      default: holds = false; break;
    }
    if (holds) {
      out_sol->pieces.push_back(ineq_full_line_piece(variable));
    } else {
      out_sol->empty_proven = true;
    }
    return true;
  }
  if (is_extended(constraint.lhs) || is_extended(constraint.rhs)) {
    *refusal = "non_polynomial_inequality";
    return false;
  }

  /* Fronteira constante: variável isolada de um lado e expressão sem a
   * variável do outro (x < c, c > x, ...). A solução é a própria relação
   * normalizada (variável à esquerda) — sem amostragem: vale para qualquer
   * constante, inclusive transcendentes (x < √2, x > π), que a máquina de
   * forma racional recusaria por não serem polinomiais. */
  auto has_variable_impl = [](const Expression& side, const Expression& var, auto&& self) -> bool {
    if (expr_equal(side, var)) return true;
    for (const auto& child : side.args())
      if (self(child, var, self)) return true;
    return false;
  };
  auto has_variable = [&](const Expression& side) {
    return has_variable_impl(side, variable, has_variable_impl);
  };
  if (expr_equal(constraint.lhs, variable) && !has_variable(constraint.rhs)) {
    out_sol->pieces.push_back(relation_node);
    return true;
  }
  if (expr_equal(constraint.rhs, variable) && !has_variable(constraint.lhs)) {
    // Inverte a relação para a forma canônica (variável à esquerda).
    Relation flipped = Relation::Less;
    switch (relation) {
      case Relation::Less: flipped = Relation::Greater; break;
      case Relation::LessEqual: flipped = Relation::GreaterEqual; break;
      case Relation::Greater: flipped = Relation::Less; break;
      case Relation::GreaterEqual: flipped = Relation::LessEqual; break;
      default: flipped = Relation::Less; break;
    }
    const auto normalized = relation_to_expression(flipped, variable, constraint.lhs);
    if (!normalized) {
      *refusal = "relation_form_lost";
      return false;
    }
    out_sol->pieces.push_back(*normalized);
    return true;
  }

  /* Passo 1: f = together(lhs - rhs). SEM simplify: simplify cancela fatores
   * comuns (x/x -> 1) e apaga descontinuidades; together coleta para uma
   * fracao unica SEM cancelar. */
  Expression f = together(add({constraint.lhs, mul({number(-1), constraint.rhs})}));
  if (f.is_null()) {
    *refusal = "relation_form_lost";
    return false;
  }

  /* Passo 1b: SEM símbolos livres => relação constante: decidida POR EVALUAÇÃO EXATA
   * (compare_values, racionais) e, quando a ordem não é exata (transcendentes),
   * por avaliação NUMÉRICA RIGOROSA com cota de erro (numv_eval): o sinal só é
   * decidido se [valor - cota, valor + cota] exclui 0 — nunca palpite de double. */
  std::vector<Expression> symbols;
  ineq_collect_symbols(f, symbols);
  if (symbols.empty()) {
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
    if (order == OrderResult::Less) {
      holds = (relation == Relation::Less || relation == Relation::LessEqual);
    } else if (order == OrderResult::Greater) {
      holds = (relation == Relation::Greater || relation == Relation::GreaterEqual);
    } else if (order == OrderResult::Equal) {
      holds = relation_includes_zero(relation);
    } else {
      *refusal = "constant_order_not_decidable";
      return false;
    }
    if (holds) {
      out_sol->pieces.push_back(ineq_full_line_piece(variable));
    } else {
      out_sol->empty_proven = true;
    }
    return true;
  }

  /* Passo 2: a desconhecida PEDIDA precisa aparecer na relação (ausência nomeada). */
  if (!ineq_mentions(f, variable)) {
    *refusal = "variable_not_in_relation";
    return false;
  }

  /* Passo 3: família = FUNÇÃO RACIONAL univariada (numerador e denominador
   * polinomiais). together() já coletou; split_rational_form separa p/q.
   * Zeros do denominador viram fronteiras de descontinuidade (Passo 4): nunca
   * ponto de solução, nunca fusão de runs — a descontinuidade divide o eixo. */
  RationalForm form;
  if (!split_rational_form(f, &form)) {
    *refusal = "non_polynomial_inequality";
    return false;
  }
  const DegreeResult num_deg = degree(form.numerator, variable);
  const DegreeResult den_deg = degree(form.denominator, variable);
  if (!num_deg.is_polynomial || !den_deg.is_polynomial) {
    *refusal = "non_polynomial_inequality";
    return false;
  }
  if (den_deg.is_zero) {
    /* denominador identicamente zero: f indefinida em todo o eixo */
    out_sol->empty_proven = true;
    return true;
  }
  const bool numerator_zero = num_deg.is_zero;
  const bool denominator_const = den_deg.degree == 0;

  /* Passo 4: fronteiras críticas do numerador (+ denominador, se houver). */
  std::vector<CriticalBoundary> boundaries;
  if (!numerator_zero) {
    if (!collect_critical_boundaries(form.numerator, variable, &boundaries, refusal))
      return false;
  }
  if (!denominator_const) {
    std::vector<CriticalBoundary> den_boundaries;
    if (!collect_critical_boundaries(form.denominator, variable, &den_boundaries, refusal))
      return false;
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
      *refusal = "sample_sign_not_decidable";
      return false;
    }
    /* numerador identicamente zero: f ≡ 0 onde definida — todos os segmentos
     * valem sse a relacao inclui zeros (pontos de descontinuidade excluidos). */
    selected[i] = numerator_zero ? include_roots
                                 : relation_accepts_sign(relation, value->sign());
  }

  /* Solutions isoladas: raiz cujos dois lados vizinhos NÃO foram selecionados e a relação
   * inclui zeros (ex.: (x-1)^2<=0 => {1}) — átomo x==r reparseável. */
  if (include_roots && !selected.empty()) {
    for (size_t t = 0; t < k; t++) {
      /* descontinuidade nunca e ponto isolado: f e indefinida ali */
      if (!boundaries[t].discontinuity && !selected[t] && !selected[t + 1]) {
        out_sol->pieces.push_back(cond_equal(variable, bounds[t]));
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
    out_sol->pieces.push_back(piece);
    i = end + 1;
  }

  if (out_sol->pieces.empty()) {
    /* nenhum segmento selecionado e nenhuma raiz isolada: conjunto vazio provado pela
     * partição completa (cada ponto da reta foi coberto por algum teste acima). */
    out_sol->empty_proven = true;
  }
  return true;
}

}  // namespace

namespace {

// Literal de recusa -> FailureKind. Única tabela: os literais são os EXATOS
// que o motor publicava no adaptador (corpus do REPL depende deles); aqui
// cada um ganha sua categoria tipada da lib. Literais desconhecidos (não
// deveriam ocorrer — todo `return false` do impl nomeia um) caem em
// NotSupported sem inventar literal novo.
FailureKind failure_kind_for_reason(const char* reason) {
  if (reason == nullptr) return FailureKind::NotSupported;
  if (std::string_view(reason) == "relation_not_an_atom" ||
      std::string_view(reason) == "relation_is_equation_use_solve" ||
      std::string_view(reason) == "relation_form_lost" ||
      std::string_view(reason) == "variable_not_in_relation") {
    return FailureKind::InvalidArgument;
  }
  if (std::string_view(reason) == "critical_isolation_over_budget" ||
      std::string_view(reason) == "critical_isol_match_overflow") {
    return FailureKind::ResourceLimit;
  }
  return FailureKind::NotSupported;
}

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

// Compara duas fronteiras: -1/0/1 (a<b, a==b, a>b), nullopt quando a ordem
// não é decidível (racionais decidem exato; transcendentes via numv_eval
// com cota de erro — sinal só se o intervalo exclui 0).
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

bool atom_bound(const Expression& atom, const Expression& variable, PieceBound& out,
                bool& is_lower) {
  if (atom.type() != NodeType::Fn || ast_arg_count(atom) != 2u) return false;
  if (!expr_equal(ast_arg_at(atom, 0), variable)) return false;
  const Expression bound = ast_arg_at(atom, 1);
  const FnKind kind = atom.fn_kind();
  if (kind == FnKind::EvGreater || kind == FnKind::EvGreaterEq) {
    is_lower = true;
    out.strict = kind == FnKind::EvGreater;
  } else if (kind == FnKind::EvLess || kind == FnKind::EvLessEq) {
    is_lower = false;
    out.strict = kind == FnKind::EvLess;
  } else {
    return false;
  }
  if (is_extended(bound)) return false;   // fronteira ±∞: raio, sem limite finito
  out.value = bound;
  out.present = true;
  return true;
}

std::optional<PieceInterval> flatten_piece(const Expression& piece, const Expression& variable) {
  PieceInterval interval;
  if (piece.type() == NodeType::Fn && piece.fn_kind() == FnKind::EvAnd) {
    for (std::size_t i = 0; i < ast_arg_count(piece); ++i) {
      PieceBound bound; bool is_lower = false;
      if (!atom_bound(ast_arg_at(piece, i), variable, bound, is_lower)) return std::nullopt;
      if (is_lower) interval.lower = bound; else interval.upper = bound;
    }
    return interval;
  }
  PieceBound bound; bool is_lower = false;
  if (!atom_bound(piece, variable, bound, is_lower)) return std::nullopt;
  if (is_lower) interval.lower = bound; else interval.upper = bound;
  return interval;
}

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
    result.reason = "relation_not_an_atom";
    return result;
  }
  // Resolve cada relação e mantém a lista corrente de intervalos (começa com
  // a reta inteira: um raio duplo).
  std::vector<PieceInterval> current{PieceInterval{}};
  for (const Expression& relation : relations) {
    const InequalityReductionResult each = reduce_inequality(relation, variable);
    if (each.failure != FailureKind::None) return each;   // propaga a recusa nomeada
    if (each.empty_proven) {
      result.empty_proven = true;
      return result;
    }
    std::vector<PieceInterval> next;
    for (const Expression& piece : each.pieces) {
      const auto flat = flatten_piece(piece, variable);
      if (!flat) {
        result.failure = FailureKind::NotSupported;
        result.reason = "inequality_intersection_unreadable";
        result.pieces.clear();
        return result;
      }
      for (const PieceInterval& cur : current) {
        if (const auto hit = intersect_intervals(cur, *flat)) next.push_back(*hit);
      }
    }
    if (next.empty()) {
      result.empty_proven = true;   // interseção vazia PROVADA pelas peças
      return result;
    }
    current = std::move(next);
  }
  for (const PieceInterval& interval : current) result.pieces.push_back(rebuild_piece(interval, variable));
  result.failure = FailureKind::None;
  result.reason = nullptr;
  return result;
}

InequalityReductionResult reduce_inequality(const Expression& relation, const Expression& variable) {
  InequalityReductionResult result;
  const char* refusal = nullptr;
  if (!inequality_solve_impl(relation, variable, &result, &refusal)) {
    // Recusa: o impl já limpou pieces/empty_proven na entrada e só nomeia o
    // motivo; aqui o literal vira FailureKind tipado. reason nunca fica nulo
    // sob recusa (todo caminho de `return false` do impl nomeia um literal).
    result.pieces.clear();
    result.empty_proven = false;
    result.failure = failure_kind_for_reason(refusal);
    result.reason = refusal != nullptr ? refusal : "inequality_solve_refused";
    return result;
  }
  result.failure = FailureKind::None;
  result.reason = nullptr;
  return result;
}

}  // namespace symmath

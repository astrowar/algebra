/* adapter_ineq.cpp - desigualdades lineares/polinomiais no REPL
 * (extraido de symmath_adapter.cpp na Fase 3 do refactor do REPL). */
#include "adapter_common.h"

/* Varredura própria de símbolos livres (o helper collect_free_symbols do adapter vive mais
 * abaixo e tem outro escopo; aqui o nome distingue para evitar colisões de merge). */
static void ineq_collect_symbols(const Expression& expression, std::vector<Expression>& acc) {
  if (expression.is_null()) return;
  if (expression.type() == NodeType::Symbol) {
    for (const Expression& seen : acc)
      if (seen == expression) return;
    acc.push_back(expression);
    return;
  }
  for (const Expression& child : expression.args()) ineq_collect_symbols(child, acc);
}

static bool ineq_mentions(const Expression& root, const Expression& needle) {
  std::vector<Expression> acc;
  ineq_collect_symbols(root, acc);
  for (const Expression& s : acc)
    if (s == needle) return true;
  return false;
}

/* Rational canônico -> nó Expression canônico (divisão fechada + simplify; Q puro). */
static Expression rational_to_expr(const Rational& value) {
  return simplify(number(value.numerator()) / number(value.denominator()));
}

/* Semântica de UM segmento aberto: o interior nunca contém raiz, logo o sinal da amostra
 * é Negative(=-1)/Positive(=+1) e Zero impossible por construção. */
static bool relation_accepts_sign(Relation relation, int sign) {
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
static bool relation_includes_zero(Relation relation) {
  return relation == Relation::LessEqual || relation == Relation::GreaterEqual;
}

/* Peça "todos os reais": x está entre -infinity e +infinity (nós Extended da casa). */
static Expression ineq_full_line_piece(const Expression& variable) {
  return cond_and({cond_greater(variable, negative_infinity()),
                   cond_less(variable, positive_infinity())});
}

static double rat_to_double_checked(const Rational& value,
                                    const char** overflow_reason) {
  if (!value.numerator().fits_long_long() || !value.denominator().fits_long_long()) {
    *overflow_reason = "critical_isol_match_overflow";
    return 0.0;
  }
  return static_cast<double>(value.numerator().to_long_long()) /
         static_cast<double>(value.denominator().to_long_long());
}

/* Rational(a,b) − c e (hi+lo)/2 fechado em Q (mesma disciplina das amostras racionais). */
static Rational rat_shift(const Rational& value, long long delta) {
  return Rational(value.numerator() + Integer(delta) * value.denominator(), value.denominator());
}

static Rational rat_midpoint(const Rational& left, const Rational& right) {
  const Rational sum(left.numerator() * right.denominator() + right.numerator() * left.denominator(),
                     left.denominator() * right.denominator());
  return Rational(sum.numerator(), sum.denominator() * Integer(2LL));
}

bool solve_inequality_core(const Expression& relation_node, const Expression& variable,
                           InequalitySolution* out_sol, const char** refusal) {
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

  /* Passo 1: f = lhs - rhs (sentido preservado por subtração injectiva em ℝ). */
  Expression f = simplify(constraint.lhs - constraint.rhs);
  if (f.is_null()) {
    *refusal = "relation_form_lost";
    return false;
  }

  /* Passo 1b: SEM símbolos livres => relação constante: decidida POR EVALUAÇÃO EXATA. */
  std::vector<Expression> symbols;
  ineq_collect_symbols(f, symbols);
  if (symbols.empty()) {
    const OrderResult order = compare_values(f, number(0));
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

  /* Passo 3: família fechat 1 = POLINÔMIO univariado; o resto recusa nomeada. */
  const DegreeResult deg = degree(f, variable);
  if (!deg.is_polynomial) {
    *refusal = "non_polynomial_inequality";
    return false;
  }

  /* Passo 4 [STORM]: pontos críticos EXATOS via solve() da casa; completidade exigida. Racionais
   * seguem a rota histórica; reais-irracionais (±√d) ganham ISOLAMENTO CERTIFICADO
   * (isolate_real_roots) + expressão radical publicada pelo solver — antes desta fatia a ausência
   * era <critical_points_not_rational> (gap uiA, corpus 226). */
  std::vector<Rational> critical;
  std::vector<Expression> algebraic_irrational;   // valores radiciais reais (na ordem do solver)
  {
    SolutionSet roots;
    try {
      roots = solve({cond_equal(f, number(0))}, std::vector<Expression>{variable},
                    Assumptions(), SolveOptions());
    } catch (...) {
      *refusal = "roots_solver_trap";
      return false;
    }
    if (map_failure(roots.failure) != SYM_OP_OK) {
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
            const std::vector<Expression> parts = value.args();
            if (parts.size() == 2u) {
              const std::optional<Rational> im = parts[1].try_rational();
              if (im && im->is_zero()) {
                const std::optional<Rational> re = parts[0].try_rational();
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
          const Expression fe = expand(f);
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
        try {
          radicals = solve({cond_equal(f, number(0))}, std::vector<Expression>{variable},
                           Assumptions(), radical_policy);
        } catch (...) {
          *refusal = "roots_solver_trap";
          return false;
        }
        if (map_failure(radicals.failure) != SYM_OP_OK ||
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
  std::vector<CriticalBoundary> boundaries;
  for (const Rational& r : critical)
    boundaries.push_back({r, r, rational_to_expr(r), true});
  if (!algebraic_irrational.empty()) {
    const RootIsolationResult iso = isolate_real_roots(f, variable);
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
  std::sort(boundaries.begin(), boundaries.end(),
            [](const CriticalBoundary& a, const CriticalBoundary& b) {
              if (a.sort_lo != b.sort_lo) return a.sort_lo < b.sort_lo;
              return !a.point_exact && b.point_exact;   // desempate determinístico defensivo
            });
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
    selected[i] = relation_accepts_sign(relation, value->sign());
  }

  /* Solutions isoladas: raiz cujos dois lados vizinhos NÃO foram selecionados e a relação
   * inclui zeros (ex.: (x-1)^2<=0 => {1}) — átomo x==r reparseável. */
  if (include_roots && !selected.empty()) {
    for (size_t t = 0; t < k; t++) {
      if (!selected[t] && !selected[t + 1]) {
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
    while (end < k && include_roots && selected[end + 1]) end++;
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
        /* orientação canônica de leitura: a desconhecida à ESQUERDA ('x > a', 'x >= a') */
        conj_a = include_roots ? cond_geq(variable, bounds[i - 1])
                               : cond_greater(variable, bounds[i - 1]);
        has_a = true;
      }
      if (!hi_ray) {
        conj_b = include_roots ? cond_leq(variable, bounds[end])
                               : cond_less(variable, bounds[end]);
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


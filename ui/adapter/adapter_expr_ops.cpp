/* adapter_expr_ops.cpp - ops-de-expressao (eval_expression_op) e folds
 * numericos (extraido de symmath_adapter.cpp na Fase 3 do refactor do REPL). */
#include "adapter_common.h"

/* [UI-R1/FOLD — classe BUG-DAS-02 na borda] DOBRAMENTO NUMÉRICO antes de publicar o resultado de
 * uma operação whose forma é ARITMÉTICA PURAMENTE NUMÉRICA. Medido RED no dono (pós-cfff4da):
 * dot([1,2],[1,4]) publicava '1 * 1 + 2 * 4' em vez de 9 — a face da lib (dot de matrix.hpp) publica
 * composição pura por contrato ('o dot público publica composição pura', src/linalg/
 * vector_geometry.cpp), e a BORDA era quem devia dobrar (precedente interno: folded_dot da geometria;
 * externo: simplify fecha — corpus 245 linha 2 media simplify(dot(...)) == 11).
 * Portão certo em vez de reimplementação: full_simplify da lib (canonização §12 das suítes DAS —
 * mesmo motor que fecha racionais/potências). GUARD DE ALCANCE: só dobra quando NÃO HÁ símbolo livre
 * na árvore — composições simbólicas (dot([x,y],[x,y]) = x*x + y*y, golden 245 linha 3) permanecem
 * BYTE-A-BYTE idênticas; drift-zero por construção nas famílias existentes. */
/* [OP/DECLARED] Variáveis de diferenciação de uma lista DiffVar (exclusão da
 * restauração: um header igual a variável do problema permanece símbolo). */
static std::vector<Expression> diff_var_variables(const std::vector<DiffVar>& vars) {
  std::vector<Expression> out;
  out.reserve(vars.size());
  for (const DiffVar& v : vars) out.push_back(v.variable);
  return out;
}

Expression fold_if_pure_numeric(const Expression& e) {
  if (e.is_null()) return e;
  std::vector<Expression> free_symbols;
  collect_free_symbols(e, free_symbols);
  if (!free_symbols.empty()) return e; /* forma simbólica: composição preservada (sem reorder) */
  const Expression folded = full_simplify(e);
  return folded.is_null() ? e : folded;
}

/* [REPL-EVAL/FOLD] Linha avulsa/eval(...) devolvia a composição CRUA ('1+1' -> '1 + 1'):
 * op_eval só fazia parse + redução de desigualdade e imprimia. Dobramento recursivo de
 * SUBÁRVORES puramente numéricas (folhas Rational/Numeric/Constant sob Add/Mul/Pow/Complex,
 * sem Symbol e sem Fn) via full_simplify — mesmo portão de fold_if_pure_numeric, agora
 * bottom-up: '1+1' -> 2, '(1+1)*x' -> 2*x, 'x+1+1' -> x+2, enquanto 'x+1', 'sin(1)',
 * 'pi+1' e relações ficam byte-a-byte (nada simbólico é reordenado nem avaliado). */
bool subtree_is_closed_numeric(const Expression& e) {
    if (is_kind(e.type(), NumericNodeType::Rational) || is_kind(e.type(), NumericNodeType::Approximate) || is_kind(e.type(), AtomicNodeType::Constant) || is_kind(e.type(), NumericNodeType::Extended)) {
      return true; /* literal fechado (Extended: ±∞ não tem símbolo livre) */
  } else if (is_kind(e.type(), AlgebraicNodeType::Add) || is_kind(e.type(), AlgebraicNodeType::Mul) || is_kind(e.type(), AlgebraicNodeType::Pow) || is_kind(e.type(), NumericNodeType::Complex) || is_kind(e.type(), FunctionalNodeType::Fn)) {
      /* Fn de argumentos fechados numericos (sin(0), exp(-inf), ...): dobra via
       * full_simplify (pontos notaveis / estendidos). Sem isto, eval(Fn(0)) ficava
       * sin(0) em vez de 0, divergindo de simplify. */
      if (e.args().empty()) return false;
      for (const Expression& child : e.args())
        if (!subtree_is_closed_numeric(child)) return false;
      return true;
  } else {
      return false; /* Symbol, List, Derivative, relações, ...: nunca dobra aqui */
  }

}

/* Disciplina funcional: NUNCA muta um nó — a entrada é só lida; filhos dobrados viram
 * handles novos e o resultado é montado por make_add/make_mul/make_pow/list/make_fn. */
/* [EVAL/INDETERMINADO] Canal estendido da casa para formas indeterminadas:
 * ±∞ somados com sinal oposto (∞−∞) e 0·∞ são indeterminados — publicam-se
 * como indeterminate() (ExtendedKind::Indeterminate), nunca como a forma
 * crua add/mul nem como um valor inventado. A detecção é só de eval:
 * simplify() permanece como estava (o canal de recusa lá é outro). */
bool expr_is_extended_kind(const Expression& f, ExtendedKind kind) {
  return f.type() == identity_of(NumericNodeType::Extended) && extended_kind_of(f) == kind;
}
bool expr_is_infinity_factor(const Expression& f) {
  if (expr_is_extended_kind(f, ExtendedKind::PosInfinity) ||
      expr_is_extended_kind(f, ExtendedKind::NegInfinity))
    return true;
  /* Mul(-1, +∞) é a forma de sinal de -∞ antes da dobra dos filhos. */
  if (f.type() == identity_of(AlgebraicNodeType::Mul) && f.args().size() == 2u) {
    const auto is_minus_one = [](const Expression& g) {
      return g.type() == identity_of(NumericNodeType::Rational) && g.try_rational().has_value() &&
             *g.try_rational() == Rational{-1};
    };
    return (is_minus_one(f.args()[0]) && expr_is_extended_kind(f.args()[1], ExtendedKind::PosInfinity)) ||
           (is_minus_one(f.args()[1]) && expr_is_extended_kind(f.args()[0], ExtendedKind::PosInfinity));
  }
  return false;
}
bool expr_is_pos_infinity_factor(const Expression& f) {
  return expr_is_extended_kind(f, ExtendedKind::PosInfinity);
}
bool expr_is_neg_infinity_factor(const Expression& f) {
  if (expr_is_extended_kind(f, ExtendedKind::NegInfinity)) return true;
  if (f.type() == identity_of(AlgebraicNodeType::Mul) && f.args().size() == 2u) {
    const auto is_minus_one = [](const Expression& g) {
      return g.type() == identity_of(NumericNodeType::Rational) && g.try_rational().has_value() &&
             *g.try_rational() == Rational{-1};
    };
    return (is_minus_one(f.args()[0]) && expr_is_extended_kind(f.args()[1], ExtendedKind::PosInfinity)) ||
           (is_minus_one(f.args()[1]) && expr_is_extended_kind(f.args()[0], ExtendedKind::PosInfinity));
  }
  return false;
}
bool children_have_infinity_pattern(const Expression& e, const std::vector<Expression>& children) {
  if (e.type() == identity_of(AlgebraicNodeType::Add)) {
    bool pos = false, neg = false;
    for (const Expression& child : children) {
      pos = pos || expr_is_pos_infinity_factor(child);
      neg = neg || expr_is_neg_infinity_factor(child);
    }
    return pos && neg;
  }
  if (e.type() == identity_of(AlgebraicNodeType::Mul)) {
    bool zero = false, infinity = false;
    for (const Expression& child : children) {
      zero = zero || (child.type() == identity_of(NumericNodeType::Rational) &&
                      child.try_rational().has_value() && child.try_rational()->is_zero());
      infinity = infinity || expr_is_infinity_factor(child);
    }
    return zero && infinity;
  }
  return false;
}
bool subtree_has_infinity_pattern(const Expression& e) {
  if (e.type() == identity_of(EvaluationNodeType::Hold) ||
      e.type() == identity_of(EvaluationNodeType::Inactive))
    return false;
  if (children_have_infinity_pattern(e, e.args())) return true;
  for (const Expression& child : e.args())
    if (subtree_has_infinity_pattern(child)) return true;
  return false;
}

thread_local double g_propagation_error = 0.0;

Expression fold_numeric_subtrees(const Expression& e, bool in_add) {
  if (e.is_null() || e.args().empty()) return e;
  /* Forma de SINAL: Mul(-1, u) e Pow(u, -1) sao representacao de sinal/inverso do parser
   * (impressos '- u' / 'u^(-1)'); dobrar vira '+ -1' / '1/2' e muda goldens por ruido. */
  /* Bloqueia Mul(-1, ·) como forma de sinal ('- u'): dobrar dentro de Add imprimiria
   * 'x + -5' em vez de 'x - (2 + 3)'. Fora de Add, Mul(-1, composto) ('-(2+3)', '-2^2')
   * DOBRA: full_simplify fecha em -5/-4. Mul(-1, folha) nunca dobra (sinal puro). */
  if (e.type() == identity_of(AlgebraicNodeType::Mul) && e.args().size() == 2u) {
    const auto is_minus_one = [](const Expression& f) {
      return f.type() == identity_of(NumericNodeType::Rational) && f.try_rational().has_value() && *f.try_rational() == Rational{-1};
    };
    const auto is_leaf = [](const Expression& f) {
      return f.type() == identity_of(NumericNodeType::Rational) || f.type() == identity_of(NumericNodeType::Approximate) || f.type() == identity_of(AtomicNodeType::Constant);
    };
    /* Só a FORMA DE SINAL com -1 é bloqueada (dentro de Add, dobrar imprimiria
     * 'x + -5' em vez de 'x - (2 + 3)'). O `|| in_add` solto bloqueava TODO Mul de
     * 2 argumentos dentro de Add — (x+0)*1+0 nunca dobrava (medido). */
    if ((is_minus_one(e.args()[0]) && is_leaf(e.args()[1])) ||
        (is_minus_one(e.args()[1]) && is_leaf(e.args()[0])) ||
        (in_add && (is_minus_one(e.args()[0]) || is_minus_one(e.args()[1]))))
      return e;
  }
  if (e.type() == identity_of(AlgebraicNodeType::Pow) && e.args().size() == 2u &&
      e.args()[1].type() == identity_of(NumericNodeType::Rational) && e.args()[1].try_rational().has_value() &&
      *e.args()[1].try_rational() == Rational{-1})
    return e;
  if (subtree_is_closed_numeric(e) && !subtree_has_infinity_pattern(e)) {
    /* [APPROX-PROPAGACAO] Subarvore com Approximate: full_simplify nao dobra
     * aritmetica sobre a ilha aproximada (pow(~a,2) ficava cru). numv_eval
     * propaga o valor numericamente e devolve Approximate — a ilha permanece
     * aproximada, nunca promovida a exata. Sem Approximate, full_simplify. */
    bool has_approx = false;
    {
      std::function<bool(const Expression&)> scan = [&](const Expression& f) -> bool {
        if (f.type() == identity_of(NumericNodeType::Approximate)) return true;
        for (const Expression& c : f.args())
          if (scan(c)) return true;
        return false;
      };
      has_approx = scan(e);
    }
    if (has_approx) {
      const NumvEvaluated numv = numv_eval(e, 16);
      if (numv.available && !numv.is_complex) {
        /* [APPROX-PROP] cota de erro propagada (R5): registrada para o op_eval
         * publicar nas condicoes — o valor dobrado e' o mesmo, a incerteza
         * agora viaja junto em vez de evaporar no fold. */
        if (numv.absolute_error_bound > g_propagation_error) {
          g_propagation_error = numv.absolute_error_bound;
        }
        /* Cota propagada vai no no (approximate->machine_with_error aplica o
         * piso de ulp): a linha principal passa a mostrar o erro REAL. */
        return approximate(numv.value.to_double().value_or(0.0),
                                   numv.absolute_error_bound);
      }
    }
    const Expression folded = full_simplify(e);
    return folded.is_null() ? e : folded;
  }
  std::vector<Expression> rebuilt;
  bool changed = false;
  for (const Expression& arg : e.args()) {
    const Expression child = fold_numeric_subtrees(arg, e.type() == identity_of(AlgebraicNodeType::Add));
    if (!child.is_null() && !expr_equal(child, arg)) changed = true;
    rebuilt.push_back(child.is_null() ? arg : child);
  }
  /* [REPL-EVAL/COLLAPSE] Colapso de IDENTIDADE/ZERO após dobrar os filhos — distinto de
   * canonizar: só remove fatores/termos neutros e absorve zero (1*k -> k, 0*k -> 0,
   * 1+0*x -> 1, x+0 -> x). Guardas DEC-13/D04: 0 * x^(-1) e 0 * infinito NÃO colapsam
   * (indeterminado como função); sinal -1 preservado (Mul(-1, u) imprime '-u'). */
  auto is_zero_rat = [](const Expression& f) {
    return f.type() == identity_of(NumericNodeType::Rational) && f.try_rational().has_value() &&
           f.try_rational()->is_zero();
  };
  auto is_one_rat = [](const Expression& f) {
    return f.type() == identity_of(NumericNodeType::Rational) && f.try_rational().has_value() &&
           f.try_rational()->is_one();
  };
  std::function<bool(const Expression&)> has_unsafe_zero_factor = [&](const Expression& f) -> bool {
    if (f.type() == identity_of(NumericNodeType::Extended)) return true;
    if (f.type() == identity_of(AlgebraicNodeType::Pow) && f.args().size() == 2u && f.args()[1].try_rational().has_value() &&
        f.args()[1].try_rational()->is_negative())
      return true;
    for (const Expression& child : f.args())
      if (has_unsafe_zero_factor(child)) return true;
    return false;
  };
    if (is_kind(e.type(), AlgebraicNodeType::Add)) {
  {
      if (std::any_of(rebuilt.begin(), rebuilt.end(),
                      [](const Expression& term) { return expr_is_extended_kind(term, ExtendedKind::Indeterminate); }) ||
          children_have_infinity_pattern(e, rebuilt))
        return indeterminate();
      std::vector<Expression> keep;
      for (const Expression& term : rebuilt) {
        if (is_zero_rat(term)) continue;
        if (term.type() == identity_of(AlgebraicNodeType::Mul)) {
          /* args() devolve POR VALOR: bind uma vez (duas chamadas gerariam temporários
           * distintos — UAF que derrubava eval(1+0*x)). */
          const std::vector<Expression> term_args = term.args();
          if (std::any_of(term_args.begin(), term_args.end(), is_zero_rat) &&
              !std::any_of(term_args.begin(), term_args.end(), has_unsafe_zero_factor))
            continue; /* termo inteiro é zero (ex.: Mul(-1, 0)) */
        }
        keep.push_back(term);
      }
      if (keep.empty()) return number(0);
      if (keep.size() == rebuilt.size() && !changed) return e; /* nada colapsado: forma original */
      return keep.size() == 1u ? keep.front() : make_add(keep);
    }
  } else if (is_kind(e.type(), AlgebraicNodeType::Mul)) {
  {
      if (std::any_of(rebuilt.begin(), rebuilt.end(),
                      [](const Expression& factor) { return expr_is_extended_kind(factor, ExtendedKind::Indeterminate); }) ||
          children_have_infinity_pattern(e, rebuilt))
        return indeterminate();
      if (std::any_of(rebuilt.begin(), rebuilt.end(), is_zero_rat) &&
          !std::any_of(rebuilt.begin(), rebuilt.end(), has_unsafe_zero_factor))
        return number(0); /* absorção por zero (guarda D04 acima) */
      std::vector<Expression> keep;
      for (const Expression& factor : rebuilt) {
        /* Fator 1^(-1) (forma de x/1): vale 1, cai no colapso de identidade. */
        if (factor.type() == identity_of(AlgebraicNodeType::Pow) && factor.args().size() == 2u &&
            is_one_rat(factor.args()[0]) && factor.args()[1].try_rational().has_value() &&
            factor.args()[1].try_rational()->is_negative())
          continue;
        if (!is_one_rat(factor)) keep.push_back(factor);
      }
      if (keep.empty()) return number(1);
      if (keep.size() == rebuilt.size() && !changed) return e; /* nada colapsado: forma original */
      return keep.size() == 1u ? keep.front() : make_mul(keep);
    }
  } else if (is_kind(e.type(), AlgebraicNodeType::Pow)) {
  {
      if (rebuilt.size() != 2u) return e;
      if (expr_is_extended_kind(rebuilt[0], ExtendedKind::Indeterminate))
        return indeterminate();
      const auto exp_rat = rebuilt[1].try_rational();
      const auto base_rat = rebuilt[0].try_rational();
      // REVIEW(defect)[LIKELY]: infinity^0 -> 1 (guard excludes only a literal zero base, not an Extended/infinite base); expected indeterminate for infinite bases (currently masked by full_simplify, which also returns 1).
      if (exp_rat && exp_rat->is_zero() && !(base_rat && base_rat->is_zero()))
        return number(1); /* a^0 -> 1 (base não-literal-zero; 0^0 fica intacto) */
      if (exp_rat && exp_rat->is_one()) return rebuilt[0]; /* u^1 -> u */
      if (base_rat && base_rat->is_one() && exp_rat) return number(1); /* 1^n -> 1 (n racional) */
      if (!changed) return e;
      return make_pow(rebuilt[0], rebuilt[1]);
    }
  } else if (is_kind(e.type(), StructuralNodeType::List)) {
      if (!changed) return e;
      return list(rebuilt);
  } else if (is_kind(e.type(), FunctionalNodeType::Fn)) {
  {
      // Fn sobre literal estendido (exp(-inf), erf(inf), ...): full_simplify dobra via
      // extended_value_rule (exp(±∞)/log(+∞)). Checa ANTES do early-return !changed:
      // o filho pode já ser -inf literal (sem mudança) e ainda assim dobrar.
      if (rebuilt.size() == 1u && expr_is_extended_kind(rebuilt.front(), ExtendedKind::Indeterminate))
        return indeterminate();
      if (rebuilt.size() == 1u && rebuilt.front().type() == identity_of(NumericNodeType::Extended)) {
        const Expression folded = full_simplify(make_fn(e.fn_kind(), rebuilt));
        if (!folded.is_null()) return folded;
      }
      if (!changed) return e;
      if (is_custom_function(e)) return custom_function(custom_function_name(e), rebuilt);
      return make_fn(e.fn_kind(), rebuilt);
    }
  } else {
   return e; /* tipos exóticos: poda incompleta é segura; cabeça perdida não é */
  }

}

/* [W5] Coeficiente numérico de um Mul achatado: '3 * 2 * y' -> '6 * y'. Passa
 * primeiro pelo fold de subárvores fechadas e depois combina os fatores
 * puramente numéricos de cada Mul (2+ fatores) num único fator via
 * full_simplify. Só nas faces de cálculo (grad/jac/hess/curl/...): o fold
 * global de op_eval preserva a forma '2 * cos(t) * -1 * sin(t)' pinada. */
Expression combine_mul_coeffs(const Expression& e) {
  if (e.is_null() || e.args().empty()) return e;
  std::vector<Expression> rebuilt;
  for (const Expression& arg : e.args()) rebuilt.push_back(combine_mul_coeffs(arg));
  if (e.type() == identity_of(AlgebraicNodeType::Mul) && rebuilt.size() >= 2u) {
    /* fatores numericos recursivos (achata SO para contar/dobrar) */
    std::vector<Expression> numeric, other;
    for (const Expression& f : rebuilt) {
      if (f.type() == identity_of(AlgebraicNodeType::Mul)) {
        for (const Expression& g : f.args())
          (subtree_is_closed_numeric(g) ? numeric : other).push_back(g);
      } else {
        (subtree_is_closed_numeric(f) ? numeric : other).push_back(f);
      }
    }
    if (numeric.size() >= 2u) {
      const Expression coeff = full_simplify(make_mul(numeric));
      /* produto ±1: preservar a forma de sinal aninhada ('w - (-1 * w)') em
       * vez de achatar para 'w + 1 * w' — só dobra coeficiente 'de verdade'. */
      const bool coeff_is_pm1 =
          coeff.type() == identity_of(NumericNodeType::Rational) && coeff.try_rational().has_value() &&
          (*coeff.try_rational() == Rational{1} || *coeff.try_rational() == Rational{-1});
      if (!coeff.is_null() && !coeff_is_pm1) {
        std::vector<Expression> out;
        out.push_back(coeff);
        for (const Expression& f : other) out.push_back(f);
        return out.size() == 1u ? out.front() : make_mul(out);
      }
    }
  }
    if (is_kind(e.type(), AlgebraicNodeType::Add)) {
  return rebuilt.size() == 1u ? rebuilt.front() : make_add(rebuilt);
  } else if (is_kind(e.type(), AlgebraicNodeType::Mul)) {
  return rebuilt.size() == 1u ? rebuilt.front() : make_mul(rebuilt);
  } else if (is_kind(e.type(), AlgebraicNodeType::Pow)) {
      return rebuilt.size() == 2u ? make_pow(rebuilt[0], rebuilt[1]) : e;
  } else if (is_kind(e.type(), StructuralNodeType::List)) {
  return list(rebuilt);
  } else if (is_kind(e.type(), FunctionalNodeType::Fn)) {
      if (is_custom_function(e)) return custom_function(custom_function_name(e), rebuilt);
      return make_fn(e.fn_kind(), rebuilt);
  } else {
   return e;
  }

}
Expression fold_coeffs(const Expression& e) {
  return combine_mul_coeffs(fold_numeric_subtrees(e));
}

/* [AUDIT-REPL/E1] O sistema que chegou tem ALGUMA EQUACAO ('==')? solve() consome EQUACOES: um
 * membro sem no relacional Equal nao traz relacao alguma para resolver. Medido RED: 'solve(x,y)'
 * e 'solve(1,x)' recusavam CRUO ('entrada invalida para esta operacao' SEM <token>, audit E1),
 * embora a sessao ja publique causa nomeada em toda recusa da casa.
 * NAO e palpite de forma: relation_from_expression e a leitura ESTRUTURAL do proprio AST da casa
 * (porta publica inequalities/inequality.hpp) — a MESMA porta que o gate da face de desigualdades
 * ja usa nesta borda. Distinto do literal da lib 'relation_not_an_equation' (que nomeia entrada
 * RELACIONAL sem igualdade — desigualdade pura): aqui falta a relacao INTEIRA. A recusa sai na
 * BORDA, antes de gastar chamada de motor (mesma disciplina do [CALL-PREFLIGHT] da sessao).
 * Literal APPEND-ONLY; paridade CMD ≡ forma-exexpressao garantida pelas duas rotas chamarem aqui. */
bool system_has_equation(const std::vector<Expression>& equations) {
  for (const Expression& entry : equations) {
    Relation relation;
    if (relation_from_expression(entry, &relation) && relation == Relation::Equal) {
      return true;
    }
  }
  return false;
}

/* [SER-CROSS-D] diff(taylor(f,x,x0,n), x, ordem): a série é SeriesData, não
 * Expression simples — a derivada termo-a-termo passa por differentiate_series
 * (lib). Detectado no AST (o filho já convertido é só o polinômio+O); variável
 * da série tem que ser a variável da derivada. Retorna true quando roteado
 * (sucesso ou recusa nomeada); false quando o filho não é taylor. */
static bool try_series_diff(const sm_parse_ctx& pc, const sm_node& nd, const Expression& var,
                            long order, Expression* out) {
  if (nd.n_kids < 1u) return false;
  const sm_node& call = pc.nodes[pc.kids[nd.kids_off]];
  if (call.kind != SYM_N_FN) return false;
  const std::string fn_name(pc.src + call.text_off, call.text_len);
  if (fn_name != "taylor") return false;
  if (call.n_kids != 4u) return conv_refuse("taylor_arity");
  std::vector<Expression> parts;
  for (unsigned i = 0; i < call.n_kids; ++i) {
    Expression e;
    if (!convert(pc, pc.kids[call.kids_off + i], &e)) return false;
    parts.push_back(e);
  }
  if (!expr_equal(parts[1], var)) return false;  // série em outra variável: rota genérica
  long n = 0;
  if (!conv_int_arg(parts[3], 1, &n)) return conv_refuse("taylor_order_not_positive_int");
  /* [DIFF/DECLARED] sub-rota taylor: restaura f(x) demotado a header (mesmo
   * conserto do op_taylor) antes de series(); sem isto, diff(taylor(f(x),...))
   * derivava o header f como constante. */
  SeriesData data = series(restore_declared_for_solve(parts[0], std::vector<Expression>{parts[1]}),
                           parts[1], n, parts[2]);
  for (long step = 0; step < order; ++step) {
    data = differentiate_series(data);
    if (data.failure != FailureKind::None || data.expression.is_null()) {
      return conv_refuse("series_differentiate_absent");
    }
  }
  *out = data.expression;
  return true;
}

/* [R6] Handlers de eval_expression_op: um por operação (ou grupo de nomes
 * alias), registrados em kExprOpHandlers abaixo. Ordem preservada da
 * cadeia original de `if (name == …)`; cada handler devolve bool e
 * usa conv_refuse() p/ recusas nomeadas. */
typedef bool (*ExprOpHandler)(const std::string& name, const sm_parse_ctx& pc,
                              const sm_node& nd, const std::vector<Expression>& args,
                              Expression* out);

static bool op_diff(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() < 2u || args.size() > 3u) return conv_refuse("diff_arity");
    if (const auto var_refusal = unbound_variable_refusal(args[1])) return conv_refuse(*var_refusal);
    long order = 1;
    if (args.size() == 3u && !conv_int_arg(args[2], 1, &order)) {
      return conv_refuse("diff_order_not_positive_int");
    }
    if (try_series_diff(pc, nd, args[1], order, out)) {
      return true;
    }
    /* [D-ZERO-BLINDAGEM] arbitragem do dono: derivar SÍMBOLO LIVRE dobraria a zero por
     * presunção silenciosa (d[y,x]=0 — y tratado como constante). Recusa NOMEADA acionável;
     * zero legítimo permanece quando o argumento não é símbolo (constantes/polinômios).
     * MUNDO FORMAL intocado: portas dedicadas (dsolve/solve/eq/intg/expand) seguem consumindo
     * nós Derivative formais — regressão pinada no corpus 196.
     * [DECL-FIRST/declare] refinamento do dono (caso colado): símbolo DECLARADO como função
     * tem resposta honesta que não é nem zero nem ausência — expõe o nó FORMAL
     * derivative(func,{ordem}) (mesma apresentação canônica do expand formal). */
    if (args[0].type() == identity_of(AtomicNodeType::Symbol)) {
      /* [DECL-FIRST/F2] símbolo declarado COM variável registrada segue pela via lib: a
       * derivation é decidida pela hypothesis FunctionOf(sym,var) — medido: declaração em
       * OUTRA variável devolve a verdade matemática da derivada parcial (0), nunca o nó
       * local cego à variável. Sem variável no registro (hosts antigos): nó local legítimo. */
      if (declared_function_name(args[0])) {
        const char* rsn1 = nullptr;
        bool cov1 = false;
        Expression ext1;
        if (declared_hypothesized_diff(args[0], args[1], order, &ext1, &rsn1, &cov1) && cov1) {
          *out = ext1;
          return true;
        }
        if (cov1) {
          if (rsn1 != nullptr) return conv_refuse(rsn1);
          return conv_refuse("differentiate_absent");
        }
        *out = derivative_term(args[0], {order});
        return true;
      }
      return conv_refuse("function_status_undeclared");
    }
    /* [DECL-FIRST/F2] via lib com hypotheses EXPLÍCITAS (Leibniz completa — substitui a
     * construção parcial anterior); construção local segue como fallback apenas para
     * declarações antigas sem variável no registro (compat retroativa). */
    {
      const char* rsn = nullptr;
      bool covered = false;
      Expression ext;
      if (declared_hypothesized_diff(args[0], args[1], order, &ext, &rsn, &covered)) {
        *out = ext;
        return true;
      }
      /* construction local serve SÓ declarações antigas sem variável no registro; quando a
       * declaração TRAZ variável a lib é a autoridade — ausência tipada dela é a resposta
       * (medido: mismatch y=function(t)/d/dx deixa de ser mascarado pelo fallback). */
      if (!covered && formal_differentiation_extend(args[0], order, args[1], &ext)) {
        *out = ext;
        return true;
      }
      if (rsn != nullptr) {
        /* tentativa COM hypotheses já deu ausência tipada: o literal da lib é a causa */
        return conv_refuse(rsn);
      }
      /* caminho SEM declarações envolvidas: cálculo real atual (byte-idêntico ao pré-F2)
       * para ordem 1. [W1] a ordem era DESCARTADA aqui (diff(f,x,2) aninhado virava
       * derivada primeira: simplify(diff(x^2,x,2)-2) publicava -2+2*x). Iterar a
       * fábrica com canal de razão preserva os literais de recusa em cada passo. */
      {
        Expression r = args[0];
        long long step;
        for (step = 0; step < order; step++) {
          FailureDetail r2 = FailureDetail::None;
          Expression next = differentiate_with_reason(r, args[1], Assumptions{}, &r2);
          if (next.is_null()) {
            if (r2 != FailureDetail::None) return conv_refuse(failure_detail_name(r2));
            return conv_refuse("differentiate_absent");
          }
          r = next;
        }
        /* [D-NORM-BASICA] mesma política de D: fold só de coeficientes
         * racionais (1/2*2*x -> x); sem identidades nem coleta de potências. */
        *out = normalize_basic(r);
        return true;
      }
    }
}

static bool op_intg(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    /* MESMA politica do CMD intg: dominio Real declarado por este chamador ([QUAD-PARAM/2a]). */
    IntegrateOptions opts;
    opts.domain = AntiderivativeDomain::Real;
    /* [UIW/G2/E6] RANGES-LISTA como FORMA-EXPRESSÃO da superfície E6 já pública na lib
     * (integrate_iterated; specs/docs/design/api_propostas_calculo.md §2.E6). DOIS formatos
     * fechados, detectados pela FORMA dos argumentos (nada de adivinhação):
     *   R1 — intg(f,[v,lo,hi],...): listas completas de 3 (>=1), convenção WL;
     *   R2 — intg(f,v,[lo,hi],...): pares variável+lista-de-bordas de 2 (>=1 par);
     * forma mista/tamanho errado/slot '@' ⇒ recusa nomeada append-only da borda.
     * Causas tipadas da lib chegam VERBATIM (iter_range_inverted / duplicate_range_variable —
     * integração_refusal_name é o canal único); recusa nomeada ⇒ recusa nomeada AQUI nas duas
     * portas (parity CMD≡expr), incluindo a lista invertida que antes publicava 1/4·x² mudo. */
    /* Gatilho por ENTRADA (qualquer LISTA em args[1] convida ao modo ranges): formas curtas
     * ([x,0]) caem AQUI e recebem o literal de forma malformada — nunca voltam silenciosamente
     * para a rota legacy e saíram com outra causa (<intg_no_closed_form> medido RED). */
    const bool looks_like_ranges =
        args.size() >= 2u &&
        ((is_list(args[1])) ||
         (!is_list(args[1]) && args.size() >= 3u && is_list(args.back())));
    if (looks_like_ranges) {
      std::vector<IteratedRange> ranges;
      const char* shape_refusal = nullptr;
      std::vector<Expression> range_args(args.begin() + 1, args.end()); /* sem o integrando */
      if (!conv_ranges_from_call_args(range_args, &ranges, &shape_refusal)) {
        return conv_refuse(shape_refusal != nullptr ? shape_refusal
                                                    : "intg_range_shape_invalid");
      }
      /* UMA faixa ⇒ integrate_definite (paridade byte-a-byte com a forma legacy plana: mesmos
       * gates de borda simbólica/domínio; integrate_iterated com 1 range NÃO gateia bordas —
       * medido: intg(y,[x,0,x]) publicava x·y formal onde intg(y,x,0,x) recusa
       * <symbolic_bounds_not_rational>). Multifaixas é o território exclusivo da E6. */
      /* [INTG/DECLARED] paridade CMD≡expressão: restaura f(x) demotado a
       * header f pela sessão antes de integrar. */
      std::vector<Expression> range_vars;
      for (const IteratedRange& rr : ranges) range_vars.push_back(rr.variable);
      const Expression body = restore_declared_for_solve(args[0], range_vars);
      /* UMA faixa => definida, varias => iterada: a decisao 1/N mora em
       * integrate_call (biblioteca); aqui so se monta o pedido. */
      IntegrationResult r =
          integrate_call(IntegrateCall{body, {}, ranges, Assumptions(), opts});
      if (!r.resolved()) {
        return conv_refuse(r.refusal != IntegrationRefusal::None
                               ? integration_refusal_name(r.refusal)
                               : "intg_definite_unresolved");
      }
      if (r.refusal == IntegrationRefusal::IterRangeInverted) {
        /* dependência invertida NÃO publica valor: a causa tipada da lib é a resposta
         * (E6 §5.2 pin RED-first exigido exatamente por isto; literal verbatim da lib). */
        return conv_refuse(integration_refusal_name(r.refusal));
      }
      *out = r.value;
      return true;
    }
    if (args.size() == 2u) {
      if (const auto var_refusal = unbound_variable_refusal(args[1])) return conv_refuse(*var_refusal);
      const Expression body = restore_declared_for_solve(args[0], std::vector<Expression>{args[1]});
      IntegrationResult r =
          integrate_call(IntegrateCall{body, args[1], {}, Assumptions(), opts});
      /* Paridade com integrate_one (forma-comando): causa tipada da lib quando classificada;
       * senão o status carrega o veredito (divergent/unresolved — nunca genérico). */
      if (!r.resolved())
        return conv_refuse(r.refusal != IntegrationRefusal::None
                               ? integration_refusal_name(r.refusal)
                               : integration_status_name(r.status));
      *out = r.value;
      return true;
    }
    if (args.size() == 4u) {
      if (const auto var_refusal = unbound_variable_refusal(args[1])) return conv_refuse(*var_refusal);
      IteratedRange range{args[1], args[2], args[3]};
      const Expression body = restore_declared_for_solve(args[0], std::vector<Expression>{args[1]});
      IntegrationResult r = integrate_call(IntegrateCall{body, {}, {range}, Assumptions(), opts});
      if (!r.resolved())
        return conv_refuse(r.refusal != IntegrationRefusal::None
                               ? integration_refusal_name(r.refusal)
                               : integration_status_name(r.status));
      *out = r.value;
      return true;
    }
    return conv_refuse("intg_arity");
}

static bool op_lim(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    /* [DESIG-REPL/b2-audit] paridade CMD≡expressão: 4º slot OPCIONAL de direção lateral
     * (mesma convenção Wolfram -1/+1 e mesmas recusas nomeadas do op_limit). */
    if (args.size() != 3u && args.size() != 4u) return conv_refuse("lim_arity");
    if (const auto var_refusal = unbound_variable_refusal(args[1])) return conv_refuse(*var_refusal);
    Direction direction; /* TwoSided por default: forma histórica intacta */
    if (args.size() == 4u) {
      /* forma-dobra antes da leitura: '-1' chega como AST de sinal (não racional); o
       * dobramento é camada de apresentação (nunca decide nada matemático). */
      const Expression dir_node = simplify(args[3]);
      const std::optional<Rational> dir_rat = dir_node.try_rational();
      if (!dir_rat || !dir_rat->is_integer() || !dir_rat->numerator().fits_long_long()) {
        return conv_refuse("limit_direction_invalid");
      }
      const long dir = dir_rat->numerator().to_long_long();
      if (dir < -1 || dir > 1) {
        return conv_refuse("limit_direction_invalid");
      }
      if (dir < 0) {
        direction.kind = DirectionKind::FromBelow;
      } else if (dir > 0) {
        direction.kind = DirectionKind::FromAbove;
      }
    }
    /* [LIM/DECLARED] paridade CMD≡expressão: restaura f(x) demotado a header
     * f pela sessão (sem isto, lim(f(x),x,0) publicava f, tratando f(x) como
     * constante em x). Excluída a variável do limite. */
    LimitResult r = limit_call(LimitCall{restore_declared_for_solve(args[0], std::vector<Expression>{args[1]}),
                                         args[1], args[2], direction});
    /* Paridade com op_limit: o status tipado (does-not-exist/bounded/unknown) é o nome
     * da ausência — 'limit_unresolved' genérico escondia que lim(1/x,x,0) é provado
     * inexistente, não apenas não-resolvido. */
    if (!r.resolved()) return conv_refuse(limit_status_name(r.status));
    *out = r.value;
    return true;
}

static bool op_taylor(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    /* [TAYLOR-RENAME] taylor(f,x,x0,n): série de Taylor em torno de x0 (lib: series()).
     * A semântica de 'n' é a DA CASA (limite exclusivo do resíduo O((x−x0)^n)). */
    if (args.size() != 4u) return conv_refuse("taylor_arity");
    if (const auto var_refusal = unbound_variable_refusal(args[1])) return conv_refuse(*var_refusal);
    long n = 0;
    if (!conv_int_arg(args[3], 1, &n)) return conv_refuse("taylor_order_not_positive_int");
    /* [TAYLOR/DECLARED] paridade CMD≡expressão: restaura f(x) demotado a
     * header f pela sessão antes de series(). Excluída a variável. */
    SeriesData data = series(restore_declared_for_solve(args[0], std::vector<Expression>{args[1]}),
                             args[1], n, args[2]);
    /* data.expression com resíduo O — ver op_taylor (normal_series descarta o O). */
    Expression poly = data.expression;
    if (poly.is_null()) return conv_refuse("taylor_absent");
    *out = poly;
    return true;
}

static bool op_sum(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    /* [SUM-PROD] forma-expressão ≡ CMD (mesma porta evaluate_sum/evaluate_product):
     * resolvido → forma fechada; preservado → nó Sum/Product (qualifier 'unevaluated'
     * é só da porta CMD; aqui o nó fala por si). Divergência/recusa → ausência nomeada. */
    if (args.size() != 4u) return conv_refuse(name == "sum" ? "sum_arity" : "product_arity");
    if (const auto var_refusal = unbound_variable_refusal(args[1])) return conv_refuse(*var_refusal);
    
      /* [SUM/DECLARED] paridade CMD≡expressão: restaura f(x) demotado a
       * header f pela sessão (sem isto, sum(f(x),x,1,3) publicava 3*f,
       * tratando f(x) como constante no índice). Excluído o índice. */
      const Expression term = restore_declared_for_solve(args[0], std::vector<Expression>{args[1]});
      if (name == "sum") {
        const SumOutcome r = evaluate_sum(term, args[1], args[2], args[3]);
        if (r.resolved() || r.preserved()) { *out = r.value; return true; }
        return conv_refuse("sum_divergent");
      }
      const ProductOutcome r = evaluate_product(term, args[1], args[2], args[3]);
      if (r.resolved() || r.preserved()) { *out = r.value; return true; }
      return conv_refuse("product_not_supported");
    
}

static bool op_conj(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    /* [AUDIT-a11/FACES-CX] conj(z): conjugado de z̄ em Q(i) — inverte o sinal da parte
     * imaginária e distribui sobre soma/produto/potência inteira de operandos redutíveis
     * (CM01–CM05 do contrato da lib). Fora do alcance a lib devolve AUSÊNCIA e a borda a
     * publica como recusa nomeada — jamais z mudo fingindo conjugação (contrato DES-12). */
    if (args.size() != 1u) return conv_refuse("conj_arity");
    const auto c = symmath::complex_conjugate(args[0]);
    if (!c) return conv_refuse("conjugate_out_of_scope");
    *out = *c;
    return true;
}

static bool op_abs_c(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    /* [AUDIT-a11/FACES-CX] abs_c(z) = |z| = sqrt(re²+im²): RACIONAL EXATO quando re²+im² é
     * quadrado perfeito (|3+4i|=5, par 3-4-5 clássico); caso contrário a forma simbólica
     * sqrt(re²+im²) exata (|1+i|=√2) — aproximação nunca promovida a exato em silencio. */
    if (args.size() != 1u) return conv_refuse("abs_c_arity");
    const auto abs_value = symmath::complex_abs(args[0]);
    if (!abs_value) return conv_refuse("complex_abs_out_of_scope");
    const Expression m = *abs_value;
    if (m.is_null()) return conv_refuse("complex_abs_out_of_scope");
    *out = m;
    return true;
}

static bool op_solve(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    /* [SOLVAL] FORMA-EXPRESSÃO de solve: equação única → lista canônica de regras reparseáveis
     * xi==valor ( nó EvEqual). Sistemas multi-equação e publicações ricas (status/condições/
     * multiplicity) seguem pela rota CMD — documentado como borda no progresso da missão. */
    if (args.size() != 2u) return conv_refuse("solve_arity");
    std::vector<Expression> unk;
    if (is_list(args[1])) {
      /* [FIX-UAF] args() devolve TEMPORÁRIO: iterators sobre ele danglingavam antes da cópia
       * (medido: 'eval(solve([..],[x,y]))' SEGFAULTAVA com n=1108 elementos fantasma — o mesmo
       * padrão já registrado no classificador transcendental de op_solve). Cópia nomeada primeiro. */
      const std::vector<Expression> unk_elems = args[1].args();
      unk.assign(unk_elems.begin(), unk_elems.end());
    } else {
      unk.push_back(args[1]);
    }
    if (unk.empty()) return conv_refuse("solve_arity");
    for (const Expression& unknown : unk)
      if (const auto var_refusal = unbound_variable_refusal(unknown)) return conv_refuse(*var_refusal);
    /* Desempacotamento de LISTA de equações MESMO padrão do op_solve (CMD): antes esta rota
     * passava o nó List INTEIRO como um único membro de {eqs} — medição pós-fiação:
     * 'eval(solve([x*y==1,...],[x,y]))' saía <solve_unsupported> enquanto o CMD nomeava
     * <nonlinear_system_out_of_slice>. Paridade comando≡expressão exige a MESMA forma.
     * Cópia nomeada antes dos iterators (lição FIX-UAF abaixo). */
    std::vector<Expression> eqs;
    if (is_list(args[0])) {
      const std::vector<Expression> items = args[0].args();
      eqs.assign(items.begin(), items.end());
    } else {
      eqs.push_back(args[0]);
    }
    /* [SOLVE/DECLARED] paridade CMD≡expressão: restaura f(x) demotado a header
     * f pela sessão antes de qualquer rota (sem isto, x = f * a^(-1)). */
    for (Expression& eq : eqs) eq = restore_declared_for_solve(eq, unk);
    /* [DESIG-REPL/INEQ-FACE] paridade CMD≡expressão: mesma core da face de desigualdades
     * (gap nº6) E MESMAS regras de gate do op_solve: relação pura única → engine; sistema com
     * relações puras → recusa nomeada própria; sistema MIXTO [eq,ineq] → motor histórico. */
    {
      bool saw_pure_relation = false;
      bool saw_equation_or_other = false;
      Expression relation_node;
      for (const Expression& eq : eqs) {
        InequalityConstraint probe;
        if (constraint_from_expression(eq, &probe) && probe.relation != Relation::Equal) {
          saw_pure_relation = true;
          relation_node = eq;
        } else {
          saw_equation_or_other = true;
        }
      }
      if (saw_pure_relation && !saw_equation_or_other) {
        if (eqs.size() != 1u) return conv_refuse("inequality_system_unsupported");
        if (unk.size() != 1u) return conv_refuse("solve_needs_single_variable");
        InequalitySolution solution;
        const char* why = nullptr;
        if (!solve_inequality_core(relation_node, unk[0], &solution, &why)) {
          return conv_refuse(why);
        }
        if (solution.empty_proven) return conv_refuse("solve_no_solutions");
        *out = list(solution.pieces);
        return true;
      }
    }
    /* [AUDIT-REPL/E1] Paridade CMD≡expressao: sem nenhuma EQUACAO no sistema nao ha o que
     * resolver — causa propria em vez do generic <solve_unsupported> (medido RED:
     * 'eval(solve(x,y))' publicava <solve_unsupported>, que diz "motor nao suporta" onde o
     * diagnostico honesto e "faltou a relacao"). */
    if (!system_has_equation(eqs)) return conv_refuse("solve_requires_relation");
    SolutionSet set;
    
      set = solve(eqs, unk, g_active_assumptions ? *g_active_assumptions : Assumptions(), SolveOptions());
    
    const sm_status fs = map_failure(set.failure);
    /* [GROEBNER-REPL] paridade CMD≡expressão: sistemas polinomiais nao-lineares
     * tentam a rota Groebner antes da recusa (mesma core do op_solve). */
    bool groebner_handled = false;
    if (fs != SYM_OP_OK && set.refusal == SolveRefusal::NonlinearSystemOutsideSlice) {
      const char* gb_refusal = nullptr;
      groebner_handled = groebner_solve_system(eqs, unk, &set, &gb_refusal);
      if (!groebner_handled && gb_refusal != nullptr) return conv_refuse(gb_refusal);
    }
    if (fs != SYM_OP_OK && !groebner_handled) {
      /* [SPRINT-0/RECUSAS-CRUAS fiada] paridade CMD≡expressão: causa tipada da lib
       * (SolutionSet.refusal, append-only) vence o palpite local. */
      if (set.refusal != SolveRefusal::None) {
        return conv_refuse(solve_refusal_name(set.refusal));
      }
      return conv_refuse("solve_unsupported");
    }
    if (set.proven_empty() || set.solutions.empty()) {
      /* ausência PROVADA ≠ lista-vazia-muda: recusa nomeada (borda registrada na missão) */
      return conv_refuse("solve_no_solutions");
    }
    /* [GROEBNER-REPL] Multi-incognita: lista de listas de regras (uma lista por
     * solucao). Incognita unica preserva a forma historica: lista plana de regras. */
    std::vector<Expression> rule_lists;
    for (const auto& assignment_set : set.solutions) {
      std::vector<Expression> rules;
      for (const auto& binding : assignment_set) {
        const Expression simplified = simplify(binding.to);
        rules.push_back(cond_equal(binding.from, simplified.is_null() ? binding.to : simplified));
      }
      if (unk.size() == 1u && rules.size() == 1u) {
        rule_lists.push_back(rules.front());
      } else {
        rule_lists.push_back(list(rules));
      }
    }
    *out = list(rule_lists);
    return true;
}

static bool op_dsolve(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    /* [DSOLVE-EXPR] FORMA-EXPRESSÃO de dsolve (paridade CMD≡expressão, como `solve`):
     * a família devolvida é uma Expression (cond_equal nas formas implícitas), para
     * compor com diff/intg/simplify/at e bindings — 'diff(dsolve(D(y,x,2)+y==0,y,x), x)'.
     * Só a forma de EQUAÇÃO (eq, dependente, variável) — as formas por
     * família+parâmetros foram removidas; a classificação automática da
     * equação cobre as classes. A variável é OBRIGATÓRIA aqui porque o nó
     * Derivative não carrega a variável (a rota CMD a extrai do texto do
     * primeiro D(...); em expressão não há texto — adivinhar seria captura).
     * Status/condições caem, como em `solve`; a prova de resíduo da lib
     * continua sendo o portão. */
    if (args.size() < 2u || args.size() > 6u) return conv_refuse("dsolve_arity");
    if (relation_kind_of(args[0]) == RelationKind::Equal && args[0].args().size() == 2u) {
      if (args.size() != 3u) return conv_refuse("dsolve_variable_required");
      if (args[1].type() != identity_of(AtomicNodeType::Symbol)) return conv_refuse("dsolve_dependent_not_symbol");
      if (args[2].type() != identity_of(AtomicNodeType::Symbol)) return conv_refuse("dsolve_variable_not_symbol");
      const std::vector<Expression> sides = args[0].args();
      /* [DSOLVE/DECLARED] mesmo restore da rota CMD: f(x) declarado volta a
       * aplicação (exceto o dependente), para intg(f(x), x) não avaliado. */
      const Expression eq = make_add({deq_restore_declared(sides[0], args[1]),
                                      make_mul({number(-1), deq_restore_declared(sides[1], args[1])})});
      const OdeClassificationResult found = classify_ode_equation(eq, args[1], args[2]);
      if (!found.ok) return conv_refuse(ode_classification_reason_name(found.reason));
      const SymbolicOdeResult result = ode_solve_exact(found.spec);
      if (result.failure != FailureKind::None || result.family.is_null())
        return conv_refuse(failure_kind_name(result.failure));
      *out = result.family;
      return true;
    }
    return conv_refuse("dsolve_requires_relation");
}

static bool op_fix(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    /* [FIX-EXPR] FORMA-EXPRESSÃO de fix (paridade CMD≡expressão, como `dsolve`):
     * a família fixada é uma Expression, para compor com diff/simplify/etc. A
     * aridade/variável é resolvida por fix_resolve_expressions (mesma face do
     * CMD); veredicto não-determinado é recusa nomeada, nunca lista parcial. */
    FixConstantsResult result;
    const char* refusal = nullptr;
    if (!fix_resolve_expressions(args, &result, &refusal))
      return conv_refuse(refusal != nullptr ? refusal : "fix_arity");
    if (result.failure != FailureKind::None || result.verdict != FixConstantsVerdict::Determined ||
        result.solution.is_null())
      return conv_refuse(fix_refusal_literal(result));
    *out = result.solution;
    return true;
}

static bool op_at(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 2u) return conv_refuse("at_arity");
    const char* why = nullptr;
    Expression result;
    if (!eval_at_core(args[0], args[1], &result, &why)) {
      return conv_refuse(why);
    }
    *out = result;
    return true;
}

static bool op_simplify(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    /* qualifier genérico estável: nome exato da porta já vem do canal de erro da sessão */
    if (args.size() != 1u) return conv_refuse("frontier_arity");
    /* Funções declaradas chegam demotadas a cabeçalho; restaurar antes da porta
     * (sem isto, simplify(y(x)^2) devolvia y^2, perdendo a aplicação). */
    const Expression restored = restore_declared_for_solve(args[0], std::vector<Expression>{});
    FrontierReport rep = (name == "simplify")
                             ? simplify_report(restored, g_active_assumptions ? *g_active_assumptions : Assumptions())
                             : (name == "factor") ? factor_report(restored)
                             : (name == "together") ? together_report(restored)
                                                    : cancel_report(restored);
    if (rep.failed()) {
      return conv_refuse(rep.reason != FailureDetail::None ? failure_detail_name(rep.reason) : "frontier_refused");
    }
    if (rep.expression.is_null()) return conv_refuse("frontier_absent");
    *out = rep.expression;
    return true;
}

static bool op_apart(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() < 1u || args.size() > 2u) return conv_refuse("apart_arity");
    FrontierReport rep = args.size() == 2u ? apart_report(args[0], args[1])
                                           : apart_report(args[0]);
    if (rep.failed()) {
      return conv_refuse(rep.reason != FailureDetail::None ? failure_detail_name(rep.reason) : "frontier_refused");
    }
    if (rep.expression.is_null()) return conv_refuse("frontier_absent");
    *out = rep.expression;
    return true;
}

static bool op_expand(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 1u) return conv_refuse("expand_arity");
    /* Funções declaradas (y = function(x)) chegam demotadas a cabeçalho y; sem
     * restaurar, expand(y(x)) devolvia y (perdia a aplicação). */
    Expression r = expand(restore_declared_for_solve(args[0], std::vector<Expression>{}));
    if (r.is_null()) return conv_refuse("expand_absent");
    *out = r;
    return true;
}

static bool op_factor_complex(const std::string& name, const sm_parse_ctx& pc,
                              const sm_node& nd, const std::vector<Expression>& args,
                              Expression* out) {
    (void)name; (void)pc; (void)nd;
    if (args.size() != 1u) return conv_refuse("factor_complex_arity");
    Expression r = factor_call(restore_declared_for_solve(args[0], std::vector<Expression>{}),
                               FactorDomain::Complex);
    if (r.is_null()) return conv_refuse("factor_complex_absent");
    *out = r;
    return true;
}

static bool op_texp(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 1u) return conv_refuse("trig_arity");
    Expression r = (name == "texp")
                       ? trig_expand(restore_declared_for_solve(args[0], std::vector<Expression>{}))
                       : trig_reduce(restore_declared_for_solve(args[0], std::vector<Expression>{}));
    if (r.is_null()) return conv_refuse("trig_transform_absent");
    *out = r;
    return true;
}

static bool op_full_simplify(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 1u) return conv_refuse("frontier_arity");
    const Expression restored = restore_declared_for_solve(args[0], std::vector<Expression>{});
    FrontierReport rep = (name == "full_simplify")
                             ? full_simplify_report(restored, g_active_assumptions ? *g_active_assumptions : Assumptions())
                             : (name == "expand_all") ? expand_all_report(restored)
                                                      : trig_factor_report(restored);
    if (rep.failed()) return conv_refuse(rep.reason != FailureDetail::None ? failure_detail_name(rep.reason) : "frontier_refused");
    if (rep.expression.is_null()) return conv_refuse("frontier_absent");
    *out = rep.expression;
    return true;
}

static bool op_function_expand(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 1u) return conv_refuse("expand_simplify_arity");
    const Expression restored = restore_declared_for_solve(args[0], std::vector<Expression>{});
    Expression r;
    if (name == "function_expand") r = function_expand(restored);
    else if (name == "power_expand") r = power_expand(restored, g_active_assumptions ? *g_active_assumptions : Assumptions{});
    else if (name == "complex_expand") r = complex_expand(restored, g_active_assumptions ? *g_active_assumptions : Assumptions{});
    else if (name == "refine") r = refine(restored, g_active_assumptions ? *g_active_assumptions : Assumptions{});
    else r = piecewise_expand(restored);
    if (r.is_null()) return conv_refuse("expand_simplify_absent");
    *out = r;
    return true;
}

static bool op_reduce(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 2u) return conv_refuse("reduce_arity");
    const auto as_list = [](const Expression& e) {
      return is_list(e) ? e.args() : std::vector<Expression>{e};
    };
    const std::vector<Expression> eqs = as_list(args[0]);
    const std::vector<Expression> unk = as_list(args[1]);
    if (eqs.empty() || unk.empty()) return conv_refuse("reduce_arity");
    if (eqs.size() == 1u) {
      InequalityConstraint probe;
      if (constraint_from_expression(eqs[0], &probe) && probe.relation != Relation::Equal) {
        if (unk.size() != 1u) return conv_refuse("solve_needs_single_variable");
        InequalitySolution solution;
        const char* why = nullptr;
        if (!solve_inequality_core(eqs[0], unk[0], &solution, &why))
          return conv_refuse(why);
        if (solution.empty_proven) return conv_refuse("reduce_empty_set");
        *out = solution.pieces.size() == 1u ? solution.pieces[0]
                                            : logical_or_of(solution.pieces);
        return true;
      }
    }
    if (eqs.size() == 1u && unk.size() == 1u) {
      InequalityConstraint identity;
      if (constraint_from_expression(eqs[0], &identity) && identity.relation == Relation::Equal &&
          identity.lhs && identity.rhs && equivalent(*identity.lhs, *identity.rhs)) {
        *out = cond_and({cond_greater(unk[0], negative_infinity()),
                         cond_less(unk[0], positive_infinity())});
        return true;
      }
    }
    
      /* Conjuncao de desigualdades atômicas na MESMA variavel: mesma rota
       * do CMD (reduce_inequality_system), que intersecta as solucoes. */
      if (eqs.size() >= 2u && unk.size() == 1u) {
        bool all_inequalities = true;
        for (const Expression& eq : eqs) {
          InequalityConstraint probe;
          if (!constraint_from_expression(eq, &probe) || probe.relation == Relation::Equal) {
            all_inequalities = false;
            break;
          }
        }
        if (all_inequalities) {
          const InequalityReductionResult sys = reduce_inequality_system(eqs, unk[0]);
          if (sys.failure != FailureKind::None) {
            return conv_refuse(sys.reason != FailureDetail::None
                                   ? failure_detail_name(sys.reason)
                                   : "inequality_solve_refused");
          }
          if (sys.empty_proven) return conv_refuse("reduce_empty_set");
          *out = sys.pieces.size() == 1u ? sys.pieces[0] : logical_or_of(sys.pieces);
          return true;
        }
      }
      const ReductionResult reduced = reduce_equations(eqs, unk, Assumptions(), SolveOptions());
      if (!reduced.resolved()) return conv_refuse("reduce_statement_absent");
      *out = reduced.statement;
      return true;
    
}

/* [APPROX-UNC] approx(valor, eps) aninhado: devolve o no Approximate com a
 * incerteza registrada (Numeric{v, eps}). Aritmetica sobre ele dobra via
 * fold_numeric_subtrees -> numv_eval (folha usa o erro armazenado, com piso
 * de ulp em machine_with_error). */
static bool op_approx_expr(const std::string& name, const sm_parse_ctx& pc,
                           const sm_node& nd, const std::vector<Expression>& args,
                           Expression* out) {
  if (args.size() != 2u) return conv_refuse("approx_arity");
  const Expression v_node = simplify(args[0]);
  const Expression e_node = simplify(args[1]);
  const auto v_rat = v_node.try_rational();
  const auto e_rat = e_node.try_rational();
  if (!v_rat || !e_rat) return conv_refuse("approx_args_not_numeric");
  if (!v_rat->numerator().fits_long_long() || !v_rat->denominator().fits_long_long() ||
      !e_rat->numerator().fits_long_long() || !e_rat->denominator().fits_long_long()) {
    return conv_refuse("approx_args_not_numeric");
  }
  const double v = static_cast<double>(v_rat->numerator().to_long_long()) /
                   static_cast<double>(v_rat->denominator().to_long_long());
  const double e = static_cast<double>(e_rat->numerator().to_long_long()) /
                   static_cast<double>(e_rat->denominator().to_long_long());
  if (!std::isfinite(v) || !(e > 0.0) || !std::isfinite(e)) return conv_refuse("approx_args_not_numeric");
  *out = approximate(v, e);
  return true;
}

static bool op_numv(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    /* espelho fiel do op_numeric: só publica o que o motor AVALIOU numericamente; a ausência
     * mantém as causas tipadas já medidas (transcendentais x não-digitizável). O flag de
     * apresentação [aproximado] não viaja dentro de expressão — os dígitos '~' vivem no próprio
     * valor formatado pela ilha Numeric. [NUMV-DISTRIB] compostas com π/e fecham agora pela rota
     * recursiva estrutural DENTRO da expressão ('1+numv(pi)' dobra para 1+~π).
     * [SPEC-A4/LN-ALIAS] 'numeric' é alias LONGO append-only desta MESMA porta (numv canônico). */
    if (args.size() != 1u && args.size() != 2u) return conv_refuse("numv_arity");
    /* [DESIG-REPL/b1-audit] paridade CMD≡expressão: 2º slot OPCIONAL de dígitos
     * solicitados (mesma validação/rotulagem do op_numeric). */
    long long requested_digits = static_cast<long long>(machine_precision().decimal_digits);
    /* [SPEC-A4/§5-alt-2] o setting da sessão vale quando não há dígitos explícitos na chamada
     * (a ROTULAGEM fonte:session|explicita vive no laudo da rota CMD — expression-truth não
     * carrega conditions; paridade de VALOR mantida entre as duas portas). */
    if (g_precision_setting_digits > 0) {
      requested_digits = g_precision_setting_digits;
    }
    if (args.size() == 2u) {
      /* dobra-first pela MESMA disciplina do slot de direção do lim (presentation-fold) */
      const Expression digits_node = simplify(args[1]);
      const std::optional<Rational> digits_rat = digits_node.try_rational();
      if (!digits_rat || !digits_rat->is_integer() ||
          !digits_rat->numerator().fits_long_long() ||
          digits_rat->numerator().to_long_long() < 1) {
        return conv_refuse("numv_digits_invalid");
      }
      requested_digits = digits_rat->numerator().to_long_long();
    }
    /* Pedido acima da precisão da máquina para π/e BRUTOS: rota pela
     * digitização da lib com os dígitos solicitados (paridade CMD≡expressão);
     * a efetiva é limitada pela máquina e, aqui, o valor ~ carrega o rótulo. */
    if (requested_digits > static_cast<long long>(machine_working_digits()) &&
        (is_constant_named(args[0], "pi") || is_constant_named(args[0], "e"))) {
      const TranscendentDigits dig = transcendental_digits(args[0], requested_digits);
      if (dig.available) {
        *out = approximate(dig.value);
        return true;
      }
    }
    Expression val = n_evaluate(args[0]);
    if (!val.is_null() && is_approximate(val)) {
      *out = val;
      return true;
    }
    const NumvEvaluated rec =
        numv_eval(args[0], requested_digits);
    /* [NUMV-TUDO] numv é para tudo avaliável (decisão do dono): inclusive o puro-exato
     * (999 -> ~999, 1/2 -> ~0.5) — publica-se a trilha double de qualquer rec disponível. */
    if (rec.available && (rec.is_complex || rec.value.to_double().has_value())) {
      *out = rec.is_complex
                 ? complex_number(approximate(rec.complex_re),
                                  approximate(rec.complex_im))
                 : approximate(rec.value.to_double().value_or(0.0));
      return true;
    }
    if (!rec.available &&
        (rec.refusal == NumvRefusal::SymbolNotBound ||
         rec.refusal == NumvRefusal::DivisionByZero ||
         rec.refusal == NumvRefusal::DenominatorNearZero ||
         rec.refusal == NumvRefusal::ExponentBeyondCap ||
         rec.refusal == NumvRefusal::BindingCycle ||
         rec.refusal == NumvRefusal::MagnitudeOutsideDouble ||
         rec.refusal == NumvRefusal::NonIntegerExponent)) {
      return conv_refuse(numv_refusal_name(rec.refusal));
    }
    if (val.is_null()) return conv_refuse("numeric_absent");
    if (rec.refusal == NumvRefusal::FunctionOutsideRoute && carries_symbolic_constant(val)) {
      return conv_refuse("transcendent_not_digitized");   /* resíduo real (item d do dono) */
    }
    return conv_refuse("numeric_not_digitizable");
}

static bool op_substitute(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    /* substituição escalar da face pública (structural.hpp); simultaneidade multi-par é da lib
     * (initializer_list/vector<Replacement>) — aqui a forma canônica de 3 argumentos. */
    if (args.size() != 3u) return conv_refuse("substitute_arity");
    Expression r = substitute(args[0], args[1], args[2]);
    if (r.is_null()) return conv_refuse("substitute_absent");
    *out = r;
    return true;
}

static bool op_roots(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 2u) return conv_refuse("roots_arity");
    if (const auto var_refusal = unbound_variable_refusal(args[1])) return conv_refuse(*var_refusal);
    /* [ROOTS/DECLARED] restaura f(x) demotado a header f antes de
     * n_roots. Excluída a variável. */
    RootsResult r = n_roots(restore_declared_for_solve(args[0], std::vector<Expression>{args[1]}), args[1]);
    const sm_status fs = map_failure(r.failure);
    if (fs != SYM_OP_OK) return conv_refuse(failure_kind_name(r.failure));
    if (r.roots.empty()) return conv_refuse("roots_no_witness");
    std::vector<Expression> items;
    for (std::size_t k = 0; k < r.roots.size(); k++) {
      const unsigned long mult =
          k < r.multiplicities.size() ? r.multiplicities[k] : 1ul;
      for (unsigned long m = 0; m < (mult > 0ul ? mult : 1ul); m++) {
        items.push_back(complex_point_expr(r.roots[k]));
      }
    }
    *out = list(items);
    return true;
}

static bool op_find_root(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    /* bordas PRECISAM ser racionais (mesma prova da bisseção da casa: mudança de sinal +
     * continuidade ⇒ cota rigorosa); borda simbólica cai em recusa nomeada idêntica ao CMD. */
    if (args.size() != 4u) return conv_refuse("find_root_arity");
    if (const auto var_refusal = unbound_variable_refusal(args[1])) return conv_refuse(*var_refusal);
    const auto lo = expand(args[2]).try_rational();
    const auto hi = expand(args[3]).try_rational();
    if (!lo.has_value() || !hi.has_value()) {
      return conv_refuse("find_root_borders_not_rational");
    }
    /* [FIND_ROOT/DECLARED] restaura f(x) demotado a header f antes de
     * find_root_bracketed. Excluída a variável. */
    FindRootResult r = find_root_bracketed(restore_declared_for_solve(args[0], std::vector<Expression>{args[1]}),
                                          args[1], *lo, *hi);
    const sm_status fs = map_failure(r.failure);
    if (fs != SYM_OP_OK)
      return conv_refuse(r.reason != FailureDetail::None ? failure_detail_name(r.reason) : failure_kind_name(r.failure));
    if (r.point.empty()) return conv_refuse("find_root_no_witness");
    *out = complex_point_expr(r.point[0]);
    return true;
}

static bool op_n_sum(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() < 4u || args.size() > 5u) return conv_refuse((name == "n_sum") ? "n_sum_arity"
                                                                                    : "n_product_arity");
    /* Dobra puramente numerica dos limites/passo (mesma disciplina do
     * op_n_series: '1/2' chega como Pow(2,-1), nao Rational). */
    const Expression first = fold_if_pure_numeric(args[2]);
    const Expression last = fold_if_pure_numeric(args[3]);
    const bool has_step = args.size() == 5u;
    Expression step = has_step ? fold_if_pure_numeric(args[4]) : number(1);
    if (const auto var_refusal = unbound_variable_refusal(args[1])) return conv_refuse(*var_refusal);
    /* [NSUM/DECLARED] paridade CMD≡expressão: restaura f(x) demotado a
     * header f pela sessão (sem isto, a amostragem via o header como símbolo
     * livre). Excluído o índice. */
    const Expression term = restore_declared_for_solve(args[0], std::vector<Expression>{args[1]});
    /* Sem passo explicito, limite nao-inteiro (simbolico, fracionario ou
     * infinito) delega a rota simbolica sum/product — mesma delegacao do
     * op_n_series; passo explicito segue pela ilha numerica. */
    if (!has_step) {
      auto bound_is_integer = [](const Expression& b) {
        const auto r = b.try_rational();
        return r && r->is_integer();
      };
      if (!bound_is_integer(first) || !bound_is_integer(last)) {
        if (name == "n_product") {
          const ProductOutcome r = evaluate_product(term, args[1], first, last);
          if (r.resolved() || r.preserved()) { *out = r.value; return true; }
          return conv_refuse("product_not_supported");
        }
        const SumOutcome r = evaluate_sum(term, args[1], first, last);
        if (r.resolved() || r.preserved()) { *out = r.value; return true; }
        return conv_refuse("sum_divergent");
      }
    }
    NSumResult r = (name == "n_product")
                       ? n_product(term, args[1], first, last, step)
                       : n_sum(term, args[1], first, last, step);
    const sm_status fs = map_failure(r.failure);
    if (fs != SYM_OP_OK) return conv_refuse(failure_kind_name(r.failure));
    if (!r.value.trustworthy()) {
      /* ausência tipada do método (Zero mágico do default jamais publicado — DEC-07/F10) */
      return conv_refuse(numeric_status_name(r.status));
    }
    *out = approx_to_expr(r.value);
    return true;
}

static bool op_n_integrate(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    /* [UIW/G3] MULTIDIMENSÃO como forma-expressão: intg ranges-lista R1 ([v,lo,hi], ≥1 —
     * SEM o formato de pares R2 aqui: a porta numérica só declara listas completas na lib,
     * convenção WL NIntegrate). Fubini adaptativo-aninhado é da lib; a borda publica valor±cota
     * rotulado e as recusas tipadas. Forma malformada ⇒ literal append-only da borda.
     * [UIW/G3/BORDAS] dobras numéricas nas BORDAS (precedente UI-R1/FOLD): '-1'/'0-1' chegam
     * como AST não-reduzida (mul(-1,1)/add) e a porta numérica exige racional canônico — a lib
     * INTEGRA [-1,1] corretamente (medido em probe), então a redução é apresentação, não decisão;
     * fold_if_pure_numeric só dobra sem símbolo livre (bordas dependentes pi/x intactas). */
    /* Gatilho por ENTRADA espelhado do intg: QUALQUER lista em args[1] abre o modo ranges —
     * paridade CMD≡expr para formas curtas ([x,0] → shape_invalid nas duas rotas; medido RED:
     * a rota expr caía em <n_integrate_arity> enquanto o CMD nomeava a forma). */
    if (args.size() >= 2u && is_list(args[1])) {
      std::vector<IteratedRange> ranges;
      for (std::size_t k = 1u; k < args.size(); k++) {
        if (!is_list(args[k]) || args[k].args().size() != 3u) {
          return conv_refuse("n_integrate_range_shape_invalid");
        }
        const std::vector<Expression> items = args[k].args(); /* cópia nomeada: lição FIX-UAF */
        if (const auto var_refusal = unbound_variable_refusal(items[0])) return conv_refuse(*var_refusal);
        ranges.push_back(
            IteratedRange{items[0], fold_if_pure_numeric(items[1]), fold_if_pure_numeric(items[2])});
      }
      /* [N_INTEGRATE/DECLARED] paridade CMD≡expressão: restaura f(x)
       * demotado a header f antes da quadratura. Excluídas as variáveis
       * das faixas. */
      std::vector<Expression> range_vars;
      for (const IteratedRange& rr : ranges) range_vars.push_back(rr.variable);
      NIntegrationResult r;
      
        r = n_integrate(restore_declared_for_solve(args[0], range_vars), ranges);
      
      const sm_status fs = map_failure(r.failure);
      if (fs != SYM_OP_OK) return conv_refuse(failure_kind_name(r.failure));
      if (!r.value.trustworthy()) return conv_refuse(numeric_status_name(r.status));
      *out = approx_to_expr(r.value);
      return true;
    }
    if (args.size() != 4u) return conv_refuse("n_integrate_arity");
    if (const auto var_refusal = unbound_variable_refusal(args[1])) return conv_refuse(*var_refusal);
    /* [N_INTEGRATE/DECLARED] restaura f(x) demotado a header f antes da
     * quadratura. Excluída a variável. */
    NIntegrationResult r = n_integrate(restore_declared_for_solve(args[0], std::vector<Expression>{args[1]}),
                                       {IteratedRange{args[1], fold_if_pure_numeric(args[2]),
                                                      fold_if_pure_numeric(args[3])}});
    const sm_status fs = map_failure(r.failure);
    if (fs != SYM_OP_OK) return conv_refuse(failure_kind_name(r.failure));
    if (!r.value.trustworthy()) return conv_refuse(numeric_status_name(r.status));
    *out = approx_to_expr(r.value);
    return true;
}

static bool op_optimize(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    /* SÓ o valor viaja na forma-expressão (otimalidade não se prova por amostragem: o contrato
     * da ilha jamais devolve Rigorous). minimo_em/escopo/avisos seguem na rota CMD nomeados. */
    if (args.size() != 2u) return conv_refuse("optimize_arity");
    if (const auto var_refusal = unbound_variable_refusal(args[1])) return conv_refuse(*var_refusal);
    /* [OPTIMIZE/DECLARED] restaura f(x) demotado a header f antes de
     * n_minimize. Excluída a variável. */
    OptimizationResult r = n_minimize(restore_declared_for_solve(args[0], std::vector<Expression>{args[1]}),
                                     {args[1]});
    const sm_status fs = map_failure(r.failure);
    if (fs != SYM_OP_OK) return conv_refuse(failure_kind_name(r.failure));
    if (!r.value.trustworthy()) return conv_refuse(numeric_status_name(r.status));
    *out = approx_to_expr(r.value);
    return true;
}

static bool op_cross(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 2u) return conv_refuse("cross_arity");
    for (std::size_t k = 0; k < 2u; k++) {
      if (!is_list(args[k]) || args[k].args().size() != 3u) {
        return conv_refuse("cross_requires_list3");
      }
    }
    /* UM temporário por vetor: args() devolve vector POR VALOR — dois chamados separados
     * dariam iteradores de origens distintas (o primeiro pin RED mediu exatamente esse trap). */
    const std::vector<Expression> u_items = args[0].args();
    const std::vector<Expression> v_items = args[1].args();
    const Vector u(u_items.begin(), u_items.end());
    const Vector v(v_items.begin(), v_items.end());
    const symmath::Vector result = symmath::value_of(cross(u, v));
    *out = list(std::vector<Expression>(result.begin(), result.end()));
    return true;
}

static bool op_norm_sq(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 1u) return conv_refuse("norm_arity");
    if (!is_list(args[0]) || args[0].args().empty()) return conv_refuse("vector_required");
    const std::vector<Expression> items = args[0].args();
    const Vector vec(items.begin(), items.end());
    *out = (name == "norm_sq") ? symmath::value_of(norm_sq(vec)) : symmath::value_of(norm(vec));
    return true;
}

static bool op_angle_cos(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 2u) return conv_refuse("angle_cos_arity");
    for (std::size_t k = 0; k < 2u; k++) {
      if (!is_list(args[k]) || args[k].args().empty()) return conv_refuse("vector_required");
    }
    if (args[0].args().size() != args[1].args().size()) {
      return conv_refuse("angle_cos_dim_mismatch");
    }
    const std::vector<Expression> u_items = args[0].args();
    const std::vector<Expression> v_items = args[1].args();
    const Vector u(u_items.begin(), u_items.end());
    const Vector v(v_items.begin(), v_items.end());
    const AngleCosResult r = symmath::angle_cos(u, v);
    if (r.failure != FailureKind::None) {
      return conv_refuse(r.reason != FailureDetail::None ? failure_detail_name(r.reason) : failure_kind_name(r.failure));
    }
    *out = r.cos_theta;
    return true;
}

static bool op_project_onto(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 2u) return conv_refuse("project_onto_arity");
    for (std::size_t k = 0; k < 2u; k++) {
      if (!is_list(args[k]) || args[k].args().empty()) return conv_refuse("vector_required");
    }
    if (args[0].args().size() != args[1].args().size()) {
      return conv_refuse("project_onto_dim_mismatch");
    }
    const std::vector<Expression> v_items = args[0].args();
    const std::vector<Expression> axis_items = args[1].args();
    const Vector v(v_items.begin(), v_items.end());
    const Vector axis(axis_items.begin(), axis_items.end());
    const ProjectionResult r = symmath::project_onto(v, axis);
    if (r.failure != FailureKind::None) {
      return conv_refuse(r.reason != FailureDetail::None ? failure_detail_name(r.reason) : failure_kind_name(r.failure));
    }
    if (!r.conditions.is_null()) {
      /* pivô não-decidido: a condição vive na API da lib; publicar valor aqui seria palpite mudo */
      return conv_refuse("project_onto_pivot_unverified");
    }
    *out = list(std::vector<Expression>(r.value.begin(), r.value.end()));
    return true;
}

static bool op_vadd(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 2u) return conv_refuse(name == "vadd" ? "vadd_arity" : "vsub_arity");
    for (std::size_t k = 0; k < 2u; k++) {
      if (!is_list(args[k]) || args[k].args().empty())
        return conv_refuse(name == "vadd" ? "vadd_requires_lists" : "vsub_requires_lists");
    }
    if (args[0].args().size() != args[1].args().size()) {
      return conv_refuse(name == "vadd" ? "vadd_dim_mismatch" : "vsub_dim_mismatch");
    }
    const std::vector<Expression> a_items = args[0].args();
    const std::vector<Expression> b_items = args[1].args();
    const Vector a(a_items.begin(), a_items.end());
    const Vector b(b_items.begin(), b_items.end());
    const Vector r = (name == "vadd") ? symmath::value_of(vector_add(a, b)) : symmath::value_of(vector_sub(a, b));
    *out = list(std::vector<Expression>(r.begin(), r.end()));
    return true;
}

static bool op_det(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 1u) return conv_refuse("det_arity");
    const char* why = nullptr;
    Matrix m;
    if (!conv_matrix_arg(args[0], &m, &why)) return conv_refuse(why);
    /* require_square da lib TRAPA em forma não-quadrada — a fronteira publica causa tipada antes
     * (medido: det([[1,2],[3]]) sem guard caía em <expression_op_trap> genérico). */
    if (m.rows() != m.cols())
      return conv_refuse("det_requires_square");
    const DetResult r = symmath::determinant(m);
    if (r.failure != FailureKind::None)
      return conv_refuse(failure_kind_name(r.failure));
    *out = r.value;
    return true;
}

static bool op_inverse(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 1u) return conv_refuse("inverse_arity");
    const char* why = nullptr;
    Matrix m;
    if (!conv_matrix_arg(args[0], &m, &why)) return conv_refuse(why);
    if (m.rows() != m.cols())
      return conv_refuse("inverse_requires_square"); /* idem: guard de forma ANTES do trap da lib */
    const InverseResult r = symmath::inverse(m);
    if (r.failure != FailureKind::None)
      return conv_refuse(failure_kind_name(r.failure));
    if (r.status == MatrixStatus::Singular)
      return conv_refuse("matrix_singular_proved"); /* prova de singularidade é PROVA: jamais publica a entrada */
    if (r.status != MatrixStatus::Invertible)
      return conv_refuse("inverse_conditions_unverified"); /* pivô simbólico não-decidido: precedente
                                                            * project_onto_pivot_unverified — valor condicional mudo não sai */
    if (!r.conditions.is_null())
      return conv_refuse("inverse_conditions_unverified");
    *out = matrix_as_nested_list(r.value);
    return true;
}

static bool op_matmul(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 2u) return conv_refuse("matmul_arity");
    const char* why_l = nullptr;
    const char* why_r = nullptr;
    Matrix left;
    Matrix right;
    if (!conv_matrix_arg(args[0], &left, &why_l)) return conv_refuse(why_l);
    if (!conv_matrix_arg(args[1], &right, &why_r)) return conv_refuse(why_r);
    if (left.cols() != right.rows())
      return conv_refuse("matmul_dim_mismatch"); /* dimensão incompatível é VALIDADA aqui: matmul da lib
                                                  * exige cols==rows e a borda publica causa tipada antes */
    *out = matrix_as_nested_list(symmath::value_of(matmul(left, right)));
    return true;
}

static bool op_dot(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 2u) return conv_refuse("dot_arity");
    /* [UI-R1/dot-MxV parity WL] Dot[{{r1,..},{..}},{v}] = linha·vetor (GT Wolfram medido:
     * Dot[{{1,2},{2,2}},{1,4}] = {9,10}); espelho vetor×matriz também fechado. Uma entrada
     * ANINHADA (matriz declarada, convenção UI-FACEMAT) + uma plana (vetor) ⇒ produto misto.
     * Ambas-aninhadas segue para matmul (recusa nomeada abaixo mantém o literal histórico); as
     * dimensões são validadas AQUI (política cross/norm) antes da leitura das linhas. */
    const auto nested_side = [&args](std::size_t side) {
      return !args[side].args().empty() && is_list(args[side].args()[0]);
    };
    const bool left_is_matrix = is_list(args[0]) && nested_side(0);
    const bool right_is_matrix = is_list(args[1]) && nested_side(1);
    if (left_is_matrix != right_is_matrix) { /* exatamente um lado matriz: produto MxV/VxM */
      const std::size_t matrix_side = left_is_matrix ? 0u : 1u;
      Matrix m;
      const char* why = nullptr;
      if (!conv_matrix_arg(args[matrix_side], &m, &why)) return conv_refuse(why);
      /* vetor simples do outro lado: elementos ESCALARES (mesma letra de dot_element_not_scalar) */
      const std::vector<Expression> v_items = args[1u - matrix_side].args();
      for (const Expression& el : v_items) {
        if (is_list(el)) return conv_refuse("dot_element_not_scalar");
      }
      const Vector v(v_items.begin(), v_items.end());
      const std::vector<Vector>& rows = m.rows_data(); /* UM acesso por chamada: rows_data devolve
                                                       * const-ref estável (sem temporário a iterar) */
      if (matrix_side == 0u) {
        if (static_cast<std::size_t>(m.cols()) != v.size()) return conv_refuse("dot_dim_mismatch");
        std::vector<Expression> comps;
        for (const Vector& row_vec : rows) {
          comps.push_back(fold_if_pure_numeric(symmath::value_of(dot(row_vec, v)))); /* linha·v */
        }
        *out = list(comps);
        return true;
      }
      if (static_cast<std::size_t>(m.rows()) != v.size()) return conv_refuse("dot_dim_mismatch");
      std::vector<Expression> comps;
      for (std::size_t col = 0; col < static_cast<std::size_t>(m.cols()); ++col) {
        Vector column;
        column.reserve(rows.size());
        for (const Vector& row_vec : rows) column.push_back(row_vec[col]);
        comps.push_back(fold_if_pure_numeric(symmath::value_of(dot(v, column)))); /* v·coluna */
      }
      *out = list(comps);
      return true;
    }
    for (std::size_t k = 0; k < 2u; k++) {
      if (!is_list(args[k]) || args[k].args().empty())
        return conv_refuse("vector_required"); /* mesma letra de cross/norm */
    }
    if (args[0].args().size() != args[1].args().size())
      return conv_refuse("dot_dim_mismatch");
    for (std::size_t k = 0; k < 2u; k++) { /* vetor é PLANO: elemento que é lista denuncia erro de digitação
                                            * (matriz passada onde vetor se espera) com causa nomeada; ambas-
                                            * aninhadas pedem matmul — registrado na gramática como alternativa */
      for (const Expression& el : args[k].args()) {
        if (is_list(el)) return conv_refuse("dot_element_not_scalar");
      }
    }
    const std::vector<Expression> u_items = args[0].args();
    const std::vector<Expression> v_items = args[1].args();
    const Vector u(u_items.begin(), u_items.end());
    const Vector v(v_items.begin(), v_items.end());
    /* [UI-R1/FOLD BUG-DAS-02] composição pública + DOBRAMENTO quando puramente numérica:
     * dot([1,2],[3,4]) fecha 11 (RED medido: '1 * 3 + 2 * 4'); simbólicos intactos. */
    *out = fold_if_pure_numeric(symmath::value_of(dot(u, v)));
    return true;
}

static bool op_transpose(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 1u) return conv_refuse("transpose_arity");
    const char* why = nullptr;
    Matrix m;
    if (!conv_matrix_arg(args[0], &m, &why)) return conv_refuse(why);
    *out = matrix_as_nested_list(m.transpose());
    return true;
}

static bool op_rank(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 1u) return conv_refuse("rank_arity");
    const char* why = nullptr;
    Matrix m;
    if (!conv_matrix_arg(args[0], &m, &why)) return conv_refuse(why);
    const RowReduceResult reduced = symmath::row_reduce(m);
    if (reduced.failed())
      return conv_refuse(reduced.failure == FailureKind::NotSupported ? "rank_not_decidable"
                                                                      : failure_kind_name(reduced.failure));
    if (!reduced.conditions.is_null())
      return conv_refuse("rank_conditions_unverified"); /* posto condicional (ex.: x != 3/2):
                                                        * valor condicional mudo não sai */
    *out = number(static_cast<long long>(reduced.pivot_columns.size()));
    return true;
}

static bool op_permanent(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 1u) return conv_refuse("permanent_arity");
    const char* why = nullptr;
    Matrix m;
    if (!conv_matrix_arg(args[0], &m, &why)) return conv_refuse(why);
    if (m.rows() != m.cols()) return conv_refuse("permanent_requires_square");
    const auto r = symmath::permanent(m);
    if (!ok(r)) return conv_refuse(failure_kind_name(error_of(r).kind));
    *out = value_of(r);
    return true;
}

static bool op_adjugate(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 1u) return conv_refuse("adjugate_arity");
    const char* why = nullptr;
    Matrix m;
    if (!conv_matrix_arg(args[0], &m, &why)) return conv_refuse(why);
    if (m.rows() != m.cols()) return conv_refuse("adjugate_requires_square");
    const auto r = symmath::adjugate(m);
    if (!ok(r)) return conv_refuse(failure_kind_name(error_of(r).kind));
    *out = matrix_as_nested_list(value_of(r));
    return true;
}

static bool op_minor(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 3u) return conv_refuse("minor_arity");
    const char* why = nullptr;
    Matrix m;
    if (!conv_matrix_arg(args[0], &m, &why)) return conv_refuse(why);
    const auto row = fold_if_pure_numeric(args[1]).try_rational();
    const auto col = fold_if_pure_numeric(args[2]).try_rational();
    if (!row || !col || !row->is_integer() || !col->is_integer() ||
        !row->numerator().fits_long_long() || !col->numerator().fits_long_long())
      return conv_refuse("minor_index_not_integer");
    if (name == "minor") {
      const auto r = symmath::minor(m, row->numerator().to_long_long(), col->numerator().to_long_long());
      if (!ok(r)) return conv_refuse(failure_kind_name(error_of(r).kind));
      *out = matrix_as_nested_list(value_of(r));
      return true;
    }
    const auto r = symmath::cofactor(m, row->numerator().to_long_long(), col->numerator().to_long_long());
    if (!ok(r)) return conv_refuse(failure_kind_name(error_of(r).kind));
    *out = value_of(r);
    return true;
}

static bool op_nullspace(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 1u) return conv_refuse("subspace_arity");
    const char* why = nullptr;
    Matrix m;
    if (!conv_matrix_arg(args[0], &m, &why)) return conv_refuse(why);
    const auto r = name == "nullspace"    ? symmath::nullspace(m)
                : name == "columnspace" ? symmath::columnspace(m)
                                        : symmath::rowspace(m);
    if (!ok(r)) return conv_refuse(failure_kind_name(error_of(r).kind));
    std::vector<Expression> rows;
    for (const Vector& vec : value_of(r))
      rows.push_back(list(std::vector<Expression>(vec.begin(), vec.end())));
    *out = list(rows);
    return true;
}

static bool op_parity(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 2u) return conv_refuse("parity_arity");
    const ParityReport rep = symmath::parity(args[0], args[1]);
    if (rep.kind != Parity::Even && rep.kind != Parity::Odd) {
      /* nem Even/Odd PROVADOS: o átomo publicado é 'unknown' (Neither fica reservado na lib);
       * falha estruturada, se houver, vira recusa com motivo nomeado. */
      if (rep.failure != FailureKind::None) {
        return conv_refuse(rep.reason != FailureDetail::None ? failure_detail_name(rep.reason) : failure_kind_name(rep.failure));
      }
      *out = symbol(parity_name(rep.kind));
      return true;
    }
    *out = symbol(parity_name(rep.kind));
    return true;
}

static bool op_classify_continuity_at(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 3u) return conv_refuse("classify_continuity_at_arity");
    /* [CONTINUITY/DECLARED] restaura f(x) demotado a header f antes de
     * classify_continuity_at (que usa limites): sem isto, f(x) demotado era
     * declarado contínuo como constante. Excluída a variável. */
    const ContinuityReport rep =
        classify_continuity_at(restore_declared_for_solve(args[0], std::vector<Expression>{args[1]}),
                               args[1], args[2]);
    if (rep.failure != FailureKind::None) {
      return conv_refuse(rep.reason != FailureDetail::None ? failure_detail_name(rep.reason) : failure_kind_name(rep.failure));
    }
    *out = symbol(continuity_class_name(rep.kind));
    return true;
}

static bool op_analyze_rational(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 2u) return conv_refuse("analyze_rational_arity");
    const RationalShapeReport rep = symmath::analyze_rational(args[0], args[1]);
    if (!rep.resolved()) return conv_refuse(rational_shape_verdict_name(rep.verdict));
    std::vector<Expression> components;
    for (const Hole& hole : rep.holes)
      components.push_back(list({symbol("hole"), list({hole.location, hole.height})}));
    for (const RationalSingularity& pole : rep.poles) {
      std::vector<Expression> entry{symbol("pole"), pole.location,
                                    number(static_cast<long long>(pole.multiplicity))};
      if (!pole.side_above.is_null()) entry.push_back(pole.side_above);
      if (!pole.side_below.is_null()) entry.push_back(pole.side_below);
      components.push_back(list(entry));
    }
    switch (rep.horizontal_case) {
      case HorizontalAsymptoteCase::ZeroLine:
      case HorizontalAsymptoteCase::NonzeroConstant:
        components.push_back(list({symbol("horizontal_asymptote"), rep.horizontal_asymptote}));
        break;
      case HorizontalAsymptoteCase::NoneByDegree:
        components.push_back(list({symbol("no_horizontal_asymptote")}));
        break;
      case HorizontalAsymptoteCase::SlantReplaces:
        components.push_back(list({symbol("slant_asymptote"), rep.slant_asymptote}));
        break;
      case HorizontalAsymptoteCase::Unmeasured:
        break;   // recusa já tratada acima; nada a publicar
    }
    if (!rep.crossings.empty())
      components.push_back(list({symbol("crosses_asymptote"), list(rep.crossings)}));
    if (rep.real_root_completeness == RealRootCompleteness::IrrationalRealRootsExist ||
        rep.real_root_completeness == RealRootCompleteness::ResidualOutOfScanScope)
      components.push_back(list({symbol("real_roots_note"),
                                 symbol(real_root_completeness_name(rep.real_root_completeness))}));
    *out = list(components);
    return true;
}

static bool op_recurrence(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() < 2u || args.size() > 3u) return conv_refuse("recurrence_arity");
    if (!is_list(args[0]) || args[0].args().empty()) return conv_refuse("recurrence_requires_coeff_list");
    if (!is_list(args[1])) return conv_refuse("recurrence_requires_initial_list");
    RecurrenceSpec spec;
    const std::vector<Expression> coeffs = args[0].args();
    for (const Expression& coeff : coeffs) {
      const auto rat = expand(coeff).try_rational();
      if (!rat) return conv_refuse("recurrence_coefficient_not_exact");
      spec.coefficients.push_back(*rat);
    }
    const std::vector<Expression> initials = args[1].args();
    // Contagem != ordem NÃO é pré-checada aqui: o literal canônico da lib
    // (initial_count_mismatch) precisa fluir pelo canal de recusa único.
    spec.initial_values = initials;
    if (args.size() == 3u) {
      if (!is_list(args[2]) || args[2].args().size() != 2u)
        return conv_refuse("recurrence_forcing_requires_pair");
      const std::vector<Expression> pair = args[2].args();
      const auto c = expand(pair[0]).try_rational();
      const auto s = expand(pair[1]).try_rational();
      if (!c || !s) return conv_refuse("recurrence_forcing_not_exact");
      spec.forcing = ForcingTerm{*c, *s};
    }
    const RecurrenceSolutionResult res = solve_linear_recurrence(spec);
    if (res.verdict == RecurrenceVerdict::Solved && !res.closed_form.is_null()) {
      *out = res.closed_form;
      return true;
    }
    if (res.verdict == RecurrenceVerdict::CharacteristicRootsIncomplete && res.period.has_value()) {
      *out = list({symbol("periodic"), number(*res.period)});
      return true;
    }
    return conv_refuse(recurrence_verdict_name(res.verdict));
}

static bool op_eigenvalues(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 1u) return conv_refuse(name == "eigenvalues" ? "eigenvalues_arity" : "eigenvectors_arity");
    const char* why = nullptr;
    Matrix m;
    if (!conv_matrix_arg(args[0], &m, &why)) return conv_refuse(why);
    if (m.rows() != m.cols()) return conv_refuse("eigen_requires_square");
    const EigenResult r = symmath::eigensystem(m);
    if (r.failed()) return conv_refuse(failure_kind_name(r.failure));
    std::vector<Expression> out_items;
    if (name == "eigenvalues") {
      for (const Eigenpair& p : r.pairs)
        for (long long k = 0; k < p.algebraic_multiplicity; ++k) out_items.push_back(fold_if_pure_numeric(p.value));
    } else {
      for (const Eigenpair& p : r.pairs) {
        if (p.eigenspace_basis.empty()) return conv_refuse("eigenspace_basis_unproven");
        for (const Vector& v : p.eigenspace_basis) {
          out_items.push_back(list(std::vector<Expression>(v.begin(), v.end())));
        }
      }
    }
    *out = list(std::move(out_items));
    return true;
}

static bool op_charpoly(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 2u) return conv_refuse("charpoly_arity");
    const char* why = nullptr;
    Matrix m;
    if (!conv_matrix_arg(args[0], &m, &why)) return conv_refuse(why);
    if (m.rows() != m.cols()) return conv_refuse("charpoly_requires_square");
    if (args[1].type() != identity_of(AtomicNodeType::Symbol)) return conv_refuse("charpoly_variable_not_symbol");
    const auto r = symmath::characteristic_polynomial(m, args[1]);
    if (!ok(r)) return conv_refuse(failure_kind_name(error_of(r).kind));
    *out = value_of(r);
    return true;
}

static bool op_lp_minimize(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    const bool maximize = name == "lp_maximize";
    if (args.size() != 4u) return conv_refuse(maximize ? "lp_maximize_arity" : "lp_minimize_arity");
    if (!is_list(args[0]) || args[0].args().empty()) return conv_refuse("lp_cost_requires_list");
    const char* why = nullptr;
    Matrix cons;
    if (!conv_matrix_arg(args[1], &cons, &why)) return conv_refuse(why);
    if (!is_list(args[2]) || args[2].args().empty()) return conv_refuse("lp_rhs_requires_list");
    if (!is_list(args[3]) || args[3].args().size() != cons.rows())
      return conv_refuse("lp_senses_dim_mismatch");
    LinearProgram lp;
    for (const Expression& c : args[0].args())
      lp.cost.push_back(maximize ? mul({number(-1), c}) : c);
    lp.constraints = cons;
    const std::vector<Expression> rhs_items = args[2].args(); /* UM acesso: args() devolve
                                                             * por valor — begin()/end() de
                                                             * temporários distintos é UB */
    lp.rhs = Vector(rhs_items.begin(), rhs_items.end());
    for (const Expression& sense : args[3].args()) {
      const std::string s = is_symbol(sense) ? std::string(identifier_text(sense.symbol_identity())) : std::string();
      if (s == "at_least") lp.senses.push_back(ConstraintSense::AtLeast);
      else if (s == "equal") lp.senses.push_back(ConstraintSense::Equal);
      else if (s == "at_most") lp.senses.push_back(ConstraintSense::AtMost);
      else return conv_refuse("lp_sense_unknown");
    }
    if (static_cast<std::size_t>(lp.cost.size()) != cons.cols()) return conv_refuse("lp_cost_dim_mismatch");
    if (static_cast<std::size_t>(lp.rhs.size()) != cons.rows()) return conv_refuse("lp_rhs_dim_mismatch");
    const LpResult r = symmath::linear_programming(lp);
    if (r.failed()) return conv_refuse(failure_kind_name(r.failure));
    if (r.status != LpStatus::Optimal) return conv_refuse(lp_status_name(r.status));
    std::vector<Expression> out_items;
    out_items.push_back(list(std::vector<Expression>(r.solution.begin(), r.solution.end())));
    out_items.push_back(maximize ? mul({number(-1), r.objective}) : r.objective);
    *out = list(std::move(out_items));
    return true;
}

static bool op_gcd(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    /* gcd é associativo: gcd(a,b,c) = gcd(gcd(a,b),c) — dobra variádica sobre
     * a face binária (inteiros via igcd; polinômios via polynomial_gcd). */
    if (args.size() < 2u) return conv_refuse("gcd_arity");
    Expression acc = args[0];
    for (std::size_t k = 1; k < args.size(); ++k) {
      const auto a = acc.try_rational();
      const auto b = args[k].try_rational();
      if (a && b && a->is_integer() && b->is_integer()) {
        acc = number(igcd(a->numerator(), b->numerator()));
        continue;
      }
      const Expression g = symmath::polynomial_gcd(acc, args[k]);
      if (g.is_null()) return conv_refuse("gcd_absent");
      acc = g;
    }
    *out = acc;
    return true;
}

static bool op_lcm(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    /* lcm só de inteiros (como o caminho de inteiros de gcd): lcm(a,b) =
     * |a·b| / gcd(a,b), dobrado associativamente. Racionais/polinômios: recusa nomeada. */
    if (args.size() < 2u) return conv_refuse("lcm_arity");
    long long acc = 0;
    bool first = true;
    for (const Expression& arg : args) {
      const auto r = arg.try_rational();
      if (!r || !r->is_integer()) return conv_refuse("lcm_integer_only");
      const long long v = r->numerator().to_long_long();
      if (first) { acc = v < 0 ? -v : v; first = false; continue; }
      const long long g = igcd(Integer{acc}, Integer{v}).to_long_long();
      if (g == 0) return conv_refuse("lcm_zero");
      const long long av = v < 0 ? -v : v;
      if (acc / g > LLONG_MAX / av) return conv_refuse("lcm_overflow");
      acc = acc / g * av;
    }
    *out = number(acc);
    return true;
}

static bool op_numerator(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 1u) return conv_refuse(name == "numerator" ? "numerator_arity" : "denominator_arity");
    const Expression v = name == "numerator" ? symmath::numerator(args[0]) : symmath::denominator(args[0]);
    if (v.is_null()) return conv_refuse("fraction_part_absent");
    *out = v;
    return true;
}

/* Grau RACIONAL generalizado (além do polinômio da lib): soma = max dos termos;
 * produto = soma; quociente P/R = deg(P) - deg(R); potência base^r (r racional)
 * = r * deg(base) — sqrt(P) = deg(P)/2. Funções transcendentes (exp, sin, log...)
 * e expoentes simbólicos recusam: sem grau finito bem-definido. nullopt = sem grau. */
std::optional<Rational> rational_degree(const Expression& e, const Expression& var) {
  const auto rat_add = [](const Rational& a, const Rational& b) {
    return Rational{a.numerator() * b.denominator() + b.numerator() * a.denominator(),
                    a.denominator() * b.denominator()};
  };
  const auto rat_mul = [](const Rational& a, const Rational& b) {
    return Rational{a.numerator() * b.numerator(), a.denominator() * b.denominator()};
  };
  if (e.is_null()) return std::nullopt;
  if (const auto rat = e.try_rational()) return Rational{0};
  if (e.type() == identity_of(AtomicNodeType::Symbol))
    return expr_equal(e, var) ? std::optional<Rational>{Rational{1}} : std::optional<Rational>{Rational{0}};
  if (e.type() == identity_of(AtomicNodeType::Constant)) return Rational{0};
  if (e.type() == identity_of(AlgebraicNodeType::Add)) {
    std::optional<Rational> best;
    for (const Expression& term : e.args()) {
      const auto d = rational_degree(term, var);
      if (!d) return std::nullopt;
      if (!best || *d > *best) best = d;
    }
    return best;
  }
  if (e.type() == identity_of(AlgebraicNodeType::Mul)) {
    Rational total{0};
    for (const Expression& factor : e.args()) {
      const auto d = rational_degree(factor, var);
      if (!d) return std::nullopt;
      total = rat_add(total, *d);
    }
    return total;
  }
  if (e.type() == identity_of(AlgebraicNodeType::Pow) && e.args().size() == 2u) {
    /* Expoente '1/2' chega como mul(1, 2^(-1)): dobra para racional antes de ler. */
    const auto exponent = expand(e.args()[1]).try_rational();
    if (!exponent) return std::nullopt;
    const auto base_degree = rational_degree(e.args()[0], var);
    if (!base_degree) return std::nullopt;
    return rat_mul(*exponent, *base_degree);
  }
  return std::nullopt;
}

static bool op_degree(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 2u) return conv_refuse("degree_arity");
    if (args[1].type() != identity_of(AtomicNodeType::Symbol)) return conv_refuse("degree_variable_not_symbol");
    const DegreeResult r = symmath::degree(args[0], args[1]);
    if (r.is_polynomial) {
      if (r.is_zero) return conv_refuse("degree_zero_polynomial");
      *out = number(r.degree);
      return true;
    }
    /* Não-polynomial: grau racional generalizado (P+Q -> max, P/R -> deg(P)-deg(R),
     * sqrt(P) -> deg(P)/2). Polinômio zero continua recusa nomeada. */
    if (const auto d = rational_degree(args[0], args[1])) {
      *out = rational(d->numerator().to_long_long(), d->denominator().to_long_long());
      return true;
    }
    return conv_refuse("degree_not_polynomial");
}

static bool op_coefficient(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() < 2u || args.size() > 3u) return conv_refuse("coefficient_arity");
    if (args[1].type() != identity_of(AtomicNodeType::Symbol)) return conv_refuse("coefficient_variable_not_symbol");
    if (args.size() == 3u) {
      const auto n = fold_if_pure_numeric(args[2]).try_rational();
      if (!n || !n->is_integer() || !n->numerator().fits_long_long()) return conv_refuse("coefficient_power_not_integer");
      const auto c = symmath::coefficient(args[0], args[1], n->numerator().to_long_long());
      if (!c) return conv_refuse("coefficient_absent");
      *out = *c;
    } else {
      const auto c = symmath::coefficient(args[0], args[1]);
      if (!c) return conv_refuse("coefficient_absent");
      *out = *c;
    }
    return true;
}

static bool op_collect(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 2u) return conv_refuse("collect_arity");
    if (args[1].type() != identity_of(AtomicNodeType::Symbol)) return conv_refuse("collect_variable_not_symbol");
    *out = symmath::collect(args[0], args[1]);
    return true;
}

static bool op_part(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 2u) return conv_refuse("part_arity");
    const auto idx = args[1].try_rational();
    if (!idx || !idx->is_integer() || !idx->numerator().fits_long_long()) return conv_refuse("part_index_not_integer");
    const long long n = idx->numerator().to_long_long();
    if (n < 1) return conv_refuse("part_index_out_of_range");
    const auto r = symmath::part(args[0], position(n));
    if (!ok(r)) return conv_refuse(failure_kind_name(error_of(r).kind));
    *out = value_of(r);
    return true;
}

static bool op_min_max(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    /* min/max: variádico (min(a, b, ...)) ou sobre lista (min([a, b, ...])).
     * Só valores numéricos (racional ou ~double); devolve o elemento original
     * do extremo (primeira ocorrência em empate). */
    std::vector<Expression> elems;
    if (args.size() == 1u) {
      if (!is_list(args[0])) return conv_refuse("min_requires_list_or_scalars");
      elems = args[0].args();
    } else if (args.size() >= 2u) {
      elems = args;
    } else {
      return conv_refuse("min_arity");
    }
    if (elems.empty()) return conv_refuse("min_empty_list");
    auto numeric_double = [](const Expression& e) -> std::optional<double> {
      /* Dobra subárvores numéricas fechadas antes de ler o valor: '1/2' chega
       * como mul(1, 2^-1) (operator/ não dobra); sem o fold, try_rational falha. */
      const Expression folded = fold_numeric_subtrees(e);
      if (const auto r = folded.try_rational()) return NumericValue(*r).to_double();
      if (const auto p = folded.try_numeric_payload()) return p;
      return std::nullopt;
    };
    std::size_t best = 0u;
    std::optional<double> best_value;
    for (std::size_t i = 0; i < elems.size(); ++i) {
      const auto d = numeric_double(elems[i]);
      if (!d) return conv_refuse("min_non_numeric");
      if (!best_value || (name == "min" ? *d < *best_value : *d > *best_value)) {
        best = i;
        best_value = d;
      }
    }
    *out = elems[best];
    return true;
}

static bool op_argmin_argmax(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    /* argmin/argmax: índice 1-based do elemento extremo (lista ou variádico).
     * Só valores numéricos; primeira ocorrência em empate. */
    std::vector<Expression> elems;
    if (args.size() == 1u) {
      if (!is_list(args[0])) return conv_refuse("argmin_requires_list_or_scalars");
      elems = args[0].args();
    } else if (args.size() >= 2u) {
      elems = args;
    } else {
      return conv_refuse("argmin_arity");
    }
    if (elems.empty()) return conv_refuse("argmin_empty_list");
    auto numeric_double = [](const Expression& e) -> std::optional<double> {
      /* Dobra subárvores numéricas fechadas antes de ler o valor: '1/2' chega
       * como mul(1, 2^-1) (operator/ não dobra); sem o fold, try_rational falha. */
      const Expression folded = fold_numeric_subtrees(e);
      if (const auto r = folded.try_rational()) return NumericValue(*r).to_double();
      if (const auto p = folded.try_numeric_payload()) return p;
      return std::nullopt;
    };
    std::size_t best = 0u;
    std::optional<double> best_value;
    for (std::size_t i = 0; i < elems.size(); ++i) {
      const auto d = numeric_double(elems[i]);
      if (!d) return conv_refuse("argmin_non_numeric");
      if (!best_value || (name == "argmin" ? *d < *best_value : *d > *best_value)) {
        best = i;
        best_value = d;
      }
    }
    *out = number(static_cast<long long>(best + 1u));
    return true;
}

/* map(f, lista[, extra]) como EXPRESSÃO: mesma semântica do comando SYM_OP_MAP
 * (FnKind -> nó estrutural; expressão-op unária/binária -> avalia por elemento),
 * mas sobre args já convertidos — permite aninhar em atribuições e em outros
 * ops (ex.: xs = map(part, p, 2)). */
static bool op_map_expr(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
  if (args.size() != 2u && args.size() != 3u) return conv_refuse("map_arity");
  if (!is_symbol(args[0])) return conv_refuse("map_head_not_symbol");
  const std::string head(identifier_text(args[0].symbol_identity()));
  if (!is_list(args[1])) return conv_refuse("map_requires_list");
  const FnKind kind = fn_kind_of(head);
  if (kind != FnKind::None) {
    /* FnKind de 1 argumento (a maioria); os de 2+ (Binomial, Beta, Bessel,
     * Hypergeometric2F1, ...) recusam — map aplica um argumento por elemento. */
    if (kind == FnKind::Binomial || kind == FnKind::PolyGamma || kind == FnKind::Beta ||
        kind == FnKind::ZetaDeriv || kind == FnKind::BesselJ || kind == FnKind::BesselY ||
        kind == FnKind::Hypergeometric2F1)
      return conv_refuse("fn_arity_invalid");
    std::vector<Expression> results;
    for (const Expression& e : args[1].args()) results.push_back(make_fn(kind, {e}));
    *out = list(std::move(results));
    return true;
  }
  std::vector<Expression> results;
  for (const Expression& e : args[1].args()) {
    Expression r;
    const bool ok = args.size() == 3u ? eval_binary_expr_op(head, e, args[2], &r)
                                      : eval_unary_expr_op(head, e, &r);
    if (!ok) return conv_refuse("map_head_not_in_catalog");
    results.push_back(std::move(r));
  }
  *out = list(std::move(results));
  return true;
}

/* Comparações numéricas na forma função: lt/le/gt/ge(a, b) -> boolean_literal.
 * Só valores numéricos (dobrados via fold_numeric_subtrees); símbolos recusam
 * nomeado — nunca palpite sobre ordem de não-numéricos. */
static bool op_compare(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
  if (args.size() != 2u) return conv_refuse("lt_arity");
  auto numeric_double = [](const Expression& e) -> std::optional<double> {
    const Expression folded = fold_numeric_subtrees(e);
    if (const auto r = folded.try_rational()) return NumericValue(*r).to_double();
    if (const auto p = folded.try_numeric_payload()) return p;
    return std::nullopt;
  };
  const auto a = numeric_double(args[0]);
  const auto b = numeric_double(args[1]);
  if (!a || !b) return conv_refuse("lt_non_numeric");
  const bool result = name == "lt" ? *a < *b : name == "le" ? *a <= *b
                            : name == "gt" ? *a > *b : *a >= *b;
  *out = boolean_literal(result);
  return true;
}

/* select(mask, lista): os elementos de `lista` onde a máscara é verdadeira.
 * Máscara e lista listas de mesmo comprimento; cada elemento da máscara deve
 * ser um nó booleano (lt/le/gt/ge produzem boolean_literal). */
static bool op_select(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
  if (args.size() != 2u) return conv_refuse("select_arity");
  if (!is_list(args[0]) || !is_list(args[1])) return conv_refuse("select_requires_lists");
  const auto& mask = args[0].args();
  const auto& items = args[1].args();
  if (mask.size() != items.size()) return conv_refuse("select_length_mismatch");
  std::vector<Expression> kept;
  for (std::size_t i = 0; i < items.size(); ++i) {
    if (!is_boolean(mask[i])) return conv_refuse("select_mask_not_boolean");
    if (bool_value_of(mask[i])) kept.push_back(items[i]);
  }
  *out = list(std::move(kept));
  return true;
}

static bool op_first_last(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 1u) return conv_refuse("first_arity");
    if (!is_list(args[0]) || args[0].args().empty()) return conv_refuse("first_requires_nonempty_list");
    const auto& elems = args[0].args();
    *out = name == "first" ? elems.front() : elems.back();
    return true;
}

static bool op_groebner(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 2u) return conv_refuse("groebner_arity");
    if (!is_list(args[0]) || args[0].args().empty()) return conv_refuse("groebner_equations_required");
    if (!is_list(args[1]) || args[1].args().empty()) return conv_refuse("groebner_variables_required");
    std::vector<Expression> equations;
    for (const Expression& eq : args[0].args()) {
      const bool is_eq = relation_kind_of(eq) == RelationKind::Equal;
      // REVIEW(unhandled)[LIKELY]: groebner([x>0], [x]) wraps the inequality as cond_equal(relation, 0) instead of refusing it; expected a named refusal for non-equation members.
      equations.push_back(is_eq ? eq : cond_equal(eq, number(0))); /* forma
                                                                             * cond_equal exigida
                                                                             * pela lib: equação
                                                                             * nua vira == 0 */
    }
    SolutionSet set;
    const char* gb_refusal = nullptr;
    if (!groebner_solve_system(equations, args[1].args(), &set, &gb_refusal))
      return conv_refuse(gb_refusal != nullptr ? gb_refusal : "groebner_absent");
    std::vector<Expression> solutions_out;
    for (const std::vector<Replacement>& solution : set.solutions) {
      std::vector<Expression> rules;
      for (const Replacement& rep : solution) rules.push_back(cond_equal(rep.from, rep.to));
      solutions_out.push_back(list(std::move(rules)));
    }
    *out = list(std::move(solutions_out));
    return true;
}

static bool op_find_maximum(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 2u) return conv_refuse("find_maximum_arity");
    if (const auto var_refusal = unbound_variable_refusal(args[1])) return conv_refuse(*var_refusal);
    OptimizationResult r = find_maximum(args[0], {StartPoint{args[1], number(1)}});
    const sm_status fs = map_failure(r.failure);
    if (fs != SYM_OP_OK) return conv_refuse(failure_kind_name(r.failure));
    if (!r.value.trustworthy()) return conv_refuse(numeric_status_name(r.status));
    *out = approx_to_expr(r.value);
    return true;
}

static bool op_roots_system(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 2u) return conv_refuse("roots_system_arity");
    if (!is_list(args[0]) || args[0].args().empty()) return conv_refuse("roots_system_polynomials_required");
    if (!is_list(args[1]) || args[1].args().empty()) return conv_refuse("roots_system_variables_required");
    if (args[0].args().size() == 1u) {
      /* sistema de UMA coordenada: n_roots_system delega ao univariado e
       * devolve raízes em .roots (contrato documentado) — publicar a lista */
      RootsResult single = n_roots(args[0].args().front(), args[1].args().front(),
                                   ClosedFormPolicy::RootObjects);
      std::vector<Expression> roots_out;
      for (const ComplexApproximation& root : single.roots) roots_out.push_back(complex_point_expr(root));
      if (roots_out.empty()) return conv_refuse(numeric_status_name(single.status));
      *out = list(std::move(roots_out));
      return true;
    }
    RootsResult r = n_roots_system(args[0].args(), args[1].args());
    if (r.points.empty()) return conv_refuse(numeric_status_name(r.status));
    std::vector<Expression> points_out;
    for (const auto& point : r.points) {
      std::vector<Expression> coords;
      for (const ComplexApproximation& c : point) coords.push_back(complex_point_expr(c));
      points_out.push_back(list(std::move(coords)));
    }
    *out = list(std::move(points_out));
    return true;
}

/* Executa um OdeSystem já montado e publica a trajetória como list de pares
 * [x_i, y_i, ...] — uma coluna por incógnita DECLARADA (as primas de segunda
 * ordem, quando há, são estados internos e não viram coluna).
 * APENAS NUMÉRICO (RK): os valores de y são amostras de máquina digitizadas
 * em Rational pelo motor (origin MachineApproximation) — publicá-los como
 * fração exata seria promoção silenciosa. Cada valor vira ~double; só o nó x
 * (grade racional por construção) permanece exato. */
static bool run_ndsolve_system(const OdeSystem& system, const OdeRange& range,
                               const OdeOptions& options, std::size_t base_count,
                               Expression* out) {
  OdeSolution sol = n_ode_solve(system, range, options);
  if (!sol.converged() || sol.branches.empty()) return conv_refuse(numeric_status_name(sol.status));
  const Interpolant& interp = sol.branches.front();
  std::vector<Expression> pairs_out;
  /* values é por COMPONENTE (values[c][i] = valor da componente c no nó i), não por nó. */
  for (std::size_t i = 0; i < interp.nodes.size(); ++i) {
    std::vector<Expression> row{rational(interp.nodes[i].numerator(), interp.nodes[i].denominator())};
    for (std::size_t c = 0; c < base_count && c < interp.values.size(); ++c) {
      if (i >= interp.values[c].size()) continue;
      const auto d = NumericValue(interp.values[c][i].value).to_double();
      if (!d) return conv_refuse("ndsolve_value_outside_double");
      row.push_back(approximate(*d));
    }
    if (row.size() > 1u) pairs_out.push_back(list(std::move(row)));
  }
  if (pairs_out.empty()) return conv_refuse("ndsolve_no_nodes");
  *out = list(std::move(pairs_out));
  return true;
}

static bool op_ndsolve(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    /* Forma range (Mathematica/SymPy-like): a lista de EQUAÇÕES contém a EDO e as
     * condições iniciais; o RANGE contém APENAS a variável, os limites e, opcionalmente,
     * o número de subintervalos — nunca valores de y:
     *   ndsolve([derivative(y,[1]) == f, y(a) == y0], y, [x, a, b])
     *   ndsolve([derivative(y,[2]) == f, y(a) == y0, derivative(y,[1]) == v0], y, [x, a, b, steps])
     * `y(a) == y0` carrega o ponto explicitamente (y(2) == 1.5 é tão válido quanto
     * y(0) == 1): `a` deve ser um dos limites do range e a integração parte dele,
     * caminhando para o outro limite. `derivative(y,[1]) == v0` compartilha a âncora
     * da condição `y(a)` da mesma incógnita. EDO de segunda ordem é DESSUGARADA para o
     * sistema de primeira ordem [y, y'] — o motor só conhece sistemas de primeira ordem. Saída:
     * list de pares [x_i, y_i] (uma coluna por incógnita declarada). Forma legada
     * plana: ndsolve(f, y, x, a, b, y0) e ndsolve([f1, f2], [y, z], x, a, b, [y0, z0]). */
    auto derivative_order = [](const Expression& e, Expression* fn_out) -> long long {
      if (!is_derivative(e) || e.args().size() != 2u || !is_list(e.args()[1]) ||
          e.args()[1].args().size() != 1u)
        return -1;
      const auto ord = e.args()[1].args()[0].try_rational();
      if (!ord || !ord->is_integer() || !ord->numerator().fits_long_long()) return -1;
      if (fn_out) *fn_out = e.args()[0];
      return ord->numerator().to_long_long();
    };
    Expression variable, start, end, legacy_init;
    std::optional<long long> steps;
    const bool range_form =
        args.size() == 3u && is_list(args[2]) && (args[2].args().size() == 3u || args[2].args().size() == 4u);
    if (range_form) {
      const auto range = args[2].args();
      variable = range[0]; start = range[1]; end = range[2];
      if (range.size() == 4u) {
        const auto steps_rat = expand(range[3]).try_rational();
        if (!steps_rat || !steps_rat->is_integer() || !steps_rat->numerator().fits_long_long() ||
            steps_rat->numerator().to_long_long() <= 0)
          return conv_refuse("ndsolve_steps_not_positive_int");
        steps = steps_rat->numerator().to_long_long();
      }
    } else if (args.size() == 6u) {
      variable = args[2]; start = args[3]; end = args[4]; legacy_init = args[5];
    } else {
      return conv_refuse("ndsolve_arity");
    }
    if (variable.type() != identity_of(AtomicNodeType::Symbol)) return conv_refuse("ndsolve_variable_not_symbol");
    const auto start_rat = start.try_rational();
    const auto end_rat = end.try_rational();
    /* Range ASCENDENTE por contrato: [x, lo, hi]. A direção da integração é
     * decidida pela condição inicial (em lo -> para frente, em hi -> para trás),
     * nunca pela ordem dos limites; range trocado é recusa nomeada. */
    if (range_form && start_rat && end_rat && *end_rat < *start_rat)
      return conv_refuse("ndsolve_range_descending");
    OdeRange range{start, end};
    if (start_rat && end_rat && *end_rat < *start_rat) range = OdeRange{end, start};
    OdeOptions options;
    options.requested_steps = steps;

    if (!range_form) {
      /* Legado plano: lados direitos puros + valores iniciais. */
      const std::vector<Expression> unknowns = is_list(args[1]) ? args[1].args() : std::vector<Expression>{args[1]};
      const std::vector<Expression> rhs_list = is_list(args[0]) ? args[0].args() : std::vector<Expression>{args[0]};
      const std::vector<Expression> inits = is_list(legacy_init) ? legacy_init.args() : std::vector<Expression>{legacy_init};
      if (unknowns.empty() || rhs_list.size() != unknowns.size() || inits.size() != unknowns.size())
        return conv_refuse("ndsolve_system_dim_mismatch");
      for (const Expression& u : unknowns)
        if (u.type() != identity_of(AtomicNodeType::Symbol)) return conv_refuse("ndsolve_unknown_not_symbol");
      OdeSystem system;
      system.unknowns = unknowns;
      system.variable = variable;
      std::vector<Replacement> replacements;
      for (const Expression& u : unknowns)
        replacements.push_back(Replacement{u, custom_function(u.symbol_identity(), {variable})});
      for (std::size_t i = 0; i < rhs_list.size(); ++i) {
        const Expression translated = substitute(rhs_list[i], replacements);
        system.equations.push_back(cond_equal(derivative_term(unknowns[i], {1}), translated));
      }
      for (std::size_t i = 0; i < unknowns.size(); ++i)
        system.conditions.push_back(cond_equal(custom_function(unknowns[i].symbol_identity(), {start}), inits[i]));
      return run_ndsolve_system(system, range, options, unknowns.size(), out);
    }

    /* Forma range: classifica cada equação como EDO ou condição inicial. */
    if (!is_list(args[0]) || args[0].args().empty()) return conv_refuse("ndsolve_equations_required");
    const std::vector<Expression> equations = args[0].args();
    const std::vector<Expression> unknowns = is_list(args[1]) ? args[1].args() : std::vector<Expression>{args[1]};
    if (unknowns.empty()) return conv_refuse("ndsolve_unknowns_required");
    for (const Expression& u : unknowns)
      if (u.type() != identity_of(AtomicNodeType::Symbol)) return conv_refuse("ndsolve_unknown_not_symbol");
    auto find_unknown = [&](const Expression& e) -> std::size_t {
      for (std::size_t i = 0; i < unknowns.size(); ++i)
        if (unknowns[i] == e) return i;
      return unknowns.size();
    };
    /* Classifica cada equação como EDO ou condição inicial. A distinção entre
     * `derivative(y,[1]) == f` (EDO) e `derivative(y,[1]) == v` (condição) é
     * estrutural: quando a incógnita tem equação de ordem 2, a de ordem 1 é a
     * condição da prima; sem ordem 2, a única equação de ordem 1 é a EDO. */
    std::vector<std::optional<Expression>> ode_rhs(unknowns.size());
    std::vector<int> ode_order(unknowns.size(), 0);   // 1 ou 2 por incógnita
    /* Condições explícitas: `y(a) == v` (ponto racional) e `derivative(y,[1]) == v`
     * (compartilha a âncora da condição `y(a)` da mesma incógnita). */
    struct PointCondition { std::size_t unknown_idx; Rational anchor; Expression value; };
    struct DerivCondition { std::size_t unknown_idx; Expression value; };
    std::vector<PointCondition> point_conditions;
    std::vector<DerivCondition> deriv_conditions;
    std::vector<std::tuple<std::size_t, long long, Expression>> deriv_eqs;  // (índice, ordem, RHS)
    for (const Expression& eq : equations) {
      const std::vector<Expression> eq_args = eq.args();
      if (relation_kind_of(eq) != RelationKind::Equal || eq_args.size() != 2u)
        return conv_refuse("ndsolve_equation_not_equation");
      const Expression& lhs = eq_args[0];
      if (is_custom_function(lhs)) {
        /* y(a) == v: o ponto é explícito (y(0) virou custom_function pelo modo
         * bare_function_call de ndsolve); âncora deve ser um dos limites do range. */
        if (lhs.args().size() != 1u) return conv_refuse("ndsolve_condition_anchor_invalid");
        const auto anchor = lhs.args()[0].try_rational();
        if (!anchor) return conv_refuse("ndsolve_condition_anchor_invalid");
        std::size_t idx = unknowns.size();
        for (std::size_t i = 0; i < unknowns.size(); ++i)
          if (unknowns[i].symbol_identity() == custom_function_name(lhs)) idx = i;
        if (idx >= unknowns.size()) return conv_refuse("ndsolve_condition_unknown_not_declared");
        point_conditions.push_back({idx, *anchor, eq_args[1]});
        continue;
      }
      if (is_symbol(lhs)) return conv_refuse("ndsolve_condition_requires_point");
      Expression fn;
      const long long ord = derivative_order(lhs, &fn);
      if (ord < 0) return conv_refuse("ndsolve_equation_lhs_unsupported");
      const std::size_t idx = find_unknown(fn);
      if (idx >= unknowns.size()) return conv_refuse("ndsolve_equation_unknown_not_declared");
      if (ord == 0) return conv_refuse("ndsolve_condition_requires_point");
      if (ord == 1 || ord == 2) { deriv_eqs.emplace_back(idx, ord, eq_args[1]); continue; }
      return conv_refuse("ndsolve_equation_order_unsupported");
    }
    /* Ordem 2 primeiro: a ordem 1 só é condição da prima depois que a EDO de
     * ordem 2 da incógnita foi registrada — a ordem das equações na lista é irrelevante. */
    for (int pass = 0; pass < 2; ++pass) {
      for (const auto& [idx, ord, rhs] : deriv_eqs) {
        if ((pass == 0) != (ord == 2)) continue;
        if (ord == 2) {
          if (ode_order[idx] != 0) return conv_refuse("ndsolve_equation_duplicated");
          ode_order[idx] = 2; ode_rhs[idx] = rhs;
        } else if (ode_order[idx] == 2) {
          /* Ordem 2 já declarada: esta ordem 1 é a condição da prima y'. */
          deriv_conditions.push_back({idx, rhs});
        } else if (ode_order[idx] == 0) {
          ode_order[idx] = 1; ode_rhs[idx] = rhs;
        } else {
          return conv_refuse("ndsolve_equation_duplicated");
        }
      }
    }
    for (std::size_t i = 0; i < unknowns.size(); ++i)
      if (ode_order[i] == 0) return conv_refuse("ndsolve_equation_missing");
    /* Dessugara segunda ordem: cada incógnita de ordem 2 ganha a prima y'. */
    std::vector<Expression> primes(unknowns.size());
    for (std::size_t i = 0; i < unknowns.size(); ++i) {
      if (ode_order[i] != 2) continue;
      const std::string y_name(identifier_text(unknowns[i].symbol_identity()));
      if (y_name.size() >= 31u) return conv_refuse("ndsolve_prime_name_too_long");
      primes[i] = symbol(Symbol(y_name + "'"));
    }
    /* Traduz um RHS: símbolos-incógnita -> chamadas; derivative(u,[1]) -> prima (só
     * para incógnita dessugarizada). Qualquer outro nó Derivative é recusa nomeada. */
    bool translate_failed = false;
    std::function<Expression(const Expression&)> translate = [&](const Expression& e) -> Expression {
      Expression dfn;
      const long long ord = derivative_order(e, &dfn);
      if (ord >= 0) {
        const std::size_t idx = find_unknown(dfn);
        if (ord == 1 && idx < unknowns.size() && ode_order[idx] == 2)
          return custom_function(primes[idx].symbol_identity(), {variable});
        translate_failed = true;
        return e;
      }
      if (is_derivative(e)) { translate_failed = true; return e; }
      if (is_symbol(e)) {
        const std::size_t idx = find_unknown(e);
        if (idx < unknowns.size()) return custom_function(unknowns[idx].symbol_identity(), {variable});
        return e;
      }
      if (e.args().empty()) return e;
      const std::vector<Expression> children = e.args();
      std::vector<Expression> translated_children;
      bool changed = false;
      for (const Expression& c : children) {
        Expression t = translate(c);
        changed = changed || (t != c);
        translated_children.push_back(std::move(t));
      }
      if (!changed) return e;
      /* rebuild() puro perde o PAYLOAD: FnKind em nós de função e o nome em
       * custom_function — `sin(y)` virava Fn anônima e o sampler recusava.
       * Reconstruir preservando o payload (mesmo caminho do `substitute`). */
      if (const auto kind = e.try_fn_kind()) return make_fn(*kind, translated_children);
      if (is_custom_function(e)) return custom_function(custom_function_name(e), translated_children);
      return rebuild(e.type(), translated_children);
    };
    OdeSystem system;
    system.variable = variable;
    for (std::size_t i = 0; i < unknowns.size(); ++i) {
      if (ode_order[i] == 1) {
        translate_failed = false;
        const Expression rhs = translate(*ode_rhs[i]);
        if (translate_failed) return conv_refuse("ndsolve_rhs_contains_derivative");
        system.equations.push_back(cond_equal(derivative_term(unknowns[i], {1}), rhs));
      } else {
        system.equations.push_back(
            cond_equal(derivative_term(unknowns[i], {1}), custom_function(primes[i].symbol_identity(), {variable})));
        translate_failed = false;
        const Expression rhs = translate(*ode_rhs[i]);
        if (translate_failed) return conv_refuse("ndsolve_rhs_contains_derivative");
        system.equations.push_back(cond_equal(derivative_term(primes[i], {1}), rhs));
      }
    }
    system.unknowns = unknowns;
    for (std::size_t i = 0; i < unknowns.size(); ++i)
      if (ode_order[i] == 2) system.unknowns.push_back(primes[i]);
    /* Condições: `y(a) == v` com `a` um dos limites do range (integra-se a partir
     * de `a`, na direção do outro limite); `derivative(y,[1]) == v` compartilha a
     * âncora da condição `y(a)` da mesma incógnita. */
    if (!start_rat || !end_rat) return conv_refuse("ndsolve_range_bound_not_rational");
    std::vector<long long> prime_slot(unknowns.size(), -1);
    std::size_t slot = unknowns.size();
    for (std::size_t i = 0; i < unknowns.size(); ++i)
      if (ode_order[i] == 2) prime_slot[i] = static_cast<long long>(slot++);
    std::vector<std::optional<Rational>> anchor_of(unknowns.size());
    std::vector<bool> seen(system.unknowns.size(), false);
    auto add_condition = [&](std::size_t target, const Expression& value, const Rational& anchor) -> bool {
      const auto rhs_rat = value.try_rational();
      if (!rhs_rat) return conv_refuse("ndsolve_condition_value_not_rational");
      if (seen[target]) return conv_refuse("ndsolve_condition_duplicated");
      seen[target] = true;
      system.conditions.push_back(cond_equal(
          custom_function(system.unknowns[target].symbol_identity(),
                          {rational(anchor.numerator(), anchor.denominator())}),
          rational(rhs_rat->numerator(), rhs_rat->denominator())));
      return true;
    };
    for (const auto& pc : point_conditions) {
      if (pc.anchor != *start_rat && pc.anchor != *end_rat)
        return conv_refuse("ndsolve_condition_anchor_mismatch");
      if (anchor_of[pc.unknown_idx]) return conv_refuse("ndsolve_condition_duplicated");
      anchor_of[pc.unknown_idx] = pc.anchor;
      if (!add_condition(pc.unknown_idx, pc.value, pc.anchor)) return false;
    }
    for (const auto& dc : deriv_conditions) {
      if (ode_order[dc.unknown_idx] != 2) return conv_refuse("ndsolve_condition_order_unsupported");
      if (!anchor_of[dc.unknown_idx]) return conv_refuse("ndsolve_conditions_required");
      if (!add_condition(static_cast<std::size_t>(prime_slot[dc.unknown_idx]), dc.value,
                         *anchor_of[dc.unknown_idx]))
        return false;
    }
    for (const bool s : seen)
      if (!s) return conv_refuse("ndsolve_conditions_required");
    return run_ndsolve_system(system, range, options, unknowns.size(), out);
}

static bool op_ode_series(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() < 2u || args.size() > 3u) return conv_refuse("ode_series_arity");
    if (!is_list(args[0]) || args[0].args().empty()) return conv_refuse("ode_series_coeffs_required");
    if (!is_list(args[1])) return conv_refuse("ode_series_initial_required");
    OdePowerSeriesSpec spec;
    spec.coefficients = args[0].args();
    spec.initial_data = args[1].args();
    if (args.size() == 3u) {
      if (!is_list(args[2]) || args[2].args().size() != 2u) return conv_refuse("ode_series_options_requires_pair");
      spec.expansion_point = args[2].args()[0];
      const auto terms = args[2].args()[1].try_rational();
      if (!terms || !terms->is_integer() || !terms->numerator().fits_long_long())
        return conv_refuse("ode_series_terms_not_integer");
      spec.terms = terms->numerator().to_long_long();
    }
    const SymbolicSeriesSolution r = ode_solve_power_series(spec);
    if (r.failure != FailureKind::None) return conv_refuse(failure_kind_name(r.failure));
    if (r.series.is_null()) return conv_refuse("ode_series_absent");
    *out = r.series;
    return true;
}

static bool op_logistic(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 2u) return conv_refuse("logistic_arity");
    OdeLogisticSpec spec;
    spec.rate = args[0];
    spec.carrying_capacity = args[1];
    const SymbolicOdeResult r = ode_solve_logistic(spec);
    if (r.failure != FailureKind::None) return conv_refuse(failure_kind_name(r.failure));
    if (r.family.is_null()) return conv_refuse("logistic_absent");
    *out = r.family;
    return true;
}

static bool op_transform(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 2u) return conv_refuse("transform_arity");
    if (!is_symbol(args[1])) return conv_refuse("transform_ruleset_not_symbol");
    const std::string set_name(identifier_text(args[1].symbol_identity()));
    RuleSet rules;
    if (set_name == "algebraic") rules = algebraic_rules();
    else if (set_name == "polynomial") rules = polynomial_rules();
    else if (set_name == "rational") rules = rational_rules();
    else if (set_name == "trigonometric") rules = trigonometric_rules();
    else if (set_name == "complex") rules = complex_rules();
    else if (set_name == "special_function") rules = special_function_rules();
    else return conv_refuse("transform_ruleset_unknown");
    const TransformResult r = transform(args[0], rules);
    if (r.failure != FailureKind::None) return conv_refuse(failure_kind_name(r.failure));
    *out = r.expression;
    return true;
}

static bool op_grad(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 2u) return conv_refuse("grad_arity");
    std::vector<DiffVar> vars;
    const char* why = nullptr;
    if (!conv_vars_arg(args[1], &vars, &why)) return conv_refuse(why);
    /* [GRAD/DECLARED] restaura f(x) demotado a header f pela sessão (sem isto,
     * grad(f(x),[x,y]) publicava list(0,0), tratando f(x) como constante).
     * Excluídas as variáveis do gradiente. */
    const GradientResult r = symmath::gradient(
        restore_declared_for_solve(args[0], diff_var_variables(vars)), vars);
    if (!r.complete()) {
      return conv_refuse(r.reason != FailureDetail::None ? failure_detail_name(r.reason) : failure_kind_name(r.failure));
    }
    std::vector<Expression> comps;
    comps.reserve(r.components.size());
    /* [W5] fold de subárvores numéricas FECHADAS (3*2*y -> 6*y), não só a
     * árvore inteira: fold_if_pure_numeric deixava coeficientes crus. */
    for (const Expression& c : r.components) comps.push_back(fold_coeffs(c));
    *out = list(comps);
    return true;
}

static bool op_jac(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 2u) return conv_refuse("jac_arity");
    std::vector<DiffVar> vars;
    const char* why = nullptr;
    if (!conv_vars_arg(args[1], &vars, &why)) return conv_refuse(why);
    /* [JAC/DECLARED] mesma restauração do grad: sem isto, jac publicava
     * zeros nas linhas com f(x) demotado a header. Excluídas as variáveis. */
    const JacobianResult r = symmath::jacobian(
        restore_declared_for_solve(args[0], diff_var_variables(vars)), vars);
    if (!r.complete()) {
      return conv_refuse(r.reason != FailureDetail::None ? failure_detail_name(r.reason) : failure_kind_name(r.failure));
    }
    /* matriz-aninhada com componentes dobrados (fold por elemento — BUG-DAS-02) */
    std::vector<Expression> rows_out;
    const std::vector<Vector>& rows = r.jacobian.rows_data();
    rows_out.reserve(rows.size());
    for (const Vector& row : rows) {
      std::vector<Expression> folded_row;
      folded_row.reserve(row.size());
      for (const Expression& el : row) folded_row.push_back(fold_coeffs(el));
      rows_out.push_back(list(std::move(folded_row)));
    }
    *out = list(std::move(rows_out));
    return true;
}

static bool op_hess(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 2u) return conv_refuse("hess_arity");
    std::vector<DiffVar> vars;
    const char* why = nullptr;
    if (!conv_vars_arg(args[1], &vars, &why)) return conv_refuse(why);
    /* [HESS/DECLARED] mesma restauração do grad: sem isto, hess publicava
     * zeros com f(x) demotado a header. Excluídas as variáveis. */
    const HessianResult r = symmath::hessian(
        restore_declared_for_solve(args[0], diff_var_variables(vars)), vars);
    if (r.failure != FailureKind::None) { /* componente bloqueado: recusa tipada da lib */
      return conv_refuse(r.reason != FailureDetail::None ? failure_detail_name(r.reason) : failure_kind_name(r.failure));
    }
    /* Schwarz VISÍVEL (pin Ex 6.7): a certeza viaja COMO DADO na publicação — list(H, átomo).
     * reported_unverified NÃO é recusa (FailureKind::None: parada legítima, precedente
     * fixed_point_structural_cycle); as mistas legítimas são APRESENTADAS, jamais silenciadas. */
    std::vector<Expression> rows_out;
    const std::vector<Vector>& rows = r.hessian.rows_data();
    rows_out.reserve(rows.size());
    for (const Vector& row : rows) {
      std::vector<Expression> folded_row;
      folded_row.reserve(row.size());
      for (const Expression& el : row) folded_row.push_back(fold_coeffs(el));
      rows_out.push_back(list(std::move(folded_row)));
    }
    *out = list({list(std::move(rows_out)), symbol(hessian_certainty_name(r.certainty))});
    return true;
}

static bool op_divergence(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 2u) return conv_refuse("divergence_arity");
    std::vector<DiffVar> vars;
    const char* why = nullptr;
    if (!conv_vars_arg(args[1], &vars, &why)) return conv_refuse(why);
    /* [DIVERGENCE/DECLARED] mesma restauração do grad: sem isto, divergence
     * omitia a derivada de f(x) demotado a header. Excluídas as variáveis. */
    const VectorFieldOutcome r = symmath::divergence(
        restore_declared_for_solve(args[0], diff_var_variables(vars)), vars);
    if (!r.ok()) {
      return conv_refuse(r.reason != FailureDetail::None ? failure_detail_name(r.reason) : failure_kind_name(r.failure));
    }
    /* div publica ESCALAR (lista-de-1 na lib, convenção do header): a face REPL desembrulha —
     * GT Wolfram Div[{yz,xz+2y,xy},{x,y,z}]=2 sai como '2' (molde N2.4). */
    *out = fold_coeffs(r.value.front());
    return true;
}

static bool op_curl(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 2u) return conv_refuse("curl_arity");
    std::vector<DiffVar> vars;
    const char* why = nullptr;
    if (!conv_vars_arg(args[1], &vars, &why)) return conv_refuse(why);
    /* [CURL/DECLARED] mesma restauração do grad: sem isto, curl publicava
     * zeros com f(x) demotado a header. Excluídas as variáveis. */
    const VectorFieldOutcome r = symmath::curl(
        restore_declared_for_solve(args[0], diff_var_variables(vars)), vars);
    if (!r.ok()) {
      return conv_refuse(r.reason != FailureDetail::None ? failure_detail_name(r.reason) : failure_kind_name(r.failure));
    }
    std::vector<Expression> comps;
    comps.reserve(r.value.size());
    for (const Expression& c : r.value) comps.push_back(fold_coeffs(c));
    *out = list(std::move(comps));
    return true;
}

static bool op_scalar_curl(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 4u) return conv_refuse("scalar_curl_arity");
    /* [SCALAR_CURL/DECLARED] restaura f(x)/g(y) demotados a header em p e q
     * (sem isto, scalar_curl(g(y),x^2,x,y) publicava 2*x, omitindo a derivada
     * de g(y) em y). Excluídas as duas variáveis. */
    if (const auto var_refusal = unbound_variable_refusal(args[2])) return conv_refuse(*var_refusal);
    if (const auto var_refusal = unbound_variable_refusal(args[3])) return conv_refuse(*var_refusal);
    const Expression r = symmath::scalar_curl_2d(
        restore_declared_for_solve(args[0], std::vector<Expression>{args[2], args[3]}),
        restore_declared_for_solve(args[1], std::vector<Expression>{args[2], args[3]}),
        args[2], args[3]);
    if (r.is_null()) {
      /* AUSÊNCIA honesta (critério 7): qualquer derivada fora das regras contamina o TODO —
       * literal append-only próprio da cara (paridade de comunicação <differentiate_absent>). */
      return conv_refuse("scalar_curl_absent");
    }
    *out = fold_coeffs(r);
    return true;
}

static bool op_classify_critical_point(const std::string& name, const sm_parse_ctx& pc,
                    const sm_node& nd, const std::vector<Expression>& args,
                    Expression* out) {
    if (args.size() != 3u) return conv_refuse("classify_critical_point_arity");
    std::vector<DiffVar> vars;
    const char* why = nullptr;
    if (!conv_vars_arg(args[2], &vars, &why)) return conv_refuse(why);
    /* GATES ANTES da chamada: classify REJITA (trap) em vars vazias e dimensão errada — a borda
     * publica causa tipada antes, política idêntica ao require_square de det (medido no SPIKE). */
    if (vars.empty()) return conv_refuse("vector_ops_empty_vars"); /* literal da lib reusado */
    if (!is_list(args[1]) || args[1].args().empty()) {
      return conv_refuse("classify_point_not_a_vector");
    }
    const std::vector<Expression> point_items = args[1].args(); /* UM temporário (trap do cross) */
    for (const Expression& el : point_items) {
      if (is_list(el)) return conv_refuse("classify_point_not_a_vector");
    }
    if (point_items.size() != vars.size()) {
      return conv_refuse("classify_point_dim_mismatch");
    }
    const Vector point(point_items.begin(), point_items.end());
    /* [CLASSIFY_CRITICAL_POINT/DECLARED] mesma restauração do grad: sem isto,
     * f(x) demotado a header era classificado como constante. Excluídas as
     * variáveis. */
    const CriticalPointReport rep = symmath::classify_critical_point(
        restore_declared_for_solve(args[0], diff_var_variables(vars)), point, vars);
    if (rep.failure != FailureKind::None) {
      return conv_refuse(rep.reason != FailureDetail::None ? failure_detail_name(rep.reason) : failure_kind_name(rep.failure));
    }
    /* Veredito = átomo canônico da lib (critical_point_class_name: strict_min/strict_max/saddle/
     * degenerate/not_a_critical_point/unverified). f(p) avaliável acompanha como valor quando há:
     * list(átomo, valor); sem valor reduzível só o átomo (determinismo de forma documentado). */
    if (!rep.value_at_point.is_null()) {
      *out = list({symbol(critical_point_class_name(rep.klass)), fold_if_pure_numeric(rep.value_at_point)});
    } else {
      *out = symbol(critical_point_class_name(rep.klass));
    }
    return true;
}

/* --- [SUM-PROD-EXP] Faces satélite de calculus/sum_product.hpp -----------------
 * Fábricas de polinômios ortogonais, toolkit combinatório/inteiro, gosper/guess
 * e acessores de nós Sum/Product — expostas como ops de expressão (mesma
 * disciplina de gcd/permanent: ok()/error_of() e recusas nomeadas). Nada de
 * motor novo: só a borda textual. */
static bool refuse_with(const std::string& s) {
  static thread_local std::string buffer;
  buffer = s;
  return conv_refuse(buffer.c_str());
}

static bool publish_result_expr(const Result<Expression>& r, Expression* out) {
  if (!ok(r)) return conv_refuse(failure_kind_name(error_of(r).kind));
  *out = value_of(r);
  return true;
}

static bool op_special_poly(const std::string& name, const sm_parse_ctx& pc,
                            const sm_node& nd, const std::vector<Expression>& args,
                            Expression* out) {
  (void)pc; (void)nd;
  if (args.size() != 2u) return refuse_with(name + "_arity");
  long n = 0;
  if (!conv_int_arg(args[0], 0, &n)) return refuse_with(name + "_degree_not_nonnegative_int");
  const auto r = name == "legendre_p" ? legendre_p(static_cast<long long>(n), args[1])
              : name == "chebyshev_t" ? chebyshev_t(static_cast<long long>(n), args[1])
              : name == "chebyshev_u" ? chebyshev_u(static_cast<long long>(n), args[1])
              : name == "hermite_h" ? hermite_h(static_cast<long long>(n), args[1])
                                    : laguerre_l(static_cast<long long>(n), args[1]);
  return publish_result_expr(r, out);
}

static bool op_integer_result(const std::string& name, const sm_parse_ctx& pc,
                              const sm_node& nd, const std::vector<Expression>& args,
                              Expression* out) {
  (void)pc; (void)nd;
  if (args.size() == 1u && name == "factorial") {
    long n = 0;
    if (!conv_int_arg(args[0], 0, &n)) return conv_refuse("factorial_arg_not_nonnegative_int");
    const FactorialResult r = factorial(static_cast<long long>(n));
    if (r.failed()) return conv_refuse(r.reason != FailureDetail::None
                                           ? failure_detail_name(r.reason) : failure_kind_name(r.failure));
    *out = number(r.value);
    return true;
  }
  if (args.size() == 1u && (name == "primeQ" || name == "is_prime")) {
    long n = 0;
    if (!conv_int_arg(args[0], 0, &n)) return refuse_with(name + "_arg_not_nonnegative_int");
    const PrimalityReport r = primeQ(static_cast<long long>(n));
    if (r.failed()) return conv_refuse(r.reason != FailureDetail::None
                                           ? failure_detail_name(r.reason) : failure_kind_name(r.failure));
    *out = number(r.is_prime ? 1 : 0);
    return true;
  }
  if (args.size() == 1u && name == "euler_phi") {
    long n = 0;
    if (!conv_int_arg(args[0], 0, &n)) return conv_refuse("euler_phi_arg_not_nonnegative_int");
    const EulerPhiResult r = euler_phi(static_cast<long long>(n));
    if (r.failed()) return conv_refuse(r.reason != FailureDetail::None
                                           ? failure_detail_name(r.reason) : failure_kind_name(r.failure));
    *out = number(r.value);
    return true;
  }
  if (args.size() == 2u && name == "binomial_coefficient") {
    long n = 0, k = 0;
    if (!conv_int_arg(args[0], 0, &n) || !conv_int_arg(args[1], 0, &k))
      return conv_refuse("binomial_coefficient_args_not_nonnegative_ints");
    const BinomialResult r = binomial_coefficient(static_cast<long long>(n), static_cast<long long>(k));
    if (r.failed()) return conv_refuse(r.reason != FailureDetail::None
                                           ? failure_detail_name(r.reason) : failure_kind_name(r.failure));
    *out = number(r.value);
    return true;
  }
  return refuse_with(name + "_arity");
}

static bool op_finite_difference(const std::string& name, const sm_parse_ctx& pc,
                                 const sm_node& nd, const std::vector<Expression>& args,
                                 Expression* out) {
  (void)pc; (void)nd; (void)name;
  if (args.size() < 2u || args.size() > 4u) return conv_refuse("finite_difference_arity");
  if (args.size() == 2u) {
    *out = finite_difference(args[0], args[1]);
    return !out->is_null();
  }
  if (args.size() == 3u) {
    *out = finite_difference(args[0], args[1], args[2]);
    return !out->is_null();
  }
  long order = 0;
  if (!conv_int_arg(args[3], 0, &order)) return conv_refuse("finite_difference_order_not_nonnegative_int");
  return publish_result_expr(finite_difference(args[0], args[1], args[2], static_cast<long long>(order)), out);
}

static bool op_hyperexpand(const std::string& name, const sm_parse_ctx& pc,
                           const sm_node& nd, const std::vector<Expression>& args,
                           Expression* out) {
  (void)pc; (void)nd; (void)name;
  if (args.size() != 1u) return conv_refuse("hyperexpand_arity");
  return publish_result_expr(hyperexpand(args[0]), out);
}

static bool op_gosper_guess(const std::string& name, const sm_parse_ctx& pc,
                            const sm_node& nd, const std::vector<Expression>& args,
                            Expression* out) {
  (void)pc; (void)nd;
  if (args.size() != 2u) return refuse_with(name + "_arity");
  if (name == "gosper") {
    const GosperOutcome r = gosper(args[0], args[1]);
    if (!r.resolved())
      return conv_refuse(r.reason != FailureDetail::None ? failure_detail_name(r.reason)
                                                         : failure_kind_name(r.failure));
    *out = r.value;
    return true;
  }
  /* guess: fatia atual só devolve recusa nomeada (guess_outside_slice). */
  const GuessOutcome r = guess(args[0], args[1]);
  return conv_refuse(r.reason != FailureDetail::None ? failure_detail_name(r.reason)
                                                     : failure_kind_name(r.failure));
}

static bool op_sum_product_accessor(const std::string& name, const sm_parse_ctx& pc,
                                    const sm_node& nd, const std::vector<Expression>& args,
                                    Expression* out) {
  (void)pc; (void)nd;
  if (args.size() != 1u) return refuse_with(name + "_arity");
  if (!is_sum_node(args[0])) return refuse_with(name + "_requires_sum_node");
  if (name == "sum_term") *out = sum_term(args[0]);
  else if (name == "sum_index") *out = sum_index(args[0]);
  else if (name == "sum_lower") *out = sum_lower(args[0]);
  else *out = sum_upper(args[0]);
  return true;
}

/* --- [ASSUMPTIONS-REPL] Hipóteses de primeira classe na borda textual ---------
 * `assumptions(...)` guarda uma lista de relações (cond_*); `ask(...)`
 * consulta um grafo de diferenças com máscaras de 3 bits (LT/EQ/GT) sobre
 * átomos — composição transitiva, sem inferência de desigualdades lineares
 * gerais; `assuming(H, expr)` avalia simplify/full_simplify/solve sob um
 * contexto ambiente (save/restore, como g_derivative_computed_mode).
 * Ausência de prova é `unknown`, nunca palpite. */
thread_local const Assumptions* g_active_assumptions = nullptr;

namespace {

constexpr unsigned kRelLT = 1u;
constexpr unsigned kRelEQ = 2u;
constexpr unsigned kRelGT = 4u;
constexpr unsigned kRelAny = 7u;

unsigned rel_reverse(unsigned mask) {
  return ((mask & kRelLT) ? kRelGT : 0u) | ((mask & kRelEQ) ? kRelEQ : 0u) |
         ((mask & kRelGT) ? kRelLT : 0u);
}

unsigned rel_compose_single(int s1, int s2) {
  if (s1 == 0) return static_cast<unsigned>(s2 < 0 ? kRelLT : s2 > 0 ? kRelGT : kRelEQ);
  if (s2 == 0) return static_cast<unsigned>(s1 < 0 ? kRelLT : kRelGT);
  if (s1 < 0 && s2 < 0) return kRelLT;
  if (s1 > 0 && s2 > 0) return kRelGT;
  return kRelAny;  /* sentidos opostos estritos: qualquer sinal é possível */
}

unsigned rel_compose(unsigned a, unsigned b) {
  unsigned out = 0;
  for (int s1 : {-1, 0, 1})
    for (int s2 : {-1, 0, 1}) {
      if (!(a & (s1 < 0 ? kRelLT : s1 > 0 ? kRelGT : kRelEQ))) continue;
      if (!(b & (s2 < 0 ? kRelLT : s2 > 0 ? kRelGT : kRelEQ))) continue;
      out |= rel_compose_single(s1, s2);
    }
  return out;
}

struct RelGraph {
  std::vector<Expression> nodes;
  std::vector<std::vector<unsigned>> edges;  /* edges[i][j]: máscara de nodes[i] vs nodes[j] */

  int find_node(const Expression& e) const {
    for (std::size_t i = 0; i < nodes.size(); ++i)
      if (expr_equal(nodes[i], e)) return static_cast<int>(i);
    return -1;
  }
  int add_node(const Expression& e) {
    const int existing = find_node(e);
    if (existing >= 0) return existing;
    nodes.push_back(e);
    edges.emplace_back(nodes.size(), 0u);
    for (auto& row : edges) row.push_back(0u);
    return static_cast<int>(nodes.size()) - 1;
  }
  /* Máscara possível de nodes[src] vs nodes[dst] (fixpoint de composição). */
  unsigned reach(int src, int dst) const {
    if (src < 0 || dst < 0) return 0;
    std::vector<unsigned> best(nodes.size(), 0u);
    best[static_cast<std::size_t>(src)] = kRelEQ;
    bool changed = true;
    while (changed) {
      changed = false;
      for (std::size_t u = 0; u < nodes.size(); ++u) {
        if (best[u] == 0) continue;
        for (std::size_t v = 0; v < nodes.size(); ++v) {
          const unsigned via = rel_compose(best[u], edges[u][v]);
          /* Só relaxa por subconjunto estrito: ir e voltar pela mesma aresta
           * reversa não pode poluir a máscara com ANY. */
          if (via != 0 && (best[v] == 0 || ((via & ~best[v]) == 0u && via != best[v]))) {
            best[v] = via;
            changed = true;
          }
        }
      }
    }
    return best[static_cast<std::size_t>(dst)];
  }
  /* Insere u r v; false se contradiz o já inserido (transacional: nada muda). */
  bool add_relation(const Expression& u, unsigned mask, const Expression& v) {
    const int iu = add_node(u);
    const int iv = add_node(v);
    const unsigned already = reach(iu, iv);
    if (already != 0 && (already & mask) == 0u) return false;
    edges[static_cast<std::size_t>(iu)][static_cast<std::size_t>(iv)] |= mask;
    edges[static_cast<std::size_t>(iv)][static_cast<std::size_t>(iu)] |= rel_reverse(mask);
    return true;
  }
};

unsigned rel_mask_of(RelationKind kind) {
  switch (kind) {
    case RelationKind::Equal: return kRelEQ;
    case RelationKind::NotEqual: return kRelLT | kRelGT;
    case RelationKind::Less: return kRelLT;
    case RelationKind::Greater: return kRelGT;
    case RelationKind::LessEq: return kRelLT | kRelEQ;
    case RelationKind::GreaterEq: return kRelEQ | kRelGT;
    default: return 0;
  }
}

bool is_atom_expr(const Expression& e) {
  return e.type() == identity_of(AtomicNodeType::Symbol) || e.try_rational().has_value();
}

bool split_difference(const Expression& e, Expression* a, Expression* b) {
  /* e == a - b como Add(a, Mul(-1, b)) (forma canônica do REPL). */
  if (e.type() != identity_of(AlgebraicNodeType::Add) || e.args().size() != 2u) return false;
  const auto& args = e.args();
  for (int side = 0; side < 2; ++side) {
    const Expression& other = args[1 - side];
    if (other.type() != identity_of(AtomicNodeType::Symbol)) continue;
    if (args[static_cast<std::size_t>(side)].type() != identity_of(AlgebraicNodeType::Mul)) continue;
    const auto& factors = args[static_cast<std::size_t>(side)].args();
    if (factors.size() != 2u) continue;
    const auto coeff = factors[0].try_rational();
    if (coeff && coeff->is_integer() && coeff->numerator().is_negative() &&
        coeff->numerator() == Integer(-1) && factors[1].type() == identity_of(AtomicNodeType::Symbol)) {
      *a = other;
      *b = factors[1];
      return true;
    }
  }
  return false;
}

Assumptions relation_to_assumptions(const Expression& rel) {
  /* Normaliza comparacoes para predicados de sinal sobre a diferenca:
   * greater(a,b) = positive(a-b), less(a,b) = negative(a-b),
   * GreaterEq = nonnegative(a-b), LessEq = nonnegative(b-a). Assim a
   * maquinaria de sinal da lib enxerga diferencas, nao so simbolos. */
  std::vector<Assumption> items;
  const auto kind = relation_kind_of(rel);
  if (!kind || rel.args().size() != 2u) return Assumptions();
  const std::vector<Expression> rel_args = rel.args();  /* copia: args() devolve por valor */
  const Expression& l = rel_args[0];
  const Expression& r = rel_args[1];
  const auto rz = r.try_rational();
  switch (*kind) {
    case RelationKind::Equal: items.push_back(equal(l, r)); break;
    case RelationKind::NotEqual: items.push_back(nonzero(l - r)); break;
    case RelationKind::Greater:
      if (rz && rz->is_zero()) items.push_back(positive(l));
      else items.push_back(positive(l - r));
      break;
    case RelationKind::Less:
      if (rz && rz->is_zero()) items.push_back(negative(l));
      else items.push_back(negative(l - r));
      break;
    case RelationKind::GreaterEq:
      if (rz && rz->is_zero()) items.push_back(nonnegative(l));
      else items.push_back(nonnegative(l - r));
      break;
    case RelationKind::LessEq:
      if (rz && rz->is_zero()) items.push_back(nonnegative(l - r));
      else items.push_back(nonnegative(r - l));
      break;
    default: break;
  }
  return Assumptions(std::move(items));
}

bool build_graph_and_assumptions(const std::vector<Expression>& rels, RelGraph* graph,
                                 Assumptions* out_assumptions) {
  std::vector<Assumption> items;
  for (const Expression& rel : rels) {
    const auto kind = relation_kind_of(rel);
    if (!kind || rel.args().size() != 2u) return false;
    const unsigned mask = rel_mask_of(*kind);
    if (mask == 0) return false;
    if (!graph->add_relation(rel.args()[0], mask, rel.args()[1])) return false;
    const Assumptions one = relation_to_assumptions(rel);
    for (const Assumption& item : one.items()) items.push_back(item);
  }
  *out_assumptions = Assumptions(std::move(items));
  return true;
}

}  // namespace

static bool op_assumptions(const std::string& name, const sm_parse_ctx& pc,
                           const sm_node& nd, const std::vector<Expression>& args,
                           Expression* out) {
  (void)pc; (void)nd; (void)name;
  RelGraph graph;
  Assumptions dummy;
  if (!build_graph_and_assumptions(args, &graph, &dummy))
    return conv_refuse("assumptions_requires_relations_and_consistent");
  *out = list(args);
  return true;
}

static bool op_ask(const std::string& name, const sm_parse_ctx& pc,
                   const sm_node& nd, const std::vector<Expression>& args,
                   Expression* out) {
  (void)pc; (void)nd; (void)name;
  if (args.size() < 1u || args.size() > 2u) return conv_refuse("ask_arity");
  std::vector<Expression> rels;
  if (args.size() == 2u) {
    if (!is_list(args[1])) return conv_refuse("ask_context_requires_list");
    rels = args[1].args();
  }
  RelGraph graph;
  Assumptions assumptions;
  if (!build_graph_and_assumptions(rels, &graph, &assumptions))
    return conv_refuse("ask_context_inconsistent");
  const Expression& query = args[0];
  const auto kind = relation_kind_of(query);
  if (!kind || query.args().size() != 2u) return conv_refuse("ask_query_requires_relation");
  const unsigned wanted = rel_mask_of(*kind);
  const std::vector<Expression> query_args = query.args();  /* cópia: args() devolve por valor */
  const Expression& l = query_args[0];
  const Expression& r = query_args[1];
  /* Caminho do grafo: átomos (símbolos/constantes) ou diferença de símbolos. */
  Expression qa = l, qb = r;
  bool graph_query = is_atom_expr(l) && is_atom_expr(r);
  if (!graph_query && r.try_rational() && r.try_rational()->is_zero()) {
    if (split_difference(l, &qa, &qb)) {
      /* l > 0 com l = a - b: consulta a vs b (máscara invertida se preciso). */
      const int ia = graph.add_node(qa);
      const int ib = graph.add_node(qb);
      const unsigned reach = graph.reach(ia, ib);
      if (reach == 0) { *out = symbol("unknown"); return true; }
      if ((reach & wanted) == reach) { *out = boolean_literal(true); return true; }
      if ((reach & wanted) == 0u) { *out = boolean_literal(false); return true; }
      *out = symbol("unknown");
      return true;
    }
  }
  if (graph_query) {
    const int il = graph.add_node(l);
    const int ir = graph.add_node(r);
    const unsigned reach = graph.reach(il, ir);
    if (reach == 0) { *out = symbol("unknown"); return true; }
    if ((reach & wanted) == reach) { *out = boolean_literal(true); return true; }
    if ((reach & wanted) == 0u) { *out = boolean_literal(false); return true; }
    *out = symbol("unknown");
    return true;
  }
  /* Fallback: inferência de sinal da lib sobre a expressão inteira vs. 0. */
  const auto rz = r.try_rational();
  if (rz && rz->is_zero()) {
    if (*kind == RelationKind::Greater && assumptions.implies_positive(l)) { *out = boolean_literal(true); return true; }
    if (*kind == RelationKind::Less && assumptions.has_negative(l)) { *out = boolean_literal(true); return true; }
    if (*kind == RelationKind::NotEqual && assumptions.has_nonzero(l)) { *out = boolean_literal(true); return true; }
    if (*kind == RelationKind::Greater && assumptions.has_negative(l)) { *out = boolean_literal(false); return true; }
    if (*kind == RelationKind::Less && assumptions.implies_positive(l)) { *out = boolean_literal(false); return true; }
    if (*kind == RelationKind::NotEqual && fold_if_pure_numeric(l) == number(0)) { *out = boolean_literal(false); return true; }
  }
  *out = symbol("unknown");
  return true;
}

static const struct { const char* name; ExprOpHandler handler; } kExprOpHandlers[] = {
  {"diff", op_diff},
  {"intg", op_intg},
  {"lim", op_lim},
  {"taylor", op_taylor},
  {"sum", op_sum},
  {"assumptions", op_assumptions},
  {"ask", op_ask},

  {"product", op_sum},
  {"legendre_p", op_special_poly},
  {"chebyshev_t", op_special_poly},
  {"chebyshev_u", op_special_poly},
  {"hermite_h", op_special_poly},
  {"laguerre_l", op_special_poly},
  {"factorial", op_integer_result},
  {"binomial_coefficient", op_integer_result},
  {"primeQ", op_integer_result},
  {"is_prime", op_integer_result},
  {"euler_phi", op_integer_result},
  {"finite_difference", op_finite_difference},
  {"hyperexpand", op_hyperexpand},
  {"gosper", op_gosper_guess},
  {"guess", op_gosper_guess},
  {"sum_term", op_sum_product_accessor},
  {"sum_index", op_sum_product_accessor},
  {"sum_lower", op_sum_product_accessor},
  {"sum_upper", op_sum_product_accessor},

  {"conj", op_conj},
  {"abs_c", op_abs_c},
  {"solve", op_solve},
  {"dsolve", op_dsolve},
  {"fix", op_fix},
  {"at", op_at},
  {"simplify", op_simplify},
  {"factor", op_simplify},
  {"together", op_simplify},
  {"cancel", op_simplify},
  {"apart", op_apart},
  {"expand", op_expand},
  {"factor_complex", op_factor_complex},
  {"texp", op_texp},
  {"treduce", op_texp},
  {"full_simplify", op_full_simplify},
  {"expand_all", op_full_simplify},
  {"trig_factor", op_full_simplify},
  {"function_expand", op_function_expand},
  {"power_expand", op_function_expand},
  {"complex_expand", op_function_expand},
  {"refine", op_function_expand},
  {"piecewise_expand", op_function_expand},
  {"reduce", op_reduce},
  {"numv", op_numv},
  {"approx", op_approx_expr},
  {"numeric", op_numv},
  {"substitute", op_substitute},
  {"roots", op_roots},
  {"find_root", op_find_root},
  {"n_sum", op_n_sum},
  {"n_product", op_n_sum},
  {"n_integrate", op_n_integrate},
  {"optimize", op_optimize},
  {"cross", op_cross},
  {"norm_sq", op_norm_sq},
  {"norm", op_norm_sq},
  {"angle_cos", op_angle_cos},
  {"project_onto", op_project_onto},
  {"vadd", op_vadd},
  {"vsub", op_vadd},
  {"det", op_det},
  {"inverse", op_inverse},
  {"matmul", op_matmul},
  {"dot", op_dot},
  {"transpose", op_transpose},
  {"rank", op_rank},
  {"permanent", op_permanent},
  {"adjugate", op_adjugate},
  {"minor", op_minor},
  {"cofactor", op_minor},
  {"nullspace", op_nullspace},
  {"columnspace", op_nullspace},
  {"rowspace", op_nullspace},
  {"parity", op_parity},
  {"classify_continuity_at", op_classify_continuity_at},
  {"analyze_rational", op_analyze_rational},
  {"recurrence", op_recurrence},
  {"eigenvalues", op_eigenvalues},
  {"eigenvectors", op_eigenvalues},
  {"charpoly", op_charpoly},
  {"lp_minimize", op_lp_minimize},
  {"lp_maximize", op_lp_minimize},
  {"gcd", op_gcd},
  {"lcm", op_lcm},
  {"numerator", op_numerator},
  {"denominator", op_numerator},
  {"degree", op_degree},
  {"coefficient", op_coefficient},
  {"collect", op_collect},
  {"part", op_part},
  {"first", op_first_last},
  {"last", op_first_last},
  {"min", op_min_max},
  {"max", op_min_max},
  {"argmin", op_argmin_argmax},
  {"argmax", op_argmin_argmax},
  {"map", op_map_expr},
  {"lt", op_compare},
  {"le", op_compare},
  {"gt", op_compare},
  {"ge", op_compare},
  {"select", op_select},
  {"where", op_select},
  {"groebner", op_groebner},
  {"find_maximum", op_find_maximum},
  {"roots_system", op_roots_system},
  {"ndsolve", op_ndsolve},
  {"ode_series", op_ode_series},
  {"logistic", op_logistic},
  {"transform", op_transform},
  {"grad", op_grad},
  {"jac", op_jac},
  {"hess", op_hess},
  {"divergence", op_divergence},
  {"curl", op_curl},
  {"scalar_curl", op_scalar_curl},
  {"classify_critical_point", op_classify_critical_point},
};

/* Aplica um handler de expressão-op UNÁRIO a um único argumento, sem árvore
 * de parse (pc/nd são dummies: os handlers da whitelist abaixo não os usam).
 * Usado por op_map para avaliar cabeças de expressão-op (map(norm, ...)). */
bool eval_unary_expr_op(const std::string& name, const Expression& arg, Expression* out) {
  static const sm_parse_ctx dummy_pc{};
  static const sm_node dummy_nd{};
  for (const auto& entry : kExprOpHandlers) {
    if (entry.name == name) {
      /* Só unários sem pc/nd no corpo (auditados): norm/norm_sq, numv,
       * simplify, expand, first/last, min/max. Demais ops recusam aqui. */
      if (name != "norm" && name != "norm_sq" && name != "numv" && name != "simplify" &&
          name != "expand" && name != "first" && name != "last" && name != "min" && name != "max")
        return false;
      return entry.handler(name, dummy_pc, dummy_nd, std::vector<Expression>{arg}, out);
    }
  }
  return false;
}

/* Aplica um handler de expressão-op BINÁRIO (elemento, extra) — usado por
 * op_map(f, lista, extra): map(part, linhas, 2) extrai a coluna 2. Whitelist
 * auditada (sem pc/nd no corpo): part, vsub, vadd, min, max. */
bool eval_binary_expr_op(const std::string& name, const Expression& element,
                         const Expression& extra, Expression* out) {
  static const sm_parse_ctx dummy_pc{};
  static const sm_node dummy_nd{};
  if (name != "part" && name != "vsub" && name != "vadd" && name != "min" && name != "max" &&
      name != "lt" && name != "le" && name != "gt" && name != "ge")
    return false;
  for (const auto& entry : kExprOpHandlers) {
    if (entry.name == name)
      return entry.handler(name, dummy_pc, dummy_nd, std::vector<Expression>{element, extra}, out);
  }
  return false;
}

bool eval_expression_op(const std::string& name, const sm_parse_ctx& pc,
                        const sm_node& nd, Expression* out) {
  /* [DSOLVE-EXPR] filhos de dsolve convertidos em modo FORMAL (D(...) vira nó
   * Derivative, como na rota CMD): eval liga o modo computado para a expressão
   * inteira e o D aninhado seria avaliado/recusado antes do dsolve classificar.
   * Save/restore como em op_eval (processo único, sem reentrada). */
  const bool saved_deriv_mode = g_derivative_computed_mode;
  if (name == "dsolve") g_derivative_computed_mode = false;
  /* [D-SIMPLIFY] simplify/full_simplify é rota de EXPRESSÃO avaliada: D(...) nos
   * filhos dobra em derivação REAL (mesma fábrica de diff) antes de simplify da
   * lib — o nó formal derivative(f,{ordem}) não guarda a variável independente
   * e simplify não poderia derivá-lo (medido: simplify(D(x^3,x)) publicava o
   * dump formal). expand e as demais faces mantêm o formal pinado (corpus 159). */
  if (name == "simplify" || name == "full_simplify") g_derivative_computed_mode = true;
  const bool saved_bare_mode = g_bare_function_call_mode;
  if (name == "ndsolve") g_bare_function_call_mode = true;
  if (name == "assuming") {
    /* assuming(H, expr): filho bruto — o argumento interno NÃO é avaliado
     * antes; ele é despachado com o contexto ambiente posto (save/restore). */
    if (nd.n_kids != 2u) return conv_refuse("assuming_arity");
    Expression h_expr;
    if (!convert(pc, pc.kids[nd.kids_off], &h_expr) || !is_list(h_expr))
      return conv_refuse("assuming_context_requires_list");
    RelGraph graph;
    Assumptions ambient;
    if (!build_graph_and_assumptions(h_expr.args(), &graph, &ambient))
      return conv_refuse("assuming_context_inconsistent");
    const sm_node& inner_nd = pc.nodes[pc.kids[nd.kids_off + 1u]];
    const std::string inner_name = span_to_string(pc, inner_nd);
    if (inner_name != "simplify" && inner_name != "full_simplify" &&
        inner_name != "refine" && inner_name != "solve" && inner_name != "assuming")
      return conv_refuse("assuming_inner_unsupported");
    const Assumptions* saved_active = g_active_assumptions;
    g_active_assumptions = &ambient;
    const bool ok_inner = eval_expression_op(inner_name, pc, inner_nd, out);
    g_active_assumptions = saved_active;
    return ok_inner;
  }
  std::vector<Expression> args;
  const bool collected = collect_call_args(pc, nd, args);
  g_derivative_computed_mode = saved_deriv_mode;
  g_bare_function_call_mode = saved_bare_mode;
  if (!collected) {
    return false; /* falha de conversao dos filhos: propaga (nao eh recusa-de-avaliacao) */
  }
  
  for (const auto& entry : kExprOpHandlers) {
    if (name == entry.name) return entry.handler(name, pc, nd, args, out);
  }

  return conv_refuse("expression_op_unknown"); /* inalcancável enquanto a tabela e o despacha casam */
}

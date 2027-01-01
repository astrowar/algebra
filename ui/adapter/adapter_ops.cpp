/* adapter_ops.cpp - handlers op_* (eval/diff/intg/solve/...), dispatch e
 * engine (extraido de symmath_adapter.cpp na Fase 3 do refactor do REPL). */
#include "adapter_common.h"

long long g_precision_setting_digits = 0;
extern "C" void symmath_engine_init(sm_engine* eng) {
  eng->user = NULL;             /* stateless: sem heap, sem destroy */
  eng->invoke = dispatch;
  eng->destroy = NULL;
}

/* [REPL-UNIVERSAL] Tabela EXPORTADA das ops-de-expressao registradas no tradutor: o guard
 * anti-regressao (test_universal_expr) percorre comando(session.c) × catalogo(parser.c) × tabela
 * daqui e cobra paridade nome-a-nome — a direcao do dono vira lei mecanica da casa. A tabela e
 * FECHADA: so le; espelhar catalog_fns do parser (drift visível pelo guard, nunca silencioso). */
extern "C" unsigned smu_expr_op_count(void);
extern "C" const char* smu_expr_op_name(unsigned i);
namespace {
const char* const kExportedExprOps[] = {"diff", "intg", "lim", "taylor", "sum", "product", "solve", "at", "dsolve", "fix",
                                        "simplify", "expand", "factor", "together", "apart",
                                        "cancel", "texp", "treduce", "numv",
                                        /* [EXPAND-SIMPLIFY] família expand/simplify (faces da lib) */
                                        "full_simplify", "expand_all", "trig_factor",
                                        "function_expand", "power_expand", "complex_expand",
                                        "refine", "piecewise_expand",
                                        /* [REDUCE] enunciado lógico único (Reduce) */
                                        "reduce",
                                        /* [SPEC-A4/LN-ALIAS] alias longo append-only de numv */
                                        "numeric", "substitute",
                                        "roots", "find_root", "n_sum", "n_product",
                                        "n_integrate", "optimize"};
}  // namespace
unsigned smu_expr_op_count(void) {
  return static_cast<unsigned>(sizeof(kExportedExprOps) / sizeof(kExportedExprOps[0]));
}
const char* smu_expr_op_name(unsigned i) {
  return i < smu_expr_op_count() ? kExportedExprOps[i] : nullptr;
}

/* [FASE-ALGEBRAICA] Aproximação dentro de CONTÊINER (add/mul em volta de ~valor) também conta para
 * o RÓTULO de apresentação: '0 + ~1.414214' não pode dizer [exato] sobre um dígito estimado.
 * Recursão puramente de apresentação — nada matemático é decidido aqui. */
bool carries_approximate(const Expression& e) {
  if (e.is_null()) return false;
  if (is_approximate(e)) return true;
  for (const Expression& child : e.args()) {
    if (carries_approximate(child)) return true;
  }
  return false;
}

/* [SOLVAL] Núcleo compartilhado CMD≡expressão de at(expr, sol): aplica a expressão em CADA regra
 * da lista de soluções (um valor por solução — semântica de ALTERNATIVAS, que é exatamente o caso
 * de solve(eq,x); sistemas simultâneos seguem pela rota CMD com publicação rica). Cada elemento de
 * sol precisa ser uma equação reparseável xi==valor ( nó EvEqual da própria lib — nenhum Rule novo).
 * WRAPPER FINO (P0/small): a matemática (substitute por regra + simplify com fallback ao bruto)
 * vive em symmath::evaluate_at_replacements (algebra/structural.hpp) — este núcleo só faz o
 * parsing da lista/EvEqual e traduz as recusas nomeadas (canal qualifier DIR-8, jamais silêncio).
 * Ausência de substitute vira entrada nula posicional na lib; aqui ela recusa o LOTE INTEIRO
 * com at_substitute_absent, como antes (nada parcial é publicado). */
bool eval_at_core(const Expression& target, const Expression& sol,
                  Expression* out, const char** refusal) {
  if (!is_list(sol)) {
    *refusal = "at_sol_not_a_list";
    return false;
  }
  const std::vector<Expression> elems = sol.args();
  if (elems.empty()) {
    *refusal = "at_sol_empty";
    return false;
  }
  std::vector<Replacement> replacements;
  replacements.reserve(elems.size());
  for (const Expression& rule : elems) {
    if (rule.is_null() || relation_kind_of(rule) != RelationKind::Equal || rule.args().size() != 2u) {
      *refusal = "at_rule_not_equation";
      return false;
    }
    const std::vector<Expression> sides = rule.args();
    replacements.push_back(Replacement{sides[0], sides[1]});
  }
  const std::vector<Expression> values = evaluate_at_replacements(target, replacements);
  for (const Expression& value : values) {
    if (value.is_null()) {
      *refusal = "at_substitute_absent";
      return false;
    }
  }
  *out = list(values);
  return true;
}

sm_status map_failure(FailureKind f) {
  switch (f) {
    case FailureKind::NotSupported: return SYM_OP_NOT_SUPPORTED;
    case FailureKind::InvalidArgument: return SYM_OP_INVALID_ARG;
    case FailureKind::ResourceLimit: return SYM_OP_RESOURCE_LIMIT;
    case FailureKind::BudgetExhausted: return SYM_OP_RESOURCE_LIMIT;
    case FailureKind::Incomplete: return SYM_OP_RESOURCE_LIMIT;
    case FailureKind::NotProven: return SYM_OP_ABSENT;
    case FailureKind::SingularityEncountered: return SYM_OP_ABSENT;
    case FailureKind::Divergent: return SYM_OP_ABSENT;
    case FailureKind::None: return SYM_OP_OK; /* sucesso: o chamador publica o valor */
    default: return SYM_OP_NOT_SUPPORTED; /* fail-closed: nunca publicar como OK */
  }
}

void collect_free_symbols(const Expression& expression, std::vector<Expression>& acc) {
  if (expression.is_null()) return;
  if (expression.type() == identity_of(AtomicNodeType::Symbol)) {
    for (const Expression& seen : acc)
      if (seen == expression) return;
    acc.push_back(expression);
    return;
  }
  for (const Expression& child : expression.args()) collect_free_symbols(child, acc);
}

bool parse_assume_spec(const char* spec, Assumptions* out);   // protótipo: spec viaja antes da definição

sm_status op_eval(const char* const* argv, int argc, sm_result* out) {
  Expression e;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  /* [DESIG-REPL] Slot opcional de hipóteses de sessão (mesmo transporte do intg — sem '@/':
   * o slot é posicional, como documentado no contrato de argc de op_integrate):
   * 'k*a+1 > 0' com 'assume a > 0' declarado passa a REDUZIR sob positive(a) — o sinal viaja
   * como hipótese nomeada, nunca como palpite. argc==1 permanece a forma histórica intact;
   * argc==2 só chega desta injeção (a tabela CMD("eval",…,1,1) fecha a forma pública). */
  Assumptions eval_hypotheses;
  const char* expression_text = argv[0];
  if (argc == 2) {
    const char* spec_text = argv[1][0] == '@' ? argv[1] + 1 : argv[1];
    if (!parse_assume_spec(spec_text, &eval_hypotheses)) {
      return SYM_OP_INVALID_ARG;
    }
  } else if (argc != 1) {
    return SYM_OP_INVALID_ARG;
  }
  /* [D-AVULSO] linha avulsa/eval(...) é a rota de EXPRESSÃO Avaliada: D(f,x[,n]) calcula aqui
   * (ver flag); restore do modo anterior mantém o contrato de processo único se algum dia houver
   * reentrada — hoje inexistente por construction (op_eval não recursiva). */
  const bool prev_deriv_mode = g_derivative_computed_mode;
  g_derivative_computed_mode = true;
  const bool converted = text_to_expr(expression_text, &e, &cat);
  g_derivative_computed_mode = prev_deriv_mode;
  if (!converted) {
    /* [REPL-UNIVERSAL] recusa DE-AVALIACAO dentro da expressao ganha causa tipada no qualifier
     * (DIR-8): 'entrada invalida' mudo diria que a SINTAXE falhou quando a gramatica aceitou tudo e
     * quem faltou foi a prova (forma fechada/ausencia). Sintaxe/argv continuam sem qualifier. */
    if (g_conv_outcome == CONV_OP_REFUSED && g_conv_qualifier != nullptr) {

      copy_capped(g_conv_qualifier, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      if (g_conv_detail_ptr != nullptr) {
        copy_capped(g_conv_detail_ptr, out->conditions, sizeof(out->conditions), NULL_BOOL());
      }
    }
    return SYM_OP_INVALID_ARG;
  }
  /* [DESIG-REPL/feedback do dono] Auto-redução de desigualdade atômica com UMA única variável
   * livre: '2*k+1 > 0' REDUZ para 'k > -1/2' via normalize_linear da lib (dono único
   * internal::linear_form). DISCIPLINA DE APRESENTAÇÃO (lei da casa nas duas direções):
   *   * condições PROVÁVEIS internamente são DESCARGADAS — a base do sinal sai como parte da
   *     JUSTIFICATIVA no qualifier ('regra:normalize_linear(divisor_positivo)'), nunca como AST
   *     crua nem como obrigação pendente ao usuário (o traço de prova registra a descarga);
   *   * o canal 'condicoes' só publicaria obrigações genuinamente não-demonstradas — e toda rota
   *     de aceitação desta regra as establish POR CONSTRUÇÃO (recusa nomeada caso contrário),
   *     portanto aqui ele fica VAZIO por design;
   *   * recusa da regra ⇒ forma ORIGINAL honesta preservada (nunca inversão/palpite silencioso). */
  {
    InequalityConstraint constraint;
    if (constraint_from_expression(e, &constraint)) {
      std::vector<Expression> symbols;
      if (constraint.lhs) collect_free_symbols(*constraint.lhs, symbols);
      if (constraint.rhs) collect_free_symbols(*constraint.rhs, symbols);
      if (symbols.empty()) {
        /* [L-G2G3] Relação FECHADA (1<2, 2>1, 1<1...): veredito exato via
         * verify_relation da lib (camada ℚ), publicado na convenção do `==`
         * ('verdadeiro'/'falso' + qualifier 'decidido'). Undecided ⇒ cai no
         * caminho histórico (relação preservada, nunca palpite). */
        const RelationWitness witness = verify_relation(e, {});
        if (witness.verdict == RelationVerdict::True_) {
          copy_capped("verdadeiro", out->text, sizeof(out->text), NULL_BOOL());
          copy_capped("decidido", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
          out->n_entries = 1;
          out->exact = true;
          return SYM_OP_OK;
        }
        if (witness.verdict == RelationVerdict::False_) {
          copy_capped("falso", out->text, sizeof(out->text), NULL_BOOL());
          copy_capped("decidido", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
          out->n_entries = 1;
          out->exact = true;
          return SYM_OP_OK;
        }
      }
      if (!symbols.empty()) {
        /* [DESIG-REPL] Escolha DA DESCONHECIDA entre os símbolos livres: parâmetros legítimos
         * moram nos coeficientes ('k*a+1': isola k sob hipótese sobre a; wrt a o sinal de k é
         * desconhecido ⇒ recusa), então testamos CADA candidato via normalize_linear e só
         * publicamos quando EXATAMENTE UM reduz (ambiguidade real, ex. 'x > y', onde dois
         * candidatos reduzem => recusa nomeada 'variable_ambiguous'; nenhum => forma original
         * honesta preservada — ausência ≠ palpite). Ordem determinística: structural_order. */
        std::stable_sort(symbols.begin(), symbols.end(),
                         [](const Expression& l, const Expression& r) {
                           return structural_order(l, r) < 0;
                         });
        bool any_success = false;
        bool ambiguous = false;   // dois candidatos reduzem: NÃO adivinhamos qual publicar
        RuleOutcome chosen;
        for (const Expression& candidate : symbols) {
          const RuleOutcome outcome = normalize_linear(constraint, candidate, eval_hypotheses);
          if (outcome.ok() && !outcome.result.constraints.empty()) {
            if (any_success) {
              ambiguous = true;
              break;
            }
            any_success = true;
            chosen = outcome;
          }
        }
        if (any_success && !ambiguous) {
          const auto converted = constraint_to_expression(chosen.result.constraints[0]);
          if (!converted) return SYM_OP_NOT_SUPPORTED;
          e = *converted;
          if (chosen.rule != nullptr && chosen.sign_basis != nullptr) {
            /* [DESIG-PROVA/arbitragem final do dono] A trilha da prova sai NO CANAL CONDITIONS,
             * em português legível (nomes de regra em literal canônico; base do sinal escrita):
             *   'regra:normalize_linear; divide pelo lider preserva o sentido ...; condicao discharged'
             * A SESSÃO supime este canal no modo padrão de resultados EVAL (saída limpa — só
             * obrigações genuínas aparecem no default); o verbo 'verbose on' expõe a trilha.
             * Semântica idêntica nos dois modos (só verbosidade de fronteira muda). */
            std::string justification = std::string("regra:") + chosen.rule;
            justification += "; ";
            const std::string basis = chosen.sign_basis;
            if (basis == "divisor_positivo") {
              justification += "divide pelo lider positivo preserva o sentido";
            } else if (basis == "divisor_negativo_inverteu") {
              justification += "divide pelo lider negativo e INVERTE o sentido";
            } else if (basis == "sinal_via_hipotese") {
              justification += "sinal do lider estabelecido pela hipotese declarada";
            } else {
              justification += "sinal do lider demonstrado internamente";
            }
            justification += "; condicao discharged por prova interna (traço consultavel via trace)";
            copy_capped(justification, out->conditions, sizeof(out->conditions), NULL_BOOL());
          }
        }
      }
    }
  }
  g_propagation_error = 0.0;
  e = fold_numeric_subtrees(e); /* [REPL-EVAL/FOLD] '1+1' -> 2 (só subárvores numéricas fechadas) */
  if (g_propagation_error > 0.0) {
    char err_cond[64];
    std::snprintf(err_cond, sizeof(err_cond), "%s erro_propagado:<=%.1e",
                  out->conditions[0] == '\0' ? "" : "\n", g_propagation_error);
    /* out pode vir sem zero (chamador da sessao): usa-se apenas o tamanho
     * real das condicoes ja publicadas, medido por strlen. */
    size_t cur = 0;
    while (cur < sizeof(out->conditions) - 1u && out->conditions[cur] != '\0') cur++;
    if (cur < sizeof(out->conditions) - 1u) {
      std::strncpy(out->conditions + cur, err_cond, sizeof(out->conditions) - 1u - cur);
      out->conditions[sizeof(out->conditions) - 1u] = '\0';
    }
  }
  out->n_entries = 1;
  /* [FASE-ALGEBRAICA] rótulo fiel: valor APROXIMADO (direto ou dentro de contêiner) que atravessa
   * a rota EXPRESSÃO nunca pode ser exibido como [exato] — regra da trindade. */
  out->exact = !carries_approximate(e);
  out->approximate = carries_approximate(e);
  if (!expr_to_text(e, out, &too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  return SYM_OP_OK;
}

sm_status op_diff(const char* const* argv, int argc, sm_result* out) {
  Expression f, x;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  long order = 1;
  Expression result;
  if (argc < 2 || argc > 3) {
    return SYM_OP_INVALID_ARG;
  }
  if (!text_to_expr(argv[0], &f, &cat) || !text_to_expr(argv[1], &x, &cat)) {
    return SYM_OP_INVALID_ARG;
  }
  if (const auto var_refusal = unbound_variable_refusal(x)) {
    copy_capped(*var_refusal, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  if (argc == 3) {
    /* Ordem via parse_int_slot (ponto único de slots inteiros textuais). */
    long long order_ll = 0;
    if (!parse_int_slot(argv[2], 1, &order_ll)) {
      /* [UIW/G1] PARIDADE CMD≡expressão do literal já público da forma-expressão
       * (diff_order_not_positive_int): 'diff(x,x,x)' caía CRU aqui (recusa SEM qualifier —
       * audit §6 mediu esta classe; pin characterize 330_pin_sprint0_diff_xxx), enquanto
       * eval(diff(x,x,x)) já publicava o nome. A causa tipada vive na BORDA (a lib não expõe
       * canal próprio para argumento-de-ordem não-inteiro — pedido registrado no anti-bloqueio
       * evidence/uiW_progress.md); o literal é o MESMO das duas portas, append-only ≤ MAX_QUAL(64). */
      copy_capped("diff_order_not_positive_int", out->qualifier, sizeof(out->qualifier),
                  NULL_BOOL());
      return SYM_OP_INVALID_ARG;
    }
    order = static_cast<long>(order_ll);
  }
  /* [SER-CROSS-D] diff(taylor(f,x,x0,n), x, ordem): a
   * série é SeriesData, não Expression — derivada termo-a-termo via differentiate_series
   * (lib). Detectado no AST de argv[0]; série em outra variável segue a rota genérica. */
  {
    sm_parse_ctx sctx;
    memset(&sctx, 0, sizeof(sctx));
    const sm_u16 sroot = sm_parse(&sctx, argv[0]);
    if (sroot != (sm_u16)-1 && sctx.nodes[sroot].kind == SYM_N_FN) {
      const sm_node& call = sctx.nodes[sroot];
      const std::string fn_name(sctx.src + call.text_off, call.text_len);
      if (fn_name == "taylor") {
        if (call.n_kids == 4u) {
          std::vector<Expression> parts;
          bool ok = true;
          for (unsigned i = 0; i < call.n_kids; ++i) {
            Expression e;
            if (!convert(sctx, sctx.kids[call.kids_off + i], &e)) { ok = false; break; }
            parts.push_back(e);
          }
          if (ok && expr_equal(parts[1], x)) {
            long n = 0;
            const bool order_ok = conv_int_arg(parts[3], 1, &n);
            if (!order_ok) {
              copy_capped("taylor_order_not_positive_int", out->qualifier,
                          sizeof(out->qualifier), NULL_BOOL());
              return SYM_OP_INVALID_ARG;
            }
            /* [DIFF/DECLARED] sub-rota taylor: restaura f(x) demotado a
             * header (mesmo conserto do op_taylor) antes de series(). */
            SeriesData data = series(restore_declared_for_solve(parts[0], std::vector<Expression>{parts[1]}),
                                     parts[1], n, parts[2]);
            for (long step = 0; step < order; ++step) {
              data = differentiate_series(data);
              if (data.failure != FailureKind::None || data.expression.is_null()) {
                copy_capped("series_differentiate_absent", out->qualifier,
                            sizeof(out->qualifier), NULL_BOOL());
                return SYM_OP_NOT_SUPPORTED;
              }
            }
            out->n_entries = 1;
            out->exact = true;
            if (!expr_to_text(data.expression, out, &too_big)) return SYM_OP_RESOURCE_LIMIT;
            return SYM_OP_OK;
          }
        }
      }
    }
  }

    /* [D-ZERO-BLINDAGEM] mesmo critério/literal do gate da forma-expressão (paridade):
     * derivar símbolo livre puro vira recusa acionável, nunca zero silencioso; símbolo
     * DECLARADO na sessão expõe o nó FORMAL derivative(f,{ordem}) (refinamento do dono —
     * estrutura verdadeira a publicar, não ausência). */
    if (f.type() == identity_of(AtomicNodeType::Symbol)) {
      if (declared_function_name(f)) {
        /* [DECL-FIRST/F2] símbolo declarado COM variável segue pela via lib (decisão vem da
         * hypothesis FunctionOf — paridade dos gates); sem variável: nó local legítimo. */
        const char* rsn1 = nullptr;
        bool cov1 = false;
        Expression ext1;
        if (declared_hypothesized_diff(f, x, order, &ext1, &rsn1, &cov1) && cov1) {
          if (!expr_to_text(ext1, out, &too_big)) return SYM_OP_RESOURCE_LIMIT;
          out->exact = true; /* resultado da lib sob FunctionOf */
          out->n_entries = 1;
          return SYM_OP_OK;
        }
        if (cov1) {
          copy_capped(rsn1 != nullptr ? rsn1 : "differentiate_absent",
                      out->qualifier, sizeof(out->qualifier), NULL_BOOL());
          return SYM_OP_NOT_SUPPORTED;
        }
        Expression formal = derivative_term(f, {order});
        if (!expr_to_text(formal, out, &too_big)) {
          return SYM_OP_RESOURCE_LIMIT; /* overflow já nomeado em expr_to_text (canal TEXTCAP) */
        }
        out->exact = true; /* a ESTRUTURA é exata por construção (nó formal publicado como tal) */
        out->n_entries = 1;
        return SYM_OP_OK;
      }
      copy_capped("function_status_undeclared", out->qualifier, sizeof(out->qualifier),
                  NULL_BOOL());
      return SYM_OP_NOT_SUPPORTED;
    }
    /* [DECL-FIRST/F2] paridade dos três gates: via lib com hypotheses explícitas;construction
       * local só p/ declarações antigas sem variável (compat retroativa). */
    {
      const char* rsn = nullptr;
      bool covered = false;
      Expression ext;
      if (declared_hypothesized_diff(f, x, order, &ext, &rsn, &covered)) {
        if (!expr_to_text(ext, out, &too_big)) return SYM_OP_RESOURCE_LIMIT;
        out->exact = true; /* resultado da lib sob FunctionOf: resíduo-provado pela face */
        out->n_entries = 1;
        return SYM_OP_OK;
      }
      if (!covered && formal_differentiation_extend(f, order, x, &ext)) {
        if (!expr_to_text(ext, out, &too_big)) return SYM_OP_RESOURCE_LIMIT;
        out->exact = true; /* ESTRUTURA exata por construção */
        out->n_entries = 1;
        return SYM_OP_OK;
      }
      if (rsn != nullptr) {
        copy_capped(rsn, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
        return SYM_OP_NOT_SUPPORTED;
      }
    }
    const Result<Expression> diff_result = differentiate(f, x, order);
    if (!ok(diff_result)) {
      /* differentiate devolve Error (ex.: abs/sign/floor fora das regras): recusa
       * nomeada, nunca value_of sobre Error (trap) nem o antigo is_null() morto. */
      const Error& err = error_of(diff_result);
      if (err.kind == FailureKind::InvalidArgument) {
        copy_capped("diff_invalid_argument", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
        return SYM_OP_INVALID_ARG;
      }
      copy_capped("differentiate_absent", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      return SYM_OP_NOT_SUPPORTED;
    }
    result = normalize_basic(value_of(diff_result));
  out->n_entries = 1;
  out->exact = true;
  if (result.is_null()) {
    return SYM_OP_ABSENT;
  }
  if (!expr_to_text(result, out, &too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  return SYM_OP_OK;
}

sm_status integrate_one(const IntegrationResult& r, sm_result* out, bool* too_big) {
  sm_status fs = map_failure(r.failure);
  if (fs != SYM_OP_OK) {
    /* [DEFNAMED] A recusa passa a carregar o PORQUÊ: antes este ramo devolvia sem qualifier e a
     * tela mostrava apenas 'operacao nao suportada', igual para limites simbolicos, falta de
     * primitiva verificada ou dominio real nao certificavel. O literal vem do canal tipado da
     * biblioteca (definite_refusal_name); quando a causa ainda nao é classificada (None) nada é
     * publicado — ausencia de nome nao vira texto inventado. */
    if (r.refusal != DefiniteRefusal::None) {
      copy_capped(std::string(definite_refusal_name(r.refusal)), out->qualifier,
                  sizeof(out->qualifier), NULL_BOOL());
    }
    return fs;
  }
  out->n_entries = 1;
  copy_capped(std::string(integration_status_name(r.status)), out->qualifier,
              sizeof(out->qualifier), NULL_BOOL());
  /* [FORMAL] Substituição formal F(b)-F(a) publicada como EXPRESSAO: o rotulo mais específico ganha
   * o canal de qualifier e a pendencia vai nomeada para as condicoes. Motivo: 'conditional-unchecked'
   * sozinho nao diz O que ficou por provar; quem le precisa ver 'formal_substitution' + o dominio real
   * nao provado, em vez de um rotulo generico sobre uma expressao com parametro livre. */
  if (r.refusal == DefiniteRefusal::FormalSubstitutionUnverified) {
    copy_capped(std::string(definite_refusal_name(r.refusal)), out->qualifier,
                sizeof(out->qualifier), NULL_BOOL());
  }
  if (!r.resolved()) {
    return SYM_OP_ABSENT;
  }
  out->exact = (r.status == IntegrationStatus::Closed);
  if (!r.conditions.empty() || r.refusal == DefiniteRefusal::FormalSubstitutionUnverified) {
    std::string conds = format(r.conditions);
    if (r.refusal == DefiniteRefusal::FormalSubstitutionUnverified) {
      if (!conds.empty()) {
        conds += "\n";
      }
      conds += "dominio_real_nao_provedo (substituicao formal; o integrando pode nao ser real na faixa)";
    }
    copy_capped(conds, out->conditions, sizeof(out->conditions), NULL_BOOL());
  }
  if (!expr_to_text(r.value, out, too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  return SYM_OP_OK;
}

/* [ASSUME] Traduz o slot textual de hipoteses ("a>0;b!=0") em Assumptions da biblioteca.
 * Regras desta fatia (registradas para nao virarem magica):
 *   'nome >  rhs'  -> greater(nome, rhs)     ('rhs' == 0 vira positive(), forma mais forte do vocabulario)
 *   'nome <  rhs'  -> less(nome, rhs)
 *   'nome != rhs'  -> nonzero(nome)          (rhs precisa ser 0; outra forma ainda nao é vocabulário)
 * Qualquer outra coisa devolve false e a porta recusa pelo canal NOMEADO de entrada invalida:
 * hipotese mal escrita nunca e ignorada em silencio. */
bool parse_assume_spec(const char* spec, Assumptions* out) {
  std::vector<Assumption> items;
  const char* p = spec;
  while (*p != '\0') {
    const char* semi = p;
    while (*semi != '\0' && *semi != ';') {
      semi++;
    }
    std::string one(p, semi);
    /* localiza o operador dentro do fragmento */
    size_t op_pos = std::string::npos;
    size_t op_len = 0;
    {
      size_t neq = one.find("!=");
      size_t gt = one.find('>');
      size_t lt = one.find('<');
      if (neq != std::string::npos) {
        op_pos = neq;
        op_len = 2;
      } else if (gt != std::string::npos) {
        op_pos = gt;
        op_len = 1;
      } else if (lt != std::string::npos) {
        op_pos = lt;
        op_len = 1;
      }
    }
    if (op_pos == std::string::npos) {
      return false;
    }
    std::string lhs = one.substr(0, op_pos);
    std::string rhs = one.substr(op_pos + op_len);
    auto trim = [](std::string& t) {
      size_t b = t.find_first_not_of(" 	");
      size_t e = t.find_last_not_of(" 	");
      t = (b == std::string::npos) ? std::string() : t.substr(b, e - b + 1);
    };
    trim(lhs);
    trim(rhs);
    Expression l, r;
    sm_err_cat cat = SYM_ERR_NONE;
    if (lhs.empty() || rhs.empty() || !text_to_expr(lhs.c_str(), &l, &cat) ||
        !text_to_expr(rhs.c_str(), &r, &cat)) {
      return false;
    }
    if (op_len == 2) {
      Rational zero(0);
      const auto rz = r.try_rational();
      if (rz.has_value() && rz->is_zero()) {
        items.push_back(nonzero(l));
      } else {
        return false; /* '!= expressao' fora do vocabulario desta fatia: recusa nomeada */
      }
    } else if (one[op_pos] == '>') {
      const auto rz = r.try_rational();
      if (rz.has_value() && rz->is_zero()) {
        items.push_back(positive(l));
      } else {
        items.push_back(greater(l, r));
      }
    } else {
      items.push_back(less(l, r));
    }
    p = (*semi == '\0') ? semi : semi + 1;
  }
  if (items.empty()) {
    return false;
  }
  /* Assumptions é imutavel por contrato (nada de add()): a atribuicao por MOVES o vector coletado
   * para o parametro de saida — uma única via, sem destruir/reconstruir na mão. */
  *out = Assumptions(std::move(items));
  return true;
}

sm_status op_integrate(const char* const* argv, int argc, sm_result* out) {
  Expression f, x;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  /* [ASSUME] Contrato de argc desta porta, DOCUMENTADO e fechado:
   *   2 -> integrate(f,x)                                   sem hipoteses
   *   3 -> integrate(f,x,@spec)                             COM hipoteses (slot extra)
   *   4 -> integrate_definite(f,x,lo,hi)                    sem hipoteses
   *   5 -> integrate_definite(f,x,lo,hi,@spec)              COM hipoteses
   * Qualquer outro argc (ou spec mal formado) cai no canal nomeado de entrada invalida — nunca
   * leitura alem do contrato nem silencio sobre argumento ignorado (heranca direta do SHC-221).
   * [UIW/G2/E6] FORMA-RANGES-LISTA (superfície E6; docs ui/docs/grammar.md): quando Algum
   * argumento após f começa com '[', a porta troca para o modo ranges (R1 listas [v,lo,hi] ou
   * R2 pares var+[lo,hi]) ANTES do contrato legacy — as formas antiguas (sem '[') seguem
   * BYTE-A-BYTE. Slot '@spec' NÃO existe no modo ranges (forma inválida nomeada). */
  bool any_list_arg = false;
  for (int i = 1; i < argc; i++) {
    if (argv[i][0] == '[') { any_list_arg = true; break; }
  }
  if (any_list_arg) {
    std::vector<Expression> parsed;
    for (int i = 1; i < argc; i++) {
      Expression a;
      if (!text_to_expr(argv[i], &a, &cat)) {
        copy_capped("intg_range_shape_invalid", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
        return SYM_OP_INVALID_ARG;
      }
      parsed.push_back(a);
    }
    std::vector<IteratedRange> ranges;
    const char* shape_refusal = nullptr;
    if (!conv_ranges_from_call_args(parsed, &ranges, &shape_refusal)) {
      copy_capped(shape_refusal != nullptr ? shape_refusal : "intg_range_shape_invalid",
                  out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      return SYM_OP_INVALID_ARG;
    }
    Expression body;
    if (!text_to_expr(argv[0], &body, &cat)) {
      return SYM_OP_INVALID_ARG;
    }
    /* [INTG/DECLARED] A sessão normaliza f(x) -> header f; restaura as
     * aplicações declaradas antes de integrar (sem isto, intg(a*x - f(x), x)
     * publicava -f*x + C tratando f(x) como constante). */
    {
      std::vector<Expression> range_vars;
      for (const IteratedRange& r : ranges) range_vars.push_back(r.variable);
      body = restore_declared_for_solve(body, range_vars);
    }
    IntegrateOptions opts;
    opts.domain = AntiderivativeDomain::Real;   /* mesma política das faces irmãs ([QUAD-PARAM/2a]) */

      /* UMA faixa ⇒ integrate_definite: mesma paridade da forma-expressão com a forma legacy
       * plana (gate de bordas simbólicas idêntico; ver nota na rota expressão). */
      IntegrationResult r =
          ranges.size() == 1u ? integrate_definite(body, ranges[0], Assumptions(), opts)
                              : integrate_iterated(body, ranges, Assumptions(), opts);
      /* lista de dependência INVERTIDA: recusa nomeada com o literal VERBATIM da lib em vez do
       * valor condicional mudo (E6 §5.2 pediu exatamente este diagnóstico; parity CMD≡expr). */
      if (r.resolved() && r.refusal == IntegrationRefusal::IterRangeInverted) {
        copy_capped(integration_refusal_name(r.refusal), out->qualifier, sizeof(out->qualifier),
                    NULL_BOOL());
        return SYM_OP_NOT_SUPPORTED;
      }
      return integrate_one(r, out, &too_big);
  }
  if (argc < 2 || argc > 5) {
    return SYM_OP_INVALID_ARG;
  }
  Assumptions assumed;
  bool have_assumptions = false;
  if (argc == 3 || argc == 5) {
    if (!parse_assume_spec(argv[argc - 1], &assumed)) {
      return SYM_OP_INVALID_ARG;
    }
    have_assumptions = true;
    (void)have_assumptions;
  }
  if (!text_to_expr(argv[0], &f, &cat) || !text_to_expr(argv[1], &x, &cat)) {
    return SYM_OP_INVALID_ARG;
  }
  if (const auto var_refusal = unbound_variable_refusal(x)) {
    copy_capped(*var_refusal, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  /* [INTG/DECLARED] Restaura f(x) demotado a header f pela sessão (mesmo
   * conserto do solve): sem isto, intg(a*x - f(x), x) publicava -f*x + C. */
  f = restore_declared_for_solve(f, std::vector<Expression>{x});

    if (argc == 2 || argc == 3) {
      /* [QUAD-PARAM/2a] DOMINIO declarado pelo chamador: a interface smu e uma interface REAL — as
       * mensagens falam de dominio real, e o canal Assumptions carrega os sinais. O default da
       * biblioteca e Complex, o que deixava invisiveis todas as linhas gated em Real (DEC-29 e a
       * linha nova de radical). Declarar aqui e decisão deste chamador, nao da biblioteca: nenhum
       * resultado existente mudou (medido: lote de 14 integrais byte-idêntico antes/depois). */
      IntegrateOptions opts;
      opts.domain = AntiderivativeDomain::Real;
      return integrate_one(integrate(f, x, assumed, opts), out, &too_big);
    }
    // [SHC-221 / BATCH-ui-fixes member 1] Bound argument consumption by argc AT THE DOOR: the
    // former code read argv[3] whenever argc > 2, so an argc==3 call consumed an UNINITIALIZED
    // POINTER beyond the array (canary proof: the published value depended on the garbage slot).
    // Arity 3 is not a documented form (intg(f,x) indefinite or intg(f,x,a,b) definite); it now
    // refuses with the named invalid-input channel instead of reading past the contract.
    if (argc != 4 && argc != 5) {
      return SYM_OP_INVALID_ARG;
    }
    Expression lo, hi;
    if (!text_to_expr(argv[2], &lo, &cat) || !text_to_expr(argv[3], &hi, &cat)) {
      return SYM_OP_INVALID_ARG;
    }
    IteratedRange range{x, lo, hi};
    /* [QUAD-PARAM/2a] Mesmo dominio declarado na face indefinida: as duas faces precisam concordar,
     * senão intg(f,x) e intg(f,x,lo,hi) responderiam com politicas diferentes para o mesmo integrando. */
    IntegrateOptions opts;
    opts.domain = AntiderivativeDomain::Real;
    return integrate_one(integrate_definite(f, range, assumed, opts), out, &too_big);
}

/* ======================= [DSOLVE/D] sintaxe D(f,x[,n]) e rota por equação =====================
 * Arbitragem do dono: D(f(x),x) é a PRIMEIRA derivada formal; D(f,x,n) é a enésima. O parser admite o
 * nome no catálogo (fecha nomes por tabela) e a conversão produz o NÓ DE DERIVAÇÃO da biblioteca via
 * derivative_term — nunca um valor calculado: numa EDO a derivada da dependente é FORMAL até a classe
 * ser resolvida, e avaliá-la aqui a zeraria, destruindo exatamente a estrutura que o classificador
 * consome. Quem quer valor computado continua tendo diff(), que é a rota de derivação de verdade.
 */
bool contains_symbol_of(const Expression& expr, const Expression& target) {
  if (expr.is_null() || target.is_null()) return false;
  if (expr.type() == identity_of(AtomicNodeType::Symbol) && target.type() == identity_of(AtomicNodeType::Symbol) &&
      expr.symbol_identity() == target.symbol_identity()) {
    return true;
  }
  for (const auto& arg : expr.args()) {
    if (contains_symbol_of(arg, target)) return true;
  }
  return false;
}

/* [P0/ode] free_side_of migrou para a lib (ode_classify_negated_free_side). */

sm_status op_limit(const char* const* argv, int argc, sm_result* out) {
  Expression f, x, at;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  LimitResult r;
  /* [DESIG-REPL/b2-audit] argc 3..4: slot OPCIONAL de direção lateral na convenção Wolfram
   * registrada em limit.hpp ('direcao por cima/por baixo codificada como -1/+1'):
   *   -1 = pela ESQUERDA (x -> a-, FromBelow); +1 = pela DIREITA (x -> a+, FromAbove);
   *    0 = bilateral EXPLÍCITO (idêntico ao argc==3 histórico — goldens intactos).
   * Sem lib-change: Direction{}/LimitPoint já são face pública; a borda só transporte-a. */
  if (argc != 3 && argc != 4) {
    return SYM_OP_INVALID_ARG;
  }
  Direction direction; /* default TwoSided: rota histórica byte-idêntica */
  if (argc == 4) {
    long long dir_ll = 0;
    if (!parse_int_slot(argv[3], -1, &dir_ll) || dir_ll > 1) {
      copy_capped("limit_direction_invalid", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      return SYM_OP_INVALID_ARG;
    }
    const long dir = static_cast<long>(dir_ll);
    if (dir < 0) {
      direction.kind = DirectionKind::FromBelow;
    } else if (dir > 0) {
      direction.kind = DirectionKind::FromAbove;
    }
  }
  if (!text_to_expr(argv[0], &f, &cat) || !text_to_expr(argv[1], &x, &cat) ||
      !text_to_expr(argv[2], &at, &cat)) {
    return SYM_OP_INVALID_ARG;
  }
  if (const auto var_refusal = unbound_variable_refusal(x)) {
    copy_capped(*var_refusal, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }

    /* [LIM/DECLARED] A sessão normaliza f(x) -> header f; restaura as
     * aplicações declaradas antes de limit (sem isto, lim(f(x),x,0) publicava
     * f, tratando f(x) como constante). Excluída a variável do limite. */
    f = restore_declared_for_solve(f, std::vector<Expression>{x});
    r = limit(f, limit_point(x, at, direction));
  out->n_entries = 1;
  copy_capped(std::string(limit_status_name(r.status)), out->qualifier,
              sizeof(out->qualifier), NULL_BOOL());
  {
    sm_status fs = map_failure(r.failure);
    if (fs != SYM_OP_OK) {
      return fs;
    }
  }
  if (!r.resolved()) {
    return SYM_OP_ABSENT; /* ausencia OU DoesNotExist: canal de ausencia fiel */
  }
  out->exact = (r.status == LimitStatus::Exists);
  if (!r.conditions.empty()) {
    std::string conds = format(r.conditions);
    copy_capped(conds, out->conditions, sizeof(out->conditions), NULL_BOOL());
  }
  if (!expr_to_text(r.value, out, &too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  return SYM_OP_OK;
}

sm_status op_taylor(const char* const* argv, int argc, sm_result* out) {
  Expression f, x, at;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  if (argc != 4) {
    return SYM_OP_INVALID_ARG;
  }
  if (!text_to_expr(argv[0], &f, &cat) || !text_to_expr(argv[1], &x, &cat) ||
      !text_to_expr(argv[2], &at, &cat)) {
    return SYM_OP_INVALID_ARG;
  }
  if (const auto var_refusal = unbound_variable_refusal(x)) {
    copy_capped(*var_refusal, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  {
    /* Ordem via parse_int_slot (ponto único de slots inteiros textuais). */
    long long n_ll = 0;
    if (!parse_int_slot(argv[3], 1, &n_ll)) {
      /* Paridade CMD≡expressão: ordem simbólica ('n') ou <1 cai no MESMO literal da
       * rota de expressão (taylor_order_not_positive_int) — a lib só aceita ordem
       * inteira literal (long long); ordem simbólica é ausência nomeada, não palpite. */
      copy_capped("taylor_order_not_positive_int", out->qualifier, sizeof(out->qualifier),
                  NULL_BOOL());
      return SYM_OP_INVALID_ARG;
    }
    const long n = static_cast<long>(n_ll);

      /* [TAYLOR/DECLARED] A sessão normaliza f(x) -> header f; restaura as
       * aplicações declaradas antes de series(). Excluída a variável. */
      f = restore_declared_for_solve(f, std::vector<Expression>{x});
      SeriesData data = series(f, x, n, at);
      /* data.expression, NÃO normal_series: o resíduo O((x−x0)^n) é parte da série
       * (sem ele a saída fingiria igualdade exata). normal_series é para consumo
       * interno (integrate_series/series_coefficient). */
      Expression poly = data.expression;
      out->n_entries = 1;
      out->exact = true;
      if (poly.is_null()) {
        return SYM_OP_ABSENT;
      }
      if (!expr_to_text(poly, out, &too_big)) {
        return SYM_OP_RESOURCE_LIMIT;
      }
  }
  return SYM_OP_OK;
}

/* sum(termo,idx,inf,sup) / product(fator,idx,inf,sup): SIMBÓLICO (evaluate_sum /
 * evaluate_product). Resolvido → forma fechada; preservado → o nó Sum/Product
 * devolvido tal qual (ausência honesta, qualifier 'unevaluated'); divergente →
 * recusa nomeada. Nunca expande milhares de termos. */
static sm_status publish_symbolic_range(const Expression& value, bool preserved, sm_result* out) {
  bool too_big = false;
  out->n_entries = 1;
  out->exact = true;
  if (value.is_null()) return SYM_OP_ABSENT;
  if (!expr_to_text(value, out, &too_big)) return SYM_OP_RESOURCE_LIMIT;
  if (preserved) copy_capped("unevaluated", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
  return SYM_OP_OK;
}

sm_status op_sum_product(const char* const* argv, int argc, sm_result* out, bool is_product) {
  if (argc != 4) return SYM_OP_INVALID_ARG;
  Expression term, index, first, last;
  sm_err_cat cat = SYM_ERR_NONE;
  if (!text_to_expr(argv[0], &term, &cat) || !text_to_expr(argv[1], &index, &cat) ||
      !text_to_expr(argv[2], &first, &cat) || !text_to_expr(argv[3], &last, &cat))
    return SYM_OP_INVALID_ARG;
  if (const auto var_refusal = unbound_variable_refusal(index)) {
    copy_capped(*var_refusal, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  /* [SUM/DECLARED] A sessão normaliza f(x) -> header f; restaura as
   * aplicações declaradas antes de evaluate_sum/evaluate_product (sem isto,
   * sum(f(x),x,1,3) publicava 3*f). Excluído o índice. */
  term = restore_declared_for_solve(term, std::vector<Expression>{index});

    if (is_product) {
      const ProductOutcome r = evaluate_product(term, index, first, last);
      if (r.resolved()) return publish_symbolic_range(r.value, false, out);
      if (r.preserved()) return publish_symbolic_range(r.value, true, out);
      return SYM_OP_NOT_SUPPORTED;
    }
    const SumOutcome r = evaluate_sum(term, index, first, last);
    if (r.resolved()) return publish_symbolic_range(r.value, false, out);
    if (r.preserved()) return publish_symbolic_range(r.value, true, out);
    copy_capped("sum_divergent", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_NOT_SUPPORTED;
}

static sm_status emit_frontier_report(const FrontierReport& rep, sm_result* out) {
  bool too_big = false;
  out->n_entries = 1;
  out->exact = true;
  if (rep.failed()) {
    sm_status fs = map_failure(rep.failure);
    if (rep.reason != FailureDetail::None) {
      copy_capped(std::string(failure_detail_name(rep.reason)), out->qualifier,
                  sizeof(out->qualifier), NULL_BOOL());
    }
    return fs; /* .expression sob recusa ecoa a ENTRADA: jamais e resultado */
  }
  if (rep.expression.is_null()) {
    return SYM_OP_ABSENT;
  }
  if (!expr_to_text(rep.expression, out, &too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  return SYM_OP_OK;
}

template <typename Fn>
sm_status run_frontier_report(Fn fn, const char* text_arg, sm_result* out) {
  Expression e;
  sm_err_cat cat = SYM_ERR_NONE;
  FrontierReport rep;
  if (!text_to_expr(text_arg, &e, &cat)) {
    return SYM_OP_INVALID_ARG;
  }

    rep = fn(e);
  return emit_frontier_report(rep, out);
}

/* [EXPAND-SIMPLIFY] Slot opcional de hipóteses injetado pela sessão (mesmo
 * transporte do intg): argc==1 -> Assumptions{}; argc==2 -> parse_assume_spec
 * do argv[1] (spec mal escrita recusa, nunca é ignorada). */
bool optional_assumptions(const char* const* argv, int argc, Assumptions* out) {
  *out = Assumptions();
  if (argc == 1) return true;
  if (argc != 2) return false;
  return parse_assume_spec(argv[1], out);
}

template <typename Fn>
sm_status run_frontier_report_hyps(Fn fn, const char* const* argv, int argc, sm_result* out,
                                   bool computed_deriv_mode = false) {
  Expression e;
  sm_err_cat cat = SYM_ERR_NONE;
  Assumptions hyps;
  /* [D-SIMPLIFY] portas simplify/full_simplify convertem com D calculado. */
  const bool prev_deriv_mode = g_derivative_computed_mode;
  if (computed_deriv_mode) g_derivative_computed_mode = true;
  const bool converted = text_to_expr(argv[0], &e, &cat);
  g_derivative_computed_mode = prev_deriv_mode;
  if (!converted || !optional_assumptions(argv, argc, &hyps)) {
    return SYM_OP_INVALID_ARG;
  }

    return emit_frontier_report(fn(e, hyps), out);
}

template <typename Fn>
sm_status run_pure(Fn fn, const char* text_arg, sm_result* out) {
  Expression e;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  if (!text_to_expr(text_arg, &e, &cat)) return SYM_OP_INVALID_ARG;

    Expression r = fn(e);
    if (r.is_null()) return SYM_OP_ABSENT;
    out->exact = true;
    return expr_to_text(r, out, &too_big) ? SYM_OP_OK : SYM_OP_RESOURCE_LIMIT;
}

template <typename Fn>
sm_status run_pure_hyps(Fn fn, const char* const* argv, int argc, sm_result* out) {
  Expression e;
  sm_err_cat cat = SYM_ERR_NONE;
  Assumptions hyps;
  if (!text_to_expr(argv[0], &e, &cat) || !optional_assumptions(argv, argc, &hyps)) {
    return SYM_OP_INVALID_ARG;
  }
  bool too_big = false;

    Expression r = fn(e, hyps);
    if (r.is_null()) return SYM_OP_ABSENT;
    out->exact = true;
    return expr_to_text(r, out, &too_big) ? SYM_OP_OK : SYM_OP_RESOURCE_LIMIT;
}

/* [NUMV/NOME] A ausência de digitização ganha NOME quando a árvore carrega π/e como constantes
 * simbólicas (missão repl-expand item 4: semântica nomeada honesta). MEDIDO (evidence/probe_pi.cpp):
 * n_value(pi,n)/n_value(e,n) devolvem BoundKind::Unknown — contrato de numeric/value.hpp exige
 * AUSÊNCIA fora da aritmética exata em Q; fabricar dígitos nesta borda seria aproximação
 * silenciosa proibida. O nome diz POR QUE não há número, sem afirmar mais do que a lib garante;
 * expressões exatas racionais (numv(1/3), corpus 33) seguem com qualificador vazio — a causa
 * ali é outra (o motor devolve o próprio valor) e não se inventa nome para ela aqui.
 * [TRANSCENDENTES/atualização] op_numeric agora ANTECEDE esta recusa com a digitização DA LIB
 * (transcendental_digits): π/e BRUTOS publicam aproximação rotulada; o nome histórico sobrevive
 * SOMENTE nas formas compostas ([ADIADO] docs/transcendentes_digitados.md §4) e na rota
 * expressão aninhada ('1+numv(pi)', pin em test_universal_expr). */
bool carries_symbolic_constant(const Expression& e) {
  if (e.is_null()) return false;
  if (expr_equal(e, pi()) || expr_equal(e, euler())) return true;
  for (const Expression& child : e.args()) {
    if (carries_symbolic_constant(child)) return true;
  }
  return false;
}

/* Valor exato em Q(i): racional puro, I puro, multiplo racional de I,
 * soma de parcelas racionais/imaginarias, ou no Complex com partes racionais. */
bool is_gaussian_rational_expr(const Expression& v) {
  if (v.is_null()) return false;
  if (v.try_rational()) return true;
  if (is_complex_number(v)) {
    const auto re = complex_real_part(v);
    const auto im = complex_imaginary_part(v);
    return re && im && re->try_rational() && im->try_rational();
  }
  if (expr_equal(v, imaginary_unit())) return true;
  if (v.type() == identity_of(AlgebraicNodeType::Mul)) {
    bool saw_i = false;
    for (const Expression& factor : v.args()) {
      if (factor.type() == identity_of(AlgebraicNodeType::Mul)) {
        if (!is_gaussian_rational_expr(factor)) return false;
        continue;
      }
      if (expr_equal(factor, imaginary_unit())) {
        if (saw_i) return false;
        saw_i = true;
      } else if (!factor.try_rational()) {
        return false;
      }
    }
    return saw_i;
  }
  if (v.type() == identity_of(AlgebraicNodeType::Add)) {
    bool any = false;
    for (const Expression& term : v.args()) {
      if (term.type() == identity_of(AlgebraicNodeType::Add)) {
        if (!is_gaussian_rational_expr(term)) return false;
        any = true;
        continue;
      }
      if (term.try_rational() || expr_equal(term, imaginary_unit()) ||
          (term.type() == identity_of(AlgebraicNodeType::Mul) &&
           is_gaussian_rational_expr(term))) {
        any = true;
        continue;
      }
      return false;
    }
    return any;
  }
  return false;
}

/* A entrada menciona a unidade imaginaria 'I' (no Constant, nao Symbol)? */
bool mentions_imaginary_unit(const Expression& e) {
  if (e.is_null()) return false;
  if (expr_equal(e, imaginary_unit())) return true;
  if (is_complex_number(e)) {
    const auto im = complex_imaginary_part(e);
    if (im && !im->try_rational().value_or(Rational{0}).is_zero()) return true;
  }
  for (const Expression& child : e.args())
    if (mentions_imaginary_unit(child)) return true;
  return false;
}

sm_status op_numeric(const char* const* argv, int argc, sm_result* out) {
  Expression e;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  /* [DESIG-REPL/b1-audit] argc 1..2: segundo slot OPCIONAL = dígitos SOLICITADOS
   * (numv(pi,50)); a lib sempre rotulou solicitada-vs-efetiva, então pedir mais do que a
   * máquina representa é honestidade, não erro. <=0/não-inteiro vira recusa nomeada própria
   * da borda (espelho do InvalidDigitsRequest da lib).
   * [SPEC-A4/LN-ALIAS] esta porta serve ALSO 'numeric(e[,N])' — o alias LONGO append-only;
   * numv permanece a forma canônica documentada (mesma porta, mesmo contrato). */
  if (argc < 1 || argc > 2) {
    return SYM_OP_INVALID_ARG;
  }
  long long requested_digits = static_cast<long long>(machine_precision().decimal_digits);
  /* [SPEC-A4/§5-alt-2] procedência VISÍVEL: dígitos explícitos vencem (fonte:explicita); sem
   * eles, o setting da sessão ('precision N') vale e é rotulado (fonte:session) — nunca silêncio;
   * sem nenhum dos dois, o laudo mantém o formato histórico (precisão de trabalho da máquina). */
  const char* digits_fonte = nullptr;
  if (g_precision_setting_digits > 0) {
    requested_digits = g_precision_setting_digits;
    digits_fonte = "session";
  }
  if (argc == 2) {
    long long digits = 0;
    if (!parse_int_slot(argv[1], 1, &digits)) {
      copy_capped("numv_digits_invalid", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      return SYM_OP_INVALID_ARG;
    }
    requested_digits = digits;
    digits_fonte = "explicita";
  }
  if (!text_to_expr(argv[0], &e, &cat)) {
    return SYM_OP_INVALID_ARG;
  }
    /* [NUMV/TRANSCENDENTE] Pedido acima da precisão da máquina para π/e BRUTOS:
     * rota OBRIGATÓRIA pela digitização da lib com os dígitos SOLICITADOS
     * (transcendental_digits, abaixo), nunca pelo atalho de n_evaluate — a
     * efetiva continua limitada pela máquina e rotulada solicitada-vs-efetiva.
     * Racionais/raízes seguem exatamente como antes. */
    const bool force_transcendent =
        requested_digits > static_cast<long long>(machine_working_digits()) &&
        (is_constant_named(e, "pi") || is_constant_named(e, "e"));
    Expression val = force_transcendent ? e : n_evaluate(e);
    out->n_entries = 1;
    /* [P1-a/Lote-2] Trajetória GAUSSIANA genuína: quando o motor real está ausente E a face irmã
     * n_value_complex fecha em Q(i) com parte imaginária NÃO-ZERO, publica o par exato (re/im
     * Rigorous erro zero). Racionais puros seguem pela rota ANTIGA (goldens bit-a-bit: o caso do
     * corpus 33 continua recusando); sem prova segue a ausência tipada de antes — nunca aproximação
     * silenciosa (ausência != palpite). O im_factor_expr abaixo só trata inteiro como unidade:
     * 12/67·I imprime 12/67·I, não 12·I (bug corrigido junto com esta restauração). */
    if (val.is_null() || !is_approximate(val)) {
      const auto gauss_result = n_value_complex(e, 16);
      /* [NUMV/QI-REAL] Resultado real exato de entrada complexa (ex.: I*I -> -1,
       * (1+I)*(1-I) -> 2) tambem fecha por trajetoria exata: a condicao im!=0
       * antiga deixava esses casos cairem em produto_complexo/potencia_inteira
       * aproximados, mesmo com re/im exatos. Racionais puros (sem I) seguem
       * pela rota antiga — goldens preservados. */
      const bool gauss_genuino =
          ok(gauss_result) && value_of(gauss_result).re.trustworthy() &&
          value_of(gauss_result).im.trustworthy() && value_of(gauss_result).re.exact() &&
          value_of(gauss_result).im.exact() &&
          (!value_of(gauss_result).im.value.is_zero() ||
           mentions_imaginary_unit(e));
      if (gauss_genuino) {
        const ComplexApproximation& gauss = value_of(gauss_result);
        Expression pub = complex_point_expr(gauss);
        if (!expr_to_text(pub, out, &too_big)) return SYM_OP_RESOURCE_LIMIT;
        out->exact = gauss.re.exact() && gauss.im.exact();   // rótulo honesto: Rigorous+erro zero em ambos
        out->approximate = false;
        copy_capped("metodo:trajetoria_exata_qi", out->conditions, sizeof(out->conditions), NULL_BOOL());
        return SYM_OP_OK;
      }
    }
    /* [NUMV/EXATO-PRIMEIRO] Tenta o argumento como exato (simplify) antes de
     * qualquer digitalização: sqrt(-1) -> I, sqrt(-4) -> 2*I, formas que
     * n_value_complex não cobre. Se o resultado exato é gaussiano (e o I
     * aparece no resultado ou na entrada), publica-se exato; caso contrário
     * a máquina segue. Racionais sem I seguem à máquina. */
    {
      const Expression exact = simplify(e);
      if (!exact.is_null() && is_gaussian_rational_expr(exact) &&
          (mentions_imaginary_unit(exact) || mentions_imaginary_unit(e))) {
        if (!expr_to_text(exact, out, &too_big)) return SYM_OP_RESOURCE_LIMIT;
        out->exact = true;
        out->approximate = false;
        copy_capped("metodo:trajetoria_exata_qi", out->conditions, sizeof(out->conditions), NULL_BOOL());
        return SYM_OP_OK;
      }
    }
    /* [A4] n_evaluate nulo NÃO é ausência final: o avaliador recursivo numv_eval cobre formas
     * que n_evaluate não fecha (potência fracionária de base negativa/complexa, exp de
     * argumento complexo). Só depois dele falhar a ausência é declarada — antes, sqrt(-1)
     * caía aqui sem sequer tentar o avaliador que já sabia respondê-la. */
    if (val.is_null() || !is_approximate(val)) {
      /* o motor devolveu a propria entrada: nao houve avaliacao numerica.
       * Rotular como aproximado afirmaria mais do que o motor disse. */
      /* [TRANSCENDENTES] R2 do dono (roadmap passo 3): π/e BRUTOS ganham DIGITIZAÇÃO na lib
       * (transcendental_digits), publicada como aproximação ROTULADA — origin no qualifier (visível)
       * e solicitada-vs-efetiva/arredondamento/cota de erro nas condicoes (§4). A promoção
       * silenciosa para [exato] continua PROIBIDA: exact=false por construção. Compostas
       * (pi*pi, 2*pi…) seguem com a recusa nomeada histórica ([ADIADO] documentado). */
      const TranscendentDigits dig = val.is_null()
                                         ? TranscendentDigits{}
                                         : transcendental_digits(val, requested_digits);
      if (dig.available) {
        Expression pub = approximate(dig.value);
        char line_prec[96];
        if (digits_fonte != nullptr) {
          std::snprintf(line_prec, sizeof(line_prec),
                        "precisao:solicitada=%lld;fonte:%s;efetiva=%lld",
                        dig.requested_digits, digits_fonte, dig.effective_digits);
        } else {
          std::snprintf(line_prec, sizeof(line_prec), "precisao:solicitada=%lld;efetiva=%lld",
                        dig.requested_digits, dig.effective_digits);
        }
        char line_err[96];
        std::snprintf(line_err, sizeof(line_err), "erro_acotado:max=%.1e", dig.achieved_error);
        const std::string conds = std::string("metodo:") + dig.method + "\n" + line_prec +
                                  "\narredondamento:" + dig.rounding + "\n" + line_err;
        out->n_entries = 1;
        out->approximate = true;   /* ilha Numeric sempre APROXIMADO na apresentacao */
        out->exact = false;        /* REGRA INEGOCIÁVEL (R3): aprox. jamais publica [exato] */
        copy_capped(numeric_origin_name(dig.origin), out->qualifier, sizeof(out->qualifier),
                    NULL_BOOL());
        copy_capped(conds, out->conditions, sizeof(out->conditions), NULL_BOOL());
        if (!expr_to_text(pub, out, &too_big)) return SYM_OP_RESOURCE_LIMIT;
        return SYM_OP_OK;
      }
      /* [NUMV-DISTRIB] lote pós-revisão (dono: 'numv(x*y)=numv(x)*numv(y)… propriedades
       * distributivas muito simples'): o AVALIADOR RECURSIVO ESTRUTURAL da lib fecha as COMPOSTAS
       * com π/e como aproximação ROTULADA (promoção composition-wise do passo 3: qualquer folha
       * aproximada torna o resultado aproximado — R3 nos dois sentidos nunca promociona).
       * [NUMV-TUDO] decisão do dono (dez/2026): numv é para TUDO avaliável — inclusive o
       * puro-exato (999 -> ~999, 1/2 -> ~0.5): publica-se a trilha DOUBLE de qualquer
       * rec disponível (a trilha exata já é exata por construção; a conversão para double
       * carrega cota de erro e rótulo de máquina-aproximação, sem promoção silenciosa).
       * Só o símbolo livre ganha nome próprio (symbol_not_bound — ausência legítima). */
      const NumvEvaluated rec =
          numv_eval(e, requested_digits);
      if (rec.available && (rec.is_complex || rec.value.to_double().has_value())) {
        Expression pub = rec.is_complex
                             ? complex_number(approximate(rec.complex_re),
                                              approximate(rec.complex_im))
                             : approximate(rec.value.to_double().value_or(0.0));
        char line_prec[96];
        if (digits_fonte != nullptr) {
          std::snprintf(line_prec, sizeof(line_prec),
                        "precisao:solicitada=%lld;fonte:%s;efetiva=%lld",
                        rec.requested_digits, digits_fonte, rec.effective_digits);
        } else {
          std::snprintf(line_prec, sizeof(line_prec), "precisao:solicitada=%lld;efetiva=%lld",
                        rec.requested_digits, rec.effective_digits);
        }
        char line_err[96];
        std::snprintf(line_err, sizeof(line_err), "erro_acotado:max=%.1e", rec.absolute_error_bound);
        const std::string conds = std::string("metodo:") + rec.method + "\n" + line_prec +
                                  "\narredondamento:" + rec.rounding + "\n" + line_err;
        out->n_entries = 1;
        out->approximate = true;   /* ilha Numeric sempre APROXIMADO na apresentacao */
        out->exact = false;        /* REGRA INEGOCIÁVEL (R3): aprox. jamais publica [exato] */
        copy_capped("machine-approximation", out->qualifier, sizeof(out->qualifier),
                    NULL_BOOL());
        copy_capped(conds, out->conditions, sizeof(out->conditions), NULL_BOOL());
        if (!expr_to_text(pub, out, &too_big)) return SYM_OP_RESOURCE_LIMIT;
        return SYM_OP_OK;
      }
      if (!rec.available) {
        /* Ausência com CAUSA NOMEADA POR CASO: o resíduo de <transcendent_not_digitized> encolhe
         * ao que é genuinamente não-numérico — função bloqueando árvore com π/e (motivo via
         * fn_name nas condições); símbolo livre/divisão/expoente têm nomes próprios append-only.
         * Demais formas seguem a recusa histórica SEM qualificador (goldens byte-a-byte). */
        /* [NUMV/I] 'i' minusculo nao e a unidade imaginaria (e 'I'): com simbolo
       * livre 'i' na recusa, a dica aponta a confusao de caso, sem afirmar
       * que o usuario a cometeu — so sugere, como o 'did you mean' do parser. */
      if (rec.refusal == NumvRefusal::SymbolNotBound && contains_symbol_of(e, symbol("i"))) {
        copy_capped(numv_refusal_name(rec.refusal), out->qualifier, sizeof(out->qualifier),
                    NULL_BOOL());
        copy_capped("dica: voce quis dizer 'I' (unidade imaginaria)?", out->conditions,
                    sizeof(out->conditions), NULL_BOOL());
        return SYM_OP_NOT_SUPPORTED;
      }
      if (rec.refusal == NumvRefusal::SymbolNotBound ||
            rec.refusal == NumvRefusal::DivisionByZero ||
            rec.refusal == NumvRefusal::DenominatorNearZero ||
            rec.refusal == NumvRefusal::ExponentBeyondCap ||
            rec.refusal == NumvRefusal::BindingCycle ||
            rec.refusal == NumvRefusal::MagnitudeOutsideDouble ||
            rec.refusal == NumvRefusal::NonIntegerExponent) {
          copy_capped(numv_refusal_name(rec.refusal), out->qualifier, sizeof(out->qualifier),
                      NULL_BOOL());
          return SYM_OP_NOT_SUPPORTED;
        }
        if (rec.refusal == NumvRefusal::FunctionOutsideRoute && carries_symbolic_constant(val) &&
            rec.fn_name != nullptr) {
          /* resíduo REAL do rótulo histórico: transcendente de forma não-numérica (sin(π), exp(π)…) */
          copy_capped("transcendent_not_digitized", out->qualifier, sizeof(out->qualifier),
                      NULL_BOOL());
          const std::string cause = std::string("causa:funcao=") + rec.fn_name;
          copy_capped(cause, out->conditions, sizeof(out->conditions), NULL_BOOL());
          return SYM_OP_NOT_SUPPORTED;
        }
      }
      if (carries_symbolic_constant(val)) {
        /* [NUMV/NOME] π/e simbólicos: a causa tipada viaja no canal qualifier (27+NUL cabe nos 32). */
        copy_capped("transcendent_not_digitized", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      }
      if (val.is_null()) return SYM_OP_ABSENT;   /* [A4] nenhum avaliador fechou: ausência honesta */
      return SYM_OP_NOT_SUPPORTED;
    }
    out->approximate = true; /* ilha Numeric sempre APROXIMADO na apresentacao */
    out->exact = false;
    if (!expr_to_text(val, out, &too_big)) {
      return SYM_OP_RESOURCE_LIMIT;
    }
  return SYM_OP_OK;
}

/* Rational do Approximation vira Expressão exata (Integer→rational: sem perda de precisão). */
Expression approx_to_expr(const Approximation& a) {
  return rational(a.value.numerator(), a.value.denominator());
}

/* Raiz complexa como Expressão publicável: parte real + im·i, com poda de parcelas nulas e
 * coeficiente unitário omitido ('i' em vez de '1*i') — identidades de APRESENTAÇÃO puras, mesma
 * disciplina de deq_drop_zero_terms (o valor já foi decidido pelo motor). */
Expression im_factor_expr(const Approximation& im) {
  if (im.exact() && im.value.is_integer() &&
      im.value.numerator().fits_long_long()) {
    const long long v = im.value.numerator().to_long_long();
    if (v == 1) return imaginary_unit();
    if (v == -1) return make_mul({number(-1), imaginary_unit()});
    return make_mul({number(v), imaginary_unit()});
  }
  return make_mul({approx_to_expr(im), imaginary_unit()});
}

Expression complex_point_expr(const ComplexApproximation& c) {
  std::vector<Expression> parts;
  const bool re_nula = c.re.value.is_zero() && c.re.error.is_zero();
  const bool im_nula = c.im.value.is_zero() && c.im.error.is_zero();
  if (!re_nula) parts.push_back(approx_to_expr(c.re));
  if (!im_nula) parts.push_back(im_factor_expr(c.im));
  if (parts.empty()) return number(0);
  if (parts.size() == 1u) return parts[0];
  return make_add(parts);
}

/* Rótulo honesto do par complexo: [exato] somente quando AMBOS os componentes são Rigorous com
 * erro zero; qualquer outra coisa é [aproximado] (a ilha numérica é aproximada por contrato —
 * mesma regra do op_numeric). */
bool point_is_exact(const ComplexApproximation& c) {
  return c.re.exact() && c.im.exact();
}

sm_status op_roots(const char* const* argv, int argc, sm_result* out) {
  /* Contrato fechado: roots(polinomio, var). Nada de slot extra nesta fatia. */
  if (argc != 2) return SYM_OP_INVALID_ARG;
  Expression poly, var;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  if (!text_to_expr(argv[0], &poly, &cat) || !text_to_expr(argv[1], &var, &cat)) {
    return SYM_OP_INVALID_ARG;
  }
  if (const auto var_refusal = unbound_variable_refusal(var)) {
    copy_capped(*var_refusal, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  RootsResult r;

    /* [ROOTS/DECLARED] restaura f(x) demotado a header f antes de
     * n_roots. Excluída a variável. */
    poly = restore_declared_for_solve(poly, std::vector<Expression>{var});
    r = n_roots(poly, var);
  const sm_status fs = map_failure(r.failure);
  if (fs != SYM_OP_OK) {
    deq_refuse_qualifier(failure_kind_name(r.failure), out);
    return fs;
  }
  if (r.roots.empty()) {
    return SYM_OP_ABSENT; /* nada encontrado sem prova de completude: ausencia honesta */
  }
  /* Linhas de resultado no padrão de op_solve (n_entries + texto '\n'-separado); multiplicidade
   * acima de 1 entra NOMEADA na própria linha — soma das multiplicações == grau é a definição
   * de completude da lib, e quem lê precisa ver a contabilidade. */
  std::string joined;
  bool all_exact = true;
  for (size_t k = 0; k < r.roots.size(); k++) {
    if (k > 0) joined += "\n";
    Expression val = complex_point_expr(r.roots[k]);
    std::size_t need = format_into(val, nullptr, 0);
    std::string piece(need + 1u, '\0');
    format_into(val, piece.data(), piece.size());
    piece.resize(need);
    if (k < r.multiplicities.size() && r.multiplicities[k] > 1) {
      piece += " (mult:" + std::to_string(r.multiplicities[k]) + ")";
    }
    if (joined.size() + piece.size() + 1u > SYM_UI_MAX_TEXT) {
      return SYM_OP_RESOURCE_LIMIT; /* nunca trunca no meio */
    }
    joined += piece;
    if (!point_is_exact(r.roots[k])) all_exact = false;
  }
  out->n_entries = (sm_u16)r.roots.size();
  copy_capped(joined, out->text, sizeof(out->text), &too_big);
  if (too_big) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  out->exact = all_exact;
  out->approximate = !all_exact;
  copy_capped(numeric_status_name(r.status), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
  /* COMPLETUDE é fato matemático do resultado, não apresentação: viaja nomeada nas condicoes
   * (mesmo canal onde dsolve deposita solucoes_singulares — facts do motor nunca somem). */
  copy_capped(std::string("completude:") + (r.complete ? "completa" : "parcial"),
              out->conditions, sizeof(out->conditions), NULL_BOOL());
  return SYM_OP_OK;
}

/* [NSOLVE] Resolucao numerica por Newton sobre a lib (find_root): forma unica
 * (eq, x, inicio) e forma sistema diagonal ([eqs], [vars], [inicios]).
 * Eq aceita funcao (f==0) ou relacao 'a==b' (diagonal_plan da lib converte);
 * inicio nao-racional e' recusa nomeada da lib (find_root_start_not_rational).
 * Sistemas ACOPLADOS ficam fora (gap declarado da lib) — ausencia honesta. */
sm_status op_nsolve(const char* const* argv, int argc, sm_result* out) {
  if (argc != 3) return SYM_OP_INVALID_ARG;
  Expression first, vars_e, starts_e;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  if (!text_to_expr(argv[0], &first, &cat) || !text_to_expr(argv[1], &vars_e, &cat) ||
      !text_to_expr(argv[2], &starts_e, &cat)) {
    return SYM_OP_INVALID_ARG;
  }
  std::vector<Expression> equations;
  std::vector<StartPoint> starts;
  if (is_list(first)) {
    if (!is_list(vars_e) || !is_list(starts_e) || first.args().size() != vars_e.args().size() ||
        first.args().size() != starts_e.args().size() || first.args().empty()) {
      return SYM_OP_INVALID_ARG;
    }
    for (const Expression& eq : first.args()) equations.push_back(eq);
    for (size_t i = 0; i < vars_e.args().size(); i++) {
      if (const auto refusal = unbound_variable_refusal(vars_e.args()[i])) {
        copy_capped(*refusal, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
        return SYM_OP_INVALID_ARG;
      }
      starts.push_back(StartPoint{vars_e.args()[i], starts_e.args()[i]});
    }
  } else {
    if (is_list(vars_e) || is_list(starts_e)) return SYM_OP_INVALID_ARG;
    if (const auto refusal = unbound_variable_refusal(vars_e)) {
      copy_capped(*refusal, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      return SYM_OP_INVALID_ARG;
    }
    equations.push_back(first);
    starts.push_back(StartPoint{vars_e, starts_e});
  }
  FindRootResult r = find_root(equations, starts);
  const sm_status fs = map_failure(r.failure);
  if (fs != SYM_OP_OK) {
    deq_refuse_qualifier(r.reason != FailureDetail::None ? failure_detail_name(r.reason)
                                                         : failure_kind_name(r.failure),
                         out);
    return fs;
  }
  if (r.point.empty()) {
    return SYM_OP_ABSENT; /* sem testemunha: ausencia honesta, nunca zero mudo */
  }
  /* Publicacao: forma unica devolve o valor (como find_root); sistema devolve
   * 'var=valor' por entrada, no padrao do op_solve. */
  std::string joined;
  bool all_exact = true;
  for (size_t k = 0; k < r.point.size(); k++) {
    Expression val = complex_point_expr(r.point[k]);
    std::size_t need = format_into(val, nullptr, 0);
    std::string piece(need + 1u, '\0');
    format_into(val, piece.data(), piece.size());
    piece.resize(need);
    if (!point_is_exact(r.point[k])) all_exact = false;
    if (starts.size() > 1u) {
      if (k > 0) joined += "\n";
      std::size_t vneed = format_into(starts[k].variable, nullptr, 0);
      std::string vname(vneed + 1u, '\0');
      format_into(starts[k].variable, vname.data(), vname.size());
      vname.resize(vneed);
      joined += vname;
      joined += "=";
    } else if (k > 0) {
      joined += "\n";
    }
    joined += piece;
    if (joined.size() + 1u > SYM_UI_MAX_TEXT) return SYM_OP_RESOURCE_LIMIT;
  }
  out->n_entries = (sm_u16)r.point.size();
  copy_capped(joined, out->text, sizeof(out->text), &too_big);
  if (too_big) return SYM_OP_RESOURCE_LIMIT;
  out->exact = all_exact;
  out->approximate = !all_exact;
  copy_capped(numeric_status_name(r.status), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
  copy_capped("metodo:newton", out->conditions, sizeof(out->conditions), NULL_BOOL());
  return SYM_OP_OK;
}

sm_status op_find_root(const char* const* argv, int argc, sm_result* out) {
  /* Contrato fechado: find_root(expr, var, inferior, superior). Bordas PRECISAM ser racionais:
   * a prova da bisseção da casa é racional (mudança de sinal nas bordas + continuidade ⇒ cota
   * rigorosa), então borda simbólica/decimal-exótica cai no canal nomeado de entrada inválida —
   * nunca se chuta um intervalo. Forma estilo Wolfram FindRoot[{f,x,a,b}] transportada com a
   * aridade explícita desta porta. */
  if (argc != 4) return SYM_OP_INVALID_ARG;
  Expression f, var, lo_e, hi_e;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  if (!text_to_expr(argv[0], &f, &cat) || !text_to_expr(argv[1], &var, &cat) ||
      !text_to_expr(argv[2], &lo_e, &cat) || !text_to_expr(argv[3], &hi_e, &cat)) {
    return SYM_OP_INVALID_ARG;
  }
  if (const auto var_refusal = unbound_variable_refusal(var)) {
    copy_capped(*var_refusal, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  const auto lo = expand(lo_e).try_rational();
  const auto hi = expand(hi_e).try_rational();
  if (!lo.has_value() || !hi.has_value()) {
    return SYM_OP_INVALID_ARG; /* borda nao-racional: fora do dominio da prova */
  }
  FindRootResult r;

    /* [FIND_ROOT/DECLARED] restaura f(x) demotado a header f antes de
     * find_root_bracketed. Excluída a variável. */
    f = restore_declared_for_solve(f, std::vector<Expression>{var});
    r = find_root_bracketed(f, var, *lo, *hi);
  const sm_status fs = map_failure(r.failure);
  if (fs != SYM_OP_OK) {
    deq_refuse_qualifier(r.reason != FailureDetail::None ? failure_detail_name(r.reason) : failure_kind_name(r.failure), out);
    return fs;
  }
  if (r.point.empty()) {
    return SYM_OP_ABSENT; /* sem testemunha: ausencia honesta, nunca zero mudo */
  }
  out->n_entries = 1;
  Expression val = complex_point_expr(r.point[0]);
  if (!expr_to_text(val, out, &too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  const bool exacto = point_is_exact(r.point[0]);
  out->exact = exacto;
  out->approximate = !exacto;
  copy_capped(numeric_status_name(r.status), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
  /* O MÉTODO é o porquê da confiança: bisseção racional exige sinal trocado nas bordas e devolve
   * cota RIGOROSA — quem lê precisa saber que esta ilha veio provada (contra as demais rotas
   * estimadas da mesma biblioteca, registradas em numeric/roots.hpp). */
  copy_capped("metodo:bissecao_racional", out->conditions, sizeof(out->conditions), NULL_BOOL());
  return SYM_OP_OK;
}

/* n_sum/n_product compartilham a porta (mesmo resultado NSumResult na lib): 'is_product' só
 * escolhe a fábrica. Contrato fechado: nome(termo|fator, indice, primeira, ultima[, passo]).
 * Honestidade da ilha (numeric/sum.hpp): o MÉTODO usado viaja no qualifier; convergência e
 * avisos viram condicoes NOMEADAS — warnings são dados da lib, nunca texto silencioso. */
sm_status op_n_series(const char* const* argv, int argc, sm_result* out, bool is_product) {
  if (argc < 4 || argc > 5) return SYM_OP_INVALID_ARG;
  Expression term, index, first, last;
  Expression step = number(1);
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  if (!text_to_expr(argv[0], &term, &cat) || !text_to_expr(argv[1], &index, &cat) ||
      !text_to_expr(argv[2], &first, &cat) || !text_to_expr(argv[3], &last, &cat)) {
    return SYM_OP_INVALID_ARG;
  }
  if (argc == 5 && !text_to_expr(argv[4], &step, &cat)) {
    return SYM_OP_INVALID_ARG;
  }
  /* '1/2' chega como Pow(2,-1), não Rational: dobra subárvores puramente numéricas
   * para que try_rational() veja o passo/extremos (senão '1/2' vira reject). */
  first = fold_if_pure_numeric(first);
  last = fold_if_pure_numeric(last);
  step = fold_if_pure_numeric(step);
  if (const auto var_refusal = unbound_variable_refusal(index)) {
    copy_capped(*var_refusal, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  /* Limite SIMBÓLICO (ex.: n_sum(1/k^3,k,1,n)) não é caso da ilha numérica:
   * delega à rota simbólica sum/product (HarmonicNumber, zeta par, preservação).
   * Concreto = inteiro racional ou ±∞; passo simbólico (argc==5) segue numérico. */
  if (argc == 4) {
    auto bound_concrete = [](const Expression& e) {
      if (const auto r = e.try_rational()) return r->is_integer();
      return is_extended(e) &&
             (extended_kind_of(e) == ExtendedKind::PosInfinity ||
              extended_kind_of(e) == ExtendedKind::NegInfinity);
    };
    if (!bound_concrete(first) || !bound_concrete(last) ||
        (is_extended(last) && extended_kind_of(last) == ExtendedKind::PosInfinity) ||
        (is_extended(last) && extended_kind_of(last) == ExtendedKind::NegInfinity) ||
        (is_extended(first) && extended_kind_of(first) == ExtendedKind::NegInfinity) ||
        (is_extended(first) && extended_kind_of(first) == ExtendedKind::PosInfinity))
      return op_sum_product(argv, argc, out, is_product);
  }
  /* [NSUM-C-CONV] integral indefinida dentro de n_sum/n_product: o +C do intg é
   * placeholder de primitiva — na ilha numérica ele vale 0 (mesma convenção do
   * NSum do Wolfram: NSum[Integrate[Log[x],x],{x,1,4}] = 0.2273...). Descarta-se
   * o termo aditivo C; a convenção viaja em `condicoes` (nunca silenciosa). */
  bool dropped_c = false;
  if (expr_equal(term, symbol("C"))) {
    term = number(0);
    dropped_c = true;
  } else if (term.type() == identity_of(AlgebraicNodeType::Add)) {
    std::vector<Expression> kept;
    for (const Expression& child : term.args()) {
      if (expr_equal(child, symbol("C"))) { dropped_c = true; continue; }
      kept.push_back(child);
    }
    if (dropped_c) {
      term = kept.empty() ? number(0)
                          : kept.size() == 1 ? kept.front() : make_add(kept);
    }
  }
  NSumResult r;

    /* [NSUM/DECLARED] restaura f(x) demotado a header f antes de
     * n_sum/n_product (sem isto, a amostragem via o header como símbolo
     * livre). Excluído o índice. A delegação simbólica acima usa argv e
     * re-restaura em op_sum_product. */
    term = restore_declared_for_solve(term, std::vector<Expression>{index});
    r = is_product ? n_product(term, index, first, last, step)
                   : n_sum(term, index, first, last, step);
  const sm_status fs = map_failure(r.failure);
  if (fs != SYM_OP_OK) {
    deq_refuse_qualifier(failure_kind_name(r.failure), out);
    return fs;
  }
  if (!r.value.trustworthy()) {
    /* ausência tipada do método (Zero mágico do default jamais publicado — DEC-07/F10). */
    copy_capped(numeric_status_name(r.status), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_ABSENT;
  }
  out->n_entries = 1;
  Expression val = approx_to_expr(r.value);
  if (!expr_to_text(val, out, &too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  const bool exacto = r.value.exact();   /* Rigorous com erro zero ⇒ valor EXATO (soma direta) */
  out->exact = exacto;
  out->approximate = !exacto;
  copy_capped(sum_method_name(r.method_used), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
  std::string conds = std::string("convergencia:") +
                      (r.convergence_verified ? "verificada" : "assumida");
  if (dropped_c) conds += "\nindefinida:C=0";
  for (const NumericWarning w : r.warnings) {
    conds += "\naviso:";
    conds += numeric_warning_name(w);
  }
  copy_capped(conds, out->conditions, sizeof(out->conditions), NULL_BOOL());
  return SYM_OP_OK;
}

/* n_integrate(f,var,a,b): QUADRATURA numérica (NIntegrate da casa). DISTINTA do intg: este
 * comando NÃO exige primitiva elementar — amostra a função e devolve valor±raio. Por contrato
 * (numeric/value.hpp) resultados vindos de método adaptativo são Estimated: aqui o rótulo é
 * SEMPRE [aproximado], jamais [exato]; avisos (singularidade interior etc.) viram condicoes
 * nomeadas — dados da lib, nunca texto silencioso. */
sm_status op_n_integrate(const char* const* argv, int argc, sm_result* out) {
  /* [UIW/G3] CONTRATO DE ARIDADE desta porta (documentado e fechado):
   *   4 -> n_integrate(f,var,lo,hi)                  forma plana LEGADA (byte-a-byte intacta)
   *   k -> n_integrate(f,[v1,l1,h1],...,[vk,lk,hk])  RANGES-LISTA (R1; k-1 faixas, Fubini da lib)
   * Forma malformada no modo ranges ⇒ <n_integrate_range_shape_invalid>. O gate de aridade da
   * sessão entrega 2..9 (f + até 8 faixas = teto declarado pela lib); quem valida é a porta. */
  bool list_mode = argc >= 2 && argv[1][0] == '[';
  if (!list_mode && argc != 4) return SYM_OP_INVALID_ARG;
  if (list_mode && (argc < 2 || argc > 9)) return SYM_OP_INVALID_ARG;
  Expression f, var, lo, hi;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  NIntegrationResult r;

    if (list_mode) {
      std::vector<IteratedRange> ranges;
      for (int i = 1; i < argc; i++) {
        Expression a;
        if (!text_to_expr(argv[i], &a, &cat) || !is_list(a) || a.args().size() != 3u) {
          copy_capped("n_integrate_range_shape_invalid", out->qualifier, sizeof(out->qualifier),
                      NULL_BOOL());
          return SYM_OP_INVALID_ARG;
        }
        const std::vector<Expression> items = a.args(); /* cópia nomeada: lição FIX-UAF */
        if (const auto var_refusal = unbound_variable_refusal(items[0])) {
          copy_capped(*var_refusal, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
          return SYM_OP_INVALID_ARG;
        }
        /* [UIW/G3/BORDAS] mesma dobra de bordas da forma-expressão (paridade CMD≡expr): bordas
         * puramente numéricas viram racionais canônicos; dependentes/símbolos intactos. */
        ranges.push_back(IteratedRange{items[0], fold_if_pure_numeric(items[1]),
                                       fold_if_pure_numeric(items[2])});
      }
      if (!text_to_expr(argv[0], &f, &cat)) {
        copy_capped("n_integrate_range_shape_invalid", out->qualifier, sizeof(out->qualifier),
                    NULL_BOOL());
        return SYM_OP_INVALID_ARG;
      }
      /* [N_INTEGRATE/DECLARED] restaura f(x) demotado a header f antes da
       * quadratura. Excluídas as variáveis das faixas. */
      {
        std::vector<Expression> range_vars;
        for (const IteratedRange& rr : ranges) range_vars.push_back(rr.variable);
        f = restore_declared_for_solve(f, range_vars);
      }
      r = n_integrate(f, ranges);
    } else {
      if (!text_to_expr(argv[0], &f, &cat) || !text_to_expr(argv[1], &var, &cat) ||
          !text_to_expr(argv[2], &lo, &cat) || !text_to_expr(argv[3], &hi, &cat)) {
        return SYM_OP_INVALID_ARG;
      }
      if (const auto var_refusal = unbound_variable_refusal(var)) {
        copy_capped(*var_refusal, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
        return SYM_OP_INVALID_ARG;
      }
      /* [UIW/G3/BORDAS] paridade com o modo ranges: bordas numéricas dobradas antes da porta
       * (entradas que antes recusavam agora resolvem; goldens existentes byte-a-byte — nenhum usa
       * borda não-reduzida, medição pós-fiação). */
      lo = fold_if_pure_numeric(lo);
      hi = fold_if_pure_numeric(hi);
      /* [N_INTEGRATE/DECLARED] restaura f(x) demotado a header f antes
       * da quadratura. Excluída a variável. */
      f = restore_declared_for_solve(f, std::vector<Expression>{var});
      r = n_integrate(f, {IteratedRange{var, lo, hi}});
    }
  const sm_status fs = map_failure(r.failure);
  if (fs != SYM_OP_OK) {
    deq_refuse_qualifier(failure_kind_name(r.failure), out);
    return fs;
  }
  if (!r.value.trustworthy()) {
    copy_capped(numeric_status_name(r.status), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_ABSENT;
  }
  out->n_entries = 1;
  Expression val = approx_to_expr(r.value);
  if (!expr_to_text(val, out, &too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  out->exact = r.value.exact();   /* quadratura adaptativa não é Rigorous por construção; a gate
                                  * existe para o dia em que uma rota exata aparecer */
  out->approximate = !out->exact;
  copy_capped(numeric_status_name(r.status), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
  std::string conds;
  /* [UIW/G3] WITNESS DA ORIGEM (molde OdeSolution.origin de n_ode / transcendental_digits): todo
   * caminho de n_integrate é AMOSTRAGEM — a origem viaja como DADO visível ('origem:...'), nunca
   * silêncio. Só no modo RANGES-LISTA: a forma plana legada mantém seus goldens byte-a-byte. */
  if (list_mode) {
    conds += "origem:";
    conds += numeric_origin_name(r.origin);
  }
  for (const NumericWarning w : r.warnings) {
    if (!conds.empty()) conds += "\n";
    conds += "aviso:";
    conds += numeric_warning_name(w);
  }
  if (!conds.empty()) {
    copy_capped(conds, out->conditions, sizeof(out->conditions), NULL_BOOL());
  }
  return SYM_OP_OK;
}

/* optimize(objetivo,var): mínimo NUMÉRICO (NMinimize da casa). Escopo é fato do resultado e
 * viaja NOMEADO (optimization_scope_name: local|global_attempt) — a própria Wolfram declara que
 * não garante o global, e aqui isso vira dado, não documentação. Por contrato da ilha
 * n_minimize JAMAIS devolve BoundKind::Rigorous (otimalidade por amostragem não se prova):
 * rótulo sempre [aproximado]; o ponto do mínimo vai nas condicoes junto do escopo. */
sm_status op_optimize(const char* const* argv, int argc, sm_result* out) {
  if (argc != 2) return SYM_OP_INVALID_ARG;
  Expression obj, var;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  if (!text_to_expr(argv[0], &obj, &cat) || !text_to_expr(argv[1], &var, &cat)) {
    return SYM_OP_INVALID_ARG;
  }
  if (const auto var_refusal = unbound_variable_refusal(var)) {
    copy_capped(*var_refusal, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  OptimizationResult r;

    /* [OPTIMIZE/DECLARED] restaura f(x) demotado a header f antes de
     * n_minimize. Excluída a variável. */
    obj = restore_declared_for_solve(obj, std::vector<Expression>{var});
    r = n_minimize(obj, {var});
  const sm_status fs = map_failure(r.failure);
  if (fs != SYM_OP_OK) {
    deq_refuse_qualifier(failure_kind_name(r.failure), out);
    return fs;
  }
  if (!r.value.trustworthy()) {
    copy_capped(numeric_status_name(r.status), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_ABSENT;
  }
  out->n_entries = 1;
  Expression val = approx_to_expr(r.value);
  if (!expr_to_text(val, out, &too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  out->exact = r.value.exact(); /* contratualmente falso hoje; o gate existe para rotas futuras */
  out->approximate = !out->exact;
  copy_capped(numeric_status_name(r.status), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
  std::string conds = "minimo_em:";
  if (!r.point.empty()) {
    std::size_t need = format_into(complex_point_expr(r.point[0]), nullptr, 0);
    std::string pt(need + 1u, '\0');
    format_into(complex_point_expr(r.point[0]), pt.data(), pt.size());
    pt.resize(need);
    conds += pt;
  } else {
    conds += "nao_localizado";
  }
  conds += "\nescopo:";
  conds += optimization_scope_name(r.scope);
  for (const NumericWarning w : r.warnings) {
    conds += "\naviso:";
    conds += numeric_warning_name(w);
  }
  copy_capped(conds, out->conditions, sizeof(out->conditions), NULL_BOOL());
  return SYM_OP_OK;
}

/* [SOLVAL] Porta CMD de at(expr, sol): transporta argv textual para o MESMO núcleo
 * eval_at_core da forma-expressão — comando ≡ expressão por construção, não por conveniência. */
sm_status op_eval_at(const char* const* argv, int argc, sm_result* out) {
  Expression target, sol, result;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  if (argc != 2 || !text_to_expr(argv[0], &target, &cat) ||
      !text_to_expr(argv[1], &sol, &cat)) {
    return SYM_OP_INVALID_ARG;
  }
  const char* why = nullptr;
  if (!eval_at_core(target, sol, &result, &why)) {
    copy_capped(why ? why : "at_refused", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  result = fold_numeric_subtrees(result); /* [REPL-EVAL/FOLD] comando ≡ expressão: mesmo
                                            fold que op_eval aplica à rota EXPRESSÃO */
  out->n_entries = 1;
  out->exact = true;
  if (!expr_to_text(result, out, &too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  return SYM_OP_OK;
}

/* [EQ/LIST] Fallback de leitura para os dois argumentos de eq(): 'list(a,b,...)'
 * e 'eval(e)' são faces de COMANDO (tabela da sessão), não nomes do catálogo
 * do parser — text_to_expr os recusa como 'unknown function name', então
 * eq(grad(...), list(2*x,2*y)) falhava. Aqui só o topo do argumento é
 * desempacotado (itens convertidos recursivamente); a fronteira dump do
 * parser (c31) segue intacta fora do eq. */
static bool eq_arg_fallback(const char* text, Expression* out) {
  if (text == nullptr) return false;
  const std::string t(text);
  auto has_outer_call = [&](const char* name) {
    if (t.rfind(name, 0) != 0) return false;
    const std::size_t open = 4u;  /* 'list(' e 'eval(' têm o mesmo comprimento */
    if (open >= t.size() || t[open] != '(') return false;
    int depth = 0;
    for (std::size_t i = open; i < t.size(); ++i) {
      if (t[i] == '(') ++depth;
      else if (t[i] == ')') {
        --depth;
        if (depth == 0) return i + 1u == t.size();
      }
    }
    return false;
  };
  if (has_outer_call("list")) {
    std::vector<Expression> items;
    int depth = 0;
    std::size_t start = 5u;
    for (std::size_t i = 5u; i < t.size(); ++i) {
      if (t[i] == '(' || t[i] == '[') ++depth;
      else if (t[i] == ')' || t[i] == ']') --depth;
      else if (t[i] == ',' && depth == 0) {
        Expression item;
        sm_err_cat c = SYM_ERR_NONE;
        if (!text_to_expr(t.substr(start, i - start).c_str(), &item, &c)) return false;
        items.push_back(item);
        start = i + 1u;
      }
    }
    Expression last;
    sm_err_cat c = SYM_ERR_NONE;
    if (!text_to_expr(t.substr(start, t.size() - start - 1u).c_str(), &last, &c)) return false;
    items.push_back(last);
    *out = list(items);
    return true;
  }
  if (has_outer_call("eval")) {
    Expression inner;
    sm_err_cat c = SYM_ERR_NONE;
    if (!text_to_expr(t.substr(5u, t.size() - 6u).c_str(), &inner, &c)) return false;
    *out = inner;
    return true;
  }
  return false;
}

/* [APPROX-UNC] Numero com incerteza explicita: approx(valor, eps) declara o
 * intervalo [valor-eps, valor+eps] como o numero. Em eq/== decide por
 * CONTENCAO (provas exatas prevalecem: pi/e/sqrt decidem antes); fora de
 * igualdade, o valor fica como ~valor com a incerteza no canal conditions.
 * A incerteza NUNCA e' descartada silenciosamente: aritmetica sobre approx
 * nao e' suportada nesta fatia (o no approx nao entra na AST). */
bool parse_approx_arg(const char* text, double* value, double* eps) {
  const char* p = text;
  while (*p == ' ' || *p == '\t') p++;
  if (std::strncmp(p, "approx", 6) != 0 || p[6] != '(') return false;
  p += 7;
  char* end = nullptr;
  const double v = std::strtod(p, &end);
  if (end == p || !std::isfinite(v)) return false;
  p = end;
  while (*p == ' ' || *p == '\t') p++;
  if (*p != ',') return false;
  p++;
  while (*p == ' ' || *p == '\t') p++;
  const double e = std::strtod(p, &end);
  if (end == p || !(e > 0.0) || !std::isfinite(e)) return false;
  p = end;
  while (*p == ' ' || *p == '\t') p++;
  if (*p != ')') return false;
  *value = v;
  *eps = e;
  return true;
}

sm_status op_approx(const char* const* argv, int argc, sm_result* out) {
  if (argc != 2) return SYM_OP_INVALID_ARG;
  char* end = nullptr;
  const double v = std::strtod(argv[0], &end);
  if (end == argv[0] || *end != '\0' || !std::isfinite(v)) return SYM_OP_INVALID_ARG;
  const double e = std::strtod(argv[1], &end);
  if (end == argv[1] || *end != '\0' || !(e > 0.0) || !std::isfinite(e)) return SYM_OP_INVALID_ARG;
  out->n_entries = 1;
  out->exact = false;
  out->approximate = true;
  char text[SYM_UI_MAX_TEXT];
  /* [APPROX-UNC] Linha principal com a incerteza explicita: 'valor +- eps'
   * (o '~' nao duplica o rotulo [aproximado]). */
  std::snprintf(text, sizeof(text), "%.10g \xc2\xb1 %.10g", v, e);
  copy_capped(text, out->text, sizeof(out->text), NULL_BOOL());
  char conds[SYM_UI_MAX_TEXT];
  std::snprintf(conds, sizeof(conds), "incerteza:<=%.10g", e);
  copy_capped(conds, out->conditions, sizeof(out->conditions), NULL_BOOL());
  return SYM_OP_OK;
}

/* Decide eq(approx(v,eps), other): contem o valor avaliado de other no
 * intervalo? Racional exato (simplify+try_rational) decide sem double; senao,
 * avaliacao numerica (n_evaluate) com a mesma banda. Retorna nullopt se o
 * lado nao avaliar (preserva a relacao). */
std::optional<RelationVerdict> decide_approx_containment(const char* other_text, double v, double eps) {
  Expression other;
  sm_err_cat cat = SYM_ERR_NONE;
  if (!text_to_expr(other_text, &other, &cat)) return std::nullopt;
  const Expression simplified = simplify(other);
  if (const auto rat = simplified.try_rational()) {
    const double dv = static_cast<double>(rat->numerator().to_long_long()) /
                      static_cast<double>(rat->denominator().to_long_long());
    if (!std::isfinite(dv)) return std::nullopt;
    return std::fabs(dv - v) <= eps ? RelationVerdict::True_ : RelationVerdict::False_;
  }
  const Expression evaluated = n_evaluate(simplified);
  if (const auto num = evaluated.numeric_payload()) {
    return std::fabs(num - v) <= eps ? RelationVerdict::True_ : RelationVerdict::False_;
  }
  if (const auto rat = evaluated.try_rational()) {
    const double dv = static_cast<double>(rat->numerator().to_long_long()) /
                      static_cast<double>(rat->denominator().to_long_long());
    return std::isfinite(dv) && std::fabs(dv - v) <= eps ? RelationVerdict::True_ : RelationVerdict::False_;
  }
  /* Avaliador recursivo (cobre pi/e brutos e formas que n_evaluate nao fecha). */
  const NumvEvaluated numv = numv_eval(simplified, 16);
  if (numv.available && !numv.is_complex) {
    const double dv = numv.value.to_double().value_or(0.0);
    return std::isfinite(dv) && std::fabs(dv - v) <= eps ? RelationVerdict::True_ : RelationVerdict::False_;
  }
  return std::nullopt;
}

sm_status op_equivalent(const char* const* argv, int argc, sm_result* out) {
  Expression l, r;
  sm_err_cat cat = SYM_ERR_NONE;
  bool decided = false;
  bool too_big = false;
  if (argc != 2) return SYM_OP_INVALID_ARG;
  /* [APPROX-UNC] Um lado approx(valor, eps): decide por contencao no intervalo
   * (provas exatas do lado nao-approx prevalecem via decide_approx_containment
   * apenas quando nao ha prova exata de desigualdade — o caminho normal abaixo
   * ja cobre pi/e/sqrt antes de qualquer banda). */
  {
    double v0 = 0.0, e0 = 0.0, v1 = 0.0, e1 = 0.0;
    const bool a0 = parse_approx_arg(argv[0], &v0, &e0);
    const bool a1 = parse_approx_arg(argv[1], &v1, &e1);
    if (a0 && a1) {
      /* dois intervalos: disjuntos decide falso; sobrepostos preserva (unknown). */
      if (v0 + e0 < v1 - e1 || v1 + e1 < v0 - e0) {
        out->n_entries = 1;
        out->exact = false;
        out->approximate = true;
        copy_capped("falso", out->text, sizeof(out->text), NULL_BOOL());
        copy_capped("decidido", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
        char conds[SYM_UI_MAX_TEXT];
        std::snprintf(conds, sizeof(conds), "incerteza: intervalos disjuntos (eps=%.10g, %.10g)", e0, e1);
        copy_capped(conds, out->conditions, sizeof(out->conditions), NULL_BOOL());
        return SYM_OP_OK;
      }
      copy_capped("unknown", out->text, sizeof(out->text), NULL_BOOL());
      return SYM_OP_OK;
    }
    if (a0 || a1) {
      const char* other_text = a0 ? argv[1] : argv[0];
      const double v = a0 ? v0 : v1;
      const double e = a0 ? e0 : e1;
      if (const auto verdict = decide_approx_containment(other_text, v, e)) {
        out->n_entries = 1;
        out->exact = false;
        out->approximate = true;
        copy_capped(*verdict == RelationVerdict::True_ ? "verdadeiro" : "falso",
                    out->text, sizeof(out->text), NULL_BOOL());
        copy_capped("decidido", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
        char conds[SYM_UI_MAX_TEXT];
        std::snprintf(conds, sizeof(conds), "incerteza:<=%.10g (decisao aproximada)", e);
        copy_capped(conds, out->conditions, sizeof(out->conditions), NULL_BOOL());
        return SYM_OP_OK;
      }
    }
  }
  if (!(text_to_expr(argv[0], &l, &cat) || eq_arg_fallback(argv[0], &l)) ||
      !(text_to_expr(argv[1], &r, &cat) || eq_arg_fallback(argv[1], &r))) {
    return SYM_OP_INVALID_ARG;
  }

    decided = equivalent(l, r);
  out->n_entries = 1;
  out->exact = true;
  if (decided) {
    copy_capped("verdadeiro", out->text, sizeof(out->text), NULL_BOOL());
    copy_capped("decidido", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_OK;
  }
  /* [EQ-NAO-PROVADO] `equivalent` devolve false quando NAO PROVA — ausencia de prova
   * nunca e' palpite (contrato da lib, equivalence.hpp). Publicar <decidido> falso para
   * 'x==0' / 'x*x==0' afirmava x != 0 para todo x: errado. So' decide falso quando a
   * diferenca canonicaliza para racional NAO nulo (1==2); caso contrario preserva a
   * equacao nao decidida, como as desigualdades ('1 < 2'). */

    const Expression diff = simplify(expand(l - r));
    if (const auto rat = diff.try_rational(); rat.has_value() && !rat->is_zero()) {
      copy_capped("falso", out->text, sizeof(out->text), NULL_BOOL());
      copy_capped("decidido", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      return SYM_OP_OK;
    }
    /* [REPL/pi] Lados FECHADOS (sem simbolos livres) que a diferenca nao prova
     * (ex.: pi vs racional: pi - q nao canonicaliza em Q) decidem via
     * verify_relation da lib (camada pi-vs-racional, prova exata). Com simbolo
     * livre preserva a equacao nao decidida — ausencia de prova nunca e' palpite. */
    {
      std::vector<Expression> free_symbols;
      collect_free_symbols(l, free_symbols);
      collect_free_symbols(r, free_symbols);
      if (free_symbols.empty()) {
        const RelationWitness witness = verify_relation(cond_equal(l, r), {});
        if (witness.verdict == RelationVerdict::True_) {
          copy_capped("verdadeiro", out->text, sizeof(out->text), NULL_BOOL());
          copy_capped("decidido", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
          return SYM_OP_OK;
        }
        if (witness.verdict == RelationVerdict::False_) {
          copy_capped("falso", out->text, sizeof(out->text), NULL_BOOL());
          copy_capped("decidido", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
          return SYM_OP_OK;
        }
      }
    }
  if (!expr_to_text(cond_equal(l, r), out, &too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  return SYM_OP_OK;
}

/* Publicação comum da face de desigualdades (gap nº6): lista de peças + laudo de método no
 * canal conditions. Espelha a publicação histórica do op_solve (rótulo <complete>, ausência
 * provada com texto dedicado). Define-se AQUI (depois de expr_to_text/copy_capped) para as
 * duas rotas: CMD op_solve e forma-expressão eval_expression_op." */
static void publish_inequality_solution(const InequalitySolution& solution, sm_result* out,
                                        bool* too_big) {
  out->n_entries = 1;
  out->exact = true; /* decisão 100% em Q (ordem canônica) — rótulo fiel */
  copy_capped(solve_status_name(SolveStatus::Complete), out->qualifier, sizeof(out->qualifier),
              NULL_BOOL());
  copy_capped("metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver",
              out->conditions, sizeof(out->conditions), NULL_BOOL());
  if (solution.empty_proven) {
    /* espelho exato da ausência-provada histórica do op_solve (corpus 15/86) */
    copy_capped("sem solucoes (conjunto vazio provado)", out->text, sizeof(out->text),
                NULL_BOOL());
    return;
  }
  expr_to_text(list(solution.pieces), out, too_big);
}

/* [REDUCE] reduce(expr, x) / reduce([exprs], [vars]): enunciado lógico ÚNICO.
 * Desigualdade pura: mesma amostragem entre críticos do solve, mas as peças
 * são dobradas em `or` (uma peça sai como ela mesma; vazio provado espelha o
 * op_solve). Equação(s): reduce_equations da lib (disjunção de ligações).
 * Sistemas mistos seguem para reduce_equations (filtros aplicados pelo solve). */
sm_status op_reduce(const char* const* argv, int argc, sm_result* out) {
  if (argc != 2) {
    copy_capped("reduce_arity", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  std::vector<Expression> eqs, unk;
  bool too_big = false;
  for (int slot = 0; slot < 2; ++slot) {
    sm_parse_ctx ctx;
    memset(&ctx, 0, sizeof(ctx));
    const sm_u16 root = sm_parse(&ctx, argv[slot]);
    if (root == (sm_u16)-1) return SYM_OP_INVALID_ARG;
    Expression head_e;
    if (!convert(ctx, root, &head_e)) return SYM_OP_INVALID_ARG;
    std::vector<Expression>& dest = slot == 0 ? eqs : unk;
    if (is_list(head_e)) {
      /* [REDUCE/UAF] args() devolve o vetor POR VALOR: chamar duas vezes
       * (begin() e end()) cria DOIS temporários com buffers distintos e
       * assign() calculava a distância entre ponteiros de alocações
       * diferentes (garbage -> std::length_error, terminate no REPL para
       * 'reduce([x^2-2==0], x)'). Cópia ÚNICA nomeada primeiro — mesmo
       * padrão já registrado em op_solve e na rota forma-expressão. */
      const std::vector<Expression> items = head_e.args();
      dest.assign(items.begin(), items.end());
    } else {
      dest.push_back(head_e);
    }
  }
  if (eqs.empty() || unk.empty()) return SYM_OP_INVALID_ARG;
  /* Desigualdade pura (única, relacao != Equal): núcleo de amostragem. */
  if (eqs.size() == 1u) {
    InequalityConstraint probe;
    if (constraint_from_expression(eqs[0], &probe) && probe.relation != Relation::Equal) {
      if (unk.size() != 1u) {
        copy_capped("solve_needs_single_variable", out->qualifier, sizeof(out->qualifier),
                    NULL_BOOL());
        return SYM_OP_NOT_SUPPORTED;
      }
      InequalitySolution solution;
      const char* why = nullptr;
      if (!solve_inequality_core(eqs[0], unk[0], &solution, &why)) {
        copy_capped(why, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
        return SYM_OP_NOT_SUPPORTED;
      }
      out->n_entries = 1;
      out->exact = true;
      copy_capped(solve_status_name(SolveStatus::Complete), out->qualifier, sizeof(out->qualifier),
                  NULL_BOOL());
      copy_capped("metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver",
                  out->conditions, sizeof(out->conditions), NULL_BOOL());
      if (solution.empty_proven) {
        copy_capped("sem solucoes (conjunto vazio provado)", out->text, sizeof(out->text),
                    NULL_BOOL());
        return SYM_OP_OK;
      }
      const Expression statement = solution.pieces.size() == 1u
                                       ? solution.pieces[0]
                                       : logical_or_of(solution.pieces);
      return expr_to_text(statement, out, &too_big) ? SYM_OP_OK : SYM_OP_RESOURCE_LIMIT;
    }
  }
  /* Conjunção de desigualdades atômicas na MESMA variável: resolve cada uma e
   * INTERSECTA as soluções (reduce_inequality_system da API). É o que Wolfram
   * publica para Reduce[{x<0, x>-1}, x] (desigualdade encadeada -1<x<0); antes
   * caía em reduce_equations -> RelationNotAnEquation -> recusa muda. */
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
        copy_capped(sys.reason != FailureDetail::None ? failure_detail_name(sys.reason) : "inequality_solve_refused",
                    out->qualifier, sizeof(out->qualifier), NULL_BOOL());
        return SYM_OP_NOT_SUPPORTED;
      }
      out->n_entries = 1;
      out->exact = true;
      copy_capped(solve_status_name(SolveStatus::Complete), out->qualifier,
                  sizeof(out->qualifier), NULL_BOOL());
      copy_capped("metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver",
                  out->conditions, sizeof(out->conditions), NULL_BOOL());
      if (sys.empty_proven) {
        copy_capped("sem solucoes (conjunto vazio provado)", out->text, sizeof(out->text),
                    NULL_BOOL());
        return SYM_OP_OK;
      }
      const Expression statement =
          sys.pieces.size() == 1u ? sys.pieces[0] : logical_or_of(sys.pieces);
      return expr_to_text(statement, out, &too_big) ? SYM_OP_OK : SYM_OP_RESOURCE_LIMIT;
    }
  }
  /* identidade provada (x==x): todo valor satisfaz — enunciado = reta inteira
   * (mesma forma que a face de desigualdades publica para o caso constante). */
  if (eqs.size() == 1u && unk.size() == 1u) {
    InequalityConstraint identity;
    if (constraint_from_expression(eqs[0], &identity) && identity.relation == Relation::Equal &&
        identity.lhs && identity.rhs && equivalent(*identity.lhs, *identity.rhs)) {
      out->n_entries = 1;
      out->exact = true;
      copy_capped(solve_status_name(SolveStatus::Complete), out->qualifier, sizeof(out->qualifier),
                  NULL_BOOL());
      const Expression full_line = cond_and({cond_greater(unk[0], negative_infinity()),
                                             cond_less(unk[0], positive_infinity())});
      return expr_to_text(full_line, out, &too_big) ? SYM_OP_OK : SYM_OP_RESOURCE_LIMIT;
    }
  }

    const ReductionResult reduced = reduce_equations(eqs, unk, Assumptions(), SolveOptions());
    if (!reduced.resolved()) {
      copy_capped("reduce_statement_absent", out->qualifier, sizeof(out->qualifier),
                  NULL_BOOL());
      return SYM_OP_NOT_SUPPORTED;
    }
    out->n_entries = 1;
    out->exact = true;
    copy_capped(solve_status_name(SolveStatus::Complete), out->qualifier, sizeof(out->qualifier),
                NULL_BOOL());
    return expr_to_text(reduced.statement, out, &too_big) ? SYM_OP_OK : SYM_OP_RESOURCE_LIMIT;
}

sm_status op_solve(const char* const* argv, int argc, sm_result* out) {
  /* Formas: solve(eq,x) ou solve([eq1,eq2],[x,y]) */
  std::vector<Expression> eqs, unk;
  sm_parse_ctx ctx;
  sm_u16 root;
  bool too_big = false;
  SolutionSet set;
  // [SHC-222 / BATCH-ui-fixes member 3] Extra arguments beyond the documented surfaces
  // (solve(eq,x) or solve([eq...],[x...])) were SILENTLY ignored: parse nothing, publish complete.
  // Aligned with the named-refusal family (DIR-8 lean; the session's "too many arguments in call"
  // diagnostic precedent): refuse upfront through the named invalid-input channel.
  /* [AUDIT-REPL/E1] Recusa de ARIDADE agora sai NOMEADA. Zero literal novo: 'solve_arity' JA
   * existe e ja e publicado pela rota forma-expressao para exatamente este fato (args.size() != 2)
   * — a CONTRACTO documentado em ui/docs/grammar.md e 'solve(eq,x)' / 'solve([eq..],[x..])',
   * aridade 2. Precedente direto da mesma classe: dsolve_arg_count (9d39f87). Antes: argc 3..4
   * chegava cru (medido RED: 'solve(x==y,x,y)' sem <token>). */
  if (argc != 2) {
    copy_capped("solve_arity", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  memset(&ctx, 0, sizeof(ctx));
  root = sm_parse(&ctx, argv[0]);
  if (root == (sm_u16)-1) {
    return SYM_OP_INVALID_ARG;
  }
  {
    Expression head_e;
    if (!convert(ctx, root, &head_e)) {
      return SYM_OP_INVALID_ARG;
    }
    if (is_list(head_e)) {
      auto items = head_e.args();
      eqs.assign(items.begin(), items.end());
    } else {
      eqs.push_back(head_e);
    }
  }
  memset(&ctx, 0, sizeof(ctx));
  root = sm_parse(&ctx, argv[1]);
  if (root == (sm_u16)-1) {
    return SYM_OP_INVALID_ARG;
  }
  {
    Expression head_e;
    if (!convert(ctx, root, &head_e)) {
      return SYM_OP_INVALID_ARG;
    }
    if (is_list(head_e)) {
      auto items = head_e.args();
      unk.assign(items.begin(), items.end());
    } else {
      unk.push_back(head_e);
    }
  }
  if (unk.empty()) {
    return SYM_OP_INVALID_ARG;
  }
  /* [SOLVE/DECLARED] A sessão normaliza f(x) -> header f (convenção DSolve);
   * restaura as aplicações declaradas nas equações antes de qualquer rota
   * (sem isto, solve(a*x - f(x)==0, x) publicava x = f * a^(-1)). */
  for (Expression& eq : eqs) eq = restore_declared_for_solve(eq, unk);
  for (const Expression& unknown : unk) {
    if (const auto var_refusal = unbound_variable_refusal(unknown)) {
      copy_capped(*var_refusal, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      return SYM_OP_INVALID_ARG;
    }
  }
  /* [DESIG-REPL/INEQ-FACE] Gate da face de desigualdades (gap nº6 do audit — antes caía em
   * recusa CRUA do motor). Intercepta SOMENTE sistemas com relações PURAS (sem equação ==):
   * sistemas MISTOS [equação, desigualdade] seguem para o motor histórico, que já filtra
   * raízes pela relação (pins corpus 107/127 — '[x^2-2==0, x>0]'→'x=2^(1/2)' permanece). */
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
      if (eqs.size() != 1u) {
        copy_capped("inequality_system_unsupported", out->qualifier, sizeof(out->qualifier),
                    NULL_BOOL());
        return SYM_OP_NOT_SUPPORTED;
      }
      if (unk.size() != 1u) {
        copy_capped("solve_needs_single_variable", out->qualifier, sizeof(out->qualifier),
                    NULL_BOOL());
        return SYM_OP_NOT_SUPPORTED;
      }
      InequalitySolution solution;
      const char* why = nullptr;
      if (!solve_inequality_core(relation_node, unk[0], &solution, &why)) {
        copy_capped(why, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
        return SYM_OP_NOT_SUPPORTED;
      }
      bool too_big_pub = false;
      publish_inequality_solution(solution, out, &too_big_pub);
      if (too_big_pub) {
        return SYM_OP_RESOURCE_LIMIT;
      }
      return SYM_OP_OK;
    }
  }
  /* [AUDIT-REPL/E1] Gate de ENTRADA apos a face de desigualdades (que ja saiu por seu proprio
   * literal): se NENHUM membro do sistema e equacao ('=='), o que chegou nao e um problema de
   * resolucao — falta a relacao. Causa append-only 'solve_requires_relation' em vez do canal cru
   * (medido RED: 'solve(x,y)' -> 'recusado: entrada invalida para esta operacao' sem <token>).
   * STATUS preservado: InvalidArgument, exatamente o que a lib ja devolvia por validate_solve_
   * equations — unica diferenca visivel e o token, para nada mudar byte-a-byte alem dele.
   * Evidencia de que a causa e a RELAÇÃO (e nao a multiplicidade de simbolos): 'solve(x==y,x)'
   * resolve normalmente ('x=y'). */
  if (!system_has_equation(eqs)) {
    copy_capped("solve_requires_relation", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  /* [SOLVE-IDENTIDADE] equacao unica provadamente identica (equivalent sob prova:
   * 'x==x', 'x+1==x+1', '2==2') tem solucao TODOS os valores da desconhecida — o
   * motor devolvia <unknown> (ausencia de prova de vazio/nao-vazio). Identidade
   * provada e fato completo: publica 'qualquer valor de <var>' em vez de <unknown>. */
  if (eqs.size() == 1u && unk.size() == 1u && unk[0].type() == identity_of(AtomicNodeType::Symbol)) {
    InequalityConstraint identity;
    if (constraint_from_expression(eqs[0], &identity) && identity.relation == Relation::Equal) {

        if (identity.lhs && identity.rhs && equivalent(*identity.lhs, *identity.rhs)) {
          std::size_t need = format_into(unk[0], nullptr, 0);
          std::string var(need + 1u, '\0');
          format_into(unk[0], var.data(), var.size());
          var.resize(need);
          out->n_entries = 1;
          out->exact = true;
          copy_capped("complete", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
          copy_capped(var + ": qualquer valor", out->text, sizeof(out->text), NULL_BOOL());
          return SYM_OP_OK;
        }
    }
  }

    SolveOptions opts; /* Complete por padrao: conjunto completo com condicoes */
    opts.closed_form = ClosedFormPolicy::Auto; /* roteador inteligente: forma fechada
        (Cardano/Ferrari) quando completa, rootof como fallback — melhor que o default
        RootObjects, que publicava rootof até para cúbicas com forma trig exata. */
    set = solve(eqs, unk, Assumptions(), opts);
  out->n_entries = 1;
  {
    sm_status fs = map_failure(set.failure);
    /* [GROEBNER-REPL] Sistemas polinomiais nao-lineares: o motor historico recusa com
     * NonlinearSystemOutsideSlice; a rota Groebner (base LEX + substituicao retroativa)
     * tenta antes de publicar a recusa. Sucesso substitui `set` e segue para a
     * publicacao normal (incl. vazio provado); recusa nomeada da rota vira o token. */
    bool groebner_handled = false;
    if (fs != SYM_OP_OK && set.refusal == SolveRefusal::NonlinearSystemOutsideSlice) {
      const char* gb_refusal = nullptr;
      groebner_handled = groebner_solve_system(eqs, unk, &set, &gb_refusal);
      if (!groebner_handled && gb_refusal != nullptr) {
        copy_capped(gb_refusal, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
        return fs;
      }
    }
    if (fs != SYM_OP_OK && !groebner_handled) {
      /* [SPRINT-0/RECUSAS-CRUAS fiada] o núcleo agora NOMEIA sua recusa estruturada
       * (SolutionSet.refusal, canal tipado append-only): o literal canônico da lib vale mais que
       * o palpite local de 'transcendental' e é publicado quando existe. Medido antes da fiação:
       * 'solve([x*y==1,x+y==3],[x,y])' caía CRUO ('entrada invalida', audit §6.2/b7). */
      if (set.refusal != SolveRefusal::None) {
        copy_capped(solve_refusal_name(set.refusal), out->qualifier, sizeof(out->qualifier),
                    NULL_BOOL());
        return fs;
      }
      /* [SOLVE-NAMED] Recusa genérica ganhando causa quando a FORMA explica o motivo: equação com função
       * transcendental fora das regras algébricas fecha em NotSupported sem dizer nada. Diagnóstico é
       * feito sobre o input (presença de Log/Exp/arco-trig/etc.), nunca sobre resultado inventado. */
      bool transcendental = false;
      for (const Expression& eq : eqs) {
        /* [SOLVE/UAF] mesmo padrão do classificador: args() é temporário, ponteiros não sobrevivem à
         * iteração. Worklist por valor. */
        std::vector<Expression> stack;
        stack.push_back(eq);
        while (!stack.empty()) {
          const Expression node = stack.back();
          stack.pop_back();
          if (node.is_null()) continue;
          if (node.type() == identity_of(FunctionalNodeType::Fn)) {
            const auto k = node.fn_kind();
            if (k == FnKind::Log || k == FnKind::Exp || k == FnKind::ArcSin || k == FnKind::ArcCos ||
                k == FnKind::ArcTan || k == FnKind::Sinh || k == FnKind::Cosh || k == FnKind::Tanh ||
                k == FnKind::Erf || k == FnKind::Gamma) {
              transcendental = true;
              break;
            }
          }
          const std::vector<Expression> children = node.args();
          for (const Expression& child : children) stack.push_back(child);
        }
        if (transcendental) break;
      }
      if (transcendental) {
        /* 23 bytes: cabe no canal de 32 com NUL sem cortar nenhuma palavra (lição já registrada nesta classe). */
        copy_capped("transcendental_unsolved", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      }
      return fs;
    }
  }
  copy_capped(std::string(solve_status_name(set.status)), out->qualifier,
              sizeof(out->qualifier), NULL_BOOL());
  if (!set.conditions.empty()) {
    std::string conds = format(set.conditions);
    copy_capped(conds, out->conditions, sizeof(out->conditions), NULL_BOOL());
  }
  if (set.proven_empty()) {
    /* Ausencia PROVADA != lista vazia silenciosa: fato declarado pelo motor. Medido antes desta linha:
     * o rótulo saía [estado-desconhecido] ao lado de <complete> "conjunto vazio provado" — a apresentação
     * afirmava ignorância onde o motor entregou PROVA. O flag 'exact' significa "o motor garantiu forma
     * exata fechada", e a prova de que o conjunto é vazio é exatamente isso sobre o conjunto; por isso
     * ele passa a true e o texto continua dizendo O QUE foi provado, nunca "zero soluções" mudo. */
    out->exact = true;
    copy_capped("sem solucoes (conjunto vazio provado)", out->text,
                sizeof(out->text), NULL_BOOL());
    out->n_entries = 1;
    return SYM_OP_OK;
  }
  if (set.solutions.empty()) {
    return SYM_OP_ABSENT; /* nada encontrado sem prova de vazio: ausencia honesta */
  }
  out->exact = (set.status == SolveStatus::Complete);
  {
    std::string joined;
    size_t k;
    for (k = 0; k < set.solutions.size(); k++) {
      if (k > 0) {
        joined += "\n";
      }
      const auto& sol = set.solutions[k];
      size_t j;
      for (j = 0; j < sol.size(); j++) {
        if (j > 0) {
          joined += ", ";
        }
        /* [SOLVE-SIMP] O valor publicado vinha na forma bruta do motor: medido em 'solve(exp(x)==1,x)',
         * que imprmia x=mul(mul(-1,mul(-1,log(1))),pow(1,-1)) — vale 0, mas ninguém lê "x = 0". A camada
         * de simplificação é pública e NÃO decide nada matemático: apenas reescreve a mesma expressão. */
        /* Ausência nunca vira vazio mudo: se a simplificação devolver nó nulo, o valor BRUTO do motor
         * continua sendo publicado (medido: 'solve(exp(x)==1,x)' imprmia "x=" sem nada depois). */
        const Expression simplified = simplify(sol[j].to);
        const Expression to_value = simplified.is_null() ? sol[j].to : simplified;
        const Expression from_value = sol[j].from;
        std::size_t need = format_into(from_value, nullptr, 0);
        std::string a(need + 1u, '\0');
        format_into(sol[j].from, a.data(), a.size());
        a.resize(need);
        joined += a;
        joined += "=";
        need = format_into(to_value, nullptr, 0);
        std::string b(need + 1u, '\0');
        /* Medido: dimensionar o buffer pela forma normalizada e preencher com a BRUTA (ou vice-versa)
         * produzia "x=" vazio em solve(exp(x)==1,x). Uma única expressão alimenta tamanho E conteúdo. */
        format_into(to_value, b.data(), b.size());
        b.resize(need);
        joined += b;
      }
      if (joined.size() + 1u > SYM_UI_MAX_TEXT) {
        return SYM_OP_RESOURCE_LIMIT; /* nunca trunca no meio */
      }
    }
    out->n_entries = (sm_u16)set.solutions.size();
    copy_capped(joined, out->text, sizeof(out->text), &too_big);
    if (too_big) {
      return SYM_OP_RESOURCE_LIMIT;
    }
  }
  return SYM_OP_OK;
}

/* [MAP/APPLY] Resolve o nome de funcao da cabeca no catalogo CONFIRMADO, seguindo as MESMAS
 * regras de convert_fn ('ln' e alias de 'log'). Nome fora do catalogo => FnKind::None: a porta
 * e nomeada pelo chamador (ausencia != palpite; parser de nomes fechados continua unico). */
FnKind map_head_kind(const char* name) {
  FnKind kind = fn_kind_of(std::string_view(name));
  if (kind == FnKind::None && std::strcmp(name, "ln") == 0) {
    kind = FnKind::Log;
  }
  return kind;
}

/* Aridade do catalogo FnKind (mesma tabela duplicada em adapter_convert.cpp
 * para convert_fn: o header comum nao declara o helper). */
static bool fn_kind_arity_ok(FnKind kind, std::size_t argc) {
  switch (kind) {
    case FnKind::Binomial: case FnKind::PolyGamma: case FnKind::Beta:
    case FnKind::ZetaDeriv: case FnKind::BesselJ: case FnKind::BesselY:
      return argc == 2;
    case FnKind::Hypergeometric2F1: return argc == 4;
    case FnKind::HarmonicNumber: return argc == 1 || argc == 2;
    case FnKind::None: return false;
    default: return argc == 1;
  }
}

/* list(a,b,..): cada elemento vira expressao pelo parser do nucleo; o no List e montado pela
 * fabrica da biblioteca (ordem literal = ordem dos argumentos; determinismo preservado). */
sm_status op_list(const char* const* argv, int argc, sm_result* out) {
  if (argc < 1) {
    return SYM_OP_INVALID_ARG;
  }
  std::vector<Expression> items;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  for (int i = 0; i < argc; i++) {
    Expression e;
    if (!text_to_expr(argv[i], &e, &cat)) {
      return SYM_OP_INVALID_ARG;
    }
    items.push_back(e);
  }
  Expression seq = list(items);
  out->n_entries = 1;
  out->exact = true;
  if (!expr_to_text(seq, out, &too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  return SYM_OP_OK;
}

/* map(f,[e1,..]): Map sobre os ELEMENTOS (M1 medido no oraculo: {f[a],f[b],f[c]}). A funcao
 * e uma do catalogo confirmado aplicada por elemento; recusas nomeadas atravessam pelo canal
 * try_map_list da biblioteca (qualifier carrega o literal canonico — paridade integrate/intg). */
sm_status op_map(const char* const* argv, int argc, sm_result* out) {
  if (argc != 2 && argc != 3) {
    return SYM_OP_INVALID_ARG;
  }
  const FnKind kind = map_head_kind(argv[0]);
  if (kind == FnKind::None) {
    /* Cabeça de expressão-op: unária (norm, numv, simplify, expand, first,
     * last, min, max) ou binária com argumento extra (map(part, linhas, 2)
     * extrai uma coluna). Demais cabeças fora do catálogo seguem recusadas
     * nomeado (M3 preservado). */
    const std::string head(argv[0]);
    Expression seq;
    sm_err_cat cat = SYM_ERR_NONE;
    if (!text_to_expr(argv[1], &seq, &cat) || !is_list(seq)) return SYM_OP_INVALID_ARG;
    Expression extra;
    if (argc == 3 && !text_to_expr(argv[2], &extra, &cat)) return SYM_OP_INVALID_ARG;
    std::vector<Expression> results;
    for (const Expression& e : seq.args()) {
      Expression r;
      const bool ok = argc == 3 ? eval_binary_expr_op(head, e, extra, &r)
                                : eval_unary_expr_op(head, e, &r);
      if (!ok) {
        copy_capped("map_head_not_in_catalog", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
        return SYM_OP_INVALID_ARG;
      }
      results.push_back(std::move(r));
    }
    out->n_entries = 1;
    out->exact = true;
    bool too_big = false;
    if (!expr_to_text(list(std::move(results)), out, &too_big)) return SYM_OP_RESOURCE_LIMIT;
    return SYM_OP_OK;
  }
  Expression seq;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  if (!text_to_expr(argv[1], &seq, &cat)) {
    return SYM_OP_INVALID_ARG;
  }
  std::vector<Expression> results;
  FrontierReport report;

    if (!fn_kind_arity_ok(kind, 1u)) {
      copy_capped("fn_arity_invalid", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      return SYM_OP_INVALID_ARG;
    }
    ExprFunction f = [kind](const Expression& e) { return make_fn(kind, {e}); };
    if (!try_map_list(f, seq, results, report)) {
      if (report.reason != FailureDetail::None) {
        copy_capped(std::string(failure_detail_name(report.reason)), out->qualifier,
                    sizeof(out->qualifier), NULL_BOOL());
      }
      return map_failure(report.failure);
    }
  out->n_entries = 1;
  out->exact = true;
  if (!expr_to_text(list(results), out, &too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  return SYM_OP_OK;
}

/* apply(g,[a1,..]): TROCA DE CABECA (M3 medido: f[a,b,c]). Alvo precisa ser List — a porta
 * espelha o literal canonico da biblioteca (apply_fn_target_not_a_list). Cabeca do catalogo
 * respeita a aridade validada pelo nuclea (make_fn); identificador-as vira custom_function —
 * identidade viaja no no, colisoes com o catalogo seguem recusadas pelo gate da fabrica. */
sm_status op_apply(const char* const* argv, int argc, sm_result* out) {
  if (argc != 2) {
    return SYM_OP_INVALID_ARG;
  }
  Expression args;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  if (!text_to_expr(argv[1], &args, &cat) || !is_list(args)) {
    copy_capped("apply_fn_target_not_a_list", out->qualifier, sizeof(out->qualifier),
                NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  const std::vector<Expression> elems = args.args();

    Expression applied;
    const FnKind kind = map_head_kind(argv[0]);
    if (kind != FnKind::None) {
      if (!fn_kind_arity_ok(kind, elems.size())) {
        copy_capped("fn_arity_invalid", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
        return SYM_OP_INVALID_ARG;
      }
      applied = make_fn(kind, elems); /* aridade POR ESPECIE validada pela tabela */
    } else {
      /* Prevenção: nome reservado/catalogo é recusado AQUI — custom_function faria trap.
       * (antigo catch de apply; corpus 132.) */
      if (is_reserved_function_name(argv[0])) return SYM_OP_INVALID_ARG;
      applied = custom_function(Identifier(argv[0]), elems);
    }
    if (applied.is_null()) {
      return SYM_OP_ABSENT;
    }
    out->n_entries = 1;
    out->exact = true;
    if (!expr_to_text(applied, out, &too_big)) {
      return SYM_OP_RESOURCE_LIMIT;
    }
  return SYM_OP_OK;
}

  // REVIEW(unhandled)[LIKELY]: only Add/Mul/Pow/Fn are descended into, so a foreign symbol inside a List/Relation/Derivative is reported as plot_form_unsupported; expected recursion over all children.
bool has_free_symbol_other_than(const Expression& e, const Identifier& var) {
  if (e.is_null()) return false;
    if (is_kind(e.type(), AlgebraicNodeType::Add) || is_kind(e.type(), AlgebraicNodeType::Mul) || is_kind(e.type(), AlgebraicNodeType::Pow) || is_kind(e.type(), FunctionalNodeType::Fn)) {
  {
      for (const Expression& child : e.args()) {
        if (has_free_symbol_other_than(child, var)) return true;
      }
      return false;
    }
  } else if (is_kind(e.type(), AtomicNodeType::Symbol)) {
      return e.symbol_identity() != var;
  } else {
      return false;
  }

}

/* ===================== [SPRINT-1/F3 PLOT-FACE] amostragem da face-ploto =====================
 * SYM_OP_SAMPLE(expr, var, xv): avalia a expressao em UM ponto e publica a aproximação decimal
 * fixa (rotulada approximate na apresentacao). A COLETA das amostras e o DESENHO da grade vivem
 * na sessao/ui (plot.c) — ZERO ROM nova na lib: este avaliador percorre a AST publica existente.
 * Recusas NOMEADAS append-only no canal qualifier:
 *   sample_arity / sample_expr_syntax / sample_point_invalid  — contrato da porta;
 *   symbol_not_bound         — simbolo livre alem de 'var' (mesma disciplina do numv);
 *   plot_constant_not_supported — 'i' e afins: face real, sem parte imaginaria;
 *   plot_form_unsupported    — no fora da rota numerica desta porta (List, derivadas...);
 *   sample_not_finite        — o PONTO nao tem valor publicavel (polo, log<=0, overflow):
 *                              ausencia de ponto, e a sessao publica celula '?' NUNCA linha. */
bool plot_form_check(const Expression& e, const Identifier& var) {
  if (e.is_null()) return false;
    if (is_kind(e.type(), NumericNodeType::Rational)) {
      return true;
  } else if (is_kind(e.type(), AlgebraicNodeType::Add) || is_kind(e.type(), AlgebraicNodeType::Mul) || is_kind(e.type(), AlgebraicNodeType::Pow)) {
  {
      for (const Expression& child : e.args()) {
        if (!plot_form_check(child, var)) return false;
      }
      return true;
    }
  } else if (is_kind(e.type(), FunctionalNodeType::Fn)) {
  {
      const FnKind kind = e.fn_kind();
      switch (kind) {
        case FnKind::Sin: case FnKind::Cos: case FnKind::Tan:
        case FnKind::ArcSin: case FnKind::ArcCos: case FnKind::ArcTan:
        case FnKind::Sinh: case FnKind::Cosh: case FnKind::Tanh:
        case FnKind::Exp: case FnKind::Log: case FnKind::Abs:
        case FnKind::Floor: case FnKind::Sign: case FnKind::Erf:
          break;
        default:
          return false;
      }
      for (const Expression& child : e.args()) {
        if (!plot_form_check(child, var)) return false;
      }
      return true;
    }
  } else if (is_kind(e.type(), AtomicNodeType::Symbol)) {
      return e.symbol_identity() == var;   /* outro simbolo = recusa nomeada na chamada */
  } else if (is_kind(e.type(), AtomicNodeType::Constant)) {
      return is_constant_named(e, "pi") || is_constant_named(e, "e");
  } else if (is_kind(e.type(), NumericNodeType::Extended)) {
      return true;   /* +-inf/indeterminado avaliam como ausencia de ponto (celula '?') */
  } else {
      return false;
  }

}

std::optional<double> plot_eval(const Expression& e, const Identifier& var, double x_value) {
  if (e.is_null()) return std::nullopt;
    if (is_kind(e.type(), NumericNodeType::Rational)) {
  {
      const auto rat = e.try_rational();
      if (!rat || !rat->numerator().fits_long_long() || !rat->denominator().fits_long_long()) {
        return std::nullopt;
      }
      return static_cast<double>(rat->numerator().to_long_long()) /
             static_cast<double>(rat->denominator().to_long_long());
    }
  } else if (is_kind(e.type(), AtomicNodeType::Symbol)) {
      return e.symbol_identity() == var ? std::optional<double>(x_value) : std::nullopt;
  } else if (is_kind(e.type(), AtomicNodeType::Constant)) {
      if (is_constant_named(e, "pi")) return std::optional<double>(3.14159265358979323846);
      if (is_constant_named(e, "e")) return std::optional<double>(2.71828182845904523536);
      return std::nullopt;
  } else if (is_kind(e.type(), NumericNodeType::Extended)) {
      return std::nullopt;   /* ausencia de ponto: a sessao publica '?' na celula */
  } else if (is_kind(e.type(), AlgebraicNodeType::Add) || is_kind(e.type(), AlgebraicNodeType::Mul)) {
  {
      double acc = (e.type() == identity_of(AlgebraicNodeType::Add)) ? 0.0 : 1.0;
      for (const Expression& child : e.args()) {
        const auto v = plot_eval(child, var, x_value);
        if (!v) return std::nullopt;
        acc = (e.type() == identity_of(AlgebraicNodeType::Add)) ? acc + *v : acc * *v;
      }
      return acc;
    }
  } else if (is_kind(e.type(), AlgebraicNodeType::Pow)) {
  {
      const std::vector<Expression> parts = e.args();
      if (parts.size() != 2u) return std::nullopt;
      const auto base = plot_eval(parts[0], var, x_value);
      const auto expo = plot_eval(parts[1], var, x_value);
      if (!base || !expo) return std::nullopt;
      return std::pow(*base, *expo);
    }
  } else if (is_kind(e.type(), FunctionalNodeType::Fn)) {
  {
      const std::vector<Expression> args = e.args();
      if (args.size() != 1u) return std::nullopt;
      const auto v = plot_eval(args[0], var, x_value);
      if (!v) return std::nullopt;
      switch (e.fn_kind()) {
        case FnKind::Sin: return std::sin(*v);
        case FnKind::Cos: return std::cos(*v);
        case FnKind::Tan: return std::tan(*v);
        case FnKind::ArcSin: return (*v >= -1.0 && *v <= 1.0) ? std::optional<double>(std::asin(*v)) : std::nullopt;
        case FnKind::ArcCos: return (*v >= -1.0 && *v <= 1.0) ? std::optional<double>(std::acos(*v)) : std::nullopt;
        case FnKind::ArcTan: return std::atan(*v);
        case FnKind::Sinh: return std::sinh(*v);
        case FnKind::Cosh: return std::cosh(*v);
        case FnKind::Tanh: return std::tanh(*v);
        case FnKind::Exp: return std::exp(*v);
        case FnKind::Log: return (*v > 0.0) ? std::optional<double>(std::log(*v)) : std::nullopt;
        case FnKind::Abs: return std::fabs(*v);
        case FnKind::Floor: return std::floor(*v);
        case FnKind::Sign: return (*v > 0.0) ? 1.0 : ((*v < 0.0) ? -1.0 : 0.0);
        case FnKind::Erf: return std::erf(*v);
        default:
   return std::nullopt;
      }
    }
  } else {
      return std::nullopt;
  }

}

sm_status op_sample(const char* const* argv, int argc, sm_result* out) {
  if (argc != 3 || argv == nullptr) {
    copy_capped(std::string("sample_arity"), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  Expression expr;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  if (!text_to_expr(argv[0], &expr, &cat) || expr.is_null()) {
    copy_capped(std::string("sample_expr_syntax"), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  const Identifier var(argv[1]);
  /* Ponto via expressão dobrada ('1/2', '2.0', '1+1'): mesmo ponto único de entrada
   * numérica, não strtod cru. */
  Expression point_expr;
  double x_value = 0.0;
  bool point_ok = text_to_expr(argv[2], &point_expr, &cat);
  if (point_ok) {
    const Expression folded = fold_if_pure_numeric(point_expr);
    if (const auto rat = folded.try_rational()) {
      if (!rat->numerator().fits_long_long() || !rat->denominator().fits_long_long()) {
        point_ok = false;
      } else {
        x_value = static_cast<double>(rat->numerator().to_long_long()) /
                  static_cast<double>(rat->denominator().to_long_long());
      }
    } else if (folded.type() == identity_of(NumericNodeType::Approximate)) {
      x_value = folded.numeric_payload();
    } else {
      point_ok = false;
    }
  }
  if (!point_ok || !std::isfinite(x_value)) {
    /* Fallback decimal cru: number_from_text recusa dígitos > LLONG_MAX — o plot
     * formata pontos com 9 casas, que às vezes passam do teto da mantissa. */
    char* endp = nullptr;
    const double raw = std::strtod(argv[2], &endp);
    if (endp == argv[2] || *endp != '\0' || !std::isfinite(raw)) {
      copy_capped(std::string("sample_point_invalid"), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      return SYM_OP_INVALID_ARG;
    }
    x_value = raw;
  }

    if (!plot_form_check(expr, var)) {
      /* causa tipada por caso: simbolo livre vs forma fora da rota (mensagens distintas) */
      const char* why = "plot_form_unsupported";
      if (has_free_symbol_other_than(expr, var)) why = "symbol_not_bound";
      copy_capped(std::string(why), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      return SYM_OP_INVALID_ARG;
    }
    const std::optional<double> value = plot_eval(expr, var, x_value);
    if (!value || !std::isfinite(*value)) {
      copy_capped(std::string("sample_not_finite"), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      return SYM_OP_INVALID_ARG;
    }
    std::snprintf(out->text, sizeof(out->text), "%.6f", *value);
    out->n_entries = 1;
    out->exact = false;
    out->approximate = true;   /* rotulo honesto: a ilha dupla nunca diz 'exato' */
    (void)too_big;
    return SYM_OP_OK;
}

sm_status dispatch(void* user, sm_op op, const char* const* argv, int argc,
                   sm_result* out) {
  (void)user;
  if (out == NULL) {
    return SYM_OP_OK;
  }
  // [UIF-F2 / BATCH-ui-followups member 2] Uniform entry guard: eight frontier doors
  // (simplify, expand, factor, together, apart, cancel, trig_expand, trig_reduce) dereference
  // argv[0] before any arity check, so a direct engine call with argc=0/argv=NULL segfaulted. The
  // session door never produced this shape, but the public entry point exists; every affected door
  // now refuses through the named invalid-input channel BEFORE any argv access (same convention
  // family as SHC-221/SHC-222). Ops that already validated internally keep identical behavior.
  if (argc < 1 || argv == NULL) {
    return SYM_OP_INVALID_ARG;
  }
  memset(out, 0, sizeof(*out));
  out->n_entries = 1;
  switch (op) {
    case SYM_OP_EVAL: return op_eval(argv, argc, out);
    case SYM_OP_SAMPLE: return op_sample(argv, argc, out);
    case SYM_OP_DIFF: return op_diff(argv, argc, out);
    case SYM_OP_INTEGRATE: return op_integrate(argv, argc, out);
    case SYM_OP_LIMIT: return op_limit(argv, argc, out);
    case SYM_OP_TAYLOR: return op_taylor(argv, argc, out);
    case SYM_OP_SUM: return op_sum_product(argv, argc, out, false);
    case SYM_OP_PRODUCT: return op_sum_product(argv, argc, out, true);
    case SYM_OP_SIMPLIFY:
      return run_frontier_report_hyps(
          [](const Expression& e, const Assumptions& hyps) {
            return simplify_report(restore_declared_for_solve(e, std::vector<Expression>{}), hyps); },
          argv, argc, out, true);
    case SYM_OP_EXPAND:
      return run_pure_hyps([](const Expression& e, const Assumptions& hyps) {
                             return expand(restore_declared_for_solve(e, std::vector<Expression>{}), hyps); },
                           argv, argc, out);
    case SYM_OP_FACTOR: {
      // [SHC-226 / BATCH-ui-seam-fixes member 1] The factor door now routes through the PUBLIC
      // factor_report sibling (SHC-195) instead of pure factor(): interrupted scans and domain
      // refusals reach the user as typed statuses with named reasons via the SAME emission helper
      // extracted for SHC-223 (that extraction was built for exactly this moment). The report's
      // expression echoes the INPUT under refusal and is never published as an outcome.
      // Excecao: OutsidePolynomialDomain (ex.: 1/(x+1), ja fatorada como reciproca) nao é
      // erro — devolve a entrada intacta, como as demais transformacoes no-op.
      Expression e;
      sm_err_cat cat = SYM_ERR_NONE;
      Assumptions hyps;
      if (!text_to_expr(argv[0], &e, &cat) || !optional_assumptions(argv, argc, &hyps))
        return SYM_OP_INVALID_ARG;
      const Expression restored = restore_declared_for_solve(e, std::vector<Expression>{});
      const FrontierReport rep = factor_report(restored, hyps);
      if (rep.failed() && rep.reason == FailureDetail::OutsidePolynomialDomain) {
        bool too_big = false;
        out->n_entries = 1;
        out->exact = true;
        return expr_to_text(restored, out, &too_big) ? SYM_OP_OK : SYM_OP_RESOURCE_LIMIT;
      }
      return emit_frontier_report(rep, out);
    }
    case SYM_OP_TOGETHER:
      return run_frontier_report<>(
          [](const Expression& e) {
            return together_report(restore_declared_for_solve(e, std::vector<Expression>{})); },
          argv[0], out);
    case SYM_OP_APART: {
      // [SHC-223 / BATCH-ui-fixes member 2] apart(e[,x]): the second variable is advertised by
      // grammar.md and the CMD table but was silently dropped; the library's two-argument overload
      // (apart_report(expr, var), rational.hpp) existed unwired. Wiring the documented behavior is
      // the honest direction; shapes the overload refuses keep their named absence channel (DIR-8:
      // no lib capacity expansion in this batch).
      Expression apart_e, apart_v;
      sm_err_cat apart_cat = SYM_ERR_NONE;
      if (!text_to_expr(argv[0], &apart_e, &apart_cat)) {
        return SYM_OP_INVALID_ARG;
      }
      FrontierReport apart_rep;

        if (argc >= 2 && !text_to_expr(argv[1], &apart_v, &apart_cat)) {
          // [UIF-F1 / BATCH-ui-followups member 1] An UNPARSEABLE slot-2 is a documented refusal,
          // not a silent downgrade to the one-argument form: the verdict's faces (apart(e, 3+),
          // apart(e, @@)) previously fell back and published OK. Named invalid-input refusal, same
          // channel family and diagnostic style as SHC-222; parseable slots keep their exact paths.
          return SYM_OP_INVALID_ARG;
        }
        apart_e = restore_declared_for_solve(apart_e, std::vector<Expression>{});
        apart_rep = argc >= 2 ? apart_report(apart_e, apart_v) : apart_report(apart_e);
      if (apart_rep.failed() && argc < 2 && apart_rep.reason != FailureDetail::NotRationalizable) {
        /* Sem decomposicao a fazer (denominador constante, polo irredutivel, sem
         * simbolo unico...): a operacao devolve a entrada intacta, como factor/
         * simplify fazem — recusa so quando nem racionalizavel ela é. */
        bool too_big = false;
        out->n_entries = 1;
        out->exact = true;
        /* Sem fator unitario explicito: restore deixou Mul(1, (x^2+1)^-1), que o
         * renderer imprimia como " / (x^2+1)" (o caminho normal dobra antes). */
        Expression identity = apart_e;
        if (identity.type() == identity_of(AlgebraicNodeType::Mul) &&
            identity.args().size() >= 2u) {
          std::vector<Expression> kept;
          for (const Expression& f : identity.args()) {
            if (const auto rat = f.try_rational(); rat && rat->is_one()) continue;
            kept.push_back(f);
          }
          if (kept.size() == 1u) identity = kept[0];
          else if (!kept.empty()) identity = make_mul(kept);
        }
        return expr_to_text(identity, out, &too_big) ? SYM_OP_OK : SYM_OP_RESOURCE_LIMIT;
      }
      return emit_frontier_report(apart_rep, out);
    }
    case SYM_OP_CANCEL:
      return run_frontier_report<>(
          [](const Expression& e) {
            return cancel_report(restore_declared_for_solve(e, std::vector<Expression>{})); },
          argv[0], out);
    case SYM_OP_NUMERIC: return op_numeric(argv, argc, out);
    case SYM_OP_EQUIVALENT: return op_equivalent(argv, argc, out);
    case SYM_OP_SOLVE: return op_solve(argv, argc, out);
    case SYM_OP_REDUCE: return op_reduce(argv, argc, out);
    case SYM_OP_DEQ: return op_deq(argv, argc, out);
    case SYM_OP_FIX: return op_fix(argv, argc, out);
    case SYM_OP_LIST: return op_list(argv, argc, out);
    case SYM_OP_MAP: return op_map(argv, argc, out);
    case SYM_OP_APPLY: return op_apply(argv, argc, out);
    case SYM_OP_ROOTS: return op_roots(argv, argc, out);
    case SYM_OP_FIND_ROOT: return op_find_root(argv, argc, out);
    case SYM_OP_N_SUM: return op_n_series(argv, argc, out, false);
    case SYM_OP_N_PRODUCT: return op_n_series(argv, argc, out, true);
    case SYM_OP_N_INTEGRATE: return op_n_integrate(argv, argc, out);
    case SYM_OP_OPTIMIZE: return op_optimize(argv, argc, out);
    case SYM_OP_EVAL_AT: return op_eval_at(argv, argc, out);
    case SYM_OP_MATCHQ: return op_matchq(argv, argc, out);
    case SYM_OP_MATCH: return op_match(argv, argc, out);
    case SYM_OP_CASES: return op_cases(argv, argc, out);
    case SYM_OP_REPLACE_PAT: return op_replace_pat(argv, argc, out);
    case SYM_OP_TRIG_EXPAND: {

        Expression e;
        sm_err_cat cat = SYM_ERR_NONE;
        bool big = false;
        if (!text_to_expr(argv[0], &e, &cat)) {
          return SYM_OP_INVALID_ARG;
        }
        out->exact = true;
        Expression r = trig_expand(restore_declared_for_solve(e, std::vector<Expression>{}));
        if (r.is_null()) {
          return SYM_OP_ABSENT;
        }
        if (!expr_to_text(r, out, &big)) {
          return SYM_OP_RESOURCE_LIMIT;
        }
        return SYM_OP_OK;
    }
    case SYM_OP_TRIG_REDUCE: {

        Expression e;
        sm_err_cat cat = SYM_ERR_NONE;
        bool big = false;
        if (!text_to_expr(argv[0], &e, &cat)) {
          return SYM_OP_INVALID_ARG;
        }
        out->exact = true;
        Expression r = trig_reduce(restore_declared_for_solve(e, std::vector<Expression>{}));
        if (r.is_null()) {
          return SYM_OP_ABSENT;
        }
        if (!expr_to_text(r, out, &big)) {
          return SYM_OP_RESOURCE_LIMIT;
        }
        return SYM_OP_OK;
    }
    case SYM_OP_FULL_SIMPLIFY:
      return run_frontier_report_hyps(
          [](const Expression& e, const Assumptions& hyps) {
            return full_simplify_report(restore_declared_for_solve(e, std::vector<Expression>{}), hyps); },
          argv, argc, out, true);
    case SYM_OP_EXPAND_ALL:
      return run_pure_hyps([](const Expression& e, const Assumptions& hyps) {
                             return expand_all(restore_declared_for_solve(e, std::vector<Expression>{}), hyps); },
                           argv, argc, out);
    case SYM_OP_TRIG_FACTOR:
      return run_frontier_report<>(
          [](const Expression& e) { return trig_factor_report(e); }, argv[0], out);
    case SYM_OP_FUNCTION_EXPAND:
      return run_pure_hyps([](const Expression& e, const Assumptions& hyps) {
                             return function_expand(restore_declared_for_solve(e, std::vector<Expression>{})); },
                           argv, argc, out);
    case SYM_OP_POWER_EXPAND:
      /* lambda: o nome power_expand tem dois overloads no header (Assumptions/bool) */
      return run_pure_hyps([](const Expression& e, const Assumptions& hyps) {
                             return power_expand(restore_declared_for_solve(e, std::vector<Expression>{}), hyps); },
                           argv, argc, out);
    case SYM_OP_COMPLEX_EXPAND:
      return run_pure_hyps([](const Expression& e, const Assumptions& hyps) {
                             return complex_expand(restore_declared_for_solve(e, std::vector<Expression>{}), hyps); },
                           argv, argc, out);
    case SYM_OP_REFINE:
      return run_pure_hyps([](const Expression& e, const Assumptions& hyps) {
                             return refine(restore_declared_for_solve(e, std::vector<Expression>{}), hyps); },
                           argv, argc, out);
    case SYM_OP_PIECEWISE_EXPAND:
      return run_pure_hyps([](const Expression& e, const Assumptions& hyps) {
                             return piecewise_expand(restore_declared_for_solve(e, std::vector<Expression>{})); },
                           argv, argc, out);
    case SYM_OP_DECLARE_FN:
      return op_declare_fn(argv, argc, out); /* [DECL-FIRST] registro de declarações */
    case SYM_OP_SET_PRECISION: {
      /* [SPEC-A4/§5-alt-2] Setting de precisão da sessão (molde do transporte SYM_OP_DECLARE_FN:
       * a sessão notifica, o motor guarda). 'off' limpa; inteiro >=1 configura. A validação dura
       * é da borda numv (que rotula fonte:session|explicita); aqui só se guardava o dado. */
      if (argc != 1) return SYM_OP_INVALID_ARG;
      if (strcmp(argv[0], "off") == 0) {
        g_precision_setting_digits = 0;
        return SYM_OP_OK;
      }
      long long digits = 0;
      if (!parse_int_slot(argv[0], 1, &digits)) {
        return SYM_OP_INVALID_ARG;
      }
      g_precision_setting_digits = digits;
      return SYM_OP_OK;
    }
    case SYM_OP_APPROX: return op_approx(argv, argc, out);
    case SYM_OP_NSOLVE: return op_nsolve(argv, argc, out);
    case SYM_OP_SET_TOLERANCE: {
      /* 'off' limpa (volta a banda da maquina); decimal > 0 e finito configura. */
      if (argc != 1) return SYM_OP_INVALID_ARG;
      if (strcmp(argv[0], "off") == 0) {
        set_decision_tolerance(0.0);
        return SYM_OP_OK;
      }
      char* end = nullptr;
      const double v = std::strtod(argv[0], &end);
      if (end == argv[0] || *end != '\0' || !(v > 0.0) || !std::isfinite(v)) {
        return SYM_OP_INVALID_ARG;
      }
      set_decision_tolerance(v);
      return SYM_OP_OK;
    }
    default:
      return SYM_OP_NOT_SUPPORTED; /* operacao fora do contrato: nunca palpite */
  }
}


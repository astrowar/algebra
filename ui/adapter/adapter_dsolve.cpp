/* adapter_dsolve.cpp - dsolve (deq_*) e declaracoes de funcao
 * (extraido de symmath_adapter.cpp na Fase 3 do refactor do REPL). */
#include "adapter_common.h"

const char* g_declared_functions[64];
const char* g_declared_vars[64];
unsigned g_n_declared_functions = 0u;
static char g_declared_storage[64][32];
static char g_declared_var_storage[64][32];
const char* const kDeqClasses[] = {"direct", "separable", "linear", "constcoef",
                                   "exact",  "homog",    "bernoulli", "riccati", "laplace",
                                   "bessel", "parabolic_cylindrical"};

struct DeqTerm {
  bool is_derivative = false;   /* false ⇒ o próprio y (grau 0 da família) */
  long long order = 0;
  Expression coefficient;
};

/* protótipo: definição na seção das portas de EDO (usa deq_collect_factors/deq_fold). */
bool formal_differentiation_extend(const Expression& e, long long extra,
                                   const Expression& variable, Expression* out);

/* [DECL-FIRST/F2] protótipo: definição na seção das portas de EDO (usa o registro acima). */
bool declared_hypothesized_diff(const Expression& e, const Expression& variable,
                                long long order, Expression* out, const char** reason,
                                bool* var_covered);

bool declared_function_name(const Expression& e) {
  if (e.is_null() || e.type() != identity_of(AtomicNodeType::Symbol)) return false;
  const Identifier id = e.symbol_identity();
  if (id.empty()) return false;
  for (unsigned k = 0u; k < g_n_declared_functions; k++) {
    if (name_span_eq(id.data(), id.length(), g_declared_functions[k])) return true;
  }
  return false;
}

static bool valid_decl_name(const char* nm, unsigned len) {
  if (len == 0u || len > 31u) return false;
  for (unsigned i = 0u; i < len; i++) {
    const char c = nm[i];
    const bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                    ((c >= '0' && c <= '9') && i > 0u) || c == '_';
    if (!ok) return false;
  }
  return true;
}

sm_status op_declare_fn(const char* const* argv, int argc, sm_result* out) {
  if (argc < 1 || argc > 2 || argv == nullptr || argv[0] == nullptr) {
    copy_capped("declare_arity", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  /* [DECL-FIRST/F2] contract append-only: argc==2 leva (nome, variável) para o Assumptions
   * explícito dos gates; argc==1 segue declarando sem variável (hosts antigos). */
  const char* declared_var_text = (argc == 2) ? argv[1] : nullptr;
  if (argc == 2 && (declared_var_text == nullptr || !valid_decl_name(declared_var_text, (unsigned)strlen(declared_var_text)))) {
    copy_capped("declare_var_invalid", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  {
    unsigned len = (unsigned)strlen(argv[0]);
    if (len > 0u && argv[0][0] == '!') {
      /* remoção: rebind a valor / clear da sessão varrem o registro. Idempotente:
       * remover o que não existe não é erro (ausência ≠ falha). */
      const char* nm = argv[0] + 1;
      unsigned nlen = len - 1u;
      for (unsigned k = 0u; k < g_n_declared_functions; k++) {
        if (name_span_eq(nm, nlen, g_declared_functions[k])) {
          /* desloca AMBOS os arrays: g_declared_vars[k] aponta para o slot
           * de g_declared_var_storage da propria entrada; deslocar so o nome
           * deixava a entrada seguinte com a variavel da removida (medido:
           * declarar y=function(x), z=function(t); remover y; D(z,t) -> 0). */
          for (; k + 1u < g_n_declared_functions; k++) {
            g_declared_functions[k] = g_declared_functions[k + 1u];
            g_declared_vars[k] = g_declared_vars[k + 1u];
          }
          g_n_declared_functions--;
          break;
        }
      }
      return SYM_OP_OK;
    }
    if (!valid_decl_name(argv[0], len)) {
      copy_capped("declare_name_invalid", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      return SYM_OP_INVALID_ARG;
    }
    for (unsigned k = 0u; k < g_n_declared_functions; k++) {
      if (name_span_eq(argv[0], len, g_declared_functions[k])) {
        /* [DECL-FIRST/F2] redeclaração ATUALIZA a variável quando traz uma nova (medido:
         * 'y=function(t); y=function(x)' precisa mover o par — hypothesis FunctionOf da
         * segunda declaração é a vigente). Sem variável no argv: mantém o existente. */
        if (declared_var_text != nullptr) {
          unsigned vl = (unsigned)strlen(declared_var_text);
          for (unsigned t = 0u; t < vl; t++) g_declared_var_storage[k][t] = declared_var_text[t];
          g_declared_var_storage[k][vl] = '\0';
          g_declared_vars[k] = g_declared_var_storage[k];
        }
        return SYM_OP_OK;
      }
    }
    if (g_n_declared_functions >= 64u) {
      copy_capped("declaration_registry_full", out->qualifier,
                  sizeof(out->qualifier), NULL_BOOL());
      return SYM_OP_RESOURCE_LIMIT;
    }
    {
      unsigned t;
      for (t = 0u; t < len; t++) g_declared_storage[g_n_declared_functions][t] = argv[0][t];
      g_declared_storage[g_n_declared_functions][len] = '\0';
      if (declared_var_text != nullptr) {
        unsigned vl = (unsigned)strlen(declared_var_text);
        for (t = 0u; t < vl; t++) g_declared_var_storage[g_n_declared_functions][t] = declared_var_text[t];
        g_declared_var_storage[g_n_declared_functions][vl] = '\0';
        g_declared_vars[g_n_declared_functions] = g_declared_var_storage[g_n_declared_functions];
      } else {
        g_declared_vars[g_n_declared_functions] = nullptr;
      }
    }
    g_declared_functions[g_n_declared_functions] = g_declared_storage[g_n_declared_functions];
    g_n_declared_functions++;
    return SYM_OP_OK;
  }
}

/* [DSOLVE/DECLARED] Restaura aplicações de funções declaradas: a expansão da
 * sessão normaliza f(x) -> header f (convenção DSolve da casa), o que demotava
 * uma função de x para constante em coeficientes (dsolve(D(y,x)==f(x)*y) dava
 * exp(f*x)). Nas rotas do dsolve, símbolos declarados como função de alguma
 * variável voltam a custom_function(f, {var_declarada}) — EXCETO o dependente
 * (o header dele é o próprio desconhecido). Só assim o solver vê a dependência
 * em x e devolve intg(f(x), x) não avaliado em vez de tratar f como parâmetro. */
bool deq_declared_var_of(const char* name, const char** var_out) {
  for (unsigned k = 0u; k < g_n_declared_functions; k++) {
    if (g_declared_vars[k] == nullptr) continue;
    if (name_span_eq(name, (unsigned)sm_strlen(name), g_declared_functions[k])) {
      *var_out = g_declared_vars[k];
      return true;
    }
  }
  return false;
}

/* Núcleo da restauração: `excluded` lista os símbolos que são incógnitas do
 * problema (nunca restaurados como aplicação); todo outro header de função
 * declarada volta a custom_function(header, {var_declarada}). */
static Expression restore_declared_impl(const Expression& e,
                                        const std::vector<Expression>& excluded) {
  if (e.is_null()) return e;
  if (e.type() == identity_of(AtomicNodeType::Symbol)) {
    for (const Expression& excl : excluded) {
      if (!excl.is_null() && e.symbol_identity() == excl.symbol_identity()) return e;
    }
    const Identifier id = e.symbol_identity();
    if (!id.empty()) {
      const char* var = nullptr;
      if (deq_declared_var_of(id.data(), &var)) {
        const Expression app = custom_function(id, {symbol(var)});
        if (!app.is_null()) return app;
      }
    }
    return e;
  }
  const std::vector<Expression> children = e.args();
  if (children.empty()) return e;
  std::vector<Expression> rebuilt;
  bool changed = false;
  for (const Expression& child : children) {
    const Expression restored = restore_declared_impl(child, excluded);
    if (!restored.is_null() && !expr_equal(restored, child)) changed = true;
    rebuilt.push_back(restored.is_null() ? child : restored);
  }
  if (!changed) return e;
    if (is_kind(e.type(), AlgebraicNodeType::Add)) {
  return make_add(rebuilt);
  } else if (is_kind(e.type(), AlgebraicNodeType::Mul)) {
  /* Dropar fatores racionais 1: sem isto, Mul(1, (x^2+1)^-1) voltava como
   * 1 * (x^2+1)^-1 e o renderer imprimia " / (x^2+1)" (fator unitário explícito). */
  std::vector<Expression> kept;
  for (const Expression& child : rebuilt) {
    if (const auto rat = child.try_rational(); rat && rat->is_one()) continue;
    kept.push_back(child);
  }
  if (kept.empty()) return number(1);
  return kept.size() == 1u ? kept.front() : make_mul(kept);
  } else if (is_kind(e.type(), AlgebraicNodeType::Pow)) {
      if (rebuilt.size() != 2u) return e;
      return make_pow(rebuilt[0], rebuilt[1]);
  } else if (is_kind(e.type(), FunctionalNodeType::Fn)) {
      if (is_custom_function(e)) return custom_function(custom_function_name(e), rebuilt);
      return make_fn(e.fn_kind(), rebuilt);
  } else if (is_kind(e.type(), StructuralNodeType::List)) {
  return list(rebuilt);
  } else if (is_kind(e.type(), LogicNodeType::Relation)) {
      /* Relação (equação/desigualdade): sem este caso a restauração das
       * crianças era descartada — o solve via o header f como constante. */
      if (rebuilt.size() != 2u) return e;
      const auto kind = relation_kind_of(e);
      if (!kind) return e;
      switch (*kind) {
        case RelationKind::Equal: return cond_equal(rebuilt[0], rebuilt[1]);
        case RelationKind::NotEqual: return cond_not_equal(rebuilt[0], rebuilt[1]);
        case RelationKind::Less: return cond_less(rebuilt[0], rebuilt[1]);
        case RelationKind::Greater: return cond_greater(rebuilt[0], rebuilt[1]);
        case RelationKind::LessEq: return cond_leq(rebuilt[0], rebuilt[1]);
        case RelationKind::GreaterEq: return cond_geq(rebuilt[0], rebuilt[1]);
        default: return e;
      }
  } else if (is_kind(e.type(), CalculusNodeType::Derivative)) {
  {
      if (rebuilt.size() != 2u || !is_list(rebuilt[1])) return e;
      std::vector<long long> orders;
      for (const Expression& ord : rebuilt[1].args()) {
        const auto rat = ord.try_rational();
        if (!rat || !rat->is_integer() || !rat->numerator().fits_long_long()) return e;
        orders.push_back(rat->numerator().to_long_long());
      }
      return derivative_term(rebuilt[0], orders);
    }
  } else {
   return e;
  }

}

Expression deq_restore_declared(const Expression& e, const Expression& dependent) {
  const std::vector<Expression> excluded = dependent.is_null() ? std::vector<Expression>{}
                                                              : std::vector<Expression>{dependent};
  return restore_declared_impl(e, excluded);
}

/* [SOLVE/DECLARED] Mesma restauração para o solve: a sessão normaliza f(x) ->
 * header f antes do motor; sem restaurar, solve(a*x - f(x)==0, x) publicava
 * x = f * a^(-1) (f(x) demotado a constante). Restaura TODAS as incógnitas
 * como excluídas (sistemas multi-incógnita: um header igual a qualquer
 * desconhecida permanece símbolo). */
Expression restore_declared_for_solve(const Expression& e,
                                      const std::vector<Expression>& unknowns) {
  return restore_declared_impl(e, unknowns);
}

/* [DSOLVE-RAIZ] Diagnóstico honesto do caso medido: y'' + (2/5)·y = 0 exige frequência √(2/5), que NÃO é
 * racional, e o núcleo declara ResourceLimit ("não provei dentro do orçamento") — true, mas mudo sobre o
 * MOTIVO. Aqui a causa vira nome a partir da FORMA: para ordem 2 com coeficientes racionais, a razão
 * −p0/p2 tem raiz quadrada racional exatamente quando numerador e denominador são quadrados perfeitos.
 * Nada aqui muda veredicto: continua recusa; só deixa de ser genérica. */
/* [L-EXACT-SQRT] Duplicata eliminada: delega à face pública exact_sqrt (dono único em
 * src/internal/sqrt_detail via src/core/rational_value.cpp). A cópia anterior tinha teto
 * long long (quadrados grandes devolviam false); a delegação é mais forte e sem teto. */
bool deq_rational_is_square(const Rational& value) { return exact_sqrt(value).has_value(); }

/* [DSOLVE-ZERO] Famílias chegam com parcelas nulas da solução particular ('- (cos(2*x) * 0)'). Removê-las
 * é IDENTIDADE matemática — soma de zero não muda valor — e a linha ganha legibilidade sem tocar na prova:
 * o oráculo já confirmou a família antes desta borda. A poda é recursiva em somas e refaz o nó com make_add;
 * um único filho volta a ser ele mesmo (nada de lista de tamanho um). */
Expression deq_drop_zero_terms(const Expression& e) {
  if (e.is_null()) return e;
  /* [DSOLVE-ZERO/CABECA] Medido: y''−2y=0 publicava add(mul(<fn-sem-cabecalho>,C1),...) — esta poda
   * recursiva RECONSTRUÍA todo nó não-Add com make_fn(FnKind::None), apagando o cabeçalho do exp()
   * dentro de mul(C#k, exp(...)) (o comentário antigo dizia "inalcançável"; o ramo Mul torna o caso
   * REAL assim que qualquer descendente muda). Agora cada tipo se reconstrói pelo próprio construtor;
   * tipos exóticos voltam INTACTOS (poda incompleta é segura; cabeça perdida não é). */
  std::vector<Expression> rebuilt;
  bool changed = false;
  for (const auto& arg : e.args()) {
    const Expression child = deq_drop_zero_terms(arg);
    if (!child.is_null() && !expr_equal(child, arg)) changed = true;
    rebuilt.push_back(child.is_null() ? arg : child);
  }
    if (is_kind(e.type(), AlgebraicNodeType::Mul)) {
  {
      if (!changed || rebuilt.empty()) return e;
      /* PROVENIÊNCIA restrita ([DSOLVE-FOLD-ZERO/MUL]): fatores iguais a UM só são podados quando
       * ALGUM filho ORIGINAL era a exponencial degenerada foldada abaixo (exp(0·t)→1). Goldens sem
       * esse fold permanecem BYTE-A-BYTE — medido: o caso 66 ('x + 1 * (-x + C1)^(-1)') tem '1 *'
       * direto do motor e sobrevive intacto (a poda genérica o alterava por ruído da reconstrução
       * do Add). Identidade multiplicativa é apresentação, nunca decisão. */
      bool folded_from_exp = false;
      for (const Expression& original : e.args()) {
        if (original.type() != identity_of(FunctionalNodeType::Fn) || original.fn_kind() != FnKind::Exp) continue;
        const std::vector<Expression> exponent_arg = original.args();
        if (exponent_arg.size() != 1u) continue;
        const auto rat = expand(exponent_arg[0]).try_rational();
        if (rat.has_value() && rat->is_zero()) folded_from_exp = true;
      }
      if (!folded_from_exp) {
        /* Sem fold na vizinhança: CAMINHO LEGADA intacta (make_mul sobre os filhos recursados) —
         * goldens byte-a-byte preservados (medido: o corpus 39 dependia da reconstrução canônica
         * daqui para a ordem publicada do somatório interno). */
        return make_mul(rebuilt);
      }
      std::vector<Expression> keep_factors;
      for (Expression& factor : rebuilt) {
        const auto rat = expand(factor).try_rational();
        if (rat.has_value() && *rat == Rational{1}) continue;   // identidade multiplicativa
        keep_factors.push_back(std::move(factor));
      }
      if (keep_factors.empty()) return number(1);
      if (keep_factors.size() == 1u) return keep_factors.front();   // nada de lista de tamanho um
      return make_mul(keep_factors);
    }
  } else if (is_kind(e.type(), AlgebraicNodeType::Pow)) {
      if (!changed || rebuilt.size() != 2u) return e;
      return make_pow(rebuilt[0], rebuilt[1]);
  } else if (is_kind(e.type(), FunctionalNodeType::Fn)) {
  {
      /* [DSOLVE-FOLD-ZERO/EXP — item (a) do dono] Fold do expoente degenerado: exp(0·t)→1.
       * Medido antes: y''+0·x·y==0 publicava 'exp(0 * x) * C1 + exp(0 * x) * C2 * x' pela rota
       * <constcoef>; exp(0)=1 é identidade (zero como segunda verdade via expand+try_rational —
       * aritmética canon existente), e a família dobrada C1 + C2*x é a MESMA que o GT Wolfram
       * confirma (C[1]+x·C[2]). O fold roda ANTES do early-return !changed: medido — exp(0*x)
       * nao muda nenhum descendente na recursao (mul(0,x) intacto), logo `changed` ficava
       * false e o fold nunca disparava (dsolve(D(y,x)+D(y,x,2)==0,y) publicava 'exp(0 * x) * C2'). */
      if (e.fn_kind() == FnKind::Exp && rebuilt.size() == 1u) {
        const auto rat = expand(rebuilt[0]).try_rational();
        if (rat.has_value() && rat->is_zero()) return number(1);
      }
      if (!changed) return e;
      if (is_custom_function(e)) return custom_function(custom_function_name(e), rebuilt);
      return make_fn(e.fn_kind(), rebuilt);
    }
  } else if (is_kind(e.type(), StructuralNodeType::List)) {
      if (!changed) return e;
      return list(rebuilt);
  } else if (is_kind(e.type(), AlgebraicNodeType::Add)) {
      /* poda de parcelas nulas abaixo: cai no código comum após a cadeia */
  } else {
      return e;   /* Derivative/Hold/etc.: intacto — ausência de poda é seguro */
  }

  std::vector<Expression> keep;
  for (const auto& arg : rebuilt) {
    const auto rat = expand(arg).try_rational();
    if (rat && rat->is_zero()) continue;   /* parcela nula: identidade removível */
    keep.push_back(arg);
  }
  if (keep.empty()) return number(0);
  /* Normalizar depois de podar: refazer a soma manualmente deixa aninhamento que a gramática da linha
   * não relê, e a apresentação caía em verbatim canônico (medido). expand() devolve a forma única. */
  return expand(make_add(keep));
}

bool deq_symbol_text(const Expression& head, std::string* out) {
  if (head.type() != identity_of(AtomicNodeType::Symbol)) return false;
  const auto id = head.try_symbol_identity();
  if (!id) return false;
  *out = std::string(id->data(), id->length());
  return true;
}

std::optional<std::string> deq_class_name_of(const char* const* argv, int argc) {
  /* A classe é sempre o PRIMEIRO argumento textual; parseamos só ele (mesma gramática dos dois lados). */
  if (argc < 1 || argv[0] == nullptr) return std::nullopt;
  sm_parse_ctx ctx;
  memset(&ctx, 0, sizeof(ctx));
  const sm_u16 root = sm_parse(&ctx, argv[0]);
  if (root == (sm_u16)-1) return std::nullopt;
  Expression e;
  if (!convert(ctx, root, &e)) return std::nullopt;
  std::string name;
  if (!deq_symbol_text(e, &name)) return std::nullopt;
  return name;
}

void deq_refuse_qualifier(const char* reason, sm_result* out) {
  char buf[SYM_UI_MAX_QUAL];
  sm_cpy(buf, sizeof(buf), reason);
  copy_capped(buf, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
}

sm_status deq_publish(const SymbolicOdeResult& r, sm_result* out, bool* too_big) {
  const sm_status fs = map_failure(r.failure);
  if (fs != SYM_OP_OK) {
    /* Recusa carrega o PORQUE pelo canal tipado da casa (mesma disciplina das integrais). */
    deq_refuse_qualifier(failure_kind_name(r.failure), out);
    return fs;
  }
  if (r.family.is_null()) return SYM_OP_ABSENT;
  copy_capped(std::string(solve_status_name(r.status)), out->qualifier, sizeof(out->qualifier),
              NULL_BOOL());
  out->n_entries = 1;
  out->exact = r.residual_verified;   /* prova de residuo zero autoriza o rotulo forte */
  /* [DSOLVE-PODA-SEGURA] A poda é cosmética: se ela falhar por qualquer forma que a normalização não
   * aceite, a família ORIGINAL é publicada intacta. Medido antes: certos resultados devolviam
   * 'invalid-argument' espúrio porque a poda lançava dentro do mesmo try da porta — apresentação nunca
   * pode derrubar um resultado provado. */
  Expression cleaned = r.family;

    cleaned = deq_drop_zero_terms(r.family);
  sm_result cleaned_out = *out;
  if (!expr_to_text(cleaned, &cleaned_out, too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  *out = cleaned_out;
  /* [DSOLVE/NOME] A biblioteca nomeia constantes arbitrárias como 'C#1'; a gramática da linha NÃO tem
   * '#', então a apresentação caía em verbatim canônico (medido: mul(exp(mul(-1,x)),add(C#1,...))).
   * Renomear na borda ('C#k' → 'Ck') devolve a leitura infixada sem tocar a arvore nem a prova; é
   * alias de apresentação de um identificador GERADO pelo motor, nunca símbolo do usuário. */
  {
    char* scan = out->text;
    while ((scan = strstr(scan, "C#")) != nullptr) {
      memmove(scan + 1, scan + 2, strlen(scan + 2) + 1);
      scan += 1;
    }
  }
  std::string conds = format(r.conditions);
  if (!r.singular.empty()) {
    /* Solucoes perdidas por divisao nunca somem em silencio: entram nomeadas. */
    if (!conds.empty()) conds += "\n";
    conds += "solucoes_singulares:";
    for (size_t k = 0; k < r.singular.size(); k++) {
      if (k) conds += ",";
      conds += format(r.singular[k]);
    }
  }
  if (!conds.empty()) copy_capped(conds, out->conditions, sizeof(out->conditions), NULL_BOOL());
  return SYM_OP_OK;
}

Expression deq_fold(const Expression& e) {
  return e.is_null() ? Expression() : expand(e);
}

Expression deq_add(const Expression& a, const Expression& b) {
  if (a.is_null()) return b;
  if (b.is_null()) return a;
  return deq_fold(make_add({a, b}));
}


/* Achatar produtos aninhados ANTES de classificar fatores. Medido: 'dsolve(D(y,x,2)==4*y,y)' guardava
 * mul(-1,mul(4,y)) e o laço via UM fator (o Mul interno), que contém a dependente — caía em
 * nonlinear_dependent_term sem razão. Achatar é identidade algébrica (associação), não decisão nova. */
void deq_collect_factors(const Expression& node, std::vector<Expression>* out) {
  if (node.is_null()) return;
  if (node.type() == identity_of(AlgebraicNodeType::Mul)) {
    for (const auto& arg : node.args()) deq_collect_factors(arg, out);
    return;
  }
  out->push_back(node);
}

/* [DECL-FIRST/cadeia] CONSTRUÇÃO formal de d^extra/dx^extra sobre expressões compostas
 * exclusivamente por cadeia(s) de derivação de símbolos DECLARADOS + coeficientes livres-de-y.
 * Medições que motivam (lote 199 do dono): D(D(y,x),x) recusava <differentiate_absent> porque o
 * caminho avaliado CHAMA differentiate da lib — que devolve NULL para átomos Derivative — em vez
 * de CONSTRUIR o nó: diferenciação simbólica não precisa "calcular" nada para existir (convenção
 * CAS: deriva formal preservada até simplificação). Regra aplicada POR CONSTRUÇÃO (nada inventado):
 *   • Symbol declarado      ⇒ nó formal com ordens somadas;
 *   • Derivative            ⇒ SOME um nível à cadeia (peel validado: lista unitária por nível);
 *   • Mul                   ⇒ fator(es) suaves livres-de-todo-simbolo-declarado atravessam; UM
 *                             núcleo por construção (regra do monômio dos lotes anteriores);
 *   • Add                   ⇒ LINEARIDADE elementar distribui (y+x ⇒ y'+1) — soma NÃO é regra do
 *     produto; qualquer parcela irrecuperável aborta tudo (ausência ≠ meio-caminho publicado);
 *   • Qualquer outra forma (sin(y), y²…) ⇒ false: segue o caminho atual conservador e a missão
 *     pendente do motor (regra do produto formal) permanece registrada como proposta ao dono. */
bool expr_is_declared_symbol(const Expression& e) {
  return !e.is_null() && e.type() == identity_of(AtomicNodeType::Symbol) && declared_function_name(e);
}

static bool declared_chain_peel(const Expression& node, Expression* head, long long* orders_sum) {
  Expression cur = node;
  long long total = 0;
  while (is_derivative(cur)) {
    const std::vector<Expression> items = cur.args();
    if (items.size() != 2u || !is_list(items[1]) || items[1].args().size() != 1u) return false;
    const auto k = items[1].args().front().try_rational();
    if (!k || !k->is_integer() || !k->numerator().fits_long_long()) return false;
    const long long ki = k->numerator().to_long_long();
    if (ki < 0 || total > LLONG_MAX - ki) return false;
    total += ki;
    cur = items[0];
  }
  *head = cur;
  *orders_sum = total;
  return true;
}

/* [DECL-FIRST/F2] derivação da rota avaliada COM hypotheses explícitas: monta
 * Assumptions {function_of(sym,var)} por símbolo declarado que aparece em 'e' (par nome→
 * variável do canal SYM_OP_DECLARE_FN argc==2 — combinado com diff-operation F1 ac554bb) e
 * chama differentiate_with_reason N vezes (ordem repetida — padrão pinado no grupo
 * diff_op_ausencia_nomeada da lib). Expressões SEM símbolo declarado não montam hypothesis:
 * seguem o cálculo real ATUAL byte-idêntico (cos(x) etc. intactos). Ausência tipada sai pelo
 * literal normativo da lib quando disponível ('derivative_chain_undetermined'), senão pelo
 * local histórico 'differentiate_absent' — append-only dos dois lados. Retorna false quando
 * não há caminho: o chamador decide recusa/fallback. */
bool declared_hypothesized_diff(const Expression& e, const Expression& variable,
                                long long order, Expression* out, const char** reason,
                                bool* var_covered) {
  Assumptions hyps;
  bool any_declared = false;
  bool covered = false;
  for (unsigned k = 0u; k < g_n_declared_functions; k++) {
    if (!contains_symbol_of(e, symbol(g_declared_functions[k]))) continue;
    any_declared = true;
    if (g_declared_vars[k] != nullptr) {
      covered = true;
      hyps = hyps.with(value_of(function_of(symbol(g_declared_functions[k]), symbol(g_declared_vars[k]))));
    }
  }
  if (var_covered != nullptr) *var_covered = covered;
  if (!any_declared || order < 1) return false; /* sem declarado: caminho atual intacto */
  Expression cur = e;
  for (long long i = 0; i < order; i++) {
    FailureDetail r = FailureDetail::None;
    Expression step = differentiate_with_reason(cur, variable, hyps, &r);
    if (step.is_null()) {
      if (reason != nullptr && r != FailureDetail::None) *reason = failure_detail_name(r);
      return false;
    }
    cur = full_simplify(step);
  }
  *out = cur;
  return true;
}

bool formal_differentiation_extend(const Expression& e, long long extra,
                                   const Expression& variable, Expression* out) {
  if (e.is_null() || extra < 1) return false;
  if (expr_is_declared_symbol(e)) {
    *out = derivative_term(e, {extra});
    return true;
  }
    if (is_kind(e.type(), CalculusNodeType::Derivative)) {
  {
      Expression head;
      long long m = 0;
      if (!declared_chain_peel(e, &head, &m)) return false;
      if (!expr_is_declared_symbol(head)) return false; /* cadeia de quem não é declarado */
      if (m > LLONG_MAX - extra) return false;
      *out = derivative_term(head, {m + extra});
      return true;
    }
  } else if (is_kind(e.type(), AlgebraicNodeType::Mul)) {
  {
      std::vector<Expression> factors;
      deq_collect_factors(e, &factors);
      Expression smooth;
      Expression core;
      for (const Expression& f : factors) {
        bool touches = false;
        for (unsigned k = 0u; k < g_n_declared_functions; k++) {
          if (contains_symbol_of(f, symbol(g_declared_functions[k]))) { touches = true; break; }
        }
        if (touches) {
          if (!core.is_null()) return false; /* dois núcleos declarados: fora do desenho */
          core = f;
        } else {
          smooth = smooth.is_null() ? f : deq_fold(make_mul({smooth, f}));
        }
      }
      if (core.is_null()) return false; /* sem núcleo declarado: caminho de cálculo atual */
      Expression head;
      long long m = 0;
      if (!declared_chain_peel(core, &head, &m)) return false;
      if (!expr_is_declared_symbol(head)) return false;
      if (m > LLONG_MAX - extra) return false;
      Expression extended = derivative_term(head, {m + extra});
      if (smooth.is_null()) {
        *out = extended;
        return true;
      }
      if (extra > 1) {
        /* Leibniz por iteracao: a derivada primeira (regra do produto abaixo)
         * e depois `extra - 1` derivadas sobre o resultado, que ja e Add/Mul
         * de termos formais — a recursao distribui por parcela. */
        Expression first;
        if (!formal_differentiation_extend(e, 1, variable, &first)) return false;
        return formal_differentiation_extend(first, extra - 1, variable, out);
      }
      /* Regra do produto de primeira ordem: d(smooth*core) =
       * smooth'*core + smooth*core'. O fator suave e derivado de verdade
       * (ausencia tipada aborta: nada de meio-caminho publicado). */
      Expression dsmooth = full_simplify(differentiate(smooth, variable));
      if (dsmooth.is_null()) return false;
      Expression term_core = deq_fold(make_mul({dsmooth, derivative_term(head, {m})}));
      Expression term_ext = deq_fold(make_mul({smooth, extended}));
      *out = deq_fold(make_add({term_core, term_ext}));
      return true;
    }
  } else if (is_kind(e.type(), AlgebraicNodeType::Add)) {
  {
      /* LINEARIDADE: parcelas que TOCAM símbolos declarados estendem formalmente; parcelas
       * livres seguem por identidade (d/dx(x)=1 já é cálculo legítimo do caminho antigo —
       * aqui o termo entra como está e a SOMA preserva a estrutura formal). Qualquer parcela
       * tocada irrecuperável aborta tudo (ausência ≠ meio-caminho publicado). */
      bool touches_any = false;
      for (const Expression& part : e.args()) {
        for (unsigned k = 0u; k < g_n_declared_functions; k++) {
          if (contains_symbol_of(part, symbol(g_declared_functions[k]))) { touches_any = true; break; }
        }
        if (touches_any) break;
      }
      if (!touches_any) return false; /* nada declarado envolvido: caminho de cálculo atual */
      std::vector<Expression> parts;
      for (const Expression& part : e.args()) {
        bool part_touches = false;
        for (unsigned k = 0u; k < g_n_declared_functions; k++) {
          if (contains_symbol_of(part, symbol(g_declared_functions[k]))) { part_touches = true; break; }
        }
        if (part_touches) {
          Expression p;
          if (!formal_differentiation_extend(part, extra, variable, &p)) return false;
          parts.push_back(p);
        } else {
          /* linha suave: derivação REAL pela lib é legítima (funções comuns não dependem
           * de declaração); ausência tipada aborta tudo — nada de meio-caminho. */
          const auto dv_result = differentiate(part, variable, extra);
          if (!ok(dv_result)) return false;
          Expression dv = full_simplify(value_of(dv_result));
          if (dv.is_null()) return false;
          parts.push_back(dv);
        }
      }
      *out = deq_fold(make_add(parts));
      return true;
    }
  } else {
      return false; /* sin(y), y²…: conservador — regra do produto à mão é vedada */
  }

}



/* argv[0] é relação 'lhs == rhs'? Senão esta rota não se aplica e a porta segue pelo vocabulário de
 * classes — ausência nomeada em vez de exceção atravessando borda. */
bool deq_parse_relation(const char* text, Expression* lhs, Expression* rhs,
                        bool* parsed_as_expression) {
  if (parsed_as_expression != nullptr) *parsed_as_expression = false;
  sm_parse_ctx ctx;
  memset(&ctx, 0, sizeof(ctx));
  /* [D-RECUSA-NOMEADA/CMD] esta porta usa o PRÓPRIO contexto e chamava convert direto — a causa
   * tipada da conversão (conv_refuse) não chegava ao qualifier e dsolve caía no canal genérico
   * cru nas bordas de D (medido: 'dsolve(D(D(y,x)/8.1)==0,y)' sem literal). Mesmo reset do
   * text_to_expr: causa velha nunca vira qualificante da porta atual. */
  g_conv_outcome = CONV_OK;
  g_conv_qualifier = nullptr;
  const sm_u16 root = sm_parse(&ctx, text);
  if (root == (sm_u16)-1) return false;
  const sm_node& node = ctx.nodes[root];
  if (node.kind != SYM_N_EQ || node.n_kids != 2u) {
    /* [AUDIT-§6.2/GAP-1] parseou como EXPRESSÃO mas não é RELAÇÃO ('y+y' em dsolve(y+y,y)): a
     * causa é nomeável e acionável — a forma-equação da porta consome apenas 'lhs==rhs'. O flag
     * deixa o chamador publicar o literal certo no qualifier (ausência sobre silêncio). */
    if (parsed_as_expression != nullptr) *parsed_as_expression = true;
    return false;
  }
  Expression left, right;
  if (!convert(ctx, ctx.kids[node.kids_off], &left)) return false;
  if (!convert(ctx, ctx.kids[node.kids_off + 1], &right)) return false;
  if (left.is_null() || right.is_null()) return false;
  *lhs = left;
  *rhs = right;
  return true;
}

/* [DSOLVE/Q-NULO] A biblioteca distingue homogênea de não-homogênea por spec.qx.is_null(), NÃO por valor
 * zero (medido: passar number(0) mandava y''+2y=0 para a rota de variação de parâmetros, que exige
 * integrais específicos e devolvia recusa). Zero normalizado vira AUSÊNCIA declarada — mesma matemática,
 * porta certa. */

/* [DSOLVE/ESCOPO-LOCAL] léxico mínimo de identificadores + comparação de span
 * (o núcleo C99 tem os accessors, mas o tradutor não enxerga esse header interno;
 * regras idênticas às de ui/src/parser.c para não divergir na borda). */
static bool sym_ident_start(unsigned char c) {
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
}

static bool sym_ident_cont(unsigned char c) {
  return sym_ident_start(c) || (c >= '0' && c <= '9');
}

static bool span_text_eq(const char* a, const char* b, unsigned n) {
  for (unsigned t = 0u; t < n; t++) {
    if (a[t] != b[t]) return false;
  }
  return true;
}

sm_status deq_equation_route(const char* const* argv, int argc, sm_result* out) {
  if (argc < 2 || argc > 6) return SYM_OP_INVALID_ARG;
  /* [DSOLVE/IVP] Forma de valor inicial (mínima, sem mudança de gramática de
   * comando): args extras APÓS o dependente são condições iniciais.
   *   dsolve(eq, y, x0, y0)            variável inferida do primeiro D(...)
   *   dsolve(eq, y, x, x0, y0)         variável explícita
   *   dsolve(eq, y, x0, y0, y'(x0))    variável inferida + derivada inicial
   *   dsolve(eq, y, x, x0, y0, y'(x0)) variável explícita + derivada inicial
   * argv[2] identificador NU marca a variável explícita; não-identificador
   * (0, 1, pi, ...) marca x0 com variável inferida. dsolve(eq,y,x,0) (sem
   * y0) cai no fallback dsolve_arg_count. A solução usa ode_solve_ivp da
   * lib (família geral verificada + constantes fixadas por sistema linear
   * exato); subdeterminado/inconsistente => recusas nomeadas abaixo. */
  const auto is_bare_ident = [](const char* s) {
    if (s == nullptr || !sym_ident_start((unsigned char)s[0])) return false;
    for (unsigned i = 1; s[i] != '\0'; ++i)
      if (!sym_ident_cont((unsigned char)s[i])) return false;
    return true;
  };
  bool explicit_var = argc == 3;
  bool iv_present = false;
  int iv_x0_idx = -1, iv_y0_idx = -1, iv_dy_idx = -1;
  if (argc == 4) {
    if (is_bare_ident(argv[2])) return SYM_OP_INVALID_ARG;
    iv_present = true; iv_x0_idx = 2; iv_y0_idx = 3;
  } else if (argc == 5) {
    iv_present = true;
    if (is_bare_ident(argv[2])) { explicit_var = true; iv_x0_idx = 3; iv_y0_idx = 4; }
    else { iv_x0_idx = 2; iv_y0_idx = 3; iv_dy_idx = 4; }
  } else if (argc == 6) {
    if (!is_bare_ident(argv[2])) return SYM_OP_INVALID_ARG;
    explicit_var = true; iv_present = true; iv_x0_idx = 3; iv_y0_idx = 4; iv_dy_idx = 5;
  }
  /* [DSOLVE/ESCOPO-LOCAL] refinamento do dono: a ASSINATURA estabelece o contexto — a aridade
   * LEGADA (eq, dependente, variável), que já segue a convenção Wolfram DSolve[eq,y,x], registra
   * DEP como FUNÇÃO DE VAR dentro do escopo DESTA chamada: aplicações dep(var) na equação
   * normalizam para o header canônico dep ANTES do parse (aplicações não sobrevivem ao portão
   * fechado de nomes do parser — medido). Sem promotion global silenciosa; o canal global
   * 'y = function(x)' segue complementar (a expansão da sessão roda antes e ambos convergem
   * para o MESMO header). Coerência: dependente==variável vira recusa nomeada acionável
   * (medido antes: 'dsolve(..,y,y)' publicava família ABSURDA 'C1 - y'). */
  char eq_text[SYM_UI_MAX_TEXT];
  const char* eq_src = argv[0];
  if (explicit_var) {
    unsigned d0 = 0, d1 = (unsigned)sm_strlen(argv[1]);
    unsigned v0 = 0, v1 = (unsigned)sm_strlen(argv[2]);
    bool dep_ident = d1 > 0u && sym_ident_start((unsigned char)argv[1][0]);
    bool var_ident = v1 > 0u && sym_ident_start((unsigned char)argv[2][0]);
    unsigned t;
    for (t = 1u; dep_ident && t < d1; t++) dep_ident = sym_ident_cont((unsigned char)argv[1][t]);
    for (t = 1u; var_ident && t < v1; t++) var_ident = sym_ident_cont((unsigned char)argv[2][t]);
    (void)d0; (void)v0;
    if (dep_ident && var_ident) {
      if (d1 == v1 && span_text_eq(argv[1], argv[2], d1)) {
        copy_capped("dependent_is_variable", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
        return SYM_OP_INVALID_ARG;
      }
      {
        unsigned n = 0;
        unsigned i = 0;
        unsigned alen = (unsigned)sm_strlen(argv[0]);
        while (i < alen) {
          if (sym_ident_start((unsigned char)argv[0][i]) &&
              (i == 0u || !sym_ident_cont((unsigned char)argv[0][i - 1u]))) {
            unsigned j = i;
            while (j < alen && sym_ident_cont((unsigned char)argv[0][j])) j++;
            if ((j - i) == d1 && span_text_eq(argv[0] + i, argv[1], d1)) {
              unsigned k2 = j;
              while (k2 < alen && (argv[0][k2] == ' ' || argv[0][k2] == '\t')) k2++;
              if (k2 < alen && argv[0][k2] == '(') {
                unsigned depth = 1u;
                unsigned q = k2 + 1u;
                while (q < alen && depth > 0u) {
                  if (argv[0][q] == '(') depth++;
                  else if (argv[0][q] == ')') { depth--; if (depth == 0u) break; }
                  q++;
                }
                unsigned a0 = k2 + 1u, a1 = q;
                while (a0 < a1 && (argv[0][a0] == ' ' || argv[0][a0] == '\t')) a0++;
                while (a1 > a0 && (argv[0][a1 - 1u] == ' ' || argv[0][a1 - 1u] == '\t')) a1--;
                bool arg_is_var = ((a1 - a0) == v1) &&
                    (v1 == 0u || span_text_eq(argv[0] + a0, argv[2], v1));
                if (!(q < alen && depth == 0u)) {
                  /* grupo inclosedo: deixa ao parser (recusa existente) */
                } else if (arg_is_var) {
                  if (n + d1 + 1u > sizeof(eq_text)) {
                    copy_capped("text_capacity_exceeded", out->qualifier,
                                sizeof(out->qualifier), NULL_BOOL());
                    return SYM_OP_INVALID_ARG;
                  }
                  {
                    unsigned w;
                    for (w = 0; w < d1; w++) eq_text[n++] = argv[0][i + w];
                  }
                  i = q + 1u;
                  continue;
                } else {
                  /* aplicação com OUTRO argumento sob escopo declarado: recusa nomeada
                   * (ausência ≠ palpite — normalizar aqui publicaria a equação trocada) */
                  copy_capped("application_declared_variable_mismatch",
                              out->qualifier, sizeof(out->qualifier), NULL_BOOL());
                  return SYM_OP_NOT_SUPPORTED;
                }
                /* forma fora do desenho (args compostos): cópia verbatim abaixo */
              }
            }
            {
              unsigned w = i;
              while (w < j && n + 1u <= sizeof(eq_text)) eq_text[n++] = argv[0][w++];
            }
            i = j;
            continue;
          }
          if (n + 1u > sizeof(eq_text)) {
            copy_capped("text_capacity_exceeded", out->qualifier,
                        sizeof(out->qualifier), NULL_BOOL());
            return SYM_OP_INVALID_ARG;
          }
          eq_text[n++] = argv[0][i++];
        }
        eq_text[n] = '\0';
        eq_src = eq_text;
      }
    }
  }
  Expression lhs, rhs;
  bool parsed_as_expression = false;
  if (!deq_parse_relation(eq_src, &lhs, &rhs, &parsed_as_expression)) {
    /* [D-RECUSA-NOMEADA/CMD] recusa DE-CONVERSÃO dentro da equação ganha a causa tipada no
     * qualifier (mesmo padrão DIR-8 do op_eval); sintaxe/argv continuam sem qualifier. */
    // Qualificadores de forma-equação só valem para argc<=3: com argc 4..6 a
    // rota cai para as classes (riccati etc.) e o qualifier histórico é o
    // canal dsolve_arg_count / entrada-inválida sem literal (pin 67).
    if (argc <= 3 && g_conv_outcome == CONV_OP_REFUSED && g_conv_qualifier != nullptr) {
      copy_capped(g_conv_qualifier, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      if (g_conv_detail_ptr != nullptr) {
        copy_capped(g_conv_detail_ptr, out->conditions, sizeof(out->conditions), NULL_BOOL());
      }
    } else if (argc <= 3 && parsed_as_expression) {
      /* [AUDIT-§6.2/GAP-1] cabeça parseável mas SEM '==' → a forma-equação exige relacao:
       * literal append-only no canal qualifier (antes: recusa crua 'entrada invalida'). */
      copy_capped("dsolve_equation_form_requires_relation", out->qualifier,
                  sizeof(out->qualifier), NULL_BOOL());
    }
    return SYM_OP_INVALID_ARG;
  }
  Expression dependent = symbol("y");
  Expression variable = symbol("x");
  {
    sm_err_cat cat = SYM_ERR_NONE;
    if (!text_to_expr(argv[1], &dependent, &cat) || dependent.is_null()) {
      return SYM_OP_INVALID_ARG;
    }
  }
  if (explicit_var) {
    sm_err_cat var_cat = SYM_ERR_NONE;
    if (!text_to_expr(argv[2], &variable, &var_cat) || variable.is_null()) {
      return SYM_OP_INVALID_ARG;
    }
  } else {
    /* [DSOLVE/VAR-DEFAULT] BUG medido: sem 3º argumento o default era sempre x, mas o nó
     * Derivative NÃO guarda a variável (a conversão formal descarta D(f,r)'s r) —
     * dsolve(D(F,r)==r/(r^2+1)^(3/2), F) publicava r*(r^2+1)^(-3/2)*x + C1, família
     * auto-consistente com a variável ERRADA (o resíduo fecha em x, não em r). A variável
     * só sobrevive no texto bruto: extrai-se do PRIMEIRO D(...) de eq_src (argumento 2,
     * identificador nu); sem D ou forma não-identificadora, mantém-se o default x. */
    const char* scan = eq_src;
    while (*scan != '\0') {
      if (*scan == 'D' && (scan == eq_src || !(sym_ident_cont((unsigned char)scan[-1]))) &&
          scan[1] == '(') {
        unsigned depth = 0;
        const char* p = scan + 2;
        const char* arg_start = nullptr;
        unsigned arg_index = 0;
        for (; *p != '\0'; ++p) {
          if (*p == '(') ++depth;
          if (*p == ')') {
            if (depth == 0) break;
            --depth;
          }
          if (*p == ',' && depth == 0) {
            if (arg_index == 1 && arg_start != nullptr) {
              char name_buf[64];
              unsigned ni = 0;
              for (const char* q = arg_start; q < p && ni + 1u < sizeof(name_buf); ++q) {
                if (*q == ' ' || *q == '\t') continue;
                name_buf[ni++] = *q;
              }
              name_buf[ni] = '\0';
              bool bare_ident = ni > 0u && sym_ident_start((unsigned char)name_buf[0]);
              for (unsigned qi = 1; bare_ident && qi < ni; ++qi)
                bare_ident = sym_ident_cont((unsigned char)name_buf[qi]);
              if (bare_ident) variable = symbol(name_buf);
            }
            arg_index = 1;
            arg_start = p + 1;
          } else if (depth == 0 && arg_start == nullptr && arg_index == 0) {
            arg_start = p;
          }
        }
        if (arg_index == 1 && arg_start != nullptr && *p == ')') {
          char name_buf[64];
          unsigned ni = 0;
          for (const char* q = arg_start; q < p && ni + 1u < sizeof(name_buf); ++q) {
            if (*q == ' ' || *q == '\t') continue;
            name_buf[ni++] = *q;
          }
          name_buf[ni] = '\0';
          bool bare_ident = ni > 0u && sym_ident_start((unsigned char)name_buf[0]);
          for (unsigned qi = 1; bare_ident && qi < ni; ++qi)
            bare_ident = sym_ident_cont((unsigned char)name_buf[qi]);
          if (bare_ident) variable = symbol(name_buf);
        }
        break;  /* só o primeiro D decide (equações misturadas de variáveis são fora de escopo) */
      }
      ++scan;
    }
  }
  Expression iv_x0, iv_y0, iv_dy0;
  if (iv_present) {
    sm_err_cat ic_cat = SYM_ERR_NONE;
    if (!text_to_expr(argv[iv_x0_idx], &iv_x0, &ic_cat) || iv_x0.is_null() ||
        !text_to_expr(argv[iv_y0_idx], &iv_y0, &ic_cat) || iv_y0.is_null() ||
        (iv_dy_idx >= 0 && (!text_to_expr(argv[iv_dy_idx], &iv_dy0, &ic_cat) || iv_dy0.is_null())))
      return SYM_OP_INVALID_ARG;
  }
  /* Tudo para um lado sem normalizar ANTES da classificação: expand() sobre um nó de derivação formal
   * reescreve a estrutura (medido: 'D(y,x)^2+y==0', que deveria cair em forma não-linear reconhecida,
   * chegava ao núcleo como outra coisa e respondia invalid-argument). A normalização aritmética fica nas
   * mãos do classificador, termo a termo, onde ela é necessária e visível. */
  /* [DSOLVE/DECLARED] f(x) declarado volta a aplicação (exceto o dependente):
   * coeficientes com função de x não podem virar constante silenciosamente. */
  const Expression eq = make_add({deq_restore_declared(lhs, dependent),
                                  make_mul({number(-1), deq_restore_declared(rhs, dependent)})});
  /* [P0/ode] Classificação na lib: classify_ode_equation devolve OdeSpec PRONTO (lado livre
   * já negado, qx nulo-de-fato já convertido em ausência nas classes homogêneas — ex-
   * free_side_of/deq_nonzero_or_null) + motivo tipado. Este wrapper só publica. */
  const OdeClassificationResult found = classify_ode_equation(eq, dependent, variable);
  if (!found.ok) {
    /* O canal de qualifier guarda SYM_UI_MAX_QUAL bytes com NUL: o literal do motivo é
     * curto o bastante para nunca chegar TRUNCADA no meio de uma palavra. */
    copy_capped(ode_classification_reason_name(found.reason), out->qualifier,
                sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_NOT_SUPPORTED;
  }

    bool too_big = false;
    SymbolicOdeResult result;
    if (iv_present) {
      std::vector<OdeInitialValue> conditions;
      conditions.push_back(OdeInitialValue{0, iv_x0, iv_y0});
      if (iv_dy_idx >= 0) conditions.push_back(OdeInitialValue{1, iv_x0, iv_dy0});
      const SymbolicIvResult iv = ode_solve_ivp(found.spec, conditions);
      if (iv.failure != FailureKind::None) {
        SymbolicOdeResult failed_pub;
        failed_pub.failure = iv.failure;
        return deq_publish(failed_pub, out, &too_big);
      }
      if (iv.inconsistent) {
        copy_capped("dsolve_ivp_inconsistent", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
        return SYM_OP_NOT_SUPPORTED;
      }
      if (!iv.determined || iv.solution.is_null()) {
        copy_capped("dsolve_ivp_underdetermined", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
        return SYM_OP_NOT_SUPPORTED;
      }
      result.family = iv.solution;
      result.status = SolveStatus::Generic;
      result.failure = FailureKind::None;
      result.residual_verified = true;
      result.conditions = iv.conditions;
    } else {
      result = ode_solve_exact(found.spec);
    }
    /* [DSOLVE/D-COEF-SIMBOLICO] A condição nonzero(líder) declarada pela classificação entra no canal
     * de condições do RESULTADO antes da publicação (mesmo bloco 'condicoes:' dos paramétricos,
     * precedente airy-parametric caso 112): a divisão por k pressupõe k≠0 e isso VIAJA visível. */
    if (!found.cond_nonzero.is_null() && result.failure == FailureKind::None) {
      result.conditions = result.conditions.with(nonzero(found.cond_nonzero));
    }
    const sm_status fs = deq_publish(result, out, &too_big);
    /* [DSOLVE-RAIZ] A recusa muda de genérica para específica quando a FORMA explica o motivo: ordem 2 com
     * coeficiente que exige raiz quadrada irracional (medido em 'dsolve(D(y,x,2)+0.4*y==0,y)', que
     * respondia só <resource-limit>). Vem DEPOIS da publicação porque ela grava o motivo cru do motor —
     * inverter a ordem era o defeito medido nesta etapa. Veredicto permanece recusa; só o nome aparece. */
    if (fs != SYM_OP_OK && result.failure == FailureKind::ResourceLimit &&
        found.spec.kind == OdeClass::ConstantCoefficients && found.spec.order == 2 &&
        found.spec.coeffs.size() == 3u) {
      const Expression ratio = expand(make_mul({make_mul({number(-1), found.spec.coeffs[0]}),
                                               make_pow(found.spec.coeffs[2], number(-1))}));
      const auto rat = ratio.try_rational();
      if (rat && !deq_rational_is_square(*rat)) {
        /* Duas causas distintas, medidas depois da construção direta de segunda ordem:
         *   razão positiva irracional → as exponenciais com pow(Δ,1/2) resolvem; se ainda recusar,
         *     o motivo é a prova e o nome diz isso;
         *   razão negativa (par conjugado) → cos/sin de argumento radical: a canonização do resíduo
         *     não fecha hoje. O que falta é o PROVADOR, não a construção — e o literal precisa dizer.
         */
        const bool negative_ratio = rat->numerator().fits_long_long() &&
                                    rat->numerator().to_long_long() < 0;
        copy_capped(negative_ratio ? "trig_residual_unproved" : "real_root_residual_unproved",
                    out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      }
    }
    if (fs == SYM_OP_OK) {
      /* A classe DETECTADA viaja no qualifier: quem lê precisa saber qual forma o motor assumiu. */
      copy_capped(ode_classification_reason_name(found.reason), out->qualifier,
                  sizeof(out->qualifier), NULL_BOOL());
    }
    return fs;
}

/* Rota por-classe sobre Expressões já convertidas (args[0] = símbolo da classe).
 * Compartilhada pelo CMD (op_deq, que parseia argv) e pela forma-expressão
 * (eval_expression_op): a CMD publica via deq_publish; a forma-expressão
 * devolve `result.family` direto (status/condições caem, como em `solve`).
 * shape_ok=false ⇒ aridade/tipo fora do contrato (unknown_class distingue a
 * classe fora do vocabulário); refusal ⇒ capacidade ausente nomeada. */
DeqClassOutcome deq_class_solve(const std::vector<Expression>& args) {
  DeqClassOutcome outcome;
  if (args.empty() || args[0].type() != identity_of(AtomicNodeType::Symbol)) return outcome;
  std::string cls;
  if (!deq_symbol_text(args[0], &cls)) return outcome;
  auto get_arg = [&](std::size_t index, Expression* target) -> bool {
    if (index >= args.size() || args[index].is_null()) return false;
    *target = args[index];
    return true;
  };
  const std::size_t argc = args.size();
  /* [DSOLVE/VAR-INFER] inferência CONSERVADORA de variável independente/dependente
   * quando o argumento opcional é omitido: só se a expressão tem EXATAMENTE um símbolo
   * livre distinto. Antes, `dsolve(direct, t^2, 1)` publicava `t^2*x + C1` (integrava
   * em x — a mesma classe de captura do fix da rota de equação). Ambiguidade (>1
   * símbolo) mantém o default da lib (x/y) — nunca adivinhar entre candidatos. */
  auto infer_unique_symbol = [](const Expression& e, Expression* out) -> bool {
    std::vector<Expression> free_symbols;
    collect_free_symbols(e, free_symbols);
    if (free_symbols.empty()) return false;
    const Expression first = free_symbols.front();
    for (const Expression& s : free_symbols)
      if (!expr_equal(s, first)) return false;
    *out = first;
    return true;
  };
  if (cls == "laplace") {
    outcome.shape_ok = true;
    outcome.refusal = "no_laplace_transform";
    return outcome;
  }
  if (cls == "exact") {
    if (argc < 3) return outcome;
    OdeExactSpec es;
    if (!get_arg(1, &es.mx) || !get_arg(2, &es.nx)) return outcome;
    if (argc >= 4 && !get_arg(3, &es.x_variable)) return outcome;
    if (argc >= 5 && !get_arg(4, &es.y_variable)) return outcome;
    Expression exact_dep = es.y_variable.is_null() ? symbol("y") : es.y_variable;
    es.mx = deq_restore_declared(es.mx, exact_dep);
    es.nx = deq_restore_declared(es.nx, exact_dep);
    /* Sem inferência aqui: mx com um único símbolo livre é AMBÍGUO (∂M/∂x = y
     * ou ∂M/∂y = y) — a convenção x/y da lib é o default; variável renomeada
     * exige os argumentos explícitos (dsolve(exact, 2*t, 2*u, t, u)). */
    outcome.shape_ok = true;
    outcome.result = ode_solve_exact_differential(es);
    return outcome;
  }
  if (cls == "homog") {
    OdeHomogeneousSpec hs;
    if (!get_arg(1, &hs.ratio_function)) return outcome;
    if (argc >= 3 && !get_arg(2, &hs.variable)) return outcome;
    if (argc >= 4 && !get_arg(3, &hs.dependent)) return outcome;
    Expression homog_dep = hs.dependent.is_null() ? symbol("y") : hs.dependent;
    hs.ratio_function = deq_restore_declared(hs.ratio_function, homog_dep);
    outcome.shape_ok = true;
    outcome.result = ode_solve_homogeneous(hs);
    return outcome;
  }
  if (cls == "bernoulli") {
    if (argc < 4) return outcome;
    OdeBernoulliSpec bs;
    if (!get_arg(1, &bs.px) || !get_arg(2, &bs.qx) || !get_arg(3, &bs.exponent)) return outcome;
    if (argc >= 5 && !get_arg(4, &bs.variable)) return outcome;
    if (argc >= 6 && !get_arg(5, &bs.dependent)) return outcome;
    Expression bern_dep = bs.dependent.is_null() ? symbol("y") : bs.dependent;
    bs.px = deq_restore_declared(bs.px, bern_dep);
    bs.qx = deq_restore_declared(bs.qx, bern_dep);
    bs.exponent = deq_restore_declared(bs.exponent, bern_dep);
    if (argc < 5 && !infer_unique_symbol(bs.px, &bs.variable)) infer_unique_symbol(bs.qx, &bs.variable);
    outcome.shape_ok = true;
    outcome.result = ode_solve_bernoulli(bs);
    return outcome;
  }
  const Expression default_dependent = symbol("y");
  OdeSpec spec;
  bool constcoef_direct_order0 = false;  /* [DSOLVE/CONSTCOEF-DEGENERADO] ordem 0 após trim */
  if (cls == "direct") {
    if (argc < 3) return outcome;
    Expression f, order_expr;
    if (!get_arg(1, &f) || !get_arg(2, &order_expr)) return outcome;
    f = deq_restore_declared(f, default_dependent);
    const auto order = order_expr.try_rational();
    if (!order || !order->is_integer()) return outcome;
    if (!order->numerator().fits_long_long()) return outcome;
    spec.kind = OdeClass::DirectIntegrate;
    spec.fx = f;
    spec.order = order->numerator().to_long_long();
    if (argc >= 4 && !get_arg(3, &spec.variable)) return outcome;
    if (argc < 4) infer_unique_symbol(f, &spec.variable);
  } else if (cls == "separable") {
    if (argc < 3) return outcome;
    Expression fx, gy;
    if (!get_arg(1, &fx) || !get_arg(2, &gy)) return outcome;
    fx = deq_restore_declared(fx, default_dependent);
    {
      std::vector<Expression> gy_symbols;
      collect_free_symbols(gy, gy_symbols);
      bool gy_unique_declared = gy_symbols.size() == 1u && gy_symbols.front().type() == identity_of(AtomicNodeType::Symbol);
      if (gy_unique_declared) {
        const char* dv = nullptr;
        gy_unique_declared = deq_declared_var_of(gy_symbols.front().symbol_identity().data(), &dv);
      }
      if (!gy_unique_declared) gy = deq_restore_declared(gy, default_dependent);
    }
    spec.kind = OdeClass::Separable;
    spec.fx = fx;
    spec.gy = gy;
    if (argc >= 4 && !get_arg(3, &spec.variable)) return outcome;
    if (argc < 4) infer_unique_symbol(fx, &spec.variable);
    Expression inferred_unknown;
    if (infer_unique_symbol(gy, &inferred_unknown) &&
        (spec.variable.is_null() || !expr_equal(inferred_unknown, spec.variable)))
      spec.unknown = inferred_unknown;
  } else if (cls == "linear") {
    if (argc < 3) return outcome;
    Expression p, q;
    if (!get_arg(1, &p) || !get_arg(2, &q)) return outcome;
    p = deq_restore_declared(p, default_dependent);
    q = deq_restore_declared(q, default_dependent);
    spec.kind = OdeClass::FirstOrderLinear;
    spec.px = p;
    spec.qx = q;
    if (argc >= 4 && !get_arg(3, &spec.variable)) return outcome;
    if (argc < 4 && !infer_unique_symbol(p, &spec.variable)) infer_unique_symbol(q, &spec.variable);
  } else if (cls == "constcoef") {
    if (argc < 3) return outcome;
    Expression coeffs_list, q;
    if (!get_arg(1, &coeffs_list) || !get_arg(2, &q)) return outcome;
    if (!is_list(coeffs_list)) return outcome;
    spec.kind = OdeClass::ConstantCoefficients;
    /* [DSOLVE/UAF] args() devolve o vector POR VALOR: copiar uma vez, usar uma vez. */
    const std::vector<Expression> coeff_items = coeffs_list.args();
    spec.coeffs.assign(coeff_items.begin(), coeff_items.end());
    /* [DSOLVE/ORDEM] A ordem é o maior índice de derivada presente, que é exatamente size-1. */
    spec.order = spec.coeffs.empty() ? 0LL : (long long)spec.coeffs.size() - 1LL;
    spec.qx = deq_restore_declared(q, default_dependent);
    if (argc >= 4 && !get_arg(3, &spec.variable)) return outcome;
    if (argc < 4) infer_unique_symbol(q, &spec.variable);
    /* [DSOLVE/CONSTCOEF-DEGENERADO] Coeficiente da derivada mais alta zero (ex.:
     * [1,0]: a1=0) é degenerado: aparar zeros finais reduz a ordem sem mudar a
     * equação (0·y' não contribui). [1,0,0] -> [1]; [0,0] -> vazio: sem equação,
     * aridade inválida (shape_ok fica false). Só coeficientes que dobram a zero
     * racional contam; símbolo opaco não se apara (ausência, nunca chute). */
    while (!spec.coeffs.empty()) {
      const auto last_rat = expand(spec.coeffs.back()).try_rational();
      if (!last_rat || !last_rat->is_zero()) break;
      spec.coeffs.pop_back();   // [0,0] -> vazio (sem equação); [0] -> vazio
    }
    if (spec.coeffs.empty()) return outcome;
    spec.order = (long long)spec.coeffs.size() - 1LL;
    constcoef_direct_order0 = spec.coeffs.size() == 1;
  } else if (cls == "riccati") {
    /* [DSOLVE/RICCATI] y' = q0+q1·y+q2·y² COM solução particular yp (EDO-010). Aridade FECHADA:
     *   riccati,q0,q1,q2,yp[,x]
     * yp é parte do CONTRATO, não opcional: sem ele a lib declara NotSupported e
     * aridade menor cai no canal nomeado de entrada invalida. Com yp, a família sai
     * com prova dupla: o hint é auditado por substituição na EDO ORIGINAL e o residuo
     * da família geral é provado de novo (solve_riccati); hint errado ⇒ ResourceLimit
     * honesto, jamais chute. */
    if (argc < 5) return outcome;
    Expression q0, q1, q2, yp;
    if (!get_arg(1, &q0) || !get_arg(2, &q1) || !get_arg(3, &q2) || !get_arg(4, &yp)) return outcome;
    q0 = deq_restore_declared(q0, default_dependent);
    q1 = deq_restore_declared(q1, default_dependent);
    q2 = deq_restore_declared(q2, default_dependent);
    yp = deq_restore_declared(yp, default_dependent);
    spec.kind = OdeClass::Riccati;
    spec.coeffs.assign({q0, q1, q2});
    spec.particular = yp;
    if (argc >= 6 && !get_arg(5, &spec.variable)) return outcome;
    if (argc < 6) {
      if (!infer_unique_symbol(q0, &spec.variable))
        if (!infer_unique_symbol(q1, &spec.variable)) infer_unique_symbol(q2, &spec.variable);
    }
  } else if (cls == "bessel") {
    /* [L-COVERAGE/BESSEL] Face de classe da equacao canonica de Bessel:
     *   dsolve(bessel, nu[, variable[, dependent]])
     *   y'' + (1/x)y' + (1 - nu^2/x^2)y = 0  ->  SpecialODE com parameter=nu
     * (J_nu/Y_nu, provados pela camada SpecialODE da lib). A forma-equacao
     * dsolve(eq, y, x) segue pela classificacao automatica (ode_classify).
     * Sem nu: aridade invalida (shape_ok fica false), nunca chute de ordem. */
    Expression nu;
    if (argc < 2 || !get_arg(1, &nu)) return outcome;
    Expression dep = default_dependent;
    if (argc >= 4 && !get_arg(3, &dep)) return outcome;
    nu = deq_restore_declared(nu, dep);
    if (argc >= 3 && !get_arg(2, &spec.variable)) return outcome;
    const Expression var = spec.variable.is_null() ? symbol("x") : spec.variable;
    spec.kind = OdeClass::SpecialODE;
    spec.order = 2;
    spec.parameter = nu;
    spec.unknown = dep;
    spec.coeffs.assign({make_add({number(1),
                                  make_mul({number(-1), make_pow(nu, number(2)),
                                            make_pow(var, number(-2))})}),
                        make_pow(var, number(-1)), number(1)});
  } else if (cls == "parabolic_cylindrical") {
    /* [L-QUANTICO] Face de classe da equacao canonica de Weber (D_nu):
     *   dsolve(parabolic_cylindrical, nu[, variable[, dependent]])
     *   y'' + (nu + 1/2 - x^2/4)y = 0  ->  SpecialODE com parameter=nu
     * (D_nu(x) + D_{-nu-1}(I*x), provados termo a termo pela camada
     * SpecialODE da lib). A forma-equacao dsolve(eq, y, x) segue pela
     * classificacao automatica (ode_classify). Sem nu: aridade invalida
     * (shape_ok fica false), nunca chute de ordem; nu nao inteiro >= 0
     * concreto recusa na lib (InvalidArgument), como na forma-equacao. */
    Expression nu;
    if (argc < 2 || !get_arg(1, &nu)) return outcome;
    Expression dep = default_dependent;
    if (argc >= 4 && !get_arg(3, &dep)) return outcome;
    nu = deq_restore_declared(nu, dep);
    if (argc >= 3 && !get_arg(2, &spec.variable)) return outcome;
    const Expression var = spec.variable.is_null() ? symbol("x") : spec.variable;
    spec.kind = OdeClass::SpecialODE;
    spec.order = 2;
    spec.parameter = nu;
    spec.unknown = dep;
    spec.coeffs.assign({make_add({nu, rational(1, 2),
                                  make_mul({rational(-1, 4), make_pow(var, number(2))})}),
                        number(0), number(1)});
  } else {
    outcome.unknown_class = true;  /* vocabulário publicado pelo chamador (CMD) */
    return outcome;
  }
  outcome.shape_ok = true;
  outcome.result = ode_solve_exact(spec);
  if (constcoef_direct_order0 && outcome.result.failure != FailureKind::None) {
    /* Ordem 0: a0·y = q (a0 ≠ 0 pelo trim) => y = q/a0 por construção.
     * A biblioteca recusa ordem 0 (medido: [1] -> invalid-argument); publicar
     * direto é identidade algébrica exata, verificada por construção. */
    const auto a0_rat = spec.coeffs[0].try_rational();
    const Expression family = (a0_rat && !a0_rat->is_zero())
                                  ? deq_fold(make_mul({spec.qx, make_pow(spec.coeffs[0], number(-1))}))
                                  : Expression();
    if (!family.is_null()) {
      outcome.result.family = family;
      outcome.result.status = SolveStatus::Generic;
      outcome.result.failure = FailureKind::None;
      outcome.result.residual_verified = true;
      outcome.result.origin = ProofOrigin::VerificationBySubstitution;
    }
  }
  return outcome;
}

sm_status op_deq(const char* const* argv, int argc, sm_result* out) {
  if (argc < 2 || argc > (int)SYM_UI_MAX_ARGS) return SYM_OP_INVALID_ARG;
  /* Forma por EQUAÇÃO tem precedência: 'dsolve(D(y,x,2)+y==0, y)' não começa com nome de classe. Quando
   * argv[0] não é relação, a rota devolve INVALID_ARG e seguimos pelo vocabulário de classes. */
  if (argc >= 2 && argc <= 6) {   /* 4..6: forma IVP (x0,y0[,y'(x0)]) — ver deq_equation_route */
    const sm_status routed = deq_equation_route(argv, argc, out);
    if (routed != SYM_OP_INVALID_ARG) return routed;
  }
  const auto cls = deq_class_name_of(argv, argc);
  if (!cls) {
    /* [AUDIT-§6.2/GAP-1] Candidato do audit materializado: 'dsolve(x+y==1,y,z,w)' e
     * 'dsolve(y+y,y,z,w)' recusavam CRUO. Com argc>3 a forma-equação (2..3 args) nem chega a
     * ser tentada; e a cabeça não é nome-de-classe. Se a cabeça PARSA como expressão, a causa honesta é
     * ARIDADE DA FORMA (literal append-only dsolve_arg_count); lixo não-parseável segue no
     * canal mudo histórico (sintaxe não é problema desta porta). K2 respeitado: nenhuma recusa
     * existente é rebatizada — só pontos CRUDOS ganham nome. */
    if (argc > 3) {
      sm_parse_ctx ctx;
      memset(&ctx, 0, sizeof(ctx));
      g_conv_outcome = CONV_OK;
      g_conv_qualifier = nullptr;
      const sm_u16 root = sm_parse(&ctx, argv[0]);
      if (root != (sm_u16)-1) {
        Expression head;
        if (convert(ctx, root, &head) && !head.is_null()) {
          copy_capped("dsolve_arg_count", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
        }
      }
    }
    return SYM_OP_INVALID_ARG;
  }

  /* A facility de Laplace nao existe na casa (medido por grep em include/ e src/).
   * A recusa faz parte da superficie publica em vez de simulacao: forma valida,
   * capacidade ausente. Preservada ANTES do parse dos dados (como antes). */
  if (*cls == "laplace") {
    deq_refuse_qualifier("no_laplace_transform", out);
    return SYM_OP_NOT_SUPPORTED;
  }
  /* Rota por-classe sobre Expressões já convertidas: a forma-expressão
   * (eval_expression_op, "dsolve") entra direto; o CMD parseia argv[1..] aqui. */
  std::vector<Expression> args;
  args.push_back(symbol(*cls));
  for (int index = 1; index < argc; index++) {
    Expression parsed;
    sm_err_cat cat = SYM_ERR_NONE;
    if (!text_to_expr(argv[index], &parsed, &cat) || parsed.is_null())
      return SYM_OP_INVALID_ARG;
    args.push_back(parsed);
  }
  const DeqClassOutcome outcome = deq_class_solve(args);
  if (!outcome.shape_ok) {
    if (outcome.unknown_class) {
      std::string known = "classes:direct,separable,linear,constcoef,exact,homog,bernoulli,riccati,bessel,parabolic_cylindrical";
      copy_capped(known, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    }
    return SYM_OP_INVALID_ARG;
  }
  if (outcome.refusal != nullptr) {
    deq_refuse_qualifier(outcome.refusal, out);
    return SYM_OP_NOT_SUPPORTED;
  }
  bool too_big = false;
  return deq_publish(outcome.result, out, &too_big);
}

/* ===== fix: fixação POST-HOC das constantes (symmath::fix_constants) =====
 * Gramática (espelho das aridades IVP de dsolve):
 *   fix(expr, x0, y0) / fix(expr, x0, y0, y'(x0))      variável INFERIDA da família
 *   fix(expr, x, x0, y0) / fix(expr, x, x0, y0, y'(x0)) variável EXPLÍCITA
 * Aridade 4 é disambiguada pelo 2º argumento: Symbol NU marca variável explícita
 * (mesma convenção de deq_equation_route); não-Symbol marca x0 + derivada inicial.
 * `expr` pode ser `_` (a sessão expande o texto do último resultado de dsolve) ou
 * uma família digitada (`cos(x)*C1 + sin(x)*C2`). */
static bool fix_digits_only_text(const std::string& text) {
  if (text.empty()) return false;
  for (const char c : text)
    if (c < '0' || c > '9') return false;
  return true;
}

static bool fix_is_constant_expr(const Expression& e) {
  if (e.is_null() ||
      (e.type() != identity_of(AtomicNodeType::Symbol) &&
       e.type() != identity_of(AtomicNodeType::Constant)))
    return false;
  const auto id = e.try_symbol_identity();
  if (!id || id->empty()) return false;
  const std::string text(id->data(), id->length());
  if (text.size() > 2u && text.substr(0, 2) == "C#") return fix_digits_only_text(text.substr(2));
  if (text.size() > 1u && text[0] == 'C') return fix_digits_only_text(text.substr(1));
  return false;
}

static bool fix_infer_variable(const Expression& family, Expression* out, const char** refusal) {
  std::vector<Expression> free_symbols;
  collect_free_symbols(family, free_symbols);
  std::vector<Expression> remaining;
  for (const Expression& s : free_symbols)
    if (!fix_is_constant_expr(s)) remaining.push_back(s);
  if (remaining.empty()) {   /* família só em constantes: derivada nula em qualquer x */
    *out = symbol("x");
    return true;
  }
  if (remaining.size() == 1u) {
    *out = remaining[0];
    return true;
  }
  *refusal = "fix_variable_ambiguous";
  return false;
}

bool fix_resolve_expressions(const std::vector<Expression>& args, FixConstantsResult* result,
                             const char** refusal) {
  if (args.size() < 3u || args.size() > 5u) {
    *refusal = "fix_arity";
    return false;
  }
  const Expression family = args[0];
  if (family.is_null()) {
    *refusal = "fix_expression_null";
    return false;
  }
  Expression variable;
  Expression x0, y0, dy0;
  bool has_dy = false;
  const bool explicit_var =
      args.size() == 5u || (args.size() == 4u && args[1].type() == identity_of(AtomicNodeType::Symbol));
  if (explicit_var) {
    if (args[1].type() != identity_of(AtomicNodeType::Symbol)) {
      *refusal = "fix_variable_not_symbol";
      return false;
    }
    variable = args[1];
    x0 = args[2]; y0 = args[3];
    if (args.size() == 5u) { dy0 = args[4]; has_dy = true; }
  } else {
    if (!fix_infer_variable(family, &variable, refusal)) return false;
    x0 = args[1]; y0 = args[2];
    if (args.size() == 4u) { dy0 = args[3]; has_dy = true; }
  }
  if (x0.is_null() || y0.is_null() || (has_dy && dy0.is_null())) {
    *refusal = "fix_condition_null";
    return false;
  }
  std::vector<OdeInitialValue> conditions;
  conditions.push_back(OdeInitialValue{0, x0, y0});
  if (has_dy) conditions.push_back(OdeInitialValue{1, x0, dy0});
  *result = fix_constants(family, variable, conditions);
  return true;
}

const char* fix_refusal_literal(const FixConstantsResult& result) {
  if (result.failure != FailureKind::None) {
    if (result.reason == FailureDetail::NonlinearConstant) return "fix_nonlinear_constant";
    if (result.reason == FailureDetail::ZeroPowZero) return "fix_zero_pow_zero";
    if (result.reason == FailureDetail::DerivativeAbsent) return "fix_derivative_absent";
    if (result.reason == FailureDetail::EvaluationAbsent) return "fix_evaluation_absent";
    if (result.reason == FailureDetail::NonRationalCoefficient) return "fix_non_rational_coefficient";
    if (result.reason == FailureDetail::ConditionContainsConstant) return "fix_condition_contains_constant";
    if (result.reason == FailureDetail::ConditionUndecided) return "fix_condition_undecided";
    if (result.reason == FailureDetail::SubstitutionAbsent) return "fix_substitution_absent";
    switch (result.failure) {
      case FailureKind::InvalidArgument: return "fix_invalid_argument";
      case FailureKind::NotSupported: return "fix_not_supported";
      case FailureKind::ResourceLimit: return "fix_resource_limit";
      default: return failure_kind_name(result.failure);
    }
  }
  if (result.verdict == FixConstantsVerdict::Inconsistent) return "fix_inconsistent";
  if (result.verdict == FixConstantsVerdict::Underdetermined) return "fix_underdetermined";
  return "fix_no_solution";
}

sm_status fix_publish(const FixConstantsResult& result, sm_result* out, bool* too_big) {
  if (result.failure != FailureKind::None) {
    copy_capped(fix_refusal_literal(result), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return map_failure(result.failure);
  }
  if (result.verdict == FixConstantsVerdict::Inconsistent) {
    copy_capped("fix_inconsistent", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_NOT_SUPPORTED;
  }
  if (result.verdict != FixConstantsVerdict::Determined || result.solution.is_null()) {
    copy_capped("fix_underdetermined", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_NOT_SUPPORTED;
  }
  copy_capped(fix_constants_verdict_name(result.verdict), out->qualifier,
              sizeof(out->qualifier), NULL_BOOL());
  out->n_entries = 1;
  out->exact = true;
  /* Apresentação idêntica à de dsolve: poda de parcelas nulas (identidade) + C#k -> Ck na borda. */
  const Expression cleaned = deq_drop_zero_terms(result.solution);
  if (!expr_to_text(cleaned, out, too_big)) {
    if (!expr_to_text(result.solution, out, too_big)) return SYM_OP_RESOURCE_LIMIT;
  }
  {
    char* scan = out->text;
    while ((scan = strstr(scan, "C#")) != nullptr) {
      memmove(scan + 1, scan + 2, strlen(scan + 2) + 1);
      scan += 1;
    }
  }
  return SYM_OP_OK;
}

sm_status op_fix(const char* const* argv, int argc, sm_result* out) {
  if (argc < 3 || argc > 5 || argv == nullptr) {
    if (out != nullptr) copy_capped("fix_arity", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  std::vector<Expression> args;
  for (int index = 0; index < argc; index++) {
    Expression parsed;
    sm_err_cat cat = SYM_ERR_NONE;
    if (!text_to_expr(argv[index], &parsed, &cat) || parsed.is_null())
      return SYM_OP_INVALID_ARG;
    args.push_back(parsed);
  }
  FixConstantsResult result;
  const char* refusal = nullptr;
  if (!fix_resolve_expressions(args, &result, &refusal)) {
    copy_capped(refusal != nullptr ? refusal : "fix_arity", out->qualifier,
                sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  bool too_big = false;
  return fix_publish(result, out, &too_big);
}


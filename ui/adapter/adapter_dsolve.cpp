/* adapter_dsolve.cpp - dsolve (deq_*) e declaracoes de funcao
 * (extraido de symmath_adapter.cpp na Fase 3 do refactor do REPL). */
#include "adapter_common.h"

const char* g_declared_functions[64];
const char* g_declared_vars[64];
unsigned g_n_declared_functions = 0u;
static char g_declared_storage[64][32];
static char g_declared_var_storage[64][32];
const char* const kDeqClasses[] = {"direct", "separable", "linear", "constcoef",
                                   "exact",  "homog",    "bernoulli", "riccati", "laplace"};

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
  if (e.is_null() || e.type() != NodeType::Symbol) return false;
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

/* [DSOLVE-RAIZ] Diagnóstico honesto do caso medido: y'' + (2/5)·y = 0 exige frequência √(2/5), que NÃO é
 * racional, e o núcleo declara ResourceLimit ("não provei dentro do orçamento") — true, mas mudo sobre o
 * MOTIVO. Aqui a causa vira nome a partir da FORMA: para ordem 2 com coeficientes racionais, a razão
 * −p0/p2 tem raiz quadrada racional exatamente quando numerador e denominador são quadrados perfeitos.
 * Nada aqui muda veredicto: continua recusa; só deixa de ser genérica. */
bool deq_rational_is_square(const Rational& value) {
  if (!value.numerator().fits_long_long() || !value.denominator().fits_long_long()) return false;
  const long long num = value.numerator().to_long_long();
  const long long den = value.denominator().to_long_long();
  if (num < 0 || den <= 0) return false;
  auto is_square = [](long long v, long long* root) {
    if (v < 0) return false;
    long long guess = static_cast<long long>(std::sqrt(static_cast<double>(v)));
    while (guess * guess > v) --guess;
    while ((guess + 1) * (guess + 1) <= v) ++guess;
    if (guess * guess != v) return false;
    *root = guess;
    return true;
  };
  long long rn = 0, rd = 0;
  return is_square(num, &rn) && is_square(den, &rd);
}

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
  switch (e.type()) {
    case NodeType::Mul: {
      if (!changed || rebuilt.empty()) return e;
      /* PROVENIÊNCIA restrita ([DSOLVE-FOLD-ZERO/MUL]): fatores iguais a UM só são podados quando
       * ALGUM filho ORIGINAL era a exponencial degenerada foldada abaixo (exp(0·t)→1). Goldens sem
       * esse fold permanecem BYTE-A-BYTE — medido: o caso 66 ('x + 1 * (-x + C1)^(-1)') tem '1 *'
       * direto do motor e sobrevive intacto (a poda genérica o alterava por ruído da reconstrução
       * do Add). Identidade multiplicativa é apresentação, nunca decisão. */
      bool folded_from_exp = false;
      for (const Expression& original : e.args()) {
        if (original.type() != NodeType::Fn || original.fn_kind() != FnKind::Exp) continue;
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
    case NodeType::Pow:
      if (!changed || rebuilt.size() != 2u) return e;
      return make_pow(rebuilt[0], rebuilt[1]);
    case NodeType::Fn: {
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
    case NodeType::List:
      if (!changed) return e;
      return list(rebuilt);
    case NodeType::Add:
      break;   /* poda de parcelas nulas abaixo */
    default:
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
  if (head.type() != NodeType::Symbol) return false;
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
  try {
    cleaned = deq_drop_zero_terms(r.family);
  } catch (...) {
    cleaned = r.family;
  }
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

bool deq_is_dependent(const Expression& e, const Expression& dependent) {
  return e.type() == NodeType::Symbol && dependent.type() == NodeType::Symbol &&
         e.symbol_identity() == dependent.symbol_identity();
}

/* Achatar produtos aninhados ANTES de classificar fatores. Medido: 'dsolve(D(y,x,2)==4*y,y)' guardava
 * mul(-1,mul(4,y)) e o laço via UM fator (o Mul interno), que contém a dependente — caía em
 * nonlinear_dependent_term sem razão. Achatar é identidade algébrica (associação), não decisão nova. */
void deq_collect_factors(const Expression& node, std::vector<Expression>* out) {
  if (node.is_null()) return;
  if (node.type() == NodeType::Mul) {
    for (const auto& arg : node.args()) deq_collect_factors(arg, out);
    return;
  }
  out->push_back(node);
}

/* [DSOLVE/D-COEF] Reconhecimento ESTRUTURAL do monômio c·y^(m) com cadeias D-aninhadas e coeficientes
 * dobrados NAS bases. Dois modos, medida pelo lote 180–185 do dono:
 *  • constants_only=true (sob base de Derivative): fatores livres-de-y NÃO podem depender da
 *    independente — d/dx(c(x)·y') ≠ c·y'' sem regra do produto. Ausência de expansão ⇒ recusa
 *    nomeada ('nonconstant_factor_under_derivative'), jamais família espúria (medido antes:
 *    D(x*D(y,x),x)+1==0 publicava '-x + C1' — a família da equação trocada).
 *  • constants_only=false (nível de termo): coeficientes livres-de-y quaisquer são legítimos —
 *    Cauchy-Euler x^k·y^(k) e afins permanecem IDÊNTICOS (sem derivação envolvida não há produto).
 * Ordens somam nos níveis (d/dx·dⁿ = d^(1+n)); overflow-checked → recusa. Base não-monomial
 * (sin(y), y*y, soma com y…) ⇒ false — o chamador publica a recusa nomeada existente.
 * Limite honesto do formato (registrado no lote anterior): o nó Derivative não guarda a variável
 * independente; o reconhecimento usa a `variable` declarada da Equação — mesmo contrato de D(y,x,n). */
bool deq_monomial(const Expression& node, const Expression& dependent, const Expression& variable,
                  bool constants_only, Expression* coeff, long long* order) {
  if (node.is_null()) return false;
  if (!contains_symbol_of(node, dependent)) {
    if (constants_only && contains_symbol_of(node, variable)) return false;
    *coeff = node;
    *order = 0;
    return true;
  }
  if (node.type() == NodeType::Symbol) { /* == dependente */
    *coeff = number(1);
    *order = 0;
    return true;
  }
  if (is_derivative(node)) {
    const std::vector<Expression> items = node.args();
    if (items.size() != 2u) return false;
    const Expression orders = items[1];
    if (!is_list(orders) || orders.args().empty()) return false;
    const auto k = orders.args().front().try_rational();
    if (!k || !k->is_integer() || !k->numerator().fits_long_long()) return false;
    const long long kk = k->numerator().to_long_long();
    if (kk < 0) return false;
    Expression head_coeff;
    long long head_order = 0;
    if (!deq_monomial(items[0], dependent, variable, constants_only, &head_coeff, &head_order))
      return false;
    if (head_order > LLONG_MAX - kk) return false; /* overflow adversarial ⇒ recusa nomeada */
    *coeff = head_coeff;
    *order = head_order + kk;
    return true;
  }
  if (node.type() == NodeType::Mul) {
    std::vector<Expression> factors;
    deq_collect_factors(node, &factors);
    Expression acc;
    long long total = 0;
    int cores = 0;
    for (const Expression& factor : factors) {
      Expression fc;
      long long fo = 0;
      if (!deq_monomial(factor, dependent, variable, constants_only, &fc, &fo)) return false;
      const bool touches = fo > 0 ||
                           (factor.type() == NodeType::Symbol &&
                            factor.symbol_identity() == dependent.symbol_identity());
      if (touches) ++cores;
      total += fo;
      if (!fc.is_null()) acc = acc.is_null() ? fc : deq_fold(make_mul({acc, fc}));
    }
    if (cores != 1) return false; /* y², sin(y)·y'…: não-monomial em y ⇒ recusa */
    *coeff = acc.is_null() ? number(1) : acc;
    *order = total;
    return true;
  }
  return false;
}

/* Termo derivado com coeficiente transportado: o nó TOPO é um Derivative e a base é reconhecida
 * em MODO ESTRICTO (coeficiente sob D precisa ser constante em x — ver deq_monomial). */
bool deq_derivative_term(const Expression& term, const Expression& dependent,
                         const Expression& variable, Expression* coeff, long long* order) {
  if (!is_derivative(term)) return false;
  return deq_monomial(term, dependent, variable, true, coeff, order);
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
  return !e.is_null() && e.type() == NodeType::Symbol && declared_function_name(e);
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
      hyps = hyps.with(function_of(symbol(g_declared_functions[k]), symbol(g_declared_vars[k])));
    }
  }
  if (var_covered != nullptr) *var_covered = covered;
  if (!any_declared || order < 1) return false; /* sem declarado: caminho atual intacto */
  Expression cur = e;
  for (long long i = 0; i < order; i++) {
    const char* r = nullptr;
    Expression step = differentiate_with_reason(cur, variable, hyps, &r);
    if (step.is_null()) {
      if (reason != nullptr) *reason = r;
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
  switch (e.type()) {
    case NodeType::Derivative: {
      Expression head;
      long long m = 0;
      if (!declared_chain_peel(e, &head, &m)) return false;
      if (!expr_is_declared_symbol(head)) return false; /* cadeia de quem não é declarado */
      if (m > LLONG_MAX - extra) return false;
      *out = derivative_term(head, {m + extra});
      return true;
    }
    case NodeType::Mul: {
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
      *out = smooth.is_null() ? extended : deq_fold(make_mul({smooth, extended}));
      return true;
    }
    case NodeType::Add: {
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
          Expression dv = full_simplify(differentiate(part, variable));
          if (dv.is_null()) return false;
          parts.push_back(dv);
        }
      }
      *out = deq_fold(make_add(parts));
      return true;
    }
    default:
      return false; /* sin(y), y²…: conservador — regra do produto à mão é vedada */
  }
}

/* =================== [DSOLVE/PRE-EXPANSAO] regra do produto sob D (lote 188–190 do dono) ===================
 * Medida: 'D(D(y,x)*x,x)' recusava <nonconstant_factor_under_derivative> — correto COMO LIMITE DE
 * FORMA, mas o dono ordenou que a recusa estrutural só ocorra quando NÃO HÁ CAMINHO REAL: expandir
 * pela regra do produto ANTES de classificar. Leibniz generalizado:
 *   d^k(c·g) = Σ_{j=0..k} C(k,j)·(d^j c)·(d^{k-j} g),
 * onde c é o fator suave livre-de-y (derivado pela MESMA face da lib — differentiate — provando
 * constância em x quando for símbolo: diff(k,x)=0 é a convenção da casa, precedente dos detectores
 * Euler/paramétricos) e g é a cadeia de derivação da dependente. O disparo é CIRÚRGICO: só nós
 * Derivative cujos rasts falham no modo estrito MAS dobram monômio no permissivo com fator
 * dependente de x; qualquer outra forma (soma não-monomial, sin(y), y²…) segue na recusa nomeada
 * antiga — anti-scope: nada de novo motror além do produto com um núcleo de derivação.
 * Overflow/cotacota: k ≤ 64 e diferenciações iteradas com ausência tipada → aborta a expansão e
 * mantém a recusa antiga (anti-bloqueio). */
long long deq_binomial_small(long long n, long long k) {
  /* C(n,k) por recorrência multiplicativa exata (cada prefixo divide inteiro); n ≤ 64 garantido
   * pelo chamador — sem overflow medida (C(64,32) < 2^63). */
  if (k < 0 || k > n) return 0;
  long long r = 1;
  for (long long i = 1; i <= k; ++i) {
    r = r * (n - k + i) / i;
  }
  return r;
}

/* Expande d^k(base) pela decomposição (fatores suaves livres-de-y) × (cadeia da dependente) —
 * Leibniz generalizado. Retorna false quando não há decomposição legítima (mantém a recusa antiga). */
bool deq_expand_from_base(const Expression& base, long long k, const Expression& dependent,
                          const Expression& variable, Expression* out) {
  std::vector<Expression> factors;
  deq_collect_factors(base, &factors);
  Expression core;
  std::vector<Expression> smooth;
  for (const Expression& f : factors) {
    if (contains_symbol_of(f, dependent)) {
      if (!core.is_null()) return false; /* dois núcleos: fora do desenho */
      core = f;
    } else {
      smooth.push_back(f);
    }
  }
  if (core.is_null()) return false;
  /* Peel da cadeia: cur desce até o símbolo dependente; ordens somam (m = altura do núcleo,
   * possivelmente 0 quando o núcleo É o próprio símbolo). */
  Expression cur = core;
  long long m = 0;
  while (is_derivative(cur)) {
    const std::vector<Expression> ci = cur.args();
    if (ci.size() != 2u || !is_list(ci[1]) || ci[1].args().empty()) return false;
    const auto ki = ci[1].args().front().try_rational();
    if (!ki || !ki->is_integer() || !ki->numerator().fits_long_long()) return false;
    const long long vi = ki->numerator().to_long_long();
    if (vi < 0 || m > LLONG_MAX - vi) return false;
    m += vi;
    cur = ci[0];
  }
  if (!(cur.type() == NodeType::Symbol &&
        cur.symbol_identity() == dependent.symbol_identity())) {
    return false; /* núcleo não cala no símbolo dependente (sin(y), y²…) */
  }
  Expression c;
  for (const Expression& f : smooth) {
    c = c.is_null() ? f : deq_fold(make_mul({c, f}));
  }
  if (c.is_null()) c = number(1);
  /* Leibniz: Σ_j C(k,j)·(d^j c)·y^(m+k−j); cada d^j pela face pública differentiate. */
  std::vector<Expression> terms;
  for (long long j = 0; j <= k; ++j) {
    Expression dc = c;
    for (long long t = 0; t < j; ++t) {
      dc = full_simplify(differentiate(dc, variable));
      if (dc.is_null()) return false; /* ausência tipada: aborta e mantém a recusa antiga */
    }
    const long long binom = deq_binomial_small(k, j);
    Expression ypart = derivative_term(cur, {m + k - j}); /* ordem 0 cai no próprio cur */
    terms.push_back(deq_fold(make_mul({number(binom), dc, ypart})));
  }
  *out = deq_fold(make_add(terms));
  return true;
}

/* Tenta-expandir UM nó Derivative cujos rasts falham no modo estrito. Bases MUL decompõem direto;
 * bases ADD distribuem pela linearidade (d^k(a+b)=d^k a+d^k b) — medido no triplamente-aninhado
 * 'D(D(D(y,x)*x,x),x)': o filho interno já expandido vira soma no base do externo. Qualquer forma
 * sem decomposição legítima retorna false e segue na recusa nomeada antiga. */
bool deq_expand_deriv_node(const Expression& node, const Expression& dependent,
                           const Expression& variable, Expression* out) {
  if (!is_derivative(node)) return false;
  const std::vector<Expression> items = node.args();
  if (items.size() != 2u) return false;
  const Expression orders = items[1];
  if (!is_list(orders) || orders.args().empty()) return false;
  const auto ko = orders.args().front().try_rational();
  if (!ko || !ko->is_integer() || !ko->numerator().fits_long_long()) return false;
  const long long k = ko->numerator().to_long_long();
  if (k < 1 || k > 64) return false;
  /* Gate cirúrgico: nó que JÁ classifica limpo nunca é tocado (goldens byte-a-byte por construção). */
  Expression lc;
  long long lo;
  if (deq_monomial(node, dependent, variable, true, &lc, &lo)) return false;
  const Expression base = items[0];
  if (base.type() == NodeType::Add) {
    /* distributividade: cada parcela expansível individualmente; qualquer uma irrecuperável
     * aborta tudo (ausência ≠ meio-caminho publicado). */
    std::vector<Expression> pieces;
    for (const Expression& part : base.args()) {
      Expression p;
      if (!deq_expand_from_base(part, k, dependent, variable, &p)) return false;
      pieces.push_back(p);
    }
    *out = deq_fold(make_add(pieces));
    return true;
  }
  return deq_expand_from_base(base, k, dependent, variable, out);
}

/* Percorre a árvore reescrevendo os nós Derivative expansíveis (bottom-up nos contêineres que
 * aparecem em equações: Add/Mul). Formas fora disso seguem INTACTAS — a pré-expansão nunca muda
 * uma equação que já classifica (goldens byte-a-bytes por construção). */
bool deq_preexpand_tree(const Expression& in, const Expression& dependent,
                        const Expression& variable, Expression* out) {
  if (in.is_null()) {
    *out = in;
    return false;
  }
  switch (in.type()) {
    case NodeType::Add:
    case NodeType::Mul: {
      bool changed = false;
      std::vector<Expression> kids;
      for (const Expression& child : in.args()) {
        Expression c;
        if (deq_preexpand_tree(child, dependent, variable, &c)) changed = true;
        kids.push_back(c);
      }
      *out = (in.type() == NodeType::Add) ? make_add(kids) : make_mul(kids);
      return changed;
    }
    case NodeType::Derivative: {
      /* BOTTOM-UP primeiro: filhos são processados ANTES da tentativa de expansão deste nó —
       * medido no triplamente-aninhado: o filho interno expandido vira SOMA no base do externo,
       * que então distribui pela linearidade (deq_expand_deriv_node, ramo Add). */
      const std::vector<Expression> items = in.args();
      if (items.size() != 2u || !is_list(items[1])) {
        *out = in;
        return false;
      }
      Expression head;
      bool changed = false;
      if (deq_preexpand_tree(items[0], dependent, variable, &head)) changed = true;
      else head = items[0];
      std::vector<long long> orders;
      for (const Expression& o : items[1].args()) {
        const auto q = o.try_rational();
        if (!q || !q->is_integer() || !q->numerator().fits_long_long()) {
          *out = in;
          return changed;
        }
        orders.push_back(q->numerator().to_long_long());
      }
      Expression cand = derivative_term(head, orders);
      Expression expanded;
      if (deq_expand_deriv_node(cand, dependent, variable, &expanded)) {
        *out = expanded;
        return true;
      }
      *out = cand;
      return changed;
    }
    default:
      *out = in;
      return false;
  }
}

/* Ilhas do mundo aproximado (Numeric) ou estendido (Extended): a rota paramétrica exige símbolo
 * livre; promoção silenciosa entre mundos é proibida — este guard mantém os casos aproximados na
 * recusa antiga nomeada. */
bool deq_contains_approximation(const Expression& node) {
  if (!node) return false;
  if (node.type() == NodeType::Numeric || node.type() == NodeType::Extended) return true;
  for (const Expression& argument : node.args())
    if (deq_contains_approximation(argument)) return true;
  return false;
}

/* Classificação das classes ligadas por sintaxe. NÃO é detecção universal: fora daqui devolve
 * ok=false com nota, em vez de chutar classe e publicar família errada.
 * 'variable' é a independente da Equação: entra só para a detecção Cauchy-Euler (coeficientes a_k·x^k). */
DeqClassification classify_deq_equation(const Expression& eq, const Expression& dependent,
                                       const Expression& variable) {
  DeqClassification out;
  /* [DSOLVE/PRE-EXPANSAO] regra do produto sob D ANTES de classificar (lote 188–190 do dono):
   * 'D(D(y,x)*x,x)' vira x·y''+y' structuralmente; o que NÃO expande segue na recusa antiga —
   * equações já limpas são reescritas IDENTICAS por construção (goldens byte-a-byte). */
  Expression eq_norm = eq;
  deq_preexpand_tree(eq, dependent, variable, &eq_norm);
  /* [DSOLVE/UAF] args() devolve o vector POR VALOR: empilhar &arg guardava ponteiros para heap já
   * destruído no fim de cada iteração — a mesma armadilha corrigida em b39742f e reproduzida aqui por
   * mimicria. Sintoma medido: veredicto oscilando entre execuções (mesma equação resolvia num processo e
   * recusava noutro). A varredura agora carrega Expressões POR VALOR. */
  std::vector<Expression> stack;
  std::vector<Expression> flat;
  stack.push_back(eq_norm.is_null() ? eq : eq_norm);
  while (!stack.empty()) {
    const Expression node = stack.back();
    stack.pop_back();
    if (node.is_null()) continue;
    if (node.type() == NodeType::Add) {
      const std::vector<Expression> children = node.args();
      for (const Expression& child : children) stack.push_back(child);
      continue;
    }
    flat.push_back(node);
  }

  std::vector<DeqTerm> terms;
  Expression free_part;
  bool unrecognized = false;
  bool product_rule_gap = false; /* termo derivado com fator NÃO-constante sob D: recusa nomeada própria */

  for (const Expression& term : flat) {
    long long order = 0;
    Expression tcoeff;
    if (deq_derivative_term(term, dependent, variable, &tcoeff, &order)) {
      terms.push_back(DeqTerm{true, order, tcoeff.is_null() ? number(1) : tcoeff});
      continue;
    }
    if (deq_is_dependent(term, dependent)) {
      terms.push_back(DeqTerm{false, -1, number(1)});
      continue;
    }
    if (term.type() == NodeType::Mul) {
      std::vector<Expression> factors;
      deq_collect_factors(term, &factors);
      Expression coefficient;
      bool kind_set = false;
      long long factor_order = 0;
      bool factor_is_y = false;
      bool factor_ok = true;
      Expression deriv_coeff; /* coeficiente que viajava DENTRO do fator derivado (lote 180–185) */
      for (const Expression& factor : factors) {
        long long fo = 0;
        Expression fcoeff;
        if (deq_derivative_term(factor, dependent, variable, &fcoeff, &fo)) {
          if (kind_set) { factor_ok = false; break; }
          kind_set = true; factor_order = fo; factor_is_y = false;
          deriv_coeff = fcoeff;
          continue;
        }
        if (deq_is_dependent(factor, dependent)) {
          if (kind_set) { factor_ok = false; break; }
          kind_set = true; factor_order = -1; factor_is_y = true;
          continue;
        }
        if (contains_symbol_of(factor, dependent)) { factor_ok = false; break; }
        coefficient = coefficient.is_null() ? factor : deq_fold(make_mul({coefficient, factor}));
      }
      if (factor_ok && kind_set) {
        DeqTerm t;
        t.is_derivative = !factor_is_y;
        t.order = factor_order;
        t.coefficient = coefficient.is_null() ? number(1) : coefficient;
        /* COEFICIENTE DO FATOR DERIVADO entra no líder: 'D(1.1*y,x)*3' é 3.3·y', não y'.
         * Unidade exata é no-op por construção (goldens das formas sem coef intactas). */
        if (!deriv_coeff.is_null()) {
          const auto rr = full_simplify(deriv_coeff).try_rational();
          const bool unit = rr.has_value() && *rr == Rational{1};
          if (!unit) {
            t.coefficient =
                t.coefficient.is_null() ? deriv_coeff : deq_fold(make_mul({t.coefficient, deriv_coeff}));
          }
        }
        terms.push_back(t);
        continue;
      }
      if (factor_ok) {                 /* produto sem dependente: parcela livre */
        free_part = deq_add(free_part, term);
        continue;
      }
      unrecognized = true;
      continue;
    }
    if (contains_symbol_of(term, dependent)) {
      /* [DSOLVE/D-COEF/RECUSA] distinguindo a CAUSA: um termo derivado que SERIA monômio solto
       * (reconhecido no modo permissivo) mas falha no modo estrito carrega fator NÃO-constante sob D —
       * a regra do produto não está expandida; dizer 'nonlinear' ali seria FALSO (é linear!). */
      if (is_derivative(term)) {
        Expression loose_coeff;
        long long loose_order = 0;
        if (deq_monomial(term, dependent, variable, false, &loose_coeff, &loose_order)) {
          product_rule_gap = true;
        }
      }
      unrecognized = true;             /* dependente fora de forma linear reconhecida (sin(y), y^2…) */
      continue;
    }
    free_part = deq_add(free_part, term);
  }

  /* [DSOLVE-FOLD-ZERO/CLASSIFICAÇÃO — item (a) do dono, precedente EDO-2A] Descarte de termos de
   * coeficiente ZERO ANTES da classificação: y''+0·x·y==0 É y''==0 — um termo multiplicado por zero
   * não contribui nada (identidade algébrica; a verificação usa expand+full_simplify com try_rational,
   * aritmética canon existente e o MESMO zero como segunda verdade). Medido antes: os degenerados
   * '+0*x*y', '+0*y' e '+0*x·D(y,x,1)' caíam em <constcoef> publicando o ruído exp(0*x)*C;
   * após a poda chegam à rota <direct> como y''=0 ⇒ C1 + C2*x (a MESMA família já provada de
   * 'dsolve(D(y,x,2)==0,y)', corpus 38/113). Sem termos remanescentes a ausência segue nomeada
   * (no_derivative_terms — equação sem derivada não tem família de y). */
  {
    std::vector<DeqTerm> kept;
    for (const DeqTerm& term : terms) {
      const Expression simplified = full_simplify(term.coefficient);
      const auto rat = simplified.try_rational();
      if (rat.has_value() && rat->is_zero()) continue;   // parcela nula: identidade removível
      kept.push_back(term);
    }
    terms.swap(kept);
  }

  if (product_rule_gap) {
    /* Recusa nomeada PRÓPRIA (apêndice do vocabulário): d/dx(c(x)·y^(n)) exige a regra do produto,
     * que esta camada não expande — ausência ≠ palpite; publicar x·y^(n) aqui publicaria a família
     * da equação ERRADA (medido no lote 184). ANTES de terms.empty(): o termo problemático não vira
     * DeqTerm, então esvazia terms e mascararia a causa verdadeira (medido: saía no_derivative_terms). */
    out.note = "nonconstant_factor_under_derivative";
    return out;
  }
  if (terms.empty()) {
    out.note = "no_derivative_terms";
    return out;
  }
  if (unrecognized) {
    out.note = "nonlinear_dependent_term";
    return out;
  }

  long long max_order = 0;
  for (const DeqTerm& t : terms) {
    const long long o = t.is_derivative ? t.order : 0;
    if (o > max_order) max_order = o;
  }

  /* Coeficientes acumulados EM ESPAÇO DE EXPRESSÃO: Rational não expõe aritmética pública (só
   * comparações), então a soma passa pela camada de normalização e o resultado é conferido como
   * racional antes de virar dado da classe. */
  bool all_rational = true;
  std::vector<Expression> coeff_by_order(static_cast<size_t>(max_order) + 1u, number(0));
  for (const DeqTerm& t : terms) {
    const long long o = t.is_derivative ? t.order : 0;
    const Expression folded = deq_fold(t.coefficient);
    coeff_by_order[static_cast<size_t>(o)] = deq_add(coeff_by_order[static_cast<size_t>(o)], folded);
    if (!deq_fold(coeff_by_order[static_cast<size_t>(o)]).try_rational()) all_rational = false;
  }

  /* y^(n) = f(x): um único termo derivado e nenhuma parcela com a dependente. Preferido sobre
   * ConstantCoefficients MEDIDO: 'dsolve(D(y,x,2)==sin(x), y)' pela rota de coeficientes publicava uma
   * família com termos exp(0*x) e '+x' espúrios, enquanto a integração direta dá −sin(x)+C1·x+C2 — a
   * mesma resposta com o ruído que a linha não precisa carregar. */
  if (terms.size() == 1u && terms.front().is_derivative) {
    /* [DSOLVE/DIRECT-LÍDER] Medido no lote 185: a rota integrava fx SEM dividir pelo líder —
     * '2*D(y,x,2)==4' publicava a família de y''=4 (2x²) e 'k*D(y,x,2)+1==0' a de y''=-1 SEM
     * nonzero(k): dois silêncios errados sob [exato]. Correção:
     *  • líder RACIONAL ≠0: divisão exata por racional ≠0 é identidade do corpo (precedente já
     *    citado neste arquivo: "Coeficiente monizado P = c0/a — divisão por racional ≠ 0 é exata"
     *    no detector Hermite); c·y^(n)=f ⟺ y^(n)=f/c, líder 1 segue no-op (goldens intactos);
     *  • líder NÃO-racional (simbólico k…): fora da rota honesta de integração direta — cai nos
     *    detectores seguintes (paramétrico/homogêneo com condição nonzero ou recusa nomeada).
     *    Jamais descartar o coeficiente em silêncio. */
    const Expression lead = deq_fold(terms.front().coefficient);
    const auto lead_rat = lead.try_rational();
    if (lead_rat.has_value() && !lead_rat->is_zero()) {
      out.ok = true;
      out.kind = OdeClass::DirectIntegrate;
      out.order = terms.front().order;
      Expression rhs = free_part.is_null() ? number(0) : free_part;
      if (*lead_rat != Rational{1}) {
        rhs = deq_fold(make_mul({rhs, make_pow(lead, number(-1))}));
      }
      out.fx = rhs;
      out.note = "direct";
      return out;
    }
    /* [DSOLVE/D-COEF-SIMBOLICO — lote 188 do dono] Líder SIMBÓLICO provadamente CONSTANTE EM X:
     * k·y''+f=0 ⟺ y''=−f/k com a condição nonzero(k) VIAGEM VISÍVEL com a família (canal
     * condicoes:, precedente airy-parametric caso 112). A constância-em-x é PROVADA por derivação
     * (d/dk... isto é d/dx(lead)==0), jamais assumida — MESMA técnica dos detectores Euler e
     * paramétrico deste arquivo. Medido de viabilidade: o motor já integra símbolo livre
     * ('dsolve(D(y,x,2)==-1/k,y)' → '-1/2*k^(-1)*x^2 + C1+C2*x'). Ilhas aproximadas ficam FORA
     * (promotion proibida); líder não-constante (ex.: x) continua na recusa antiga. */
    if (!lead.is_null() && !deq_contains_approximation(lead)) {
      const Expression lead_deriv = full_simplify(differentiate(lead, variable));
      const auto lz = lead_deriv.try_rational();
      if (lz.has_value() && lz->is_zero()) {
        out.ok = true;
        out.kind = OdeClass::DirectIntegrate;
        out.order = terms.front().order;
        Expression rhs = free_part.is_null() ? number(0) : free_part;
        out.fx = deq_fold(make_mul({rhs, make_pow(lead, number(-1))}));
        out.cond_nonzero = lead;
        out.note = "direct";
        return out;
      }
    }
    /* líder simbólico não-constante/aproximado: segue adiante (recusa nomeada honesta) */
  }

  if (all_rational) {
    out.ok = true;
    out.kind = OdeClass::ConstantCoefficients;
    out.order = max_order;
    out.coeffs.assign(coeff_by_order.begin(), coeff_by_order.end());
    out.qx = free_part.is_null() ? number(0) : free_part;
    out.note = "constcoef";
    return out;
  }

  /* [DSOLVE/EULER] Família Cauchy-Euler Σ a_k·x^k·y^(k)=0, a_k∈Q, HOMOGÊNEA (EDO-010 na lib:
   * solve_cauchy_euler publica equação indicial + base real/complexa com resíduo provado).
   * MEDIDO antes deste bloco: 'dsolve(x^2*D(y,x,2)+3*x*D(y,x,1)-y==0,y)' caía na recusa final com
   * <coefficient_depends_on_y> — nome incorreto (os coeficientes dependem de X, não de y) e, pior,
   * chegava ANTES da família ter chance. Detecção STRUCTURAL, não chute: cada coeficiente da ordem k
   * tem de ser exatamente a_k·x^k com a_k racional — conferir dividindo por x^k (full_simplify fecha
   * x^2/x^2=1, 3x/x=3). Parcela livre presente ⇒ fora da fatia homogênea (lib recusa qx≠null); o
   * gate cai para as rotas abaixo e a ausência permanece nomeada.
   * ORDEM: depois de ConstantCoefficients (coef racionais PURA seguem a rota já provada do núcleo)
   * e antes de FirstOrderLinear — sem sobreposição possível: EDO de 1ª ordem unitária com p(x)
   * racional é constcoef; p(x)=c/x falha no teste de potência (c/x ≠ racional) e segue linear.
   * HOMOGÊNEA mede ZERO TAMBÉM: '...==0' chega como parcela livre NULA-DE-FATO (nó 0 da
   * normalização), não como ausência — o mesmo nó zero que constcoef já aceita e a lib exige nulo
   * para qx (deq_nonzero_or_null na rota faz essa conversão).
   * TESTE ESTRUTURAL MEDIDO (evidence/probe_euler.cpp): o normalizador da casa NÃO dobra potências de
   * produto (x^2*x^-2 permanece literal — lacuna registrada do núcleo, fora desta borda). O que FECHA
   * é derivação: d/dx(coef·x^-k) simplifica a zero ⇔ coef·x^-k é CONSTANTE em x ⇔ coef = a_k·x^k com
   * a_k fixo; o valor de a_k sai por substituição num ponto (x=2 ≠ 0 ≠ dependente): função de derivada
   * zero é constante em todo domínio conectado, logo o ponto representa o valor — sem aproximação. */
  bool homogeneous = free_part.is_null();
  if (!homogeneous) {
    const auto fr = deq_fold(free_part).try_rational();
    homogeneous = fr.has_value() && fr->is_zero();
  }
  if (homogeneous && max_order >= 1) {
    std::vector<Expression> euler_coeffs;
    bool is_euler = true;
    for (long long k = 0; k <= max_order && is_euler; ++k) {
      const Expression coeff = deq_fold(coeff_by_order[static_cast<size_t>(k)]);
      Expression scaled = coeff;
      if (k > 0) {
        scaled = expand(make_mul({coeff, make_pow(variable, number(-k))}));
      }
      /* derivada do quociente tem de canonicalizar em zero (constância provada por derivação) */
      const Expression deriv = full_simplify(differentiate(scaled, variable));
      const auto dz = deriv.try_rational();
      if (!dz.has_value() || !dz->is_zero()) {
        is_euler = false;
        break;
      }
      /* a_k = valor da constante: substituição em x=2 (ponto neutro para Log/pow e distinto da
       * dependente); se não dobrar em racional, a forma não é EULER de coeficiente racional. */
      Expression at_point = full_simplify(substitute(scaled, {{variable, number(2)}}));
      const auto rat = at_point.try_rational();
      if (!rat) {
        is_euler = false;
        break;
      }
      euler_coeffs.push_back(rational(rat->numerator(), rat->denominator()));
    }
    if (is_euler) {
      out.ok = true;
      out.kind = OdeClass::CauchyEuler;
      out.order = max_order;
      out.coeffs.assign(euler_coeffs.begin(), euler_coeffs.end());
      out.note = "cauchy-euler";
      return out;
    }
  }

  /* [QUÂNTICO-1D/CLASSIFICAÇÃO] Segunda ordem HOMOGÊNEA com coeficientes NÃO racionais. Três
   * detector estruturais disjuntos (o de x-dependência separa uns dos outros por construção):
   *   HermiteEigenfunction : P ≡ A−x² com A=2n+1, n∈[0,64] — autoestados do oscilador quântico;
   *   SpecialODE (Airy)    : P ≡ ±x — base AiryAi/AiryBi sem parâmetro ν;
   *   ParametricCoefficients: P constante em x PROVADA por derivação (parâmetro livre: k², sin(k),
   *     2k+1). O mundo aproximado (Numeric/Extended) fica FORA por construção — promotion
   *     silenciosa entre mundos é proibida; esses casos seguem a recusa antiga.
   * Cada detector SÓ rotula: a PUBLICação continua gateada pela prova de resíduo da lib sobre os
   * coeficientes ORIGINAIS; classificador errado vira recusa nomeada, jamais família espúria. */
  if (homogeneous && max_order == 2 && coeff_by_order.size() >= 3u) {
    const Expression middle = deq_fold(coeff_by_order[1]);
    const auto middle_zero = full_simplify(middle).try_rational();
    const auto lead_value = deq_fold(coeff_by_order[2]).try_rational();
    const bool ok_lead = lead_value.has_value() && !lead_value->is_zero();
    const bool ok_middle = middle_zero.has_value() && middle_zero->is_zero();
    if (ok_lead && ok_middle) {
      const Expression c0 = deq_fold(coeff_by_order[0]);
      // Coeficiente monizado P = c0/a (divisão por racional ≠ 0 é exata; o resíduo final é provado
      // sobre os coeficientes originais — isto é só proposta de classe).
      const Expression monic = expand(make_mul({c0, make_pow(coeff_by_order[2], number(-1))}));
      /* HERMITE: P + x² ≡ A ∈ Q ⇒ candidato A−x²; n=(A−1)/2 inteiro em [0, teto] e a identidade
       * completa P ≡ (2n+1)−x² é REPROVADA uma única vez (canonicalização da diferença — não
       * basta casamento pontual). */
      const Expression hermite_a_expr = full_simplify(make_add({monic, make_pow(variable, number(2))}));
      const auto hermite_a = hermite_a_expr.try_rational();
      if (hermite_a.has_value()) {
        const Integer numerator = hermite_a->numerator() - hermite_a->denominator();
        const Integer denominator_2 = hermite_a->denominator() * Integer{2};
        const bool divides = (numerator % denominator_2).is_zero() && numerator.fits_long_long();
        if (divides) {
          const long long order_n = (numerator / denominator_2).to_long_long();
          if (order_n >= 0 && order_n <= 64) {
            const Expression target =
                make_add({number(2 * order_n + 1),
                          make_mul({number(-1), make_pow(variable, number(2))})});
            const Expression difference =
                full_simplify(make_add({monic, make_mul({number(-1), target})}));
            const auto zero_check = difference.try_rational();
            if (zero_check.has_value() && zero_check->is_zero()) {
              out.ok = true;
              out.kind = OdeClass::HermiteEigenfunction;
              out.order = max_order;
              out.coeffs.assign(coeff_by_order.begin(), coeff_by_order.end());
              out.note = "hermite-eigenfunction";
              return out;
            }
          }
        }
      }
      /* AIRY: P ≡ −x (y''−xy=0 ⇒ Ai(x),Bi(x)) ou P ≡ +x (y''+xy=0 ⇒ Ai(−x),Bi(−x)). Sem
       * parâmetro ν: a lib tenta a camada Airy e, fora da forma, mantém o contrato antigo. */
      const Expression airy_negative = full_simplify(make_add({monic, variable}));
      const Expression airy_positive =
          full_simplify(make_add({monic, make_mul({number(-1), variable})}));
      const auto airy_negative_zero = airy_negative.try_rational();
      const auto airy_positive_zero = airy_positive.try_rational();
      const bool is_airy = (airy_negative_zero.has_value() && airy_negative_zero->is_zero()) ||
                           (airy_positive_zero.has_value() && airy_positive_zero->is_zero());
      if (is_airy) {
        out.ok = true;
        out.kind = OdeClass::SpecialODE;
        out.order = max_order;
        out.coeffs.assign(coeff_by_order.begin(), coeff_by_order.end());
        out.note = "special-ode";
        return out;
      }
      /* AIRY-PARAMETRICO (roadmap passo 4 — aprovação do dono): P ≡ K·x com K SIMBÓLICO constante
       * em x PROVADA por derivação (mesma técnica do detector ParametricCoefficients; as formas
       * literais ±x já foram capturadas acima pela rota Airy). Rotula SOMENTE: a publicação continua
       * gateada pela prova de resíduo da lib sobre os coeficientes ORIGINAIS, e a condição
       * nonzero(K) append-only viaja com ela. Mundo aproximado fica FORA por construção (promotion
       * proibida — esses casos seguem a recusa antiga). */
      const auto c0_scaling_rat = full_simplify(c0).try_rational();
      const bool scaling_symbolic =
          !c0.try_rational().has_value() && !c0_scaling_rat.has_value();
      if (scaling_symbolic && !deq_contains_approximation(c0)) {
        // P/x: se a derivada é PROVADAMENTE nula, P é proporcional a x com fator constante em x.
        const Expression scaling_ratio =
            expand(make_mul({monic, make_pow(variable, number(-1))}));
        const Expression scaling_derivative =
            full_simplify(differentiate(scaling_ratio, variable));
        const auto scaling_zero = scaling_derivative.try_rational();
        if (scaling_zero.has_value() && scaling_zero->is_zero()) {
          out.ok = true;
          out.kind = OdeClass::SpecialODE;
          out.order = max_order;
          out.coeffs.assign(coeff_by_order.begin(), coeff_by_order.end());
          out.note = "airy-parametric";
          return out;
        }
      }
      /* PARAMÉTRICO: P constante em x PROVADA por derivação (derivada identicamente nula ⇔
       * constante no domínio conectado — mesma técnica da detecção Cauchy-Euler acima); simbólico
       * (não racional) e sem ilhas aproximadas Numeric/Extended (promotion proibida — esses casos
       * seguem a recusa antiga <coefficient_unsupported_form>). */
      const auto c0_rational = full_simplify(c0).try_rational();
      const bool symbolic_coefficient =
          !c0.try_rational().has_value() && !c0_rational.has_value();
      const Expression derivative = full_simplify(differentiate(c0, variable));
      const auto derivative_zero = derivative.try_rational();
      if (symbolic_coefficient && derivative_zero.has_value() && derivative_zero->is_zero() &&
          !deq_contains_approximation(c0)) {
        out.ok = true;
        out.kind = OdeClass::ParametricCoefficients;
        out.order = max_order;
        out.coeffs.assign(coeff_by_order.begin(), coeff_by_order.end());
        out.note = "parametric-coefficients";
        return out;
      }
    }
  }

  /* y' + p(x)*y = q(x): ordem máxima 1, coeficiente de y' unitário racional e p(x) não-racional. */
  bool lead_unit = false;
  Expression px;
  for (const DeqTerm& t : terms) {
    const auto rat = deq_fold(t.coefficient).try_rational();
    if (t.is_derivative && t.order == 1) {
      if (rat && *rat == Rational{1}) lead_unit = true;
    } else if (!t.is_derivative) {
      px = t.coefficient;
    }
  }
  if (max_order == 1 && lead_unit && !px.is_null()) {
    out.ok = true;
    out.kind = OdeClass::FirstOrderLinear;
    out.px = px;
    out.qx = free_part.is_null() ? number(0) : free_part;
    out.note = "linear";
    return out;
  }

  out.note = all_rational ? "order_or_term_unsupported"
                          : "coefficient_unsupported_form";
  return out;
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
Expression deq_nonzero_or_null(const Expression& value) {
  if (value.is_null()) return Expression();
  const auto rat = expand(value).try_rational();
  if (rat && rat->is_zero()) return Expression();
  return value;
}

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
  if (argc < 2 || argc > 3) return SYM_OP_INVALID_ARG;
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
  if (argc >= 3) {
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
    if (g_conv_outcome == CONV_OP_REFUSED && g_conv_qualifier != nullptr) {
      copy_capped(g_conv_qualifier, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      if (g_conv_detail_ptr != nullptr) {
        copy_capped(g_conv_detail_ptr, out->conditions, sizeof(out->conditions), NULL_BOOL());
      }
    } else if (parsed_as_expression) {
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
  if (argc >= 3) {
    sm_err_cat var_cat = SYM_ERR_NONE;
    if (!text_to_expr(argv[2], &variable, &var_cat) || variable.is_null()) {
      return SYM_OP_INVALID_ARG;
    }
  }
  /* Tudo para um lado sem normalizar ANTES da classificação: expand() sobre um nó de derivação formal
   * reescreve a estrutura (medido: 'D(y,x)^2+y==0', que deveria cair em forma não-linear reconhecida,
   * chegava ao núcleo como outra coisa e respondia invalid-argument). A normalização aritmética fica nas
   * mãos do classificador, termo a termo, onde ela é necessária e visível. */
  const Expression eq = make_add({lhs, make_mul({number(-1), rhs})});
  const DeqClassification found = classify_deq_equation(eq, dependent, variable);
  if (!found.ok) {
    /* O canal de qualifier guarda SYM_UI_MAX_QUAL bytes com NUL: nota curta o bastante para nunca
     * chegar TRUNCADA no meio de uma palavra (medido antes: "classe_nao_detectada:nenhuma_de"). */
    std::string reason = found.note;
    copy_capped(reason, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_NOT_SUPPORTED;
  }
  /* [DSOLVE/SINAL] Medido e corrigido: eq = (parte com a dependente) + (parcela livre) = 0, logo
   * "parte com a dependente" = −parcela_livre. Passar a parcela SEM inverter o sinal publicava a família
   * da equação trocada — observado em 'dsolve(D(y,x,2)==sin(x), y)', que saía com cos/sin do lado errado
   * em vez de −sin(x)+C1·x+C2. A inversão vive num único lugar para não se repetir por classe. */
  const Expression ode_rhs = free_side_of(found);
  try {
    OdeSpec spec;
    spec.kind = found.kind;
    spec.variable = variable;
    if (found.kind == OdeClass::DirectIntegrate) {
      spec.order = found.order;
      spec.fx = ode_rhs;
    } else if (found.kind == OdeClass::ConstantCoefficients) {
      spec.order = found.order;
      spec.coeffs.assign(found.coeffs.begin(), found.coeffs.end());
      spec.qx = deq_nonzero_or_null(ode_rhs);
    } else if (found.kind == OdeClass::CauchyEuler) {
      /* Homogênea por construção do classificador (parcela livre ⇒ fora da detecção acima):
       * ode_rhs normaliza para AUSÊNCIA (null), que é exatamente o contrato de qx da lib. */
      spec.order = found.order;
      spec.coeffs.assign(found.coeffs.begin(), found.coeffs.end());
      spec.qx = deq_nonzero_or_null(ode_rhs);
    } else if (found.kind == OdeClass::ParametricCoefficients ||
               found.kind == OdeClass::HermiteEigenfunction ||
               found.kind == OdeClass::SpecialODE) {
      /* quântico-1d: homogêneas por construção dos detectores acima (parcela livre ⇒ fora);
       * qx normaliza para AUSÊNCIA como nas classes vizinhas. Publicação continua gateada pela
       * prova de resíduo da lib sobre os coeficientes ORIGINAIS. */
      spec.order = found.order;
      spec.coeffs.assign(found.coeffs.begin(), found.coeffs.end());
      spec.qx = deq_nonzero_or_null(ode_rhs);
    } else {
      spec.px = found.px;
      spec.qx = ode_rhs;
    }
    bool too_big = false;
    SymbolicOdeResult result = ode_solve_exact(spec);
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
        found.kind == OdeClass::ConstantCoefficients && found.order == 2 &&
        found.coeffs.size() == 3u) {
      const Expression ratio = expand(make_mul({make_mul({number(-1), found.coeffs[0]}),
                                               make_pow(found.coeffs[2], number(-1))}));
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
      copy_capped(found.note, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    }
    return fs;
  } catch (...) {
    return SYM_OP_INVALID_ARG;
  }
}

sm_status op_deq(const char* const* argv, int argc, sm_result* out) {
  if (argc < 2 || argc > (int)SYM_UI_MAX_ARGS) return SYM_OP_INVALID_ARG;
  /* Forma por EQUAÇÃO tem precedência: 'dsolve(D(y,x,2)+y==0, y)' não começa com nome de classe. Quando
   * argv[0] não é relação, a rota devolve INVALID_ARG e seguimos pelo vocabulário de classes. */
  if (argc >= 2 && argc <= 3) {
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
  try {
    auto parse_arg = [&](int index, Expression* target) -> bool {
      sm_err_cat cat = SYM_ERR_NONE;
      return text_to_expr(argv[index], target, &cat);
    };
    bool too_big = false;
    if (*cls == "laplace") {
      /* A facility nao existe na casa (medido por grep em include/ e src/). A recusa faz parte da
       * superficie publica em vez de simulacao: forma valida, capacidade ausente. */
      deq_refuse_qualifier("no_laplace_transform", out);
      return SYM_OP_NOT_SUPPORTED;
    }
    if (*cls == "exact") {
      if (argc < 3) return SYM_OP_INVALID_ARG;
      OdeExactSpec es;
      if (!parse_arg(1, &es.mx) || !parse_arg(2, &es.nx)) return SYM_OP_INVALID_ARG;
      if (argc >= 4 && !parse_arg(3, &es.x_variable)) return SYM_OP_INVALID_ARG;
      if (argc >= 5 && !parse_arg(4, &es.y_variable)) return SYM_OP_INVALID_ARG;
      return deq_publish(ode_solve_exact_differential(es), out, &too_big);
    }
    if (*cls == "homog") {
      OdeHomogeneousSpec hs;
      if (!parse_arg(1, &hs.ratio_function)) return SYM_OP_INVALID_ARG;
      if (argc >= 3 && !parse_arg(2, &hs.variable)) return SYM_OP_INVALID_ARG;
      if (argc >= 4 && !parse_arg(3, &hs.dependent)) return SYM_OP_INVALID_ARG;
      return deq_publish(ode_solve_homogeneous(hs), out, &too_big);
    }
    if (*cls == "bernoulli") {
      if (argc < 4) return SYM_OP_INVALID_ARG;
      OdeBernoulliSpec bs;
      if (!parse_arg(1, &bs.px) || !parse_arg(2, &bs.qx) || !parse_arg(3, &bs.exponent)) {
        return SYM_OP_INVALID_ARG;
      }
      if (argc >= 5 && !parse_arg(4, &bs.variable)) return SYM_OP_INVALID_ARG;
      if (argc >= 6 && !parse_arg(5, &bs.dependent)) return SYM_OP_INVALID_ARG;
      return deq_publish(ode_solve_bernoulli(bs), out, &too_big);
    }
    OdeSpec spec;
    if (*cls == "direct") {
      if (argc < 3) return SYM_OP_INVALID_ARG;
      Expression f, order_expr;
      if (!parse_arg(1, &f) || !parse_arg(2, &order_expr)) return SYM_OP_INVALID_ARG;
      const auto order = order_expr.try_rational();
      if (!order || !order->is_integer()) return SYM_OP_INVALID_ARG;
      if (!order->numerator().fits_long_long()) return SYM_OP_INVALID_ARG;
      spec.kind = OdeClass::DirectIntegrate;
      spec.fx = f;
      spec.order = order->numerator().to_long_long();
      if (argc >= 4 && !parse_arg(3, &spec.variable)) return SYM_OP_INVALID_ARG;
    } else if (*cls == "separable") {
      if (argc < 3) return SYM_OP_INVALID_ARG;
      Expression fx, gy;
      if (!parse_arg(1, &fx) || !parse_arg(2, &gy)) return SYM_OP_INVALID_ARG;
      spec.kind = OdeClass::Separable;
      spec.fx = fx;
      spec.gy = gy;
      if (argc >= 4 && !parse_arg(3, &spec.variable)) return SYM_OP_INVALID_ARG;
    } else if (*cls == "linear") {
      if (argc < 3) return SYM_OP_INVALID_ARG;
      Expression p, q;
      if (!parse_arg(1, &p) || !parse_arg(2, &q)) return SYM_OP_INVALID_ARG;
      spec.kind = OdeClass::FirstOrderLinear;
      spec.px = p;
      spec.qx = q;
      if (argc >= 4 && !parse_arg(3, &spec.variable)) return SYM_OP_INVALID_ARG;
    } else if (*cls == "constcoef") {
      if (argc < 3) return SYM_OP_INVALID_ARG;
      Expression coeffs_list, q;
      if (!parse_arg(1, &coeffs_list) || !parse_arg(2, &q)) return SYM_OP_INVALID_ARG;
      if (!is_list(coeffs_list)) return SYM_OP_INVALID_ARG;
      spec.kind = OdeClass::ConstantCoefficients;
      /* [DSOLVE/UAF] args() devolve o vector POR VALOR: chamar duas vezes cria dois temporários e os
       * iteradores apontavam para heaps diferentes — a mesma armadilha já pinada em audit_polynomial_
       * base_roots e corrigida em b39742f. Copiar uma vez, usar uma vez. */
      const std::vector<Expression> coeff_items = coeffs_list.args();
      spec.coeffs.assign(coeff_items.begin(), coeff_items.end());
      /* [DSOLVE/ORDEM] Medido: sem a ordem DECLARADA o núcleo responde invalid-argument para listas de
       * três coeficientes ([1,0,1]) enquanto aceita [1,1] — ele usa OdeSpec::order, não o tamanho da
       * lista. A ordem é o maior índice de derivada presente, que é exatamente size-1 aqui. */
      spec.order = spec.coeffs.empty() ? 0LL : (long long)spec.coeffs.size() - 1LL;
      spec.qx = q;
      if (argc >= 4 && !parse_arg(3, &spec.variable)) return SYM_OP_INVALID_ARG;
    } else if (*cls == "riccati") {
      /* [DSOLVE/RICCATI] y' = q0+q1·y+q2·y² COM solução particular yp (EDO-010). Aridade FECHADA:
       *   riccati,q0,q1,q2,yp[,x]
       * yp é parte do CONTRATO, não opcional: sem ele a lib declara NotSupported (Riccati genérica
       * vai a Bessel/Airy — fora da casa) e aridade menor cai no canal nomeado de entrada invalida,
       * como toda violação de contrato desta porta. Com yp, a família sai com prova dupla:
       * o hint é auditado por substituição na EDO ORIGINAL e o residuo da família geral é provado
       * de novo (solve_riccati); hint errado ⇒ ResourceLimit honesto, jamais chute.
       * Nota: pela rota de EQUAÇÃO a mesma EDO continua recusando <nonlinear_dependent_term> —
       * classificação automática NÃO adivinha a Riccati nem o hint; a face é a classe declarada. */
      if (argc < 5) return SYM_OP_INVALID_ARG;
      Expression q0, q1, q2, yp;
      if (!parse_arg(1, &q0) || !parse_arg(2, &q1) || !parse_arg(3, &q2) || !parse_arg(4, &yp)) {
        return SYM_OP_INVALID_ARG;
      }
      spec.kind = OdeClass::Riccati;
      spec.coeffs.assign({q0, q1, q2});
      spec.particular = yp;
      if (argc >= 6 && !parse_arg(5, &spec.variable)) return SYM_OP_INVALID_ARG;
    } else {
      /* Classe fora do vocabulario: recusa LISTANDO o vocabulario — a acao correta de quem lê é
       * saber quais formas esta porta aceita, não receber um invalido mudo. */
      std::string known = "classes:direct,separable,linear,constcoef,exact,homog,bernoulli,riccati";
      copy_capped(known, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      return SYM_OP_INVALID_ARG;
    }
    return deq_publish(ode_solve_exact(spec), out, &too_big);
  } catch (...) {
    return SYM_OP_INVALID_ARG;
  }
}


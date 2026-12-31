/* session_expand.c - bindings de sessao e expansao (extraido de session.c na
 * Fase 2 do refactor do REPL). Conteudo: nomes reservados, declaracoes de
 * funcao, designadores, expand_walk/expand_bindings. Reentrante: todo estado
 * vive em sm_session; sem stdio. */
#include "sym/session.h"
#include "sym/util.h"
#include "session_internal.h"

static const char* const session_cmds[] = {
  "help", "version", "format", "width", "height", "clear", "quit", "exit",
  "vars", "hist", "banner", "verbose"
};
#define N_SESSION_CMDS ((int)(sizeof(session_cmds) / sizeof(session_cmds[0])))

bool span_same(const char* a, unsigned la, const char* b) {
  size_t lb = sm_strlen(b);
  unsigned j;
  if (la != (unsigned)lb) {
    return false;
  }
  for (j = 0; j < la; j++) {
    if (a[j] != b[j]) {
      return false;
    }
  }
  return true;
}

/* Nome reservado = catalogo fechado (funcoes/constantes via accessors do
 * parser), comandos de calculo ou comandos de sessao. Binding sobre nome
 * reservado e recusa NOMEADA (sem colisao silenciosa com o catalogo). */
bool reserved_name(const char* nm, unsigned len) {
  int k;
  for (k = 0; k < (int)sm_catalog_fn_count(); k++) {
    if (span_same(nm, len, sm_catalog_fn_name((unsigned)k))) {
      return true;
    }
  }
  for (k = 0; k < (int)sm_catalog_const_count(); k++) {
    if (span_same(nm, len, sm_catalog_const_name((unsigned)k))) {
      return true;
    }
  }
  for (k = 0; k < (int)sm_command_count(); k++) {
    if (span_same(nm, len, sm_command_name((unsigned)k))) {
      return true;
    }
  }
  for (k = 0; k < N_SESSION_CMDS; k++) {
    if (span_same(nm, len, session_cmds[k])) {
      return true;
    }
  }
  return false;
}

/* [DECL-FIRST/sugestao-preservada] Quando o nome esta PERTO de algo do catalogo
 * (levenshtein <= 2 E lev*2 <= len — medido: sine/cox MANTÊM o palpite do parser
 * "did you mean"; y/g/f ficam DISTANTES e ganham a dica acionável de declaração).
 * Distância truncada no limiar (nomes > 64 não comparam — fora do domínio real). */
static bool name_near_candidate(const char* a, unsigned la, const char* b) {
  unsigned lb = (unsigned)sm_strlen(b);
  unsigned prev[65];
  unsigned cur[65];
  unsigned i;
  unsigned jj;
  if (la > 64u || lb > 64u) return false;
  for (i = 0u; i <= la; i++) prev[i] = i;
  for (jj = 1u; jj <= lb; jj++) {
    cur[0] = jj;
    for (i = 1u; i <= la; i++) {
      unsigned cost = (a[i - 1u] == b[jj - 1u]) ? 0u : 1u;
      unsigned v = prev[i - 1u] + cost;
      unsigned del = prev[i] + 1u;
      unsigned ins = cur[i - 1u] + 1u;
      if (del < v) v = del;
      if (ins < v) v = ins;
      cur[i] = v;
    }
    for (i = 0u; i <= la; i++) prev[i] = cur[i];
  }
  return prev[la] <= 2u && prev[la] * 2u <= la;
}

bool close_to_catalog(const char* nm, unsigned len) {
  unsigned k;
  for (k = 0u; k < sm_catalog_fn_count(); k++) {
    if (name_near_candidate(nm, len, sm_catalog_fn_name(k))) return true;
  }
  for (k = 0u; k < sm_catalog_const_count(); k++) {
    if (name_near_candidate(nm, len, sm_catalog_const_name(k))) return true;
  }
  for (k = 0u; k < N_SESSION_CMDS; k++) {
    if (name_near_candidate(nm, len, session_cmds[k])) return true;
  }
  return false;
}

const sm_binding* find_var(const sm_session* s, const char* nm, unsigned len) {
  int i;
  for (i = 0; i < (int)s->n_vars; i++) {
    if (span_same(nm, len, s->vars[i].name)) {
      return &s->vars[i];
    }
  }
  return NULL;
}

/* [DECL-FIRST] Extrai a variável de 'nome = function(var)' do texto-FONTE salvo.
 * Forma aceita: 'function' '(' ws IDENT ws ')' e nada além (aridade monocular estrita;
 * corpo '= expr' fica FORA por ambiguidade com a gramática '=' — follow-up documentado). */
bool decl_function_var(const char* expr, char* var_out, size_t cap) {
  unsigned n = (unsigned)sm_strlen(expr);
  unsigned i = 0;
  while (i < n && (expr[i] == ' ' || expr[i] == '\t')) i++;
  if (n - i < 8u || !span_same(expr + i, 8u, "function")) return false;
  i += 8u;
  while (i < n && (expr[i] == ' ' || expr[i] == '\t')) i++;
  if (i >= n || expr[i] != '(') return false;
  i++;
  while (i < n && (expr[i] == ' ' || expr[i] == '\t')) i++;
  {
    unsigned v0 = i;
    unsigned v1;
    while (i < n && ident_cont((unsigned char)expr[i])) i++;
    if (i == v0) return false;
    v1 = i;
    while (i < n && (expr[i] == ' ' || expr[i] == '\t')) i++;
    if (i >= n || expr[i] != ')') return false;
    i++;
    while (i < n && (expr[i] == ' ' || expr[i] == '\t')) i++;
    if (i != n) return false;
    {
      unsigned vl = v1 - v0;
      if (vl + 1u > cap) return false;
      {
        unsigned t;
        for (t = 0; t < vl; t++) var_out[t] = expr[v0 + t];
      }
      var_out[vl] = '\0';
    }
  }
  return true;
}

/* Estado de UMA expansao de linha (compartilhado por todos os escopos):
 * marca bindings em resolucao para detectar CICLO (p -> q -> p) por recusa
 * NOMEADA em vez de aninhamento infinito ou lixo. */
typedef struct {
  sm_session* s;
  bool busy[SYM_UI_MAX_VARS];
  unsigned depth;
} exp_state;

/* Escopo lexical de designadores: cada chamada designadora (diff(f,x),
 * solve(eq,x), grad(f,[x,y])...) abre um FILHO de `parent`; ocorrencias dos
 * nomes designados nos demais argumentos sao locais, nao bindings de sessao
 * — nao expandem. Lookup sobe a cadeia parent ate a raiz. Sem heap: o filho
 * vive no frame da chamada que o abre (recursao de expand_walk). */
typedef struct exp_scope {
  struct exp_scope* parent;
  char shadow[SYM_UI_MAX_ARGS][SYM_UI_MAX_NAME];
  unsigned n_shadow;
} exp_scope;

/* [BIND-DESIGNATOR] Chamadas cuja posicao de variavel DESIGNA uma variavel
 * (nao um valor): expandir o binding ali destroi a chamada ('x=0' fazia
 * solve(x*x==0,x) virar solve((0)*(0)==0,(0)) e recusar sem causa). O
 * argumento-designador e copiado verbatim; os demais expandem normalmente.
 * mode 1 = segundo argumento; mode 2 = ultimo argumento. FONTE UNICA de
 * metadados de designador: aridade espelha a tabela CMD (session.c) para
 * nomes de comando e os ramos de eval_expression_op para formas-expr;
 * o guard test_universal_expr confere os dois lados. only_when != 0:
 * designador so quando a aridade == only_when (dsolve: forma (eq,y)). */
typedef struct {
  const char* name;
  unsigned mode;
  unsigned min_args;
  unsigned max_args;
  unsigned only_when;
} designator_entry;
static const designator_entry kDesignators[] = {
  {"diff", 1, 2, 3, 0}, {"intg", 1, 2, 5, 0}, {"lim", 1, 3, 4, 0},
  {"taylor", 1, 4, 4, 0}, {"sum", 1, 4, 4, 0},
  {"product", 1, 4, 4, 0}, {"roots", 1, 2, 2, 0},
  {"roots_system", 1, 2, 2, 0},
  {"find_root", 1, 4, 4, 0}, {"n_sum", 1, 4, 5, 0}, {"n_product", 1, 4, 5, 0},
  {"n_integrate", 1, 2, 9, 0}, {"optimize", 1, 2, 2, 0},
  {"substitute", 1, 3, 3, 0}, {"analyze_rational", 1, 2, 2, 0},
  {"grad", 1, 2, 2, 0}, {"jac", 1, 2, 2, 0}, {"hess", 1, 2, 2, 0},
  {"divergence", 1, 2, 2, 0}, {"curl", 1, 2, 2, 0},
  {"scalar_curl", 1, 4, 4, 0}, {"classify_critical_point", 1, 3, 3, 0},
  {"parity", 1, 2, 2, 0}, {"classify_continuity_at", 1, 3, 3, 0},
  {"D", 1, 2, 3, 0}, {"dsolve", 1, 2, 6, 2}, {"solve", 2, 2, 4, 0},
  /* fix: 2º argumento é designador (variável explícita) só na aridade 5
   * (family, x, x0, y0, y'(x0)), onde é inequivoco; em 3–4 o 2º argumento
   * pode ser o ponto x0 e expande normalmente. */
  {"fix", 1, 3, 5, 5},
};
static const designator_entry* find_designator(const char* name, unsigned len) {
  unsigned k;
  for (k = 0; k < sizeof(kDesignators) / sizeof(kDesignators[0]); k++) {
    if (sm_strlen(kDesignators[k].name) == len &&
        span_same(name, len, kDesignators[k].name)) {
      return &kDesignators[k];
    }
  }
  return NULL;
}
unsigned sm_designator_mode(const char* name, unsigned len) {
  const designator_entry* e = find_designator(name, len);
  return e != NULL ? e->mode : 0u;
}
unsigned sm_designator_arity(const char* name, unsigned len, unsigned* min_args,
                             unsigned* max_args, unsigned* only_when) {
  const designator_entry* e = find_designator(name, len);
  if (e == NULL) return 0u;
  *min_args = e->min_args;
  *max_args = e->max_args;
  *only_when = e->only_when;
  return e->mode;
}

static bool is_shadowed(const exp_scope* scope, const char* name, unsigned len) {
  unsigned k;
  for (; scope != NULL; scope = scope->parent) {
    for (k = 0; k < scope->n_shadow; k++) {
      if (sm_strlen(scope->shadow[k]) == len && span_same(name, len, scope->shadow[k])) return true;
    }
  }
  return false;
}

/* Scanner de token de identificador: devolve o fim (exclusivo) do token em i. */
static unsigned scan_ident_end(const char* src, unsigned len, unsigned i) {
  unsigned j = i;
  while (j < len && ident_cont((unsigned char)src[j])) j++;
  return j;
}

static unsigned skip_blank(const char* src, unsigned len, unsigned k) {
  while (k < len && (src[k] == ' ' || src[k] == '\t')) k++;
  return k;
}

/* Fecha o grupo '(' ... ')' aberto em open; brackets != 0 conta tambem '[' ... ']'.
 * Devolve o indice do fechamento, ou len se desbalanceado. */
static unsigned find_matching_paren(const char* src, unsigned len, unsigned open, bool brackets) {
  unsigned depth = 1u, q = open + 1u;
  while (q < len && depth > 0u) {
    if (src[q] == '(' || (brackets && src[q] == '[')) depth++;
    else if (src[q] == ')' || (brackets && src[q] == ']')) { depth--; if (depth == 0u) break; }
    q++;
  }
  return q;
}

/* Divide src[begin,end) em spans de topo (virgulas em profundidade 0).
 * Devolve false se estourar max_spans. */
static bool split_top_spans(const char* src, unsigned begin, unsigned end, unsigned* spans,
                            unsigned max_spans, unsigned* nspans) {
  unsigned d = 0, st = begin, t;
  *nspans = 0;
  for (t = begin; t <= end; t++) {
    if (t == end || (src[t] == ',' && d == 0u)) {
      if (*nspans >= max_spans) return false;
      spans[(*nspans)++] = st;
      st = t + 1u;
    } else if (src[t] == '(' || src[t] == '[') d++;
    else if (src[t] == ')' || src[t] == ']') d--;
  }
  return true;
}

/* Copia src[begin,end) para out (overflow -> EXP_OVERFLOW com err_col=col). */
static exp_rc append_span(char* out, size_t cap, size_t* n, const char* src, unsigned begin,
                          unsigned end, unsigned* err_col, unsigned col) {
  unsigned t;
  for (t = begin; t < end; t++) {
    if (*n + 1u >= cap) { *err_col = col; return EXP_OVERFLOW; }
    out[(*n)++] = src[t];
  }
  return EXP_OK;
}

/* Coleta os identificadores em src[begin,end) como nomes sombreados em inner. */
static void collect_shadow_idents(const char* src, unsigned begin, unsigned end, exp_scope* inner) {
  unsigned t0;
  for (t0 = begin; t0 < end; t0++) {
    if (ident_start(src[t0]) && (t0 == begin || !ident_cont((unsigned char)src[t0 - 1u]))) {
      unsigned t1 = t0, t2;
      while (t1 < end && ident_cont((unsigned char)src[t1])) t1++;
      if (inner->n_shadow < SYM_UI_MAX_ARGS && t1 - t0 + 1u <= SYM_UI_MAX_NAME) {
        for (t2 = 0; t2 < t1 - t0; t2++) inner->shadow[inner->n_shadow][t2] = src[t0 + t2];
        inner->shadow[inner->n_shadow][t1 - t0] = '\0';
        inner->n_shadow++;
      }
      t0 = t1;
    }
  }
}

static exp_rc expand_walk(sm_session* s, exp_state* es, const exp_scope* scope,
                          const char* src, char* out, size_t cap, size_t* n,
                          unsigned* err_col);

/* Recursao de binding: resolve a fonte do binding rep_ix em "(<fonte expandida>)"
 * no escopo DO USO. Guarda de ciclo por es->busy; profundidade por es->depth. */
static exp_rc expand_binding_ref(sm_session* s, exp_state* es, const exp_scope* scope,
                                 int rep_ix, unsigned col, char* out, size_t cap, size_t* n,
                                 unsigned* err_col) {
  exp_rc rc;
  if (es->busy[rep_ix]) {
    *err_col = col;
    return EXP_CYCLE;
  }
  es->busy[rep_ix] = true;
  es->depth++;
  if (*n + 1u + 1u >= cap) {
    *err_col = col;
    return EXP_OVERFLOW;
  }
  out[(*n)++] = '(';
  rc = expand_walk(s, es, scope, s->vars[rep_ix].expr, out, cap, n, err_col);
  es->depth--;
  es->busy[rep_ix] = false;
  if (rc != EXP_OK) return rc;
  if (*n + 2u >= cap) {
    *err_col = col;
    return EXP_OVERFLOW;
  }
  out[(*n)++] = ')';
  return EXP_OK;
}

/* Miolo recursivo: expande src em out (buffer do chamador, contador n).
 * Referencias a bindings viram "(<fonte expandida>)"; '_' usa o slot ultimo.
 * Profundidade limitada a SYM_UI_MAX_VARS (cada nivel consome um binding). */
static exp_rc expand_walk(sm_session* s, exp_state* es, const exp_scope* scope,
                          const char* src, char* out, size_t cap, size_t* n,
                          unsigned* err_col) {
  unsigned len = (unsigned)sm_strlen(src);
  unsigned i = 0;
  if (es->depth >= SYM_UI_MAX_VARS) {
    *err_col = 0;
    return EXP_CYCLE;
  }
  while (i < len) {
    char c = src[i];
    bool tok_start = ident_start(c) && (i == 0u || !ident_cont((unsigned char)src[i - 1u]));
    if (tok_start) {
      unsigned j = scan_ident_end(src, len, i);
      const char* rep = NULL;
      int rep_ix = -1;
      /* [BIND-DESIGNATOR] chamada com posicao-designador: expande cada
       * argumento exceto o designador, que vai verbatim. dsolve so tem
       * designador na forma de 2 argumentos (eq, y); nas formas por classe
       * o 2o argumento e expressao/classe e expande normalmente. */
      {
        unsigned k2 = skip_blank(src, len, j);
        int dmode = 0;
        unsigned only_when = 0;
        if (k2 < len && src[k2] == '(' && find_var(s, src + i, j - i) == NULL) {
          unsigned dmin = 0, dmax = 0;
          dmode = (int)sm_designator_arity(src + i, j - i, &dmin, &dmax, &only_when);
        }
        if (dmode != 0) {
          unsigned q = find_matching_paren(src, len, k2, true);
          if (q < len) {
            /* divide o interior em spans de topo (virgulas em profundidade 0) */
            unsigned spans[SYM_UI_MAX_ARGS + 1u];
            unsigned nspans = 0;
            const bool overflow_spans =
                !split_top_spans(src, k2 + 1u, q, spans, SYM_UI_MAX_ARGS + 1u, &nspans);
            /* designador restrito a aridade (only_when, ex.: dsolve por classe):
             * fora dela, expansao comum de todos os argumentos */
            if (!(only_when != 0u && nspans != only_when) && !overflow_spans && nspans >= 2u) {
              unsigned di = (dmode == 1) ? 1u : nspans - 1u;
              unsigned a;
              bool ok = true;
              /* [BIND-DESIGNATOR] abre escopo FILHO (parent = escopo corrente) com
               * os nomes designados (identificadores do span-designador, ex.: 'x'
               * ou '[x, y]') para sombrear nos demais argumentos */
              exp_scope inner;
              inner.parent = (exp_scope*)scope;
              inner.n_shadow = 0;
              {
                const unsigned as0 = spans[di];
                const unsigned ae0 = (di + 1u < nspans) ? spans[di + 1u] - 1u : q;
                collect_shadow_idents(src, as0, ae0, &inner);
              }
              /* nome + '(' verbatim */
              if (ok) {
                const exp_rc rc_name = append_span(out, cap, n, src, i, k2 + 1u, err_col, i);
                if (rc_name != EXP_OK) return rc_name;
              }
              for (a = 0; a < nspans && ok; a++) {
                unsigned as = spans[a];
                unsigned ae = (a + 1u < nspans) ? spans[a + 1u] - 1u : q;
                if (a == di) {
                  const exp_rc rc_span = append_span(out, cap, n, src, as, ae, err_col, i);
                  if (rc_span != EXP_OK) return rc_span;
                } else {
                  char abuf[SYM_UI_MAX_LINE];
                  unsigned alen = ae - as;
                  unsigned t3;
                  size_t an = 0;
                  exp_rc rc;
                  if (alen + 1u > sizeof(abuf)) { *err_col = i; return EXP_OVERFLOW; }
                  for (t3 = 0; t3 < alen; t3++) abuf[t3] = src[as + t3];
                  abuf[alen] = '\0';
                  rc = expand_walk(s, es, &inner, abuf, out, cap, n, err_col);
                  if (rc != EXP_OK) return rc;
                  (void)an;
                }
                if (a + 1u < nspans) {
                  if (*n + 1u >= cap) { *err_col = i; return EXP_OVERFLOW; }
                  out[(*n)++] = ',';
                }
              }
              if (*n + 1u >= cap) { *err_col = i; return EXP_OVERFLOW; }
              out[(*n)++] = ')';
              i = q + 1u;
              continue;
            }
          }
        }
      }
      if (j - i == 1u && src[i] == '_') {
        if (!s->have_last) {
          *err_col = i;
          return EXP_UNSET_LAST;
        }
        rep = s->last;
      } else if (is_shadowed(scope, src + i, j - i) &&
                 !(find_var(s, src + i, j - i) != NULL && find_var(s, src + i, j - i)->kind == 1u)) {
        /* sombreamento vale para bindings de VALOR; declaracoes de funcao
         * (kind 1) seguem o caminho DECL-FIRST abaixo (y(x) -> y) */
        /* variavel designada pela chamada corrente: copia verbatim */
        {
          const exp_rc rc_shadow = append_span(out, cap, n, src, i, j, err_col, i);
          if (rc_shadow != EXP_OK) return rc_shadow;
        }
        i = j;
        continue;
      } else {
        /* [DECL-FIRST] declarações de função NÃO expandem como valor: a aplicação
         * nome(var-declarada) normaliza para o header canônico nome (parênteses do grupo
         * descartados — y(x)≡y é a convenção DSolve da casa); referência sola permanece o
         * símbolo sem qualquer embrulho. Fora da variável declarada ⇒ recusa NOMEADA. */
        const sm_binding* fbind = find_var(s, src + i, j - i);
        if (fbind != NULL && fbind->kind == 1u) {
          unsigned k2 = skip_blank(src, len, j);
          if (k2 < len && src[k2] == '(') {
            unsigned q = find_matching_paren(src, len, k2, false);
            char dvar[SYM_UI_MAX_NAME];
            unsigned a0, a1;
            if (!(q < len) ||
                !decl_function_var(fbind->expr, dvar, sizeof(dvar))) {
              *err_col = i;
              return EXP_BAD_APPL;
            }
            a0 = skip_blank(src, len, k2 + 1u);
            a1 = q;
            while (a1 > a0 && (src[a1 - 1u] == ' ' || src[a1 - 1u] == '\t')) a1--;
            {
              unsigned dv = (unsigned)sm_strlen(dvar);
              bool match = ((a1 - a0) == dv);
              unsigned t;
              for (t = 0u; match && t < dv; t++) {
                if (src[a0 + t] != dvar[t]) match = false;
              }
              if (!match) {
                *err_col = i;
                return EXP_BAD_APPL;
              }
            }
            if (*n + (j - i) + 1u >= cap) {
              *err_col = i;
              return EXP_OVERFLOW;
            }
            {
              unsigned t;
              for (t = i; t < j; t++) out[(*n)++] = src[t];
            }
            i = q + 1u;
            continue;
          }
          /* referência SOLA ao header: cópia literal, sem expansao/embrulho */
          if (*n + (j - i) + 1u >= cap) {
            *err_col = i;
            return EXP_OVERFLOW;
          }
          {
            unsigned t;
            for (t = i; t < j; t++) out[(*n)++] = src[t];
          }
          i = j;
          continue;
        }
        const sm_binding* bv = find_var(s, src + i, j - i);
        if (bv != NULL) {
          int k;
          for (k = 0; k < (int)s->n_vars; k++) {
            if (&s->vars[k] == bv) {
              rep_ix = k;
              break;
            }
          }
        }
      }
      if (rep_ix >= 0) {
        /* referencia a binding: resolve RECURSIVAMENTE (escopo pleno) */
        const exp_rc rc = expand_binding_ref(s, es, scope, rep_ix, i, out, cap, n, err_col);
        if (rc != EXP_OK) return rc;
        i = j;
        continue;
      }
      if (rep != NULL) {
        size_t rl = sm_strlen(rep);
        if (*n + rl + 2u + 1u > cap) {
          *err_col = i;
          return EXP_OVERFLOW;
        }
        out[(*n)++] = '(';
        {
          size_t k;
          for (k = 0; k < rl; k++) {
            out[(*n)++] = rep[k];
          }
        }
        out[(*n)++] = ')';
        i = j;
        continue;
      }
      {
        const exp_rc rc_tok = append_span(out, cap, n, src, i, j, err_col, i);
        if (rc_tok != EXP_OK) return rc_tok;
      }
      i = j;
      continue;
    }
    if (*n + 1u >= cap) {
      *err_col = i;
      return EXP_OVERFLOW;
    }
    out[(*n)++] = c;
    i++;
  }
  return EXP_OK;
}

/* Expande referencias a bindings em src para s->subs (contrato estavel para
 * chamadores). Tokenizacao maximal: "xy" nao expande "x"; o 'e' de "1e3" nao
 * eh token porque vem apos digito. */
exp_rc expand_bindings(sm_session* s, const char* src, unsigned* err_col) {
  exp_state es;
  exp_scope root;
  exp_rc rc;
  size_t n = 0;
  {
    unsigned k;
    for (k = 0; k < SYM_UI_MAX_VARS; k++) {
      es.busy[k] = false;
    }
  }
  es.s = s;
  es.depth = 0;
  root.parent = NULL; /* raiz: sem designador ativo */
  root.n_shadow = 0;
  rc = expand_walk(s, &es, &root, src, s->subs, sizeof(s->subs), &n, err_col);
  if (rc == EXP_OK) {
    s->subs[n] = '\0';
  }
  return rc;
}

/* Ha alguma referencia visivel a bindings? Evita copiar linhas quando a sessao
 * nao tem nada vinculado (comportamento identico ao pre-missao). */
bool has_binding_ref(const sm_session* s, const char* line) {
  unsigned len = (unsigned)sm_strlen(line);
  unsigned i = 0;
  if (s->n_vars == 0u) {
    /* so resta verificar '_' */
  } else {
    return true; /* conservador: sempre expande quando ha bindings */
  }
  while (i < len) {
    if (line[i] == '_' &&
        (i == 0u || !ident_cont((unsigned char)line[i - 1u]))) {
      return true;
    }
    i++;
  }
  return false;
}

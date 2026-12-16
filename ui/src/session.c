/* session.c - loop de comandos em texto (sym/session.h). Reentrante: todo estado
 * vive em sm_session; saida somente por io.puts; nenhum stdio aqui.
 *
 * Formas aceitas (registro completo em docs/grammar.md):
 *   nome(args...)      comando estilo funcao; args = textos crus separados por
 *                      virgulas no NIVEL ZERO (parenteses/colchetes internos respeitados)
 *   expressao          atalho para eval(expressao)
 *   lhs == rhs         atalho no nivel zero para eq(lhs,rhs)
 * Comandos de sessao: help version format width height clear quit exit.
 * Atribuicao ':=' e definicao de funcao abstrata NAO sao suportadas nesta camada
 * (registrado em docs/limits.md com o que as destrava).
 *
 * CONTINUACAO MULTILINHA (camada REPL): quando uma linha termina com delimitadores
 * abertos ('(' ou '['), o REPL acumula linhas (join com espaco) e imprime o prompt
 * de continuacao ate o balanceamento; EOF com delimitadores aberto produz erro
 * [delimitador] honesto via sm_session_eof. sm_session_run_line continua ESTRITO
 * (contrato de linha unica preservado para testes/scripts). */
#include "sym/session.h"
#include "sym/util.h"

typedef struct {
  const char* name;
  sm_u16 len;
  sm_op op;
  unsigned min_args;
  unsigned max_args;
} cmd_entry;

#define CMD(name, op, mn, mx) {name, (sm_u16)(sizeof(name) - 1u), op, mn, mx}

static const cmd_entry commands[] = {
  CMD("eval", SYM_OP_EVAL, 1, 1),
  CMD("diff", SYM_OP_DIFF, 2, 3),
  CMD("intg", SYM_OP_INTEGRATE, 2, 4),
  CMD("lim", SYM_OP_LIMIT, 3, 3),
  CMD("series", SYM_OP_SERIES, 4, 4),
  CMD("simplify", SYM_OP_SIMPLIFY, 1, 1),
  CMD("expand", SYM_OP_EXPAND, 1, 1),
  CMD("factor", SYM_OP_FACTOR, 1, 1),
  CMD("together", SYM_OP_TOGETHER, 1, 1),
  CMD("apart", SYM_OP_APART, 1, 2),
  CMD("cancel", SYM_OP_CANCEL, 1, 1),
  CMD("texp", SYM_OP_TRIG_EXPAND, 1, 1),
  CMD("treduce", SYM_OP_TRIG_REDUCE, 1, 1),
  CMD("numv", SYM_OP_NUMERIC, 1, 1),
  CMD("eq", SYM_OP_EQUIVALENT, 2, 2),
  CMD("solve", SYM_OP_SOLVE, 2, 4)
};

#define N_COMMANDS ((int)(sizeof(commands) / sizeof(commands[0])))

static const cmd_entry* find_command(const char* name, unsigned len) {
  int i;
  for (i = 0; i < N_COMMANDS; i++) {
    unsigned j;
    bool same = commands[i].len == len;
    for (j = 0; same && j < len; j++) {
      if (commands[i].name[j] != name[j]) {
        same = false;
      }
    }
    if (same) {
      return &commands[i];
    }
  }
  return NULL;
}

/* Distancia de edicao curta (Levenshtein) para nomes pequenos; casais longos
 * demais sao rejeitados antes de calcular (sem VLA: linha fixa de DP). */
static unsigned edit_distance(const char* a, unsigned la, const char* b, unsigned lb) {
  unsigned row[SYM_UI_MAX_NAME + 1u];
  unsigned i, j;
  if (la > SYM_UI_MAX_NAME || lb > SYM_UI_MAX_NAME) {
    return 99u; /* fora do orcamento de sugestao: sem palpite */
  }
  for (j = 0; j <= lb; j++) {
    row[j] = j;
  }
  for (i = 1; i <= la; i++) {
    unsigned prev_diag = row[0];
    row[0] = i;
    for (j = 1; j <= lb; j++) {
      unsigned prev_up = row[j];
      unsigned del = prev_up + 1u;
      unsigned ins = row[j - 1u] + 1u;
      unsigned sub = prev_diag + ((a[i - 1u] == b[j - 1u]) ? 0u : 1u);
      row[j] = sub < del ? (sub < ins ? sub : ins) : (del < ins ? del : ins);
      prev_diag = prev_up;
    }
  }
  return row[lb];
}

/* Melhor candidato proximo no catalogo FECHADO (funcoes + constantes) e nos
 * comandos da sessao. Limite honesto: distancia <= 2 para nomes com >= 4
 * chars; distancia <= 1 para nomes de 3 chars (evita palpitoes tipo foo->log).
 * Empate pela ordem da tabela (determinismo). Sem candidato: NULL. */
static const char* suggest_name(const char* nm, unsigned len) {
  static const char* const session_cmds[] = {
    "help", "version", "format", "width", "height", "clear", "quit", "exit"
  };
  const char* best = NULL;
  unsigned limit = (len >= 4u) ? 2u : 1u;
  unsigned bestd = limit + 1u;
  int k;
  size_t cl;
  unsigned d;
  if (len < 3u) {
    return NULL;
  }
  for (k = 0; k < (int)(sizeof(session_cmds) / sizeof(session_cmds[0])); k++) {
    cl = sm_strlen(session_cmds[k]);
    d = edit_distance(nm, len, session_cmds[k], (unsigned)cl);
    if (d < bestd) {
      bestd = d;
      best = session_cmds[k];
    }
  }
  for (k = 0; k < (int)sm_catalog_fn_count(); k++) {
    cl = sm_strlen(sm_catalog_fn_name((unsigned)k));
    d = edit_distance(nm, len, sm_catalog_fn_name((unsigned)k), (unsigned)cl);
    if (d < bestd) {
      bestd = d;
      best = sm_catalog_fn_name((unsigned)k);
    }
  }
  for (k = 0; k < (int)sm_catalog_const_count(); k++) {
    cl = sm_strlen(sm_catalog_const_name((unsigned)k));
    d = edit_distance(nm, len, sm_catalog_const_name((unsigned)k), (unsigned)cl);
    if (d < bestd) {
      bestd = d;
      best = sm_catalog_const_name((unsigned)k);
    }
  }
  return bestd <= limit ? best : NULL;
}

static void emit_err(sm_session* s, sm_err_cat cat, unsigned col0, const char* msg) {
  /* Buffer folgado: mensagens podem chegar com sufixo de sugestao de nome
   * montado pela camada de apresentacao (o parser permanece intocado). */
  char line[2u * SYM_UI_MAX_ERRMSG + 48u];
  sm_buf b;
  const char* catname = "erro";
  switch (cat) {
    case SYM_ERR_SYNTAX: catname = "sintaxe"; break;
    case SYM_ERR_DELIM: catname = "delimitador"; break;
    case SYM_ERR_UNKNOWN_NAME: catname = "nome-desconhecido"; break;
    case SYM_ERR_ARITY: catname = "aridade"; break;
    case SYM_ERR_DEPTH: catname = "profundidade"; break;
    case SYM_ERR_SIZE: catname = "tamanho"; break;
    default: break;
  }
  sm_buf_init(&b, line, sizeof(line));
  sm_buf_puts(&b, "erro[");
  sm_buf_puts(&b, catname);
  sm_buf_puts(&b, "] coluna ");
  sm_buf_int(&b, (long)(col0 + 1u));
  sm_buf_puts(&b, ": ");
  sm_buf_puts(&b, msg);
  line[b.len < sizeof(line) ? b.len : sizeof(line) - 1u] = '\0';
  s->io.puts(s->io.user, line);
}

static void emit_parser_err(sm_session* s) {
  /* ctx->err.col ja e 1-based; emit_err espera offset 0-based */
  unsigned col = s->pctx.err.col > 0 ? s->pctx.err.col - 1u : 0u;
  if (s->pctx.err.cat == SYM_ERR_UNKNOWN_NAME) {
    /* Sugerencia BASICA por distancia de edicao curta contra o catalogo FECHADO
     * (funcoes + constantes) e os comandos da sessao. Sem candidato proximo:
     * nenhuma sugestao (recusa honesta vale mais que palpite). O texto do
     * parser nao e alterado (goldens pinados); o sufixo vive aqui.
     * err.col aponta para o OFFSET (0-based) do nome na linha analisada. */
    const char* q = s->pctx.src + col;
    unsigned end = 0;
    const char* sug;
    while (q[end] != '\0' &&
           ((q[end] >= 'a' && q[end] <= 'z') ||
            (q[end] >= 'A' && q[end] <= 'Z') ||
            (q[end] >= '0' && q[end] <= '9') || q[end] == '_')) {
      end++;
    }
    if (end > 0) {
      sug = suggest_name(q, end);
    } else {
      sug = NULL;
    }
    if (sug != NULL) {
      char ext[SYM_UI_MAX_ERRMSG + 40u];
      sm_buf b;
      sm_buf_init(&b, ext, sizeof(ext));
      sm_buf_puts(&b, s->pctx.err.msg);
      sm_buf_puts(&b, "; did you mean '");
      sm_buf_puts(&b, sug);
      sm_buf_ch(&b, '\'');
      sm_buf_ch(&b, '?');
      ext[b.len < sizeof(ext) ? b.len : sizeof(ext) - 1u] = '\0';
      emit_err(s, s->pctx.err.cat, col, ext);
      return;
    }
  }
  emit_err(s, s->pctx.err.cat, col, s->pctx.err.msg);
}

static void emit_result(sm_session* s, sm_status st, const sm_result* res) {
  char out[4 * SYM_UI_MAX_TEXT + 64];
  size_t n = sm_render_result(out, sizeof(out), st, res);
  if (n + 1u <= sizeof(out)) {
    s->io.puts(s->io.user, out);
  } else {
    s->io.puts(s->io.user,
               "erro[tamanho] resultado excede o buffer de apresentacao");
  }
}

static const char* skip_ws(const char* s) {
  while (*s == ' ' || *s == '\t') {
    s++;
  }
  return s;
}

static bool ident_start(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}
static bool ident_cont(char c) {
  return ident_start(c) || (c >= '0' && c <= '9');
}

/* Copia o span [src+start, src+end) em dst com NUL. Retorna falso se nao couber. */
static bool copy_arg(char* dst, const char* src, unsigned start, unsigned end) {
  if (end - start + 1u > SYM_UI_MAX_LINE) {
    return false;
  }
  {
    unsigned i;
    for (i = 0; i < end - start; i++) {
      dst[i] = src[start + i];
    }
    dst[end - start] = '\0';
  }
  return true;
}

/* Divide o interior de uma chamada em argumentos no nivel zero. Os argumentos sao
 * copiados em s->argbuf (storage da sessao; reentrante). */
static bool split_args(sm_session* s, const char* inner, unsigned inner_len,
                       char** argv, unsigned* argc, unsigned base_col) {
  unsigned depth = 0;
  unsigned n = 0;
  unsigned start = 0;
  unsigned end_cut;
  unsigned i;
  *argc = 0;
  for (i = 0; i <= inner_len; i++) {
    char c = (i < inner_len) ? inner[i] : '\0';
    bool stop = (c == ',' && depth == 0) || c == '\0';
    if (!stop) {
      if (c == '(' || c == '[') {
        depth++;
      } else if (c == ')' || c == ']') {
        if (depth == 0) {
          emit_err(s, SYM_ERR_DELIM, base_col + i,
                   "unbalanced closer inside argument list");
          return false;
        }
        depth--;
      }
      continue;
    }
    end_cut = i;
    while (start < end_cut && (inner[start] == ' ' || inner[start] == '\t')) {
      start++;
    }
    while (end_cut > start &&
           (inner[end_cut - 1u] == ' ' || inner[end_cut - 1u] == '\t')) {
      end_cut--;
    }
    if (n >= SYM_UI_MAX_ARGS) {
      emit_err(s, SYM_ERR_SIZE, base_col + start, "too many arguments in call");
      return false;
    }
    if (end_cut == start) {
      emit_err(s, SYM_ERR_SYNTAX, base_col + start, "empty argument in call");
      return false;
    }
    if (!copy_arg(s->argbuf[n], inner, start, end_cut)) {
      emit_err(s, SYM_ERR_SIZE, base_col + start, "argument too long");
      return false;
    }
    argv[n] = s->argbuf[n];
    n++;
    if (c == '\0') {
      break;
    }
    start = i + 1;
  }
  *argc = n;
  return true;
}

/* Executa um comando estilo funcao ja identificado. */
static sm_status run_call(sm_session* s, const cmd_entry* ce, const char* line,
                          unsigned open_paren, const char* closer) {
  char* argv[SYM_UI_MAX_ARGS];
  unsigned argc = 0;
  sm_result res;
  sm_status st;
  unsigned inner_len = (unsigned)(closer - (line + open_paren) - 1u);
  if (ce->min_args == 0 && ce->max_args == 0) {
    st = s->engine->invoke(s->engine->user, ce->op, NULL, 0, &res);
    emit_result(s, st, &res);
    s->cmd_count++;
    return st;
  }
  if (!split_args(s, line + open_paren + 1u, inner_len, argv, &argc, open_paren)) {
    return SYM_OP_ABORTED; /* erro ja impresso */
  }
  if (argc < ce->min_args || argc > ce->max_args) {
    emit_err(s, SYM_ERR_ARITY, open_paren,
             "wrong number of arguments for this command");
    return SYM_OP_ABORTED;
  }
  st = s->engine->invoke(s->engine->user, ce->op, (const char* const*)argv,
                         (int)argc, &res);
  emit_result(s, st, &res);
  s->cmd_count++;
  return st;
}

/* Valida uma expressao pelo parser do nucleo antes de entregar ao motor
 * (conservador: erro de sintaxe nunca chega ao motor). */
static bool validate_expr(sm_session* s, const char* text) {
  sm_u16 root = sm_parse(&s->pctx, text);
  if (root == (sm_u16)-1) {
    emit_parser_err(s);
    return false;
  }
  return true;
}

static sm_status run_bare(sm_session* s, const char* line) {
  unsigned depth = 0;
  unsigned i;
  sm_result res;
  sm_status st;
  /* procura '==' no nivel zero */
  for (i = 0; line[i] != '\0'; i++) {
    char c = line[i];
    if (c == '(' || c == '[') {
      depth++;
    } else if (c == ')' || c == ']') {
      if (depth > 0) {
        depth--;
      }
    } else if (c == '=' && depth == 0 && line[i + 1] == '=') {
      char* argv[2];
      unsigned a = 0;
      unsigned ls = 0;
      unsigned le = i;
      unsigned rs = i + 2u;
      unsigned re = (unsigned)sm_strlen(line);
      while (ls < le && (line[ls] == ' ' || line[ls] == '\t')) {
        ls++;
      }
      while (le > ls && (line[le - 1] == ' ' || line[le - 1] == '\t')) {
        le--;
      }
      while (rs < re && (line[rs] == ' ' || line[rs] == '\t')) {
        rs++;
      }
      while (re > rs && (line[re - 1] == ' ' || line[re - 1] == '\t')) {
        re--;
      }
      if (le == ls || re == rs) {
        emit_err(s, SYM_ERR_SYNTAX, le, "empty side of '==' equivalence");
        return SYM_OP_ABORTED;
      }
      if (!copy_arg(s->argbuf[0], line, ls, le) ||
          !copy_arg(s->argbuf[1], line, rs, re)) {
        emit_err(s, SYM_ERR_SIZE, ls, "side of '==' too long");
        return SYM_OP_ABORTED;
      }
      argv[a++] = s->argbuf[0];
      argv[a++] = s->argbuf[1];
      if (!validate_expr(s, argv[0])) {
        return SYM_OP_ABORTED;
      }
      if (!validate_expr(s, argv[1])) {
        return SYM_OP_ABORTED;
      }
      st = s->engine->invoke(s->engine->user, SYM_OP_EQUIVALENT,
                             (const char* const*)argv, 2, &res);
      emit_result(s, st, &res);
      s->cmd_count++;
      return st;
    }
  }
  if (!validate_expr(s, line)) {
    return SYM_OP_ABORTED;
  }
  st = s->engine->invoke(s->engine->user, SYM_OP_EVAL, &line, 1, &res);
  emit_result(s, st, &res);
  s->cmd_count++;
  return st;
}

/* Comandos de sessao com argumento opcional ("format 2d", "width 40"): casa pelo
 * PREFIXO-nome da linha exigindo fronteira de palavra apos o nome.
 * Retorna true se reconheceu e processou. */
typedef struct {
  const char* tail;
} cmd_hit;

static bool cmd_prefix(const char* line, const char* name, cmd_hit* hit) {
  unsigned nl = (unsigned)sm_strlen(name);
  size_t ll = sm_strlen(line);
  unsigned j;
  bool same = ll >= nl;
  for (j = 0; same && j < nl; j++) {
    if (line[j] != name[j]) {
      same = false;
    }
  }
  if (!same) {
    return false;
  }
  if (ll > nl && line[nl] != ' ' && line[nl] != '\t') {
    return false; /* prefixo maior, ex.: 'helpme' nao eh 'help' */
  }
  hit->tail = skip_ws((const char*)line + nl);
  return true;
}

static bool parse_uint_arg(const char* tail, long limit, long* out) {
  long v = 0;
  const char* q = tail;
  if (*q == '\0') {
    return false;
  }
  while (*q >= '0' && *q <= '9') {
    v = v * 10 + (*q - '0');
    q++;
    if (v > limit) {
      return false;
    }
  }
  if (*q != '\0' || v < 1) {
    return false;
  }
  *out = v;
  return true;
}

static bool run_session_cmd(sm_session* s, const char* line) {
  cmd_hit hit;
  long v = 0;
  unsigned tcol;
  if (cmd_prefix(line, "help", &hit)) {
    tcol = (unsigned)(hit.tail - line);
    if (*hit.tail != '\0') {
      emit_err(s, SYM_ERR_SYNTAX, tcol, "unexpected trailing text after 'help'");
      return true;
    }
    s->io.puts(s->io.user,
               "comandos: eval diff intg lim series simplify expand factor "
               "together apart cancel texp treduce numv eq solve\n"
               "sessao: help version format linear|2d width N height N clear "
               "quit exit\n"
               "atalhos: expressao = eval(...); lhs == rhs = eq(lhs,rhs)\n"
               "nao suportado: atribuicao := , funcao abstrata, matrizes\n");
    return true;
  }
  if (cmd_prefix(line, "version", &hit)) {
    tcol = (unsigned)(hit.tail - line);
    if (*hit.tail != '\0') {
      emit_err(s, SYM_ERR_SYNTAX, tcol, "unexpected trailing text");
      return true;
    }
    s->io.puts(s->io.user, "sm-ui 0.1 (C99 core; engine via interface)\n");
    return true;
  }
  if (cmd_prefix(line, "clear", &hit)) {
    tcol = (unsigned)(hit.tail - line);
    if (*hit.tail != '\0') {
      emit_err(s, SYM_ERR_SYNTAX, tcol, "unexpected trailing text");
      return true;
    }
    s->io.puts(s->io.user, "\f");
    return true;
  }
  if (cmd_prefix(line, "quit", &hit) || cmd_prefix(line, "exit", &hit)) {
    tcol = (unsigned)(hit.tail - line);
    if (*hit.tail != '\0') {
      emit_err(s, SYM_ERR_SYNTAX, tcol, "unexpected trailing text");
      return true;
    }
    s->quit_requested = true;
    return true;
  }
  if (cmd_prefix(line, "format", &hit)) {
    tcol = (unsigned)(hit.tail - line);
    if (sm_streq(hit.tail, "linear")) {
      s->ropts.mode = SYM_FMT_LINEAR;
    } else if (sm_streq(hit.tail, "2d")) {
      s->ropts.mode = SYM_FMT_2D;
    } else {
      emit_err(s, SYM_ERR_SYNTAX, tcol, "format expects 'linear' or '2d'");
    }
    return true;
  }
  if (cmd_prefix(line, "width", &hit)) {
    tcol = (unsigned)(hit.tail - line);
    if (!parse_uint_arg(hit.tail, (long)SYM_UI_GRID_MAX_W, &v)) {
      emit_err(s, SYM_ERR_SYNTAX, tcol, "width expects integer 1..max");
      return true;
    }
    s->ropts.width = (sm_u16)v;
    return true;
  }
  if (cmd_prefix(line, "height", &hit)) {
    tcol = (unsigned)(hit.tail - line);
    if (!parse_uint_arg(hit.tail, (long)SYM_UI_GRID_MAX_H, &v)) {
      emit_err(s, SYM_ERR_SYNTAX, tcol, "height expects integer 1..max");
      return true;
    }
    s->ropts.height = (sm_u16)v;
    return true;
  }
  return false;
}

int sm_scan_delims(const char* line, char* ch, unsigned* col) {
  int depth = 0;
  char first_ch = '\0';
  unsigned first_col = 0;
  bool first_set = false;
  unsigned i = 0;
  while (line[i] != '\0') {
    char c = line[i];
    if (c == '(' || c == '[') {
      if (depth == 0) {
        /* transicao 0->1: este eh o abrir do grupo atualmente pendente */
        first_ch = c;
        first_col = i;
        first_set = true;
      }
      depth++;
    } else if (c == ')' || c == ']') {
      if (depth == 0) {
        return -1; /* fechante sobrando: nao eh continuacao */
      }
      depth--;
      if (depth == 0) {
        first_set = false; /* grupo fechado: proximo 0->1 reescolhe */
      }
    }
    i++;
  }
  if (ch != NULL) {
    *ch = first_ch;
  }
  if (col != NULL) {
    *col = first_set ? first_col : 0u;
  }
  return depth; /* 0 = balanceado; >0 = abertos sem fechador */
}

void sm_session_eof(sm_session* s) {
  if (s->in_cont && s->acc_len > 0u) {
    char msg[96];
    sm_buf b;
    sm_buf_init(&b, msg, sizeof(msg));
    sm_buf_puts(&b, "end of input with '");
    sm_buf_ch(&b, s->acc_open_ch);
    sm_buf_puts(&b, "' still open (input line ");
    sm_buf_int(&b, (long)s->acc_line_no);
    sm_buf_puts(&b, ", column ");
    sm_buf_int(&b, (long)(s->acc_open_col + 1u));
    sm_buf_ch(&b, ')');
    msg[b.len < sizeof(msg) ? b.len : sizeof(msg) - 1u] = '\0';
    emit_err(s, SYM_ERR_DELIM, s->acc_open_col, msg);
  }
  s->in_cont = false;
  s->acc_len = 0;
  s->acc[0] = '\0';
}

sm_status sm_session_run_line(sm_session* s, const char* line) {
  const char* p;
  unsigned len;
  unsigned name_end;
  if (s == NULL || line == NULL) {
    return SYM_OP_ABORTED;
  }
  p = skip_ws(line);
  len = (unsigned)sm_strlen(p);
  if (len == 0) {
    return SYM_OP_OK;
  }
  if (run_session_cmd(s, p)) {
    s->cmd_count++;
    return SYM_OP_OK;
  }
  if (!ident_start(p[0])) {
    return run_bare(s, p);
  }
  name_end = 1;
  while (name_end < len && ident_cont(p[name_end])) {
    name_end++;
  }
  {
    const cmd_entry* ce = find_command(p, name_end);
    const char* after = skip_ws(p + name_end);
    if (after[0] == '(' && ce != NULL) {
      const char* closer = NULL;
      long depth = 0;
      const char* q = after;
      unsigned open_col = (unsigned)(after - p);
      while (*q != '\0') {
        if (*q == '(' || *q == '[') {
          depth++;
        } else if (*q == ')' || *q == ']') {
          depth--;
          if (depth == 0) {
            closer = q;
            break;
          }
          if (depth < 0) {
            emit_err(s, SYM_ERR_DELIM, (unsigned)(q - p),
                     "unbalanced closer");
            return SYM_OP_ABORTED;
          }
        }
        q++;
      }
      if (closer == NULL) {
        char msg[64];
        sm_buf b;
        sm_buf_init(&b, msg, sizeof(msg));
        sm_buf_puts(&b, "missing closing ')' (opened at column ");
        sm_buf_int(&b, (long)(open_col + 1u));
        sm_buf_ch(&b, ')');
        msg[b.len < sizeof(msg) ? b.len : sizeof(msg) - 1u] = '\0';
        emit_err(s, SYM_ERR_DELIM, open_col, msg);
        return SYM_OP_ABORTED;
      }
      if (skip_ws(closer + 1)[0] != '\0') {
        emit_err(s, SYM_ERR_SYNTAX, (unsigned)(closer + 1 - p),
                 "trailing input after call");
        return SYM_OP_ABORTED;
      }
      return run_call(s, ce, p, open_col, closer);
    }
    if (ce != NULL) {
      emit_err(s, SYM_ERR_ARITY, 0,
               "command used without parentheses (needs arguments)");
      return SYM_OP_ABORTED;
    }
  }
  return run_bare(s, p);
}

void sm_session_init(sm_session* s, const sm_engine* engine, sm_io io) {
  s->engine = engine;
  s->io = io;
  s->pctx.n_nodes = 0;
  s->pctx.n_kids = 0;
  s->pctx.n_toks = 0;
  s->pctx.depth = 0;
  s->pctx.err.cat = SYM_ERR_NONE;
  s->pctx.err.col = 0;
  s->pctx.err.open_col = 0;
  s->pctx.err.open_char = '\0';
  s->pctx.err.msg[0] = '\0';
  sm_edit_init(&s->edit);
  sm_render_opts_init(&s->ropts);
  s->prompt[0] = '\0';
  s->show_conditions = true;
  s->quit_requested = false;
  s->cmd_count = 0;
  s->acc_len = 0;
  s->acc[0] = '\0';
  s->in_cont = false;
  s->acc_open_ch = '\0';
  s->acc_open_col = 0;
  s->acc_line_no = 0;
}

/* ---- REPL: alimenta o editor de linha com bytes arbitrarios ---- */

typedef struct {
  sm_session* s;
  char chunk[128];
  size_t n;
} repl_echo;

static void repl_putc(void* user, int c) {
  repl_echo* re = (repl_echo*)user;
  if (c == '\n') {
    re->chunk[re->n] = '\0';
    re->s->io.puts(re->s->io.user, re->chunk);
    re->n = 0;
    return;
  }
  if (re->n + 1u >= sizeof(re->chunk)) {
    re->chunk[re->n] = '\0';
    re->s->io.puts(re->s->io.user, re->chunk);
    re->n = 0;
  }
  re->chunk[re->n++] = (char)c;
}

/* Uma linha completa do editor passa por aqui: decide entre execucao imediata
 * e acumulacao-multilinha (politica vive APENAS na camada REPL). */
static void handle_input_line(sm_session* s, const char* line) {
  char ch = '\0';
  unsigned col = 0;
  int bal;
  unsigned line_len;
  if (!s->in_cont) {
    bal = sm_scan_delims(line, &ch, &col);
    if (bal <= 0) {
      sm_session_run_line(s, line); /* linha completa (ou erro estrito conhecido) */
      return;
    }
    line_len = (unsigned)sm_strlen(line);
    if (line_len > SYM_UI_CONT_MAX_LEN) {
      emit_err(s, SYM_ERR_SIZE, 0, "line too long to accumulate for continuation");
      return;
    }
    sm_cpy(s->acc, sizeof(s->acc), line);
    s->acc_len = (sm_u16)sm_strlen(s->acc);
    s->in_cont = true;
    s->acc_open_ch = ch;
    s->acc_open_col = col;
    s->acc_line_no = 1;
    s->io.puts(s->io.user, SYM_UI_CONT_PROMPT);
    return;
  }
  /* Em continuacao: junta com espaco e reverifica o balanceamento total.
   * Linha vazia (ex.: par \r\n do terminal) nao adiciona separador nem conta. */
  if (line[0] == '\0') {
    s->io.puts(s->io.user, SYM_UI_CONT_PROMPT);
    return;
  }
  s->acc_line_no++;
  line_len = (unsigned)sm_strlen(line);
  if ((unsigned)s->acc_len + 1u + line_len > SYM_UI_CONT_MAX_LEN) {
    emit_err(s, SYM_ERR_SIZE, 0,
             "continuation exceeded the maximum accumulated length");
    s->in_cont = false;
    s->acc_len = 0;
    s->acc[0] = '\0';
    return;
  }
  s->acc[s->acc_len] = ' ';
  sm_cpy(s->acc + s->acc_len + 1u, sizeof(s->acc) - (size_t)s->acc_len - 1u, line);
  s->acc_len = (sm_u16)sm_strlen(s->acc);
  bal = sm_scan_delims(s->acc, &ch, &col);
  if (bal > 0) {
    s->io.puts(s->io.user, SYM_UI_CONT_PROMPT);
    return;
  }
  /* bal == 0 (balanceado) ou -1 (fechante sobrando): executa e o parser erra
   * estrito com coluna; a acumulacao termina de qualquer forma. */
  sm_session_run_line(s, s->acc);
  s->in_cont = false;
  s->acc_len = 0;
  s->acc[0] = '\0';
}

void sm_session_repl(sm_session* s, const unsigned char* input, size_t input_len) {
  repl_echo re;
  size_t i;
  char line[SYM_UI_MAX_LINE];
  sm_echo echo;
  re.s = s;
  re.n = 0;
  echo.user = &re;
  echo.putc = repl_putc;
  sm_edit_reset(&s->edit);
  for (i = 0; i < input_len; i++) {
    if (sm_edit_feed(&s->edit, &echo, input[i], line, sizeof(line))) {
      handle_input_line(s, line);
      if (s->quit_requested) {
        return;
      }
    }
  }
}
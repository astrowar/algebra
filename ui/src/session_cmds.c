/* session_cmds.c - comandos de sessao e assume/plot (extraido de session.c na
 * Fase 2 do refactor do REPL). Conteudo: assume, run_plot, run_session_cmd.
 * Reentrante: todo estado vive em sm_session; sem stdio. */
#include "sym/session.h"
#include "sym/plot.h"    /* janela + grade ASCII do plot */
#include "sym/util.h"
#include "session_internal.h"

#include <math.h>        /* NAN como marcador de ausencia da amostra (run_plot) */

static void emit_assumptions(sm_session* s) {
  /* Uma gravacao por linha em vez de tres puts por item: o hospede escreve menos, e a captura de
   * testes (que conta blocos) continua cabendo sem inflar limites artificiais. */
  sm_u16 i;
  char buf[SYM_UI_ASSUME_TERM_LEN + 8u];
  if (s->n_assume == 0u) {
    s->io.puts(s->io.user, "hipoteses: nenhuma declarada\n");
    return;
  }
  s->io.puts(s->io.user, "hipoteses:\n");
  for (i = 0; i < s->n_assume; i++) {
    size_t w = 0;
    buf[w++] = ' ';
    buf[w++] = ' ';
    {
      size_t k = 0;
      while (s->assume_preds[i][k] != '\0' && w + 1u < sizeof(buf)) {
        buf[w++] = s->assume_preds[i][k++];
      }
    }
    buf[w++] = '\n';
    buf[w] = '\0';
    s->io.puts(s->io.user, buf);
  }
}

/* Monta o slot de argv que leva as hipoteses ao motor ("a>0;b!=0"). Retorna falso se nao couber —
 * o chamador recusa por NOME em vez de mandar spec truncada. */
/* Serializa as hipóteses declaradas para o slot extra de argv: 'nomeOPtermo;nomeOPtermo'.
 *
 * [ASSUME-SPEC] Medido antes desta correção: com duas hipóteses a saída era "a >0b ;!=0" — o loop
 * copiava o nome até o primeiro espaço e LI o operador direto nesse espaço (sem pulá-lo), gravando um
 * espaço como operador e misplaced o separador. Resultado na tela: recusa 'entrada invalida' sem
 * relação com o que o usuário digitou. Agora cada item é tokenizado independentemente (nome, operador,
 * lado direito), com separador ANTES do nome e verificação de capacidade item a item. */
static bool spec_put(char* out, size_t* w, size_t cap, const char* text) {
  while (*text != '\0') {
    if (*w + 1u >= cap) {
      return false;
    }
    out[(*w)++] = *text++;
  }
  return true;
}

static bool spec_token(const char** p, char* buf, size_t cap) {
  size_t n = 0;
  while (**p == ' ' || **p == '\t') {
    (*p)++;
  }
  while (**p != '\0' && **p != ' ' && **p != '\t') {
    if (n + 1u >= cap) {
      return false;
    }
    buf[n++] = *(*p);
    (*p)++;
  }
  buf[n] = '\0';
  return n > 0u;
}

bool build_assume_spec(const sm_session* s, char* out, size_t cap) {
  size_t w = 0;
  unsigned i;
  if (s->n_assume == 0u) {
    return false;
  }
  out[0] = '\0';
  for (i = 0; i < s->n_assume; i++) {
    const char* p = s->assume_preds[i];
    char name[SYM_UI_ASSUME_TERM_LEN];
    char op[3];
    char rhs[SYM_UI_ASSUME_TERM_LEN];
    if (i > 0u && !spec_put(out, &w, cap, ";")) {
      return false;
    }
    if (!spec_token(&p, name, sizeof(name))) {
      return false;
    }
    if (!spec_put(out, &w, cap, name)) {
      return false;
    }
    if (!spec_token(&p, op, sizeof(op))) {
      return false;
    }
    if (!spec_put(out, &w, cap, op)) {
      return false;
    }
    if (!spec_token(&p, rhs, sizeof(rhs))) {
      return false;
    }
    if (!spec_put(out, &w, cap, rhs)) {
      return false;
    }
  }
  out[w] = '\0';
  return true;
}

/* Processa 'assume ...'. Retorna true quando o comando foi reconhecido (sucesso ou erro nomeado).
 *
 * [ASSUME-TOKEN] O operador eh LOCALIZADO por busca, nao exigido separado por espaco: 'a>0', 'a > 0',
 * 'a> 0' e 'a !=0' sao a mesma declaracao. A versao anterior lia o nome ate o primeiro espaco e por isso
 * recusava 'a> 0' com erro de sintaxe — rigidez que nao protege nada e so irrita (medido na tela do
 * dono). O que continua rigoroso é o RESTO: nome tem de ser simbolo valido, lado direito numero ou
 * simbolo, sem aritmetica nem texto sobrando. */
static bool assume_name_ok(const char* t, unsigned len) {
  unsigned i;
  if (len == 0) {
    return false;
  }
  if (!((t[0] >= 'a' && t[0] <= 'z') || (t[0] >= 'A' && t[0] <= 'Z') || t[0] == '_')) {
    return false;
  }
  for (i = 1; i < len; i++) {
    char c = t[i];
    if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_')) {
      return false;
    }
  }
  return true;
}

/* Estágios: (1) vazio -> lista hipóteses; (2) 'clear' -> limpa;
 * (3) localiza o operador (> < >= <= !=); (4) parse LHS/RHS com validação;
 * (5) registra a hipótese na sessão. */
static bool run_assume(sm_session* s, const char* rest, unsigned col) {
  const char* p = skip_ws(rest);
  size_t total = 0;
  size_t i;
  char sym[SYM_UI_ASSUME_TERM_LEN];
  unsigned slen = 0;
  char op[3];
  unsigned olen = 0;
  char rhs[SYM_UI_ASSUME_TERM_LEN];
  unsigned rlen = 0;
  if (*p == '\0') {
    emit_assumptions(s);
    return true;
  }
  while (p[total] != '\0') {
    total++;
  }
  if (total == 5 && p[0] == 'c' && p[1] == 'l' && p[2] == 'e' && p[3] == 'a' && p[4] == 'r') {
    s->n_assume = 0;
    s->io.puts(s->io.user, "hipoteses limpas\n");
    emit_assumptions(s);
    return true;
  }
  /* localiza o operador em qualquer posicao (com ou sem espaco ao redor) */
  {
    size_t k = 0;
    size_t found = (size_t)-1;
    for (; k < total; k++) {
      if (p[k] == '>' || p[k] == '<') {
        found = k;
        break;
      }
      if (p[k] == '!' && k + 1 < total && p[k + 1] == '=') {
        found = k;
        break;
      }
    }
    if (found == (size_t)-1) {
      /* [ASSUME-EQ] '=' nao é vocabulário de hipótese, mas o usuário que digita 'assume a=1' não está
       * errado sobre a INTENÇÃO: ele quer fixar o valor. Isso ja existe na sessao como binding — medido:
       * 'a=9' + intg(1/(x*x+a),x) publica 1/3*arctan(1/3*x)+C. Repetir a lista de operadores ali só
       * faria o usuário procurar de novo; a recusa passa a apontar a forma correta. */
      size_t eq = (size_t)-1;
      for (size_t j = 0; j < total; j++) {
        if (p[j] == '=' && (j == 0 || p[j - 1] != '!')) {
          eq = j;
          break;
        }
      }
      if (eq != (size_t)-1) {
        emit_err(s, SYM_ERR_SYNTAX, col,
                 "'=' fixes a value: use 'a = 1' (binding); assume declares relations only");
        return true;
      }
      emit_err(s, SYM_ERR_SYNTAX, col,
               "assume expects 'nome > 0', 'nome < termo' ou 'nome != 0' (use 'assume clear')");
      return true;
    }
    /* lado esquerdo: tudo antes do operador, sem espacos nas pontas */
    {
      size_t a = 0;
      size_t b = found;
      while (a < b && (p[a] == ' ' || p[a] == '	')) {
        a++;
      }
      while (b > a && (p[b - 1] == ' ' || p[b - 1] == '	')) {
        b--;
      }
      if (b - a + 1 > sizeof(sym)) {
        emit_err(s, SYM_ERR_SIZE, col, "assumption name too long");
        return true;
      }
      for (i = a; i < b; i++) {
        sym[slen++] = p[i];
      }
    }
    if (!assume_name_ok(sym, slen)) {
      emit_err(s, SYM_ERR_SYNTAX, col,
               "left side must be a name (letter or '_' first, then letters/digits/'_')");
      return true;
    }
    if (p[found] == '!' && found + 1 < total && p[found + 1] == '=') {
      op[0] = '!';
      op[1] = '=';
      olen = 2;
      i = found + 2;
    } else {
      op[0] = p[found];
      olen = 1;
      i = found + 1;
    }
    /* lado direito: um unico token, sem espacos internos */
    while (i < total && (p[i] == ' ' || p[i] == '	')) {
      i++;
    }
    {
      size_t j = i;
      while (j < total && p[j] != ' ' && p[j] != '	') {
        j++;
      }
      if (j - i + 1 > sizeof(rhs)) {
        emit_err(s, SYM_ERR_SIZE, col, "assumption right-hand side too long");
        return true;
      }
      for (; i < j; i++) {
        rhs[rlen++] = p[i];
      }
    }
    while (i < total && (p[i] == ' ' || p[i] == '	')) {
      i++;
    }
    if (i != total) {
      emit_err(s, SYM_ERR_SYNTAX, col, "unexpected trailing text after the assumption");
      return true;
    }
  }
  if (rlen == 0) {
    emit_err(s, SYM_ERR_SYNTAX, col, "empty right-hand side of the assumption");
    return true;
  }
  {
    bool numeric = true;
    unsigned k;
    for (k = 0; k < rlen; k++) {
      bool ok = (rhs[k] >= '0' && rhs[k] <= '9') || rhs[k] == '.' ||
                (k == 0 && (rhs[k] == '-' || rhs[k] == '+'));
      if (!ok) {
        numeric = false;
        break;
      }
    }
    if (!numeric && !((rhs[0] >= 'a' && rhs[0] <= 'z') || (rhs[0] >= 'A' && rhs[0] <= 'Z') ||
                      rhs[0] == '_')) {
      emit_err(s, SYM_ERR_SYNTAX, col,
               "right-hand side must be a number or a name (arithmetic is not part of this slice)");
      return true;
    }
  }
  if (s->n_assume >= SYM_UI_MAX_ASSUMPTIONS) {
    emit_err(s, SYM_ERR_SIZE, col, "assumption capacity exceeded");
    return true;
  }
  /* Cada lado sozinho cabe (len+1 > TERM_LEN acima), mas a forma guardada
   * "nome op rhs" precisa caber INTEIRA em assume_preds[i] (TERM_LEN incl.
   * NUL): sem esta guarda, nome+rhs longos estouravam o buffer local term
   * e sm_cpy truncava silenciosamente a hipótese (medido sob ASan/UBSan). */
  if (slen + 1u + olen + 1u + rlen + 1u > sizeof(s->assume_preds[0])) {
    emit_err(s, SYM_ERR_SIZE, col, "assumption too long");
    return true;
  }
  {
    char term[SYM_UI_ASSUME_TERM_LEN];
    size_t w = 0;
    for (i = 0; i < slen; i++) {
      term[w++] = sym[i];
    }
    term[w++] = ' ';
    for (i = 0; i < olen; i++) {
      term[w++] = op[i];
    }
    term[w++] = ' ';
    for (i = 0; i < rlen; i++) {
      term[w++] = rhs[i];
    }
    term[w] = '\0';
    sm_cpy(s->assume_preds[s->n_assume], sizeof(s->assume_preds[0]), term);
    s->n_assume++;
  }
  emit_assumptions(s);
  return true;
}

/* Executa um comando estilo funcao ja identificado. */
/* [CALL-PREFLIGHT] Os argumentos de uma chamada sao EXPRESSOES e a sessao ja tem o parser do nucleo
 * em mao (a mesma gramatica que o adaptador usa — fonte unica). Antes disto, um argumento mal formado
 * ou com nome fora do catalogo escapava como recusa GENERICA do motor: medido na tela do dono,
 * 'solve(1/ln(2*x+1)==0,x)' respondia "entrada invalida" sem dizer que 'ln' nao existe — quando a
 * gramática ja sabe disso e tem sugestao por distancia de edicao. A pre-verificacao entrega ao usuario
 * o diagnostico que o proprio parser produz (categoria + coluna + sugestao) em vez de achatá-lo.
 * Custo medido: uma passada de parsing por argumento; ganho: nenhuma recusa silenciosa sobre sintaxe. */
/* [DSOLVE/PREFLIGHT] Um argumento que é UM IDENTIFICADOR isolado não é expressão: é referência de
 * nome (variável da sessão ou CLASSE de dsolve — 'dsolve(linear, ...)' passa 'linear', que não está
 * no catálogo de funções). Medido: exigir gramática de expressão aqui fazia toda chamada de dsolve
 * morrer com 'nome-desconhecido' na coluna 1. Identificador puro segue direto ao motor, que é quem
 * decide o que um nome significa; texto com operador continua passando pela gramática. */

sm_status run_plot(sm_session* s, const char* line, unsigned open_paren,
                          const char* closer) {
  char* argv[4];
  unsigned argc = 0;
  double xmin = 0.0;
  double xmax = 0.0;
  double ys[240u]; /* teto local declarado no renderizador (SM_PLOT_MAX_COLS) */
  char grid[8400u]; /* header+grade(240x64)+rodape cobertos pelo scratch do renderizador */
  sm_plot_opts opts;
  unsigned cols;
  unsigned i;
  unsigned inner_len = (unsigned)(closer - (line + open_paren) - 1u);
  if (!split_args(s, line + open_paren + 1u, inner_len, argv, &argc, open_paren)) {
    return SYM_OP_ABORTED; /* erro ja impresso por split_args */
  }
  if (argc != 2u) {
    emit_err(s, SYM_ERR_ARITY, open_paren, "plot takes (expr, a..b)");
    return SYM_OP_ABORTED;
  }
  if (!sm_plot_parse_window(argv[1], &xmin, &xmax)) {
    emit_err(s, SYM_ERR_SYNTAX, open_paren,
             "invalid plot window: expected a..b with a < b");
    return SYM_OP_ABORTED;
  }
  cols = s->ropts.width;
  if (cols < 16u) {
    cols = 16u;
  }
  if (cols > 240u) {
    cols = 240u;
  }
  opts.xmin = xmin;
  opts.xmax = xmax;
  opts.cols = (sm_u16)cols;
  opts.rows = (sm_u16)SYM_PLOT_ROWS_DEFAULT;
  for (i = 0; i < cols; i++) {
    char xtext[48];
    sm_result res;
    sm_status st;
    const char* samp_argv[3];
    double xi;
    double v = 0.0;
    xi = (cols > 1u)
             ? xmin + (xmax - xmin) * (double)i / (double)(cols - 1u)
             : xmin;
    sm_fmt_double(xtext, sizeof(xtext), xi, 9u);
    samp_argv[0] = argv[0];
    samp_argv[1] = "x";
    samp_argv[2] = xtext;
    { /* zerado à mão: esta camada nao inclui <string.h> (decisao de portabilidade) */
      char* zero_at = (char*)&res;
      size_t z;
      for (z = 0; z < sizeof(res); z++) {
        zero_at[z] = '\0';
      }
    }
    st = s->engine->invoke(s->engine->user, SYM_OP_SAMPLE, samp_argv, 3, &res);
    if (st == SYM_OP_OK) {
      if (!sm_plot_parse_decimal(res.text, &v)) {
        emit_err(s, SYM_ERR_SIZE, open_paren,
                 "sample result is not a decimal number (motor contract violated)");
        return SYM_OP_ABORTED;
      }
      ys[i] = v;
    } else if (st == SYM_OP_INVALID_ARG &&
               (sm_streq(res.qualifier, "sample_not_finite") ||
                sm_streq(res.qualifier, "division_by_zero"))) {
      /* AUSENCIA de ponto no dominio: celula nominal '?', NUNCA linha ligada sobre buraco */
      ys[i] = NAN;
    } else {
      emit_result(s, st, &res); /* recusa estrutural: aborta o plot com causa tipada */
      return st;
    }
  }
  {
    size_t n = sm_plot_render(ys, &opts, grid, sizeof(grid));
    if (n == (size_t)-1) {
      emit_err(s, SYM_ERR_SIZE, open_paren, "plot grid exceeds drawing budget");
      return SYM_OP_ABORTED;
    }
    s->io.puts(s->io.user, grid);
  }
  s->cmd_count++;
  return SYM_OP_OK;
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

void sm_banner(char* buf, size_t cap) {
  sm_buf b;
  sm_buf_init(&b, buf, cap);
  sm_buf_puts(&b, "sm-ui 0.1");
  if (SMU_REV[0] != '\0') {
    sm_buf_puts(&b, " (rev ");
    sm_buf_puts(&b, SMU_REV);
    sm_buf_ch(&b, ')');
  }
  sm_buf_puts(&b, " | nucleo C99 puro | catalogo confirmado: ");
  sm_buf_int(&b, (long)sm_catalog_fn_count());
  sm_buf_puts(&b, " funcs, ");
  sm_buf_int(&b, (long)sm_catalog_const_count());
  sm_buf_puts(&b, " consts | digite ':help'");
  if (b.ovf || b.len + 1u > cap) {
    if (cap > 0u) {
      buf[0] = '\0'; /* overflow => apresentacao vazia, nunca lixo/truncamento */
    }
    return;
  }
  buf[b.len] = '\0';
}

/* Despacho de comandos de sessão. Estágios: (1) prefixo ':' (formas
 * style-Python; desconhecido com ':' -> recusa nomeada); (2) cadeia de
 * cmd_prefix na ordem help/banner/version/hist/vars/clear/quit/assume/
 * verbose/format/precision/width/height; (3) sem match -> false (a linha
 * segue para a gramática de expressões). */
bool run_session_cmd(sm_session* s, const char* line) {
  cmd_hit hit;
  long v = 0;
  unsigned tcol;
  bool was_colon = false;
  /* CLI-complete 5: formas style-Python ':cmd' equivalem as sem dois-pontos.
   * Comando desconhecido com ':' recebe recusa NOMEADA (nao escorrega para a
   * gramatica de expressoes, onde ':' nao existe). */
  if (line[0] == ':') {
    const char* q = skip_ws(line + 1);
    if (*q == '\0') {
      emit_err(s, SYM_ERR_SYNTAX, 0, "':' expects a session command (try :help)");
      return true;
    }
    line = q;
    was_colon = true;
  }
  if (cmd_prefix(line, "help", &hit)) {
    tcol = (unsigned)(hit.tail - line);
    if (*hit.tail != '\0') {
      emit_err(s, SYM_ERR_SYNTAX, tcol, "unexpected trailing text after 'help'");
      return true;
    }
    /* Ajuda por familias: apenas nomes do catalogo CONFIRMADO (parser.c) e os
     * comandos que a sessao de fato despacha. Nada alem do exposto em engine.h. */
    s->io.puts(s->io.user,
               "comandos por familia (catalogo confirmado):\n"
               "  algebraica: simplify expand factor together apart cancel "
               "texp treduce numv\n"
               "  calculo:    diff(f,x[,n]) intg(f,x[,a,b]) lim(f,x,a) "
               "taylor(f,x,x0,n)\n"
               "  equacoes:   eq(l,r) solve(eq,x) solve([eq1,..],[x,y])\n"
               "  listas:     list(a,b,..) map(f,[e1,..]) apply(g,[a1,..])  (docs/list_map_apply.md)\n"
               "  edo:        dsolve(D(y,x,2)+y==0, y)    ou por classe: direct f,n |\n"
               "              linear p,q | constcoef [p0..],q | exact M,N | homog F(v) |\n"
               "              bernoulli P,Q,n   (classe fora do vocabulario: recusa lista)\n"
               "              fix(family, x0, y0[, y'(x0)]) fixa as constantes apos dsolve;\n"
               "              fix(family, x, x0, y0[, y'(x0)]) forma com variavel explicita\n"
               "  avaliacao:  eval(e); linha isolada tambem avalia; \n"
               "lhs == rhs decide equivalencia\n"
               "funcoes: sin cos tan exp log gamma abs arcsin arccos arctan ln sinh cosh tanh "
               "coth sech csch erf floor sign   |   operador: D(f,x[,n]) derivada formal\n"
               "analise: analyze_rational(f,x) assintotas/buracos | recurrence([c..],[a0..][,[c,s]])\n"
               "constantes: pi e i (simbolos; o motor decide valores)\n"
               "sessao: help version format linear|2d|pretty|canonical|standard(=linear) "
               "precision N|off width N height N clear "
               "quit exit vars hist banner\n");
    s->io.puts(s->io.user,
               "formas com dois-pontos: :help :vars :hist :clear :quit ... "
               "equivalem sem ':'\n"
               "atalhos: nome = expr vincula a sessao; '_' = ultimo resultado\n"
               "exemplos: diff(sin(x),x) | intg(1/x,x) | solve(x^2-1==0,x) | "
               "simplify((x+1)^2) | texp(sin(x)) | det([[1,2],[3,4]])\n"
               "nao suportado: := , funcao abstrata f(x):= \n"); /* [UI-FACEMAT/SQRT-ALIAS]: matrizes e sqrt SAÍRAM
                                                                 * desta lista — ambas são superfície desde o lote
                                                                 * gap7/b9 (nested-list retangular + alias Pow) */
    return true;
  }
  if (cmd_prefix(line, "banner", &hit)) {
    tcol = (unsigned)(hit.tail - line);
    if (*hit.tail != '\0') {
      emit_err(s, SYM_ERR_SYNTAX, tcol, "unexpected trailing text");
      return true;
    }
    {
      char line_buf[192];
      sm_banner(line_buf, sizeof(line_buf));
      s->io.puts(s->io.user, line_buf);
      s->io.puts(s->io.user, "\n");
    }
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
  if (cmd_prefix(line, "hist", &hit)) {
    tcol = (unsigned)(hit.tail - line);
    if (*hit.tail != '\0') {
      emit_err(s, SYM_ERR_SYNTAX, tcol, "unexpected trailing text");
      return true;
    }
    /* CLI-complete 4: historico numerado. A numeracao e a posicao ATUAL no
     * ring do editor (1 = mais antiga armazenada); o ring desloca ao estourar
     * SYM_UI_HISTORY_LINES, entao os numeros sao fotografia deste instante. */
    if (s->edit.hist_n == 0u) {
      s->io.puts(s->io.user, "historico vazio\n");
      return true;
    }
    {
      unsigned i;
      for (i = 0; i < s->edit.hist_n; i++) {
        char lno[SYM_UI_MAX_LINE + 8u];
        sm_buf b;
        sm_buf_init(&b, lno, sizeof(lno));
        sm_buf_int(&b, (long)(i + 1u));
        sm_buf_puts(&b, ") ");
        sm_buf_puts(&b, s->edit.hist[i]);
        sm_buf_ch(&b, '\n');
        lno[b.len < sizeof(lno) ? b.len : sizeof(lno) - 1u] = '\0';
        s->io.puts(s->io.user, lno);
      }
    }
    return true;
  }
  if (cmd_prefix(line, "vars", &hit)) {
    tcol = (unsigned)(hit.tail - line);
    if (*hit.tail != '\0') {
      emit_err(s, SYM_ERR_SYNTAX, tcol, "unexpected trailing text");
      return true;
    }
    if (s->n_vars == 0u && !s->have_last) {
      s->io.puts(s->io.user,
                 "sem bindings de sessao (use 'nome = expressao')\n");
      return true;
    }
    s->io.puts(s->io.user, "bindings de sessao:\n");
    {
      int i;
      for (i = 0; i < (int)s->n_vars; i++) {
        char lno[SYM_UI_MAX_NAME + SYM_UI_MAX_TEXT + 8u];
        sm_buf b;
        sm_buf_init(&b, lno, sizeof(lno));
        sm_buf_puts(&b, "  ");
        sm_buf_puts(&b, s->vars[i].name);
        sm_buf_puts(&b, " = ");
        sm_buf_puts(&b, s->vars[i].expr);
        sm_buf_ch(&b, '\n');
        lno[b.len < sizeof(lno) ? b.len : sizeof(lno) - 1u] = '\0';
        s->io.puts(s->io.user, lno);
      }
    }
    if (s->have_last) {
      char lno[SYM_UI_MAX_TEXT + 8u];
      sm_buf b;
      sm_buf_init(&b, lno, sizeof(lno));
      sm_buf_puts(&b, "  _ = ");
      sm_buf_puts(&b, s->last);
      sm_buf_ch(&b, '\n');
      lno[b.len < sizeof(lno) ? b.len : sizeof(lno) - 1u] = '\0';
      s->io.puts(s->io.user, lno);
    }
    return true;
  }
  if (cmd_prefix(line, "clear", &hit)) {
    tcol = (unsigned)(hit.tail - line);
    if (*hit.tail != '\0') {
      emit_err(s, SYM_ERR_SYNTAX, tcol, "unexpected trailing text");
      return true;
    }
    /* CLI-complete 2: clear tambem limpa os bindings de sessao e o slot '_' */
    /* [DECL-FIRST] o registro do motor é varrido junto: após clear, D(nome,...) volta
     * à recusa <function_status_undeclared> (pin 198) — sem entrada fantasma. */
    {
      int ci;
      for (ci = 0; ci < (int)s->n_vars; ci++) {
        if (s->vars[ci].kind == 1u) {
          if (!notify_declare(s, s->vars[ci].name,
                              (unsigned)sm_strlen(s->vars[ci].name), NULL, 0u, true)) {
            return true;
          }
        }
      }
    }
    s->n_vars = 0;
    s->have_last = false;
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
  /* [ASSUME] declaracao de hipoteses (antes da gramatica de expressoes; desde [DESIG-FASE1] a
   * gramática também lê '>' infix — o verbo permanece pela clareza do domínio de hipóteses). */
  if (cmd_prefix(line, "assume", &hit)) {
    tcol = (unsigned)(hit.tail - line);
    return run_assume(s, hit.tail, tcol);
  }
  /* [DESIG-PROVA] Verbo verbose: controla a verbosidade da FRONTEIRA para resultados de avaliação
   * simples (trilha de prova descargada). Semântica dos resultados não muda em nenhum modo. */
  if (cmd_prefix(line, "verbose", &hit)) {
    const char* rest = skip_ws(hit.tail);
    if (*rest == '\0' || sm_streq(rest, "status")) {
      s->io.puts(s->io.user, s->verbose ? "verbose: ligado\n" : "verbose: desligado\n");
    } else if (sm_streq(rest, "on")) {
      s->verbose = true;
      s->io.puts(s->io.user, "verbose ligado: trilhas de prova visiveis em avaliacoes\n");
    } else if (sm_streq(rest, "off")) {
      s->verbose = false;
      s->io.puts(s->io.user, "verbose desligado: saida limpa (padrao)\n");
    } else {
      emit_err(s, SYM_ERR_SYNTAX, (unsigned)(rest - line), "verbose aceita apenas: on | off | status");
      return SYM_OP_ABORTED;
    }
    return true;
  }
  if (cmd_prefix(line, "format", &hit)) {
    tcol = (unsigned)(hit.tail - line);
    if (sm_streq(hit.tail, "linear") || sm_streq(hit.tail, "standard")) {
      /* [SPEC-A3/§5-alt-3] 'standard' é alias EXPLÍCITO um-para-um de 'linear' (o formato
       * estándar determinístico re-parseável); 'pretty' permanece o bonito default — NUNCA
       * muitos-para-um silencioso. Mesma política documentada em ui/docs/grammar.md. */
      s->ropts.mode = SYM_FMT_LINEAR;
    } else if (sm_streq(hit.tail, "2d")) {
      s->ropts.mode = SYM_FMT_2D;
    } else if (sm_streq(hit.tail, "pretty")) {
      /* [PRETTY] publicacao em infix legivel: mul(2,x) -> 2*x, div(1,add(x,1)) -> 1/(x+1). */
      s->ropts.pretty = true;
    } else if (sm_streq(hit.tail, "canonical") || sm_streq(hit.tail, "debug")) {
      /* Volta a sintaxe de chamada do motor (formato de referencia dos pins).
       * [SPEC-A3/A3-b-i] 'debug' é alias APPEND-ONLY um-para-um de 'canonical' (dump fn-style é o
       * recurso de depuração que já funciona; espelho conceitual do FullForm da WL). MESMA branch,
       * zero semântica nova — mesma política do 'standard' (§5-alt-3: nunca muitos-para-um
       * silencioso; dois nomes pro MESMO formato declarado, não behaviours distintos). */
      s->ropts.pretty = false;
    } else {
      emit_err(s, SYM_ERR_SYNTAX, tcol,
               "format expects 'linear', '2d', 'pretty', 'canonical', 'standard' (alias de linear)"
               " or 'debug' (alias de canonical)");
    }
    return true;
  }
  if (cmd_prefix(line, "rat", &hit)) {
    tcol = (unsigned)(hit.tail - line);
    if (sm_streq(hit.tail, "auto")) {
      s->ropts.rat_mode = SM_RAT_AUTO;
      s->io.puts(s->io.user, "rat: auto (decimal exato de <=6 casas so se estritamente mais curto que p/q)\n");
    } else if (sm_streq(hit.tail, "frac")) {
      s->ropts.rat_mode = SM_RAT_FRAC;
      s->io.puts(s->io.user, "rat: frac (fracao solta sempre como p/q)\n");
    } else if (sm_streq(hit.tail, "dec")) {
      s->ropts.rat_mode = SM_RAT_DEC;
      s->io.puts(s->io.user, "rat: dec (decimal exato de <=6 casas mesmo mais longo)\n");
    } else if (sm_streq(hit.tail, "sci")) {
      s->ropts.rat_mode = SM_RAT_SCI;
      s->io.puts(s->io.user, "rat: sci (cientifica quando expoente <= -3 ou >= 6)\n");
    } else {
      emit_err(s, SYM_ERR_SYNTAX, tcol, "rat expects 'auto', 'frac', 'dec' or 'sci'");
    }
    return true;
  }
  /* [SPEC-A4/§5-alt-2] Setting de precisão da sessão: NUNCA mudo. A configuração é confirmada na
   * tela e cada saída numv subsequente rotula a procedência ('fonte:session') — a procedência vira
   * dado visível, preservando auditoria e goldens auto-contidos (§5-alt-2 do autor da spec).
   * Sem <string.h>/<stdio.h> nesta camada (política de portabilidade do núcleo): zero à mão +
   * sm_buf para o eco do inteiro. */
  if (cmd_prefix(line, "precision", &hit)) {
    tcol = (unsigned)(hit.tail - line);
    const char* rest = skip_ws(hit.tail);
    sm_result res;
    {
      char* zero_at = (char*)&res;
      size_t z;
      for (z = 0; z < sizeof(res); z++) {
        zero_at[z] = '\0';
      }
    }
    if (sm_streq(rest, "off")) {
      const char* off_argv[1] = {"off"};
      s->engine->invoke(s->engine->user, SYM_OP_SET_PRECISION, off_argv, 1, &res);
      s->io.puts(s->io.user, "precision: off (volta a precisao de trabalho da maquina)\n");
      return true;
    }
    long v = 0;
    if (!parse_uint_arg(rest, 1000000, &v)) {
      emit_err(s, SYM_ERR_SYNTAX, tcol, "precision expects integer 1..1000000 or 'off'");
      return true;
    }
    char spec[32];
    sm_buf b;
    sm_buf_init(&b, spec, sizeof(spec));
    sm_buf_int(&b, v);
    if (!sm_buf_ok(&b)) {
      emit_err(s, SYM_ERR_SIZE, tcol, "precision digits exceed internal buffer");
      return true;
    }
    spec[b.len] = '\0';  /* sm_buf não termina a string: sem isto, dígitos antigos vazam */
    const char* arg_argv[1] = {spec};
    s->engine->invoke(s->engine->user, SYM_OP_SET_PRECISION, arg_argv, 1, &res);
    s->io.puts(s->io.user, "precision: solicitada=");
    s->io.puts(s->io.user, spec);
    s->io.puts(s->io.user, " (numv sem digitos explicitos passa a usar este valor, rotulado fonte:session)\n");
    return true;
  }
  if (cmd_prefix(line, "tolerance", &hit)) {
    tcol = (unsigned)(hit.tail - line);
    const char* rest = skip_ws(hit.tail);
    sm_result res;
    {
      char* zero_at = (char*)&res;
      size_t z;
      for (z = 0; z < sizeof(res); z++) {
        zero_at[z] = '\0';
      }
    }
    if (sm_streq(rest, "off")) {
      const char* off_argv[1] = {"off"};
      s->engine->invoke(s->engine->user, SYM_OP_SET_TOLERANCE, off_argv, 1, &res);
      s->io.puts(s->io.user, "tolerance: off (banda da maquina: 1e-12 em binary64)\n");
      return true;
    }
    if (rest[0] == '\0') {
      s->io.puts(s->io.user, "tolerance: off (use 'tolerance <eps>' ou 'tolerance off')\n");
      return true;
    }
    const char* arg_argv[1] = {rest};
    if (s->engine->invoke(s->engine->user, SYM_OP_SET_TOLERANCE, arg_argv, 1, &res) != SYM_OP_OK) {
      emit_err(s, SYM_ERR_SYNTAX, tcol, "tolerance expects a positive decimal or 'off'");
      return true;
    }
    s->io.puts(s->io.user, "tolerance: ");
    s->io.puts(s->io.user, rest);
    s->io.puts(s->io.user, " (decisao aproximada dentro desta tolerancia; provas exatas prevalecem)\n");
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
  if (was_colon) {
    /* ':alguma-coisa' que nao casa: recusa nomeada em vez de cair na
     * gramatica de expressoes (onde ':' nem existe). */
    char msg[80];
    sm_buf b;
    const char* q = line;
    unsigned n = 0;
    sm_buf_init(&b, msg, sizeof(msg));
    sm_buf_puts(&b, "unknown session command '");
    while (q[n] != '\0' && q[n] != ' ' && q[n] != '\t') {
      sm_buf_ch(&b, q[n]);
      n++;
    }
    sm_buf_puts(&b, "' (try :help)");
    msg[b.len < sizeof(msg) ? b.len : sizeof(msg) - 1u] = '\0';
    emit_err(s, SYM_ERR_SYNTAX, 0, msg);
    return true;
  }
  return false;
}


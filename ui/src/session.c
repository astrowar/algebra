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
#include "sym/render.h"
#include "sym/plot.h"    /* [SPRINT-1/F3 PLOT-FACE] janela + grade ASCII do plot */
#include "sym/util.h"

#include <math.h>        /* [SPRINT-1/F3] NAN como marcador de ausencia da amostra (nao e I/O) */

/* [DESIG-PROVA] Protótipo adiantado: o gate da trilha é usado antes da definição local. */
static void gate_eval_presentation(sm_session* s, sm_result* res);

/* Revision de compilacao (preenchida pelo build do adaptador via git; sem git
 * o macro some e o banner omite a rev — ausencia nomeada, nunca inventada). */
#ifndef SMU_REV
#define SMU_REV ""
#endif

/* Adiantamento: o slot '_' e preenchido por run_call/run_bare, definidos antes
 * do bloco de bindings (CLI-complete 2+3). */
static void set_last_result(sm_session* s, const char* eff);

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
  /* [ASSUME] max 5: 4 argumentos canonicos + 1 slot opcional de hipoteses.
   * O ADAPTADOR continua sendo quem recusa forma invalida (argc 3 virou spec, nao limite
   * unico): alargar aqui apenas deixa a sessao entregar o slot ao motor. */
  CMD("intg", SYM_OP_INTEGRATE, 2, 5),
  /* [DESIG-REPL/b2-audit] argc 3..4: o slot opcional leva a DIREÇÃO lateral (-1 esquerda,
   * 0 bilateral explícito, +1 direita; convenção Wolfram registrada em limit.hpp).
   * A sessao so transporta; quem valida/decide e o adaptador (lib pronta: Direction{}). */
  CMD("lim", SYM_OP_LIMIT, 3, 4),
  CMD("series", SYM_OP_SERIES, 4, 4),
  CMD("simplify", SYM_OP_SIMPLIFY, 1, 1),
  CMD("expand", SYM_OP_EXPAND, 1, 1),
  CMD("factor", SYM_OP_FACTOR, 1, 1),
  CMD("together", SYM_OP_TOGETHER, 1, 1),
  CMD("apart", SYM_OP_APART, 1, 2),
  CMD("cancel", SYM_OP_CANCEL, 1, 1),
  CMD("texp", SYM_OP_TRIG_EXPAND, 1, 1),
  CMD("treduce", SYM_OP_TRIG_REDUCE, 1, 1),
  /* [DESIG-REPL/b1-audit] argc 1..2: segundo slot OPCIONAL = dígitos solicitados
   * (numv(pi,50)); validação/arredondamento honesto vivem no adaptador (lib pronta). */
  CMD("numv", SYM_OP_NUMERIC, 1, 2),
  /* [SPEC-A4/LN-ALIAS] alias LONGO append-only de numv (repl_evolution_spec sec.5-alt-1): a forma
   * canônica permanece numv; 'numeric' chama a MESMA porta com o MESMO contrato de aridade. */
  CMD("numeric", SYM_OP_NUMERIC, 1, 2),
  CMD("eq", SYM_OP_EQUIVALENT, 2, 2),
  CMD("solve", SYM_OP_SOLVE, 2, 4),
  /* [DSOLVE] classe + dados estruturados; o adaptador valida argc por classe e recusa nomeado. */
  CMD("dsolve", SYM_OP_DEQ, 2, 6),
  /* [MAP/APPLY] combinadores sobre listas; aridade maxima acompanha o teto do parser
   * (SHC-175: 16 itens por lista) — a sessao so transporta, quem decide e o adaptador. */
  CMD("list", SYM_OP_LIST, 1, 16),
  CMD("map", SYM_OP_MAP, 2, 2),
  CMD("apply", SYM_OP_APPLY, 2, 2),
  /* [MISSÃO repl-expand item 2] ilha numérica: a sessao so transporta; aridade/contrato e
   * recusas nomeadas vivem no ADAPTADOR (mesma disciplina de dsolve). */
  CMD("roots", SYM_OP_ROOTS, 2, 2),
  CMD("find_root", SYM_OP_FIND_ROOT, 4, 4),
  CMD("n_sum", SYM_OP_N_SUM, 4, 5),
  CMD("n_product", SYM_OP_N_PRODUCT, 4, 5),
  /* [UIW/G3] aridade 2..9: a forma LEGADA plana exige EXATAMENTE 4 (validada no adaptador);
   * o modo RANGES-LISTA entrega f + até 8 listas (teto de dimensões declarado pela lib).
   * A sessão só transporta; quem valida é o adaptador (mesma disciplina de dsolve). */
  CMD("n_integrate", SYM_OP_N_INTEGRATE, 2, 9),
  CMD("optimize", SYM_OP_OPTIMIZE, 2, 2),
  /* [SOLVAL] at(expr,sol): aplicar expressão em cada solução guardada (solve devolve lista de
   * regras reparseáveis). A sessão só transporta; o adaptador decide (mesma disciplina do resto). */
  CMD("at", SYM_OP_EVAL_AT, 2, 2),
  /* [SPRINT-1/F3 PLOT-FACE] plot(f, a..b): ORQUESTRADE NATIVO da sessao (divide a janela com o
   * parser decimal proprio, coleta amostras via SYM_OP_SAMPLE, desenha com sm_plot_render).
   * A aridade abaixo e documentaria; run_plot valida o par (expr, janela) por conta propria. */
  CMD("plot", SYM_OP_PLOT, 2, 2)
};

#define N_COMMANDS ((int)(sizeof(commands) / sizeof(commands[0])))

/* [REPL-UNIVERSAL] Accessor de varredura da tabela: o guard 'tudo eh expressao' precisa
 * PERCORRER os comandos reais (nao uma copia), senao a regra do dono vira papel moeda.
 * Tabela segue FECHADA: accessor so le. */
unsigned sm_command_count(void) { return (unsigned)N_COMMANDS; }
const char* sm_command_name(unsigned i) {
  return i < (unsigned)N_COMMANDS ? commands[i].name : NULL;
}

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

/* [SEPARADOR ';'] arbitragem do dono: linhas são divididas em instruções de
 * nível zero e cada segmento é processado contra o SEU próprio texto — as colunas
 * reportadas voltam às coordenadas ORIGINAIS da linha via este deslocamento (não
 * zerar contexto). Modelo de processo único; run_core não reentra no wrapper. */
static unsigned g_seg_col_base = 0u;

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
  sm_buf_int(&b, (long)(col0 + g_seg_col_base + 1u));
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

/* [PRETTY] Reescreve EXPRESSOES de um resultado na forma legivel antes da apresentacao.
 *
 * Escopo deliberado: apenas os campos que sao expressoes (text e conditions). Os rotulos de
 * estado ([exato], <closed>, 'condicoes:', ausencia/recusa) saem de sm_render_result e nao
 * passam por aqui — presentation nunca altera o veredicto do motor. Cada linha e tratada
 * separadamente porque ambas as Campos podem carregar multiplas entradas ('\n'-separadas).
 *
 * Nenhuma perda de informacao: quando o leitor nao reconhece a construcao, sm_render_pretty
 * devolve o texto ORIGINAL verbatim; se o resultado nao couber no destino, tambem cai na
 * canonica. So se encurta/legibiliza quando ha como fazer isso com fidelidade. */
static void pretty_line(const char* src, char* dst, size_t cap) {
  size_t n = sm_render_pretty(src, dst, cap);
  if (cap == 0 || n + 1u > cap) {
    size_t i = 0;
    while (i + 1u < cap && src[i] != '\0') {
      dst[i] = src[i];
      i++;
    }
    dst[i] = '\0'; /* canonica truncada por espaco, sem inventar nada */
  }
}

/* Reescreve um bloco de linhas ( cada linha eh uma expressao ). Destino recebe o mesmo numero
 * de linhas; espaco insuficiente cai na canonica verbatim. */
static void pretty_block(const char* src, char* dst, size_t cap) {
  const char* p = src;
  size_t w = 0;
  if (cap == 0) {
    return;
  }
  dst[0] = '\0';
  while (*p != '\0') {
    char line[SYM_UI_MAX_LINE + 64u];
    size_t plen = 0;
    while (p[plen] != '\0' && p[plen] != '\n') {
      plen++;
    }
    {
      size_t cpl = (plen < sizeof(line) - 1u) ? plen : (sizeof(line) - 1u);
      unsigned j;
      for (j = 0; j < cpl; j++) {
        line[j] = p[j];
      }
      line[cpl] = '\0';
      /* [BUG-2/ALIAS] SRC E DST PRECISAM SER BUFFERS DISTINTOS: sm_render_pretty le spans de src
       * DURANTE o segundo passe de escrita em dst — com dst==src, bytes já reescritos encurtados
       * eram relidos como spans (medição da missão: '==(log(y),add(...))' saía 'log(y)lo1/2 ...'
       * com separador CORROMPIDO e ordem de termos oscilante entre execuções — UB de stack).
       * Latente desde antes: o fallback verbatim copiava bytes IDÊNTICOS e mascarava o defeito.
       * A cópia fiel da canônica vive em raw[]; a reescrita legível happens só em line[]. */
      char raw[SYM_UI_MAX_LINE + 64u];
      sm_cpy(raw, sizeof(raw), line);
      pretty_line(raw, line, sizeof(line));
      for (j = 0; line[j] != '\0'; j++) {
        if (w + 2u >= cap) {
          break; /* nao cabe: para e devolve o que ja foi escrito fielmente */
        }
        dst[w++] = line[j];
      }
    }
    p += plen;
    if (*p == '\n') {
      if (w + 2u >= cap) {
        break;
      }
      dst[w++] = '\n';
      p++;
    } else {
      break;
    }
  }
  dst[w] = '\0';
}

static void apply_pretty(sm_session* s, const sm_result* in, sm_result* out) {
  *out = *in;
  if (!s->ropts.pretty) {
    return;
  }
  if (in->text[0] != '\0') {
    char tmp[SYM_UI_MAX_TEXT];
    pretty_block(in->text, tmp, sizeof(tmp));
    sm_cpy(out->text, sizeof(out->text), tmp);
  }
  if (in->conditions[0] != '\0') {
    char tmp[SYM_UI_MAX_TEXT];
    pretty_block(in->conditions, tmp, sizeof(tmp));
    sm_cpy(out->conditions, sizeof(out->conditions), tmp);
  }
}


static void emit_result(sm_session* s, sm_status st, const sm_result* res) {
  char out[4 * SYM_UI_MAX_TEXT + 64];
  sm_result shown;
  apply_pretty(s, res, &shown);
  size_t n = sm_render_result(out, sizeof(out), st, &shown);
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

/* ---- [ASSUME] predicados declarados pelo usuario ------------------------------------------
 * Forma aceita: 'nome OP numero|nome' com OP em {'>', '<', '!='}. Nada de inferencia: so o que foi
 * escrito existe (mesma disciplina das hipoteses da biblioteca). Validacao e textual e proposital —
 * a CAMADA DE TEXTO nao decide matematica; quem interpreta é o motor, que recebe o slot extra. */


/* Imprime as hipoteses ativas. Ausencia e nomeada, nunca silencio: lista vazia diz que esta vazia. */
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

static bool build_assume_spec(const sm_session* s, char* out, size_t cap) {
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
static bool is_bare_identifier(const char* text); /* protótipo adiantado */
/* [SPEC-A4/§5-alt-1] protótipo adiantado: a recusa nomeada de 'N(...)'/'N[...]' é chamada tanto
 * pela pre-verificação de argumentos quanto pela validação da linha avulsa. */
static bool reject_numeric_form(sm_session* s, const char* text, unsigned len,
                                unsigned base_col);

static bool is_bare_identifier(const char* text) {
  unsigned i = 0;
  char c;
  if (text[0] == '\0') return false;
  c = text[0];
  if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_')) return false;
  for (i = 1; text[i] != '\0'; i++) {
    c = text[i];
    if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_')) {
      return false;
    }
  }
  return true;
}

static bool preflight_argument(sm_session* s, const char* text, unsigned col) {
  if (is_bare_identifier(text)) {
    return true;   /* referência de nome: decisão fica com o motor */
  }
  /* [SPEC-A4/§5-alt-1] mesma recusa nomeada da linha avulsa dentro de argumentos de comando. */
  if (reject_numeric_form(s, text, (unsigned)sm_strlen(text), col)) {
    return false;
  }
  /* O contrato de sm_parse reinicia o contexto a cada chamada: nada aqui precisa ser zerado à mão
   * (e esta camada nao inclui <string.h>, por decisão de portabilidade registrada). */
  sm_parse_ctx ctx;
  sm_u16 root = sm_parse(&ctx, text);
  if (root != (sm_u16)-1) {
    return true;
  }
  {
    const char* catname = "sintaxe";
    switch (ctx.err.cat) {
      case SYM_ERR_SYNTAX: break;
      case SYM_ERR_DELIM: catname = "delimitador"; break;
      case SYM_ERR_UNKNOWN_NAME: catname = "nome-desconhecido"; break;
      case SYM_ERR_ARITY: catname = "aridade"; break;
      case SYM_ERR_DEPTH: catname = "profundidade"; break;
      case SYM_ERR_SIZE: catname = "tamanho"; break;
      default: catname = "interna"; break;
    }
    unsigned err_col = ctx.err.col > 0 ? col + ctx.err.col - 1u : col;
    char message[SYM_UI_MAX_TEXT];
    sm_cpy(message, sizeof(message), ctx.err.msg);
    if (ctx.err.cat == SYM_ERR_UNKNOWN_NAME) {
      /* mesma sugestao da linha avulsa: nome proximo do catalogo fechado, ou nada */
      const char* q = ctx.src + (ctx.err.col > 0 ? ctx.err.col - 1u : 0u);
      unsigned end = 0;
      const char* sug;
      while (q[end] != '\0' && ((q[end] >= 'a' && q[end] <= 'z') || (q[end] >= 'A' && q[end] <= 'Z') ||
                                (q[end] >= '0' && q[end] <= '9') || q[end] == '_')) {
        end++;
      }
      sug = (end > 0u) ? suggest_name(q, end) : NULL;
      if (sug != NULL) {
        size_t w = sm_strlen(message);
        if (w + 4u < sizeof(message)) {
          message[w++] = ' ';
          message[w++] = '(';
          size_t k = 0;
          while (sug[k] != '\0' && w + k + 3u < sizeof(message)) {
            message[w + k] = sug[k];
            k++;
          }
          message[w + k++] = ')';
          message[w + k] = '\0';
        }
      }
    }
    emit_err(s, ctx.err.cat, err_col, message);
    (void)catname;
    return false;
  }
}

/* [SPRINT-1/F3 PLOT-FACE] plot(f, a..b) — orchestracao nativa da sessao (ver engine.h no token
 * SYM_OP_PLOT e ui/include/sym/plot.h). O nucleo continua sem stdio: a janela e lida pelo parser
 * decimal proprio de plot.c; cada coluna pergunta ao motor SYM_OP_SAMPLE (recusas tipadas caem
 * em celula '?' quando sao AUSÊNCIA de ponto — sample_not_finite/division_by_zero — e abortam o
 * plot quando sao recusa estrutural). ZERO ROM na lib: tudo aqui e C99 do ui/. */
static sm_status run_plot(sm_session* s, const char* line, unsigned open_paren,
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
  /* [CALL-PREFLIGHT] Sintaxe/nome antes de gastar uma chamada de motor: cada argumento é expressão e
   * o parser desta camada É o do núcleo, logo a resposta já está disponível aqui. Sem isto o usuário
   * recebia "entrada invalida" onde o parser sabia exatamente o que estava errado. */
  {
    unsigned i;
    for (i = 0; i < argc; i++) {
      if (!preflight_argument(s, argv[i], open_paren + 1u)) {
        return SYM_OP_ABORTED;
      }
    }
  }
  /* [ASSUME] Hipoteses viajam como SLOT EXTRA de argv nas portas que ja aceitam Assumptions na
   * biblioteca (integrate/integrate_definite). Contrato por argc, sem tocar a assinatura publica do
   * motor: intg(f,x) + hipoteses -> argc 3; intg(f,x,lo,hi) + hipoteses -> argc 5. Quem interpreta é
   * o adaptador; aqui so se transporte o que o usuario escreveu. Sem hipoteses nada muda no argv. */
  {
    const char* argv_ext[SYM_UI_MAX_ARGS + 1u];
    char spec[SYM_UI_ASSUME_SPEC_LEN];
    unsigned n_argv = argc;
    unsigned i;
    for (i = 0; i < argc && i < SYM_UI_MAX_ARGS; i++) {
      argv_ext[i] = argv[i];
    }
    if (s->n_assume > 0u && ce->op == SYM_OP_INTEGRATE) {
      if (!build_assume_spec(s, spec, sizeof(spec))) {
        emit_err(s, SYM_ERR_SIZE, open_paren, "assumption spec exceeds the transport buffer");
        return SYM_OP_ABORTED;
      }
      argv_ext[n_argv++] = spec;
    }
    st = s->engine->invoke(s->engine->user, ce->op, (const char* const*)argv_ext,
                           (int)n_argv, &res);
  }
  emit_result(s, st, &res);
  s->cmd_count++;
  if (st == SYM_OP_OK && ce->op == SYM_OP_EVAL) {
    /* CLI-complete 3: eval(e) com sucesso preenche o slot '_' */
    set_last_result(s, argv[0]);
  }
  return st;
}

/* Valida uma expressao pelo parser do nucleo antes de entregar ao motor
 * (conservador: erro de sintaxe nunca chega ao motor). */
static bool reserved_name(const char* nm, unsigned len); /* protótipo: definida na seção de bindings */
static bool close_to_catalog(const char* nm, unsigned len); /* [DECL-FIRST] palpite-preservação */
static const sm_binding* find_var(const sm_session* s, const char* nm, unsigned len);

/* [SPEC-A4/§5-alt-1] Recusa NOMEADA orientativa da forma WL 'N(...)'/‘N[...]': a casa NÃO copia o
 * built-in protegido 'N' (colisão com o espaço de nombres simples + política de catálogo FECHADO);
 * a forma canônica é numv (laudo superior: método+erro_acotado). Guidance medível em vez de erro mudo.
 * BINDING declarado de 'N' tem precedência (a sessão manda no próprio vocabulário). Devolve true
 * quando emitiu a recusa (o chamador aborta a linha). */
static bool reject_numeric_form(sm_session* s, const char* text, unsigned len,
                                unsigned base_col) {
  unsigned i;
  for (i = 0; i < len; i++) {
    if (text[i] != 'N') continue;
    if (i > 0u && ident_cont((unsigned char)text[i - 1u])) continue; /* nome maior: não é 'N' */
    unsigned j = i + 1u;
    if (j < len && ident_cont((unsigned char)text[j])) continue;     /* ex.: 'Num(' */
    if (j >= len || (text[j] != '(' && text[j] != '[')) continue;
    if (find_var(s, "N", 1) != NULL) return false;                   /* declarado: a sessão manda */
    emit_err(s, SYM_ERR_UNKNOWN_NAME, base_col + i,
             "use_numv_for_numeric: 'N(...)'/'N[...]' nao eh superficie da casa: use "
             "numv(expr[,digitos]) (ex.: numv(pi,50)); a forma canonica e numv "
             "(repl_evolution_spec sec.5-alt-1)");
    return true;
  }
  return false;
}

static bool validate_expr(sm_session* s, const char* text) {
  unsigned len = (unsigned)sm_strlen(text);
  unsigned i = 0;
  /* [SPEC-A4/§5-alt-1] 'N(...)'/'N[...]' sai NOMEADO aqui antes de qualquer rota: sem esta porta,
   * 'N[pi]' virava produto implícito 'N * list(pi)' (medido) — silêncio matemático onde a spec
   * pediu guidance ('use numv(pi,50)'). */
  if (reject_numeric_form(s, text, len, 0u)) {
    return false;
  }
  /* [DECL-FIRST/recusa-nomeada] aplicação NÃO-declarada com forma identificável
   * (IDENT '(' IDENT ')' — argumento um único identificador, parêntese IMEDIATO ao nome para
   * não sequestrar produto implícito 'f (t)') ganha mensagem ACIONÁVEL apontando o canal de
   * declaração. Demais formas mantêm a mensagem do parser BYTE-A-BYTE (goldens 49/50/133/c31
   * intactos: argumentos numéricos/compostos ficam fora desta forma — medido). Nomes do
   * catálogo/comandos/sessão e '_' seguem seus caminhos próprios (recusas existentes). */
  while (i < len) {
    if (ident_start((unsigned char)text[i]) &&
        (i == 0u || !ident_cont((unsigned char)text[i - 1u]))) {
      unsigned j = i;
      while (j < len && ident_cont((unsigned char)text[j])) j++;
      if (j < len && text[j] == '(') {
        unsigned depth = 1u;
        unsigned q = j + 1u;
        while (q < len && depth > 0u) {
          if (text[q] == '(') depth++;
          else if (text[q] == ')') { depth--; if (depth == 0u) break; }
          q++;
        }
        if (q < len && depth == 0u) {
          unsigned a0 = j + 1u;
          unsigned a1 = q;
          while (a0 < a1 && (text[a0] == ' ' || text[a0] == '\t')) a0++;
          while (a1 > a0 && (text[a1 - 1u] == ' ' || text[a1 - 1u] == '\t')) a1--;
          bool single_ident = a0 < a1 && ident_start((unsigned char)text[a0]);
          if (single_ident) {
            a0++;
            while (a0 < a1 && ident_cont((unsigned char)text[a0])) a0++;
            single_ident = (a0 == a1);
          }
          if (single_ident && !(j - i == 1u && text[i] == '_') &&
              !reserved_name(text + i, j - i) && !close_to_catalog(text + i, j - i)) {
            char msg[160];
            sm_buf b;
            sm_buf_init(&b, msg, sizeof(msg));
            sm_buf_puts(&b, "unknown user function '");
            {
              unsigned t;
              for (t = i; t < j; t++) sm_buf_ch(&b, text[t]);
            }
            sm_buf_puts(&b, "': declare it first with 'NAME = function(v)' "
                           "(or pass dep/var to dsolve: 'dsolve(eq, y, x)')\n");
            msg[b.len < sizeof(msg) ? b.len : sizeof(msg) - 1u] = '\0';
            emit_err(s, SYM_ERR_UNKNOWN_NAME, i, msg);
            return false;
          }
        }
      }
      i = j;
      continue;
    }
    i++;
  }
  sm_u16 root = sm_parse(&s->pctx, text);
  if (root == (sm_u16)-1) {
    emit_parser_err(s);
    return false;
  }
  return true;
}

/* ---- CLI-complete 2+3: bindings de sessao e '_' ------------------------- */

/* Nomes de comandos de sessao aceitos sem parenteses (tabela unica usada por
 * colisao-de-nome, sugestoes e listagem). */
static const char* const session_cmds[] = {
  "help", "version", "format", "width", "height", "clear", "quit", "exit",
  "vars", "hist", "banner", "verbose"
};
#define N_SESSION_CMDS ((int)(sizeof(session_cmds) / sizeof(session_cmds[0])))

static bool span_same(const char* a, unsigned la, const char* b) {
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
static bool reserved_name(const char* nm, unsigned len) {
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
  for (k = 0; k < N_COMMANDS; k++) {
    if (span_same(nm, len, commands[k].name)) {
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

static bool close_to_catalog(const char* nm, unsigned len) {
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

static const sm_binding* find_var(const sm_session* s, const char* nm, unsigned len) {
  int i;
  for (i = 0; i < (int)s->n_vars; i++) {
    if (span_same(nm, len, s->vars[i].name)) {
      return &s->vars[i];
    }
  }
  return NULL;
}

/* Resultado da expansao de bindings numa linha. */
typedef enum { EXP_OK = 0, EXP_UNSET_LAST, EXP_OVERFLOW, EXP_CYCLE,
               /* [DECL-FIRST] aplicacao fora da declaracao: argumento nao é a variável
                * declarada ou forma incloseda — recusa NOMEADA acionável. */
               EXP_BAD_APPL } exp_rc;

/* [DECL-FIRST] Extrai a variável de 'nome = function(var)' do texto-FONTE salvo.
 * Forma aceita: 'function' '(' ws IDENT ws ')' e nada além (aridade monocular estrita;
 * corpo '= expr' fica FORA por ambiguidade com a gramática '=' — follow-up documentado). */
static bool decl_function_var(const char* expr, char* var_out, size_t cap) {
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

/* Contexto de expansao: marca bindings em resolucao para detectar CICLO
 * (p -> q -> p) por recusa NOMEADA em vez de aninhamento infinito ou lixo. */
typedef struct {
  sm_session* s;
  bool busy[SYM_UI_MAX_VARS];
  unsigned depth;
  /* [BIND-DESIGNATOR] variaveis designadas pela chamada corrente (diff(f,x),
   * solve(eq,x), grad(f,[x,y])...): ocorrencias delas nos OUTROS argumentos
   * sao locais, nao bindings de sessao — nao expandem. */
  char shadow[SYM_UI_MAX_ARGS][SYM_UI_MAX_NAME];
  unsigned n_shadow;
} exp_ctx;

/* [BIND-DESIGNATOR] Chamadas cuja posicao de variavel DESIGNA uma variavel
 * (nao um valor): expandir o binding ali destroi a chamada ('x=0' fazia
 * solve(x*x==0,x) virar solve((0)*(0)==0,(0)) e recusar sem causa). O
 * argumento-designador e copiado verbatim; os demais expandem normalmente.
 * mode 1 = segundo argumento; mode 2 = ultimo argumento. */
unsigned sm_designator_mode(const char* name, unsigned len) {
  static const struct { const char* name; int mode; } kTab[] = {
    {"diff", 1}, {"intg", 1}, {"lim", 1}, {"series", 1}, {"taylor", 1},
    {"roots", 1}, {"find_root", 1}, {"n_sum", 1}, {"n_product", 1},
    {"n_integrate", 1}, {"optimize", 1}, {"substitute", 1},
    {"analyze_rational", 1}, {"grad", 1}, {"jac", 1}, {"hess", 1},
    {"divergence", 1}, {"curl", 1}, {"scalar_curl", 1},
    {"classify_critical_point", 1}, {"parity", 1},
    {"classify_continuity_at", 1}, {"D", 1}, {"dsolve", 1}, {"solve", 2},
  };
  unsigned k;
  for (k = 0; k < sizeof(kTab) / sizeof(kTab[0]); k++) {
    if (sm_strlen(kTab[k].name) == len && span_same(name, (unsigned)sm_strlen(kTab[k].name), kTab[k].name)) {
      return kTab[k].mode;
    }
  }
  return 0;
}

static bool is_shadowed(const exp_ctx* cx, const char* name, unsigned len) {
  unsigned k;
  for (k = 0; k < cx->n_shadow; k++) {
    if (sm_strlen(cx->shadow[k]) == len && span_same(name, len, cx->shadow[k])) return true;
  }
  return false;
}

/* Miolo recursivo: expande src em out (buffer do chamador, contador n).
 * Referencias a bindings viram "(<fonte expandida>)"; '_' usa o slot ultimo.
 * Profundidade limitada a SYM_UI_MAX_VARS (cada nivel consome um binding). */
static exp_rc expand_walk(sm_session* s, exp_ctx* cx, const char* src,
                          char* out, size_t cap, size_t* n, unsigned* err_col) {
  unsigned len = (unsigned)sm_strlen(src);
  unsigned i = 0;
  if (cx->depth >= SYM_UI_MAX_VARS) {
    *err_col = 0;
    return EXP_CYCLE;
  }
  while (i < len) {
    char c = src[i];
    bool tok_start = ident_start(c) && (i == 0u || !ident_cont((unsigned char)src[i - 1u]));
    if (tok_start) {
      unsigned j = i;
      const char* rep = NULL;
      int rep_ix = -1;
      while (j < len && ident_cont((unsigned char)src[j])) {
        j++;
      }
      /* [BIND-DESIGNATOR] chamada com posicao-designador: expande cada
       * argumento exceto o designador, que vai verbatim. dsolve so tem
       * designador na forma de 2 argumentos (eq, y); nas formas por classe
       * o 2o argumento e expressao/classe e expande normalmente. */
      {
        unsigned k2 = j;
        int dmode = 0;
        while (k2 < len && (src[k2] == ' ' || src[k2] == '\t')) k2++;
        if (k2 < len && src[k2] == '(' && find_var(s, src + i, j - i) == NULL) {
          dmode = (int)sm_designator_mode(src + i, j - i);
          if (dmode == 1 && j - i == 6u && span_same(src + i, 6u, "dsolve")) {
            /* dsolve: designador so na forma (eq, y); decidido apos a contagem */
          }
        }
        if (dmode != 0) {
          unsigned depth = 1u;
          unsigned q = k2 + 1u;
          while (q < len && depth > 0u) {
            if (src[q] == '(' || src[q] == '[') depth++;
            else if (src[q] == ')' || src[q] == ']') { depth--; if (depth == 0u) break; }
            q++;
          }
          if (q < len && depth == 0u) {
            /* divide o interior em spans de topo (virgulas em profundidade 0) */
            unsigned spans[SYM_UI_MAX_ARGS + 1u];
            unsigned nspans = 0;
            unsigned d2 = 0;
            unsigned st = k2 + 1u;
            unsigned t;
            bool overflow_spans = false;
            for (t = k2 + 1u; t <= q; t++) {
              if (t == q || (src[t] == ',' && d2 == 0u)) {
                if (nspans < SYM_UI_MAX_ARGS + 1u) spans[nspans++] = st;
                else overflow_spans = true;
                st = t + 1u;
              } else if (src[t] == '(' || src[t] == '[') d2++;
              else if (src[t] == ')' || src[t] == ']') d2--;
            }
            /* dsolve por classe (>=3 argumentos): sem designador */
            if (!(dmode == 1 && j - i == 6u && span_same(src + i, 6u, "dsolve") && nspans != 2u) &&
                !overflow_spans && nspans >= 2u) {
              unsigned di = (dmode == 1) ? 1u : nspans - 1u;
              unsigned a;
              bool ok = true;
              /* [BIND-DESIGNATOR] empilha os nomes designados (identificadores do
               * span-designador, ex.: 'x' ou '[x, y]') para sombrear nos demais args */
              unsigned saved_shadow = cx->n_shadow;
              {
                unsigned as0 = spans[di];
                unsigned ae0 = (di + 1u < nspans) ? spans[di + 1u] - 1u : q;
                unsigned t0 = as0;
                while (t0 < ae0) {
                  if (ident_start(src[t0]) && (t0 == as0 || !ident_cont((unsigned char)src[t0 - 1u]))) {
                    unsigned t1 = t0;
                    unsigned t2;
                    while (t1 < ae0 && ident_cont((unsigned char)src[t1])) t1++;
                    if (cx->n_shadow < SYM_UI_MAX_ARGS && t1 - t0 + 1u <= SYM_UI_MAX_NAME) {
                      for (t2 = 0; t2 < t1 - t0; t2++) cx->shadow[cx->n_shadow][t2] = src[t0 + t2];
                      cx->shadow[cx->n_shadow][t1 - t0] = '\0';
                      cx->n_shadow++;
                    }
                    t0 = t1;
                  } else {
                    t0++;
                  }
                }
              }
              /* nome + '(' verbatim */
              for (t = i; t <= k2 && ok; t++) {
                if (*n + 1u >= cap) { *err_col = i; return EXP_OVERFLOW; }
                out[(*n)++] = src[t];
              }
              for (a = 0; a < nspans && ok; a++) {
                unsigned as = spans[a];
                unsigned ae = (a + 1u < nspans) ? spans[a + 1u] - 1u : q;
                if (a == di) {
                  unsigned t2;
                  for (t2 = as; t2 < ae; t2++) {
                    if (*n + 1u >= cap) { *err_col = i; return EXP_OVERFLOW; }
                    out[(*n)++] = src[t2];
                  }
                } else {
                  char abuf[SYM_UI_MAX_LINE];
                  unsigned alen = ae - as;
                  unsigned t3;
                  size_t an = 0;
                  exp_rc rc;
                  if (alen + 1u > sizeof(abuf)) { *err_col = i; return EXP_OVERFLOW; }
                  for (t3 = 0; t3 < alen; t3++) abuf[t3] = src[as + t3];
                  abuf[alen] = '\0';
                  rc = expand_walk(s, cx, abuf, out, cap, n, err_col);
                  if (rc != EXP_OK) return rc;
                  (void)an;
                }
                if (a + 1u < nspans) {
                  if (*n + 1u >= cap) { *err_col = i; return EXP_OVERFLOW; }
                  out[(*n)++] = ',';
                }
              }
              cx->n_shadow = saved_shadow; /* desempilha os designadores */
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
      } else if (is_shadowed(cx, src + i, j - i) &&
                 !(find_var(s, src + i, j - i) != NULL && find_var(s, src + i, j - i)->kind == 1u)) {
        /* sombreamento vale para bindings de VALOR; declaracoes de funcao
         * (kind 1) seguem o caminho DECL-FIRST abaixo (y(x) -> y) */
        /* variavel designada pela chamada corrente: copia verbatim */
        unsigned t;
        for (t = i; t < j; t++) {
          if (*n + 1u >= cap) { *err_col = i; return EXP_OVERFLOW; }
          out[(*n)++] = src[t];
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
          unsigned k2 = j;
          while (k2 < len && (src[k2] == ' ' || src[k2] == '\t')) k2++;
          if (k2 < len && src[k2] == '(') {
            unsigned depth = 1u;
            unsigned q = k2 + 1u;
            char dvar[SYM_UI_MAX_NAME];
            unsigned a0, a1;
            while (q < len && depth > 0u) {
              if (src[q] == '(') depth++;
              else if (src[q] == ')') { depth--; if (depth == 0u) break; }
              q++;
            }
            if (!(q < len && depth == 0u) ||
                !decl_function_var(fbind->expr, dvar, sizeof(dvar))) {
              *err_col = i;
              return EXP_BAD_APPL;
            }
            a0 = k2 + 1u;
            a1 = q;
            while (a0 < a1 && (src[a0] == ' ' || src[a0] == '\t')) a0++;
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
        exp_rc rc;
        if (cx->busy[rep_ix]) {
          *err_col = i;
          return EXP_CYCLE;
        }
        cx->busy[rep_ix] = true;
        cx->depth++;
        if (*n + 1u + 1u >= cap) {
          *err_col = i;
          return EXP_OVERFLOW;
        }
        out[(*n)++] = '(';
        rc = expand_walk(s, cx, s->vars[rep_ix].expr, out, cap, n, err_col);
        cx->depth--;
        cx->busy[rep_ix] = false;
        if (rc != EXP_OK) {
          return rc;
        }
        if (*n + 2u >= cap) {
          *err_col = i;
          return EXP_OVERFLOW;
        }
        out[(*n)++] = ')';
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
        size_t k;
        for (k = i; k < j; k++) {
          if (*n + 1u >= cap) {
            *err_col = i;
            return EXP_OVERFLOW;
          }
          out[(*n)++] = src[k];
        }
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
static exp_rc expand_bindings(sm_session* s, const char* src, unsigned* err_col) {
  exp_ctx cx;
  exp_rc rc;
  size_t n = 0;
  {
    unsigned k;
    for (k = 0; k < SYM_UI_MAX_VARS; k++) {
      cx.busy[k] = false;
    }
  }
  cx.s = s;
  cx.depth = 0;
  cx.n_shadow = 0;
  rc = expand_walk(s, &cx, src, s->subs, sizeof(s->subs), &n, err_col);
  if (rc == EXP_OK) {
    s->subs[n] = '\0';
  }
  return rc;
}

/* Ha alguma referencia visivel a bindings? Evita copiar linhas quando a sessao
 * nao tem nada vinculado (comportamento identico ao pre-missao). */
static bool has_binding_ref(const sm_session* s, const char* line) {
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

/* Grava/atualiza o slot '_' com a fonte avaliada agora. Texto maior que o
 * storage mantem o valor anterior e diz isso NOMEADAMENTE (nunca truncamento). */
static void set_last_result(sm_session* s, const char* eff) {
  size_t l = sm_strlen(eff);
  if (l + 1u > sizeof(s->last)) {
    char msg[96];
    sm_buf b;
    sm_buf_init(&b, msg, sizeof(msg));
    sm_buf_puts(&b,
                 "'_' kept its previous value (new expression exceeds limit)");
    msg[b.len < sizeof(msg) ? b.len : sizeof(msg) - 1u] = '\0';
    emit_err(s, SYM_ERR_SIZE, 0, msg);
    return;
  }
  sm_cpy(s->last, sizeof(s->last), eff);
  s->have_last = true;
}

/* [DECL-FIRST/declare] NOTIFICA o motor sobre declarações/remoções (canal append-only
 * SYM_OP_DECLARE_FN em engine.h): o registro de declarados permite aos gates de D computado
 * expor o nó FORMAL para função declarada em vez de recusa/zero (medição do dono: caso
 * 'y=function(x); D(y,x)'). Recusa do canal vira erro NOMEADO — nunca estado parcial silencioso. */
/* [DECL-FIRST/F2] Contrato append-only do canal: DECLARAR leva (nome[, variável]) —
 * argc==2 com a variável declarada habilita o Assumptions EXPLÍCITO {function_of(sym,var)}
 * nos gates (propagação nominal, nunca estado mudo na lib — combinado com diff-operation).
 * argc==1 sem variável segue válido (hosts antigos); REMOÇÃO mantém '!' + nome. */
static bool notify_declare(sm_session* s, const char* nm, unsigned len,
                           const char* var, unsigned vlen, bool remove) {
  char arg[SYM_UI_MAX_NAME + 2u];
  unsigned i = 0u;
  if (len + 2u > sizeof(arg)) {
    emit_err(s, SYM_ERR_SIZE, 0, "declared function name too long");
    return false;
  }
  if (remove || var == NULL) {
    /* remoção ou declaração sem variável (hosts antigos): buffer único basta */
    if (remove) arg[i++] = '!';
    {
      unsigned t;
      for (t = 0u; t < len; t++) arg[i++] = nm[t];
    }
    arg[i] = '\0';
  } else if (vlen != 0u && vlen + 1u <= SYM_UI_MAX_NAME) {
    /* argc==2: nome e variável viajam SEPARADOS (contract F2) */
    {
      unsigned t;
      for (t = 0u; t < len; t++) arg[i++] = nm[t];
    }
    arg[i] = '\0';
    {
      static char var_arg[SYM_UI_MAX_NAME + 1u];
      unsigned t;
      for (t = 0u; t < vlen; t++) var_arg[t] = var[t];
      var_arg[vlen] = '\0';
      const char* argv2[2];
      sm_result res;
      sm_status st;
      argv2[0] = arg;
      argv2[1] = var_arg;
      {
        unsigned zi;
        for (zi = 0u; zi < sizeof(sm_result); zi++) ((char*)&res)[zi] = 0;
      }
      st = s->engine->invoke(s->engine->user, SYM_OP_DECLARE_FN, argv2, 2, &res);
      if (st != SYM_OP_OK) {
        emit_err(s, SYM_ERR_SYNTAX, 0,
                 "engine refused the function declaration channel");
        return false;
      }
      return true;
    }
  }
  {
    const char* argv1[1];
    sm_result res;
    sm_status st;
    argv1[0] = arg;
    {
      unsigned zi;
      for (zi = 0u; zi < sizeof(sm_result); zi++) ((char*)&res)[zi] = 0;
    }
    st = s->engine->invoke(s->engine->user, SYM_OP_DECLARE_FN, argv1, 1, &res);
    if (st != SYM_OP_OK) {
      emit_err(s, SYM_ERR_SYNTAX, 0,
               remove ? "engine refused to forget a declared function"
                      : "engine refused the function declaration channel");
      return false;
    }
  }
  return true;
}

/* Tenta ler uma atribuicao "nome = expr" ('unico' '='; '==' segue sendo
 * equivalencia). Retorna true quando a linha foi CONSUMIDA como atribuicao
 * (sucesso ou erro ja impresso); o status vai em *out. O lado esquerdo e o
 * texto FONTE literal; colisao com catalogo/comandos e recusa nomeada. */
static bool try_assign(sm_session* s, const char* p, unsigned len, sm_status* out) {
  unsigned name_end = 1;
  unsigned ws_end;
  unsigned rs, re;
  const char* rhs;
  sm_binding* slot;
  sm_result res;
  sm_status st;
  *out = SYM_OP_OK;
  while (name_end < len && ident_cont((unsigned char)p[name_end])) {
    name_end++;
  }
  ws_end = name_end;
  while (ws_end < len && (p[ws_end] == ' ' || p[ws_end] == '\t')) {
    ws_end++;
  }
  if (ws_end >= len || p[ws_end] != '=' ||
      (ws_end + 1u < len && p[ws_end + 1u] == '=')) {
    return false; /* nao eh atribuicao */
  }
  /* --- padrao confirmado: IDENT [espacos] '=' [expressao] --- */
  if (name_end == 1u && p[0] == '_') {
    emit_err(s, SYM_ERR_SYNTAX, 0,
             "'_' is reserved for the last-result slot (assigned automatically)");
    *out = SYM_OP_ABORTED;
    return true;
  }
  if (name_end + 1u > SYM_UI_MAX_NAME) {
    emit_err(s, SYM_ERR_SIZE, 0, "binding name too long (limit exceeded)");
    *out = SYM_OP_ABORTED;
    return true;
  }
  if (reserved_name(p, name_end)) {
    char msg[80];
    sm_buf b;
    sm_buf_init(&b, msg, sizeof(msg));
    sm_buf_puts(&b, "reserved name '");
    {
      unsigned k;
      for (k = 0; k < name_end; k++) {
        sm_buf_ch(&b, p[k]);
      }
    }
    sm_buf_puts(&b, "': cannot bind over catalog names or commands");
    msg[b.len < sizeof(msg) ? b.len : sizeof(msg) - 1u] = '\0';
    emit_err(s, SYM_ERR_SYNTAX, 0, msg);
    *out = SYM_OP_ABORTED;
    return true;
  }
  /* lado direito: aparar espacos das bordas */
  rs = ws_end + 1u;
  re = len;
  rhs = p;
  while (rs < re && (rhs[rs] == ' ' || rhs[rs] == '\t')) {
    rs++;
  }
  while (re > rs && (rhs[re - 1u] == ' ' || rhs[re - 1u] == '\t')) {
    re--;
  }
  if (re == rs) {
    emit_err(s, SYM_ERR_SYNTAX, rs, "assignment requires a right-hand side");
    *out = SYM_OP_ABORTED;
    return true;
  }
  if (re - rs + 1u > SYM_UI_MAX_TEXT) {
    emit_err(s, SYM_ERR_SIZE, rs,
             "binding expression too long (stored-text limit exceeded)");
    *out = SYM_OP_ABORTED;
    return true;
  }
  /* [DECL-FIRST] 'nome = function(var)' DECLARA FUNÇÃO: guarda o TIPO sem avaliar a RHS
   * ('function(...)' não é gramaticalmente expressão — medido antes do fix: caía em recusa
   * de catálogo CRUA). visível em :vars/:hist como qualquer binding; as aplicações nome(var)
   * normalizam para o header canônico na EXPANSÃO (expand_walk), e o uso SEM declaração ganha
   * recusa nomeada acionável em validate_expr. Corpo '= expr' fica FORA (ambiguidade com a
   * gramática '=' — follow-up documentado no INDEX, arbitragem anti-scope do dono). */
  {
    char dvar[SYM_UI_MAX_NAME];
    if (decl_function_var(p + rs, dvar, sizeof(dvar))) {
      /* [DECL-FIRST] o motor sabe primeiro: gravação só depois do canal confirmar */
      if (!notify_declare(s, p, name_end, dvar,
                        (unsigned)sm_strlen(dvar), false)) {
        *out = SYM_OP_ABORTED;
        return true;
      }
      slot = NULL;
      {
        int i2;
        for (i2 = 0; i2 < (int)s->n_vars; i2++) {
          if (span_same(p, name_end, s->vars[i2].name)) {
            slot = &s->vars[i2];
            break;
          }
        }
      }
      if (slot == NULL) {
        if (s->n_vars >= SYM_UI_MAX_VARS) {
          emit_err(s, SYM_ERR_SIZE, 0,
                   "too many session bindings (limit exceeded; use clear)");
          *out = SYM_OP_ABORTED;
          return true;
        }
        slot = &s->vars[s->n_vars++];
      }
      {
        unsigned k;
        for (k = 0; k < name_end; k++) slot->name[k] = p[k];
        slot->name[name_end] = '\0';
        sm_cpy(slot->expr, sizeof(slot->expr), p + rs);
        slot->expr[re - rs] = '\0';
        slot->kind = 1u;
      }
      {
        char msg[160];
        sm_buf b;
        sm_buf_init(&b, msg, sizeof(msg));
        sm_buf_puts(&b, "declared: ");
        {
          unsigned k;
          for (k = 0; k < name_end; k++) sm_buf_ch(&b, p[k]);
        }
        sm_buf_puts(&b, " = function(");
        sm_buf_puts(&b, dvar);
        sm_buf_puts(&b, ")\n");
        msg[b.len < sizeof(msg) ? b.len : sizeof(msg) - 1u] = '\0';
        s->io.puts(s->io.user, msg);
      }
      *out = SYM_OP_OK;
      return true;
    }
  }
  /* valida e avalia a RHS COM bindings ja expandidos (escopo dinamico) */
  {
    char raw[SYM_UI_MAX_TEXT + 1u];
    unsigned ecol;
    exp_rc rc;
    const char* argv1[1];
    sm_cpy(raw, sizeof(raw), p + rs);
    raw[re - rs] = '\0';
    rc = expand_bindings(s, raw, &ecol);
    if (rc != EXP_OK) {
      if (rc == EXP_UNSET_LAST) {
        emit_err(s, SYM_ERR_UNKNOWN_NAME, ecol,
                 "'_' has no value yet (nothing evaluated in this session)");
      } else if (rc == EXP_CYCLE) {
        emit_err(s, SYM_ERR_SYNTAX, ecol,
                 "circular variable binding (no value can be resolved)");
      } else if (rc == EXP_BAD_APPL) {
        emit_err(s, SYM_ERR_SYNTAX, ecol,
                 "function application must match its declaration "
                 "('name = function(v)': only the declared variable is accepted)");
      } else {
        emit_err(s, SYM_ERR_SIZE, ecol,
                 "expression too long after variable expansion");
      }
      *out = SYM_OP_ABORTED;
      return true;
    }
    if (!validate_expr(s, s->subs)) {
      *out = SYM_OP_ABORTED;
      return true;
    }
    argv1[0] = s->subs;
    st = s->engine->invoke(s->engine->user, SYM_OP_EVAL, argv1, 1, &res);
    gate_eval_presentation(s, &res);   /* [DESIG-PROVA] padrão limpo; 'verbose on' expõe a trilha */
    emit_result(s, st, &res);
    s->cmd_count++;
    *out = st;
    if (st != SYM_OP_OK) {
      return true; /* motor recusou/ai ausente: nada eh vinculado */
    }
  }
  /* vincula: substitui binding homonimo ou acrescenta */
  slot = NULL;
  {
    int i;
    for (i = 0; i < (int)s->n_vars; i++) {
      if (span_same(p, name_end, s->vars[i].name)) {
        slot = &s->vars[i];
        break;
      }
    }
    if (slot == NULL) {
      if (s->n_vars >= SYM_UI_MAX_VARS) {
        emit_err(s, SYM_ERR_SIZE, 0,
                 "too many session bindings (limit exceeded; use clear)");
        *out = SYM_OP_ABORTED;
        return true;
      }
      slot = &s->vars[s->n_vars++];
    }
  }
  /* [DECL-FIRST] substituir declaração por valor DESREGISTRA no motor (registro coerente
   * com a sessão — sem entrada fantasma nos gates de D). */
  if (slot->kind == 1u &&
      !notify_declare(s, p, name_end, NULL, 0u, true)) {
    *out = SYM_OP_ABORTED;
    return true;
  }
  {
    unsigned k;
    for (k = 0; k < name_end; k++) {
      slot->name[k] = p[k];
    }
    slot->name[name_end] = '\0';
  }
  sm_cpy(slot->expr, sizeof(slot->expr), p + rs);
  slot->expr[re - rs] = '\0';
  slot->kind = 0u; /* [DECL-FIRST] reatribuição volta a VALOR (declaração substituída) */
  return true;
}

/* [DESIG-PROVA] Gate da fronteira: no modo PADRÃO a trilha de prova dos resultados de AVALIAÇÃO
 * simples (canal conditions do EVAL) é suprimida — só obrigações genuínas de outras portas
 * permanecem visíveis. 'verbose on' expõe a trilha completa. Semântica dos resultados NÃO muda:
 * verbose altera apenas verbosidade (arbitragem do dono — pin corpus 102/109). */
static void gate_eval_presentation(sm_session* s, sm_result* res);   /* protótipo: usado antes da definição */

static void gate_eval_presentation(sm_session* s, sm_result* res) {
  /* [SHC-174/DEC-49-Q3] O gate suprime a trilha de prova do EVAL BEM-SUCEDIDO (canal
   * conditions de resultados OK). Recusas COM causa nomeada mantem o detalhe posicional
   * visivel sempre: esconder o motivo de uma recusa tradiria a honestade do canal.
   * Sem qualifier (comportamento historico) a supressao permanece intacta — pins
   * corpus 102/109 preservados por construcao. */
  if (!s->verbose && res->qualifier[0] == '\0') {
    res->conditions[0] = '\0';
  }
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
  /* [DESIG-REPL] Hipóteses de sessão ('assume a > 0') viajam also para a AVALIAÇÃO simples:
   * sem elas normalize_linear recusaria 'k*a+1>0' mesmo com o sinal já declarado na sessão —
   * a mesma disciplina do slot @spec que intg já usa (build_assume_spec). */
  if (s->n_assume > 0u) {
    char spec[SYM_UI_MAX_ARGS * SYM_UI_ASSUME_TERM_LEN + 64u];
    const char* argv_ext[2];
    argv_ext[0] = line;
    argv_ext[1] = spec;
    if (build_assume_spec(s, spec, sizeof(spec))) {
      st = s->engine->invoke(s->engine->user, SYM_OP_EVAL, (const char* const*)argv_ext,
                             2, &res);
      gate_eval_presentation(s, &res);   /* [DESIG-PROVA] mesmo gate nos dois ramos do run_bare */
    } else {
      emit_err(s, SYM_ERR_SIZE, 1u, "assumption spec exceeds the transport buffer");
      return SYM_OP_ABORTED;
    }
  } else {
    st = s->engine->invoke(s->engine->user, SYM_OP_EVAL, &line, 1, &res);
    gate_eval_presentation(s, &res);   /* [DESIG-PROVA] padrão limpo; 'verbose on' expõe a trilha */
  }
  emit_result(s, st, &res);
  s->cmd_count++;
  if (st == SYM_OP_OK) {
    /* CLI-complete 3: avaliacao simples de sucesso preenche o slot '_' */
    set_last_result(s, line);
  }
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

static bool run_session_cmd(sm_session* s, const char* line) {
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
               "series(f,x,a,n)\n"
               "  equacoes:   eq(l,r) solve(eq,x) solve([eq1,..],[x,y])\n"
               "  listas:     list(a,b,..) map(f,[e1,..]) apply(g,[a1,..])  (docs/list_map_apply.md)\n"
               "  edo:        dsolve(D(y,x,2)+y==0, y)    ou por classe: direct f,n |\n"
               "              linear p,q | constcoef [p0..],q | exact M,N | homog F(v) |\n"
               "              bernoulli P,Q,n   (classe fora do vocabulario: recusa lista)\n"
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
    const char* arg_argv[1] = {spec};
    s->engine->invoke(s->engine->user, SYM_OP_SET_PRECISION, arg_argv, 1, &res);
    s->io.puts(s->io.user, "precision: solicitada=");
    s->io.puts(s->io.user, spec);
    s->io.puts(s->io.user, " (numv sem digitos explicitos passa a usar este valor, rotulado fonte:session)\n");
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

/* Encerra um fragmento do divisor -c: NUL + aparagem das bordas (espaco/tab
 * nao tem papel gramatical; quem consome nao carrega espacos fantasma). */
static void finish_fragment(char* f) {
  unsigned e = (unsigned)sm_strlen(f);
  unsigned s = 0;
  while (e > 0u && (f[e - 1u] == ' ' || f[e - 1u] == '\t')) {
    e--;
  }
  while (s < e && (f[s] == ' ' || f[s] == '\t')) {
    s++;
  }
  f[e] = '\0';
  if (s > 0u) {
    unsigned i;
    for (i = 0; i + s < e; i++) {
      f[i] = f[i + s];
    }
    f[e - s] = '\0'; /* novo fim apos o deslocamento */
  }
}

int sm_split_instructions(const char* src, char out[][SYM_UI_MAX_LINE], int max) {
  int k = 0;
  unsigned n = 0;
  int depth = 0;
  unsigned i = 0;
  if (src == NULL || out == NULL || max <= 0) {
    return -1;
  }
  while (src[i] != '\0') {
    char c = src[i];
    bool sep = false;
    if (c == '(' || c == '[') {
      depth++;
    } else if (c == ')' || c == ']') {
      if (depth > 0) {
        depth--;
      }
    } else if (depth == 0 && (c == ';' || c == '\n' || c == '\r')) {
      sep = true; /* fronteira de instrucao no nivel zero */
    } else if ((c == '\n' || c == '\r') && depth > 0) {
      c = ' '; /* quebra INTERNA de delimitador: vira espaco */
    }
    if (sep) {
      out[k][n] = '\0';
      finish_fragment(out[k]);
      k++;
      n = 0;
      i++;
      if (src[i] == '\0') {
        return k; /* separador final nao cria fragmento vazio extra */
      }
      if (k >= max) {
        return -1;
      }
      continue;
    }
    if (n + 1u >= SYM_UI_MAX_LINE) {
      return -2; /* fragmento maior que a linha maxima: limite nomeado */
    }
    out[k][n++] = c;
    i++;
  }
  out[k][n] = '\0';
  finish_fragment(out[k]);
  k++;
  return k;
}

static sm_status run_core_span(sm_session* s, const char* line);

/* [SEPARADOR ';'] arbitragem do dono:  
 * Linha é dividida em SEGMENTOS por ';' no NÍVEL ZERO (profundidade de ()/[]/>{} e
 * regiões entre aspas ' ou " não separam — composição de listas/map do corpus
 * 130-134 intocada por construção). Cada segmento passa pelo pipeline NORMAL na
 * MESMA sessão (bindings persistem entre segmentos); erro num segmento sai com a
 * coluna MAPEADA para as coordenadas originais (g_seg_col_base) e os SEGUINTES
 * executam mesmo assim (sessão linha-a-linha já se comporta assim — pin 197);
 * segmentos vazios/só-espaços são ignorados silenciosamente; quit encerra o
 * restante. Sem ';': caminho RÁPIDO byte-idêntico ao anterior (goldens intactos —
 * medição: nenhum .in.txt do corpus contém ';'). Modo -c já usava o splitter
 * dedicado (sm_split_instructions) e permanece inalterado. */
sm_status sm_session_run_line(sm_session* s, const char* line) {
  unsigned i;
  unsigned seg_start;
  sm_status first_failed = SYM_OP_OK;
  bool any_segment = false;
  if (s == NULL || line == NULL) {
    return SYM_OP_ABORTED;
  }
  for (i = 0u; line[i] != '\0'; i++) {
    if (line[i] == ';') {
      break;
    }
  }
  if (line[i] == '\0') {
    return run_core_span(s, line); /* caminho rápido: comportamento anterior intacto */
  }
  {
    char buf[SYM_UI_MAX_LINE];
    unsigned depth = 0;
    char quote = '\0';
    i = 0u;
    seg_start = 0u;
    while (i <= (unsigned)sm_strlen(line)) {
      char c = line[i];
      bool boundary = (c == '\0' || c == ';');
      if (!boundary) {
        if (quote != '\0') {
          if (c == quote) quote = '\0';
        } else if (c == '\'' || c == '"') {
          quote = c;
        } else if (c == '(' || c == '[' || c == '{') {
          depth++;
        } else if (c == ')' || c == ']' || c == '}') {
          if (depth > 0u) depth--;
        }
      }
      if (boundary && depth == 0u && quote == '\0') {
        unsigned end = i; /* span [seg_start,end) — inclui espaços internos, trim à direita */
        unsigned e = end;
        unsigned t;
        while (e > seg_start &&
               (line[e - 1u] == ' ' || line[e - 1u] == '\t' ||
                line[e - 1u] == '\r')) {
          e--;
        }
        bool nonempty = false;
        for (t = seg_start; t < e; t++) {
          if (line[t] != ' ' && line[t] != '\t') nonempty = true;
        }
        if (nonempty) {
          unsigned copy = e - seg_start;
          if (copy + 1u > sizeof(buf)) {
            emit_err(s, SYM_ERR_SIZE, seg_start,
                     "segment too long (stored-text limit exceeded)");
            return SYM_OP_ABORTED;
          }
          {
            unsigned w;
            for (w = 0u; w < copy; w++) buf[w] = line[seg_start + w];
          }
          buf[copy] = '\0';
          g_seg_col_base = seg_start;
          {
            sm_status st = run_core_span(s, buf);
            any_segment = true;
            if (st != SYM_OP_OK && st != SYM_OP_ABSENT && first_failed == SYM_OP_OK) {
              first_failed = st;
            }
          }
          if (s->quit_requested) {
            g_seg_col_base = 0u;
            return first_failed == SYM_OP_OK ? SYM_OP_OK : first_failed;
          }
        }
        if (c == '\0') break;
        seg_start = i + 1u;
      }
      i++;
    }
    g_seg_col_base = 0u;
  }
  if (!any_segment) {
    return SYM_OP_OK; /* linha só-''/espaços: silêncio registrado no INDEX */
  }
  return first_failed;
}

static sm_status run_core_span(sm_session* s, const char* line) {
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
  /* CLI-complete 2: atribuicao "nome = expr" consome a linha ANTES de qualquer
   * expansao de bindings (o nome esquerdo eh literal; '==' segue equivalencia). */
  if (ident_start(p[0])) {
    sm_status st2;
    if (try_assign(s, p, len, &st2)) {
      return st2;
    }
  }
  /* CLI-complete 2+3: expande referencias a bindings/'_' antes do dispatch.
   * A expansao acontece SOBRE a linha inteira, cobrindo tambem argumentos de
   * comandos (ex.: diff(_,x)). O texto pos-expansao passa a ser a linha viva. */
  if (has_binding_ref(s, p)) {
    unsigned ecol;
    exp_rc rc = expand_bindings(s, p, &ecol);
    if (rc == EXP_UNSET_LAST) {
      emit_err(s, SYM_ERR_UNKNOWN_NAME, ecol,
               "'_' has no value yet (nothing evaluated in this session)");
      return SYM_OP_ABORTED;
    }
    if (rc == EXP_CYCLE) {
      emit_err(s, SYM_ERR_SYNTAX, ecol,
               "circular variable binding (no value can be resolved)");
      return SYM_OP_ABORTED;
    }
    if (rc == EXP_BAD_APPL) {
      /* [DECL-FIRST] recusa acionável: apontar o canal de declaração é o caminho. */
      emit_err(s, SYM_ERR_SYNTAX, ecol,
               "function application must match its declaration "
               "('name = function(v)': only the declared variable is accepted)");
      return SYM_OP_ABORTED;
    }
    if (rc != EXP_OK) {
      emit_err(s, SYM_ERR_SIZE, ecol,
               "expression too long after variable expansion");
      return SYM_OP_ABORTED;
    }
    p = s->subs;
    len = (unsigned)sm_strlen(p);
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
      if (ce->op == SYM_OP_PLOT) {
        return run_plot(s, p, open_col, closer);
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
  s->echo_external = false; /* conservador: sem hospede afirmando o contrario, o nucleo ecoa */
  s->n_assume = 0; /* [ASSUME] sessao comeca sem hipoteses declaradas */
  s->verbose = false; /* [DESIG-PROVA] padrão: saída limpa (trilha só com 'verbose on') */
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
  s->n_vars = 0;
  s->have_last = false;
  s->last[0] = '\0';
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

/* [CONT-ABORT] Ctrl+C durante a continuacao descarta o acumulador.
 *
 * Sem isto a sessao nao tem saida: com '(' ou '[' aberto, handle_input_line passa
 * TODAS as linhas seguintes pelo ramo de acumulacao, que nunca chama run_line - logo
 * 'x=1', ':vars' e ate 'quit' viram texto mudo impresso apenas "... ". O unico termino
 * existente era o EOF (erro [delimitador]), o que no teclado se le como "digito e nada
 * acontece". Medido em HEAD 1d27f98: as entradas "(" / "x=1" / ":vars" / "quit", uma por
 * linha, produzem tres prompts de continuacao e zero avaliacoes; Ctrl+C e linha vazia
 * nao mudavam nada (o editor de linha limpa a propria linha e a sessao nem ve o byte).
 *
 * Ctrl+C eh a convencao universal de abortar entrada em andamento e ja tem semantics
 * propria na camada de linha (limpa a linha sem encerrar a sessao); aqui ele ganha o
 * sentido complementar: aborta tambem a acumulacao. Fora de continuacao o byte segue
 * para o editor inalterado - nada do comportamento existente muda. */
static void cancel_continuation(sm_session* s) {
  s->in_cont = false;
  s->acc_len = 0;
  s->acc[0] = '\0';
  s->acc_open_ch = '\0';
  s->acc_open_col = 0u;
  s->acc_line_no = 0u;
  /* Sinal visivel: o abort nunca e silencioso, e a ausencia de resultado nao pode
   * parecer um sucesso mudo. Vai por io.puts - o nucleo continua sem stdio. */
  s->io.puts(s->io.user, "\ncancelado: acumulacao descartada\n");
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
  echo.mute_insertion = s->echo_external; /* ver [ECHO-CHANNEL] em lineedit.h/session.h */
  sm_edit_reset(&s->edit);
  for (i = 0; i < input_len; i++) {
    if (input[i] == (unsigned char)SYM_KEY_CTRL_C && s->in_cont) {
      cancel_continuation(s);
      /* A linha em ediçao morre junto: ela pertencia acumulacao abortada. */
      sm_edit_reset(&s->edit);
      continue;
    }
    if (sm_edit_feed(&s->edit, &echo, input[i], line, sizeof(line))) {
      handle_input_line(s, line);
      if (s->quit_requested) {
        return;
      }
    }
  }
}
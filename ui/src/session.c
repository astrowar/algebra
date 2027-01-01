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
#include "session_internal.h"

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
  CMD("taylor", SYM_OP_TAYLOR, 4, 4),
  CMD("sum", SYM_OP_SUM, 4, 4),
  CMD("product", SYM_OP_PRODUCT, 4, 4),
  CMD("simplify", SYM_OP_SIMPLIFY, 1, 1),
  CMD("expand", SYM_OP_EXPAND, 1, 1),
  CMD("factor", SYM_OP_FACTOR, 1, 1),
  CMD("together", SYM_OP_TOGETHER, 1, 1),
  CMD("apart", SYM_OP_APART, 1, 2),
  CMD("cancel", SYM_OP_CANCEL, 1, 1),
  CMD("texp", SYM_OP_TRIG_EXPAND, 1, 1),
  CMD("treduce", SYM_OP_TRIG_REDUCE, 1, 1),
  /* [EXPAND-SIMPLIFY] família expand/simplify: aridade 1; o slot de hipóteses
   * da sessão é acrescentado abaixo (transporte, como intg) — nunca é digitado. */
  CMD("full_simplify", SYM_OP_FULL_SIMPLIFY, 1, 1),
  CMD("expand_all", SYM_OP_EXPAND_ALL, 1, 1),
  CMD("trig_factor", SYM_OP_TRIG_FACTOR, 1, 1),
  CMD("function_expand", SYM_OP_FUNCTION_EXPAND, 1, 1),
  CMD("power_expand", SYM_OP_POWER_EXPAND, 1, 1),
  CMD("complex_expand", SYM_OP_COMPLEX_EXPAND, 1, 1),
  CMD("refine", SYM_OP_REFINE, 1, 1),
  CMD("piecewise_expand", SYM_OP_PIECEWISE_EXPAND, 1, 1),
  /* [REDUCE] reduce(expr, x) / reduce([eqs], [vars]): enunciado lógico único. */
  CMD("reduce", SYM_OP_REDUCE, 2, 2),
  /* [DESIG-REPL/b1-audit] argc 1..2: segundo slot OPCIONAL = dígitos solicitados
   * (numv(pi,50)); validação/arredondamento honesto vivem no adaptador (lib pronta). */
  CMD("numv", SYM_OP_NUMERIC, 1, 2),
  /* [SPEC-A4/LN-ALIAS] alias LONGO append-only de numv (repl_evolution_spec sec.5-alt-1): a forma
   * canônica permanece numv; 'numeric' chama a MESMA porta com o MESMO contrato de aridade. */
  CMD("numeric", SYM_OP_NUMERIC, 1, 2),
  CMD("approx", SYM_OP_APPROX, 2, 2),
  CMD("nsolve", SYM_OP_NSOLVE, 3, 3),
  CMD("eq", SYM_OP_EQUIVALENT, 2, 2),
  CMD("solve", SYM_OP_SOLVE, 2, 4),
  /* [DSOLVE] classe + dados estruturados; o adaptador valida argc por classe e recusa nomeado. */
  CMD("dsolve", SYM_OP_DEQ, 2, 6),
  /* [FIX] fix(family, x0, y0[, y'(x0)]) / fix(family, x, x0, y0[, y'(x0)]): fixa as
   * constantes de uma família já calculada (fix_constants da lib); aridade/forma no adaptador. */
  CMD("fix", SYM_OP_FIX, 3, 5),
  /* [MAP/APPLY] combinadores sobre listas; aridade maxima acompanha o teto do parser
   * (SHC-175: 16 itens por lista) — a sessao so transporta, quem decide e o adaptador. */
  CMD("list", SYM_OP_LIST, 1, 16),
  CMD("map", SYM_OP_MAP, 2, 3),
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
  CMD("plot", SYM_OP_PLOT, 2, 2),
  /* [PATTERNS-REPL] comandos-único (argv de padrão = texto cru, sem forma-expressão
   * aninhável — mesmo precedente de dsolve): matchq/match/cases/replace. */
  CMD("matchq", SYM_OP_MATCHQ, 2, 2),
  CMD("match", SYM_OP_MATCH, 2, 2),
  CMD("cases", SYM_OP_CASES, 2, 2),
  CMD("replace", SYM_OP_REPLACE_PAT, 3, 3)
};

#define N_COMMANDS ((int)(sizeof(commands) / sizeof(commands[0])))

/* [REPL-UNIVERSAL] Accessor de varredura da tabela: o guard 'tudo eh expressao' precisa
 * PERCORRER os comandos reais (nao uma copia), senao a regra do dono vira papel moeda.
 * Tabela segue FECHADA: accessor so le. */
unsigned sm_command_count(void) { return (unsigned)N_COMMANDS; }
const char* sm_command_name(unsigned i) {
  return i < (unsigned)N_COMMANDS ? commands[i].name : NULL;
}
/* Aridade da tabela CMD (leitura): o guard de designadores confere que a
 * tabela designadora espelha exatamente estas faixas para nomes de comando. */
unsigned sm_command_arity(unsigned i, unsigned* min_args, unsigned* max_args) {
  if (i >= (unsigned)N_COMMANDS) return 0u;
  *min_args = commands[i].min_args;
  *max_args = commands[i].max_args;
  return 1u;
}

/* [L-TAB] Completion por prefixo (TAB no editor de linha). Fontes, em ordem
 * deterministica e sem duplicatas: verbos de sessao despachados por
 * run_session_cmd, tabela CMD acima, catalogo FECHADO do parser (funcoes)
 * e constantes. Match unico -> devolve o nome completo (o editor insere
 * so o sufixo). Multiplos -> NAO insere palpite: lista todos os candidatos
 * via io.puts (canal de mensagem da sessao) e devolve 0. Nenhum -> 0, sem
 * mensagem. Ligado apenas em sm_session_repl (loop do editor): run_line
 * (scripts/-c/--script) nao ve TAB e nao muda um byte. */
static const char* const completion_verbs[] = {
  "help", "banner", "version", "hist", "vars", "clear", "quit", "exit",
  "assume", "verbose", "format", "precision", "width", "height", "rat"
};
#define N_COMPLETION_VERBS ((int)(sizeof(completion_verbs) / sizeof(completion_verbs[0])))

static bool completion_has_prefix(const char* name, const char* prefix,
                                  unsigned prefix_len) {
  unsigned i;
  if (name == NULL) {
    return false;
  }
  for (i = 0; i < prefix_len; i++) {
    if (name[i] == '\0' || name[i] != prefix[i]) {
      return false;
    }
  }
  return true;
}

static bool completion_already_seen(const char* candidate,
                                    const char* const* seen, unsigned n_seen) {
  unsigned i;
  for (i = 0; i < n_seen; i++) {
    if (sm_streq(seen[i], candidate)) {
      return true;
    }
  }
  return false;
}

static void completion_add(const char** found, unsigned* n_found,
                           const char* name, const char* prefix,
                           unsigned prefix_len) {
  if (!completion_has_prefix(name, prefix, prefix_len)) {
    return;
  }
  if (completion_already_seen(name, found, *n_found)) {
    return; /* ex.: 'diff' vive na tabela CMD e no catalogo: uma so vez */
  }
  if (*n_found >= 256u) {
    return; /* teto do array local: nunca estourar (catalogo atual: < 200) */
  }
  found[*n_found] = name;
  (*n_found)++;
}

static void completion_report_ambiguous(sm_session* s, const char* prefix,
                                       unsigned prefix_len,
                                       const char** found,
                                       unsigned n_found) {
  char pfx[SYM_UI_MAX_LINE];
  char msg[1024];
  sm_buf b;
  unsigned i;
  if (s->io.puts == NULL || prefix_len == 0 || prefix_len >= sizeof(pfx)) {
    return;
  }
  for (i = 0; i < prefix_len; i++) {
    pfx[i] = prefix[i];
  }
  pfx[prefix_len] = '\0';
  sm_buf_init(&b, msg, sizeof(msg));
  sm_buf_puts(&b, "completion: '");
  sm_buf_puts(&b, pfx);
  sm_buf_puts(&b, "' matches multiple names: ");
  for (i = 0; i < n_found; i++) {
    if (i > 0u) {
      sm_buf_puts(&b, ", ");
    }
    sm_buf_puts(&b, found[i]);
  }
  sm_buf_ch(&b, '\n');
  if (sm_buf_ok(&b)) {
    s->io.puts(s->io.user, msg);
    return;
  }
  /* Fallback sem truncamento silencioso: cabecalho + cada candidato numa
   * propria mensagem (o buffer unico de 1024 e folgado para o catalogo
   * atual - prefixo de 1 char casa no maximo ~17 nomes - mas a lista
   * nunca e cortada se o catalogo crescer). */
  s->io.puts(s->io.user, "completion: '");
  s->io.puts(s->io.user, pfx);
  s->io.puts(s->io.user, "' matches multiple names:\n");
  for (i = 0; i < n_found; i++) {
    s->io.puts(s->io.user, found[i]);
    s->io.puts(s->io.user, "\n");
  }
}

static int session_complete_name(sm_session* s, const char* prefix,
                                 unsigned prefix_len, char* replacement,
                                 size_t replacement_cap) {
  const char* found[256]; /* verbos + CMD + catalogo + constantes: < 200 nomes */
  unsigned n_found = 0;
  unsigned i;
  if (s == NULL || prefix == NULL || replacement == NULL || prefix_len == 0u ||
      replacement_cap == 0u) {
    return 0;
  }
  for (i = 0; i < (unsigned)N_COMPLETION_VERBS; i++) {
    completion_add(found, &n_found, completion_verbs[i], prefix, prefix_len);
  }
  for (i = 0; i < (unsigned)N_COMMANDS; i++) {
    completion_add(found, &n_found, commands[i].name, prefix, prefix_len);
  }
  for (i = 0; i < sm_catalog_fn_count(); i++) {
    completion_add(found, &n_found, sm_catalog_fn_name(i), prefix, prefix_len);
  }
  for (i = 0; i < sm_catalog_const_count(); i++) {
    completion_add(found, &n_found, sm_catalog_const_name(i), prefix, prefix_len);
  }
  if (n_found == 0u) {
    return 0; /* sem candidatos: no-op, sem mensagem */
  }
  if (n_found == 1u) {
    if (sm_strlen(found[0]) + 1u > replacement_cap) {
      return 0; /* nao cabe o nome inteiro: sem insercao parcial */
    }
    sm_cpy(replacement, replacement_cap, found[0]);
    return 1;
  }
  completion_report_ambiguous(s, prefix, prefix_len, found, n_found);
  return 0; /* ambiguo: lista publicada, buffer intacto */
}

static int session_complete_hook(void* user, const char* prefix,
                                 unsigned prefix_len, char* replacement,
                                 size_t replacement_cap) {
  return session_complete_name((sm_session*)user, prefix, prefix_len,
                               replacement, replacement_cap);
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

void emit_err(sm_session* s, sm_err_cat cat, unsigned col0, const char* msg) {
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
static void pretty_line(const char* src, char* dst, size_t cap, bool approx, sm_rat_mode rat_mode) {
  size_t n = approx ? sm_render_pretty_approx(src, dst, cap)
                    : sm_render_pretty_rat(src, dst, cap, rat_mode);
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
static void pretty_block(const char* src, char* dst, size_t cap, bool approx, sm_rat_mode rat_mode) {
  const char* p = src;
  size_t w = 0;
  if (cap == 0) {
    return;
  }
  dst[0] = '\0';
  while (*p != '\0') {
    /* Linha de SAÍDA: teto é SYM_UI_MAX_TEXT, não SYM_UI_MAX_LINE (essa é de
     * ENTRADA, 512). Com 256→4096 o pretty de series(1/j^3,j,1,30) caía em
     * fallback verbatim por truncamento do buffer aqui. */
    char line[SYM_UI_MAX_TEXT + 64u];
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
      char raw[SYM_UI_MAX_TEXT + 64u];
      sm_cpy(raw, sizeof(raw), line);
      pretty_line(raw, line, sizeof(line), approx, rat_mode);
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
    /* Texto de resultado APROXIMADO usa o modo decimal 2 casas; exato usa a
     * regra de fracao exata (nunca arredonda). Condicoes sao metadados:
     * sempre modo exato. */
    pretty_block(in->text, tmp, sizeof(tmp), in->approximate, s->ropts.rat_mode);
    sm_cpy(out->text, sizeof(out->text), tmp);
  }
  if (in->conditions[0] != '\0') {
    char tmp[SYM_UI_MAX_TEXT];
    pretty_block(in->conditions, tmp, sizeof(tmp), false, SM_RAT_AUTO);
    sm_cpy(out->conditions, sizeof(out->conditions), tmp);
  }
}


void emit_result(sm_session* s, sm_status st, const sm_result* res) {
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

const char* skip_ws(const char* s) {
  while (*s == ' ' || *s == '\t') {
    s++;
  }
  return s;
}

bool ident_start(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}
bool ident_cont(char c) {
  return ident_start(c) || (c >= '0' && c <= '9');
}

/* Copia o span [src+start, src+end) em dst com NUL. Retorna falso se nao couber. */
bool copy_arg(char* dst, const char* src, unsigned start, unsigned end) {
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
bool split_args(sm_session* s, const char* inner, unsigned inner_len,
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
  /* [EQ/LIST] Chamada de topo 'list(' / 'eval(' não é nome do catálogo do
   * parser, mas é face de comando legítima: o op destino valida o conteúdo
   * (eq tem fallback próprio; demais ops recusam via text_to_expr). Sem
   * isto, eq(grad(...), list(2*x,2*y)) morria aqui antes do motor. */
  if (ctx.err.cat == SYM_ERR_UNKNOWN_NAME &&
      ((text[0] == 'l' && text[1] == 'i' && text[2] == 's' && text[3] == 't' &&
        text[4] == '(') ||
       (text[0] == 'e' && text[1] == 'v' && text[2] == 'a' && text[3] == 'l' &&
        text[4] == '('))) {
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
    /* [PATTERNS-REPL] comandos de padrão: o argv de padrão/template viaja CRU
     * (blanks, `..`, `|`, cabeças arbitrárias não existem na gramática C99);
     * o adaptador valida com seu parser dedicado. Preflight aqui só geraria
     * erro de nome-desconhecido falso — mesmo precedente de dsolve no corpo. */
    const bool raw_pattern_op = (ce->op == SYM_OP_MATCHQ || ce->op == SYM_OP_MATCH ||
                                 ce->op == SYM_OP_CASES || ce->op == SYM_OP_REPLACE_PAT);
    for (i = 0; i < argc; i++) {
      if (raw_pattern_op) continue;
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
    /* [EXPAND-SIMPLIFY] o slot de hipóteses também alimenta a família
     * expand/simplify (simplify/full_simplify/expand/expand_all/factor/
     * refine/power_expand/complex_expand); as demais portas seguem sem slot. */
    const bool assume_op = ce->op == SYM_OP_INTEGRATE || ce->op == SYM_OP_SIMPLIFY ||
                           ce->op == SYM_OP_FULL_SIMPLIFY || ce->op == SYM_OP_EXPAND ||
                           ce->op == SYM_OP_EXPAND_ALL || ce->op == SYM_OP_FACTOR ||
                           ce->op == SYM_OP_REFINE || ce->op == SYM_OP_POWER_EXPAND ||
                           ce->op == SYM_OP_COMPLEX_EXPAND;
    if (s->n_assume > 0u && assume_op) {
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
  } else if (st == SYM_OP_OK && ce->op != SYM_OP_FIX) {
    /* '_' = último resultado bem-sucedido de QUALQUER comando de expressão
     * (lim, taylor, solve, simplify, ...), não só eval/dsolve: a forma
     * PRETTY do resultado (não a fonte nem o dump canônico res.text:
     * `add(mul(...))` não é sintaxe de entrada) é guardada só se reparsear
     * (ex.: `lim(sin(x)/x,x,0)` → `1`; `numv(pi)` → `~3.141593` não reparseia
     * e mantém o '_' anterior). Recusa (st != OK) mantém o '_' anterior.
     * `fix` NÃO sobrescreve '_': a família geral permanece disponível para
     * tentativas seguintes de fix. */
    if (res.text[0] != '\0') {
      char pretty[SYM_UI_MAX_TEXT];
      pretty_block(res.text, pretty, sizeof(pretty), false, SM_RAT_AUTO);
      if (pretty[0] != '\0' && sm_parse(&s->pctx, pretty) != (sm_u16)-1)
        set_last_result(s, pretty);
    }
  }
  return st;
}

/* Valida uma expressao pelo parser do nucleo antes de entregar ao motor
 * (conservador: erro de sintaxe nunca chega ao motor). */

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

/* Portas de recusa nomeada antes do parse: (1) formas N(...)/N[...] (use
 * numv); (2) aplicação IDENT(ident) não-declarada -> dica de declaração;
 * demais formas seguem a mensagem do parser byte-a-byte. */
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
/* Monta o comando interno de declaração/remoção ('!' p/ remoção, nome e
 * variável separados quando há variável) e o despacha; sem variável ou
 * remoção, buffer único basta. */
bool notify_declare(sm_session* s, const char* nm, unsigned len,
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
/* Estágios: (1) scan do nome + localizar '=' simples (não '==');
 * (2) validar nome ('_' reservado, teto, reserved_name); (3) extrair e
 * validar o RHS; (4) localizar/criar o slot e registrar o binding. */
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
  /* Captura de VALOR: vincula a forma PRETTY do resultado avaliado APENAS
   * quando o texto expandido contém uma aplicação D(...) — 'a =
   * D(D(u*x^3,x),u)' captura '3 * x^2', não o nó de derivada não avaliado,
   * que os comandos seguintes expandiam textualmente e recusavam
   * (intg(a*x-b,x) -> <no_verified_primitive>). A forma canônica linear
   * (res.text, ex. 'mul(3,pow(x,2))') NÃO é sintaxe de entrada, por isso
   * passa por pretty_block + round-trip (re-parse e reavaliação devem
   * reproduzir res.text; sem isso, decimais arredondados pela apresentação
   * contaminariam o binding). Nos demais casos mantém o texto JA
   * EXPANDIDO (s->subs), nao o bruto: 'y = x + 1' com x=2 vincula '2 + 1'
   * e mutar x depois nao muda y; :vars segue verbatim. s->subs (<= 2*
   * SYM_UI_MAX_LINE) cabe em slot->expr (SYM_UI_MAX_TEXT). */
  bool has_d_application = false;
  {
    const char* sp = s->subs;
    while (*sp != '\0') {
      if (sp[0] == 'D' && sp[1] == '(') { has_d_application = true; break; }
      sp++;
    }
  }
  if (res.exact && res.text[0] != '\0' && has_d_application) {
    char pretty[SYM_UI_MAX_TEXT];
    pretty_block(res.text, pretty, sizeof(pretty), false, SM_RAT_AUTO);
    /* Round-trip: a forma pretty só é guardada se reparsear E reavaliar
     * reproduzir EXATAMENTE res.text. Sem o round-trip, decimais arredondados
     * pela apresentação (40.816327 -> 40.82) contaminariam o binding. */
    bool round_trips = false;
    if (pretty[0] != '\0' && sm_parse(&s->pctx, pretty) != (sm_u16)-1) {
      const char* argv_p[1] = {pretty};
      sm_result re;
      sm_status st2;
      {
        unsigned zi;
        for (zi = 0u; zi < sizeof(re); zi++) ((char*)&re)[zi] = 0;
      }
      st2 = s->engine->invoke(s->engine->user, SYM_OP_EVAL, argv_p, 1, &re);
      round_trips = st2 == SYM_OP_OK && re.text[0] != '\0' && sm_streq(re.text, res.text);
    }
    if (round_trips) {
      sm_cpy(slot->expr, sizeof(slot->expr), pretty);
    } else {
      sm_cpy(slot->expr, sizeof(slot->expr), s->subs);
    }
    /* (has_d_application só decide se TENTAR a forma pretty; a guarda
     * real é o round-trip, que descarta qualquer forma que não reavalie
     * igual.) */
  } else {
    sm_cpy(slot->expr, sizeof(slot->expr), s->subs);
  }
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
/* [A.6/L-E3 decisao B] Guarda de bytes na entrada da sessao, ANTES de qualquer
 * despacho (comando, ';', padrao cru, atribuicao): byte de controle ou
 * nao-ASCII e recusado com valor em hex e posicao 1-based, no mesmo formato
 * da recusa do parser (parser.c set_err_byte) — sem mapear acentos para ASCII.
 * Tolerados: espaco/tab/CR e um BOM inicial (EF BB BF). Devolve true quando
 * recusou (erro ja emitido); a linha nao e executada nem parcialmente. */
static bool reject_invalid_bytes(sm_session* s, const char* line) {
  unsigned i = 0u;
  if ((unsigned char)line[0] == 0xEFu &&
      (unsigned char)line[1] == 0xBBu && (unsigned char)line[2] == 0xBFu) {
    i = 3u;
  }
  for (; line[i] != '\0'; i++) {
    unsigned char b = (unsigned char)line[i];
    if ((b < 32u && b != '\t' && b != '\r') || b >= 127u) {
      char msg[SYM_UI_MAX_ERRMSG];
      sm_buf buf;
      sm_buf_init(&buf, msg, sizeof(msg));
      sm_buf_puts(&buf, "invalid byte 0x");
      sm_buf_ch(&buf, "0123456789ABCDEF"[b >> 4u]);
      sm_buf_ch(&buf, "0123456789ABCDEF"[b & 15u]);
      sm_buf_puts(&buf, " at column ");
      sm_buf_int(&buf, (long)(i + 1u));
      if (b == 0xCFu && (unsigned char)line[i + 1u] == 0x80u) {
        sm_buf_puts(&buf, ": Greek pi refused; use 'pi'");
      } else if (b < 32u || b == 127u) {
        sm_buf_puts(&buf, ": control byte refused");
      } else {
        sm_buf_puts(&buf, ": non-ASCII byte refused (no accent mapping)");
      }
      msg[buf.len < sizeof(msg) ? buf.len : sizeof(msg) - 1u] = '\0';
      emit_err(s, SYM_ERR_SYNTAX, i, msg);
      return true;
    }
  }
  return false;
}

sm_status sm_session_run_line(sm_session* s, const char* line) {
  unsigned i;
  unsigned seg_start;
  sm_status first_failed = SYM_OP_OK;
  bool any_segment = false;
  if (s == NULL || line == NULL) {
    return SYM_OP_ABORTED;
  }
  if (reject_invalid_bytes(s, line)) {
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
   * comandos (ex.: diff(_,x)). O texto pos-expansao passa a ser a linha viva.
   * [PATTERNS-REPL] EXCECAO: comandos de padrao recebem argv CRU — `_`/`x_` sao
   * blanks do padrao, nao o slot de ultimo resultado; expandir destruiria o
   * padrao (medido: cases(..., x^_) recusava '_ has no value'). */
  bool raw_pattern_cmd = false;
  if (ident_start(p[0])) {
    unsigned ne = 1;
    while (ne < len && ident_cont(p[ne])) ne++;
    const cmd_entry* ce0 = find_command(p, ne);
    if (ce0 != NULL && skip_ws(p + ne)[0] == '(' &&
        (ce0->op == SYM_OP_MATCHQ || ce0->op == SYM_OP_MATCH || ce0->op == SYM_OP_CASES ||
         ce0->op == SYM_OP_REPLACE_PAT))
      raw_pattern_cmd = true;
  }
  if (!raw_pattern_cmd && has_binding_ref(s, p)) {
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
  echo.complete_user = s; /* [L-TAB] TAB completa prefixo via catalogo fechado */
  echo.complete = session_complete_hook;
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
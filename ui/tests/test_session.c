/* test_session.c - sessao completa sobre o MOTOR DE TESTE: rotulos, ausencia,
 * recusa, condicoes visiveis, erros com coluna, comandos de sessao e REPL. */
#include "harness.h"
#include "sym/session.h"
#include "sym/util.h"
#include "test_engine.h"
#include <stdio.h>

typedef struct {
  char lines[32][512];
  int n;
} cap_io_s;

static void cap_puts(void* user, const char* s) {
  cap_io_s* c = (cap_io_s*)user;
  if (c->n < 32) {
    sm_cpy(c->lines[c->n], sizeof(c->lines[c->n]), s);
    /* normaliza: puts pode receber bloco multi-linha; guarda como esta */
  }
  c->n++;
}

static bool has(const cap_io_s* c, const char* needle) {
  int i;
  size_t nl = sm_strlen(needle);
  for (i = 0; i < c->n; i++) {
    if (strstr(c->lines[i], needle) != NULL) {
      (void)nl;
      return true;
    }
  }
  return false;
}

static cap_io_s g_cap;

static sm_session make_session(sm_engine* eng) {
  sm_session s;
  sm_io io;
  memset(&g_cap, 0, sizeof(g_cap));
  io.user = &g_cap;
  io.puts = cap_puts;
  sm_session_init(&s, eng, io);
  return s;
}

static void test_eval_and_labels(void) {
  sm_engine eng;
  sm_session s;
  test_engine_init(&eng);
  s = make_session(&eng);
  sm_session_run_line(&s, "2x");
  HT_CHECK(has(&g_cap, "[exato]"));
  HT_CHECK(has(&g_cap, "2x"));
  sm_session_run_line(&s, "numv(pi)");
  HT_CHECK(has(&g_cap, "[aproximado]"));   /* aproximado rotulado, nunca exato */
  s = make_session(&eng);
  sm_session_run_line(&s, "lim(f,x)");     /* aridade: lim exige 3 args */
  HT_CHECK(has(&g_cap, "erro[aridade]"));
  s = make_session(&eng);
  sm_session_run_line(&s, "treduce(sin(x))");
  HT_CHECK(has(&g_cap, "recusado: operacao nao suportada"));
  s = make_session(&eng);
  sm_session_run_line(&s, "intg(f,x)");
  HT_CHECK(has(&g_cap, "ausente"));        /* ausencia nomeada, nunca 0/vazio */
  HT_CHECK(!has(&g_cap, "[exato] 0"));
}

static void test_solve_conditions_visible(void) {
  sm_engine eng;
  sm_session s;
  test_engine_init(&eng);
  s = make_session(&eng);
  sm_session_run_line(&s, "solve(x^2-1==0,x)");
  HT_CHECK(has(&g_cap, "condicoes:"));
  HT_CHECK(has(&g_cap, "parametro != 0"));  /* hipotese nunca descartada */
  HT_CHECK(has(&g_cap, "resultados:"));
  HT_CHECK(has(&g_cap, "1) x=1"));
  HT_CHECK(has(&g_cap, "2) x=-1"));
}

static void test_equivalence_shortcut(void) {
  sm_engine eng;
  sm_session s;
  test_engine_init(&eng);
  s = make_session(&eng);
  sm_session_run_line(&s, "sin(x)^2 + cos(x)^2 == 1");
  HT_CHECK(has(&g_cap, "<decidido>"));
}

static void test_errors_with_column(void) {
  sm_engine eng;
  sm_session s;
  test_engine_init(&eng);
  s = make_session(&eng);
  sm_session_run_line(&s, "1+");
  HT_CHECK(has(&g_cap, "erro[sintaxe] coluna 3"));
  s = make_session(&eng);
  sm_session_run_line(&s, "(x");
  HT_CHECK(has(&g_cap, "delimitador"));
  HT_CHECK(has(&g_cap, "coluna 3"));
  s = make_session(&eng);
  sm_session_run_line(&s, "foo(x)");
  HT_CHECK(has(&g_cap, "nome-desconhecido"));
  s = make_session(&eng);
  sm_session_run_line(&s, "a := 1");
  HT_CHECK(has(&g_cap, "erro["));           /* ':=' nao suportado => erro claro */
  s = make_session(&eng);
  sm_session_run_line(&s, "diff");
  HT_CHECK(has(&g_cap, "aridade"));
}

static void test_session_commands(void) {
  sm_engine eng;
  sm_session s;
  test_engine_init(&eng);
  s = make_session(&eng);
  sm_session_run_line(&s, "help");
  HT_CHECK(has(&g_cap, "solve"));
  sm_session_run_line(&s, "version");
  HT_CHECK(has(&g_cap, "sm-ui"));
  sm_session_run_line(&s, "format 2d");
  HT_CHECK(s.ropts.mode == SYM_FMT_2D);
  sm_session_run_line(&s, "format linear");
  HT_CHECK(s.ropts.mode == SYM_FMT_LINEAR);
  sm_session_run_line(&s, "width 40");
  HT_CHECK(s.ropts.width == 40);
  sm_session_run_line(&s, "width 99999");
  HT_CHECK(has(&g_cap, "erro["));
  sm_session_run_line(&s, "format xyz");
  HT_CHECK(has(&g_cap, "erro["));
  sm_session_run_line(&s, "quit");
  HT_CHECK(s.quit_requested);
}

static void test_repl(void) {
  sm_engine eng;
  sm_session s;
  static const unsigned char input[] = "2x\r\nquit\r\nnao-executa\r";
  test_engine_init(&eng);
  s = make_session(&eng);
  sm_session_repl(&s, input, sizeof(input) - 1u);
  HT_CHECK(has(&g_cap, "[exato] 2x"));
  HT_CHECK(!has(&g_cap, "nao-executa")); /* quit encerra antes do resto */
  HT_CHECK(s.edit.hist_n >= 1);
}

static void test_unknown_name_suggestions(void) {
  sm_engine eng;
  sm_session s;
  test_engine_init(&eng);
  s = make_session(&eng);
  sm_session_run_line(&s, "sine(x)"); /* dist(sine,sin)=1 */
  HT_CHECK(has(&g_cap, "nome-desconhecido"));
  HT_CHECK(has(&g_cap, "did you mean 'sin'?"));
  s = make_session(&eng);
  sm_session_run_line(&s, "cox(x)");   /* dist(cox,cos)=1, candidato unico */
  HT_CHECK(has(&g_cap, "did you mean 'cos'?"));
  s = make_session(&eng);
  sm_session_run_line(&s, "foo(x)");   /* nada proximo no catalogo: sem palpite */
  HT_CHECK(has(&g_cap, "nome-desconhecido"));
  HT_CHECK(!has(&g_cap, "did you mean"));
  s = make_session(&eng);
  sm_session_run_line(&s, "add(x,y)"); /* dump-prefixo: mensagem do parser intacta */
  HT_CHECK(has(&g_cap, "use explicit '*' for products"));
}

static void test_multiline_continuation(void) {
  sm_engine eng;
  sm_session s;
  test_engine_init(&eng);

  /* caso 1: parenteses atravessam linhas -> executa UMA vez, com prompt */
  {
    static const unsigned char in1[] = "(1+2\r\n*3)\r\nquit\r\n";
    s = make_session(&eng);
    sm_session_repl(&s, in1, sizeof(in1) - 1u);
    HT_CHECK(has(&g_cap, SYM_UI_CONT_PROMPT)); /* prompt de continuacao impresso */
    HT_CHECK(has(&g_cap, "[exato] (1+2 *3)")); /* join com espaco, eval unico */
    HT_CHECK(!s.in_cont && s.acc_len == 0);    /* estado limpo apos fechar */
  }
  /* caso 2: EOF com delimitador aberto = erro honesto nomeado */
  {
    static const unsigned char in2[] = "sin(x\r\n";
    s = make_session(&eng);
    sm_session_repl(&s, in2, sizeof(in2) - 1u);
    sm_session_eof(&s);
    HT_CHECK(has(&g_cap, "erro[delimitador]"));
    HT_CHECK(has(&g_cap, "end of input with '(' still open"));
    HT_CHECK(has(&g_cap, "column 4")); /* 'x' abre em col 1-based? sin(x -> '(' col 4 */
  }
  /* caso 3: run_line direto permanece ESTRITO (contrato de linha unica) */
  {
    s = make_session(&eng);
    sm_session_run_line(&s, "(x");
    HT_CHECK(has(&g_cap, "erro[delimitador]"));
    HT_CHECK(!s.in_cont);
  }
  /* caso 4: fechante sobrando nao vira continuacao (erro estrito imediato) */
  {
    static const unsigned char in4[] = "x)\r\nquit\r\n";
    s = make_session(&eng);
    sm_session_repl(&s, in4, sizeof(in4) - 1u);
    HT_CHECK(has(&g_cap, "erro[sintaxe]"));
    HT_CHECK(!has(&g_cap, SYM_UI_CONT_PROMPT));
  }
  /* caso 5: limite de acumulacao produce erro [tamanho], nunca truncamento */
  {
    size_t i;
    size_t n = 0;
    static unsigned char big[2200];
    s = make_session(&eng);
    big[n++] = '(';
    for (i = 0; i < 3u * SYM_UI_CONT_MAX_LEN; i++) {
      big[n++] = (i % 97u == 96u) ? '\r' : 'a';
    }
    sm_session_repl(&s, big, n);
    HT_CHECK(has(&g_cap, "erro[tamanho]"));
  }
}

int main(void) {
  HT_RUN(test_eval_and_labels);
  HT_RUN(test_solve_conditions_visible);
  HT_RUN(test_equivalence_shortcut);
  HT_RUN(test_errors_with_column);
  HT_RUN(test_unknown_name_suggestions);
  HT_RUN(test_multiline_continuation);
  HT_RUN(test_session_commands);
  HT_RUN(test_repl);
  return HT_SUMMARY();
}
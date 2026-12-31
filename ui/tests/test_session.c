/* test_session.c - sessao completa sobre o MOTOR DE TESTE: rotulos, ausencia,
 * recusa, condicoes visiveis, erros com coluna, comandos de sessao e REPL. */
#include "harness.h"
#include "sym/session.h"
#include "sym/util.h"
#include "test_engine.h"
#include <stdio.h>

typedef struct {
  /* [ASSUME] 64 blocos: um 'assume' imprime cabecalho + N itens e o teste de capacidade emite ~44;
   * com 32 o bloco do erro final simplesmente nao cabia na captura (o produto estava correto — medido
   * no binario: 'erro[tamanho] coluna 8'). Alargar a captura, nao o produto. */
  char lines[64][1024];
  int n;
} cap_io_s;

static void cap_puts(void* user, const char* s) {
  cap_io_s* c = (cap_io_s*)user;
  if (c->n < 64) {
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
  sm_session_run_line(&s, "srt(x)");   /* dist(srt,sqrt)=1: falta 'q' */
  HT_CHECK(has(&g_cap, "nome-desconhecido"));
  HT_CHECK(has(&g_cap, "did you mean 'sqrt'?"));
  s = make_session(&eng);
  sm_session_run_line(&s, "snh(x)");   /* dist(snh,sinh)=1: falta 'i' */
  HT_CHECK(has(&g_cap, "nome-desconhecido"));
  HT_CHECK(has(&g_cap, "did you mean 'sinh'?"));
  s = make_session(&eng);
  sm_session_run_line(&s, "foo(x)");   /* nada proximo no catalogo: sem palpite */
  HT_CHECK(has(&g_cap, "nome-desconhecido"));
  HT_CHECK(!has(&g_cap, "did you mean"));
  s = make_session(&eng);
  sm_session_run_line(&s, "add(x,y)"); /* dump-prefixo: mensagem do parser intacta */
  HT_CHECK(has(&g_cap, "use explicit '*' for products"));
}

/* [COPY-ARG-BOUNDARY] copy_arg aceita span de 511 bytes (511+1 <= SYM_UI_MAX_LINE
 * = 512) e recusa 512 (512+1 = 513 > 512). Exercido via split_args: o primeiro
 * argumento de diff() e um identificador puro de 'a's (preflight de nome nu passa
 * sem parse; o motor de teste responde TECO-diff), logo a fronteira observada e
 * a do copy_arg, nao a de outra validacao. */
static void test_copy_arg_boundary(void) {
  sm_engine eng;
  sm_session s;
  static char line[640];
  size_t n;
  unsigned len;
  test_engine_init(&eng);
  for (len = 511u; len <= 512u; len++) {
    n = 0;
    line[n++] = 'd'; line[n++] = 'i'; line[n++] = 'f'; line[n++] = 'f'; line[n++] = '(';
    for (size_t i = 0; i < len; i++) line[n++] = 'a';
    line[n++] = ','; line[n++] = 'x'; line[n++] = ')'; line[n] = '\0';
    s = make_session(&eng);
    sm_session_run_line(&s, line);
    if (len == 511u) {
      HT_CHECK(has(&g_cap, "TECO-diff"));
      HT_CHECK(!has(&g_cap, "argument too long"));
      HT_CHECK(!has(&g_cap, "erro[tamanho]"));
    } else {
      HT_CHECK(has(&g_cap, "erro[tamanho]"));
      HT_CHECK(has(&g_cap, "argument too long"));
      HT_CHECK(!has(&g_cap, "TECO-diff"));
    }
  }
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
    /* [ASAN-FIX] Tamanho derivado do que o laco escreve: 1 byte do '(' inicial + 3 x limite de
     * acumulacao + NUL. O valor literal 2200 era MENOR que 1 + 3*SYM_UI_CONT_MAX_LEN (3073) e o
     * estouro passava silencioso em todo compilador ate o AddressSanitizer reportar
     * global-buffer-overflow WRITE of size 1 logo apos 'big'. Bug do teste, nao do produto. */
    static unsigned char big[2u + 3u * SYM_UI_CONT_MAX_LEN];
    s = make_session(&eng);
    big[n++] = '(';
    for (i = 0; i < 3u * SYM_UI_CONT_MAX_LEN; i++) {
      big[n++] = (i % 97u == 96u) ? '\r' : 'a';
    }
    sm_session_repl(&s, big, n);
    HT_CHECK(has(&g_cap, "erro[tamanho]"));
  }
}

static void test_session_variables(void) {
  sm_engine eng;
  sm_session s;
  test_engine_init(&eng);

  /* atribuicao persiste e referencia posterior funciona */
  s = make_session(&eng);
  sm_session_run_line(&s, "a = x+1");
  HT_CHECK(has(&g_cap, "[exato]"));           /* RHS avaliada e apresentada */
  HT_CHECK(s.n_vars == 1u);
  sm_session_run_line(&s, "a*2");
  HT_CHECK(has(&g_cap, "[exato] (x+1)*2"));   /* expansao parentizada segura */
  sm_session_run_line(&s, "vars");
  HT_CHECK(has(&g_cap, "a = x+1"));

  /* '_' = ultimo resultado avaliavel, reutilizavel */
  s = make_session(&eng);
  sm_session_run_line(&s, "2x");
  sm_session_run_line(&s, "_ + 1");
  HT_CHECK(has(&g_cap, "[exato] (2x) + 1")); /* espacos da linha sao preservados */
  sm_session_run_line(&s, "eval(3y)");        /* eval tambem preenche '_' */
  sm_session_run_line(&s, "_*2");
  HT_CHECK(has(&g_cap, "[exato] (3y)*2"));

  /* '_' sem valor anterior = erro nomeado, nunca palpite */
  s = make_session(&eng);
  sm_session_run_line(&s, "_ + 1");
  HT_CHECK(has(&g_cap, "nome-desconhecido"));
  HT_CHECK(has(&g_cap, "has no value yet"));

  /* colisao com catalogo/comando = recusa NOMEADA */
  s = make_session(&eng);
  sm_session_run_line(&s, "sin = 2");
  HT_CHECK(has(&g_cap, "reserved name 'sin'"));
  sm_session_run_line(&s, "pi = 3");
  HT_CHECK(has(&g_cap, "reserved name 'pi'"));
  sm_session_run_line(&s, "solve = 1");
  HT_CHECK(has(&g_cap, "reserved name 'solve'"));
  sm_session_run_line(&s, "_ = 5");
  HT_CHECK(has(&g_cap, "reserved for the last-result slot"));
  HT_CHECK(s.n_vars == 0u); /* nada foi vinculado nas recusas */

  /* '==' continua sendo equivalencia, nao atribuicao */
  s = make_session(&eng);
  sm_session_run_line(&s, "x == x");
  HT_CHECK(has(&g_cap, "<decidido>"));
  HT_CHECK(s.n_vars == 0u);

  /* [REPL-UNIVERSAL] Antes desta linha, 'RHS com sintaxe de COMANDO' era recusado como
   * nome-desconhecido. A diretriz do dono ('tudo eh expressao') muda a premissa de proposito:
   * todo comando tem contraparte-expressao avaliavel, logo RHS como 'treduce(...)' AGORA vincula.
   * O que continua recusado é nome realmente fora do catalogo fechado. */
  s = make_session(&eng);
  sm_session_run_line(&s, "q = treduce(sin(x))");
  HT_CHECK(s.n_vars == 1u && !has(&g_cap, "nome-desconhecido"));
  s = make_session(&eng);
  sm_session_run_line(&s, "q = banana(3)");
  HT_CHECK(has(&g_cap, "nome-desconhecido"));
  HT_CHECK(s.n_vars == 0u);

  /* clear limpa bindings; lista vazia fala que esta vazia */
  s = make_session(&eng);
  sm_session_run_line(&s, "b = 7");
  sm_session_run_line(&s, "clear");
  HT_CHECK(s.n_vars == 0u && !s.have_last);
  sm_session_run_line(&s, "vars");
  HT_CHECK(has(&g_cap, "sem bindings"));

  /* identificores maiores nao colidem com bindings curtos (token maximal) */
  s = make_session(&eng);
  sm_session_run_line(&s, "ab = 4");
  sm_session_run_line(&s, "abc + ab"); /* 'abc' livre; apenas 'ab' expande */
  HT_CHECK(has(&g_cap, "[exato] abc + (4)"));

  /* encadeamento pleno: b referencia a, a referencia x — resolucao recursiva */
  s = make_session(&eng);
  sm_session_run_line(&s, "a = x^2");
  sm_session_run_line(&s, "b = a+1");
  sm_session_run_line(&s, "eval(b)");
  HT_CHECK(has(&g_cap, "[exato] ((x^2)+1)"));

  /* ciclo p<-q<-p: recusa NOMEADA, nunca aninhamento infinito */
  s = make_session(&eng);
  sm_session_run_line(&s, "q = p");   /* 'p' ainda livre: valido como simbolo */
  sm_session_run_line(&s, "p = q+1"); /* agora p->q+1 e q->p formam ciclo */
  sm_session_run_line(&s, "p*2");
  HT_CHECK(has(&g_cap, "circular variable binding"));
}

static void test_hist_command(void) {
  sm_engine eng;
  sm_session s;
  static const unsigned char input[] = "a+1\r\nb+2\r\nhist\r\nquit\r\n";
  test_engine_init(&eng);
  s = make_session(&eng);
  sm_session_repl(&s, input, sizeof(input) - 1u);
  HT_CHECK(has(&g_cap, "1) a+1")); /* numeracao atual do ring */
  HT_CHECK(has(&g_cap, "2) b+2"));
  /* hist vazio fala que esta vazio */
  s = make_session(&eng);
  sm_session_run_line(&s, "hist");
  HT_CHECK(has(&g_cap, "historico vazio"));
}

static void test_colon_command_forms(void) {
  sm_engine eng;
  sm_session s;
  test_engine_init(&eng);
  s = make_session(&eng);
  sm_session_run_line(&s, ":help");
  HT_CHECK(has(&g_cap, "diff(sin(x),x)"));    /* exemplos por familia */
  HT_CHECK(has(&g_cap, "arctan"));            /* funcoes do catalogo confirmado */
  sm_session_run_line(&s, ":quit");
  HT_CHECK(s.quit_requested);
  s = make_session(&eng);
  sm_session_run_line(&s, ":foo");
  HT_CHECK(has(&g_cap, "unknown session command 'foo'"));
  s = make_session(&eng);
  sm_session_run_line(&s, ":");
  HT_CHECK(has(&g_cap, "expects a session command"));
  /* formas sem dois-pontos seguem funcionando (compatibilidade) */
  s = make_session(&eng);
  sm_session_run_line(&s, "help");
  HT_CHECK(has(&g_cap, "solve"));
}

static void test_banner(void) {
  sm_engine eng;
  sm_session s;
  char buf[192];
  test_engine_init(&eng);
  s = make_session(&eng);
  sm_banner(buf, sizeof(buf));
  HT_CHECK(strstr(buf, "sm-ui 0.1") != NULL);
  /* Contagem do catalogo fechado: mudou quando o dono arbitrou duas adicoes -
   * D(f,x[,n]) (derivada formal para a rota de EDO) e ln (alias de log); e novamente em
   * [repl-universal-expr fase-calculo] com diff/intg/lim/series — as operações públicas da lib
   * ganham FORMA-EXPRESSAO (diretriz 'tudo eh expressao'); e em [SOLVAL] com solve/at (guardar a
   * saída de um solve e aplicá-la a uma função); e em [FASE-ALGEBRAICA] com as dez faces de
   * normalização/numérica/substitute); e em [FASE-NUMÉRICA] com a ilha numérica (roots/find_root/
   * n_sum/n_product/n_integrate/optimize); e em [SPRINT-1/F1 LINALG-CROSS] com a geometria de
   * vetores (cross/norm_sq/norm/angle_cos/project_onto — forma-expressão sobre listas literais);
   * e em [SPRINT-1/F2 PARITY] com parity/classify_continuity_at (vereditos-átomo P-E/P-F).
   * e em [HYP-ALIAS] com coth/sech/csch (aliases definicionais do calc-cot-sech, lib 6b3b786).
   * e em [SPRINT-2] com analyze_rational/recurrence (faces REPL de F2/F3 — atualização
   * PROPOSITAIS deste lote: 50→52 funcs, comentário abaixo).
   * e em [UI-FACEMAT/gap7] + [SQRT-ALIAS] com det/dot/matmul/inverse/transpose/sqrt
   * (núcleo matricial + alias definicional — atualização PROPOSITAIS deste lote: 52→58 funcs;
   * sem CMDs novos).
   * e em [UI-R1/MULTIVAR] com grad/jac/hess/divergence/curl/scalar_curl/
   * classify_critical_point (faces REPL das 8 portas do SPRINT-1 lib — vector_ops.hpp;
   * atualização PROPOSITAIS deste lote: 58→65 funcs; sem CMDs novos).
   * e em [UIW/G4] com 'numeric' — alias LONGO append-only de numv (repl_evolution_spec
   * §5-alt-1, padrão [LN-ALIAS]); atualização PROPOSITAIS deste lote: 65→66 funcs.
   * e em [AUDIT-a9/TAYLOR-FACE] com 'taylor' — face-alias de series em torno de 0
   * (gap a9 da auditoria REPL; sem CMD novo); atualização PROPOSITAIS deste lote: 66→67 funcs.
   * e em [AUDIT-a11/FACES-CX] com 'conj'/'abs_c' — faces de complexos exatos em Q(i)
   * (gap a11 da auditoria REPL; sem CMD novo); atualização PROPOSITAIS deste lote: 67→69 funcs.
   * e em [WORKFLOW-399] com 'vadd'/'vsub' — soma/diferença de vetores (entidade
   * Vector, não aritmética de List); atualização PROPOSITAIS deste lote: 69→71 funcs.
   * e em [EXPAND-SIMPLIFY] com a família expand/simplify + 'piecewise' (9 nomes);
   * atualização PROPOSITAIS deste lote: 71→80 funcs.
   * e em [REDUCE] com 'reduce' (1 nome); atualização PROPOSITAIS deste lote: 80→81 funcs.
   * [SUM-PROD] sum/product (2 nomes): atualização PROPOSITAIS deste lote: 81→83 funcs.
   * O pin fixa o numero ATUAL;
   * qualquer outra adicao ao catalogo tem de atualiza-lo aqui de proposito,
   * nunca por regeneracao silenciosa.
   * ATUALIZADO (golden defasado, classe C de docs/gaps.md): o catalogo
   * cresceu de 86 para 123 funcs com as ondas de faces (eigen/LP, EDO
   * especiais, etc.) e para 124 com a face seguinte; o numero e lido de
   * sm_catalog_fn_count(). Com 'fix' (fix_constants post-hoc): 124->125.
   * [ARCTANH] inversas hiperbólicas arcsinh/arccosh/arctanh no parser: 125->128.
   * [LOG2/CBRT] ci, log2, log10, cbrt, nthroot no parser: 128->133. */
  /* [APPROX-UNC] approx(valor, eps): 173->174 funcs.
   * [FACTOR-COMPLEX] factor_complex no catalogo: 174->175 funcs. */
  HT_CHECK(strstr(buf, "175 funcs") != NULL);
  HT_CHECK(strstr(buf, "3 consts") != NULL);
  HT_CHECK(strstr(buf, ":help") != NULL);
  /* overflow devolve apresentacao vazia, nunca truncamento/lixo */
  sm_banner(buf, 8u);
  HT_CHECK(buf[0] == '\0');
  sm_session_run_line(&s, "banner");
  HT_CHECK(has(&g_cap, "sm-ui 0.1"));
  sm_session_run_line(&s, ":banner");
  HT_CHECK(has(&g_cap, "catalogo confirmado"));
}

static void test_c_style_source(void) {
  static char frags[8][SYM_UI_MAX_LINE];
  sm_engine eng;
  sm_session s;
  int n;
  test_engine_init(&eng);

  /* divisor: ';' e quebras no nivel zero separam; dentro de delimitadores,
   * a quebra vira espaco (fragmento continua completo). */
  n = sm_split_instructions("a = 1 ; b\nsin(x,\n2)", frags, 8);
  HT_CHECK(n == 3);
  HT_CHECK_STR(frags[0], "a = 1");     /* bordas aparadas pelo divisor */
  HT_CHECK_STR(frags[1], "b");
  HT_CHECK_STR(frags[2], "sin(x, 2)"); /* quebra interna -> espaco */
  /* separador final nao cria fragmento vazio extra */
  n = sm_split_instructions("quit;", frags, 8);
  HT_CHECK(n == 1 && strcmp(frags[0], "quit") == 0);
  /* limites nomeados, nunca truncamento */
  HT_CHECK(sm_split_instructions("a;b;c;d", frags, 2) == -1);
  {
    static char big[2 * SYM_UI_MAX_LINE];
    size_t i;
    for (i = 0; i + 1 < sizeof(big); i++) {
      big[i] = 'x';
    }
    big[sizeof(big) - 1] = '\0';
    HT_CHECK(sm_split_instructions(big, frags, 8) == -2);
  }

  /* simulacao do loop do host -c: multiplas instrucoes compartilham a mesma
   * sessao (bindings persistem entre fragmentos; erro conta como falha). */
  s = make_session(&eng);
  n = sm_split_instructions("2x ; a = x^2 ; _ + 1 ; 1+", frags, 8);
  HT_CHECK(n == 4);
  {
    int failed_total = 0;
    int i;
    for (i = 0; i < n; i++) {
      sm_status st = sm_session_run_line(&s, frags[i]);
      if (st != SYM_OP_OK && st != SYM_OP_ABSENT) {
        failed_total++;
      }
    }
    HT_CHECK(failed_total == 1);            /* apenas o fragmento mal-formado */
    HT_CHECK(s.n_vars == 1u);               /* binding atravessou fragmentos */
    HT_CHECK(has(&g_cap, "[exato] (2x) + 1")); /* '_' visivel no frag. seguinte */
    HT_CHECK(has(&g_cap, "erro[sintaxe]"));  /* formato de erro existente mantido */
  }
}

/* [CONT-ABORT] Ctrl+C aborta a continuacao: sem isso a sessao nao tem saida e as
 * linhas seguintes viram texto mudo (bug reportado pelo dono sobre 1d27f98: digito x=1,
 * aperto enter, nada acontece - depois de um '(' solto). Pins: o abort imprime aviso,
 * limpa o estado e devolve a sessao ao uso normal; fora de continuacao o byte 0x03
 * mantem a semantics anterior (limpa a linha, nao encerra a sessao). */
#define SM_T_ETX 3u
#define SM_T_CR 0x0Du
#define SM_T_LF 0x0Au

static void sm_t_push(unsigned char* seq, size_t* n, const char* text) {
  while (*text != '\0') {
    seq[(*n)++] = (unsigned char)*text++;
  }
}

static void test_ctrl_c_cancels_continuation(void) {
  sm_engine eng;
  sm_session s;
  unsigned char seq[64];
  size_t n;
  test_engine_init(&eng);

  /* caso 1: abre '(' -> ETX descarta -> a linha seguinte AVALIA (antes era engolida) */
  {
    n = 0;
    sm_t_push(seq, &n, "(");
    seq[n++] = SM_T_CR;
    seq[n++] = (unsigned char)SM_T_ETX;
    sm_t_push(seq, &n, "x=1");
    seq[n++] = SM_T_CR;
    sm_t_push(seq, &n, "quit");
    seq[n++] = SM_T_CR;
    s = make_session(&eng);
    sm_session_repl(&s, seq, n);
    HT_CHECK(has(&g_cap, "cancelado: acumulacao descartada")); /* abort visivel */
    HT_CHECK(!s.in_cont && s.acc_len == 0);                    /* estado limpo */
    HT_CHECK(s.n_vars == 1u);                                 /* x=1 avaliou de verdade */
  }
  /* caso 2: apos o abort, comando de sessao volta a funcionar (tambem era engolido) */
  {
    n = 0;
    sm_t_push(seq, &n, "[");
    seq[n++] = SM_T_CR;
    seq[n++] = (unsigned char)SM_T_ETX;
    sm_t_push(seq, &n, ":vars");
    seq[n++] = SM_T_CR;
    s = make_session(&eng);
    sm_session_repl(&s, seq, n);
    HT_CHECK(has(&g_cap, "bindings de sessao")); /* :vars executou, nao virou texto */
  }
  /* caso 3: EOF logo apos o abort NAO produz erro [delimitador] (nada ficou aberto) */
  {
    n = 0;
    sm_t_push(seq, &n, "(");
    seq[n++] = SM_T_CR;
    seq[n++] = (unsigned char)SM_T_ETX;
    s = make_session(&eng);
    sm_session_repl(&s, seq, n);
    sm_session_eof(&s);
    HT_CHECK(!has(&g_cap, "erro[delimitador]"));
  }
  /* caso 4: NAO-REGRESSAO - a continuacao multilinha normal continua funcionando */
  {
    n = 0;
    sm_t_push(seq, &n, "(1+2");
    seq[n++] = SM_T_CR;
    seq[n++] = SM_T_LF;
    sm_t_push(seq, &n, "*3)");
    seq[n++] = SM_T_CR;
    s = make_session(&eng);
    sm_session_repl(&s, seq, n);
    HT_CHECK(has(&g_cap, SYM_UI_CONT_PROMPT));
    HT_CHECK(has(&g_cap, "[exato] (1+2 *3)"));
  }
  /* caso 5: ETX fora de continuacao mantem a semantics do editor de linha */
  {
    n = 0;
    sm_t_push(seq, &n, "1+");
    seq[n++] = (unsigned char)SM_T_ETX;
    sm_t_push(seq, &n, "2");
    seq[n++] = SM_T_CR;
    s = make_session(&eng);
    sm_session_repl(&s, seq, n);
    HT_CHECK(has(&g_cap, "[exato] 2"));   /* linha reiniciada, nao somada */
    HT_CHECK(!has(&g_cap, "cancelado"));  /* abort so na continuacao */
    HT_CHECK(!s.quit_requested);          /* sessao continua viva */
  }
}
/* [ECHO-CHANNEL] Pin do canal de eco: com o terminal ja desenhando a digitacao, a sessao suprime o
 * proprio eco de INSERCAO (era ele que repetia a linha no ENTER) e mantem tudo que nao é repeticao.
 * O padrao continua echo_external = false, entao os pins historicos nao mudam um byte.
 *
 * Contagem, nao presenca: o motor de teste devolve em EVAL exatamente o texto recebido, logo a
 * expressao aparece na saida MESMO sem eco — presence so provaria que algo foi impresso. Medido:
 * sem mute '2+2' aparece duas vezes (eco + resultado do motor); com mute, uma unica vez. */
static unsigned cap_count(const char* needle) {
  unsigned hits = 0;
  int i;
  size_t nl = sm_strlen(needle);
  for (i = 0; i < g_cap.n; i++) {
    const char* line = g_cap.lines[i];
    size_t li = 0;
    while (li < sizeof(g_cap.lines[0])) {
      const char* found = strstr(line + li, needle);
      if (found == NULL) {
        break;
      }
      hits++;
      li += (size_t)(found - line) + nl;
    }
  }
  return hits;
}

static void test_echo_channel_suppresses_insertion_only(void) {
  sm_engine eng;
  sm_session s;
  /* A engine PRECISA ser inicializada antes de virar handle da sessao: passar &eng cru faria
   * sm_session_init guardar ponteiro para lixo e o primeiro invoke viraria acesso invalido
   * (medido: SIGSEGV dentro de make_session, gdb apontando endereco negativo). */
  test_engine_init(&eng);

  /* caso 1: padrao (hospede silencioso) -> eco integral preservado: linha impressa DUAS vezes */
  {
    static const unsigned char in[] = "1+1\r";
    s = make_session(&eng);
    sm_session_repl(&s, in, sizeof(in) - 1u);
    HT_CHECK(cap_count("1+1") >= 2u);
    HT_CHECK(has(&g_cap, "[exato]"));
  }
  /* caso 2: terminal com echo ligado -> insercao nao se repete; resultado continua saindo */
  {
    static const unsigned char in[] = "2+2\r";
    s = make_session(&eng);
    s.echo_external = true;
    sm_session_repl(&s, in, sizeof(in) - 1u);
    HT_CHECK(cap_count("2+2") == 1u); /* apenas o resultado do motor, sem o eco duplicado */
    HT_CHECK(has(&g_cap, "[exato]"));
  }
  /* caso 3: com echo externo LIGADO, redesenho de historico continua emitindo (nao é repeticao). */
  {
    unsigned char seq[64];
    size_t n = 0;
    s = make_session(&eng);
    s.echo_external = true;
    seq[n++] = '7'; seq[n++] = '\r';                  /* entra no historico */
    seq[n++] = 0x1B; seq[n++] = '['; seq[n++] = 'A';  /* ESC [ A : nav_up -> redraw */
    sm_session_repl(&s, seq, n);
    HT_CHECK(has(&g_cap, "7")); /* o redraw do historico sobrevive ao canal mudo */
  }
}

/* [ASSUME] Pin de comando: declaracao, listagem, ausencia nomeada, limpeza e recusa por sintaxe.
 * Registra tambem o contrato de transporte: sem hipoteses o argv nao muda UM bit (as portas que nao
 * aceitam Assumptions recebem exatamente o argc antigo). */
static void test_assume_command(void) {
  sm_engine eng;
  sm_session s;
  test_engine_init(&eng);

  /* caso 1: ausencia e nomeada desde o comeco */
  {
    s = make_session(&eng);
    sm_session_run_line(&s, "assume");
    HT_CHECK(has(&g_cap, "nenhuma declarada"));
    HT_CHECK(s.n_assume == 0u);
  }
  /* caso 2: declara, lista, e persiste entre linhas */
  {
    s = make_session(&eng);
    sm_session_run_line(&s, "assume a > 0");
    HT_CHECK(s.n_assume == 1u);
    HT_CHECK(has(&g_cap, "hipoteses:"));
    HT_CHECK(has(&g_cap, "a > 0"));
    sm_session_run_line(&s, "assume b != 0");
    HT_CHECK(s.n_assume == 2u);
    sm_session_run_line(&s, "assume");
    HT_CHECK(has(&g_cap, "b != 0")); /* estado visivel sem comando extra */
  }
  /* caso 3: clear limpa e diz que limpou */
  {
    s = make_session(&eng);
    sm_session_run_line(&s, "assume a > 0");
    sm_session_run_line(&s, "assume clear");
    HT_CHECK(s.n_assume == 0u);
    HT_CHECK(has(&g_cap, "hipoteses limpas"));
    HT_CHECK(has(&g_cap, "nenhuma declarada"));
  }
  /* caso 4: sintaxe invalida e recusada COM coluna — nunca aceita em silencio */
  {
    s = make_session(&eng);
    sm_session_run_line(&s, "assume a");
    HT_CHECK(has(&g_cap, "erro[sintaxe]"));
    HT_CHECK(s.n_assume == 0u);
    s = make_session(&eng);
    sm_session_run_line(&s, "assume a ~ 0");
    HT_CHECK(has(&g_cap, "erro[sintaxe]"));
    s = make_session(&eng);
    sm_session_run_line(&s, "assume a > 0 sobrando");
    HT_CHECK(has(&g_cap, "erro[sintaxe]"));
    HT_CHECK(s.n_assume == 0u);
  }
  /* caso 4b: ESPACOS sao OPCIONAIS em volta do operador — 'a>0', 'a >0', 'a> 0' e 'a !=0' sao a
   * mesma declaracao. A versao anterior exigia espaco antes do operador e recusava 'a> 0' (medido na
   * tela do dono), rigidez que nao protegia nada. */
  {
    static const char* forms[] = {"assume a>0", "assume b >0", "assume c> 0", "assume d!=0"};
    unsigned f;
    s = make_session(&eng);
    for (f = 0; f < sizeof(forms) / sizeof(forms[0]); f++) {
      sm_session_run_line(&s, forms[f]);
      HT_CHECK(s.n_assume == f + 1u);
    }
    HT_CHECK(!has(&g_cap, "erro[sintaxe]"));
  }
  /* caso 4b2: '=' NAO é vocabulário de hipótese, mas a recusa precisa APONTAR a forma correta. Medido:
   * 'a=9' na sessao ja fixa o valor (binding) e intg(1/(x*x+a),x) passa a publicar 1/3*arctan(1/3*x)+C;
   * repetir a lista de operadores deixaria o usuario procurando de novo. */
  {
    sm_engine eng_eq;
    sm_session s_eq;
    test_engine_init(&eng_eq);
    s_eq = make_session(&eng_eq);
    sm_session_run_line(&s_eq, "assume a=1");
    HT_CHECK(has(&g_cap, "'=' fixes a value"));
    HT_CHECK(has(&g_cap, "use 'a = 1'"));
    HT_CHECK(s_eq.n_assume == 0u);                 /* nada declarado por uma recusa */
    s_eq = make_session(&eng_eq);
    sm_session_run_line(&s_eq, "assume a==1");
    HT_CHECK(has(&g_cap, "'=' fixes a value"));
    /* '!=' continua sendo vocabulario: o detector nao pode confundi-lo com '=' simples */
    s_eq = make_session(&eng_eq);
    sm_session_run_line(&s_eq, "assume b!=0");
    HT_CHECK(!has(&g_cap, "erro[sintaxe]"));
    HT_CHECK(s_eq.n_assume == 1u);
  }
  /* caso 4c: o que continua rigoroso — nome invalido e texto sobrando depois da hipotese */
  {
    s = make_session(&eng);
    sm_session_run_line(&s, "assume 1abc > 0");
    HT_CHECK(has(&g_cap, "left side must be a name"));
    HT_CHECK(s.n_assume == 0u);
    s = make_session(&eng);
    sm_session_run_line(&s, "assume e > 0 1");
    HT_CHECK(has(&g_cap, "unexpected trailing text"));
    s = make_session(&eng);
    sm_session_run_line(&s, "assume d >= 0");
    HT_CHECK(has(&g_cap, "erro[sintaxe]")); /* '>=' nao é vocabulário desta fatia */
    HT_CHECK(s.n_assume == 0u);
  }
  /* caso 4d: O QUE VIAJA ATÉ O MOTOR. Espiao do motor de teste registra argc e o ultimo slot; sem isto
   * um teste so veria a resposta fixa e nunca o transporte. Medido antes da correção: duas hipóteses
   * serializavam como "a >0b ;!=0" (operador lido sem pular espaco; separador no lugar errado) e o
   * adaptador recusava com 'entrada invalida' sem relacao com o que foi digitado. */
  {
    sm_engine spy_eng;
    sm_session sp;
    test_engine_init(&spy_eng);
    test_spec_reset();
    sp = make_session(&spy_eng);
    sm_session_run_line(&sp, "assume a>0");
    sm_session_run_line(&sp, "assume b !=0");
    sm_session_run_line(&sp, "intg(1/(x*x+a),x)");
    HT_CHECK(t_integrate_calls == 1);
    HT_CHECK(t_last_argc == 3);                       /* f, x e o slot extra de hipoteses */
    HT_CHECK(strcmp(t_last_spec, "a>0;b!=0") == 0);   /* spec normalizada, separador ';', sem espacos */

    /* Sem hipótese declarada NÃO existe slot extra: argc permanece o contrato antigo. */
    test_spec_reset();
    sp = make_session(&spy_eng);
    sm_session_run_line(&sp, "intg(1/(x*x+a),x)");
    HT_CHECK(t_last_argc == 2);
    HT_CHECK(t_last_spec[0] == '\0');

    /* Face definida + hipótese: o slot continua sendo o ÚLTIMO argv (contrato documentado). */
    test_spec_reset();
    sp = make_session(&spy_eng);
    sm_session_run_line(&sp, "assume c<7");
    sm_session_run_line(&sp, "intg(1/x,x,a,b)");
    HT_CHECK(t_last_argc == 5);
    HT_CHECK(strcmp(t_last_spec, "c<7") == 0);
  }
  /* caso 6: ARGUMENTOS de chamada passam pela mesma gramatica da linha. Antes, um nome fora do
   * catalogo dentro de solve(...) escapava como recusa generica do motor ('entrada invalida'); agora a
   * sessao responde com a categoria certa, coluna e sugestao quando existe candidato proximo. */
  {
    sm_engine eng_pf;
    sm_session s_pf;
    test_engine_init(&eng_pf);
    s_pf = make_session(&eng_pf);
    sm_session_run_line(&s_pf, "solve(sinng(x)==0,x)");
    HT_CHECK(has(&g_cap, "nome-desconhecido"));
    HT_CHECK(has(&g_cap, "(sin)"));            /* sugestao por distancia de edicao */
    s_pf = make_session(&eng_pf);
    sm_session_run_line(&s_pf, "solve(1/(2*x+1==0,x)");   /* delimitador aberto: diagnóstio proprio */
    HT_CHECK(has(&g_cap, "erro["));
    /* argumento bem formado segue o caminho normal (chegou ao motor) */
    s_pf = make_session(&eng_pf);
    sm_session_run_line(&s_pf, "intg(1/x,x)");
    HT_CHECK(!has(&g_cap, "erro[sintaxe]"));
  }
  /* caso 5: capacidade estourada produce erro [tamanho], nunca substituicao silenciosa */
  {
    char line[64];
    unsigned i;
    s = make_session(&eng);
    for (i = 0; i < SYM_UI_MAX_ASSUMPTIONS; i++) {
      snprintf(line, sizeof(line), "assume v%u > 0", i);
      sm_session_run_line(&s, line);
    }
    HT_CHECK(s.n_assume == SYM_UI_MAX_ASSUMPTIONS);
    sm_session_run_line(&s, "assume extra > 0");
    HT_CHECK(s.n_assume == SYM_UI_MAX_ASSUMPTIONS); /* nao cresceu */
    HT_CHECK(has(&g_cap, "erro[tamanho]"));
  }
  /* caso 6: cada lado cabe em SYM_UI_ASSUME_TERM_LEN, mas "nome op rhs"
   * combinado estoura o slot guardado: recusa nomeada [tamanho] e nada é
   * registrado/truncado (antes o buffer local term estourava). */
  {
    char line[256];
    s = make_session(&eng);
    snprintf(line, sizeof(line), "assume %63s > %63s", "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", "111111111111111111111111111111111111111111111111111111111111111");
    sm_session_run_line(&s, line);
    HT_CHECK(s.n_assume == 0u);
    HT_CHECK(has(&g_cap, "erro[tamanho]"));
  }
}
/* [L-TAB] Completion por prefixo no loop do editor (sm_session_repl): match
 * unico insere so o sufixo; ambiguo NAO insere palpite e lista candidatos
 * via io.puts; sem candidato / prefixo vazio / meio do token: no-op. */
static void test_repl_completion_unique(void) {
  sm_engine eng;
  sm_session s;
  test_engine_init(&eng);
  {
    static const unsigned char in[] = "dif\t";
    s = make_session(&eng);
    sm_session_repl(&s, in, sizeof(in) - 1u);
    HT_CHECK_STR(s.edit.buf, "diff");
    HT_CHECK(s.edit.pos == 4);
    HT_CHECK(!has(&g_cap, "completion:")); /* unico: silencio, sem lista */
  }
  {
    static const unsigned char in[] = "gam\t";
    s = make_session(&eng);
    sm_session_repl(&s, in, sizeof(in) - 1u);
    HT_CHECK_STR(s.edit.buf, "gamma");
  }
  {
    static const unsigned char in[] = "hel\t"; /* verbo de sessao */
    s = make_session(&eng);
    sm_session_repl(&s, in, sizeof(in) - 1u);
    HT_CHECK_STR(s.edit.buf, "help");
  }
  {
    static const unsigned char in[] = "eval(dif\t"; /* token apos '(' */
    s = make_session(&eng);
    sm_session_repl(&s, in, sizeof(in) - 1u);
    HT_CHECK_STR(s.edit.buf, "eval(diff");
    HT_CHECK(s.edit.pos == 9);
  }
  {
    static const unsigned char in[] = "gamma\t"; /* ja exato e unico: no-op */
    s = make_session(&eng);
    sm_session_repl(&s, in, sizeof(in) - 1u);
    HT_CHECK_STR(s.edit.buf, "gamma");
    HT_CHECK(!has(&g_cap, "completion:"));
  }
}

static void test_repl_completion_ambiguous_lists_candidates(void) {
  sm_engine eng;
  sm_session s;
  test_engine_init(&eng);
  {
    static const unsigned char in[] = "si\t";
    s = make_session(&eng);
    sm_session_repl(&s, in, sizeof(in) - 1u);
    HT_CHECK_STR(s.edit.buf, "si"); /* buffer intacto: nenhum palpite */
    HT_CHECK(s.edit.pos == 2);
    HT_CHECK(has(&g_cap,
                 "completion: 'si' matches multiple names: simplify, sin, sinh, "
                 "sign, si\n"));
  }
  {
    static const unsigned char in[] = "d\t";
    s = make_session(&eng);
    sm_session_repl(&s, in, sizeof(in) - 1u);
    HT_CHECK_STR(s.edit.buf, "d");
    /* comandos primeiro (diff/dsolve), depois catalogo, cada nome uma vez */
    HT_CHECK(has(&g_cap,
                 "completion: 'd' matches multiple names: diff, dsolve, det, dot, "
                 "divergence, denominator, degree\n"));
  }
  {
    static const unsigned char in[] = "pi\t"; /* piecewise* + constante pi */
    s = make_session(&eng);
    sm_session_repl(&s, in, sizeof(in) - 1u);
    HT_CHECK_STR(s.edit.buf, "pi");
    HT_CHECK(has(&g_cap,
                 "completion: 'pi' matches multiple names: piecewise_expand, "
                 "piecewise, pi\n"));
  }
  {
    static const unsigned char in[] = "ver\t"; /* version + verbose */
    s = make_session(&eng);
    sm_session_repl(&s, in, sizeof(in) - 1u);
    HT_CHECK_STR(s.edit.buf, "ver");
    HT_CHECK(has(&g_cap,
                 "completion: 'ver' matches multiple names: version, verbose\n"));
  }
}

static void test_repl_completion_no_candidate_empty_mid_token(void) {
  sm_engine eng;
  sm_session s;
  test_engine_init(&eng);
  {
    static const unsigned char in[] = "zz\t";
    s = make_session(&eng);
    sm_session_repl(&s, in, sizeof(in) - 1u);
    HT_CHECK_STR(s.edit.buf, "zz");
    HT_CHECK(!has(&g_cap, "completion:"));
  }
  {
    static const unsigned char in[] = "\t";
    s = make_session(&eng);
    sm_session_repl(&s, in, sizeof(in) - 1u);
    HT_CHECK_STR(s.edit.buf, "");
    HT_CHECK(!has(&g_cap, "completion:"));
  }
  {
    static const unsigned char in[] = "diff\x1b[D\x1b[D\t";
    s = make_session(&eng);
    sm_session_repl(&s, in, sizeof(in) - 1u);
    HT_CHECK_STR(s.edit.buf, "diff");
    HT_CHECK(s.edit.pos == 2); /* meio do token: cursor preservado */
    HT_CHECK(!has(&g_cap, "completion:"));
  }
}

static void test_repl_completion_then_enter_executes(void) {
  sm_engine eng;
  sm_session s;
  static const unsigned char in[] = "dif\t(x^2,x)\rquit\r";
  test_engine_init(&eng);
  s = make_session(&eng);
  sm_session_repl(&s, in, sizeof(in) - 1u);
  HT_CHECK(has(&g_cap, "TECO-diff")); /* linha completada foi executada */
  HT_CHECK(s.quit_requested);
}

/* [A.6/L-E3 decisao B] Sessao/REPL recusam byte de controle ou nao-ASCII
 * indicando valor e posicao 1-based — nunca descartam em silencio (o pi
 * descartado avaliava '+1' como 1). Tab/CR/BOM inicial sao tolerados e o
 * pi grego sugere 'pi'; acento nao e mapeado para ASCII. */
static void test_invalid_bytes_refused(void) {
  sm_engine eng;
  sm_session s;
  test_engine_init(&eng);
  s = make_session(&eng);
  sm_session_run_line(&s, "x\x01+1");
  HT_CHECK(has(&g_cap, "erro[sintaxe] coluna 2"));
  HT_CHECK(has(&g_cap, "invalid byte 0x01 at column 2: control byte refused"));
  HT_CHECK(!has(&g_cap, "[exato]"));
  s = make_session(&eng);
  sm_session_run_line(&s, "e\xc3\xa9"); /* 'é': nao vira 'e' (constante de Euler) */
  HT_CHECK(has(&g_cap, "erro[sintaxe] coluna 2"));
  HT_CHECK(has(&g_cap,
               "invalid byte 0xC3 at column 2: non-ASCII byte refused (no accent mapping)"));
  HT_CHECK(!has(&g_cap, "[exato]"));
  s = make_session(&eng);
  sm_session_run_line(&s, "\xcf\x80+1"); /* pi grego: nao avalia '+1' como 1 */
  HT_CHECK(has(&g_cap, "erro[sintaxe] coluna 1"));
  HT_CHECK(has(&g_cap, "invalid byte 0xCF at column 1: Greek pi refused; use 'pi'"));
  HT_CHECK(!has(&g_cap, "[exato]"));
  /* tolerados: tab, CR e BOM inicial */
  s = make_session(&eng);
  sm_session_run_line(&s, "\t2x\r");
  HT_CHECK(has(&g_cap, "[exato]"));
  HT_CHECK(!has(&g_cap, "erro["));
  s = make_session(&eng);
  sm_session_run_line(&s, "\xef\xbb\xbf" "2x");
  HT_CHECK(has(&g_cap, "[exato]"));
  HT_CHECK(!has(&g_cap, "erro["));
  /* via REPL (editor de linha): bytes nao-ASCII nao sao descartados antes do parser */
  s = make_session(&eng);
  {
    static const unsigned char in[] = "\xcf\x80+1\r";
    sm_session_repl(&s, in, sizeof(in) - 1u);
  }
  HT_CHECK(has(&g_cap, "erro[sintaxe] coluna 1"));
  HT_CHECK(has(&g_cap, "use 'pi'"));
  HT_CHECK(!has(&g_cap, "[exato] 1"));
}

int main(void) {
  HT_RUN(test_invalid_bytes_refused);
  HT_RUN(test_eval_and_labels);
  HT_RUN(test_solve_conditions_visible);
  HT_RUN(test_equivalence_shortcut);
  HT_RUN(test_errors_with_column);
  HT_RUN(test_unknown_name_suggestions);
  HT_RUN(test_copy_arg_boundary);
  HT_RUN(test_multiline_continuation);
  HT_RUN(test_session_variables);
  HT_RUN(test_hist_command);
  HT_RUN(test_colon_command_forms);
  HT_RUN(test_banner);
  HT_RUN(test_c_style_source);
  HT_RUN(test_session_commands);
  HT_RUN(test_repl);
  HT_RUN(test_ctrl_c_cancels_continuation);
  HT_RUN(test_echo_channel_suppresses_insertion_only);
  HT_RUN(test_assume_command);
  HT_RUN(test_repl_completion_unique);
  HT_RUN(test_repl_completion_ambiguous_lists_candidates);
  HT_RUN(test_repl_completion_no_candidate_empty_mid_token);
  HT_RUN(test_repl_completion_then_enter_executes);
  return HT_SUMMARY();
}
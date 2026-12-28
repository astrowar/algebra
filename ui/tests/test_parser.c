/* test_parser.c - tabela entrada -> arvore esperada (via forma linear canonica
 * escrita A MAO e revisada) + teste negativo para toda regra gramatical. */
#include "harness.h"
#include "sym/parser.h"
#include "sym/render.h"
#include <stdio.h>

static void expect_linear(const char* src, const char* want) {
  sm_parse_ctx ctx;
  sm_u16 root;
  char buf[256];
  memset(&ctx, 0, sizeof(ctx));
  root = sm_parse(&ctx, src);
  if (root == (sm_u16)-1) {
    ht_failures++;
    printf("FAIL parse [%s]: %s (col %d)\n", src, ctx.err.msg, (int)ctx.err.col);
    return;
  }
  sm_render_linear(&ctx, root, buf, sizeof(buf));
  HT_CHECK_STR(buf, want);
}

static void expect_err(const char* src, sm_err_cat cat, int col) {
  sm_parse_ctx ctx;
  sm_u16 root;
  memset(&ctx, 0, sizeof(ctx));
  root = sm_parse(&ctx, src);
  HT_CHECK(root == (sm_u16)-1);
  HT_CHECK((int)ctx.err.cat == (int)cat);
  if (col >= 0) {
    HT_CHECK((int)ctx.err.col == col);
  }
}

static void test_precedence(void) {
  expect_linear("1+2*3", "1+2*3");            /* mul antes de add */
  expect_linear("(1+2)*3", "(1+2)*3");
  expect_linear("2*3+4", "2*3+4");
  expect_linear("-x^2", "-x^2");               /* -(x^2) */
  expect_linear("(-x)^2", "(-x)^2");
  expect_linear("2^3^2", "2^3^2");             /* pow associa a direita */
  expect_linear("(2^3)^2", "(2^3)^2");         /* agrupamento explicito preservado */
  expect_linear("a-b-c", "a-b-c");             /* esquerda */
  expect_linear("a-(b-c)", "a-(b-c)");
  expect_linear("a/b/c", "a/b/c");
  expect_linear("a/(b/c)", "a/(b/c)");
  expect_linear("x^-2", "x^(-2)");
}

static void test_factorial_postfix(void) {
  expect_linear("5!", "5!");
  expect_linear("(x+1)!", "(x+1)!");
  expect_linear("3!^2", "3!^2");      /* postfix mais forte que '^': (3!)^2 */
  expect_linear("2^3!", "2^3!");      /* expoente recebe o postfix: 2^(3!) */
  expect_linear("(x^2)!", "(x^2)!");  /* parênteses preservam a base composta */
  expect_linear("3!!", "3!!");        /* (3!)! — postfix encadeável */
  expect_linear("2*3!", "2*3!");
}

static void test_implicit_mul(void) {
  expect_linear("2x", "2*x");
  expect_linear("2(x+1)", "2*(x+1)");
  expect_linear("x y", "x*y");
  expect_linear("(x+1)(x-1)", "(x+1)*(x-1)");
  expect_linear("[1][2]", "[1]*[2]");
  expect_linear("pi(x+1)", "pi*(x+1)");        /* constante != funcao */
  expect_linear("sin(x)cos(x)", "sin(x)*cos(x)");
}

static void test_numbers(void) {
  expect_linear("42", "42");
  expect_linear("1.5", "1.5");
  expect_linear("1e3", "1e3");
  expect_linear("1E-3", "1E-3");
  expect_linear("3/4", "3/4");                 /* fracao literal = divisao */
  expect_err(".5", SYM_ERR_SYNTAX, 1);         /* digito antes do ponto obrigatorio */
  expect_err("1.", SYM_ERR_SYNTAX, 1);
  expect_err("1e", SYM_ERR_SYNTAX, 1);
  expect_err("1e+", SYM_ERR_SYNTAX, 1);
  /* Expoente mal formado: 'e' sem digito (nem com sinal) e ponto sem digito a
   * direita sao erro de sintaxe na coluna do numeral, nao um nome ou produto. */
  expect_err("1ex", SYM_ERR_SYNTAX, 1);
  expect_err("1.x", SYM_ERR_SYNTAX, 1);
  expect_err("1.+2", SYM_ERR_SYNTAX, 1);
}

/* [EXPONENT-COUNT] '1e3+2' fixa a contagem de tokens/nos: o numeral com
 * expoente e UM token/nó NUM (span inteiro), nao '1' + nome 'e3'. */
static void test_number_exponent_token_node_counts(void) {
  sm_parse_ctx ctx;
  sm_u16 root;
  char buf[256];
  memset(&ctx, 0, sizeof(ctx));
  root = sm_parse(&ctx, "1e3+2");
  HT_CHECK(root != (sm_u16)-1);
  HT_CHECK((int)ctx.err.cat == (int)SYM_ERR_NONE);
  HT_CHECK(ctx.n_toks == 4u);   /* NUM '1e3', '+', NUM '2', fim */
  HT_CHECK(ctx.n_nodes == 3u);  /* dois NUM + um ADD */
  HT_CHECK(ctx.n_kids == 2u);   /* os dois filhos do ADD */
  if (root != (sm_u16)-1) {
    sm_render_linear(&ctx, root, buf, sizeof(buf));
    HT_CHECK_STR(buf, "1e3+2");
  }
}

static void expect_err_msg(const char* src, sm_err_cat cat, int col, const char* needle) {
  sm_parse_ctx ctx;
  sm_u16 root;
  memset(&ctx, 0, sizeof(ctx));
  root = sm_parse(&ctx, src);
  HT_CHECK(root == (sm_u16)-1);
  HT_CHECK((int)ctx.err.cat == (int)cat);
  if (col >= 0) {
    HT_CHECK((int)ctx.err.col == col);
  }
  HT_CHECK(strstr(ctx.err.msg, needle) != NULL);
}

/* [DELIM-MSG] O erro de delimitador aberto aponta ONDE abriu ('opened at
 * column 1' para os tres casos), nao apenas a coluna do EOF. */
static void test_delim_opened_at_column_message(void) {
  expect_err_msg("(x", SYM_ERR_DELIM, 3, "missing closing ')' (opened at column 1)");
  expect_err_msg("[x", SYM_ERR_DELIM, 3, "missing closing ']' (opened at column 1)");
  expect_err_msg("sin(x", SYM_ERR_DELIM, 6, "missing closing ')' (opened at column 1)");
}

/* [MUL-NODE-LIMIT] Multiplicacao implicita: 150 'x' separados por espaco
 * geram 150 nos SYM + 149 nos MUL = 299 > SYM_UI_MAX_NODES (256), estourando
 * o limite de nos (nao de tokens: 151 <= SYM_UI_MAX_TOKENS). Controle: 100
 * 'x' cabem (199 nos) e analisam. */
static void test_implicit_mul_node_limit(void) {
  static char line[400];
  sm_parse_ctx ctx;
  size_t n;
  unsigned i;
  n = 0;
  for (i = 0; i < 100u; i++) {
    if (i) line[n++] = ' ';
    line[n++] = 'x';
  }
  line[n] = '\0';
  memset(&ctx, 0, sizeof(ctx));
  HT_CHECK(sm_parse(&ctx, line) != (sm_u16)-1);
  HT_CHECK(ctx.n_nodes == 199u); /* 100 SYM + 99 MUL */
  n = 0;
  for (i = 0; i < 150u; i++) {
    if (i) line[n++] = ' ';
    line[n++] = 'x';
  }
  line[n] = '\0';
  memset(&ctx, 0, sizeof(ctx));
  HT_CHECK(sm_parse(&ctx, line) == (sm_u16)-1);
  HT_CHECK((int)ctx.err.cat == (int)SYM_ERR_SIZE);
  HT_CHECK(strstr(ctx.err.msg, "expression too large (node/child limit)") != NULL);
  HT_CHECK(ctx.n_nodes == SYM_UI_MAX_NODES); /* recusado no teto, sem ultrapassar */
  HT_CHECK(ctx.n_toks <= SYM_UI_MAX_TOKENS);
}

static void test_names(void) {
  expect_linear("x", "x");
  expect_linear("pi", "pi");
  expect_linear("sin(x)", "sin(x)");
  expect_linear("pi(e+1)", "pi*(e+1)");
  expect_err("arctan2(x,y)", SYM_ERR_UNKNOWN_NAME, 1); /* fora do catalogo: erro claro */
  expect_err("foo(x)", SYM_ERR_UNKNOWN_NAME, 1);   /* nome desconhecido aplicado */
  expect_err("cbrt(8)", SYM_ERR_UNKNOWN_NAME, 1);  /* fora do catalogo; sqrt ERA o exemplo canônico
                                                     * desta linha até [SQRT-ALIAS] trazê-lo para dentro
                                                     * (gap b9 audit) — troca proposital, não silenciosa */
}

static void test_delims(void) {
  expect_err("(x", SYM_ERR_DELIM, 3);   /* erro no EOF; mensagem diz onde abriu */
  expect_err("[x", SYM_ERR_DELIM, 3);
  expect_err("f2(x", SYM_ERR_DELIM, 5); /* falta ')' antes do nome desconhecido importar */
  expect_err("sin(x]", SYM_ERR_DELIM, 6);
  expect_err("x)", SYM_ERR_SYNTAX, 2);
  expect_err("[]", SYM_ERR_SYNTAX, 2);   /* lista vazia proibida */
  expect_err("{x}", SYM_ERR_SYNTAX, 1);  /* chaves nao sao suportadas */
}

static void test_eq_and_lists(void) {
  expect_linear("x^2-1==0", "x^2-1==0");
  expect_linear("[1,2,3]", "[1,2,3]");
  expect_linear("[1,[2,3]]", "[1,[2,3]]");
  expect_linear("sin(a,b)", "sin(a,b)");
  expect_err("a=b", SYM_ERR_SYNTAX, 2);   /* '=' sozinho pede '==' */
  expect_err("[1,]", SYM_ERR_SYNTAX, -1); /* vírgula final proibida */
}

/* [DESIG-FASE1/spec §1] Desigualdades infix: os quatro operadores no nível cmp, roundtrip
 * linear e um operador por linha (encadeamento continua recusado — mesma disciplina do '=='). */
static void test_desig_relacionais_infix(void) {
  expect_linear("a<b", "a<b");
  expect_linear("a>b", "a>b");
  expect_linear("a<=b", "a<=b");
  expect_linear("a>=b", "a>=b");
  expect_linear("2*k+1 > 0", "2*k+1>0");        /* espaço ao redor do operador é ruído */
  expect_linear("-x <= 1/2", "-x<=1/2");   /* unário com desigualdade */
  expect_err("a<b<c", SYM_ERR_SYNTAX, 4);       /* encadeamento: trailing após o 1º relacional */
}

static void test_limits(void) {
  char deep[SYM_UI_MAX_DEPTH * 2 + 8];
  sm_parse_ctx ctx;
  memset(deep, '(', (size_t)SYM_UI_MAX_DEPTH + 2u);
  deep[SYM_UI_MAX_DEPTH + 2] = 'x';
  deep[SYM_UI_MAX_DEPTH + 3] = '\0';
  memset(&ctx, 0, sizeof(ctx));
  HT_CHECK(sm_parse(&ctx, deep) == (sm_u16)-1);
  HT_CHECK((int)ctx.err.cat == (int)SYM_ERR_DEPTH);
  /* Fronteira exata de SYM_UI_MAX_DEPTH: MAX parênteses balanceados aceitam
   * (ctx.depth == MAX); MAX+1 recusam com SYM_ERR_DEPTH. Antes a checagem
   * comparava o máximo já visto antes de registrar d e aceitava MAX+1. */
  {
    char bal[SYM_UI_MAX_DEPTH * 2 + 2];
    size_t w = 0;
    unsigned k;
    for (k = 0; k < SYM_UI_MAX_DEPTH; k++) bal[w++] = '(';
    bal[w++] = 'x';
    for (k = 0; k < SYM_UI_MAX_DEPTH; k++) bal[w++] = ')';
    bal[w] = '\0';
    memset(&ctx, 0, sizeof(ctx));
    HT_CHECK(sm_parse(&ctx, bal) != (sm_u16)-1);
    HT_CHECK(ctx.depth == (sm_u16)SYM_UI_MAX_DEPTH);
    memset(deep, '(', (size_t)SYM_UI_MAX_DEPTH + 1u);
    deep[SYM_UI_MAX_DEPTH + 1] = 'x';
    deep[SYM_UI_MAX_DEPTH + 2] = '\0';
    memset(&ctx, 0, sizeof(ctx));
    HT_CHECK(sm_parse(&ctx, deep) == (sm_u16)-1);
    HT_CHECK((int)ctx.err.cat == (int)SYM_ERR_DEPTH);
  }
  /* Cadeia de '-' unário conta para a profundidade: MAX aceita, MAX+1
   * recusa com SYM_ERR_DEPTH (parse_unary não registrava d). */
  {
    char chain[SYM_UI_MAX_DEPTH + 3];
    memset(chain, '-', (size_t)SYM_UI_MAX_DEPTH);
    chain[SYM_UI_MAX_DEPTH] = 'x';
    chain[SYM_UI_MAX_DEPTH + 1] = '\0';
    memset(&ctx, 0, sizeof(ctx));
    HT_CHECK(sm_parse(&ctx, chain) != (sm_u16)-1);
    memset(chain, '-', (size_t)SYM_UI_MAX_DEPTH + 1u);
    chain[SYM_UI_MAX_DEPTH + 1] = 'x';
    chain[SYM_UI_MAX_DEPTH + 2] = '\0';
    memset(&ctx, 0, sizeof(ctx));
    HT_CHECK(sm_parse(&ctx, chain) == (sm_u16)-1);
    HT_CHECK((int)ctx.err.cat == (int)SYM_ERR_DEPTH);
  }
  /* linha longa demais: tokens acima do limite */
  {
    static char big[2 * (SYM_UI_MAX_TOKENS + 8) + 4];
    size_t n = 0;
    size_t j;
    for (j = 0; j < SYM_UI_MAX_TOKENS + 8; j++) {
      big[n++] = '1';
      big[n++] = '+';
    }
    big[n++] = '2';
    big[n++] = '\0';
    memset(&ctx, 0, sizeof(ctx));
    HT_CHECK(sm_parse(&ctx, big) == (sm_u16)-1);
    HT_CHECK((int)ctx.err.cat == (int)SYM_ERR_SIZE);
  }
}

static void test_roundtrip_idempotent(void) {
  static const char* corpus[] = {
    "1+2*3", "-x^2", "2^3^2", "a-(b-c)", "a/(b/c)", "2*x", "2*(x+1)",
    "x*y", "(x+1)*(x-1)", "pi*(x+1)", "x^(-2)", "sin(a,b)", "[1,[2,3]]",
    "x^2-1==0", "1.5e-3", "-(x+1)", "a*b/c", "sin(x)^2", "-2*-3",
    "q-(-p)", "((a+b))*c", "x+-y"
  };
  size_t k;
  for (k = 0; k < sizeof(corpus) / sizeof(corpus[0]); k++) {
    sm_parse_ctx a, b;
    sm_u16 ra, rb;
    char l1[256], l2[256];
    memset(&a, 0, sizeof(a));
    memset(&b, 0, sizeof(b));
    ra = sm_parse(&a, corpus[k]);
    HT_CHECK(ra != (sm_u16)-1);
    if (ra == (sm_u16)-1) {
      continue;
    }
    sm_render_linear(&a, ra, l1, sizeof(l1));
    rb = sm_parse(&b, l1);
    HT_CHECK(rb != (sm_u16)-1);
    if (rb == (sm_u16)-1) {
      printf("  reparse falhou para [%s] -> [%s]\n", corpus[k], l1);
      continue;
    }
    sm_render_linear(&b, rb, l2, sizeof(l2));
    HT_CHECK_STR(l1, l2); /* idempotencia de texto */
    HT_CHECK(sm_ast_equal(&a, ra, &b, rb)); /* mesma arvore apos ida-e-volta */
  }
}

/* SHC-175: diagnostico-HONESTO-de-capacidade — 17o arg/17o item excede o limite de 16 e deve
 * reportar SYM_ERR_SIZE com mensagem-da-causa-real; o caminho-genérico antigo devolvia -1 sem
 * fail() publicando SYM_ERR_SYNTAX 'trailing input after expression' (recusa-honesta, diagnóstico-
 * QUE-MENTE — medido pelo auditor c31 + reproduzido pré-fix por este executor). Pins-irmãos
 * intactos: 16 OK; mesma recusa p/ 18; drift-zero no resto = suíte existente + probe isolado. */
static void check_capacity_counts(const char* open_tok, const char* close_tok,
                                  const char* cause_token) {
  static char line[512];
  for (int count = 16; count <= 18; count++) {
    sm_parse_ctx ctx;
    size_t n = (size_t)snprintf(line, sizeof(line), "%s", open_tok);
    size_t j;
    for (j = 0; j < (size_t)count; j++) {
      if (j) line[n++] = ',';
      line[n++] = 'x';
    }
    line[n++] = close_tok[0];
    line[n] = '\0';
    memset(&ctx, 0, sizeof(ctx));
    sm_u16 root = sm_parse(&ctx, line);
    if (count < 17) {
      HT_CHECK(root != (sm_u16)-1);
      continue;
    }
    HT_CHECK(root == (sm_u16)-1);
    HT_CHECK((int)ctx.err.cat == (int)SYM_ERR_SIZE);
    HT_CHECK(strstr(ctx.err.msg, cause_token) != NULL);
  }
}

/* --- [PREP-mesa SHC-173/174] Pins esperado-falhar-ate-arbitragem (camada UI) --------------------
 * Fontes: evidence/briefs/reports/shc_cycle_031_input_layer_map.md §Técnicas-1/2. TODOS os formatos
 * abaixo foram REPRODUZIDOS por mim antes da escrita (§7: probe-puro-C + driver-real do adapter
 * com SMU_BUILD_ADAPTER=ON em build não-invasivo evidence/exec-prep; saídas em evidence/exec-prep/).
 * Convenção-casa (precedente kClusterDefinedLandado/ba34044): flag constexpr-like por cartão;
 * enquanto a arbitragem DEC-49-Q1/Q2/Q3 pendente, o suite fica VERDE — o que é Medido-Hoje é
 * pinado-duro (drift-visível) e o desejado-pós-arbitragem imprime PENDENTE sem fingir cobertura.
 * Flip = trocar a macro 0→1 no commit-da-arbitragem (o bloco LANDADO vira assert-duro).
 */
#define SMU_PREP_SHC173_LANDADO 0   /* 1 quando a arbitragem DEC-49-Q2 landear */
#define SMU_PREP_SHC174_LANDADO 1   /* LANDEDO: arbitragem do dono = SEM big decimal exato;
                                       canal posicional (qualifier + coluna em conditions) aterrissou
                                       na conversao; evidencia fim-a-fim no corpus 359. */

static int ht_pendentes_registrados = 0;   /* limitações registradas ≠ cobertura fingida */

/* Formas MEDIDAS-HOJE (§7 reproduzido com probe-puro-C + driver-real do adapter em build
 * não-invasivo evidence/exec-prep): "sin x"→"sin*x", "abs -3"→"abs-3", "log 10"→"log*10" (produto-
 * símbolo SILENCIOSO via implicit-mul; cadeia-end-to-end medida: diff("sin x","x")→"sin"); zero
 * testes pinneavam bare-catalog-name pré-isso (varredura c31 confirmada por grep). SHC-174: parser
 * aceita QUALQUER digit-string com echo byte-idêntico ("2147483648"/99-dígitos OK-no-parser); a
 * RECUSA-anônima vive ABAIXO desta camada, na conversão do adapter ("recusado: entrada invalida
 * para esta operacao" SEM motivo nem coluna — op_eval descarta err_cat; fronteira ±2^31 da
 * plataforma vs bignum-nativo-da-lib = reach-gap DEC-49-Q1/Q3). Limitação registrada honestamente:
 * o estágio-de-conversão é inobservável nestes binários puros-C (adapter opcional fora do linkage).
 */
static sm_u16 prep_parse_and_render(const char* src, char* buf, size_t cap,
                                    sm_parse_ctx* ctx) {
  memset(ctx, 0, sizeof(*ctx));
  sm_u16 root = sm_parse(ctx, src);
  if (root != (sm_u16)-1) sm_render_linear(ctx, root, buf, cap);
  return root;
}

static void prep_shc173_bare_catalog_names(void) {
  static const char* casos[] = {"sin x", "abs -3", "log 10"};
  static const char* silenciosas_hoje[] = {"sin*x", "abs-3", "log*10"};
  size_t i;
  for (i = 0; i < sizeof(casos) / sizeof(casos[0]); i++) {
    sm_parse_ctx ctx;
    char buf[128];
    sm_u16 root = prep_parse_and_render(casos[i], buf, sizeof(buf), &ctx);
#if SMU_PREP_SHC173_LANDADO
    /* Propriedade COMUM aos vencedores: recusa-nomeada OU forma ≠ produto-silencioso. */
    if (root == (sm_u16)-1) continue;
    HT_CHECK(strstr(buf, "(") != NULL);   /* LANDADO: forma publicada ≠ produto-silencioso */
#else
    if (root == (sm_u16)-1) {
      printf("  PENDENTE-SHC-173 (%s): recusado no parse — drift p/ vencedor-recusa?\n", casos[i]);
      ht_pendentes_registrados++;
      continue;
    }
    /* MEDIDO-HOJE (§7): produto-símbolo silencioso — drift-fica-visível-aqui quando Q2 landear. */
    HT_CHECK(strcmp(buf, silenciosas_hoje[i]) == 0);
    printf("  PENDENTE-SHC-173 [%s→'%s']: HOJE=silencioso; flip=recusa-diagnosticada OU"
           " extensão-de-gramática conforme arbitragem DEC-49-Q2 (limitação registrada)\n",
           casos[i], buf);
    ht_pendentes_registrados++;
#endif
  }
}

static void prep_shc174_inteiros_grandes_no_texto(void) {
  static const char* gigantes[] = {"2147483648", "99999999999999999999"};
  size_t i;
  for (i = 0; i < sizeof(gigantes) / sizeof(gigantes[0]); i++) {
    sm_parse_ctx ctx;
    char buf[128];
    sm_u16 root = prep_parse_and_render(gigantes[i], buf, sizeof(buf), &ctx);
#if SMU_PREP_SHC174_LANDADO
    HT_CHECK(root != (sm_u16)-1 && strcmp(buf, gigantes[i]) == 0);   /* LANDADO: Q1/Q3 aterrissam */
#else
    HT_CHECK(root != (sm_u16)-1);   /* MEDIDO-HOJE: parser aceita além de LONG_MAX */
    /* MEDIDO-HOJE (§7): echo byte-idêntico; a recusa-anônima vive na conversão (limitação). */
    HT_CHECK(strcmp(buf, gigantes[i]) == 0);
    printf("  PENDENTE-SHC-174 [%s]: recusa-sem-motivo/coluna hoje na conversão (driver-real"
           " medido); flip=bigdecimal-exato OU canal-de-motivo-posicional (DEC-49-Q1/Q3 —"
           " verificação-aterrissa-na-etapa-de-conversão)\n", gigantes[i]);
    ht_pendentes_registrados++;
#endif
  }
}

/* [A.6/L-E3 decisao B] Bytes de controle e nao-ASCII sao RECUSADOS indicando
 * valor (hex) e posicao 1-based — nunca descartados em silencio nem mapeados
 * para ASCII (acento -> letra poderia virar outra constante, ex. 'e').
 * Tolerados: tab, CR e um BOM inicial; BOM fora do inicio e recusado. */
static void test_invalid_bytes_refused(void) {
  /* controle: valor + coluna 1-based (byte offset + 1) */
  expect_err_msg("x\x01+1", SYM_ERR_SYNTAX, 2,
                 "invalid byte 0x01 at column 2: control byte refused");
  expect_err_msg("x\x7f", SYM_ERR_SYNTAX, 2,
                 "invalid byte 0x7F at column 2: control byte refused");
  /* acentuado: recusado sem mapear para ASCII (o 'e' seguinte nao salva a linha) */
  expect_err_msg("\xc3\xa9", SYM_ERR_SYNTAX, 1,
                 "invalid byte 0xC3 at column 1: non-ASCII byte refused (no accent mapping)");
  expect_err_msg("e\xc3\xa9", SYM_ERR_SYNTAX, 2,
                 "invalid byte 0xC3 at column 2: non-ASCII byte refused (no accent mapping)");
  expect_err_msg("x\xe2\x86\x92y", SYM_ERR_SYNTAX, 2,
                 "invalid byte 0xE2 at column 2: non-ASCII byte refused (no accent mapping)");
  /* pi grego (UTF-8 CF 80): recusa sugere 'pi' */
  expect_err_msg("\xcf\x80", SYM_ERR_SYNTAX, 1,
                 "invalid byte 0xCF at column 1: Greek pi refused; use 'pi'");
  expect_err_msg("2+\xcf\x80", SYM_ERR_SYNTAX, 3,
                 "invalid byte 0xCF at column 3: Greek pi refused; use 'pi'");
  /* tab e CR sao espacos tolerados */
  expect_linear("1\t+\t2", "1+2");
  expect_linear("1\r+\r2", "1+2");
  expect_linear("\t2x\r", "2*x");
  /* BOM inicial tolerado; fora do inicio, recusado como byte nao-ASCII */
  expect_linear("\xef\xbb\xbf" "2x", "2*x");
  expect_linear("\xef\xbb\xbf" "pi", "pi");
  expect_err_msg("2x\xef\xbb\xbf", SYM_ERR_SYNTAX, 3,
                 "invalid byte 0xEF at column 3: non-ASCII byte refused (no accent mapping)");
}

static void test_capacity_diagnosis(void) {
  check_capacity_counts("sin(", ")", "arguments");   /* laço-de-args do TK_NAME */
  check_capacity_counts("[", "]", "items");          /* laço-análogo da lista TK_LB */
}

int main(void) {
  HT_RUN(test_precedence);
  HT_RUN(test_factorial_postfix);
  HT_RUN(test_implicit_mul);
  HT_RUN(test_numbers);
  HT_RUN(test_number_exponent_token_node_counts);
  HT_RUN(test_delim_opened_at_column_message);
  HT_RUN(test_implicit_mul_node_limit);
  HT_RUN(test_names);
  HT_RUN(test_delims);
  HT_RUN(test_eq_and_lists);
  HT_RUN(test_desig_relacionais_infix);
  HT_RUN(test_limits);
  HT_RUN(prep_shc173_bare_catalog_names);
  HT_RUN(prep_shc174_inteiros_grandes_no_texto);
  HT_RUN(test_capacity_diagnosis);
  HT_RUN(test_invalid_bytes_refused);
  HT_RUN(test_roundtrip_idempotent);
  if (ht_pendentes_registrados > 0)
    printf("pendentes-registrados: %d (limitações-arbitragem ≠ cobertura; ver PREP-mesa)\n",
           ht_pendentes_registrados);
  return HT_SUMMARY();
}
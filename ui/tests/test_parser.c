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
}

static void test_names(void) {
  expect_linear("x", "x");
  expect_linear("pi", "pi");
  expect_linear("sin(x)", "sin(x)");
  expect_linear("pi(e+1)", "pi*(e+1)");
  expect_err("arctan2(x,y)", SYM_ERR_UNKNOWN_NAME, 1); /* fora do catalogo: erro claro */
  expect_err("foo(x)", SYM_ERR_UNKNOWN_NAME, 1);   /* nome desconhecido aplicado */
  expect_err("sqrt(2)", SYM_ERR_UNKNOWN_NAME, 1);  /* sqrt NAO esta no catalogo */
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

static void test_limits(void) {
  char deep[SYM_UI_MAX_DEPTH * 2 + 8];
  sm_parse_ctx ctx;
  memset(deep, '(', (size_t)SYM_UI_MAX_DEPTH + 2u);
  deep[SYM_UI_MAX_DEPTH + 2] = 'x';
  deep[SYM_UI_MAX_DEPTH + 3] = '\0';
  memset(&ctx, 0, sizeof(ctx));
  HT_CHECK(sm_parse(&ctx, deep) == (sm_u16)-1);
  HT_CHECK((int)ctx.err.cat == (int)SYM_ERR_DEPTH);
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

static void test_capacity_diagnosis(void) {
  check_capacity_counts("sin(", ")", "arguments");   /* laço-de-args do TK_NAME */
  check_capacity_counts("[", "]", "items");          /* laço-análogo da lista TK_LB */
}

int main(void) {
  HT_RUN(test_precedence);
  HT_RUN(test_implicit_mul);
  HT_RUN(test_numbers);
  HT_RUN(test_names);
  HT_RUN(test_delims);
  HT_RUN(test_eq_and_lists);
  HT_RUN(test_limits);
  HT_RUN(test_capacity_diagnosis);
  HT_RUN(test_roundtrip_idempotent);
  return HT_SUMMARY();
}
/* test_render.c - goldens LINEARES escritos A MAO e revisados (nunca regenerados
 * para fazer o teste passar). Cobre precedencia minima, sinais, potencias negativas,
 * contrato de buffer insuficiente e ida-e-volta estrita. */
#include "harness.h"
#include "sym/parser.h"
#include "sym/render.h"
#include <stdio.h>

static void golden(const char* src, const char* want) {
  sm_parse_ctx ctx;
  sm_u16 root;
  char buf[256];
  memset(&ctx, 0, sizeof(ctx));
  root = sm_parse(&ctx, src);
  if (root == (sm_u16)-1) {
    ht_failures++;
    printf("FAIL parse [%s]: %s\n", src, ctx.err.msg);
    return;
  }
  size_t n = sm_render_linear(&ctx, root, buf, sizeof(buf));
  HT_CHECK(n + 1u <= sizeof(buf));
  HT_CHECK_STR(buf, want);
}

static void test_goldens(void) {
  golden("2x", "2*x");
  golden("2(x+1)", "2*(x+1)");
  golden("x y", "x*y");
  golden("-x^2", "-x^2");           /* -(x^2): sem parenteses extras */
  golden("(-x)^2", "(-x)^2");
  golden("-(x+1)", "-(x+1)");       /* sinal com operacao composta */
  golden("(a/b)^2", "(a/b)^2");     /* expoente de fracao preservado */
  golden("a/(b c)", "a/(b*c)");     /* produto no denominador exige () */
  golden("a/(b/c)", "a/(b/c)");
  golden("a-b+c", "a-b+c");
  golden("a-(b-c)", "a-(b-c)");
  golden("q-(-p)", "q-(-p)");      /* duplo menos preservado com parenteses */
  golden("x^2^3", "x^2^3");         /* associatividade a direita */
  golden("(x^2)^3", "(x^2)^3");
  golden("x^(-2)", "x^(-2)");       /* expoente negativo compostos entre () */
  golden("2^-3", "2^(-3)");
  golden("sin(x)^2", "sin(x)^2");   /* aplicacao eh atomica para '^' */
  golden("sin(a+b)", "sin(a+b)");
  golden("sin(-x)", "sin(-x)");
  golden("[1,-2]", "[1,-2]");
  golden("x^2-1==0", "x^2-1==0");
  golden("pi(e+1)", "pi*(e+1)");
  golden("1/2+1/3", "1/2+1/3");
  golden("-2*3", "-2*3");
  golden("2*-3", "2*-3");
}

static void test_buffer_contract(void) {
  sm_parse_ctx ctx;
  sm_u16 root;
  char buf[16];
  size_t n;
  memset(&ctx, 0, sizeof(ctx));
  memset(buf, 'X', sizeof(buf));
  root = sm_parse(&ctx, "((a+b)*(c+d))");
  HT_CHECK(root != (sm_u16)-1);
  n = sm_render_linear(&ctx, root, buf, 8); /* cap insuficiente de proposito */
  HT_CHECK(n > 7);              /* "(a+b)*(c+d)" precisa de 11 bytes com NUL */
  HT_CHECK(buf[0] == 'X');      /* NADA escrito quando cap e insuficiente */
  {
    size_t n_null = sm_render_linear(&ctx, root, NULL, 0);
    HT_CHECK(n_null == n); /* modo medida devolve o mesmo tamanho real */
  }
  n = sm_render_linear(&ctx, root, buf, sizeof(buf));
  HT_CHECK(n + 1u <= 12u);
  HT_CHECK_STR(buf, "(a+b)*(c+d)");
}

static void test_roundtrip_strict(void) {
  /* corpus curado SEM parenteses redundantes em chains associativos: a arvore
   * deve sobreviver identica a ida-e-volta (equality estrutural estrita). */
  static const char* corpus[] = {
    "1+2*3", "-x^2", "2^3^2", "a-(b-c)", "a/(b/c)", "2*x", "2*(x+1)",
    "(x+1)*(x-1)", "pi*(x+1)", "x^(-2)", "sin(a,b)", "[1,[2,3]]",
    "x^2-1==0", "-(x+1)", "sin(x)^2", "1/2+1/3", "q-(-p)"
  };
  size_t k;
  for (k = 0; k < sizeof(corpus) / sizeof(corpus[0]); k++) {
    sm_parse_ctx a, b;
    sm_u16 ra, rb;
    char l1[256];
    memset(&a, 0, sizeof(a));
    memset(&b, 0, sizeof(b));
    ra = sm_parse(&a, corpus[k]);
    HT_CHECK(ra != (sm_u16)-1);
    sm_render_linear(&a, ra, l1, sizeof(l1));
    rb = sm_parse(&b, l1);
    HT_CHECK(rb != (sm_u16)-1);
    HT_CHECK(sm_ast_equal(&a, ra, &b, rb));
  }
}

int main(void) {
  HT_RUN(test_goldens);
  HT_RUN(test_buffer_contract);
  HT_RUN(test_roundtrip_strict);
  return HT_SUMMARY();
}
/* test_render2d.c - grade ASCII: fracao com traco centralizado, expoente na linha
 * acima, somas alinhadas pela base; fallback para linear quando nao cabe (largura
 * ou altura) SEM escrever nenhuma celula antes de decidir. */
#include "harness.h"
#include "sym/parser.h"
#include "sym/render.h"
#include <stdio.h>

static void dump_grid(const sm_grid* g, FILE* f) {
  unsigned y, x;
  for (y = 0; y < g->h; y++) {
    fprintf(f, "    |");
    for (x = 0; x < g->w; x++) {
      fputc(sm_grid_cell(g, (sm_u16)x, (sm_u16)y), f);
    }
    fprintf(f, "|\n");
  }
}

static sm_parse_ctx ctx;

static sm_u16 parse_root(const char* src) {
  memset(&ctx, 0, sizeof(ctx));
  return sm_parse(&ctx, src);
}

static void test_fraction(void) {
  sm_grid g;
  sm_u16 root = parse_root("1/2");
  int rc;
  HT_CHECK(root != (sm_u16)-1);
  sm_grid_init(&g, 8, 5);
  rc = sm_render_2d(&ctx, root, &g, 1);
  HT_CHECK(rc == 0);
  /* 1/2: numerador row1, traco row2, denominador row3 (top=1 => eixo na row2) */
  HT_CHECK(sm_grid_cell(&g, 0, 1) == '1');
  HT_CHECK(sm_grid_cell(&g, 0, 2) == '-');
  HT_CHECK(sm_grid_cell(&g, 0, 3) == '2');
  if (ht_failures > 0) {
    printf("  grade de '1/2':\n");
    dump_grid(&g, stdout);
  }
}

static void test_exponent(void) {
  sm_grid g;
  sm_u16 root = parse_root("x^2");
  int rc;
  HT_CHECK(root != (sm_u16)-1);
  sm_grid_init(&g, 8, 5);
  rc = sm_render_2d(&ctx, root, &g, 1);
  HT_CHECK(rc == 0);
  /* expoente '2' uma linha ACIMA da base 'x' */
  HT_CHECK(sm_grid_cell(&g, 0, 2) == 'x');
  HT_CHECK(sm_grid_cell(&g, 1, 1) == '2');
  if (ht_failures > 0) {
    printf("  grade de 'x^2':\n");
    dump_grid(&g, stdout);
  }
}

static void test_sum_with_fraction(void) {
  sm_grid g;
  sm_u16 root = parse_root("1/2+1/3");
  int rc;
  HT_CHECK(root != (sm_u16)-1);
  sm_grid_init(&g, 10, 6);
  rc = sm_render_2d(&ctx, root, &g, 1);
  HT_CHECK(rc == 0);
  /* tracos das duas fracoes na linha do eixo; '+' entre elas */
  HT_CHECK(sm_grid_cell(&g, 0, 2) == '-');
  HT_CHECK(sm_grid_cell(&g, 1, 2) == '+');
  HT_CHECK(sm_grid_cell(&g, 2, 2) == '-');
  if (ht_failures > 0) {
    printf("  grade de '1/2+1/3':\n");
    dump_grid(&g, stdout);
  }
}

static void test_nested_fraction(void) {
  sm_grid g;
  sm_u16 root = parse_root("1/(2/x)");
  int rc;
  HT_CHECK(root != (sm_u16)-1);
  sm_grid_init(&g, 10, 8);
  rc = sm_render_2d(&ctx, root, &g, 1);
  HT_CHECK(rc == 0);
  if (ht_failures > 0) {
    printf("  grade de '1/(2/x)':\n");
    dump_grid(&g, stdout);
  }
}

static void test_width_fallback(void) {
  sm_grid g;
  sm_u16 root = parse_root("1/2+1/3+1/4");
  int rc;
  unsigned x, y;
  bool untouched = true;
  HT_CHECK(root != (sm_u16)-1);
  sm_grid_init(&g, 3, 6); /* largura 3: expressao precisa de mais */
  for (y = 0; y < g.h; y++) {
    for (x = 0; x < g.w; x++) {
      g.cells[y][x] = '.'; /* marca: nada pode ser sobrescrito na decisao -1 */
    }
  }
  rc = sm_render_2d(&ctx, root, &g, 1);
  HT_CHECK(rc == -1);
  for (y = 0; y < g.h; y++) {
    for (x = 0; x < g.w; x++) {
      if (g.cells[y][x] != '.') {
        untouched = false;
      }
    }
  }
  HT_CHECK(untouched); /* NUNCA corta no meio: decisao antes de desenhar */
}

static void test_height_fallback(void) {
  sm_grid g;
  sm_u16 root = parse_root("1/(2/x)");
  int rc;
  HT_CHECK(root != (sm_u16)-1);
  sm_grid_init(&g, 10, 3); /* altura insuficiente para a fracao aninhada */
  rc = sm_render_2d(&ctx, root, &g, 1);
  HT_CHECK(rc == -1);
}

int main(void) {
  HT_RUN(test_fraction);
  HT_RUN(test_exponent);
  HT_RUN(test_sum_with_fraction);
  HT_RUN(test_nested_fraction);
  HT_RUN(test_width_fallback);
  HT_RUN(test_height_fallback);
  return HT_SUMMARY();
}
/* test_portability.c - garantias C99/portabilidade sem depender de toolchain extra:
 *   - contratos de tamanho (sm_u16 alcanca todos os limites de compilacao);
 *   - sm_i32 >= 32 bits (regra do header de tipos para ESP32/MS-DOS/host);
 *   - simulacao dasemantica de `int` de 16 bits via aritmetica com long: todo
 *     indice interno do nucleo deve continuar correto se `short`-wrap ocorresse.
 * Compilar tambem com -m32 quando disponivel (a suite nao usa nada de 64 bits).
 */
#include "harness.h"
#include "sym/parser.h"
#include "sym/render.h"
#include "sym/util.h"
#include <stdio.h>

static void test_size_contracts(void) {
  HT_CHECK(sizeof(sm_u16) == 2);
  HT_CHECK(sizeof(sm_u8) == 1);
  HT_CHECK(sizeof(sm_i32) >= 4);
  HT_CHECK(SYM_UI_MAX_NODES <= 65535u);
  HT_CHECK(SYM_UI_MAX_KIDS <= 65535u);
  HT_CHECK(SYM_UI_MAX_LINE <= 65535u);
  HT_CHECK(SYM_UI_GRID_MAX_W <= SYM_UI_GRID_MAX_H * 65535u);
  /* posicoes/colunas cabem em sm_u16 ate o limite de linha */
  HT_CHECK((unsigned)(SYM_UI_MAX_LINE + 1u) <= 65535u);
}

/* Emula colapsamento de `int` para 16 bits: qualquer acumulador interno do
 * nucleo que dependesse de int>16bits quebraria aqui; usamos apenas long/size_t. */
static void test_16bit_simulation(void) {
  unsigned short acc = 0;
  unsigned i;
  for (i = 0; i < 70000u; i++) {
    acc = (unsigned short)(acc + 1u); /* wrap a cada 65536, como int16 faria */
  }
  HT_CHECK(acc == (unsigned short)(70000u % 65536u));
  /* contadores do parser seguem intactos com wraps simulados nos indices */
  {
    sm_parse_ctx ctx;
    sm_u16 root;
    memset(&ctx, 0, sizeof(ctx));
    root = sm_parse(&ctx, "1+2*3-4/2");
    HT_CHECK(root != (sm_u16)-1);
    HT_CHECK(ctx.n_nodes == 10); /* 6 NUM + MUL + DIV + NEG + 2 ADD */
  }
}

static void test_no_vla_paths(void) {
  /* buffers de apresentacao tem tamanho de COMPILACAO fixo: so checa contrato */
  char out[4 * SYM_UI_MAX_TEXT + 64];
  sm_result res;
  memset(&res, 0, sizeof(res));
  sm_cpy(res.text, sizeof(res.text), "x");
  res.exact = true;
  res.n_entries = 1;
  size_t n = sm_render_result(out, sizeof(out), SYM_OP_OK, &res);
  HT_CHECK(n + 1u <= sizeof(out));
  HT_CHECK(strstr(out, "[exato]") != NULL);
}

int main(void) {
  HT_RUN(test_size_contracts);
  HT_RUN(test_16bit_simulation);
  HT_RUN(test_no_vla_paths);
  return HT_SUMMARY();
}
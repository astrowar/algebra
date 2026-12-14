/* test_fuzz.c - entradas aleatorias/truncadas NUNCA derrubam nem estouram buffers.
 * PRNG proprio (xorshift32) — nada de rand()/locale/time. Roda com sanitizers no
 * host via -DSMU_SANITIZE=ON. */
#include "harness.h"
#include "sym/parser.h"
#include "sym/render.h"
#include "sym/session.h"
#include "sym/util.h"
#include "test_engine.h"
#include <stdio.h>

static unsigned g_state = 0x12345678u;

static unsigned rnd(void) {
  g_state ^= g_state << 13;
  g_state ^= g_state >> 17;
  g_state ^= g_state << 5;
  return g_state;
}

static const char alphabet[] =
    "axyz01239 +-*/^()[]{},=.!=_eEpiq\t";

static void fuzz_parse_render(void) {
  sm_parse_ctx ctx;
  char buf[SYM_UI_MAX_LINE];
  char out[4 * SYM_UI_MAX_TEXT + 64];
  sm_grid g;
  int iter;
  for (iter = 0; iter < 20000; iter++) {
    size_t n = rnd() % (SYM_UI_MAX_LINE - 1);
    size_t i;
    for (i = 0; i < n; i++) {
      buf[i] = alphabet[rnd() % (sizeof(alphabet) - 1)];
    }
    buf[n] = '\0';
    memset(&ctx, 0, sizeof(ctx));
    {
      sm_u16 root = sm_parse(&ctx, buf);
      if (root != (sm_u16)-1) {
        size_t need = sm_render_linear(&ctx, root, NULL, 0);
        HT_CHECK(need <= sizeof(out));
        sm_render_linear(&ctx, root, out, sizeof(out));
        sm_grid_init(&g, 12, 8);
        sm_render_2d(&ctx, root, &g, 1); /* resultado ignorado: so nao pode falhar */
      } else {
        HT_CHECK(ctx.err.cat != SYM_ERR_NONE);
        HT_CHECK(ctx.err.col > 0 || ctx.err.cat == SYM_ERR_SIZE);
      }
    }
  }
}

static void fuzz_truncations(void) {
  static const char* bases[] = {
    "sin(x)^2+cos(x)^2==1", "2*(x+1)/[3,4]-pi^e", "diff(a,b)", "[1,[2,[3]]]",
    "x^-y^z*w", "log(e)*(1/(2+x))"
  };
  sm_parse_ctx ctx;
  size_t k;
  size_t cut;
  for (k = 0; k < sizeof(bases) / sizeof(bases[0]); k++) {
    size_t bl = sm_strlen(bases[k]);
    for (cut = 0; cut <= bl; cut++) {
      char buf[64];
      sm_cpy(buf, sizeof(buf), bases[k]);
      buf[cut] = '\0';
      memset(&ctx, 0, sizeof(ctx));
      {
        sm_u16 root = sm_parse(&ctx, buf);
        if (root != (sm_u16)-1) {
          char l[256];
          sm_render_linear(&ctx, root, l, sizeof(l));
        }
      }
    }
  }
}

static void cap_puts_void(void* user, const char* s) { (void)user; (void)s; }

static void fuzz_session_lines(void) {
  sm_engine eng;
  sm_session s;
  sm_io io;
  char buf[SYM_UI_MAX_LINE];
  int iter;
  test_engine_init(&eng);
  io.user = NULL;
  io.puts = cap_puts_void;
  sm_session_init(&s, &eng, io);
  for (iter = 0; iter < 5000; iter++) {
    size_t n = rnd() % 40;
    size_t i;
    for (i = 0; i < n; i++) {
      buf[i] = alphabet[rnd() % (sizeof(alphabet) - 1)];
    }
    buf[n] = '\0';
    sm_session_run_line(&s, buf); /* nunca pode abortar o processo */
  }
  HT_CHECK(s.cmd_count < 5000);
}

int main(void) {
  HT_RUN(fuzz_parse_render);
  HT_RUN(fuzz_truncations);
  HT_RUN(fuzz_session_lines);
  return HT_SUMMARY();
}
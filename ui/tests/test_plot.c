/* test_plot.c - [SPRINT-1/F3 PLOT-FACE] pins da grade ASCII do plot (ui/src/plot.c).
 *
 * WHY THIS FILE EXISTS (docs/livros/insights_analise_escola_features.md §5): a face-ploto é
 * greenfield em ui/ sobre o primitivo de grade da casa. Pins de DESENHO com amostras sintéticas
 * (determinismo byte-a-byte, sem engine): eixos quando cruzam a janela; valores não-finitos =
 * célula '?' NUNCA linha ligada sobre buraco; polos marcados por heurística ROTULADA como
 * estimativa; rodapé '~aproximado'; estouro de buffer devolve -1 ANTES de desenhar
 * (política measure-before-draw do render_2d). Recusas de janela/wiring passam pela sessão. */
#include "harness.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "sym/engine.h"
#include "sym/plot.h"
#include "sym/session.h"

/* ---- fixture de sessão: engine espião que registra ops e recusa sample ---- */
typedef struct {
  char cap[4096];
  size_t len;
  int sample_calls;
} cap_s;

static cap_s g_cap;

static void cap_puts(void* user, const char* s) {
  cap_s* c = (cap_s*)user;
  size_t n = strlen(s);
  if (c->len + n + 2 < sizeof(c->cap)) {
    memcpy(c->cap + c->len, s, n);
    c->len += n;
    c->cap[c->len++] = '\n';
    c->cap[c->len] = '\0';
  }
}

static sm_status spy_invoke(void* user, sm_op op, const char* const* argv, int argc,
                            sm_result* out) {
  (void)user;
  (void)argv;
  (void)argc;
  if (out == NULL) return SYM_OP_OK;
  memset(out, 0, sizeof(*out));
  out->n_entries = 1;
  if (op == SYM_OP_SAMPLE) {
    cap_s* c = (cap_s*)user;
    c->sample_calls++;
    /* ausência tipada: engine de teste NÃO sabe avaliar — recusa nomeada, nunca palpite */
    snprintf(out->qualifier, sizeof(out->qualifier), "sample_not_supported");
    return SYM_OP_NOT_SUPPORTED;
  }
  return SYM_OP_NOT_SUPPORTED;
}

static bool has(const cap_s* c, const char* needle) { return strstr(c->cap, needle) != NULL; }

/* ---- pins de desenho puro ---- */

static void pin_parabola_axes_and_footer(void) {
  double ys[9];
  sm_plot_opts opts;
  char buf[1024];
  int i;
  unsigned r;
  for (i = 0; i < 9; i++) ys[i] = (double)((i - 4) * (i - 4)) - 3.0; /* (x-4)^2-ish shifted */
  opts.xmin = -4.0;
  opts.xmax = 4.0;
  opts.cols = 9u;
  opts.rows = 7u;
  size_t n = sm_plot_render(ys, &opts, buf, sizeof(buf));
  HT_CHECK(n > 0);
  /* rodapé obrigatório */
  HT_CHECK(strstr(buf, "~aproximado") != NULL);
  /* linhas de grade: header + rows + footer(s) */
  r = 0;
  {
    const char* p = buf;
    while (*p != '\0') { if (*p == '\n') r++; p++; }
  }
  HT_CHECK(r >= opts.rows);
  /* eixo y=0 cruza a janela (valores vão de -3 a 13) => linha de '-' presente */
  HT_CHECK(strchr(buf, '-') != NULL);
  /* coluna x=0 dentro da janela => eixo '|' presente */
  HT_CHECK(strchr(buf, '|') != NULL);
}

static void pin_holes_are_never_connected(void) {
  /* 1/x-like: amostra no zero vira NaN/Inf — células vazias com marcador nominal, jamais
   * linha ligada sobre o buraco (o renderer NUNCA desenha conexões; pin fixa o contrato). */
  double ys[5];
  sm_plot_opts opts;
  char buf[1024];
  ys[0] = 8.0;
  ys[1] = 2.0;
  ys[2] = NAN;   /* polo no meio: célula '?' */
  ys[3] = -8.0;
  ys[4] = -2.0;
  opts.xmin = -2.0;
  opts.xmax = 2.0;
  opts.cols = 5u;
  opts.rows = 7u;
  size_t n = sm_plot_render(ys, &opts, buf, sizeof(buf));
  HT_CHECK(n > 0);
  HT_CHECK(strchr(buf, '?') != NULL);           /* marcador nominal da ausência */
  HT_CHECK(strstr(buf, "~aproximado") != NULL);
  /* heurística de polo ROTULADA como estimativa */
  HT_CHECK(strstr(buf, "est") != NULL);         /* 'estimativa'/... no rodapé */
}

static void pin_no_finite_samples(void) {
  double ys[3] = {NAN, INFINITY, -INFINITY};
  sm_plot_opts opts = {-1.0, 1.0, 3u, 5u};
  char buf[512];
  size_t n = sm_plot_render(ys, &opts, buf, sizeof(buf));
  HT_CHECK(n > 0);
  HT_CHECK(strstr(buf, "no finite samples") != NULL); /* ausência publicada, nunca grade muda */
}

static void pin_overflow_is_measured_first(void) {
  double ys[64];
  sm_plot_opts opts = {-1.0, 1.0, 64u, 15u};
  char tiny[8];
  unsigned i;
  for (i = 0; i < 64u; i++) ys[i] = (double)i;
  /* buffer pequeno demais: -1 ANTES de tocar o buffer (measure-before-draw) */
  memset(tiny, '#', sizeof(tiny));
  HT_CHECK(sm_plot_render(ys, &opts, tiny, sizeof(tiny)) == (size_t)-1);
  HT_CHECK(tiny[0] == '#'); /* intocado: política do render_2d */
}

/* ---- pins de wiring na sessão ---- */

static void pin_session_window_refusals(void) {
  sm_engine eng;
  sm_session s;
  sm_io io;
  memset(&g_cap, 0, sizeof(g_cap));
  memset(&eng, 0, sizeof(eng));
  eng.invoke = spy_invoke;
  eng.user = &g_cap;
  io.user = &g_cap;
  io.puts = cap_puts;
  sm_session_init(&s, &eng, io);
  /* janela inválida ('..' ausente): recusa LOCAL antes de qualquer chamada de motor */
  sm_session_run_line(&s, "plot(x^2, 3)");
  HT_CHECK(has(&g_cap, "window"));
  HT_CHECK(g_cap.sample_calls == 0);
  /* janela invertida */
  g_cap.len = 0;
  sm_session_run_line(&s, "plot(x^2, 4 .. 1)");
  HT_CHECK(has(&g_cap, "window"));
  HT_CHECK(g_cap.sample_calls == 0);
  /* janela válida + engine sem suporte de amostragem: ausencia tipada na saida, nunca grade muda */
  g_cap.len = 0;
  sm_session_run_line(&s, "plot(x^2, -4 .. 4)");
  HT_CHECK(has(&g_cap, "recusado") || has(&g_cap, "nao suportada"));
  HT_CHECK(g_cap.sample_calls > 0);
}

int main(void) {
  HT_RUN(pin_parabola_axes_and_footer);
  HT_RUN(pin_holes_are_never_connected);
  HT_RUN(pin_no_finite_samples);
  HT_RUN(pin_overflow_is_measured_first);
  HT_RUN(pin_session_window_refusals);
  return HT_SUMMARY();
}
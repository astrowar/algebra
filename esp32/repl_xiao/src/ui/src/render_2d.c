/* render_2d.c - modo 2D ASCII opcional: grade de caracteres de tamanho fixo,
 * layout por caixas (largura, altura, linha de base). MEDIDA primeiro, desenho
 * depois: qualquer estouro de largura/altura devolve -1 ANTES de desenhar qualquer
 * celula, e a chamadora entao cai para o modo linear (nunca corta no meio).
 *
 * Suporte 2D honesto e limitado (registrado em docs/limits.md):
 *   - divisao a/b => fracao com traco e numerador/denominador centralizados;
 *   - base^expo   => expoente na linha ACIMA da base;
 *   - somas/produtos/negacoes/equalidades => sequencia horizontal alinhada pela
 *     linha de base (fracos altos dentro de somas funcionam);
 *   - atomos, FUNCOES e LISTAS seguem em texto linear (fallback local documentado);
 *   - integrais/somatorios com limites: esta interface nunca os produz nos nos;
 *     quando o motor passar a produce, entra aqui como caixa propria;
 *   - raizes com traco superior: SEM OBJETO — o catalogo da biblioteca nao tem
 *     'sqrt' como FnKind (ver discovery.md); quando existir, vira caixa RAIZ.
 *
 * Convencao de coordenadas: x e eixo (linha de base) sao RELATIVOS; sm_grid_put
 * recebe a soma com ds->top apenas no eixo Y absoluto.
 */
#include "sym/render.h"
#include "sym/util.h"

typedef struct {
  sm_u16 w;
  sm_u16 h;
  sm_u16 base; /* linha da base contada a partir do TOPO da caixa */
} dims;

void sm_grid_init(sm_grid* g, sm_u16 w, sm_u16 h) {
  if (w > SYM_UI_GRID_MAX_W) {
    w = SYM_UI_GRID_MAX_W;
  }
  if (h > SYM_UI_GRID_MAX_H) {
    h = SYM_UI_GRID_MAX_H;
  }
  g->w = w;
  g->h = h;
  sm_grid_clear(g);
}

void sm_grid_clear(sm_grid* g) {
  unsigned y;
  unsigned x;
  for (y = 0; y < g->h; y++) {
    for (x = 0; x < g->w; x++) {
      g->cells[y][x] = ' ';
    }
  }
}

char sm_grid_cell(const sm_grid* g, sm_u16 x, sm_u16 y) {
  if (x >= g->w || y >= g->h) {
    return '?';
  }
  return g->cells[y][x];
}

bool sm_grid_put(sm_grid* g, sm_u16 x, sm_u16 y, char c) {
  if (x >= g->w || y >= g->h) {
    return false;
  }
  g->cells[y][x] = c;
  return true;
}

static sm_u16 kid(const sm_parse_ctx* ctx, sm_u16 idx, unsigned i) {
  return ctx->kids[ctx->nodes[idx].kids_off + i];
}

/* ------------------------- fase de MEDIDA ------------------------- */

typedef struct {
  const sm_parse_ctx* ctx;
  dims meas[SYM_UI_MAX_NODES]; /* memo por indice de no */
  sm_u16 gw;                   /* largura disponivel na grade */
  bool over;                   /* largura excedida durante a medida */
  char scratch[2 * SYM_UI_MAX_LINE];
} meas_state;

static bool fits_width(meas_state* ms, sm_u16 w) {
  if (ms->over) {
    return false;
  }
  if (w > ms->gw) {
    ms->over = true;
    return false;
  }
  return true;
}

/* Texto linear de um subarvore como caixa atomica. */
static bool m_text(meas_state* ms, sm_u16 idx, dims* d) {
  size_t n = sm_render_linear(ms->ctx, idx, ms->scratch, sizeof(ms->scratch));
  if (n + 1u > sizeof(ms->scratch)) {
    return false; /* texto maior que o scratch: fallback global p/ linear */
  }
  d->w = (sm_u16)n;
  d->h = 1;
  d->base = 0;
  return fits_width(ms, d->w);
}

static bool m_expr(meas_state* ms, sm_u16 idx, dims* d);

static bool m_seq(meas_state* ms, sm_u16 idx, dims* d) {
  const sm_parse_ctx* ctx = ms->ctx;
  unsigned nk = ctx->nodes[idx].n_kids;
  unsigned i;
  sm_u16 total = 0;
  sm_u16 above = 0;
  sm_u16 below = 0;
  sm_u16 sep_of;
  for (i = 0; i < nk; i++) {
    dims cd;
    /* separador impresso antes do filho i: nada no primeiro filho (exceto EQ que
     * usa '==' uma unica vez entre os dois filhos), NEG prefixo sem sinal proprio */
    sep_of = 0;
    if (i > 0) {
      sep_of = (ctx->nodes[idx].kind == SYM_N_EQ) ? 2 : 1;
    } else if (ctx->nodes[idx].kind != SYM_N_NEG) {
      sep_of = 0; /* primeiro filho nunca tem separador */
    }
    if (!m_expr(ms, kid(ctx, idx, i), &cd)) {
      return false;
    }
    if (!fits_width(ms, (sm_u16)(total + sep_of + cd.w))) {
      return false;
    }
    total = (sm_u16)(total + sep_of + cd.w);
    if (cd.base > above) {
      above = cd.base;
    }
    if ((sm_u16)(cd.h - cd.base) > below) {
      below = (sm_u16)(cd.h - cd.base);
    }
  }
  d->w = total;
  d->h = (sm_u16)(above + below ? above + below : 1);
  d->base = above;
  return true;
}

static bool m_expr(meas_state* ms, sm_u16 idx, dims* d) {
  const sm_parse_ctx* ctx = ms->ctx;
  sm_u16 k = ctx->nodes[idx].kind;
  bool ok;
  if (k == SYM_N_DIV) {
    dims a, b;
    if (!m_expr(ms, kid(ctx, idx, 0), &a) || !m_expr(ms, kid(ctx, idx, 1), &b)) {
      return false;
    }
    d->w = a.w > b.w ? a.w : b.w;
    if (d->w < 1) {
      d->w = 1;
    }
    d->h = (sm_u16)(a.h + 1u + b.h);
    d->base = a.h; /* linha do traco contada do topo */
    ok = fits_width(ms, d->w);
  } else if (k == SYM_N_POW) {
    dims bs, ex;
    if (!m_expr(ms, kid(ctx, idx, 0), &bs) || !m_expr(ms, kid(ctx, idx, 1), &ex)) {
      return false;
    }
    d->w = (sm_u16)(bs.w + ex.w);
    d->h = (sm_u16)(ex.h + bs.h);
    d->base = (sm_u16)(ex.h + bs.base);
    ok = fits_width(ms, d->w);
  } else if (k == SYM_N_ADD || k == SYM_N_MUL || k == SYM_N_NEG || k == SYM_N_EQ) {
    ok = m_seq(ms, idx, d);
  } else {
    ok = m_text(ms, idx, d);
  }
  if (ok) {
    ms->meas[idx] = *d;
  }
  return ok;
}

/* ------------------------- fase de DESENHO ------------------------- */

typedef struct {
  sm_grid* g;
  sm_u16 top; /* primeira linha utilizavel da grade (coords absolutas) */
  bool ovf;
} draw_state;

/* Desenha texto na linha RELATIVA `row` (ds->top somada internamente). */
static void d_text(draw_state* ds, const char* s, sm_u16 x, sm_u16 row) {
  while (*s != '\0') {
    if (!sm_grid_put(ds->g, x, (sm_u16)(ds->top + row), *s)) {
      ds->ovf = true;
      return;
    }
    x++;
    s++;
  }
}

static bool d_put(draw_state* ds, sm_u16 x, sm_u16 row, char c) {
  if (!sm_grid_put(ds->g, x, (sm_u16)(ds->top + row), c)) {
    ds->ovf = true;
    return false;
  }
  return true;
}

static bool d_expr(draw_state* ds, meas_state* ms, sm_u16 idx, sm_u16 x,
                   sm_u16 axis) {
  const sm_parse_ctx* ctx = ms->ctx;
  sm_u16 k = ctx->nodes[idx].kind;
  if (ds->ovf) {
    return false;
  }
  if (k == SYM_N_DIV) {
    sm_u16 a = kid(ctx, idx, 0);
    sm_u16 b = kid(ctx, idx, 1);
    dims da = ms->meas[a];
    dims db = ms->meas[b];
    dims df = ms->meas[idx];
    sm_u16 bar = axis; /* a linha de base da fracao eh o proprio traco */
    sm_u16 xx;
    sm_u16 nx;
    sm_u16 bx;
    for (xx = 0; xx < df.w; xx++) {
      if (!d_put(ds, (sm_u16)(x + xx), bar, '-')) {
        return false;
      }
    }
    nx = (sm_u16)(x + (df.w - da.w) / 2u); /* numerador centralizado */
    if (!d_expr(ds, ms, a, nx, (sm_u16)(bar - da.h + da.base))) {
      return false;
    }
    bx = (sm_u16)(x + (df.w - db.w) / 2u); /* denominador centralizado */
    if (!d_expr(ds, ms, b, bx, (sm_u16)(bar + 1 + db.base))) {
      return false;
    }
    return true;
  }
  if (k == SYM_N_POW) {
    sm_u16 bnode = kid(ctx, idx, 0);
    sm_u16 enode = kid(ctx, idx, 1);
    dims db = ms->meas[bnode];
    dims de = ms->meas[enode];
    if (!d_expr(ds, ms, bnode, x, axis)) {
      return false;
    }
    /* ultima linha do expoente fica logo acima do topo da base */
    if (!d_expr(ds, ms, enode, (sm_u16)(x + db.w),
                (sm_u16)(axis - db.base - de.h + de.base))) {
      return false;
    }
    return true;
  }
  if (k == SYM_N_ADD || k == SYM_N_MUL || k == SYM_N_NEG || k == SYM_N_EQ) {
    unsigned nk = ctx->nodes[idx].n_kids;
    unsigned i;
    sm_u16 cx = x;
    for (i = 0; i < nk; i++) {
      sm_u16 child = kid(ctx, idx, i);
      if (i > 0) {
        if (k == SYM_N_EQ) {
          if (!d_put(ds, cx, axis, '=') || !d_put(ds, (sm_u16)(cx + 1), axis, '=')) {
            return false;
          }
          cx = (sm_u16)(cx + 2);
        } else if (!(k == SYM_N_ADD && ctx->nodes[child].kind == SYM_N_NEG)) {
          if (!d_put(ds, cx, axis, k == SYM_N_MUL ? '*' : '+')) {
            return false;
          }
          cx++;
        } else {
          if (!d_put(ds, cx, axis, '-')) {
            return false;
          }
          cx++;
        }
      }
      if (k == SYM_N_ADD && i > 0 && ctx->nodes[child].kind == SYM_N_NEG) {
        /* '-' ja impresso acima: desenha o OPERANDO do NEG direto */
        sm_u16 op = kid(ctx, child, 0);
        if (!d_expr(ds, ms, op, cx, axis)) {
          return false;
        }
        cx = (sm_u16)(cx + ms->meas[op].w);
        continue;
      }
      if (!d_expr(ds, ms, child, cx, axis)) {
        return false;
      }
      cx = (sm_u16)(cx + ms->meas[child].w);
    }
    return true;
  }
  {
    size_t n = sm_render_linear(ctx, idx, ms->scratch, sizeof(ms->scratch));
    if (n + 1u > sizeof(ms->scratch)) {
      ds->ovf = true;
      return false;
    }
    d_text(ds, ms->scratch, x, axis);
    return true;
  }
}

int sm_render_2d(const sm_parse_ctx* ctx, sm_u16 root, sm_grid* g, sm_u16 top) {
  meas_state ms;
  draw_state ds;
  dims root_dims;
  sm_u16 above;
  sm_u16 below;
  if (root == (sm_u16)-1 || ctx == NULL || g == NULL) {
    return -1;
  }
  ms.ctx = ctx;
  ms.gw = g->w;
  ms.over = false;
  ms.scratch[0] = '\0';
  if (!m_expr(&ms, root, &root_dims)) {
    return -1;
  }
  above = root_dims.base;
  below = (sm_u16)(root_dims.h - root_dims.base);
  if ((sm_u16)(top + above + below + 1u) > g->h) {
    return -1; /* nao cabe em ALTURA: caller cai para linear, nunca corta */
  }
  ds.g = g;
  ds.top = top;
  ds.ovf = false;
  if (!d_expr(&ds, &ms, root, 0, above)) {
    return -1;
  }
  return ds.ovf ? -1 : 0;
}
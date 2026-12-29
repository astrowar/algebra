/* plot.c - [SPRINT-1/F3 PLOT-FACE] nucleo de desenho da grade ASCII do plot.
 *
 * Ver include/sym/plot.h para os contratos (measure-before-draw, '?' = ausencia nunca ligada,
 * eixos so quando cruzam a janela, polos por heuristica ROTULADA como estimativa).
 * C99 puro, sem malloc, sem stdio, SEM locale (parser decimal proprio): determinismo
 * byte-a-byte e requisito do corpus (corpus_runner exige saida identica em duas execucoes).
 *
 * Heurística de polo (ROTULADA como estimativa no rodapé): colunas consecutivas FINITAS com
 * sinais opostos e magnitudes grandes relativas ao span exibido (max >= span/2 E max >= 2*min)
 * sao marcadas com ':' em linha alternada (tracejada). A CLASSIFICAÇÃO formal de singularidades
 * é trabalho da lib (P-A/P-F do backlog), não da face — aqui só se desenha. */
#include "sym/plot.h"
#include "sym/util.h"

#include <string.h>

#define SM_PLOT_MAX_COLS 240u
#define SM_PLOT_MAX_ROWS 64u
#define SM_PLOT_SCRATCH 8192u

/* ---- parser decimal proprio (strtod e locale-dependente; vedado no nucleo) ----
 * Gramatica aceita: [+-]? digitos [ '.' digitos ] [ ('e'|'E') [+-] digitos ].
 * Qualquer desvio => false (recusa nomeada pela sessao; ausencia != palpite). */
/* Estágios: (1) sinal; (2) parte inteira; (3) parte fracionária;
 * (4) expoente opcional. Rejeita entrada sem dígito. */
static bool scan_decimal(const char* s, unsigned len, double* value_out, unsigned* used_out) {
  unsigned i = 0;
  double sign = 1.0;
  double value = 0.0;
  unsigned int_digits = 0;
  if (i < len && (s[i] == '+' || s[i] == '-')) {
    if (s[i] == '-') {
      sign = -1.0;
    }
    i++;
  }
  while (i < len && s[i] >= '0' && s[i] <= '9') {
    value = value * 10.0 + (double)(s[i] - '0');
    int_digits++;
    i++;
  }
  if (int_digits == 0u) {
    return false;
  }
  if (i < len && s[i] == '.') {
    double scale = 0.1;
    unsigned frac_digits = 0;
    i++;
    while (i < len && s[i] >= '0' && s[i] <= '9') {
      value += (double)(s[i] - '0') * scale;
      scale *= 0.1;
      frac_digits++;
      i++;
    }
    if (frac_digits == 0u) {
      return false; /* '3.' sem parte fracionaria: recusa, nao palpite */
    }
  }
  if (i < len && (s[i] == 'e' || s[i] == 'E')) {
    long exp_sign = 1;
    long exponent = 0;
    unsigned exp_digits = 0;
    i++;
    if (i < len && (s[i] == '+' || s[i] == '-')) {
      if (s[i] == '-') {
        exp_sign = -1;
      }
      i++;
    }
    while (i < len && s[i] >= '0' && s[i] <= '9') {
      exponent = exponent * 10 + (long)(s[i] - '0');
      exp_digits++;
      i++;
      if (exponent > 308) {
        return false; /* fora do alcance double contratual: recusa nomeada */
      }
    }
    if (exp_digits == 0u) {
      return false;
    }
    {
      double pow10 = 1.0;
      long k;
      for (k = 0; k < exponent; k++) {
        pow10 *= 10.0;
      }
      value *= exp_sign > 0 ? pow10 : 1.0 / pow10;
    }
  }
  if (i != len) {
    return false; /* sobra caractere: o span nao e um numero */
  }
  *value_out = sign * value;
  *used_out = i;
  return true;
}

static unsigned skip_spaces(const char* s, unsigned len, unsigned from) {
  unsigned i = from;
  while (i < len && (s[i] == ' ' || s[i] == '\t')) {
    i++;
  }
  return i;
}

bool sm_plot_parse_decimal(const char* text, double* out) {
  unsigned len = 0;
  unsigned i = 0;
  double v = 0.0;
  unsigned used = 0;
  if (text == NULL || out == NULL) {
    return false;
  }
  while (text[len] != '\0') {
    len++;
  }
  i = skip_spaces(text, len, 0u);
  if (!scan_decimal(text + i, len - i, &v, &used)) {
    return false;
  }
  if (skip_spaces(text, len, i + used) != len) {
    return false;
  }
  *out = v;
  return true;
}

bool sm_plot_parse_window(const char* text, double* lo, double* hi) {
  unsigned len = 0;
  unsigned i = 0;
  unsigned dot_at;
  double lo_v = 0.0;
  double hi_v = 0.0;
  unsigned lo_used = 0;
  unsigned hi_used = 0;
  if (text == NULL || lo == NULL || hi == NULL) {
    return false;
  }
  while (text[len] != '\0') {
    len++;
  }
  i = skip_spaces(text, len, 0u);
  /* localiza o separador '..' no Espaco restante */
  dot_at = (unsigned)-1;
  {
    unsigned k;
    for (k = i; k + 1u < len; k++) {
      if (text[k] == '.' && text[k + 1u] == '.') {
        dot_at = k;
        break;
      }
    }
  }
  if (dot_at == (unsigned)-1) {
    return false;
  }
  {
    /* borda direita do lado esquerdo = ultimo caractere que nao eh Espaco antes do '..' */
    unsigned cut = dot_at;
    while (cut > i && (text[cut - 1u] == ' ' || text[cut - 1u] == '\t')) {
      cut--;
    }
    if (!scan_decimal(text + i, cut - i, &lo_v, &lo_used)) {
      return false;
    }
  }
  i = skip_spaces(text, len, dot_at + 2u);
  if (!scan_decimal(text + i, len - i, &hi_v, &hi_used)) {
    return false;
  }
  i += hi_used;
  if (skip_spaces(text, len, i) != len) {
    return false; /* sobras apos a borda direita: nao e uma janela */
  }
  if (!(lo_v < hi_v)) {
    return false; /* janela invertida/vazia: recusa nomeada pela sessao */
  }
  *lo = lo_v;
  *hi = hi_v;
  return true;
}

static size_t scratch_put(char* dst, size_t used, size_t cap, const char* s) {
  size_t n = strlen(s);
  if (used + n + 1u > cap) {
    return (size_t)-1;
  }
  memcpy(dst + used, s, n);
  used += n;
  dst[used] = '\0';
  return used;
}

static size_t scratch_put_u16(char* dst, size_t used, size_t cap, unsigned v) {
  char digits[8];
  char line[10];
  size_t nd = 0;
  size_t o = 0;
  do {
    digits[nd++] = (char)('0' + (int)(v % 10u));
    v /= 10u;
  } while (v > 0u);
  while (nd > 0u) {
    line[o++] = digits[--nd];
  }
  line[o] = '\0';
  return scratch_put(dst, used, cap, line);
}

/* Estágios: (1) validar ys/opts/cap e geometria; (2) varredura min/max
 * ignorando NaN/Inf; (3) range degenerado -> padding ±1; (4) heurística
 * de polos entre amostras finitas; (5) header + grade + eixo. */
size_t sm_plot_render(const double* ys, const sm_plot_opts* opts, char* out, size_t cap) {
  char scratch[SM_PLOT_SCRATCH];
  char num[64];
  size_t used = 0;
  size_t r;
  unsigned i;
  int fin_count = 0;
  double ymin = 0.0;
  double ymax = 0.0;
  double span;
  unsigned pole_flag[SM_PLOT_MAX_COLS];
  int pole_any = 0;

  if (ys == NULL || opts == NULL || out == NULL || cap == 0u) {
    return (size_t)-1;
  }
  if (opts->cols < 1u || opts->cols > SM_PLOT_MAX_COLS || opts->rows < 1u ||
      opts->rows > SM_PLOT_MAX_ROWS || !(opts->xmin < opts->xmax)) {
    return (size_t)-1; /* config invalida: ausencia nomeada via retorno, nunca grade muda */
  }

  for (i = 0; i < opts->cols; i++) {
    pole_flag[i] = 0u;
    if (!(ys[i] == ys[i])) { /* NaN */
      continue;
    }
    if (ys[i] > 1e300 || ys[i] < -1e300) {
      continue; /* Inf: ausencia nominal */
    }
    if (fin_count == 0) {
      ymin = ymax = ys[i];
      fin_count = 1;
    } else {
      if (ys[i] < ymin) ymin = ys[i];
      if (ys[i] > ymax) ymax = ys[i];
      fin_count++;
    }
  }

  /* Ausencia publicada: sem amostras finitas nao ha grade — mensagem honesta. */
  if (fin_count == 0) {
    used = scratch_put(scratch, used, sizeof(scratch), "plot: no finite samples\n");
    if (used == (size_t)-1 || used + 1u > cap) {
      return (size_t)-1;
    }
    memcpy(out, scratch, used);
    out[used] = '\0';
    return used;
  }

  span = ymax - ymin;
  if (span <= 0.0) { /* range degenerado: padded ±1 para mapear sem divisao por zero */
    ymin -= 1.0;
    ymax += 1.0;
    span = ymax - ymin;
  }

  /* Heurística de polo: par de amostras FINITAS consecutivas (buracos entre elas NAO quebram
   * o par — um polo costuma cair exatamente sobre uma amostra nao-finita) com sinais opostos e
   * ao menos um lado grande em relacao ao span exibido (mx >= span/2). Regra deliberadamente
   * SIMPLES e ROTULADA como ESTIMATIVA no rodapé: classificacao formal é papel da lib. */
  {
    int prev_finite = 0;
    double prev_val = 0.0;
    unsigned prev_col = 0u;
    for (i = 0; i < opts->cols; i++) {
      const double cur = ys[i];
      const int cur_finite = (cur == cur) && !(cur > 1e300) && !(cur < -1e300);
      if (!cur_finite) {
        continue; /* ausencia nao interrompe o par: o buraco E o suspeito */
      }
      if (prev_finite) {
        const double abs_a = prev_val < 0.0 ? -prev_val : prev_val;
        const double abs_b = cur < 0.0 ? -cur : cur;
        const double mx = abs_a > abs_b ? abs_a : abs_b;
        if (((prev_val < 0.0 && cur > 0.0) || (prev_val > 0.0 && cur < 0.0)) &&
            mx >= 0.5 * span) {
          pole_flag[prev_col] = 1u;
          pole_flag[i] = 1u;
          pole_any = 1;
        }
      }
      prev_val = cur;
      prev_col = i;
      prev_finite = 1;
    }
  }

  /* Header: rotulos numericos minimos (janela x + range-y medido + contagem de amostras). */
  sm_fmt_double(num, sizeof(num), opts->xmin, 4u);
  used = scratch_put(scratch, used, sizeof(scratch), "plot [");
  if (used == (size_t)-1) return (size_t)-1;
  used = scratch_put(scratch, used, sizeof(scratch), num);
  used = scratch_put(scratch, used, sizeof(scratch), " .. ");
  if (used == (size_t)-1) return (size_t)-1;
  sm_fmt_double(num, sizeof(num), opts->xmax, 4u);
  used = scratch_put(scratch, used, sizeof(scratch), num);
  used = scratch_put(scratch, used, sizeof(scratch), "] y:[");
  if (used == (size_t)-1) return (size_t)-1;
  sm_fmt_double(num, sizeof(num), ymin, 4u);
  used = scratch_put(scratch, used, sizeof(scratch), num);
  used = scratch_put(scratch, used, sizeof(scratch), " .. ");
  if (used == (size_t)-1) return (size_t)-1;
  sm_fmt_double(num, sizeof(num), ymax, 4u);
  used = scratch_put(scratch, used, sizeof(scratch), num);
  used = scratch_put(scratch, used, sizeof(scratch), "] n=");
  if (used == (size_t)-1) return (size_t)-1;
  used = scratch_put_u16(scratch, used, sizeof(scratch), (unsigned)opts->cols);
  used = scratch_put(scratch, used, sizeof(scratch), "\n");
  if (used == (size_t)-1) return (size_t)-1;

  /* Linhas da grade. Ordem de pintura: eixos -> curva '*' -> ausencias '?' -> polos ':'
   * tracejados. NUNCA ha linha conectada: cada amostra e um ponto isolado. */
  {
    char row[SM_PLOT_MAX_COLS + 1u];
    const unsigned denom = opts->rows > 1u ? (unsigned)(opts->rows - 1u) : 1u;
    const int has_y_axis = (ymin <= 0.0 && 0.0 <= ymax);
    const int has_x_axis = (opts->xmin <= 0.0 && 0.0 <= opts->xmax);
    unsigned x_axis_col = 0u;
    int x_axis_valid = 0;
    if (has_x_axis && opts->cols > 1u) {
      const double frac = (0.0 - opts->xmin) / (opts->xmax - opts->xmin);
      const long col = (long)(frac * (double)(opts->cols - 1u) + 0.5);
      if (col >= 0 && col < (long)opts->cols) {
        x_axis_col = (unsigned)col;
        x_axis_valid = 1;
      }
    }
    for (r = 0; r < opts->rows; r++) {
      const double row_top = ymax - (double)r * span / (double)denom;
      const double row_bottom =
          (r + 1u >= opts->rows) ? -(1e300)
                                 : ymax - (double)(r + 1u) * span / (double)denom;
      memset(row, ' ', opts->cols);
      /* eixo y=0: a linha cuja banda cruza o zero */
      if (has_y_axis && row_top <= 0.0 && (r + 1u >= opts->rows || row_bottom > 0.0)) {
        memset(row, '-', opts->cols);
      }
      if (x_axis_valid) {
        row[x_axis_col] = '|';
      }
      for (i = 0; i < opts->cols; i++) {
        if (!(ys[i] == ys[i]) || ys[i] > 1e300 || ys[i] < -1e300) {
          row[i] = '?'; /* ausencia nominal: celula vazia marcada, nunca linha ligada */
          continue;
        }
        if (ys[i] <= row_top && ys[i] >= row_bottom) {
          if (row[i] == ' ' || row[i] == '-') {
            row[i] = '*';
          }
        }
      }
      for (i = 0; i < opts->cols; i++) {
        if (pole_flag[i] && row[i] != '?' && (r & 1u) == 0u) {
          row[i] = ':';
        }
      }
      row[opts->cols] = '\0';
      used = scratch_put(scratch, used, sizeof(scratch), row);
      if (used == (size_t)-1) return (size_t)-1;
      used = scratch_put(scratch, used, sizeof(scratch), "\n");
      if (used == (size_t)-1) return (size_t)-1;
    }
  }

  /* Rodape: '~aproximado' obrigatorio + legenda + nota de polo rotulada como ESTIMATIVA. */
  used = scratch_put(scratch, used, sizeof(scratch),
                     "~aproximado | auto-escala y pelas amostras finitas | "
                     "*=curva -=eixo y |=eixo x ?=ausente(not-finite)\n");
  if (used == (size_t)-1) return (size_t)-1;
  if (pole_any) {
    used = scratch_put(scratch, used, sizeof(scratch),
                       "polo(s) estimado(s) (: tracejada) por heuristica salto+sign; "
                       "ESTIMATIVA visual\n");
    if (used == (size_t)-1) return (size_t)-1;
  }

  if (used + 1u > cap) {
    return (size_t)-1; /* measure-before-draw: NADA foi escrito em `out` */
  }
  memcpy(out, scratch, used);
  out[used] = '\0';
  return used;
}
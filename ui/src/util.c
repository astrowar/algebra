/* util.c - implementacao dos utilitarios. Ver sym/util.h. */
#include "sym/util.h"
#include <string.h>

size_t sm_strlen(const char* s) {
  size_t n = 0;
  while (s[n] != '\0') {
    n++;
  }
  return n;
}

bool sm_streq(const char* a, const char* b) {
  size_t i = 0;
  while (a[i] != '\0' && b[i] != '\0') {
    if (a[i] != b[i]) {
      return false;
    }
    i++;
  }
  return a[i] == b[i];
}

bool sm_span_eq(const char* s, unsigned off_a, unsigned len_a,
                unsigned off_b, unsigned len_b) {
  unsigned i;
  if (len_a != len_b) {
    return false;
  }
  for (i = 0; i < len_a; i++) {
    if (s[off_a + i] != s[off_b + i]) {
      return false;
    }
  }
  return true;
}

size_t sm_cpy(char* dst, size_t cap, const char* src) {
  size_t n = 0;
  if (cap == 0) {
    return sm_strlen(src);
  }
  while (src[n] != '\0' && n + 1u < cap) {
    dst[n] = src[n];
    n++;
  }
  dst[n] = '\0';
  return sm_strlen(src);
}

void sm_buf_init(sm_buf* b, char* p, size_t cap) {
  b->p = p;
  b->cap = cap;
  b->len = 0;
  b->ovf = false;
}

static void buf_put(sm_buf* b, char c) {
  if (b->len + 1u >= b->cap) {
    b->ovf = true;
    if (b->p == NULL) {
      b->len++; /* modo medida: conta o caractere perdido */
    }
    return;
  }
  if (b->p != NULL) {
    b->p[b->len] = c;
  }
  b->len++;
}

bool sm_buf_puts(sm_buf* b, const char* s) {
  while (*s != '\0') {
    buf_put(b, *s);
    s++;
  }
  return !b->ovf;
}

bool sm_buf_ch(sm_buf* b, char c) {
  buf_put(b, c);
  return !b->ovf;
}

bool sm_buf_int(sm_buf* b, long v) {
  char tmp[24];
  bool neg = false;
  unsigned long u;
  int i = 0;
  if (v < 0) {
    neg = true;
    u = (unsigned long)(-(v + 1)) + 1UL; /* evita overflow de LONG_MIN */
  } else {
    u = (unsigned long)v;
  }
  do {
    tmp[i++] = (char)('0' + (int)(u % 10UL));
    u /= 10UL;
  } while (u > 0);
  if (neg) {
    buf_put(b, '-');
  }
  while (i > 0) {
    buf_put(b, tmp[--i]);
  }
  return !b->ovf;
}

bool sm_buf_ok(const sm_buf* b) { return !b->ovf; }
/* [SPRINT-1/F3 PLOT-FACE] ver declaracao em util.h: decimal fixo sem stdio/locale. */
#include <math.h> /* fabs apenas como guard de alcance; nada de I/O no nucleo */

size_t sm_fmt_double(char* dst, size_t cap, double v, unsigned decimals) {
  static const long long kPow10[10] = {1LL, 10LL, 100LL, 1000LL, 10000LL, 100000LL,
                                       1000000LL, 10000000LL, 100000000LL, 1000000000LL};
  char digits[24];   /* fase reversa dos algarismos de uma parte */
  char assembled[64];
  size_t nd = 0;
  size_t o = 0;
  bool neg = false;
  long long int_part;
  long long frac_part;
  if (dst == NULL || cap == 0u) {
    return 0u;
  }
  if (decimals > 9u) {
    decimals = 9u;
  }
  if (v != v) { /* NaN: ausencia nominal deterministica */
    if (cap < 4u) {
      return 3u;
    }
    memcpy(dst, "nan", 3u);
    dst[3] = '\0';
    return 3u;
  }
  if (v < 0.0) {
    neg = true;
    v = -v;
  }
  if (v >= 1e12) { /* alcance contratual estourado: sentinela, nunca truncamento mudo */
    if (cap < 4u) {
      return 3u;
    }
    memcpy(dst, "big", 3u);
    dst[3] = '\0';
    return 3u;
  }
  {
    long long mantissa = (long long)(v * (double)kPow10[decimals] + 0.5); /* meia-unidade */
    int_part = mantissa / kPow10[decimals];
    frac_part = mantissa % kPow10[decimals];
  }
  if (neg) {
    assembled[o++] = '-';
  }
  do {
    digits[nd++] = (char)('0' + (int)(int_part % 10LL));
    int_part /= 10LL;
  } while (int_part > 0);
  while (nd > 0u) {
    assembled[o++] = digits[--nd];
  }
  if (decimals > 0u) {
    assembled[o++] = '.';
    do {
      digits[nd++] = (char)('0' + (int)(frac_part % 10LL));
      frac_part /= 10LL;
    } while (nd < decimals); /* completa com zeros a esquerda quando necessario */
    while (nd > 0u) {
      assembled[o++] = digits[--nd];
    }
  }
  if (o + 1u > cap) {
    return o; /* mede primeiro: escrita so quando cabe (politica do modulo) */
  }
  memcpy(dst, assembled, o);
  dst[o] = '\0';
  return o;
}

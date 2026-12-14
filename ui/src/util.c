/* util.c - implementacao dos utilitarios. Ver sym/util.h. */
#include "sym/util.h"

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
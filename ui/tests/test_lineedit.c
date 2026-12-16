/* test_lineedit.c - editor de linha: insercao, backspace, cursor, historico,
 * limites. Sem terminal: eco capturado em vetor. */
#include "harness.h"
#include "sym/lineedit.h"
#include <stdio.h>

typedef struct {
  char log[512];
  size_t n;
} cap_io;

static void cap_putc(void* user, int c) {
  cap_io* ci = (cap_io*)user;
  if (ci->n + 1 < sizeof(ci->log)) {
    ci->log[ci->n++] = (char)c;
    ci->log[ci->n] = '\0';
  }
}

#define NULL_() ((char*)0)

static void feed_str(sm_edit* e, cap_io* ci, const char* s) {
  sm_echo io;
  io.user = ci;
  io.putc = cap_putc;
  while (*s != '\0') {
    sm_edit_feed(e, &io, (unsigned char)*s, NULL_(), 0);
    s++;
  }
}

static void test_insert_bs(void) {
  sm_edit e;
  cap_io ci;
  char line[64];
  memset(&ci, 0, sizeof(ci));
  sm_edit_init(&e);
  feed_str(&e, &ci, "abc");
  HT_CHECK(e.len == 3 && e.pos == 3);
  /* backspace visual (DEL) apaga 'c' */
  feed_str(&e, &ci, "\x7f");
  HT_CHECK(e.len == 2);
  feed_str(&e, &ci, "z");
  HT_CHECK_STR(e.buf, "abz");
  /* seta esquerda + inserir no meio */
  feed_str(&e, &ci, "\x1b[D\x1b[D");
  HT_CHECK(e.pos == 1);
  feed_str(&e, &ci, "X");
  HT_CHECK_STR(e.buf, "aXbz");
  /* ENTER conclui a linha */
  {
    sm_echo io;
    bool done;
    io.user = &ci;
    io.putc = cap_putc;
    done = sm_edit_feed(&e, &io, '\r', line, sizeof(line));
    (void)done;
  }
  HT_CHECK(e.len == 0); /* reset apos ENTER */
  if (ht_failures > 0) {
    printf("  eco: [%s]\n", ci.log);
  }
}

static void test_history(void) {
  sm_edit e;
  cap_io ci;
  char line[64];
  sm_echo io;
  memset(&ci, 0, sizeof(ci));
  io.user = &ci;
  io.putc = cap_putc;
  sm_edit_init(&e);
  feed_str(&e, &ci, "primeira\r");
  feed_str(&e, &ci, "segunda\r");
  HT_CHECK(e.hist_n == 2);
  /* setCima traz a mais recente */
  sm_edit_feed(&e, &io, 27, line, sizeof(line));
  sm_edit_feed(&e, &io, '[', line, sizeof(line));
  sm_edit_feed(&e, &io, 'A', line, sizeof(line));
  HT_CHECK_STR(e.buf, "segunda");
  sm_edit_feed(&e, &io, 27, line, sizeof(line));
  sm_edit_feed(&e, &io, '[', line, sizeof(line));
  sm_edit_feed(&e, &io, 'A', line, sizeof(line));
  HT_CHECK_STR(e.buf, "primeira");
  /* setCima alem do topo nao avanca */
  sm_edit_feed(&e, &io, 27, line, sizeof(line));
  sm_edit_feed(&e, &io, '[', line, sizeof(line));
  sm_edit_feed(&e, &io, 'A', line, sizeof(line));
  HT_CHECK_STR(e.buf, "primeira");
  /* setCima volta ao que estava sendo digitado... nada: salva foi "primeira" */
  sm_edit_feed(&e, &io, 27, line, sizeof(line));
  sm_edit_feed(&e, &io, '[', line, sizeof(line));
  sm_edit_feed(&e, &io, 'B', line, sizeof(line));
  HT_CHECK_STR(e.buf, "segunda");
  sm_edit_reset(&e);
}

static void test_limit_size(void) {
  sm_edit e;
  cap_io ci;
  size_t i;
  memset(&ci, 0, sizeof(ci));
  sm_edit_init(&e);
  for (i = 0; i < SYM_UI_MAX_LINE + 50; i++) {
    feed_str(&e, &ci, "ab");
  }
  HT_CHECK(e.len <= SYM_UI_MAX_LINE - 1u); /* limite duro respeitado */
  sm_edit_reset(&e);
}

static void test_ctrl_c_clears_line(void) {
  sm_edit e;
  cap_io ci;
  memset(&ci, 0, sizeof(ci));
  sm_edit_init(&e);
  feed_str(&e, &ci, "abc");
  feed_str(&e, &ci, "primeira\r"); /* entra no historico */
  feed_str(&e, &ci, "xyz");
  feed_str(&e, &ci, "\x03");       /* Ctrl+C limpa SEM sair */
  HT_CHECK(e.len == 0 && e.pos == 0 && e.buf[0] == '\0');
  HT_CHECK(e.hist_n == 1);          /* historico preservado */
  HT_CHECK(!e.nav_active);
  /* a linha continua digitavel depois do Ctrl+C */
  feed_str(&e, &ci, "de novo");
  HT_CHECK_STR(e.buf, "de novo");
}

int main(void) {
  HT_RUN(test_insert_bs);
  HT_RUN(test_history);
  HT_RUN(test_ctrl_c_clears_line);
  HT_RUN(test_limit_size);
  return HT_SUMMARY();
}
/* test_lineedit.c - editor de linha: insercao, backspace, cursor, historico,
 * limites. Sem terminal: eco capturado em vetor. */
#include "harness.h"
#include "sym/lineedit.h"
#include "sym/util.h"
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

typedef struct {
  int calls;
  char last_prefix[32];
} fake_ctx;

/* Hook falso de completion: 'dif' -> 'diff' (unico), 'diff' -> 'diff'
 * (exato), 'qq' -> 'zzz' (nao-extensao: o editor deve recusar). */
static int fake_complete(void* user, const char* prefix, unsigned prefix_len,
                         char* replacement, size_t cap) {
  fake_ctx* f = (fake_ctx*)user;
  unsigned i;
  f->calls++;
  for (i = 0; i < prefix_len && i + 1u < sizeof(f->last_prefix); i++) {
    f->last_prefix[i] = prefix[i];
  }
  f->last_prefix[i] = '\0';
  if (prefix_len == 3u && memcmp(prefix, "dif", 3u) == 0) {
    sm_cpy(replacement, cap, "diff");
    return 1;
  }
  if (prefix_len == 4u && memcmp(prefix, "diff", 4u) == 0) {
    sm_cpy(replacement, cap, "diff");
    return 1;
  }
  if (prefix_len == 2u && memcmp(prefix, "qq", 2u) == 0) {
    sm_cpy(replacement, cap, "zzz"); /* nao-extensao: defesa do editor */
    return 1;
  }
  return 0; /* nenhum/ambiguo */
}

static void feed_str_hook(sm_edit* e, cap_io* ci, const char* s,
                          fake_ctx* ctx) {
  sm_echo io;
  memset(&io, 0, sizeof(io));
  io.user = ci;
  io.putc = cap_putc;
  if (ctx != NULL) {
    io.complete_user = ctx;
    io.complete = fake_complete;
  }
  while (*s != '\0') {
    sm_edit_feed(e, &io, (unsigned char)*s, NULL_(), 0);
    s++;
  }
}

static void feed_str(sm_edit* e, cap_io* ci, const char* s) {
  feed_str_hook(e, ci, s, NULL);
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

static void test_completion_unique(void) {
  sm_edit e;
  cap_io ci;
  fake_ctx f;
  memset(&ci, 0, sizeof(ci));
  memset(&f, 0, sizeof(f));
  sm_edit_init(&e);
  feed_str_hook(&e, &ci, "dif\t", &f);
  HT_CHECK(f.calls == 1);
  HT_CHECK_STR(f.last_prefix, "dif");
  HT_CHECK_STR(e.buf, "diff");
  HT_CHECK(e.pos == 4 && e.len == 4);
  HT_CHECK_STR(ci.log, "diff"); /* eco so do sufixo 'f' alem do digitado */
}

static void test_completion_after_delimiter_and_space(void) {
  sm_edit e;
  cap_io ci;
  fake_ctx f;
  memset(&ci, 0, sizeof(ci));
  memset(&f, 0, sizeof(f));
  sm_edit_init(&e);
  feed_str_hook(&e, &ci, "eval(dif\t", &f);
  HT_CHECK_STR(e.buf, "eval(diff");
  HT_CHECK(e.pos == 9);
  sm_edit_reset(&e);
  memset(&f, 0, sizeof(f));
  feed_str_hook(&e, &ci, "x + dif\t", &f);
  HT_CHECK_STR(e.buf, "x + diff");
}

static void test_completion_exact_noop_and_no_candidate(void) {
  sm_edit e;
  cap_io ci;
  fake_ctx f;
  memset(&ci, 0, sizeof(ci));
  memset(&f, 0, sizeof(f));
  sm_edit_init(&e);
  feed_str_hook(&e, &ci, "diff\t", &f); /* ja completo: no-op */
  HT_CHECK(f.calls == 1);
  HT_CHECK_STR(e.buf, "diff");
  HT_CHECK(e.pos == 4);
  sm_edit_reset(&e);
  memset(&f, 0, sizeof(f));
  feed_str_hook(&e, &ci, "zz\t", &f); /* sem candidato: no-op */
  HT_CHECK(f.calls == 1);
  HT_CHECK_STR(e.buf, "zz");
  HT_CHECK(e.pos == 2);
}

static void test_completion_empty_and_mid_token(void) {
  sm_edit e;
  cap_io ci;
  fake_ctx f;
  memset(&ci, 0, sizeof(ci));
  memset(&f, 0, sizeof(f));
  sm_edit_init(&e);
  feed_str_hook(&e, &ci, "  \t", &f); /* prefixo vazio: hook nem chamado */
  HT_CHECK(f.calls == 0);
  HT_CHECK_STR(e.buf, "  ");
  sm_edit_reset(&e);
  memset(&f, 0, sizeof(f));
  feed_str_hook(&e, &ci, "diff\x1b[D\x1b[D\t", &f);
  HT_CHECK(e.pos == 2);
  HT_CHECK(f.calls == 0); /* meio do token: comportamento historico */
  HT_CHECK_STR(e.buf, "diff");
}

static void test_completion_without_hook_and_non_extension(void) {
  sm_edit e;
  cap_io ci;
  fake_ctx f;
  memset(&ci, 0, sizeof(ci));
  sm_edit_init(&e);
  feed_str(&e, &ci, "dif\t"); /* sem hook: TAB ignorado como antes */
  HT_CHECK_STR(e.buf, "dif");
  memset(&f, 0, sizeof(f));
  sm_edit_reset(&e);
  feed_str_hook(&e, &ci, "qq\t", &f); /* 'zzz' nao estende 'qq': recusado */
  HT_CHECK(f.calls == 1);
  HT_CHECK_STR(e.buf, "qq");
}

int main(void) {
  HT_RUN(test_insert_bs);
  HT_RUN(test_history);
  HT_RUN(test_ctrl_c_clears_line);
  HT_RUN(test_limit_size);
  HT_RUN(test_completion_unique);
  HT_RUN(test_completion_after_delimiter_and_space);
  HT_RUN(test_completion_exact_noop_and_no_candidate);
  HT_RUN(test_completion_empty_and_mid_token);
  HT_RUN(test_completion_without_hook_and_non_extension);
  return HT_SUMMARY();
}
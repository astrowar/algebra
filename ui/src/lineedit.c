/* lineedit.c - editor de linha por fluxo de bytes (sym/lineedit.h).
 *
 * Sem stdio: todo eco sai por io->putc. Redesenho apos navegacao de historico usa
 * apenas caracteres imprimiveis (CR, espacos, backspace) — funciona em terminal
 * burro; nenhum ANSI eh emitido por padrao. Sequencias decodificadas: ESC [ A/B/C/D
 * (cima/baixo/direita/esquerda); qualquer outra sequencia ESC e ignorada.
 */
#include "sym/lineedit.h"
#include "sym/util.h"

void sm_edit_init(sm_edit* e) {
  e->len = 0;
  e->pos = 0;
  e->hist_n = 0;
  e->hist_ix = 0;
  e->nav_active = false;
  e->saved_len = 0;
  e->esc_stage = 0;
  e->buf[0] = '\0';
}

void sm_edit_reset(sm_edit* e) {
  e->len = 0;
  e->pos = 0;
  e->hist_ix = e->hist_n;
  e->nav_active = false;
  e->saved_len = 0;
  e->esc_stage = 0;
  e->buf[0] = '\0';
}

static void echo_str(const sm_echo* io, const char* s) {
  while (*s != '\0') {
    io->putc(io->user, (unsigned char)*s);
    s++;
  }
}

static void load_hist_line(sm_edit* e, sm_u16 ix) {
  sm_cpy(e->buf, sizeof(e->buf), e->hist[ix]);
  e->len = (sm_u16)sm_strlen(e->buf);
  e->pos = e->len;
}

/* Redesenho portavel: CR, conteudo, espacos de limpeza, CR, backspaces ao cursor. */
static void redraw(sm_edit* e, const sm_echo* io, unsigned old_len) {
  unsigned i;
  io->putc(io->user, '\r');
  for (i = 0; i < e->len; i++) {
    io->putc(io->user, (unsigned char)e->buf[i]);
  }
  {
    unsigned clear = (old_len > e->len) ? old_len - e->len : 0;
    for (i = 0; i < clear; i++) {
      io->putc(io->user, ' ');
    }
  }
  io->putc(io->user, '\r');
  for (i = 0; i + e->pos < e->len; i++) {
    io->putc(io->user, '\b');
  }
}

static bool insert_char(sm_edit* e, const sm_echo* io, char c) {
  if (e->len + 1u >= SYM_UI_MAX_LINE) {
    return false; /* limite de tamanho: entrada extra e ignorada com clareza */
  }
  {
    unsigned i;
    for (i = e->len; i > e->pos; i--) {
      e->buf[i] = e->buf[i - 1u];
    }
    e->buf[e->pos] = c;
    e->len++;
    e->pos++;
    e->buf[e->len] = '\0';
  }
  /* [ECHO-CHANNEL] O caractere entra no buffer SEMPRE; aqui so se decide se ele tambem vai a tela.
   * Com o driver do terminal ecoando, mandar de novo desenha a linha duas vezes (medido na tela do
   * dono). Redraws de historico/backspace/Ctrl+C nao passam por este ponto: sao informacao. */
  if (!io->mute_insertion) {
    io->putc(io->user, c);
  }
  return true;
}

static void delete_before(sm_edit* e, const sm_echo* io) {
  if (e->pos == 0) {
    return;
  }
  {
    unsigned i;
    for (i = e->pos; i < e->len; i++) {
      e->buf[i - 1u] = e->buf[i];
    }
    e->len--;
    e->pos--;
    e->buf[e->len] = '\0';
  }
  echo_str(io, "\b \b");
}

static void nav_up(sm_edit* e, const sm_echo* io) {
  unsigned old_len = e->len;
  if (!e->nav_active) {
    if (e->hist_n == 0) {
      return;
    }
    sm_cpy(e->saved, sizeof(e->saved), e->buf);
    e->saved_len = e->len;
    e->nav_active = true;
    e->hist_ix = e->hist_n;
  }
  if (e->hist_ix > 0) {
    e->hist_ix--;
    load_hist_line(e, e->hist_ix);
    redraw(e, io, old_len);
  }
}

static void nav_down(sm_edit* e, const sm_echo* io) {
  unsigned old_len = e->len;
  if (!e->nav_active) {
    return;
  }
  e->hist_ix++;
  if (e->hist_ix >= e->hist_n) {
    e->nav_active = false;
    sm_cpy(e->buf, sizeof(e->buf), e->saved);
    e->len = e->saved_len;
    e->pos = e->len;
    e->buf[e->len] = '\0';
  } else {
    load_hist_line(e, e->hist_ix);
  }
  redraw(e, io, old_len);
}

void sm_edit_history_push(sm_edit* e, const char* line) {
  unsigned dst;
  if (line[0] == '\0') {
    return;
  }
  if (e->hist_n < SYM_UI_HISTORY_LINES) {
    dst = e->hist_n++;
  } else {
    unsigned i;
    for (i = 0; i + 1u < SYM_UI_HISTORY_LINES; i++) {
      sm_cpy(e->hist[i], sizeof(e->hist[i]), e->hist[i + 1u]);
    }
    dst = SYM_UI_HISTORY_LINES - 1u;
  }
  sm_cpy(e->hist[dst], sizeof(e->hist[dst]), line);
}

bool sm_edit_feed(sm_edit* e, const sm_echo* io, unsigned char b, char* out,
                  size_t outcap) {
  /* decodificador VT100 minimo */
  if (e->esc_stage == 1) {
    e->esc_stage = (b == '[') ? 2u : 0u;
    return false;
  }
  if (e->esc_stage == 2) {
    e->esc_stage = 0;
    switch (b) {
      case 'A': nav_up(e, io); break;
      case 'B': nav_down(e, io); break;
      case 'C':
        if (e->pos < e->len) {
          e->pos++;
        }
        break;
      case 'D':
        if (e->pos > 0) {
          e->pos--;
        }
        break;
      default: break; /* sequencia desconhecida: ignorada, sem palpite */
    }
    return false;
  }
  if (b == SYM_KEY_ESC) {
    e->esc_stage = 1u;
    return false;
  }
  if (b == SYM_KEY_ENTER || b == SYM_KEY_NEWLINE) {
    if (out != NULL && outcap > 0) {
      out[0] = '\0';
      sm_cpy(out, outcap, e->buf);
    }
    io->putc(io->user, '\n');
    sm_edit_history_push(e, e->buf);
    sm_edit_reset(e);
    return true;
  }
  if (b == SYM_KEY_BS || b == SYM_KEY_DEL) {
    delete_before(e, io);
    return false;
  }
  if (b == SYM_KEY_CTRL_C) {
    /* Ctrl+C: limpa a linha atual mantendo o historico; a sessao continua.
     * Redesenho com o comprimento antigo apaga o que estava na tela. */
    {
      unsigned old_len = e->len;
      e->len = 0;
      e->pos = 0;
      e->buf[0] = '\0';
      e->nav_active = false;
      e->saved_len = 0;
      e->hist_ix = e->hist_n;
      e->esc_stage = 0;
      redraw(e, io, old_len);
    }
    return false;
  }
  if (b >= 32u && b < 127u) {
    insert_char(e, io, (char)b);
    return false;
  }
  return false; /* TAB e demais controles: ignorados (documentado) */
}
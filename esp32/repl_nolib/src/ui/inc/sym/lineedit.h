/* sym_lineedit.h - editor de linha por FLUXO DE BYTES, sem stdio.
 *
 * O hospede fornece: teclas (bytes, incluindo sequencias ESC [ A..D) e um callback de
 * eco (putc). O nucleo decide tudo (insert, backspace, setas, historico) e devolve a
 * linha completa quando ve ENTER. Sem locale, sem termcap: apenas o subconjunto VT100
 * basico (ESC [ A/B/C/D) eh decodificado aqui; teclas desconhecidas sao ignoradas.
 */
#ifndef SYM_UI_LINEEDIT_H
#define SYM_UI_LINEEDIT_H

#ifdef __cplusplus
extern "C" {
#endif
#define SYM_UI_C_HEADER

#include "sym/types.h"

/* Códigos de controle aceitos alem dos bytes ASCII literais. */
enum {
  SYM_KEY_ENTER = '\r',   /* tambem aceita '\n' */
  SYM_KEY_NEWLINE = '\n',
  SYM_KEY_BS = 8,
  SYM_KEY_TAB = 9,
  SYM_KEY_CTRL_C = 3,     /* limpa a linha atual SEM encerrar a sessao */
  SYM_KEY_ESC = 27,
  SYM_KEY_DEL = 127       /* backspace visual (apaga para tras) */
};

typedef struct {
  char buf[SYM_UI_MAX_LINE];      /* conteudo atual */
  sm_u16 len;                     /* bytes usados */
  sm_u16 pos;                     /* cursor em bytes */
  char hist[SYM_UI_HISTORY_LINES][SYM_UI_MAX_LINE];
  sm_u16 hist_n;                  /* linhas gravadas */
  sm_u16 hist_ix;                 /* indice de navegacao (= hist_n => digitando) */
  char saved[SYM_UI_MAX_LINE];    /* linha em edicao salva durante navegacao */
  sm_u16 saved_len;
  bool nav_active;                /* true enquanto navega o historico */
  unsigned char esc_stage;        /* 0=normal, 1=viu ESC, 2=viu ESC [ */
} sm_edit;

/* Callback de saida do editor (eco). user é passado de volta. */
typedef struct {
  void* user;
  void (*putc)(void* user, int c);
  /* [ECHO-CHANNEL] mute_insertion suprime APENAS o eco puro da inserção de caractere.
   *
   * Por que existe: num console com echo do driver ligado, cada tecla ja e desenhada pelo sistema;
   * o eco do nucleo repetia a linha no ENTER e tudo aparecia duas vezes. Suprimir só a INSERÇÃO
   * (e nao os redesenhos de histórico/backspace/Ctrl+C) mantém um unico autor visível sem perder
   *nenhum dos redraws que sao informacao, nao repetição. Falso = comportamento historico integral. */
  bool mute_insertion;
} sm_echo;

void sm_edit_init(sm_edit* e);
void sm_edit_reset(sm_edit* e);          /* limpa buffer mantendo historico */

/* Alimenta um byte. Retorna true quando uma linha foi concluida (ENTER): nesse caso
 * `out` recebe a linha (sem NL) e o historico/grave. demais chamadas ecoam via io. */
bool sm_edit_feed(sm_edit* e, const sm_echo* io, unsigned char b, char* out, size_t outcap);

/* Historico: adiciona linha nao-vazia ao ring (usado pela sessao apos ENTER). */
void sm_edit_history_push(sm_edit* e, const char* line);

#ifdef __cplusplus
}
#endif

#endif /* SYM_UI_LINEEDIT_H */
/* sym_session.h - loop de comandos: linha completa -> saida por callback.
 *
 * A sessao e REENTRANTE: todo estado vive em sm_session, nada de globais mutaveis.
 * Saida exclusivamente por io->puts (string NUL-terminated); entrada por linhas prontas
 * (o editor de linha alimenta sm_session_run_line). Sem stdio no nucleo.
 */
#ifndef SYM_UI_SESSION_H
#define SYM_UI_SESSION_H

#ifdef __cplusplus
extern "C" {
#endif
#define SYM_UI_C_HEADER

#include "sym/types.h"
#include "sym/engine.h"
#include "sym/parser.h"
#include "sym/render.h"
#include "sym/lineedit.h"

typedef struct {
  void* user;
  void (*puts)(void* user, const char* s); /* string sem NL obrigatorio */
} sm_io;

typedef struct {
  const sm_engine* engine;   /* tabela do motor (adaptador C++ ou test engine) */
  sm_io io;                  /* saida */
  sm_render_opts ropts;      /* formato/largura configuraveis */
  sm_parse_ctx pctx;         /* arena de analise reutilizavel */
  sm_edit edit;              /* editor de linha (opcional para testes de comando) */
  char prompt[16];           /* prompt impresso pelo hospede; a sessao nao o imprime */
  bool show_conditions;      /* sempre true por padrao; condicoes nunca descartadas */
  bool quit_requested;       /* "quit"/"exit" pedem encerrar o REPL */
  char argbuf[SYM_UI_MAX_ARGS][SYM_UI_MAX_LINE]; /* storage dos args da linha atual */
  sm_u16 cmd_count;          /* comandos executados nesta sessao */
} sm_session;

void sm_session_init(sm_session* s, const sm_engine* engine, sm_io io);

/* Executa UMA linha pronta (ja sem quebra de linha). Saida somente via io.
 * Retorna o mesmo sm_status da operacao de motor correspondente, ou SMU_OK quando
 * foi comando de sessao (help/version/format/...) ou erro de apresentacao. */
sm_status sm_session_run_line(sm_session* s, const char* line);

/* Loop sobre o editor: le bytes arbitrarios (stdio no adaptador, vetor nos testes)
 * ate linha completa e executa. Encerra em quit/exit ou fim da entrada. */
void sm_session_repl(sm_session* s, const unsigned char* input, size_t input_len);

#ifdef __cplusplus
}
#endif

#endif /* SYM_UI_SESSION_H */
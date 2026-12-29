/* session_internal.h - ligacao entre os modulos de session.c (Fase 2 do
 * refactor do REPL): session.c, session_expand.c e session_cmds.c.
 * Apenas funcoes compartilhadas entre arquivos; o resto permanece static
 * no modulo dono. Nao e API publica: nao instalar nem documentar fora do ui/. */
#ifndef SYM_UI_SESSION_INTERNAL_H
#define SYM_UI_SESSION_INTERNAL_H

#include "sym/session.h"

/* Resultado da expansao de bindings numa linha (tipo compartilhado da
 * assinatura de expand_bindings; definicao movida para aqui na Fase 2). */
typedef enum { EXP_OK = 0, EXP_UNSET_LAST, EXP_OVERFLOW, EXP_CYCLE,
               /* [DECL-FIRST] aplicacao fora da declaracao: argumento nao e a variável
                * declarada ou forma incloseda — recusa NOMEADA acionável. */
               EXP_BAD_APPL } exp_rc;

/* Revision de compilacao (preenchida pelo build do adaptador via git; sem git
 * o macro some e o banner omite a rev — ausencia nomeada, nunca inventada). */
#ifndef SMU_REV
#define SMU_REV ""
#endif

/* emit (session.c) */
void emit_err(sm_session* s, sm_err_cat cat, unsigned col0, const char* msg);
void emit_result(sm_session* s, sm_status st, const sm_result* res);

/* primitivas lexicas (session.c) */
const char* skip_ws(const char* s);
bool ident_start(char c);
bool ident_cont(char c);
bool copy_arg(char* dst, const char* src, unsigned start, unsigned end);
bool split_args(sm_session* s, const char* inner, unsigned inner_len,
                char** argv, unsigned* argc, unsigned base_col);

/* bindings/expansao (session_expand.c) */
bool span_same(const char* a, unsigned la, const char* b);
bool reserved_name(const char* nm, unsigned len);
bool close_to_catalog(const char* nm, unsigned len);
const sm_binding* find_var(const sm_session* s, const char* nm, unsigned len);
bool decl_function_var(const char* expr, char* var_out, size_t cap);
exp_rc expand_bindings(sm_session* s, const char* src, unsigned* err_col);
bool has_binding_ref(const sm_session* s, const char* line);

/* comandos de sessao (session_cmds.c) */
bool build_assume_spec(const sm_session* s, char* out, size_t cap);
sm_status run_plot(sm_session* s, const char* line, unsigned open_paren,
                   const char* closer);
bool run_session_cmd(sm_session* s, const char* line);

/* declaracao de funcoes (session.c; chamado por run_session_cmd) */
bool notify_declare(sm_session* s, const char* nm, unsigned len,
                    const char* var, unsigned vlen, bool remove);

#endif /* SYM_UI_SESSION_INTERNAL_H */


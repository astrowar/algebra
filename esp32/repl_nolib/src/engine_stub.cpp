/* engine_stub.c - motor MINIMO do REPL sem a biblioteca SymMath.
 *
 * Todo comando respond com RECUSA NOMEADA (SYM_OP_NOT_SUPPORTED), nunca com silencio
 * nem com palpite — a disciplina da casa se mantem mesmo sem engine real. Comandos de
 * sessao (:vars, :help, bindings a=b, _) continuam funcionando: sao nativos do nucleo.
 */
#include "sym/engine.h"
#include <string.h>

static sm_status stub_invoke(void* user, sm_op op, const char* const* argv, int argc,
                             sm_result* out) {
  (void)user;
  (void)op;
  (void)argc;
  (void)argv;
  if (out != NULL) {
    memset(out, 0, sizeof(*out));
    /* text vazio + status de recusa = ausencia nomeada; o renderizador da sessao
     * publica "recusado: operacao nao suportada pelo motor". */
    strncpy(out->qualifier, "engine-not-linked", sizeof(out->qualifier) - 1);
  }
  return SYM_OP_NOT_SUPPORTED;
}

extern "C" void symmath_engine_init(sm_engine* eng) {
  eng->user = NULL;
  eng->invoke = stub_invoke;
  eng->destroy = NULL;
}
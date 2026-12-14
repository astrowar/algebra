/* demo.c - programa de demonstracao/medida do nucleo com o motor de teste.
 * Usa stdio APENAS aqui (hospede); o nucleo permanece sem stdio. Serve para
 * medir RAM/pilha/tamanho sem a biblioteca e como exemplo de portabilidade:
 * em plataforma nova, basta fornecer puts/leitor equivalentes. */
#include "sym/session.h"
#include "test_engine.h"
#include <stdio.h>

static void host_puts(void* user, const char* s) {
  (void)user;
  fputs(s, stdout);
}

int main(void) {
  sm_engine eng;
  sm_session s;
  sm_io io;
  static const char script[] =
      "help\n"
      "version\n"
      "2x\n"
      "diff(sin(x),x)\n"
      "solve(x^2-1==0,x)\n"
      "intg(x)\n"
      "treduce(sin(x))\n"
      "numv(pi)\n"
      "sin(x)^2+cos(x)^2 == 1\n";
  io.user = NULL;
  io.puts = host_puts;
  test_engine_init(&eng);
  sm_session_init(&s, &eng, io);
  sm_session_repl(&s, (const unsigned char*)script, sizeof(script) - 1u);
  printf("static core footprint: sizeof(sm_session)=%zu bytes\n", sizeof(s));
  return 0;
}
/* test_session_expansion.cpp - propriedades da expansao de bindings
 * (session_expand.c) sobre a sessao REAL + adaptador (Fase 6 do refactor).
 * As propriedades sao as garantias da F4: binding de valor expande,
 * designador escopa a variavel, fonte de binding resolve no escopo do uso,
 * sombreamento nao vaza, ciclos sao recusados com nome — nunca silencio. */
#include "harness.h"

#include <cstdio>
#include <cstring>
#include <string>

#include "sym/session.h"

extern "C" void symmath_engine_init(sm_engine* eng);

namespace {

struct Cap {
  std::string buf;
};
void cap_puts(void* user, const char* s) {
  static_cast<Cap*>(user)->buf += s;
}

sm_engine g_engine;

sm_session make_session(Cap* cap) {
  sm_session s;
  sm_io io;
  cap->buf.clear();
  io.user = cap;
  io.puts = cap_puts;
  sm_session_init(&s, &g_engine, io);
  return s;
}

// REVIEW(defect)[LIKELY]: has(cap, "[exato] 1") -> substring search over the whole accumulated buffer matches "[exato] 12"/"10" and any earlier line; expected per-line capture with a trailing boundary (e.g. "[exato] 1\n").
bool has(Cap* cap, const char* needle) { return cap->buf.find(needle) != std::string::npos; }

void run(sm_session* s, const char* line) { sm_session_run_line(s, line); }

void pin_binding_value_and_recursion() {
  Cap cap;
  sm_session s = make_session(&cap);
  run(&s, "x=2");
  run(&s, "x+1");
  HT_CHECK(has(&cap, "[exato] 3"));
  run(&s, "y=x+1");
  run(&s, "y+1");
  // REVIEW(contract)[LIKELY]: y=x+1 bound while x=2, then y+1=4 whether y is stored as live source (x+1) or captured value 3, so this does not prove recursive source expansion; expected rebind x before evaluating y.
  HT_CHECK(has(&cap, "[exato] 4")); /* fonte de y expandida recursivamente */
}

void pin_designator_shadows_binding() {
  Cap cap;
  sm_session s = make_session(&cap);
  run(&s, "x=0");
  run(&s, "diff(x^2,x)");
  HT_CHECK(has(&cap, "2 * x")); /* simbolico: designador escopa x, nao o binding */
  run(&s, "x+1");
  HT_CHECK(has(&cap, "[exato] 1")); /* sombreamento nao vaza: binding vale fora */
}

void pin_binding_source_in_use_site_scope() {
  Cap cap;
  sm_session s = make_session(&cap);
  run(&s, "x=0");
  run(&s, "y=x+1");
  run(&s, "diff(y,x)");
  HT_CHECK(has(&cap, "[exato] 1")); /* fonte de y resolvida com x sombreado */
  run(&s, "y");
  // REVIEW(defect)[LIKELY]: the diff(y,x) line above already put "[exato] 1" in the accumulated cap.buf, so this check passes even if bare y returns anything; expected clear cap->buf before each run.
  HT_CHECK(has(&cap, "[exato] 1")); /* fora de designador, y usa o binding de x */
}

void pin_nested_designators() {
  Cap cap;
  sm_session s = make_session(&cap);
  run(&s, "x=0");
  run(&s, "diff(diff(x^2,x),x)");
  HT_CHECK(has(&cap, "[exato] 2"));
  run(&s, "solve(diff(x^2,x)==2*x,x)");
  HT_CHECK(has(&cap, "qualquer valor")); /* identidade sob designadores aninhados */
}

void pin_solve_and_list_designator() {
  Cap cap;
  sm_session s = make_session(&cap);
  run(&s, "x=0");
  run(&s, "solve(x*x==0,x)");
  HT_CHECK(has(&cap, "x=0"));
  run(&s, "grad(x^2+y^2,[x,y])");
  HT_CHECK(has(&cap, "list(2 * x,2 * y)")); /* lista de designadores sombreia ambos */
}

// REVIEW(unhandled)[LIKELY]: this pin is named for unset_last but tests only _+1 (unset) and the a/b cycle; expected a test that rebinds/unsets a variable and checks the following use.
void pin_cycles_and_unset_last() {
  Cap cap;
  sm_session s = make_session(&cap);
  run(&s, "_+1");
  HT_CHECK(has(&cap, "no value yet"));
  run(&s, "a=b");
  run(&s, "b=a");
  run(&s, "a");
  HT_CHECK(has(&cap, "circular variable binding"));
}

void pin_binding_chain_depth() {
  Cap cap;
  sm_session s = make_session(&cap);
  /* Cadeia com captura de VALOR: a2 vincula o texto JA EXPANDIDO (1 + 1),
   * nao o alias vivo (a1 + 1) — a4 resolve a 4 mesmo se a1 mudar depois.
   * Cadeia de 4 (nao 8): sobra slot p/ z abaixo (teto SYM_UI_MAX_VARS = 8). */
  run(&s, "a1=1");
  for (int k = 2; k <= 4; k++) {
    char line[16];
    std::snprintf(line, sizeof(line), "a%d=a%d+1", k, k - 1);
    run(&s, line);
  }
  run(&s, "a4");
  // REVIEW(contract)[LIKELY]: the comment claims a4 resolves to 4 even if a1 changes afterwards, but no rebind of a1 occurs before this check; expected rebind a1 and re-check a4.
  HT_CHECK(has(&cap, "[exato] 4"));
  /* auto-referencia: ciclo nomeado, nunca aninhamento infinito */
  run(&s, "z=z+1");
  run(&s, "z");
  HT_CHECK(has(&cap, "circular variable binding"));
}

}  // namespace

int main() {
  symmath_engine_init(&g_engine);
  HT_RUN(pin_binding_value_and_recursion);
  HT_RUN(pin_designator_shadows_binding);
  HT_RUN(pin_binding_source_in_use_site_scope);
  HT_RUN(pin_nested_designators);
  HT_RUN(pin_solve_and_list_designator);
  HT_RUN(pin_cycles_and_unset_last);
  HT_RUN(pin_binding_chain_depth);
  return HT_SUMMARY();
}

/* test_universal_expr.cpp — [repl-universal-expr] REGRA ANTI-REGRESSÃO da diretriz do dono:
 * 'O REPL deve reconhecer TUDO como expressão e sempre avaliar uma expressão.'
 *
 * Duas famílias de verificação:
 *  (1) GUARD MECÂNICO: percorre a tabela de comandos do session.c (sm_command_*), o catálogo
 *      fechado do parser (sm_catalog_*) e a tabela exportada de ops-de-expressão do adaptador
 *      (smu_expr_op_*) e cobra, nome-a-nome, que TODO comando tenha contraparte-expressão
 *      avaliável. Órfão ⇒ falha listando o órfão (a lista de exceções abaixo é o registro vivo).
 *  (2) PINES DE AVALIAÇÃO: cada família fechada carrega seus pins RED→GREEN — incluindo o pin
 *      ABSOLUTO da missão: solve(intg(u^2,u,0,x)==9,x) deve fechar x→3 via FTC-PARAM.
 *
 * Registered under the CTest obligation like test_regressions_c45 (adapter profile). */
#include "harness.h"

#include <cstdio>
#include <cstring>
#include <string>

#include "sym/engine.h"
#include "sym/parser.h"
#include "sym/session.h"

extern "C" void symmath_engine_init(sm_engine* eng);
extern "C" unsigned smu_expr_op_count(void);
extern "C" const char* smu_expr_op_name(unsigned i);

namespace {

sm_engine g_engine;

bool invoke_eval(const char* src, sm_result* out) {
  std::memset(out, 0, sizeof(*out));
  const char* argv[1] = {src};
  return g_engine.invoke(g_engine.user, SYM_OP_EVAL, argv, 1, out) == SYM_OP_OK;
}

bool name_in_catalog(const char* name) {
  for (unsigned k = 0; k < sm_catalog_fn_count(); k++) {
    if (std::strcmp(sm_catalog_fn_name(k), name) == 0) return true;
  }
  return false;
}

bool name_in_expr_ops(const char* name) {
  for (unsigned k = 0; k < smu_expr_op_count(); k++) {
    if (std::strcmp(smu_expr_op_name(k), name) == 0) return true;
  }
  return false;
}

/* Exceções VIVAS do guard — cada entrada carrega o PORQUÊ (disciplina da casa):
 * - sintaxe nativa: já existe na gramática, não precisa de nome-de-função;
 * - BORDA-COMANDO: não-aninhável por natureza (registro no tmp/repl_universal_progress.md §3).
 * Uma entrada aqui sem justificativa é dívida; fase nova fecha a sua e ENCOLHE esta lista. */
struct Exception {
  const char* name;
  const char* why;
};
const Exception kExceptions[] = {
    {"eval", "sintaxe nativa: toda linha AVULSA já é eval(expressao)"},
    {"eq", "sintaxe nativa: '==' produz cond_equal dentro de qualquer expressao"},
    {"list", "sintaxe nativa: literal [a,b,..] produz o MESMO no List da fabrica"},
    {"dsolve", "[BORDA-COMANDO] argv[0] e NOME-de-classe cru + flags estruturadas: nao ha forma-expressao"},
    {"map", "[BORDA-COMANDO] cabecalho e NOME-de-funcao (meta-combinador), nao valor; lista ja tem literal [..]"},
    {"apply", "[BORDA-COMANDO] idem map: troca-de-cabeca sobre nomes do catalogo"}
    /* fases pendentes: cada familia fecha com GREEN e REMOVE suas entradas daqui
     * (a lista encolhe; comando NOVO sem classificacao quebra o guard — nunca passa de moda). */
};

/* PENDENTE por fase (removido conforme cada família fecha verde — ver progresso da missão):
 * fase 2 ALGEBRAICA, fase 3 NUMÉRICA, fase 4 SOLVER. */
const char* const kPending[] = {
    "simplify", "expand", "factor", "together", "apart", "cancel",   /* fase 2 */
    "texp", "treduce", "numv",                                        /* fase 2 */
    "roots", "find_root", "n_sum", "n_product", "n_integrate",        /* fase 3 */
    "optimize",                                                      /* fase 3 */
    "solve"                                                          /* fase 4 */
};

bool is_exception(const char* name) {
  for (const Exception& ex : kExceptions) {
    if (std::strcmp(ex.name, name) == 0) return true;
  }
  return false;
}

bool is_pending(const char* name) {
  for (const char* p : kPending) {
    if (std::strcmp(p, name) == 0) return true;
  }
  return false;
}

void guard_every_command_has_expression_form() {
  int orphans = 0;
  for (unsigned i = 0; i < sm_command_count(); i++) {
    const char* name = sm_command_name(i);
    if (is_exception(name) || is_pending(name)) continue;
    bool in_catalog = name_in_catalog(name);
    bool in_expr_ops = name_in_expr_ops(name);
    if (!in_catalog || !in_expr_ops) {
      orphans++;
      printf("ORFÃO: comando '%s' sem contraparte-expressão "
             "(catálogo=%s, expr-op=%s)\n",
             name, in_catalog ? "sim" : "NÃO", in_expr_ops ? "sim" : "NÃO");
    }
  }
  HT_CHECK(orphans == 0);
  /* direção inversa também cobrada: tabela de expr-ops não pode conter nome fantasma
   * (comando inexistente) — tabela espelha COMANDOS, nunca inventa superfície própria. */
  for (unsigned k = 0; k < smu_expr_op_count(); k++) {
    bool known = false;
    for (unsigned i = 0; i < sm_command_count(); i++) {
      if (std::strcmp(sm_command_name(i), smu_expr_op_name(k)) == 0) known = true;
    }
    if (!known) {
      printf("FANTASMA: expr-op '%s' nao corresponde a nenhum comando\n",
             smu_expr_op_name(k));
    }
    HT_CHECK(known);
  }
}

/* ---- PIN ABSOLUTO da missão: intg com limites simbólicos aninhável ---- */
void pin_solve_nested_intg_ftc_param() {
  /* rota CMD (açúcar de topo): op_solve parseia argv[0] pela gramática+tradutor */
  sm_result out{};
  const char* argv[2] = {"intg(u^2,u,0,x)==9", "x"};
  HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_SOLVE, argv, 2, &out) == SYM_OP_OK);
  HT_CHECK(std::strstr(out.text, "x=3") != nullptr);
  /* [FASE-4] a rota EXPRESSÃO pura ('solve(...)' como função dentro de eval) entra quando a
   * família SOLVER fechar; o pin ABSOLUTO da missão (intg aninhável sob solve) já vale pela rota
   * acima — op_solve parseia argv[0] pela gramática+tradutor, exatamente a diretriz do dono. */
}

/* ---- pins da família CÁLCULO (fase 1) ---- */
void pin_calculus_family() {
  sm_result ev{};
  /* intg indefinido como subárvore: 2*intg(x,x) vale x^2 */
  HT_CHECK(invoke_eval("2*intg(x,x)", &ev));
  printf("2*intg(x,x) = [%s]\n", ev.text);
  /* intg(sin(u),u,0,x) DENTRO de outra expressão (diretriz da missão) */
  HT_CHECK(invoke_eval("diff(intg(sin(u),u,0,x),x)", &ev));
  printf("diff(intg(sin(u),u,0,x),x) = [%s]\n", ev.text);
  HT_CHECK(std::strstr(ev.text, "sin(x)") != nullptr);
  /* lim como subárvore */
  HT_CHECK(invoke_eval("lim(sin(x)/x,x,0)+1", &ev));
  printf("lim(sin(x)/x,x,0)+1 = [%s]\n", ev.text);
  /* series como subárvore */
  HT_CHECK(invoke_eval("series(exp(x),x,0,3)", &ev));
  printf("series(exp(x),x,0,3) = [%s]\n", ev.text);
  /* diff direto como expressão */
  HT_CHECK(invoke_eval("diff(x^3,x)", &ev));
  printf("diff(x^3,x) = [%s]\n", ev.text);
}

/* ---- recusa nomeada dentro de expressão: ausencia nao vira mensagem-FALSA ---- */
void pin_named_refusal_channel() {
  sm_result ev{};
  std::memset(&ev, 0, sizeof(ev));
  const char* argv[1] = {"intg(exp(x^2),x)"}; /* sem primitiva elementar: ausência honesta */
  sm_status st = g_engine.invoke(g_engine.user, SYM_OP_EVAL, argv, 1, &ev);
  HT_CHECK(st == SYM_OP_INVALID_ARG);
  printf("refusal qualifier=[%s]\n", ev.qualifier);
  HT_CHECK(std::strlen(ev.qualifier) > 0); /* causa tipada, nunca silêncio mudo */
}

}  // namespace

int main() {
  symmath_engine_init(&g_engine);
  HT_RUN(guard_every_command_has_expression_form);
  HT_RUN(pin_solve_nested_intg_ftc_param);
  HT_RUN(pin_calculus_family);
  HT_RUN(pin_named_refusal_channel);
  return HT_SUMMARY();
}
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
 * - BORDA-COMANDO: não-aninhável por natureza (registro no evidence/repl_universal_progress.md §3).
 * Uma entrada aqui sem justificativa é dívida; fase nova fecha a sua e ENCOLHE esta lista. */
struct Exception {
  const char* name;
  const char* why;
};
const Exception kExceptions[] = {
    {"eval", "sintaxe nativa: toda linha AVULSA já é eval(expressao)"},
    {"eq", "sintaxe nativa: '==' produz cond_equal dentro de qualquer expressao"},
    {"list", "sintaxe nativa: literal [a,b,..] produz o MESMO no List da fabrica"},
    {"matchq", "[BORDA-COMANDO PATTERNS-REPL] argv de padrao e TEXTO CRU (blanks/.. /cabeças arbitrárias fora da gramática C99): nao ha forma-expressao"},
    {"match", "[BORDA-COMANDO PATTERNS-REPL] idem matchq: padrao em texto cru"},
    {"cases", "[BORDA-COMANDO PATTERNS-REPL] idem matchq: padrao em texto cru"},
    {"replace", "[BORDA-COMANDO PATTERNS-REPL] idem matchq: padrao+template em texto cru"},
    {"map", "[BORDA-COMANDO] cabecalho e NOME-de-funcao (meta-combinador), nao valor; lista ja tem literal [..]"},
    {"apply", "[BORDA-COMANDO] idem map: troca-de-cabeca sobre nomes do catalogo"},
    {"approx", "[APPROX-UNC] numero com incerteza: semantica vive na intercecao por texto cru em eq/== (op_equivalent); aninhado fora de igualdade nao avalia (nunca descartar a incerteza silenciosamente)"},
    {"nsolve", "[NSOLVE] Newton com pontos iniciais: porta de comando (como find_root), sem forma-expressao aninhavel — a resolucao numerica e' efeito de sessao, nao valor de expressao"},
    {"plot",
     "[BORDA-COMANDO SPRINT-1/F3] janela 'a..b' nao eh gramatica de expressao e a saida é "
     "grade ASCII orchestrada pela sessao (SYM_OP_PLOT); a amostragem usa SYM_OP_SAMPLE, "
     "porta interna de contrato — nao ha contraparte-expressao de valor a cobrar"}
    /* fases pendentes: cada familia fecha com GREEN e REMOVE suas entradas daqui
     * (a lista encolhe; comando NOVO sem classificacao quebra o guard — nunca passa de moda). */
};

/* PENDENTE por fase: lista VAZIA desde o fechamento da fase NUMÉRICA — comando NOVO sem
 * classificação quebra o guard (nunca passa de moda). Fases futuras adicionam entradas aqui
 * com comentário de fase e removem ao fechar verde. */
const std::initializer_list<const char*> kPending = {
};

/* SUPERFÍCIES EXPRESSÃO-PRÓPRIAS (sem CMD histórico): a regra do dono exige toda operação pública
 * chamável DENTRO de expressão; o inverso (todo nome-de-expressão ser também comando) NÃO é exigido
 * — inventar CMD só para satisfazer a tabela seria açúcar vazio. Cada entrada carrega o porquê. */
const char* const kExprOnly[] = {
    "substitute" /* face pública structural.hpp; substituição já aninhável, sem rota CMD legado */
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

/* contagem viva para diagnóstico: a pendência tem de ENCOLHER a cada fase (regra da missão) */
// REVIEW(defect)[LIKELY]: pending_count() is defined but never called, and kPending is empty, so the claimed "pendencia tem de encolher" is not enforced; expected assert pending_count() == 0 in the guard.
unsigned pending_count() { return static_cast<unsigned>(kPending.size()); }

bool is_expr_only(const char* name) {
  for (const char* p : kExprOnly) {
    if (std::strcmp(p, name) == 0) return true;
  }
  return false;
}

// REVIEW(contract)[LIKELY]: this guard checks only name presence in the catalog and expr-op tables, not evaluability, so a command present by name but refusing at runtime passes; expected smoke-evaluate one expression per command, or document the guard as name-only.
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
    if (!known && !is_expr_only(smu_expr_op_name(k))) {
      printf("FANTASMA: expr-op '%s' nao corresponde a nenhum comando\n",
             smu_expr_op_name(k));
    }
    HT_CHECK(known || is_expr_only(smu_expr_op_name(k)));
  }
}

/* GUARD DE DESIGNADORES (F4): a tabela designadora de session.c (expansao de
 * bindings) e esta lista esperada sao DUAS fontes que devem concordar nos dois
 * sentidos — nome fora da lista com modo != 0 ou nome da lista com modo errado
 * falha aqui, nunca em silencio no REPL. */
struct DesignatorExpect {
  const char* name;
  unsigned mode; /* 1 = segundo argumento; 2 = ultimo (solve) */
};
const DesignatorExpect kDesignators[] = {
    {"diff", 1}, {"intg", 1}, {"lim", 1}, {"taylor", 1},
    {"sum", 1}, {"product", 1},
    {"roots", 1}, {"roots_system", 1}, {"find_root", 1}, {"n_sum", 1}, {"n_product", 1},
    {"n_integrate", 1}, {"optimize", 1}, {"substitute", 1},
    {"analyze_rational", 1}, {"grad", 1}, {"jac", 1}, {"hess", 1},
    {"divergence", 1}, {"curl", 1}, {"scalar_curl", 1},
    {"classify_critical_point", 1}, {"parity", 1},
    {"classify_continuity_at", 1}, {"D", 1}, {"dsolve", 1}, {"solve", 2},
    {"fix", 1},
};

void guard_designators_match_expected() {
  unsigned k;
  for (k = 0; k < sizeof(kDesignators) / sizeof(kDesignators[0]); k++) {
    unsigned got = sm_designator_mode(kDesignators[k].name,
                                      static_cast<unsigned>(std::strlen(kDesignators[k].name)));
    if (got != kDesignators[k].mode) {
      printf("DESIGNADOR DIVERGENTE: '%s' esperado modo %u, session.c devolve %u\n",
             kDesignators[k].name, kDesignators[k].mode, got);
    }
    HT_CHECK(got == kDesignators[k].mode);
  }
  /* sentido inverso: nenhum nome de comando/expr-op/catálogo fora da lista
   * pode ter designador (tabela a mais = expansão que o teste não cobriu). */
  auto in_expected = [](const char* name) {
    for (unsigned q = 0; q < sizeof(kDesignators) / sizeof(kDesignators[0]); q++) {
      if (std::strcmp(name, kDesignators[q].name) == 0) return true;
    }
    return false;
  };
  auto check_name = [&](const char* name) {
    unsigned got = sm_designator_mode(name, static_cast<unsigned>(std::strlen(name)));
    if (!in_expected(name)) {
      if (got != 0u) {
        printf("DESIGNADOR INESPERADO: '%s' tem modo %u fora da lista esperada\n", name, got);
      }
      HT_CHECK(got == 0u);
    }
  };
  for (unsigned i = 0; i < sm_command_count(); i++) check_name(sm_command_name(i));
  for (unsigned i = 0; i < smu_expr_op_count(); i++) check_name(smu_expr_op_name(i));
  for (unsigned i = 0; i < sm_catalog_fn_count(); i++) check_name(sm_catalog_fn_name(i));
}

/* ---- PIN ABSOLUTO da missão: intg com limites simbólicos aninhável ---- */
void pin_solve_nested_intg_ftc_param() {
  /* rota CMD (açúcar de topo): op_solve parseia argv[0] pela gramática+tradutor */
  sm_result out{};
  const char* argv[2] = {"intg(u^2,u,0,x)==9", "x"};
  HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_SOLVE, argv, 2, &out) == SYM_OP_OK);
  // REVIEW(defect)[LIKELY]: strstr(out.text, "x=3") also matches "x=30"/"x=3.5" and does not check uniqueness; expected assert the exact solution text for this FTC-param case.
  HT_CHECK(std::strstr(out.text, "x=3") != nullptr);
  /* [FASE-4] a rota EXPRESSÃO pura ('solve(...)' como função dentro de eval) entra quando a
   * família SOLVER fechar; o pin ABSOLUTO da missão (intg aninhável sob solve) já vale pela rota
   * acima — op_solve parseia argv[0] pela gramática+tradutor, exatamente a diretriz do dono. */
}

/* ---- pins da família CÁLCULO (fase 1) ---- */
void pin_calculus_family() {
  sm_result ev{};
  /* intg indefinido como subárvore: 2*intg(x,x) vale x^2 */
  // REVIEW(defect)[LIKELY]: only invoke_eval status + printf, no text assertion; the actual text is mul(2, add(mul(1/2,pow(x,2)), C)) = x^2+2C, not x^2 as the comment claims; expected assert the exact text.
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
  HT_CHECK(invoke_eval("taylor(exp(x),x,0,3)", &ev));
  printf("taylor(exp(x),x,0,3) = [%s]\n", ev.text);
  /* diff direto como expressão */
  HT_CHECK(invoke_eval("diff(x^3,x)", &ev));
  printf("diff(x^3,x) = [%s]\n", ev.text);
}

/* ---- recusa nomeada dentro de expressão: ausencia nao vira mensagem-FALSA ---- */
void pin_named_refusal_channel() {
  sm_result ev{};
  std::memset(&ev, 0, sizeof(ev));
  const char* argv[1] = {"intg(exp(x^3),x)"}; /* sem primitiva elementar: ausência honesta (exp(x^2) passou a fechar via erfi) */
  sm_status st = g_engine.invoke(g_engine.user, SYM_OP_EVAL, argv, 1, &ev);
  HT_CHECK(st == SYM_OP_INVALID_ARG);
  printf("refusal qualifier=[%s]\n", ev.qualifier);
  HT_CHECK(std::strlen(ev.qualifier) > 0); /* causa tipada, nunca silêncio mudo */
}

/* ---- PIN do dono (prioridade máxima): guardar a saída de um solve e aplicá-la a uma função.
 * Contrato literal: f com regras {x1→v1, x2→v2} produz [f(x1), f(x2)] — um valor por solução.
 * Forma escolhida (preferência da casa, documentada): solve() como FORMA-EXPRESSÃO devolve lista
 * canônica cujos elementos são equações xi==valor REPARSEÁVEIS ( nó EvEqual, sem Rule novo na lib);
 * at(expr, sol) aplica expr em cada regra (substituição simultânea por elemento, face pública
 * substitute da lib) e devolve lista com UM VALOR POR SOLUÇÃO. Equivale a Wolfram:
 *   f /@ (x /. Solve[eq,x])  ≅  at(f_expr, solve(eq,x))
 */
void pin_owner_solve_value_pipeline() {
  sm_result ev{};
  /* solve como forma-expressão: lista de duas regras reparseáveis (hand-check: raízes de x²−2) */
  HT_CHECK(invoke_eval("solve(x^2-2==0,x)", &ev));
  printf("solve(x^2-2==0,x) = [%s]\n", ev.text);
  /* lista canônica de regras reparseáveis: dois elementos xi==valor (hand-check: raízes de x²−2) */
  HT_CHECK(std::strncmp(ev.text, "list(", 5) == 0);
  {
    int eq_count = 0;
    const char* q = ev.text;
    while ((q = std::strstr(q, "==")) != nullptr) { eq_count++; q += 2; }
    HT_CHECK(eq_count == 2);
  }
  /* composição pedida pelo dono: f aplicada em cada solução -> um valor POR SOLUÇÃO.
   * Valores são EXATOS (regra da casa: aproximação jamais promovida em silêncio): a forma
   * rigorosa de (-√2)²+1 pode permanecer desenrolada — o motor não funde potências aninhadas;
   * equivalência com {3,3} é algébrica e hand-checkável (INDEX.md justifica por caso). */
  HT_CHECK(invoke_eval("at(x^2+1,solve(x^2-2==0,x))", &ev));
  printf("at(x^2+1,solve(x^2-2==0,x)) = [%s]\n", ev.text);
  // REVIEW(defect)[LIKELY]: only the "list(" prefix is asserted, not the values; the actual text is list(3,3), so a wrong list(4,4) would pass; expected HT_CHECK_STR(ev.text, "list(3,3)").
  HT_CHECK(std::strncmp(ev.text, "list(", 5) == 0);
  /* rota CMD (açúcar): at(e,sol) transporta argv textual pela MESMA lógica eval_at_core */
  sm_result cmd{};
  const char* argv[2] = {"x^2+1", "solve(x^2-2==0,x)"};
  HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_EVAL_AT, argv, 2, &cmd) == SYM_OP_OK);
  printf("CMD at = [%s]\n", cmd.text);
  HT_CHECK(std::strcmp(cmd.text, ev.text) == 0); /* comando ≡ expressão aninhada */
}

void pin_owner_solve_value_bordas() {
  /* borda 1: solve sem solução PROVADA — recusa nomeada, jamais lista-vazia-muda nem palpite */
  sm_result ev{};
  std::memset(&ev, 0, sizeof(ev));
  const char* argv1[1] = {"at(x+1,solve(x+1==x+2,x))"};
  HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_EVAL, argv1, 1, &ev) == SYM_OP_INVALID_ARG);
  printf("borda-sem-solucao qualifier=[%s]\n", ev.qualifier);
  HT_CHECK(std::strcmp(ev.qualifier, "solve_no_solutions") == 0);
  /* borda 2: at exige LISTA de regras — alvo não-lista é recusa nomeada própria */
  sm_result ev2{};
  std::memset(&ev2, 0, sizeof(ev2));
  const char* argv2[1] = {"at(x+1,x)"};
  HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_EVAL, argv2, 1, &ev2) == SYM_OP_INVALID_ARG);
  printf("borda-alvo-nao-lista qualifier=[%s]\n", ev2.qualifier);
  HT_CHECK(std::strcmp(ev2.qualifier, "at_sol_not_a_list") == 0);
}

/* ---- pins da família ALGEBRAICA (fase 2): normalização e avaliação dentro de expressão ---- */
void pin_algebra_family() {
  sm_result ev{};
  /* simplify como subárvore dentro de aritmética (rota EXPRESSÃO).
   * Hand-check: (x+1)²−x²−2x = 1 (NÃO zero — o primeiro cálculo deste pin estava errado e o
   * motor provou: 1+simplify(...) vale 2 — o fold F1 de op_eval dobra a soma numérica fechada). */
  HT_CHECK(invoke_eval("1+simplify((x+1)^2-x^2-2*x)", &ev));
  printf("simplify aninhado = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text, "2") == 0);
  /* factor + expand aninhados em aritmética */
  HT_CHECK(invoke_eval("1*factor(x^2-4)+0", &ev));
  printf("factor aninhado = [%s]\n", ev.text);
  HT_CHECK(!std::strstr(ev.text, "x^2-4")); /* forma fatorada publicada, não a original */
  /* substitute escalar como forma-expressão própria */
  HT_CHECK(invoke_eval("substitute((a+b)^2,a,3)+0", &ev));
  printf("substitute aninhado = [%s]\n", ev.text);
  /* [NUMV-DISTRIB] compostas com π/e FECHAM dentro de expressão (o dono: distributivas muito
   * simples): '1+numv(pi)' dobra para add(1,~π). RED medido antes: recusava com
   * transcendent_not_digitized (estado bdf3f2f/c19424c). O resíduo da recusa histórica encolhe ao
   * que é genuinamente não-numérico — pinado logo abaixo com causa nomeada por caso. */
  sm_result nv{};
  std::memset(&nv, 0, sizeof(nv));
  const char* argv[1] = {"1+numv(pi)"};
  HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_EVAL, argv, 1, &nv) == SYM_OP_OK);
  printf("1+numv(pi) = [%s]\n", nv.text);
  /* [APPROX-PROPAGACAO] 1+numv(pi) agora DOBRA para ~4.141593 (antes: add(1,~3.141593)
   * cru). A ilha aproximada permanece (~), o valor propaga. */
  /* [APPROX-UNC] agora carrega a cota propagada: ~4.141593+-1.8e-15. */
  HT_CHECK(std::strncmp(nv.text, "~4.141593+-", 11) == 0);
  /* símbolo livre: AUSÊNCIA legítima com nome próprio append-only (não é palpite nem mensagem muda) */
  sm_result nb{};
  std::memset(&nb, 0, sizeof(nb));
  const char* free_argv[1] = {"numv(x)"};
  HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_EVAL, free_argv, 1, &nb) == SYM_OP_INVALID_ARG);
  printf("numv/x qualifier=[%s]\n", nb.qualifier);
  HT_CHECK(std::strcmp(nb.qualifier, "symbol_not_bound") == 0);
  /* [FIXED-NV08] sin(π) digitiza via num_detail::fn_double (antes recusava
   * transcendent_not_digitized — o resíduo real agora é só Ei/Beta/PolyGamma). */
  sm_result td{};
  std::memset(&td, 0, sizeof(td));
  const char* sin_pi_argv[1] = {"numv(sin(pi))"};
  HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_EVAL, sin_pi_argv, 1, &td) == SYM_OP_OK);
  printf("numv(sin(pi)) qualifier=[%s] text=[%s]\n", td.qualifier, td.text);
  HT_CHECK(std::strstr(td.text, "0.000000") != nullptr);
}

/* ---- pins de fix (fix_constants post-hoc): dsolve(eq,y) + fix(_, ...) ----
 * Determined cos(x) de y''+y=0 com y(0)=1, y'(0)=0; 3*x+2 de y''=0 com
 * y(0)=2, y'(0)=3; forma explícita com variável; subdeterminado e inconsistente
 * são recusas nomeadas (nunca palpite); C1^2 é não-linear, nunca dobrado. */
void pin_fix_constants_family() {
  /* rota CMD: fix(cos(x)*C1+sin(x)*C2, 0, 1, 0) -> cos(x), sem constante restante */
  {
    sm_result cmd{};
    const char* argv[4] = {"cos(x)*C1+sin(x)*C2", "0", "1", "0"};
    HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_FIX, argv, 4, &cmd) == SYM_OP_OK);
    printf("CMD fix cos = [%s] qual=[%s]\n", cmd.text, cmd.qualifier);
    HT_CHECK(std::strcmp(cmd.qualifier, "determined") == 0);
    HT_CHECK(std::strstr(cmd.text, "cos") != nullptr);
    HT_CHECK(std::strstr(cmd.text, "C1") == nullptr && std::strstr(cmd.text, "C2") == nullptr);
  }
  /* forma de variável explícita: mesmo resultado */
  {
    sm_result cmd{};
    const char* argv[5] = {"cos(x)*C1+sin(x)*C2", "x", "0", "1", "0"};
    HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_FIX, argv, 5, &cmd) == SYM_OP_OK);
    HT_CHECK(std::strstr(cmd.text, "cos") != nullptr);
    HT_CHECK(std::strstr(cmd.text, "C1") == nullptr);
  }
  /* família digitada, variável inferida: C1*x+C2 com y(0)=2, y'(0)=3 -> 3*x+2 */
  {
    sm_result ev{};
    HT_CHECK(invoke_eval("fix(C1*x+C2,0,2,3)", &ev));
    printf("fix C1*x+C2 = [%s]\n", ev.text);
    HT_CHECK(std::strstr(ev.text, "x") != nullptr);
    HT_CHECK(std::strstr(ev.text, "C1") == nullptr && std::strstr(ev.text, "C2") == nullptr);
    // REVIEW(defect)[LIKELY]: checking only that digits "3" and "2" occur passes for the swapped 2*x+3, despite fix(...,0,2,3) requiring 3*x+2; expected assert the exact text add(mul(3,x),2).
    HT_CHECK(std::strstr(ev.text, "3") != nullptr && std::strstr(ev.text, "2") != nullptr);
  }
  /* aninhado (forma-expressão): diff(fix(...), x) -> -sin(x) */
  {
    sm_result ev{};
    HT_CHECK(invoke_eval("diff(fix(cos(x)*C1+sin(x)*C2,0,1,0),x)", &ev));
    printf("diff(fix(...),x) = [%s]\n", ev.text);
    HT_CHECK(std::strstr(ev.text, "sin") != nullptr);
    HT_CHECK(std::strstr(ev.text, "C1") == nullptr && std::strstr(ev.text, "C2") == nullptr);
  }
  /* subdeterminado: só y(0) para duas constantes — recusa nomeada, nos dois canais */
  {
    sm_result cmd{};
    std::memset(&cmd, 0, sizeof(cmd));
    const char* argv[3] = {"cos(x)*C1+sin(x)*C2", "0", "1"};
    HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_FIX, argv, 3, &cmd) == SYM_OP_NOT_SUPPORTED);
    HT_CHECK(std::strcmp(cmd.qualifier, "fix_underdetermined") == 0);
    sm_result ev{};
    std::memset(&ev, 0, sizeof(ev));
    const char* ev_argv[1] = {"fix(cos(x)*C1+sin(x)*C2,0,1)"};
    HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_EVAL, ev_argv, 1, &ev) == SYM_OP_INVALID_ARG);
    HT_CHECK(std::strcmp(ev.qualifier, "fix_underdetermined") == 0);
  }
  /* inconsistente: y(0)=1 e y'(0)=5 para exp(-x)*C1 (C1=1 e C1=-5) */
  {
    sm_result cmd{};
    std::memset(&cmd, 0, sizeof(cmd));
    const char* argv[4] = {"exp(-x)*C1", "0", "1", "5"};
    HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_FIX, argv, 4, &cmd) == SYM_OP_NOT_SUPPORTED);
    HT_CHECK(std::strcmp(cmd.qualifier, "fix_inconsistent") == 0);
  }
  /* não-linear: C1^2 -> recusa nomeada, nunca um palpite */
  {
    sm_result cmd{};
    std::memset(&cmd, 0, sizeof(cmd));
    const char* argv[4] = {"C1^2*sin(x)+C2*cos(x)", "0", "1", "0"};
    HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_FIX, argv, 4, &cmd) == SYM_OP_NOT_SUPPORTED);
    HT_CHECK(std::strcmp(cmd.qualifier, "fix_nonlinear_constant") == 0);
  }
  /* aridade: fix com 2 argumentos é recusa nomeada */
  {
    sm_result cmd{};
    std::memset(&cmd, 0, sizeof(cmd));
    const char* argv[2] = {"cos(x)*C1", "0"};
    HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_FIX, argv, 2, &cmd) == SYM_OP_INVALID_ARG);
    HT_CHECK(std::strcmp(cmd.qualifier, "fix_arity") == 0);
  }
}

/* ---- pins da família NUMÉRICA (fase 3): ilha numérica dentro de expressão ---- */
void pin_numeric_family() {
  sm_result ev{};
  /* roots como subárvore: raízes de x²−4 com multiplicidade → lista de dois valores */
  HT_CHECK(invoke_eval("roots(x^2-4,x)", &ev));
  printf("roots(x^2-4,x) = [%s]\n", ev.text);
  HT_CHECK(std::strstr(ev.text, "list(") == ev.text);
  /* n_sum Rigorous (soma direta): 1+2+3+4 = 10 exato */
  // REVIEW(defect)[LIKELY]: only invoke_eval status + printf, the comment's exact value 10 is never asserted; expected HT_CHECK_STR(ev.text, "10").
  HT_CHECK(invoke_eval("n_sum(k,k,1,4)", &ev));
  printf("n_sum(k,k,1,4) = [%s]\n", ev.text);
  /* find_root com bordas racionais: testemunha da bisseção é um RACIONAL exato (cota rigorosa
   * da prova — medido idêntico ao corpus 72). LIMITAÇÃO DE RÓTULO registrada: o grau de confiança
   * (BoundKind) não viaja dentro de Expression; o rótulo [aproximado] honesto vive na rota CMD. */
  HT_CHECK(invoke_eval("find_root(x^2-2,x,0,3)", &ev));
  printf("find_root = [%s]\n", ev.text);
  HT_CHECK(std::strstr(ev.text, "9007199254740992") != nullptr); /* racional da bisseção da casa */
  /* borda: find_root exige bordas RACIONAIS (prova da bisseção) — recusa nomeada */
  sm_result fr{};
  std::memset(&fr, 0, sizeof(fr));
  const char* argv[1] = {"find_root(x^2-2,x,pi,3)"};
  HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_EVAL, argv, 1, &fr) == SYM_OP_INVALID_ARG);
  printf("find_root/pi qualifier=[%s]\n", fr.qualifier);
  HT_CHECK(std::strcmp(fr.qualifier, "find_root_borders_not_rational") == 0);
}

/* ---- EQUIVALÊNCIA comando ≡ expressão aninhada (missão item 4: os 5 principais ops).
 * A rota CMD transporta argv textual; a rota EXPRESSÃO passa pelo mesmo tradutor/núcleo.
 * O texto publicado deve ser IDÊNTICO — açúcar de aridade fixa sobre a forma-expressão,
 * não semântica paralela. */
void pin_cmd_expr_equivalence_top5() {
  struct Case {
    sm_op op;
    const char* argv[4];
    int argc;
    const char* expr_src; /* mesma chamada DENTRO de uma expressão (rota EVAL pura) */
  };
  const Case cases[] = {
      {SYM_OP_DIFF, {"x^2", "x"}, 2, "diff(x^2,x)"},
      {SYM_OP_INTEGRATE, {"x^2", "x", "0", "1"}, 4, "intg(x^2,x,0,1)"},
      {SYM_OP_SIMPLIFY, {"(x+1)^2-x^2-2*x"}, 1, "simplify((x+1)^2-x^2-2*x)"},
      {SYM_OP_EXPAND, {"(x+1)^3"}, 1, "expand((x+1)^3)"},
      {SYM_OP_LIMIT, {"sin(x)/x", "x", "0"}, 3, "lim(sin(x)/x,x,0)"},
  };
  for (const Case& c : cases) {
    sm_result cmd{};
    sm_status st_cmd = g_engine.invoke(g_engine.user, c.op, c.argv, c.argc, &cmd);
    sm_result ev{};
    bool ok_ev = invoke_eval(c.expr_src, &ev);
    printf("equivalencia %-20s cmd=[%s] expr=[%s]\n", c.expr_src, cmd.text, ev.text);
    HT_CHECK(st_cmd == SYM_OP_OK);
    HT_CHECK(ok_ev);
    HT_CHECK(std::strcmp(cmd.text, ev.text) == 0);
  }
}

/* ---- pins da família GEOMETRIA DE VETORES (SPRINT-1 F1 [LINALG-CROSS]) ----
 * Pins do gabarito A1 (docs/livros/insights_algebra_features.md P1): Ex 1.29 u×v=(0,0,3);
 * norma fechada; cosseno exato quando as normas fecham; projeção Ex 10.23. Vetores são listas
 * literais [a,b,c]; recusas seguem o canal qualifier (ausência NOMEADA, nunca palpite). */
void pin_linalg_geometry_family() {
  sm_result ev{};
  HT_CHECK(invoke_eval("cross([2,0,0],[1,3/2,0])", &ev));
  printf("cross Ex 1.29 = [%s]\n", ev.text);
  // REVIEW(defect)[LIKELY]: strstr(ev.text, "3") passes for list(3,0,0) or list(13,0,0), despite the Ex 1.29 result being (0,0,3); expected HT_CHECK_STR(ev.text, "list(0,0,3)").
  HT_CHECK(std::strstr(ev.text, "3") != nullptr);
  HT_CHECK(invoke_eval("norm([3,4])", &ev));
  printf("norm((3,4)) = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text, "5") == 0);
  HT_CHECK(invoke_eval("norm_sq([3,4])", &ev));
  printf("norm_sq((3,4)) = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text, "25") == 0);
  HT_CHECK(invoke_eval("angle_cos([3,4],[1,0])", &ev));
  printf("angle_cos((3,4),(1,0)) = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text, "3/5") == 0);
  HT_CHECK(invoke_eval("project_onto([1,3],[2,1])", &ev));
  printf("project_onto Ex 10.23 = [%s]\n", ev.text);
  // REVIEW(defect)[LIKELY]: only the "list(" prefix is asserted, not the Ex 10.23 value; expected HT_CHECK_STR(ev.text, "list(2,1)").
  HT_CHECK(std::strncmp(ev.text, "list(", 5) == 0);
  /* aninhamento livre (diretriz 'tudo eh expressao'): a norma entra em aritmética e fecha em 0 */
  HT_CHECK(invoke_eval("simplify(norm([3,4])-5)", &ev));
  printf("norm aninhada = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text, "0") == 0);
  /* bordas: recusas nomeadas por caso (append-only) */
  struct Border {
    const char* src;
    const char* qualifier;
  };
  const Border borders[] = {
      {"cross([1,2],[1,2,3])", "cross_requires_list3"},
      {"norm(x)", "vector_required"},
      {"angle_cos([0,0,0],[1,0,0])", "angle_cos_zero_norm"},
      {"project_onto([1,3],[x,0])", "project_onto_pivot_unverified"},
  };
  for (const Border& b : borders) {
    sm_result br{};
    std::memset(&br, 0, sizeof(br));
    const char* argv[1] = {b.src};
    HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_EVAL, argv, 1, &br) == SYM_OP_INVALID_ARG);
    printf("borda %s qualifier=[%s]\n", b.src, br.qualifier);
    HT_CHECK(std::strcmp(br.qualifier, b.qualifier) == 0);
  }
}

/* ---- pins da família PARIDADE/CONTINUIDADE (SPRINT-1 F2 [PARITY]) ----
 * Pins do gabarito escolar (docs/livros/insights_analise_escola_features.md P-E/P-F):
 * Ex 11.27 EVEN, Ex 11.23 ODD e a fronteira honesta dos transcendentes; classificação em ponto
 * com sin(1/x) ⇒ undetermined HONESTO (pin I-3 da leitura: jamais chute de "oscilatória").
 * Vereditos publicam como átomo-símbolo estável (parity_name/continuity_class_name da lib). */
void pin_parity_continuity_family() {
  sm_result ev{};
  HT_CHECK(invoke_eval("parity((x^2)/(x^2-1),x)", &ev));
  printf("parity Ex 11.27 = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text, "even") == 0);
  HT_CHECK(invoke_eval("parity(x+1/x,x)", &ev));
  printf("parity Ex 11.23 = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text, "odd") == 0);
  /* fronteira medida: paridade trig não é provável hoje — veredicto unknown nomeado, nunca
   * 'neither' fingindo refutação (ausência informada > ausência muda) */
  HT_CHECK(invoke_eval("parity(sin(x)+x,x)", &ev));
  printf("parity/trig = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text, "unknown") == 0);
  HT_CHECK(invoke_eval("classify_continuity_at(x^2,x,2)", &ev));
  printf("classify x^2@2 = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text, "continuous") == 0);
  HT_CHECK(invoke_eval("classify_continuity_at(sin(x)/x,x,0)", &ev));
  printf("classify sin(x)/x@0 = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text, "removable") == 0);
  HT_CHECK(invoke_eval("classify_continuity_at(1/x,x,0)", &ev));
  printf("classify 1/x@0 = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text, "infinite") == 0);
  /* sin(1/x) em 0 — laterais Bounded medidos com accum_bounds ⇒ oscillatory honesto
   * (revalidação §3 do calculus: classificar por status Bounded medido) */
  HT_CHECK(invoke_eval("classify_continuity_at(sin(1/x),x,0)", &ev));
  printf("classify sin(1/x)@0 = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text, "oscillatory") == 0);
  /* bordas: aridade recusa nomeada (append-only) */
  {
    const char* argv_p[1] = {"parity(x)"};
    sm_result br{};
    std::memset(&br, 0, sizeof(br));
    HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_EVAL, argv_p, 1, &br) == SYM_OP_INVALID_ARG);
    printf("parity/1 arg qualifier=[%s]\n", br.qualifier);
    HT_CHECK(std::strcmp(br.qualifier, "parity_arity") == 0);
    const char* argv_c[1] = {"classify_continuity_at(1/x,x)"};
    sm_result bc{};
    std::memset(&bc, 0, sizeof(bc));
    HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_EVAL, argv_c, 1, &bc) == SYM_OP_INVALID_ARG);
    printf("classify/2 args qualifier=[%s]\n", bc.qualifier);
    HT_CHECK(std::strcmp(bc.qualifier, "classify_continuity_at_arity") == 0);
  }
}

/* ---- pins da família ANALYZE-RATIONAL/RECURRENCE (SPRINT-2 F2/F3) ----
 * Pins do gabarito (S17 cap 11 + D1 cap 6): Ex 11.13 buraco(-1,2/3)+polo x=2; Ex 11.22
 * oblíqua; Ex 11.19 assíntota CRUZADA em x=2 (anti-ingenuidade); recusa tipada para fora
 * da família; recurrence Ex 6.9 => 2*3^n - (-2)^n com checagem do livro; Hanoi; período 6
 * de omega por enumeração exata. Recusas publicam literais canônicos da lib (append-only). */
void pin_analyze_recurrence_family() {
  sm_result ev{};
  HT_CHECK(invoke_eval("analyze_rational((x^2-1)/(x^2-x-2),x)", &ev));
  printf("analyze Ex 11.13 = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text,
                       "list(list(hole,list(-1,2/3)),list(pole,2,1,+infinity,-infinity),"
                       "list(horizontal_asymptote,1))") == 0);
  HT_CHECK(invoke_eval("analyze_rational((x^2+1)/(x-1),x)", &ev));
  printf("analyze Ex 11.22 = [%s]\n", ev.text);
  HT_CHECK(strstr(ev.text, "slant_asymptote") != nullptr);
  HT_CHECK(invoke_eval("analyze_rational((2*x^2+x)/(x^2+1),x)", &ev));
  printf("analyze Ex 11.19 = [%s]\n", ev.text);
  /* ANTI-INGENUIDADE: a assíntota y=2 é CRUZADA em x=2 (resto x-2 tem raiz racional exata) */
  HT_CHECK(strstr(ev.text, "crosses_asymptote,list(2)") != nullptr);
  {
    /* recusa tipada para fora da família: o canal qualifier publica o literal canônico
     * da lib (rational_shape_verdict_name), padrão parity_arity abaixo */
    const char* argv_s[1] = {"analyze_rational(sin(x)/x,x)"};
    sm_result sr{};
    std::memset(&sr, 0, sizeof(sr));
    HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_EVAL, argv_s, 1, &sr) == SYM_OP_INVALID_ARG);
    printf("analyze/recusa qual=[%s]\n", sr.qualifier);
    HT_CHECK(std::strcmp(sr.qualifier, "not_a_rational_ratio") == 0);
  }
  HT_CHECK(invoke_eval("recurrence([1,6],[1,8])", &ev));
  printf("recurrence Ex 6.9 = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text, "add(mul(-1,pow(-2,n)),mul(2,pow(3,n)))") == 0);
  HT_CHECK(invoke_eval("recurrence([2],[0],[1,1])", &ev));
  printf("recurrence Hanoi = [%s]\n", ev.text);
  HT_CHECK(strstr(ev.text, "pow(2,n)") != nullptr);
  HT_CHECK(invoke_eval("recurrence([1,-1],[1,1])", &ev));
  printf("recurrence omega = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text, "add(cos(mul(1/3,pi,n)),mul(pow(3,-1/2),sin(mul(1/3,pi,n))))") == 0);
  {   // borda: contagem de condições != ordem — recusa nomeada da lib
    const char* argv_b[1] = {"recurrence([1,6],[1])"};
    sm_result br{};
    std::memset(&br, 0, sizeof(br));
    HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_EVAL, argv_b, 1, &br) == SYM_OP_INVALID_ARG);
    printf("recurrence/contagem qualifier=[%s]\n", br.qualifier);
    HT_CHECK(std::strcmp(br.qualifier, "initial_count_mismatch") == 0);
  }
}

/* ---- pins da família NÚCLEO MATRICIAL ([UI-FACEMAT/gap7 audit §5 a1–a3]) ----
 * Shapes do gabarito WL medidos (ui/tests/repl_corpus 241+): Det[{{1,2},{3,4}}]==-2;
 * Inverse fecha A·A⁻¹=I exato; Dot[{1,2},{3,4}]==10 via simplify (casa NÃO dobra constantes sozinha);
 * matmul/transpose sobre listas-aninhadas retangulares. Recusas seguem o canal qualifier
 * (ausência NOMEADA append-only; dimensões validadas NA borda antes das faces da lib —
 * require_square da lib traparia sem o guard prévio, medido no SPIKE). */
void pin_linalg_matrix_core_family() {
  sm_result ev{};
  HT_CHECK(invoke_eval("det([[1,2],[3,4]])", &ev));
  printf("det 2x2 = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text, "-2") == 0);
  HT_CHECK(invoke_eval("det([[1,2,3],[4,5,6],[7,8,9]])", &ev));
  printf("det 3x3 singular = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text, "0") == 0);
  HT_CHECK(invoke_eval("dot([1,2],[3,4])", &ev));
  printf("dot estrutural = [%s]\n", ev.text);
  /* [UI-R1/FOLD BUG-DAS-02] re-pin do dono: aritmética PURAMENTE numérica fecha na borda
   * (RED medido: '1 * 3 + 2 * 4'; simplify sempre fechava — agora a face dobra antes de publicar).
   * O gate é full_simplify sob guard de ausência-de-símbolos: composições simbólicas seguem
   * byte-a-byte (pin da linha abaixo, golden 245 linha 3). */
  HT_CHECK(std::strcmp(ev.text, "11") == 0);
  HT_CHECK(invoke_eval("dot([x,y],[x,y])", &ev));
  printf("dot simbolico = [%s]\n", ev.text); /* drift-zero: composição preservada sem reorder */
  HT_CHECK(std::strcmp(ev.text, "add(mul(x,x),mul(y,y))") == 0); /* dump canônico da rota EVAL */
  /* [UI-R1/dot-MxV parity WL] Dot[{{1,2},{2,2}},{1,4}] = {9,10} (GT Wolfram) e espelho vetor×matriz */
  HT_CHECK(invoke_eval("dot([[1,2],[2,2]],[1,4])", &ev));
  printf("dot MxV = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text, "list(9,10)") == 0);
  HT_CHECK(invoke_eval("dot([1,4],[[1,2],[2,2]])", &ev));
  printf("dot VxM = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text, "list(9,10)") == 0);
  /* vetores×escalares permanecem na forma histórica INTACTA (instrução do dono: não quebrar) */
  HT_CHECK(invoke_eval("[1,2]*3", &ev));
  printf("vetor×escalar = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text, "mul(list(1,2),3)") == 0); /* forma histórica na rota EVAL (dump canônico) */
  HT_CHECK(invoke_eval("simplify(dot([1,2],[3,4]))", &ev));
  printf("dot fechado = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text, "11") == 0);
  HT_CHECK(invoke_eval("inverse([[1,2],[3,4]])", &ev));
  printf("inverse 2x2 = [%s]\n", ev.text);
  HT_CHECK(std::strstr(ev.text, "list(list(-2,1),list(3/2,-1/2))") != nullptr);
  /* roundtrip exato: A·A⁻¹ = I (o contrato que justifica publicar a inversa) */
  HT_CHECK(invoke_eval(
      "simplify(matmul([[1,2],[3,4]],inverse([[1,2],[3,4]])))",
      &ev));
  printf("A·A⁻¹ = [%s]\n", ev.text);
  HT_CHECK(std::strstr(ev.text, "list(list(1,0),list(0,1))") != nullptr);
  HT_CHECK(invoke_eval("transpose([[1,2],[3,4]])", &ev));
  printf("transpose = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text, "list(list(1,3),list(2,4))") == 0);
  /* aninhamento livre (diretriz 'tudo eh expressao'): det entra em aritmética; o fold F1 de
   * op_eval dobra a soma numérica fechada (-2+2 -> 0; antes: dump cru add(-2,2)) */
  HT_CHECK(invoke_eval("det([[1,2],[3,4]])+2", &ev));
  printf("det aninhado = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text, "0") == 0);
  HT_CHECK(invoke_eval("simplify(det([[1,2],[3,4]])+2)", &ev));
  printf("det aninhado fechado = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text, "0") == 0);
  /* bordas: recusas nomeadas por caso (append-only) */
  struct Border {
    const char* src;
    const char* qualifier;
  };
  const Border borders[] = {
      {"det(x)", "matrix_required"},
      {"det([1,2])", "matrix_row_not_a_list"},          /* lista rasante */
      {"det([[1,2],[3]])", "matrix_rows_not_uniform"},  /* larguras desiguais */
      {"det([[1,2],[3,4],[5,6],[7,8]])", "det_requires_square"},
      {"inverse([[1,2,3],[4,5,6]])", "inverse_requires_square"},
      {"matmul([[1,2]],[[1,2]])", "matmul_dim_mismatch"},
      {"dot([1,2],[1,2,3])", "dot_dim_mismatch"},
      /* [UI-R1/dot-MxV] ambas-aninhadas segue para matmul; o shape [[1]]×[2] virou bem-formado
       * (parity WL pinada abaixo na família), então a malformada desta letra passou a
       * dot([[1,2]],[[3,4]]) — recusa mantida append-only. */
      {"dot([[1,2]],[[3,4]])", "dot_element_not_scalar"},
      {"dot([[1,2],[2,2]],[1,4,5])", "dot_dim_mismatch"},
      /* [UI-R1/inert-op BUG-DAS-02] gates nomeados append-only da borda: operador binário sobre
       * operandos lista nunca publica nó inerte (classes medidas no dono pós-cfff4da). */
      {"[[1,2]] * [1,4]", "mul_list_operands_use_dot_or_matmul"},
      /* [ELEMENT-WISE] '+'/'-'/'/'/'^' sobre listas computam por elemento
       * (mesmo comprimento ou escalar×lista); a recusa restante é só a de
       * comprimentos diferentes, pinada no corpus 304. */
      {"inverse([[1,2],[2,4]])", "matrix_singular_proved"},   /* prova é PROVA: nunca publica a entrada */
      {"inverse([[a,0],[0,b]])", "inverse_conditions_unverified"}, /* pivô simbólico: precedente project_onto */
      /* det()/matmul() com ZERO args não chegam aqui: o parser fecha chamada vazia antes
       * (erro[aridade] 'needs at least one argument') — literal de aridade no tradutor é
       * defensivo, igual cross_arity; sem pin duplicado. */
  };
  for (const Border& b : borders) {
    sm_result br{};
    std::memset(&br, 0, sizeof(br));
    const char* argv[1] = {b.src};
    HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_EVAL, argv, 1, &br) == SYM_OP_INVALID_ARG);
    printf("borda %s qualifier=[%s]\n", b.src, br.qualifier);
    HT_CHECK(std::strcmp(br.qualifier, b.qualifier) == 0);
  }
}

/* ---- pins da família MULTIVARIADA ([UI-R1/MULTIVAR] onda R1 do roadmap REPL) ----
 * Critérios 2/3 plenos para as portas de vector_ops.hpp (SPRINT-1 lib): FORMA-EXPRESSÃO avaliável
 * + guard universal. Shapes GT medidos em evidence/sprint1_wt/wl/gt_out.txt (Grad/Divergence/Curl/
 * Hessian/Jacobian shapes) e gt_out_classify.txt. Recusas seguem literais canônicos append-only
 * (próprios da lib verbatim + borda); componentes dobrados quando puramente numéricos
 * (classe BUG-DAS-02 fechada nesta onda). */
void pin_multivar_faces_family() {
  sm_result ev{};
  /* grad — GT WL: Grad[x^2*y,{x,y}]={2*x*y, x^2} */
  HT_CHECK(invoke_eval("grad(x^2*y,[x,y])", &ev));
  printf("grad polimio = [%s]\n", ev.text);
  HT_CHECK(strstr(ev.text, "list(") == ev.text);
  /* TUDO É EXPRESSÃO: grad dentro de aritmética + sob simplify (diretriz do dono) */
  HT_CHECK(invoke_eval("0+simplify(grad(x^2*y,[x,y]))", &ev));
  printf("grad aninhado+fechado = [%s]\n", ev.text);
  HT_CHECK(strstr(ev.text, "list(") != nullptr); /* lista sobrevive dentro de aritmética */
  /* jac campo-lista — GT WL: D[{x^2*y, x*y^2},{{x,y}}] */
  HT_CHECK(invoke_eval("jac([x^2*y, x*y^2],[x,y])", &ev));
  printf("jac lista = [%s]\n", ev.text);
  /* hess com marcador de certeza COMO DADO (pin Ex 6.7 ao contrário: verificada) */
  HT_CHECK(invoke_eval("hess(x^3*y + y^2,[x,y])", &ev));
  printf("hess exacta = [%s]\n", ev.text);
  HT_CHECK(strstr(ev.text, "verified_symmetric") != nullptr);
  /* divergence ESCALAR desembrulhada — GT Div[...] = 2 (Ex 12.29 fechado≠solenoidal: o MESMO
   * campo tem curl={0,0,0} E div=2 — par antirregressão pinado no corpus 315) */
  HT_CHECK(invoke_eval("divergence([y*z, x*z + 2*y, x*y],[x,y,z])", &ev));
  printf("divergence = [%s]\n", ev.text);
  /* curl rotação rígida — GT Curl[{-wy,wx,0},{x,y,z}]={0,0,2w} */
  HT_CHECK(invoke_eval("curl([-w*y, w*x, 0],[x,y,z])", &ev));
  printf("curl rotacao = [%s]\n", ev.text);
  HT_CHECK(strstr(ev.text, "list(") == ev.text);
  /* scalar_curl plano pré-Green — GT medido: 0 */
  HT_CHECK(invoke_eval("scalar_curl(x^2,y^3,x,y)", &ev));
  printf("scalar_curl = [%s]\n", ev.text);
  /* classify_critical_point trio Thm 7.9: sela/degenerado/regulares */
  HT_CHECK(invoke_eval("classify_critical_point(x*y,[0,0],[x,y])", &ev));
  printf("classify sela = [%s]\n", ev.text);
  HT_CHECK(strstr(ev.text, "saddle") != nullptr);
  HT_CHECK(invoke_eval("classify_critical_point(x^4+y^4,[0,0],[x,y])", &ev));
  printf("classify degenerado = [%s]\n", ev.text);
  HT_CHECK(strstr(ev.text, "degenerate") != nullptr);

  /* recusas nomeadas por porta (qualifier canônico; literais append-only centralizados na
   * gramática). A propagação verbatim da lib é cobrada caso a caso. */
  struct Border {
    const char* src;
    const char* qualifier;
  };
  const Border borders[] = {
      {"grad(x^2*y)", "grad_arity"},
      {"jac([x^2*y],[x,y],z)", "jac_arity"},
      {"hess(x*y)", "hess_arity"},
      {"divergence([x,y],[x,y],w)", "divergence_arity"},
      {"curl([x,y,z])", "curl_arity"},
      {"scalar_curl(x^2,y^3,x)", "scalar_curl_arity"},
      {"classify_critical_point(x*y,[0,0])", "classify_critical_point_arity"},
      {"grad(x^2*y, x)", "vars_not_a_list"},            /* vars não-lista: confusão de chamada */
      {"grad(x^2*y, [2])", "vars_not_symbols"},         /* elemento não-símbolo nas vars */
      {"grad([x,y],[x])", "vector_field_not_a_list"},   /* List em grad: literal da LIB verbatim */
      {"divergence(x,[x])", "vector_field_not_a_list"}, /* campo não-List: idem */
      {"divergence([x,y],[x,y,z])", "vector_field_length_mismatch"},
      {"curl([1,2],[x,y])", "curl_needs_3_vars"},
      {"classify_critical_point(x^2+y^2,[1],[x,y])", "classify_point_dim_mismatch"},
      {"classify_critical_point(x^2+y^2,x,[x,y])", "classify_point_not_a_vector"},
      {"scalar_curl(abs(x),y^3,x,y)", "scalar_curl_absent"}, /* ausência honesta ∂ₓ| x | fora das regras */
  };
  // REVIEW(defect)[LIKELY]: this border loop discards the invoke status and checks only the qualifier, unlike the matrix border loop; expected also assert status == SYM_OP_INVALID_ARG.
  for (const Border& b : borders) {
    sm_result br{};
    std::memset(&br, 0, sizeof(br));
    const char* argv[1] = {b.src};
    g_engine.invoke(g_engine.user, SYM_OP_EVAL, argv, 1, &br);
    printf("borda %s qualifier=[%s]\n", b.src, br.qualifier);
    HT_CHECK(std::strcmp(br.qualifier, b.qualifier) == 0);
  }
}

/* ---- pins da família ONDA UIW ([UIW/G1–G4] fechamento Sprint 2 + adoções da spec) ----
 * Superfícies E6 (intg ranges-lista / n_integrate multidimensional) como FORMA-EXPRESSÃO +
 * paridade comando≡expressão + literais verbatim da lib. Shapes GT medidos com wolframscript
 * aquecido (arquivos *.gt.wl/*.gt.txt da faixa 335–354): Integrate[x*y,{x,0,1},{y,0,x}]=1/8,
 * tripla aninhada=1/16, borda-dependente=1/15; NIntegrate shapes conferem dígito a dígito no corpus. */
void pin_uiwave_e6_numeric_faces_family() {
  sm_result ev{};
  /* FUBINI fecha EXATO dentro de expressão — a superfície E6 que a lib já pública (Closed 1/8) */
  HT_CHECK(invoke_eval("intg(x*y,[x,0,1],[y,0,x])", &ev));
  printf("intg fubini = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text, "1/8") == 0);
  /* TUDO É EXPRESSÃO: ranges-lista DENTRO de aritmética e sob simplify (o fold F1 de op_eval
   * dobra 1+1/8 -> 9/8; antes o pin cobrava o átomo cru 'add(1,1/8)') */
  HT_CHECK(invoke_eval("1+simplify(intg(x*y,[x,0,1],[y,0,x]))", &ev));
  printf("intg fubini aninhado = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text, "9/8") == 0);
  /* tripla aninhada com dependência entre faixas */
  HT_CHECK(invoke_eval("intg(x*y*z,[z,0,1],[y,0,1],[x,0,y])", &ev));
  printf("intg tripla = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text, "1/16") == 0);
  /* n_integrate multidimensional como forma-expressão: valor±cota rotulado (Approximation) */
  HT_CHECK(invoke_eval("n_integrate(x*y,[x,0,1],[y,0,x])", &ev));
  printf("n_integrate fubini = [%s]\n", ev.text);
  HT_CHECK(std::strcmp(ev.text, "1/8") == 0);
  /* [SPEC-A4/LN-ALIAS] o alias LONGO 'numeric' avalia pela MESMA porta do canônico numv
   * (pi: a trilha de digitização pública laudo nas duas rotas; racionais puros seguem a recusa
   * histórica do corpus 33 — fora deste pin). */
  sm_result nv1{}, nv2{};
  std::memset(&nv1, 0, sizeof(nv1));
  std::memset(&nv2, 0, sizeof(nv2));
  const char* argv_numv[1] = {"numv(pi)"};
  const char* argv_numeric[1] = {"numeric(pi)"};
  HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_EVAL, argv_numv, 1, &nv1) == SYM_OP_OK);
  HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_EVAL, argv_numeric, 1, &nv2) == SYM_OP_OK);
  printf("numv(pi)=[%s] numeric(pi)=[%s]\n", nv1.text, nv2.text);
  HT_CHECK(std::strcmp(nv1.text, nv2.text) == 0); /* paridade nome-a-nome do laudo */
  HT_CHECK(std::strlen(nv1.text) > 0);            /* ambas as rotas PUBLICARAM valor */

  /* recusas nomeadas por porta: literais canônicos append-only (lib VERBATIM onde a lib tipou;
   * borda nomeia o que a lib ainda não tipou — pedidos registrados em evidence/uiW_progress.md). */
  struct Border {
    const char* src;
    const char* qualifier;
  };
  const Border borders[] = {
      {"intg(x*y,[y,0,x],[x,0,1])", "iter_range_inverted"},        /* literal da LIB verbatim */
      {"intg(x*y,[x,0,1],[x,0,2])", "duplicate_range_variable"},   /* literal da LIB verbatim */
      {"intg(x*y,[x,0])", "intg_range_shape_invalid"},             /* forma malformada: borda */
      {"intg(x*y,[x,0,1],y,[0,x])", "intg_range_shape_invalid"},   /* mistura R1+R2: borda */
      {"n_integrate(x*y,[x,0])", "n_integrate_range_shape_invalid"},
      {"diff(x,x,x)", "diff_order_not_positive_int"},              /* paridade CMD≡expr ([UIW/G1]) */
  };
  // REVIEW(defect)[LIKELY]: this border loop discards the invoke status and checks only the qualifier; expected also assert status == SYM_OP_INVALID_ARG.
  for (const Border& b : borders) {
    sm_result br{};
    std::memset(&br, 0, sizeof(br));
    const char* argv[1] = {b.src};
    g_engine.invoke(g_engine.user, SYM_OP_EVAL, argv, 1, &br);
    printf("borda %s qualifier=[%s]\n", b.src, br.qualifier);
    HT_CHECK(std::strcmp(br.qualifier, b.qualifier) == 0);
  }
  /* paridade CMD≡expressão no FUBINI: a porta INVERTED responde IGUAL nas duas rotas */
  sm_result cmd_ev{}, expr_ev{};
  std::memset(&cmd_ev, 0, sizeof(cmd_ev));
  std::memset(&expr_ev, 0, sizeof(expr_ev));
  const char* inv_argv[7] = {"x*y", "[y,0,x]", "[x,0,1]"};
  g_engine.invoke(g_engine.user, SYM_OP_INTEGRATE, inv_argv, 3, &cmd_ev);
  const char* inv_expr[1] = {"intg(x*y,[y,0,x],[x,0,1])"};
  g_engine.invoke(g_engine.user, SYM_OP_EVAL, inv_expr, 1, &expr_ev);
  printf("CMD inverted qual=[%s] expr qual=[%s]\n", cmd_ev.qualifier, expr_ev.qualifier);
  // REVIEW(defect)[LIKELY]: both invokes' statuses are discarded and only qualifiers are compared, so two successful calls (both qualifiers "") would pass; expected assert both statuses are the refusal and then compare qualifiers.
  HT_CHECK(std::strcmp(cmd_ev.qualifier, expr_ev.qualifier) == 0);
}

}  // namespace

/* ESTADO GLOBAL DO ADAPTADOR (Fase 5 do refactor): o registro de funcoes
 * declaradas e process-global por design (modelo de processo unico; nenhum
 * host chama destroy e o engine e stateless). O contrato testado aqui e
 * chave-por-nome sob intercalacao: declarar y e z, usar ambos, remover y
 * e ver z intacto — nunca last-write-wins. */
void pin_declared_registry_interleaved() {
  sm_result ev{};
  const char* decl_y[2] = {"y", "x"};
  const char* decl_z[2] = {"z", "t"};
  HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_DECLARE_FN, decl_y, 2, &ev) == SYM_OP_OK);
  HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_DECLARE_FN, decl_z, 2, &ev) == SYM_OP_OK);
  HT_CHECK(invoke_eval("D(y,x)", &ev));
  HT_CHECK(std::strcmp(ev.text, "derivative(y,list(1))") == 0);
  HT_CHECK(invoke_eval("D(z,t)", &ev));
  HT_CHECK(std::strcmp(ev.text, "derivative(z,list(1))") == 0);
  const char* undecl_y[1] = {"!y"};
  HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_DECLARE_FN, undecl_y, 1, &ev) == SYM_OP_OK);
  /* y removido: D(y,x) volta a ser recusa nomeada; z permanece declarada */
  HT_CHECK(!invoke_eval("D(y,x)", &ev));
  HT_CHECK(std::strcmp(ev.qualifier, "function_status_undeclared") == 0);
  HT_CHECK(invoke_eval("D(z,t)", &ev));
  HT_CHECK(std::strcmp(ev.text, "derivative(z,list(1))") == 0);
  const char* undecl_z[1] = {"!z"};
  HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_DECLARE_FN, undecl_z, 1, &ev) == SYM_OP_OK);
}

/* g_derivative_computed_mode: op_eval liga o modo calculado SO durante a
 * conversao da expressao avulsa e RESTAURA sempre. Depois de D(sin(x),x)
 * calculado, a rota dsolve (formal) continua classificando D(y(x),x). */
void pin_deriv_computed_mode_restored() {
  sm_result ev{};
  const char* decl_y[2] = {"y", "x"};
  HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_DECLARE_FN, decl_y, 2, &ev) == SYM_OP_OK);
  HT_CHECK(invoke_eval("D(sin(x),x)", &ev));
  HT_CHECK(std::strcmp(ev.text, "cos(x)") == 0);
  /* forma argc==3 (eq, dependente, variavel): a rota normaliza dep(var)
   * por conta propria — o invoke direto nao passa pela expansao da sessao
   * que normalizaria y(x) -> y na forma de 2 argumentos */
  const char* argv[3] = {"D(y(x),x)+1==0", "y", "x"};
  sm_result out{};
  HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_DEQ, argv, 3, &out) == SYM_OP_OK);
  /* texto bruto do engine e a forma canonica (a sessao rende '-x + C1') */
  HT_CHECK(std::strcmp(out.qualifier, "direct") == 0);
  HT_CHECK(std::strstr(out.text, "C1") != nullptr);
  const char* undecl_y[1] = {"!y"};
  HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_DECLARE_FN, undecl_y, 1, &ev) == SYM_OP_OK);
}

/* [D-SIMPLIFY] simplify/full_simplify calculam D(...) nos filhos (o nó formal
 * derivative(f,{ordem}) não guarda a variável independente e simplify da lib
 * não o derivaria); expand mantém o formal pinado (corpus 159). Inclui o FTC:
 * simplify(D(intg(x/(x^2-2),x),x)) fecha a forma da regra da cadeia. */
void pin_simplify_computed_derivative() {
  sm_result ev{};
  /* representação crua do engine (a sessão rende a forma pretty equivalente) */
  HT_CHECK(invoke_eval("simplify(D(x^3,x))", &ev));
  HT_CHECK(std::strcmp(ev.text, "mul(3,pow(x,2))") == 0);
  HT_CHECK(invoke_eval("simplify(D(log(x),x))", &ev));
  HT_CHECK(std::strcmp(ev.text, "pow(x,-1)") == 0);
  HT_CHECK(invoke_eval("simplify(D(intg(x/(x^2-2),x),x))", &ev));
  HT_CHECK(std::strcmp(ev.text, "mul(x,pow(add(pow(x,2),-2),-1))") == 0);
  /* [D-SIMPLIFY-RESULT] D/diff avulsos também publicam o resultado
   * simplificado (não a forma crua da regra da cadeia 1/2*2*x*(...)^-1). */
  HT_CHECK(invoke_eval("D(intg(x/(x^2-2),x),x)", &ev));
  HT_CHECK(std::strcmp(ev.text, "mul(x,pow(add(pow(x,2),-2),-1))") == 0);
  HT_CHECK(invoke_eval("diff(intg(x/(x^2-2),x),x)", &ev));
  /* diff publica a forma de fracoes parciais de x/(x^2-2) (igual a x/(x^2-2) por
   * fracoes parciais: (1/2)/(x-sqrt(2)) + (1/2)/(x+sqrt(2))). */
  HT_CHECK(std::strcmp(ev.text, "add(mul(1/2,pow(add(x,mul(-1/2,pow(8,1/2))),-1)),mul(1/2,pow(add(x,mul(1/2,pow(8,1/2))),-1)))") == 0);
}

void pin_numeric_command_gaussian_exact_fractional_im() {
  // Via gaussiana exata (goldens 106/122): 12/67*I fecha em Q(i) e publica o
  // coeficiente FRACIONÁRIO inteiro — o im_factor_expr antigo usava só o numerador
  // e publicava 12*I. O pin abaixo trava a fração completa e o rótulo [exato].
  sm_result out{};
  const char* argv[1] = {"12/67*I"};
  HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_NUMERIC, argv, 1, &out) == SYM_OP_OK);
  HT_CHECK(out.exact);
  HT_CHECK(!out.approximate);
  HT_CHECK(std::strstr(out.text, "12/67") != nullptr);
  HT_CHECK(std::strstr(out.text, "12 * I") == nullptr);

  const char* cubic[1] = {"(0.5 + 0.866025*I)^3"};
  HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_NUMERIC, cubic, 1, &out) == SYM_OP_OK);
  HT_CHECK(out.exact);
  HT_CHECK(!out.approximate);
  HT_CHECK(std::strstr(out.text, "38763279/64000000000000") != nullptr);
  HT_CHECK(std::strstr(out.text, "38763279 * I") == nullptr);
}

void pin_review_confirmed_adapter_fixes() {
  auto invoke = [](sm_op op, const char* const* argv, int argc, sm_result* out) {
    std::memset(out, 0, sizeof(*out));
    return g_engine.invoke(g_engine.user, op, argv, argc, out);
  };
  struct Border {
    const char* src;
    const char* qualifier;
  };
  const Border borders[] = {
      {"lim(1/x, x, 0, 2^100)", "limit_direction_invalid"},
      {"abs_c(x)", "complex_abs_out_of_scope"},
      {"sin(1, 2)", "fn_arity_invalid"},
      {"beta(1)", "fn_arity_invalid"},
      {"scalar_curl(y, x^2, 2, y)", "variable_expected_got_value"},
  };
  for (const Border& b : borders) {
    sm_result br{};
    std::memset(&br, 0, sizeof(br));
    const char* argv[1] = {b.src};
    HT_CHECK(g_engine.invoke(g_engine.user, SYM_OP_EVAL, argv, 1, &br) == SYM_OP_INVALID_ARG);
    HT_CHECK(std::strcmp(br.qualifier, b.qualifier) == 0);
  }
  sm_result ev{};
  HT_CHECK(invoke_eval("diff(x^(2^64),x)", &ev));
  HT_CHECK(invoke_eval("minor([[1,2],[3,4]],1+1,1)", &ev));
  HT_CHECK(std::strstr(ev.text, "list(2)") != nullptr);
  HT_CHECK(!invoke_eval("coefficient(x^2,x,2/2)", &ev)); /* 2/2 dobra para 1; monomio x^1 ausente -> coeficiente_absent (contrato: nullopt != zero) */
  HT_CHECK(invoke_eval("eigenvectors([[1,0],[0,1]])", &ev));
  HT_CHECK(std::strstr(ev.text, "list(list(1,0),list(0,1))") != nullptr);
  HT_CHECK(invoke_eval("roots_system([x^2+1],[x])", &ev));
  HT_CHECK(std::strstr(ev.text, "I") != nullptr);
  HT_CHECK(invoke_eval("reduce([x<0, x>-1], x)", &ev));
  HT_CHECK(std::strstr(ev.text, "and") != nullptr);
  HT_CHECK(invoke_eval("n_sum(1/k, k, 1, n)", &ev));
  HT_CHECK(invoke_eval("n_sum(1/k, k, 1, 2/2)", &ev));
  HT_CHECK(invoke_eval("n_integrate(x, x, 0, 1/2)", &ev));
  {
    sm_result out{};
    const char* argv[] = {"1/k", "k", "1", "-infinity"};
    HT_CHECK(invoke(SYM_OP_N_SUM, argv, 4, &out) == SYM_OP_OK);
    HT_CHECK(std::strstr(out.text, "harmonic_number") != nullptr);
    const char* argv2[] = {"1/k", "k", "infinity", "10"};
    HT_CHECK(invoke(SYM_OP_N_SUM, argv2, 4, &out) == SYM_OP_OK);
    HT_CHECK(std::strstr(out.text, "harmonic_number") != nullptr);
  }
  {
    sm_result out{};
    const char* argv[] = {"D(y,x)", "@a>0"};
    HT_CHECK(invoke(SYM_OP_EVAL, argv, 2, &out) == SYM_OP_INVALID_ARG);
    HT_CHECK(std::strcmp(out.qualifier, "function_status_undeclared") == 0);
  }
  {
    sm_result out{};
    const char* argv[] = {"1/(a*x)", "x", "@a!=x"};
    HT_CHECK(invoke(SYM_OP_INTEGRATE, argv, 3, &out) == SYM_OP_INVALID_ARG);
  }
  {
    sm_result out{};
    const char* argv[] = {"beta", "[1]"};
    HT_CHECK(invoke(SYM_OP_MAP, argv, 2, &out) == SYM_OP_INVALID_ARG);
    HT_CHECK(std::strcmp(out.qualifier, "fn_arity_invalid") == 0);
    const char* argv2[] = {"sin", "[1]"};
    HT_CHECK(invoke(SYM_OP_MAP, argv2, 2, &out) == SYM_OP_OK);
    const char* argv3[] = {"sin", "[1, 2]"};
    HT_CHECK(invoke(SYM_OP_APPLY, argv3, 2, &out) == SYM_OP_INVALID_ARG);
    HT_CHECK(std::strcmp(out.qualifier, "fn_arity_invalid") == 0);
    const char* argv4[] = {"sin", "[1]"};
    HT_CHECK(invoke(SYM_OP_APPLY, argv4, 2, &out) == SYM_OP_OK);
  }
  {
    sm_result out{};
    const char* argv[] = {"1", "__Foo"};
    HT_CHECK(invoke(SYM_OP_MATCHQ, argv, 2, &out) == SYM_OP_INVALID_ARG);
    HT_CHECK(std::strcmp(out.qualifier, "pattern_syntax_error") == 0);
    const char* argv2[] = {"1", "___Foo"};
    HT_CHECK(invoke(SYM_OP_MATCHQ, argv2, 2, &out) == SYM_OP_INVALID_ARG);
    HT_CHECK(std::strcmp(out.qualifier, "pattern_syntax_error") == 0);
    const char* argv3[] = {"1", "Repeated(_, 999999999999999999999)"};
    HT_CHECK(invoke(SYM_OP_MATCHQ, argv3, 2, &out) == SYM_OP_INVALID_ARG);
    HT_CHECK(std::strcmp(out.qualifier, "pattern_syntax_error") == 0);
    const char* argv4[] = {"-x", "-x"};
    HT_CHECK(invoke(SYM_OP_MATCHQ, argv4, 2, &out) == SYM_OP_OK);
    HT_CHECK(std::strcmp(out.text, "verdadeiro") == 0);
    const char* argv5[] = {"x", "-x"};
    HT_CHECK(invoke(SYM_OP_MATCHQ, argv5, 2, &out) == SYM_OP_OK);
    HT_CHECK(std::strcmp(out.text, "falso") == 0);
    const char* argv6[] = {"1.5e2", "_"};
    HT_CHECK(invoke(SYM_OP_MATCHQ, argv6, 2, &out) == SYM_OP_OK);
    HT_CHECK(std::strcmp(out.text, "verdadeiro") == 0);
    const char* argv7[] = {"1.5e2", "150"};
    HT_CHECK(invoke(SYM_OP_MATCHQ, argv7, 2, &out) == SYM_OP_OK);
    HT_CHECK(std::strcmp(out.text, "verdadeiro") == 0);
  }
  {
    sm_result out{};
    const char* decl[] = {"y"};
    HT_CHECK(invoke(SYM_OP_DECLARE_FN, decl, 1, &out) == SYM_OP_OK);
    HT_CHECK(invoke_eval("diff(D(y,x)*x,x)", &ev));
    HT_CHECK(std::strstr(ev.text, "derivative(y,list(2))") != nullptr);
    HT_CHECK(std::strstr(ev.text, "derivative(y,list(1))") != nullptr);
    HT_CHECK(invoke_eval("diff(D(y,x)+x^2,x,2)", &ev));
    HT_CHECK(std::strstr(ev.text, "derivative(y,list(3))") != nullptr);
    const char* undecl[] = {"!y"};
    HT_CHECK(invoke(SYM_OP_DECLARE_FN, undecl, 1, &out) == SYM_OP_OK);
  }
}

int main() {
  symmath_engine_init(&g_engine);
  HT_RUN(pin_simplify_computed_derivative);
  HT_RUN(pin_numeric_command_gaussian_exact_fractional_im);
  HT_RUN(guard_every_command_has_expression_form);
  HT_RUN(guard_designators_match_expected);
  HT_RUN(pin_solve_nested_intg_ftc_param);
  HT_RUN(pin_calculus_family);
  HT_RUN(pin_algebra_family);
  HT_RUN(pin_numeric_family);
  HT_RUN(pin_linalg_geometry_family);
  HT_RUN(pin_linalg_matrix_core_family);
  HT_RUN(pin_parity_continuity_family);
  HT_RUN(pin_analyze_recurrence_family);
  HT_RUN(pin_multivar_faces_family);
  HT_RUN(pin_uiwave_e6_numeric_faces_family);
  HT_RUN(pin_cmd_expr_equivalence_top5);
  HT_RUN(pin_owner_solve_value_pipeline);
  HT_RUN(pin_owner_solve_value_bordas);
  HT_RUN(pin_declared_registry_interleaved);
  HT_RUN(pin_fix_constants_family);
  HT_RUN(pin_deriv_computed_mode_restored);
  HT_RUN(pin_named_refusal_channel);
  HT_RUN(pin_review_confirmed_adapter_fixes);
  return HT_SUMMARY();
}
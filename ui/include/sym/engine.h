/* sym_engine.h - interface do motor em TERMINO DE TEXTO E HANDLES OLOCOS.
 *
 * Regra de arquitetura: NENHUM tipo da biblioteca C++ aparece aqui. O motor recebe
 * texto (expressoes como strings lineares) e devolve texto + estado tipado. Um
 * adaptador C++ preenche esta tabela chamando a biblioteca; o nucleo C99 so chama
 * atraves destes ponteiros.
 * [UIF-O1 documentation alignment / BATCH-micro-hardening member 2] Precision note on the contract:
 * an unknown operation id carrying no arguments at all returns SYM_OP_INVALID_ARG because the uniform
 * entry guard runs before the operation table, so such already-invalid calls never reach the
 * NOT_SUPPORTED default; every OTHER non-catalogued operation id still yields SYM_OP_NOT_SUPPORTED,
 * never a guess.
 */
#ifndef SYM_UI_ENGINE_H
#define SYM_UI_ENGINE_H

#ifdef __cplusplus
extern "C" {
#endif
#define SYM_UI_C_HEADER

#include "sym/types.h"

/* Codigos de operacao. Espelham EXATAMENTE o catalogo confirmado na descoberta
 * (ui/docs/discovery.md); codigos ausentes aqui = nao suportados por contrato. */
typedef enum {
  SYM_OP_EVAL = 0,      /* avaliar/normalizar uma expressao              eval(e)        */
  SYM_OP_DIFF,          /* derivar                                       diff(f,x[,n])  */
  SYM_OP_INTEGRATE,     /* integrar; a/b nulos => indefinida             intg(f,x,a,b)  */
  SYM_OP_LIMIT,         /* limite                                        lim(f,x,a)     */
  SYM_OP_TAYLOR,        /* serie de Taylor                               taylor(f,x,x0,n)*/
  SYM_OP_SIMPLIFY,      /* simplificar                                   simplify(e)    */
  SYM_OP_EXPAND,        /* expand                                        expand(e)      */
  SYM_OP_FACTOR,        /* factor                                        factor(e)      */
  SYM_OP_TOGETHER,      /* together                                     together(e)    */
  SYM_OP_APART,         /* apart                                         apart(e[,x])   */
  SYM_OP_CANCEL,        /* cancel                                        cancel(e)      */
  SYM_OP_EQUIVALENT,    /* equivalencia decide VERDADE/FALSA             eq(l,r)        */
  SYM_OP_NUMERIC,       /* avaliacao numerica APROXIMADA                 numv(e)        */
  SYM_OP_SOLVE,         /* resolver equacao(s)                          solve(eq,x)     */
  SYM_OP_TRIG_EXPAND,   /* trig_expand                                  texp(e)        */
  SYM_OP_TRIG_REDUCE,   /* trig_reduce                                  treduce(e)     */
  /* [DSOLVE] EDO simbólica por CLASSE declarada. A casa não adivinha classe: o primeiro argumento
   * nomeia a forma (direct|separable|linear|constcoef|exact|homog|bernoulli|laplace) e os demais são
   * os dados estruturados dessa classe — mesma disciplina de ode_families.hpp ("ausência declarada >
   * chute de dispatch"). Append-only no fim da enumeração, antes do marcafim. */
  SYM_OP_DEQ,           /* dsolve(classe, dados...)                     resolvers EDO  */
  /* [MAP/APPLY] Combinadores funcionais sobre listas (docs/list_map_apply.md; medição do
   * oráculo Wolfram 12.3 em evidence/map_apply_probe.wl). Append-only antes do marcafim: nenhum
   * código existente foi renumerado. Recusas nomeadas viajam no canal qualifier. */
  SYM_OP_LIST,          /* list(a,b,...) -> nó List da lib               sequencias    */
  SYM_OP_MAP,           /* map(f,[e1,..]) aplica f elemento a elemento   Map[f,list]   */
  SYM_OP_APPLY,         /* apply(g,[a1,..]) troca a cabeça               Apply[g,list] */
  /* [MISSÃO repl-expand item 2] Ilha numérica da biblioteca (include/symmath/numeric).
   * Append-only antes do marcafim: nenhum código existente foi renumerado. Recusas nomeadas
   * viajam no canal qualifier (mesma disciplina das demais portas). */
  SYM_OP_ROOTS,         /* roots(poly,var) raízes de polinômio             NSolve        */
  SYM_OP_FIND_ROOT,     /* find_root(f,var,a,b) testemunha por bisseção      FindRoot      */
  SYM_OP_N_SUM,         /* n_sum(termo,idx,a,b[,passo])                     NSum          */
  SYM_OP_N_PRODUCT,     /* n_product(fator,idx,a,b[,passo])                 Product       */
  SYM_OP_N_INTEGRATE,   /* n_integrate(f,var,a,b) quadratura numerica        NIntegrate    */
  SYM_OP_OPTIMIZE,      /* optimize(f,var) minimo local de funcao real        NMinimize    */
  /* [REPL-UNIVERSAL/SOLVAL] Avaliar uma expressão EM CADA solução guardada: at(expr, sol) onde
   * sol é a lista canônica devolvida por solve() como forma-expressão (elementos xi==valor
   * reparseáveis). Produz um valor por solução — equivalente a 'f /@ (x /. Solve[eq,x])'.
   * Append-only antes do marcafim: nenhum código existente foi renumerado. */
  SYM_OP_EVAL_AT,       /* at(expr, sol) f em cada solução                    f/@(x/.sol)   */
  /* [SPRINT-1/F3 PLOT-FACE] Amostragem da face-ploto: avalia uma expressão em UM ponto e
   * publica a aproximação rotulada. O comando plot(...) ORQUESTRA na sessão (janela a..b,
   * W_colunas amostras uniformes) chamando esta porta uma vez por coluna; recusas tipadas
   * (symbol_not_bound / plot_form_unsupported / sample_not_finite) viajam no canal qualifier.
   * Append-only antes do marcafim: nenhum código existente foi renumerado. */
  SYM_OP_SAMPLE,        /* sample(expr,var,xv) valor em um ponto               plot sampling  */
  /* [SPRINT-1/F3] Token de ROTEAMENTO do comando 'plot(f, a..b)': a SESSÃO interpreta nativo
   * (divide a janela, coleta amostras via SYM_OP_SAMPLE, desenha com sm_plot_render). Nenhum
   * motor o recebe: só a tabela de comandos o referencia. Motores que não tratam o token
   * devolvem NOT_SUPPORTED por contrato (ausência ≠ palpite). */
  SYM_OP_PLOT,          /* plot(f, a..b) grade ASCII (sessão-nativo)              ASCII plot   */
  /* [DECL-FIRST/declare] APPEND-ONLY antes do marcafim: a SESSÃO notifica o motor sobre
   * declarações 'nome = function(v)' para que os gates de D computado distingam função
   * DECLARADA de símbolo livre — declarada expõe o nó FORMAL derivative(nume,list(n)) em vez
   * de zero silencioso ou recusa (medição do dono: y=function(x); D(y,x)). argc 1 declara;
   * argv[0]=='!'+nome remove (rebind a valor / clear varrem). Motores sem este op seguem o
   * contrato NOT_SUPPORTED (ausência ≠ palpite). Nenhum código existente renumerado. */
  SYM_OP_DECLARE_FN,
  /* [SPEC-A4/procedência] Setting de precisão da sessão ('precision N' / 'precision off'): a
  * SESSÃO notifica o motor para que numv SEM dígitos explícitos use a configuração gravada e
  * rotule a procedência (fonte:session) em vez de agir em silêncio (§5-alt-2 do autor da spec).
  * Motores sem este op seguem NOT_SUPPORTED por contrato. Append-only antes do marcafim. */
  SYM_OP_SET_PRECISION,
  /* [TOLERANCE] Tolerancia global de decisao ('tolerance <eps>' / 'tolerance off'):
   * a sessao notifica o motor; verify_relation da lib decide valores dentro da
   * tolerancia como IGUAIS na camada aproximada (exact=false). Sem op: NOT_SUPPORTED. */
  SYM_OP_SET_TOLERANCE,
  /* [PATTERNS-REPL] Réplica do tutorial Wolfram "Patterns" na superfície do
   * REPL (docs/patterns_wolfram_replica.md): o argv de padrão viaja como TEXTO
   * CRU (sem passar pelo parser C99 — cabeças arbitrárias f(x_), `..`, `|` não
   * existem na gramática de expressões) e é lido por um parser dedicado do
   * adaptador sobre engine/patterns.hpp. Comando-único como dsolve (sem
   * forma-expressão aninhável). Append-only antes do marcafim. */
  SYM_OP_MATCHQ,        /* matchq(expr, pattern) -> verdadeiro/falso (MatchQ) */
  SYM_OP_MATCH,         /* match(expr, pattern) -> list(name==valor) (Match) */
  SYM_OP_CASES,         /* cases(expr, pattern) -> elementos da lista que casam (Cases) */
  SYM_OP_REPLACE_PAT,   /* replace(expr, pattern, template) -> replace_all (/. com template) */
  /* [EXPAND-SIMPLIFY] Família expand/simplify (docs/expand_simplify_replica.md):
   * expõe faces já públicas da lib que o REPL não alcançava. Append-only antes
   * do marcafim. As portas que tomam Assumptions aceitam o slot extra de
   * hipóteses da sessão (mesmo transporte do intg); forma-expressão usa
   * Assumptions{} (sem hipótese declarada, nada é inventado). */
  SYM_OP_FULL_SIMPLIFY, /* full_simplify(e) — escopo Extended (FullSimplify) */
  SYM_OP_EXPAND_ALL,    /* expand_all(e) — expansão recursiva (ExpandAll) */
  SYM_OP_TRIG_FACTOR,   /* trig_factor(e) — fatoração trigonométrica */
  SYM_OP_FUNCTION_EXPAND, /* function_expand(e) — adição trig + distribuição */
  SYM_OP_POWER_EXPAND,  /* power_expand(e) — guardada por hipóteses (powdenest) */
  SYM_OP_COMPLEX_EXPAND, /* complex_expand(e) — fechamento em Q(i) */
  SYM_OP_REFINE,        /* refine(e) — avaliação condicional sob hipóteses */
  SYM_OP_PIECEWISE_EXPAND, /* piecewise_expand(e) — distribui sobre Piecewise */
  /* [REDUCE] Reduce do Wolfram sobre o núcleo existente: desigualdade pura ->
   * enunciado disjuntivo único (mesma amostragem entre críticos do solve);
   * equação(s) -> reduce_equations da lib. Append-only antes do marcafim. */
  SYM_OP_REDUCE,        /* reduce(expr, x) -> enunciado lógico (Reduce) */
  /* [SUM-PROD] Somatório/produtório SIMBÓLICO (evaluate_sum/evaluate_product da lib):
   * limites podem ser simbólicos (HarmonicNumber) ou infinitos; fora das famílias
   * prováveis o nó Sum/Product é PRESERVADO, nunca expandido. Append-only. */
  SYM_OP_SUM,           /* sum(termo,idx,inf,sup)   — Somatório simbólico */
  SYM_OP_PRODUCT,       /* product(fator,idx,inf,sup) — Produtório simbólico */
  /* [FIX-CONSTANTS] Fixação POST-HOC das constantes de uma família já calculada
   * (symmath::fix_constants): fix(family, x0, y0[, y'(x0)]) e a forma explícita
   * fix(family, x, x0, y0[, y'(x0)]), a contraparte de dsolve(eq,y) + fix(_,...).
   * Append-only antes do marcafim: nenhum código existente foi renumerado. */
  SYM_OP_FIX,           /* fix(family[, x], x0, y0[, y'(x0)])  fixação de constantes */
  /* [APPROX-UNC] Numero com incerteza explicita: approx(valor, eps) -> '~valor +- eps';
   * em eq/== decide por contencao no intervalo [valor-eps, valor+eps] (provas
   * exatas prevalecem). Append-only antes do marcafim. */
  SYM_OP_APPROX,        /* approx(valor, eps) — numero com incerteza */
  /* [NSOLVE] Resolucao numerica por Newton (lib find_root): nsolve(eq, x, inicio)
   * ou nsolve([eqs], [vars], [inicios]) — sistema diagonal. Append-only. */
  SYM_OP_NSOLVE,        /* nsolve(eq, x, inicio) — Newton numerico */
  SYM_OP_COUNT          /* marcafim (nao usar como operacao) */
} sm_op;

/* Resultado de uma operacao. text contem a linha canonica do resultado (ou o eco
 * quando ABSENT, para diagnostico). qualifiers e conditions sao listas separadas
 * por '\n'; o renderizador NUNCA as descarta. exact/approx rotulam o estado:
 * aproximado nunca deve ser exibido como exato. */
typedef struct {
  char text[SYM_UI_MAX_TEXT];       /* resultado (linear canonico) ou vazio se ABSENT */
  char qualifier[SYM_UI_MAX_QUAL];  /* rotulo do motor: "", "generic", "conditional-unchecked", ... */
  char conditions[SYM_UI_MAX_TEXT]; /* condicoes/hipoteses ('\n'-separadas); "" se nenhuma */
  bool exact;                       /* true somente se o motor garantiu forma exata fechada */
  bool approximate;                 /* true se envolve valor aproximado (ilha Numeric/double) */
  sm_u16 n_entries;                 /* entradas multiplas (ex.: cada solucao); 1 no caso comum */
} sm_result;

/* Tabela de funcoes. invoke recebe op + argv[] (textos crus JA divididos pela sessao,
 * sem parenteses externos) e argc. out pode ser NULL quando o chamador so quer status. */
typedef struct {
  void* user; /* handle opaco do adaptador */
  sm_status (*invoke)(void* user, sm_op op, const char* const* argv, int argc,
                      sm_result* out);
  /* opcional: libera recursos do handle; NULL = nada a liberar */
  void (*destroy)(void* user);
} sm_engine;

static inline bool sm_op_ok(sm_status s) { return s == SYM_OP_OK; }

#ifdef __cplusplus
}
#endif

#endif /* SYM_UI_ENGINE_H */
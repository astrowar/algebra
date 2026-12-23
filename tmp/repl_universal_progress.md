# repl-universal-expr — AUDITORIA E PROGRESSO

Diretriz do dono (lei da casa): **"O REPL deve reconhecer TUDO como expressão e sempre avaliar
uma expressão."** Consequências: (a) toda operação pública da lib é chamável DENTRO de qualquer
expressão (aninhamento livre); (b) comandos CMD() viram AÇÚCAR de aridade fixa sobre a
forma-expressão — o avaliador nunca precisa de rota especial.

## 1. Auditoria: catálogo de EXPRESSÃO hoje vs superfícies públicas

### 1.1 Nomes reconhecidos pelo parser como expressão (`ui/src/parser.c` catalog_fns, medido na HEAD)

Funções (18): `sin cos tan exp log gamma abs arcsin arccos arctan sinh cosh tanh erf floor sign ln D`
Constantes (3): `pi e i`
Sintaxe nativa de expressão: `[a,b,...]` (LIST), `==` (EQ→cond_equal), aritmética `+ - * / ^`, unário `-`.

O tradutor (`convert_fn` em `ui/adapter/symmath_adapter.cpp`) constrói SOMENTE nós
NUM/SYM/FN(FnKind)/NEG/ADD/MUL/DIV/POW/EQ/LIST + o nó de derivação de `D`. Nenhum OUTRO nome
de função atravessa a porta: fora do catálogo ⇒ recusa `UNKNOWN_NAME`.

### 1.2 Tabela de comandos (`session.c` commands[], 27 entradas) × contraparte-expressão

| # | comando | op do motor | face da lib usada pelo adaptador | estado ANTES | plano |
|---|---------|-------------|-----------------------------------|--------------|------|
| 1 | eval | SYM_OP_EVAL | text_to_expr (nativo) | **expressão-nativa** (toda linha é eval) | manter |
| 2 | eq | SYM_OP_EQUIVALENT | equivalent(l,r) | sintaxe nativa `==` (cond_equal) decide; `eq` decide formalmente | sugar mantido; `==` é a forma-expressão |
| 3 | diff | SYM_OP_DIFF | differentiate | **GAP** | família CÁLCULO |
| 4 | intg | SYM_OP_INTEGRATE | integrate / integrate_definite (+@spec) | **GAP** — PRIORIDADE ABSOLUTA (pin `solve(intg(u^2,u,0,x)==9,x)`⇒x=3) | família CÁLCULO |
| 5 | lim | SYM_OP_LIMIT | limit(f,limit_point) | **GAP** | família CÁLCULO |
| 6 | series | SYM_OP_SERIES | series + normal_series | **GAP** | família CÁLCULO |
| 7 | simplify | SYM_OP_SIMPLIFY | simplify_report | **GAP** | família ALGEBRAICA |
| 8 | expand | SYM_OP_EXPAND | expand | **GAP** | família ALGEBRAICA |
| 9 | factor | SYM_OP_FACTOR | factor_report | **GAP** | família ALGEBRAICA |
| 10 | together | SYM_OP_TOGETHER | together_report | **GAP** | família ALGEBRAICA |
| 11 | apart | SYM_OP_APART | apart_report(,x) | **GAP** | família ALGEBRAICA |
| 12 | cancel | SYM_OP_CANCEL | cancel_report | **GAP** | família ALGEBRAICA |
| 13 | texp | SYM_OP_TRIG_EXPAND | trig_expand | **GAP** | família ALGEBRAICA |
| 14 | treduce | SYM_OP_TRIG_REDUCE | trig_reduce | **GAP** | família ALGEBRAICA |
| 15 | numv | SYM_OP_NUMERIC | n_evaluate | **GAP** | família ALGEBRAICA (avaliacao numerica) |
| 16 | solve | SYM_OP_SOLVE | solve(eqs,unk) | **GAP** (parcial: já PARSA equações como expressão via sm_parse+convert; falta solve COMO função) | família SOLVER (forma eq-única/unknown-único; sistema vira [BORDA-COMANDO]) |
| 17 | dsolve | SYM_OP_DEQ | ode_solve_exact/ode_families | [BORDA-COMANDO] justificada: classe+dados estruturados por flag NÃO têm forma-expressão (argv[0] é nome de classe cru, não expressão); ver §3 | documentar |
| 18 | list | SYM_OP_LIST | list(items) | **expressão-nativa**: literal `[a,b,...]` produz o MESMO nó List | sugar mantido |
| 19 | map | SYM_OP_MAP | try_map_list + fn_kind_of(head-name) | [BORDA-COMANDO] candidata: cabeça é NOME-de-função, não Expressão; lista já tem literal nativo | decidir na fatia combinadores |
| 20 | apply | SYM_OP_APPLY | make_fn/custom_function head-swap | idem map | idem |
| 21 | roots | SYM_OP_ROOTS | n_roots | **GAP** | família NUMÉRICA |
| 22 | find_root | SYM_OP_FIND_ROOT | find_root_bracketed | **GAP** | família NUMÉRICA |
| 23 | n_sum | SYM_OP_N_SUM | n_sum(term,idx,a,b[,step]) | **GAP** | família NUMÉRICA |
| 24 | n_product | SYM_OP_N_PRODUCT | n_product(idem) | **GAP** | família NUMÉRICA |
| 25 | n_integrate | SYM_OP_N_INTEGRATE | n_integrate(f,{range}) | **GAP** | família NUMÉRICA |
| 26 | optimize | SYM_OP_OPTIMIZE | n_minimize(obj,{var}) | **GAP** | família NUMÉRICA |
| 27 | (sessão: help/version/format/...) | — | — | não-matemáticos; fora da diretriz | n/a |

### 1.3 Operações públicas da lib SEM nenhuma superfície no REPL (gap além dos comandos)

Medido em `include/symmath/`:
- `substitute` (algebra/structural.hpp) — Expression→Expression puro: GAP TOTAL. Plano: forma-expressão
  `substitute(e,de,para)` (sobrecarga escalar; simultaneidade da lib preservada). Fatia ALGEBRAICA.
- `recognize_rational` (core/numeric_facade.hpp) — valor aproximado→melhor racional canônico (estimado):
  GAP TOTAL. Plano: forma-expressão `recognize(aprox)` se a extração de double do nó for honesta;
  senão [BORDA] documentada. Fatia NUMÉRICA (decidir com medição).

## 2. Arquitetura da fechadura (sem tocar na lib)

- `catalog_fns` (parser.c) ganha os nomes por família — tabela FECHADA continua sendo a única porta.
- `convert_fn` (adapter) ganha dispatch GENÉRICO: nome da família ⇒ chama a MESMA face C++ pública que
  o CMD usa (differentiate/integrate/integrate_definite/limit/series/*_report/n_evaluate/n_roots/...),
  devolvendo um `Expression` REAL. Isso dá aninhamento livre de GRAÇA: `op_solve`/`op_integrate` já
  parseiam seus argumentos com `sm_parse`+`convert`; um `intg(...)` avaliado ali vira subárvore.
- CMDs permanecem FUNCIONAIS (açúcar de aridade fixa, contrato argv textual intacto — expects não quebram).
- Recusa de avaliação dentro de expressão: canal nomeado no qualifier do resultado (nunca mensagem-FALSA
  de 'nome desconhecido'); diagnóstico rico continua na rota CMD (mesma prova, mesma ausência).
- GUARD anti-regressão (teste novo `test_universal_expr`): percorre a tabela de comandos do session.c
  (accessor novo) e verifica para cada comando: presente no catálogo do parser E na tabela exportada de
  ops-de-expressão do adaptador; órfão ⇒ falha listando o nome. Orfandade JUSTIFICADA vive numa lista
  explícita `[BORDA-COMANDO]` no teste (dsolve/map/apply), vazia daqui pra frente só com registro.

## 3. [BORDA-COMANDO] (não-aninháveis por natureza, justificado)

- **dsolve**: argv[0] é o NOME-da-classe ('riccati', 'linear'...) transportado cru — não é expressão nem
  avaliável isoladamente; as flags/classes são dados estruturados da família ODE. Mantém-se como comando;
  o CORPO da EDO (lhs/dados) já é expressão aninhável hoje.
- **map/apply**: cabeçalhos são NOMES-de-função do catálogo (meta-combinadores), não valores; `list` já tem
  literal nativo `[..]` e a aplicação pontual `sin(x)` já é expressão. Avaliar como [BORDA] salvo decisão
  contrary do dono na fatia combinadores.

## 4. Registro de progresso (commit a commit)

| fase | família | estado |
|------|---------|--------|
| 0 | auditoria (este doc) | feito |
| 1 | CÁLCULO: diff/intg/lim/series + guard + pin ABSOLUTO | feito (commit b04f456, ui 92/92) |
| S | **SOLVAL (prioridade máxima do dono)**: solve forma-expressão + at() | feito (ver §5) |
| 2 | ALGEBRAICA: simplify/expand/factor/together/apart/cancel/texp/treduce/numv/substitute | feito (ver §6) |
| 3 | NUMÉRICA: roots/find_root/n_sum/n_product/n_integrate/optimize(+recognize?) + equivalência cmd≡expr top-5 | pendente |
| 4 | SOLVER: consolidar BORDA dsolve/map/apply no guard/docs | pendente |
| 5 | docs (grammar.md "tudo é expressão") + fechamento | feito (commit 241dafd) |

## 5. [SOLVAL] guardar a saída de um solve e aplicá-la a uma função — DECISÕES

Contrato literal do dono: `f(x)` + regras `{x1→val1, x2→val2}` ⇒ produzir `[f(x1), f(x2)]` —
um valor por solução. Adaptado à arquitetura real (sem nó novo na lib — território reservado à
missão machine-precision):

1. **solve() como FORMA-EXPRESSÃO** devolve lista canônica cujos elementos são equações
   `xi==valor` REPARSEÁVEIS — nó `EvEqual` da própria lib (prefância da casa atendida: par/equação,
   sem Rule novo; append-only no enum `sm_op`: só `SYM_OP_EVAL_AT`). Simplificação do valor segue a
   disciplina [SOLVE-SIMP]: camada de apresentação, nunca decide matemática.
2. **Bindings já aceitam qualquer RHS avaliado** (medido: try_assign valida+invoca EVAL sobre a RHS
   expandida; guarda o texto-fonte com expansão dinâmica no uso). Nada a estender na sessão:
   `sol = solve(...)` funciona porque solve virou avaliável como expressão — alvo do dono atingido.
3. **Composição via operador dedicado `at(expr, sol)`** (escolhido sobre map+lambda: lambda não existe
   na gramática e inventá-lo seria gramática nova; `at` usa a face pública `substitute(vector<Replacement>)`
   — a MESMA ponte gr-X03 que consome elos de SolutionSet). Semântica: por ELEMENTO da lista (um valor
   por solução — alternativas, exatamente o caso solve(eq,x)); substituição simultânea multi-unknown
   é borda registrada (sistemas seguem pela rota CMD). Equivalência Wolfram testada no corpus:
   `Map[f&, x/.Solve[eq,x]]` ≅ `at(f_expr, solve(eq,x))` (corpus 85/87 + GT .wl).
4. **Pins RED→GREEN** (test_universal_expr): pipeline completo + comando≡expressão (strcmp dos textos);
   bordas: solve sem solução provada ⇒ recusa nomeada `<solve_no_solutions>` (binding-fantasma
   impossível — medido no corpus 86); at exige lista de regras (`<at_sol_not_a_list>`).
5. **[BORDA] dsolve paramétrica (C1/C2)**: família genérica ≠ lista finita de soluções — aplicar f a
   uma família exigiria semântica de parâmetros símbolos fora do contrato atual; mantida como
   [BORDA-COMANDO] (o corpo da EDO continua expressão aninhável). Registrado sem bloqueio.
6. **Anti-bloqueio**: valores EXATOS apenas em at() — promotion para aproximado seria silêncio proibido;
   digitação por solução depende de n_evaluate(List) na lib (gap de coordenação registrado, NÃO
   implementado aqui — território src/numeric da missão paralela).

## 6. [FASE-ALGEBRAICA] DECISÕES registradas

1. Dez faces ganham forma-expressão via MESMAS funções dos CMDs (*_report quando existem — a recusa
   estruturada vira causa no qualifier). substitute entra como SUPERFÍCIE EXPRESSÃO-PRÓPRIA (não tem
   CMD histórico; o guard ganhou whitelist kExprOnly documentada — inventar CMD só para satisfazer a
   tabela seria açúcar vazio; a diretriz do dono cobra comando→expressão, não o inverso).
2. Rótulo fiel na rota EXPRESSÃO: carries_approximate recursivo (só apresentação) impede que
   `0+numv(2^(1/2))` seja exibido [exato]; approximação dentro de contêiner conta.
3. test_session tinha um pin que fixava a premissa ANTIGA ('RHS com sintaxe de comando é recusado');
   atualizado DE PROPOSITO para a nova lei (comando≡expressão): 'q = treduce(sin(x))' agora vincula;
   nome realmente fora do catálogo ('banana') continua recusado.

## 7. [FASE-NUMÉRICA] DECISÕES registradas

1. Ilha numérica ganha forma-expressão nas MESMAS faces dos CMDs; ausências tipadas seguem os canais
   da casa (failure_kind_name/numeric_status_name como qualifier).
2. roots: multiplicações viram REPETIÇÕES na lista (invariante 'soma == grau' visível); o sufixo
   texto 'mult:n' é apresentação da rota CMD. optimize: só o valor viaja (otimalidade por amostragem
   não se prova; minimo_em/escopo/avisos seguem nomeados no CMD).
3. [BORDA-RÓTULO]: BoundKind/grau-de-confiança não viaja dentro de Expression — testemunhas da ilha
   podem sair com valor exato sem rótulo [aproximado]; rótulo completo vive no CMD. Registrado, não
   bloqueante (corpus 90 documenta por caso).
4. Equivalência comando≡expressão (missão item 4): pin strcmp texto-a-texto para diff/intg/simplify/
   expand/lim em test_universal_expr (medido idêntico nos 5).
5. recognize_rational: EXTRAÇÃO honesta existe (try_numeric_payload + literais decimais da gramática),
   mas os defaults de tolerância/max_denominator são território da missão machine-precision ATIVA em
   src/numeric (machine_default_tolerance recém-introduzida). Fica registrado como gap de coordenação
   ([BORDA-COORDENACAO]): ligar quando o dono arbitrar os defaults; anti-bloqueio pela diretriz.

## 8. [CONSOLIDAÇÃO BORDAS] registro final

Guard test_universal_expr com kPending VAZIA: todo comando da tabela tem contraparte verificada —
nas duas tabelas (catálogo+expr-ops), ou classificado como sintaxe-nativa (eval/eq/list), ou
[BORDA-COMANDO] justificada (dsolve/map/apply). Comando novo sem classificação quebra o guard.
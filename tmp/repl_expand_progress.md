# repl-expand — progresso da missão (FINAL)

Missão: fechar faces pendentes do REPL (disciplina RED-first, um commit verde por item).
Branch v2. Push NÃO autorizado. Regra anti-bloqueio do dono aplicada (item complexo ⇒ [ADIADO]).

## Matriz item → estado FINAL

| # | Item | Estado | Commit / causa |
|---|------|--------|----------------|
| 1 | dsolve Cauchy-Euler (`x^2*D(y,x,2)+3*x*D(y,x,1)-y==0`) | **FECHADO** | `58f5b96` — detecção estrutural [DSOLVE/EULER] na borda (coef=a_k·x^k provada por derivação do quociente + substituição em x=2; normalizador não dobra potências de produto — lacuna do núcleo registrada). Saída `[exato] <cauchy-euler> C1 * x^(-1 - 2^(1/2)) + C2 * x^(-1 + 2^(1/2))`, condição positive(x), GT Wolfram idêntico. Recusa residual renomeada `<coefficient_unsupported_form>` (o nome antigo era falso). Corpus 62. src/solver NÃO tocado (nada para coordenar). |
| extra | BUG-2 (dono): solve/dsolve em dump canônico cru | **FECHADO** | `17e8f4e` — causas medidas: (i) chamada unária mul/add recusada por aridade no reader; (ii) átomo '='/'==(': relações implícitas e linhas `x=expr` não-reconhecidas → fallback verbatim; (iii) ALIASING dst==src em pretty_block de session.c (UB medido, ordem oscilante entre execuções — latente desde sempre, mascarado pelo verbatim). Fix presentation-only: PK_REL com span do separador da origem, cadeia de vírgulas no topo, dobra unária (identidade estrita), guard anti-alias nos dois lados + pin unitário. Corpus 39/40/41/43/63 atualizados com justificativa. Round-trip fdf8d19 respeitado (test_roundtrip_pretty verde). |
| 2 | find_root/roots/n_sum/n_product/n_integrate/optimize | **FECHADO** (6 commits) | roots `8a9d541` (corpus 70/71); find_root `baf8e05` (72/73); n_sum+n_product `91c7ae0` (74/75/76); n_integrate `4ce7989` (77/78); optimize `este commit` (79). Plumbing append-only SYM_OP_* antes do marcafim + CMD() na sessão; recusas nomeadas via FailureKind+failure_kind_name; rótulo [exato] só p/ Rigorous+erro zero; completude/método/escopo/avisos como condicoes nomeadas. |
| 3 | Riccati com hint 'particular' | **FECHADO** | `18d3825` — classe `riccati` no vocabulário dsolve (contrato riccati,q0,q1,q2,yp[,x]): y'=1+(y−x)² fecha `x + 1 * (-x + C1)^(-1)` = y=x+1/(C₁−x), dupla prova (hint auditado + resíduo da família), GT Wolfram idêntico. Sem yp → entrada inválida nomeada; hint errado → `<resource-limit>` honesto. Rota de EQUAÇÃO mantém `<nonlinear_dependent_term>` (não adivinha). Corpus 66/67/68. |
| 4 | numv(pi)/numv(e) | **ADIADO (dígitos) + FECHADO (semântica nomeada)** | Pins `9191a41`; nome `[NUMV/NOME]` em `672b023` após medição colada do dono. MEDIDO (tmp/probe_pi.cpp): lib representa π/e simbolicamente mas n_value devolve Unknown — dígitos exigiriam digitização de transcendentes NA LIB ([ADIADO], aproximação silenciosa proibida na borda). A face agora publica a recusa COM CAUSA TIPADA `<transcendent_not_digitized>` (fronteiras: 1/3 segue mudo/caso 33; 2·pi herda o nome; exp(1) continua ~2.718282). Corpus 69. |
| extra2 | [BUG-2/MUL-NEG] '-1 * i' → '-i' (medição do dono) | **FECHADO** | `43621a3` — dobra de sinal estendida a sumandos completos (gate req≤PP_ADD); fatores internos/expoentes verbatim (corpus 05 intacto); corpus 34 atualizado com justificativa (exp(-x), round-trip ✓). |
| 5 | intg com limite superior simbólico | **FECHADO** | `a89792d` — a borda JÁ expunha (op_integrate monta IteratedRange{x,lo,hi}; classe FTC-PARAM desde f0b2306): intg(u^2,u,0,x)→`[exato] <closed> 1/3 * x^3`; intg(sin(u),u,0,x)→`[exato] <closed> 1 - cos(x)`. Pins de verificação corpus 64/65 com GT Wolfram idênticos + INDEX documentando a divide conditionais (formal_substitution). Sem código novo. |

## Contagens finais de teste

- ctest raiz (biblioteca): 17/17 verde (src/ NÃO tocado nesta missão).
- ctest ui: 91/91 verde (61 originais + 30 pins novos: 62–79 + atualizações 39/40/41/43).

## Medições de apoio (tmp/)

- probe_ce.cpp — CauchyEuler direto na lib (failure=None verified=1).
- probe_euler.cpp — normalizador não dobra x^2*x^-2; derivação do quociente fecha a constância.
- probe_pi.cpp — n_value/pi/e ausência honesta (fundamenta o [ADIADO]).
- probe_riccati.cpp — Riccati com/sem/wrong hint (None / NotSupported / ResourceLimit).
- probe_numeric_ui.cpp — sondas n_roots/find_root_bracketed/n_sum/n_product/n_integrate/n_minimize.
- probe_sums.cpp — verify_convergence=true recusa sin(k) (<not-supported> + aviso dado).
- probe_pretty*.c / probe_rel*.c — diagnóstico BUG-2 (aridade, '=', aliasing dst==src).

## Coordenação

'complex-feasibility' lê a lib (lib só-leve para ele); esta missão também leu a lib sem
escrever em src/ — zero conflito de território: todos os diffs ficaram em ui/, tests/repl_corpus,
INDEX.md e docs. Nada pendente de resposta de outro agente.
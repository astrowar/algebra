# REPL Gap Audit — superfície viva × capacidade-lib × propostas de design

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: snapshot de 19/dez (39 gaps); vários já fechados (`matmul`, `grad/jac/hess`, `ProofOrigin`) — estado vivo em §L.

**Missão (dono):** "Terminado, revise o REPL e identifique o que falta ser implementado."
**Branch:** v2 · HEAD audited `fa2dff8` (v0.5.0 pós-lote-design) · **APENAS DOCUMENTOS + probes.**
**Probes de medição:** `evidence/repl_audit_read/` (scripts `.txt`, saídas `_out.txt`, probe C++ `probe_red.cpp/.exe`).
**Verificação viva:** guard `test_universal_expr.exe` RODADO nesta HEAD → **131 verificações, 0 falhas**
(paridade comando↔expressão GREEN; exceções de borda-comando com justificativa registrada).

Metodologia anti-presunção (mesma disciplina dos docs-design): todo item abaixo carrega a medição
que o sustenta (`--script` via `ui/build-adapter/smu_adapter.exe`, ou probe C++ linkado em
`build/libsymmath.a`). Nada é presumido sem sair na tela.

---

## Índice

- [§1 Matriz mestra da superfície atual](#1-matriz-mestra-da-superfície-atual)
- [§2 Lista (a) — capacidade-lib SEM face REPL](#2-lista-a--capacidade-lib-sem-face-repl-medido)
- [§3 Lista (b) — capability REPL PARCIAL](#3-lista-b--capability-repl-parcial-opcoes-tolerancias-classes-nao-expostas)
- [§4 Lista (c) — propostas dos docs-design NÃO implementadas](#4-lista-c--propostas-dos-docs-design-ainda-nao-implementadas)
- [§5 Tabela gap→custo→sintaxe REPL (roadmap)](#5-tabela-gap-custo-sintaxe-repl-uma-linha-para-cada)
- [§6 Seções especiais](#6-seções-especiais)
  - 6.1 Determinismo/idempotência da sessão (:hist/:vars/bindings — medido)
  - 6.2 Cobertura de erros (corpus 143–149 pinado + lacunas remanescentes)
  - 6.3 Paridade de comunicação (amostra sistemática de 24 malformadas)
  - 6.4 Defeitos RED-first do irmão calc — verificados independentemente
- [§7 Top-10 gaps por valor](#7-top-10-gaps-por-valor)
- [§8 Artefatos de medição](#8-artefatos-de-mediacao)

---

<a id="1-matriz-mestra-da-superfície-atual"></a>
## §1 Matriz mestra da superfície atual

Três superfícies medidas em código-fonte nesta HEAD:

1. **CMDs** (`ui/src/session.c`, tabela `commands[]`): **28 comandos** + 11 comandos de sessão
   (`help version format width height clear quit exit vars hist banner`, aceita nas formas `:` e nua).
2. **Catálogo do parser** (`ui/src/parser.c`, `catalog_fns[]`): **52 funções + 3 constantes**
   (`pi e i`) — o banner `:help` confirma "52 funcs, 3 consts". O catálogo fecha nomes; fora dele,
   erro `[nome-desconhecido]` posicional coluna-N (medido em todas as sondas).
3. **Expr-ops do adaptador** (`ui/adapter/symmath_adapter.cpp`, `kExprOps[]`): **31 ops-de-expressão**
   avaliáveis dentro de qualquer expressão (diretriz do dono "tudo é expressão"), cobradas pelo
   guard `test_universal_expr` (guard verde medido).

### Matriz comando ↔ forma-expressão ↔ face da lib

| CMD (session.c) | aridade | expr-op (kExprOps) | forma da lib (include/) | estado |
|---|---|---|---|---|
| eval | 1..1 | nativo (linha avulsa = eval) | core/expression | OK |
| diff | 2..3 | ✓ | calculus/differentiate | OK |
| intg | 2..5 | ✓ | calculus/integrate (`integrate_definite`) | OK univariado; ranges-lista ausente (§3 b3) |
| lim | 3..3 | ✓ | calculus/limit (`limit`, Direction na lib) | parcial — direção não exposta (§3 b2) |
| series | 4..4 | ✓ | calculus/series (`series`) | OK; taylor/series_sum ausentes (§2) |
| simplify/expand/factor/together/apart/cancel | 1..2 | ✓ | algebra/{simplify,expand,factor,rational} | OK |
| texp/treduce | 1..1 | ✓ | algebra/trigonometric | OK |
| numv | 1..1 | ✓ | numeric/transcendent (`numv_eval(root,digits)`) | parcial — dígitos não expostos (§3 b1) |
| eq | 2..2 | `==` nativo | core/equivalence | OK (`eq(pi,e)`→`<decidido> falso` medido) |
| solve | 2..4 | ✓ | solver/solve | linear OK; sistema não-linear recusa CRUA (§3 b7) |
| dsolve | 2..6 | BORDA-COMANDO (classe crua) | solver/ode_exact+ode_families | OK classes; logistic nomeado-recusado (corpus 141) |
| list/map/apply | ≤16 | literal `[..]` / BORDA-COMANDO | core factory | OK |
| roots/find_root/n_sum/n_product/n_integrate/optimize | variável | ✓ | numeric/* | OK; opções não expostas (§3) |
| at | 2..2 | ✓ (eval_at_core) | algebra/structural substitute | OK |
| plot | 2..2 | BORDA-COMANDO (janela `a..b`) | ui/ orquestra SYM_OP_SAMPLE | OK ASCII (E5) |

Só-expressão (sem CMD histórico, whitelist do guard): `substitute`; geometria `cross/norm_sq/norm/
angle_cos/project_onto`; vereditos `parity/classify_continuity_at`; `analyze_rational/recurrence`
(estes dois também são chamáveis como comando de topo pelo dispatch genérico). Exceções de
BORDA-COMANDO com justificativa no próprio test: `eval, eq, list, dsolve, map, apply, plot`.

**Paridade comando↔expr-op: GREEN** (guard medido; órfãos=0, fantasmas=0, pendências=0).

---

<a id="2-lista-a--capacidade-lib-sem-face-repl-medido"></a>
## §2 Lista (a) — capacidade-lib SEM face REPL (MEDIDO)

Cada linha: operação pública existe em `include/` (linkável — `grep SYMMATH_API`), mas **não há
forma-expressão nem comando**; a sonda prova a ausência na porta (erro `[nome-desconhecido]` ou
recusa). Nomes tentados: `evidence/repl_audit_read/probe_capabilidades.txt`, `probe_cap2.txt`,
`probe_cap4.txt`, `probe_cap5.txt`.

| # | Capacidade na lib | Header | Evidência da ausência (medido) |
|---|---|---|---|
| a1 | `determinant` / `inverse` matricial | linalg/matrix.hpp | `det([[1,2],[3,4]])` → `[nome-desconhecido]` (probe_cap2) |
| a2 | `dot` produto interno | linalg/matrix.hpp | `dot([1,2],[3,4])` → `[nome-desconhecido]` |
| a3 | `matmul`/`matvec` | linalg/matrix.hpp | `matmul(...)` → `[nome-desconhecido]`; listas-aninhadas já PARSEAM (`[[1,2],[3,4]]`→`list(list(1,2),list(3,4))`) — falta só a costura |
| a4 | `transpose`/`row_reduce`/`lu_factor`/`lu_solve` | linalg/matrix.hpp, solver | probes_cap4: todos `[nome-desconhecido]` |
| a5 | `eigensystem`/`characteristic_polynomial` | linalg/eigen.hpp | `eigenvalues(...)`, `eigensystem(...)`, `charpoly(...)` → `[nome-desconhecido]` |
| a6 | `linear_programming` | linalg/linear_programming.hpp | nome desconhecido (probe_cap4) |
| a7 | EDO numérica: `n_ode_solve`/`interpolate`/`bvp_shooting`/`stiffness_diagnosis`/`locate_ode_events` | numeric/ode.hpp + ode_advanced.hpp | nenhuma face; `dsolve` cobre só classes fechadas; sintaxe `y'=y` → `erro[sintaxe] unexpected character` |
| a8 | Desigualdades: resolver/classificar relações (`x^2-4>0`) | inequalities/{analysis,inequality,transformations}.hpp | `solve(x^2-4>0,x)` → **recusa CRUA sem literal**; o adaptador inclui transformations apenas para auto-redução afim (`2*k+1>0`→`k>-1/2`); família sem face |
| a9 | Extensões de série: `taylor`/`compose_series`/`integrate_series`/`truncate_to_order`/`big_o`/`series_coefficient` | calculus/series.hpp | `taylor(exp(x),x,3)` → `[nome-desconhecido]`; só `series` tem face |
| a10 | `series_sum` (fatia geométrica DEC-32, card SER-RAD declarado pendente em series.hpp:96) | calculus/series.hpp | `series_sum(k/2^k,k,k)` → `[nome-desconhecido]` |
| a11 | Faces de complexos: `complex_abs`/`complex_conjugate`/`complex_expand` | algebra/complex.hpp | probes_cap4 → `[nome-desconhecido]`; constante `i` parseia e `numv(i)` sai `[exato] <trajetoria_exata_qi>` |
| a12 | Relatórios ricos: `apart_report`, `apply_term_report`, `factor_report`(com laço SHC-195) | algebra/rational.hpp, engine/composition.hpp, algebra/factor.hpp | `apart_report(...)` → `[nome-desconhecido]`; `factor(x^5-x-1)` espelha a entrada SEM certificado (fato M8 do doc irmão) |

Nota de escopo: engine/rules/patterns/traversal, core/gaussian_value, machine_precision etc. foram
excluídos deliberadamente — são MAQUINÁRIA interna, não features de usuário (não seria açúcar vazio
promover cada uma a face).

**Contagem lista (a): 12 entradas.**

---

<a id="3-lista-b--capability-repl-parcial-opcoes-tolerancias-classes-nao-expostas"></a>
## §3 Lista (b) — capability REPL PARCIAL (opções/tolerâncias/classes não expostas)

| # | Comando/face | O que existe | O que falta (medido) |
|---|---|---|---|
| b1 | `numv` | digitização π/e com método+precisão+erro_acotado rotulados (medido: `numv(e)`→`~2.718282 … precisao:solicitada=16;efetiva=15`) | opção de dígitos: `numv(pi,50)` → `erro[aridade]`; a lib aceita `numv_eval(root, requested_digits,…)` |
| b2 | `lim` | limite bilateral exato + condições | Direção lateral: `lim(1/x,x,0,-1)` → `erro[aridade]`; a lib tem `Direction{}`+`direction_kind_name()` (limit.hpp) sem face REPL |
| b3 | `intg` | limites simbólicos univariados FTC-PARAM (`intg(u^2,u,0,x)==9` fecha x=3 — pin do guard) | integrais iteradas: `intg(x*y,[x,0,1],[y,0,x])` → **recusa CRUA** `entrada invalida para esta operacao` (sem literal!); motor `integrate_iterated` pronto (probe_red: ordem válida fecha `1/8`) |
| b4 | `n_integrate` | quadratura 1-D (`n_integrate(x,y,0,1)` funciona; trust=converged) | multi-range: porta do adaptador fixa UM range (symmath_adapter.cpp:770–772 e :3725); lib aceita `vector<IteratedRange>` |
| b5 | `optimize` | mínimo local + rótulos `<converged>`/escopo/aviso (medido em cap2) | tolerâncias/opções (`NMinimizeOptions`) não expostas; argc fixo 2 |
| b6 | `roots`/`find_root` | polinômios exatos/bisseção racional c/ completude rotulada | transcênicas recusam quase-anonymous: `find_root(cos(x)-x,x,0,2)` → `<not-supported>` (literal genérico, causa não nomeada por caso); sem opção de tolerância |
| b7 | `solve` | lineares + um-polinomial + sistemas lineares (`solve([x+y==3,x-y==1],[x,y])`→`x=2,y=1` medido) | sistemas não-lineares: `solve([x*y==1,x+y==3],[x,y])` → **recusa CRUA sem literal** |
| b8 | `dsolve` | 5 classes fechadas + slot dep/var | logistic/não-elementares nomeado-recusados (`<...sem_face...>` corpus 141–142) — ausência HONESTA registrada; segunda onda ÉDO/NDSolve (casa com a7) |
| b9 | ergonomia `sqrt` | documentado "use x^(1/2)" (limits.md) | `sqrt(2)` → `[nome-desconhecido]`; alias definicional barato no padrão `[LN-ALIAS]`/`coth/sech/csch` |

**Contagem lista (b): 9 entradas.**

---

<a id="4-lista-c--propostas-dos-docs-design-ainda-nao-implementadas"></a>
## §4 Lista (c) — propostas dos docs-design ainda não implementadas

TODAS confirmadas ausentes na porta por sonda `probe_capabilidades.txt` (cada nome devolve
`[nome-desconhecido]` com coluna; `taut(p||!p)` cai em `erro[sintaxe] unexpected character` —
conectivos lógicos não existem no léxico, fato M6 do doc irmão). Prioridade herdada dos próprios docs.

### De `api_propostas_calculo.md` (prioridade §5.1 do doc)

| # | Proposta | Sprint herdado | Custo herdado |
|---|---|---|---|
| c1 | N1 `gradient`/`jacobian`/`hessian` (vector_ops.hpp) | 1 | S |
| c2 | N2 `divergence`/`curl` (+scalar_curl_2d) | 1 | S |
| c3 | N8 `classify_quadratic_form` (Sylvester+assinatura) | 1 | S-M |
| c4 | N3 `finite_sum` + certificate telescópico | 2 | M |
| c5 | N4 SER-RAD `series_convergence` + raio (fecha card series.hpp:96) | 2–3 | M-L |
| c6 | N9a receita mudança-de-variáveis (docs+corpus; gaussiana=π) | 2 | S |
| c7 | N5 `least_squares` (SPIKE parser matriz antes) | 3 | S-M |
| c8 | N6 `gram_schmidt` (+QR derivado) | 3 | M |
| c9 | N7 `diagonalize` | 3 | S |
| c10 | N10 `classify_critical_point` (consome N1+N8) | 4 | S |
| c11 | N9b canal ChangeOfVariables certificado (\|det J\|) | 4 | M |
| c12 | E6-superfície: `intg` com ranges-lista (= b3 acima, registrado nos dois docs) | 4 | M |
| c13 | Fixes RED-first: defectos §6.4 + corpus residuais E1–E4 | imediato | S |

### De `api_propostas_abstrata.md` (prioridade §11 do doc)

| # | Proposta | Prioridade herdada | Custo herdado |
|---|---|---|---|
| c14 | A4 `ProofOrigin` spec completa + invariant ctest (disciplina/wiring) | top-1 | S |
| c15 | A3 toolkit modular `powmod/isprime/phi/invmod/crt` + golden RSA (F1 §9.7 Ex 9.31) | top-2 | S-M |
| c16 | A2 combinatório `binom/fact/multinomial` | top-3 | S |
| c17 | A6 `irred` certificado ModPrimesJoint×Eisenstein | top-4 | M |
| c18 | A5 `taut` (fragmento proposicional; exige tokens `&& \|\| !` append-after no léxico) | aposta opcional | M |

Fronteira §7 do doc irmão (Smith/ℤ-nℤ/Cayley/Sₙ-tipado): permanece FECHADA por recomendação do
próprio doc — decisão do dono, não contada como gap.

**Contagem lista (c): 18 entradas** (13 calc + 5 abstrata).

**Totais das três listas: (a)=12 · (b)=9 · (c)=18 → 39 gaps.**

---

<a id="5-tabela-gap-custo-sintaxe-repl-uma-linha-para-cada"></a>
## §5 Tabela gap→custo→sintaxe REPL (uma linha para cada)

Padrões herdados: separador `,` nível-zero; `y=function(x)` via bindings; tudo-é-expressão
(forma-expression obrigatória — guard cobra); refusals nomeados append-only; vetores = listas
literais `[a,b,c]`; matrizes = listas-aninhadas `[[..],[..]]` (já parseiam; convenção a confirmar
no RED, risco mapeado no doc calc §5.4).

| gap | custo | sintaxe REPL proposta (UNA linha) | observação |
|---|---|---|---|
| a1 det/inverse | M | `det([[1,2],[3,4]])` → `det([[2,1],[1,3]]) == -5` | SPIKE matriz primeiro (risco único declarado) |
| a2 dot | S | `dot([1,2],[3,4])` → `10` | costura pura |
| a3 matmul/matvec | M | `matmul([[1,0],[0,1]],[[1,2],[3,4]])` → `list(list(1,2),list(3,4))` | mesmo SPIKE |
| a4 transpose/row_reduce/LU | M | `transpose([[1,2],[3,4]])` → `list(list(1,3),list(2,4))` | valor menor; depois LU |
| a5 eigensystem/charpoly | M | `eigensystem([[2,1],[1,2]])` → `list(list(eigenvalues,..),list(eigenvectors,..))` | Eigenpair já publica alg×geom |
| a6 linear_programming | L | `linprog([-1,-1],[[1,1]],[5])` → laudo | dono decide alcance |
| a7 EDO numérica | L | `ndsolve(y'=y, y, 0, 5)` → trajetória rotulada | casa com c-EDO; goals já existem na lib |
| a8 desigualdades | S-M | `solve(x^2-4>0,x)` → `list(x<-2, x>2)` (ou laudo) | hoje RECUSA CRUA — fecha capability+paridade de comunicação |
| a9 taylor/series extensions | S | `taylor(exp(x),x,3)` ≡ `series(exp(x),x,0,3)` | alias/face barata sobre SeriesData |
| a10 series_sum | S-M | `series_sum(r^k, k, 0, n)` → forma fechada \|r\|<1 | fatia DEC-32 já decidida na lib |
| a11 faces complexas | S | `conj(3+4*i)` / `abs_c(3+4*i)` → `3-4*i` / `5` | nó Complex já circula |
| a12 relatórios (apart_report/irred-ish) | S-M | `apart((x^2+1)/(x^2-x-2),x, report)` ou laudo dedicado | publica origem tipada (A4) |
| b1 numv dígitos | S | `numv(pi,50)` → `~3.14159…50 dígitos, metodo:, erro_acotado:` | argc 1..2 no CMD; lib pronta |
| b2 lim direcional | S | `lim(1/x,x,0+)` → `+infinity` (ou `lim(1/x,x,0,dir=-1)`) | gramática de sufixo `+/-` a decidir no RED |
| b3 intg ranges-lista | M | `intg(x*y,[x,0,1],[y,0,x])` → `1/8` (motor pronto, medido) | recusa CRUA atual vira face + literal |
| b4 n_integrate n-D | S | `n_integrate(f(x,y),[x,0,1],[y,0,x])` | abrir a porta multicoleção (adaptador:770) |
| b5 optimize opções | S | `optimize(x^2-4*x,x,tol=1e-6)` → laudo | options da lib prontos |
| b6 find_root transcendente+tol | M | `find_root(cos(x)-x,x,0,2,tol=1e-9)` | exige causa nomeada própria (hoje `<not-supported>` genérico) |
| b7 solve sistema não-linear | L | `solve([x*y==1,x+y==3],[x,y])` → lista ou recusa nomeada | Gröbner/triangulação = máquina nova; no mínimo trocar recusa crua por literal |
| b8 dsolve logistica | M | `dsolve(P-Q*y^2-y'+a*y,y)` classe bernoulli já existe; logistica via substituição registrada | segunda onda ÉDO |
| b9 sqrt alias | S | `sqrt(2)` ≡ `2^(1/2)` | padrão `[LN-ALIAS]` duplicável |
| c1 grad/jac/hess | S | `grad(x^2*y+sin(x*y),[x,y])` | doc calc N1 spec completa |
| c2 div/curl | S | `curl([-w*y,w*x,0],[x,y,z])` → `list(0,0,2*w)` | doc calc N2 |
| c3 quad form | S-M | `classify_quadratic_form([[5,2],[2,2]])` → `positive_definite signature(2,0)` | doc calc N8 |
| c4 finite_sum | M | `finite_sum(k^2,k,1,n)` → `1/6*n*(1+n)*(1+2*n)` | GTs WL prontos |
| c5 SER-RAD | M-L | `series_convergence(1/k^2,k,k)` → veredito+raio | fecha card da casa |
| c6 N9a receita | S | docs+corpus: `intg(f(r*cos(t),r*sin(t))*r,[r,0,a],[t,0,2*pi])` manual-certificado | sem comando novo (recomendação do doc) |
| c7 least_squares | S-M | `least_squares([[1,1,0],[0,1,1]],[1,0,0])` → família particular+null | SPIKE matriz |
| c8 gram_schmidt | M | `gram_schmidt([[3,4],[1,0]])` → Q+R+verified | radicals sobrevivem (pin anti-decimal) |
| c9 diagonalize | S | `diagonalize([[2,1,1],[1,2,1],[1,1,2]])` → P,D+diagonalizable:true | eigen-pronto |
| c10 critical point | S | `classify_critical_point(x*y,[0,0],[x,y])` → `saddle` | consome c1+c3 |
| c11 CoV certificado | M | `intg_with_change(integrand, phi:[x=r*cos(t),y=r*sin(t)], J=r)` | após c1 |
| c12 = b3 | M | (mesma linha) | registrado duas vezes de propósito |
| c13 defects+corpus | S | (ver §6.4) | RED-first imediatos |
| c14 ProofOrigin wiring | S | (sem gramática nova; selo existente ganha sufixo quando consumidor pedir) | decisão do doc: nada de sintaxe nova nesta rodada |
| c15 toolkit modular | S-M | `powmod(7,100,10)` · `isprime(561)` · `phi(15)` · `invmod(17,3120)` · `crt([2,3],[3,5])` | golden RSA 6 elos |
| c16 combinatório | S | `binom(11,4)` · `fact(11)` · `multinomial([1,4,4,2])` | bordas k>n=0 são VALOR |
| c17 irred | M | `irred(x^5-x-1)` → provado mod-primes-joint {2:[2,3], 23:[1,4]} | Ex 6.10 golden |
| c18 taut | M | `taut(p \|\| !p)` → tautologia + orçamento visível | exige léxico append-after (M6) |

---

<a id="6-seções-especiais"></a>
## §6 Seções especiais

<a id="61-determinismo-idempotencia-da-sessao-histvarsbindings--medido"></a>
### 6.1 Determinismo / idempotência da sessão (medido)

Protocolo: `probe_sessao.txt` rodado DUAS vezes em processos distintos; `diff` das saídas →
**IDÊNTICAS (idempotente)** — sem timestamp/rev/addr vazando no fluxo normal. Medições:

- **bindings**: `a = 2` vincula; `b = a + 1` imprime `[exato] 2 + 1` — o binding guarda a EXPRESSÃO
  estrutural (lazy-form), resolvendo na referência posterior (`q2 = q1` → `[exato] 1` resolvido).
  Determinístico e honesto; nota de UX: o REPL NÃO dobra constantes sozinhas (`1+1` → `[exato] 1 + 1`;
  quem funde é `simplify` — política de apresentação consistente, não defeito).
- **`_`**: recusa ANTES da primeira avaliação com mensagem dedicada
  (`'_ has no value yet (nothing evaluated in this session)`) — ausência nomeada, jamais nil mudo;
  após avaliar, retorna o último resultado; **`clear` também reseta `_`** (medido: `_` pós-clear volta
  à recusa honrosa) — escopo do reset bem definido.
- **`:vars`**: lista bindings na ordem de inserção, forma estrutural crua. **`:hist`**: ring buffer
  com limite (corpus 146/147 pinam overflow+clear). `clear` esvazia ambas (medido).
- **Limites declarados mantidos**: `:=` e `f(x)=...` permanecem fora (`erro[sintaxe]` / guidance
  `'NAME = function(v)'` — mensagem orientativa DE BOA qualidade, medida em probe_malformadas #17).

Veredicto: superfície de estado DA SESSÃO é determinística e idempotente; nenhuma correção necessária.
Única sugestão de roadmap (S): dobrar constantes em bindings OU documentar o lazy-form no `:help`
(decisão cosmética do dono).

<a id="62-cobertura-de-erros-corpus-143149-pinado--lacunas-remanescentes"></a>
### 6.2 Cobertura de erros (corpus 143–149 + lacunas)

Categorias JÁ PINADAS no corpus (medidas nos arquivos): 143 continuação-devora (delimitadores
abertos), 144 tokens órfãos, 145 linha acima do tamanho, 146 limite de bindings, 147 hist-ring+clear,
148 unicode descartado, 149 quit forma-colon. Todas com `.expect.txt` — cobertura madura.

**Lacunas remanescentes encontradas nesta amostragem (candidatas a corpus/RED):**

1. **Recusas adapter-level sem literal canônico** (viola a própria política `politica_strings.md`):
   `diff(x,x,x)` → `recusado: entrada invalida para esta operacao` SEM `<>`;
   `dsolve(y+y,y,z,w)` → idem cru; `solve([x*y==1,...],[x,y])` → idem cru;
   `intg(x*y,[x,0,1],[y,0,x])` → idem cru; `solve(x^2-4>0,x)` → `operacao nao suportada pelo motor`
   sem literal. Cada caso merece literal append-only (`order_arg_not_integer`, `dsolve_arg_count`,
   `solve_nonlinear_system_out_of_slice`, `intg_ranges_not_supported_yet`, `relation_not_an_equation`).
2. **Literal genérico demais**: `<not-supported>`/`<invalid-argument>`/`<unknown>` chegam sem
   distinguir causa por caso (`find_root(cos(x)-x,...)`; `lim(exp(-x^2),x,infinity)` → `<unknown>`).
3. **Equivalência de RELAÇÕES**: `eq(x^2-4>0, x>2)` → `[exato] <decidido> falso` — decidir em RED
   se isso é veredicto correto ou publicação-falsa de equivalence para pares relacionais
   (se falso-provado indevido, é DEFECT de som; senão, pin de comportamento). Registrado, não corrigido
   (zero edição de código autorizada aqui).

<a id="63-paridade-de-comunicacao-recusas-named-vs-cru"></a>
### 6.3 Paridade de comunicação — amostra sistemática (24 entradas malformadas)

Script `probe_malformadas.txt` (+sondas complementares). Classificação de cada saída:

| classe | count | exemplos medidos |
|---|---|---|
| Erro posicional com categoria+coluna (`erro[sintaxe\|aridade\|delimitador] coluna N`) | 17/24 (~71%) | `sin()`, `*x`, `x^^2`, `((1+2` (com coluna de abertura!), `[1,2` |
| Recusa SEMÂNTICA com literal canônico snake_case | 1/24 | `numv(xy)` → `<symbol_not_bound>` |
| Resposta matemática correta onde haveria erro | 2/24 | `solve(5==3,x)` → `<complete> sem solucoes (conjunto vazio provado)`; `plot` janela inválida dá mensagem específica `expected a..b with a < b` |
| Guidance acionável | 1/24 | `foo(x)` → `'foo' has no value yet… declare it first with 'NAME = function(v)'` |
| **Recusa CRUA (sem literal)** | 2/24 neste script (+3 nas sondas de capacidade: total ~5 no conjunto todo) | `diff(x,x,x)`, `dsolve(y+y,y,z,w)` |

**Nota sobre a qualidade média das recusas nomeadas** (pedido do dono): QUANDO nomeadas, são de alta
qualidade — literal canônico ASCII snake_case estável, canal qualifier sempre preenchido (guard
`pin_named_refusal_channel` garante "nunca silêncio"), e os laudos levam evidência (método, precisão,
completude: `<converged> … metodo:bissecao_racional`, `completude:completa`, `condicoes:`). Os erros
posicionais trazem categoria+coluna+abertura-delimitador. O ponto fraco NÃO é a qualidade, é a
CONSTÂNCIA: ~8% das entradas malformadas (e os casos cru-me-duramente das sondas de capacidade)
despigamam em `entrada invalida para esta operacao` sem o `<literal>` — exatamente na porta do
adaptador, antes das validações nomeadas mais internas. Correção barata (S): dar literais a esses
5 pontos de recusa crua e pinar cada um no corpus.

<a id="64-defeitos-red-first-do-irmao-calc--verificados-independentemente"></a>
### 6.4 Defeitos RED-first candidatos — verificação independente (AMBOS CONFIRMADOS)

Probe C++ próprio (`evidence/repl_audit_read/probe_red.cpp`, linkado em `build/libsymmath.a` desta HEAD):

1. **`n_integrate` com borda `pi` RECUSA.** Confirmado em DUAS camadas:
   - REPL: `n_integrate(sin(x),x,0,pi)` → `recusado: operacao nao suportada pelo motor <not-supported>`;
   - LIB (isolando adapter vs motor): `n_integrate(x,x,0,pi)` → status `not-converged`, trust=0,
     enquanto `n_integrate(x,x,0,3)` → `converged` trust=1. **O defeito é da porta numérica da lib,
     não do adapter**: a constante `pi` não é digitalizada na borda embora `numv(pi)` funcione desde
     `[NUMV-DISTRIB]` (transcendental_digits pronto). Fix candidato S: pasar bordas por
     `transcendental_digits` antes da quadratura + pin RED.
2. **`integrate_iterated` com dependência invertida publica valor ConditionalUnchecked SEM recusa
   nomeada.** Confirmado: `({y∈[0,x]},{x∈[0,1]})` → `resolved=1, unverified=1 (status ConditionalUnchecked),
   refusal=None, value=1/4·x²`; controle de ordem válida → `1/8` status Closed. Comportamento
   honesto-registrável, porém sem DIAGNÓSTICO: `refusal=0` means o usuário não distingue
   "ordem impossível" de "pendência genérica". Fix candidato S: causa tipada
   `iterated_range_dependency_invalid` (append-only) + pin RED exigindo diagnóstico nomeado.

---

<a id="7-top-10-gaps-por-valor"></a>
## §7 Top-10 gaps por valor (ordenado por valor ÷ custo)

1. **Fix defecto #1 — `n_integrate` borda pi** (S) — confiança imediata; RED já descrito em §6.4;
   a digitalização (transcendent_digits) já existe e é usada por `numv`.
2. **Fix defecto #2 — diagnóstico nomeado p/ integrate_iterated-dependência-inválida** (S) —
   honestidade tipada; espelho do padrão FormalSubstitutionUnverified da FTC-PARAM.
3. **`intg` com ranges-lista (E6-superfície / b3)** (M) — o MOTOR está pronto e medido (`1/8`);
   abre integrais múltiplas no REPL e remove uma recusa CRUA; era sprint-4 do doc calc.
4. **N1 `grad/jacobian/hessian`** (S) — maior alavanca da lista de proposals (doc calc sprint-1);
   costura sobre differentiate/mixed_partial_of; pins Ex 4.2/6.1/6.7 prontos.
5. **N2 `divergence/curl`** (S) — fecha o par com N1 no mesmo header; GTs WL medidos.
6. **Face de desigualdades (a8)** (S-M) — dupla economia: capability real da lib + elimina a pior
   recusa crua medida (`solve(expr>0)`); precedentes de auto-redução afim já vivem no adapter.
7. **Núcleo matricial `det/dot/matmul/inverse`** (M, SPIKE matriz antes) — destrava a onda linalg
   inteira (c7–c9 dependem); listas-aninhadas JÁ parseiam (medido).
8. **A3 toolkit modular + golden RSA** (S-M) — cinco nomes, GTs WL completos, pitfalls do cap 9
   viram testes; prioridade top-2 do doc irmão.
9. **A2 combinatório `binom/fact/multinomial`** (S) — zero dependências novas; concordância
   multi-canal MISSISSIPPI dá acceptance criteria raros.
10. **Opções baratas: `numv(pi,50)` + `lim` direcional `0+/0-`** (S cada) — dois cards quase pagos
    (lib pronta; falta argc/gramática) com valor didático imediato.

Fora do top-10 mas dignes de fila: N8 classify_quadratic_form (alimenta N10), series_sum/SER-RAD
(card declarado pela própria casa), alias `sqrt`, literais nas 5 recusas cruas (§6.3).

---

<a id="8-artefatos-de-mediacao"></a>
## §8 Artefatos de mediação

Tudo em `evidence/repl_audit_read/`: `probe_capabilidades(.txt/_out.txt)` (nomes das propostas c1–c18 na
porta), `probe_cap2/cap3/cap4/cap5` (superfície viva + ausências), `probe_sessao(_out/out2)`
(determinismo/idempotência), `probe_malformadas(_out)` (amostra de comunicação), `probe_red.cpp/.exe`
(defeitos RED-first em camada lib), `api_symbols.txt`/`api_flat.tsv` (inventário SYMMATH_API por
header, ~745 símbolos deduplicados — base da triagem lista-(a)). Guard: `ui/build-adapter/test_universal_expr.exe`
(verde, 131/0). Nenhum arquivo fora de `docs/design/` e `evidence/repl_audit_read/` foi alterado; nenhum
push executado.

*Gerado pela missão final da cadeia de design; consumo previsto: fila de priorização do dono.*
# Propostas de API — Cálculo multivariado, séries e álgebra linear (recorte: análise/escola/linalg)

**Missão:** a partir dos EPUBs de `docs/livros/`, DETERMINAR novas APIs a implementar — SEM
implementar nada. Cada feature ganha: definição matemática com referência REAL do livro,
equivalência Mathematica **MEDIDA** (wolframscript 1.6.0), API SymMath seguindo as convenções da
casa, sintaxe REPL proposta, plano de testes unitário+corpus e viabilidade técnica.

**Recorte coberto:** N2-multivariable-calculus, N3-real-analysis, S17-functions-and-graphs,
S20-sequences-and-series, A1-linear-algebra, A2-advanced-linear-algebra.

**Coordenação:** o irmão de álgebra-abstrata/fundamentos escreve `docs/design/api_propostas_abstrata.md`
— este documento NÃO propõe grupos/anéis/recorrências (só cross-reference). Uma auditoria REPL
posterior usará este doc como insumo.

**Restrições respeitadas:** edição em src/include/tests/ui/docs-existentes; probes somente em
`evidence/design_calc_read/`; nada presumido — TODO comportamento citado abaixo foi MEDIDO nesta HEAD
(57088b0, v0.5.0).

---

## Índice

- [§0 Protocolo de medição (artefatos)](#0-protocolo-de-medição)
- [§1 Tabela mestra Mathematica ↔ SymMath ↔ REPL](#1-tabela-mestra)
- [§2 Features JÁ EXISTENTES — documentação de paridade (não repedir)](#2-paridade)
  - E1 `cross`/`norm_sq`/`norm`/`angle_cos`/`project_onto` (A1 cap 1/10 × `linalg/vector_geometry.hpp`)
  - E2 `parity` (+ ponte `parity_assumption`) (S17 cap 3 × `algebra/parity.hpp`)
  - E3 `classify_continuity_at` (N3 cap 5 / S17 cap 11 × `calculus/continuity.hpp`)
  - E4 `analyze_rational` (S17 cap 11 × `calculus/rational_shape.hpp`) — MISSÃO: documentar, não repedir
  - E5 face `plot` ASCII (S17 × ui/) — veredicto ASCII vs gráfico real
  - E6 integrais iteradas: `integrate_iterated`/`n_integrate` (N2 caps 10–11) — núcleo existe; 3 lacunas medidas
- [§3 NOVAS PROPOSTAS (formato completo de 6 itens cada)](#3-novas-propostas)
  - N1 `gradient` / `jacobian` / `hessian` (N2 caps 4, 6)
  - N2 `divergence` / `curl` (N2 caps 12, 15)
  - N3 `finite_sum` com certificate (S20 caps 3, 5, 6, 9)
  - N4 SER-RAD: `series_convergence` + raio (S20 caps 10–11, card declarado pendente em series.hpp:96)
  - N5 `least_squares` — equações normais com família honesta (A1 cap 11)
  - N6 `gram_schmidt` (+ decomposição QR simbólica) (A1 cap 10)
  - N7 `diagonalize` — relatório de diagonalizabilidade (A1 cap 8, A2 cap 5)
  - N8 `classify_quadratic_form` — Sylvester + assinatura (A1 cap 12, A2 cap 10)
  - N9 mudança de variáveis `|det J|` em integrais iteradas (N2 cap 11, Thm 11.8)
  - N10 `classify_critical_point` — teste da 2ª derivada simbólico (N2 cap 7; consumidor de N1+N8)
- [§4 [ADIADO] — registrado com motivo](#4-adiado)
- [§5 Ordem sugerida, dependências e riscos](#5-ordem-dependencias-riscos)

---

<a id="0-protocolo-de-medição"></a>
## §0 Protocolo de medição (tudo reproduzível)

Artefatos brutos em `evidence/design_calc_read/`:

| artefato | o que mede | comando |
|---|---|---|
| `probe_present.cpp` / `.exe` / `_out.txt` | estado ATUAL da lib: geometria de vetores, paridade, continuidade, analyze_rational, parciais mistas, `derive_vector`, `integrate_iterated`, `series_sum` | `g++ -std=c++23 -O2 -Iinclude evidence/design_calc_read/probe_present.cpp build/libsymmath.a -o ...exe && ./...exe` |
| `wl/w1_geometria.wl` … `w6_final.wl` (+`*_out.txt`) | GT Wolfram: Cross/Norm/Projection, Grad/Div/Curl, Jacobiana, somas fechadas `Sum[k^2,{k,1,n}]`, `SumConvergence`, LeastSquares, Orthogonalize, Eigenvalues/DiagonalizableMatrixQ/PositiveDefiniteMatrixQ, Cancel, limites laterais, Integrate iterada, gaussiana 2-D | `wolframscript -file wl/wN_*.wl` |
| `repl_probe.script`, `repl_probe2.script`, `repl_probe3.script` (+ outs) | superfície REPL ATUAL (`./ui/build-adapter/smu_adapter.exe --script <f>`): quais nomes já existem, formas recusadas, saída do `plot`, binding `a = 5`, declaração `nome = function(v)` |idem |

**Regra anti-presunção aplicada:** cada linha desta seção distingue três estados — *EXISTE-MEDIDO*
(saiu na tela do probe), *AUSENTE-MEDIDO* (recusa nomeada observada no REPL ou zero ocorrências
no grep de headers), *PARCIAL-MEDIDO* (mecânica existe, canal nomeado não). Pesos ROM são todos
`[MEDIR-DEPOIS]` — lição ROM-04: nenhum peso é afirmado sem medição pós-link (`docs/size_ledger.md`
§14–§17 exige registro de cada KiB).

Descobertas estruturais da verificação (surpresas registradas em §5.3):

1. **Metade do backlog "recente" JÁ está implementada e exposta no REPL**: `cross/norm/angle_cos/
   project_onto`, `parity`, `classify_continuity_at`, `analyze_rational`, `recurrence` estão na
   tabela `kExprOps` do adaptador (symmath_adapter.cpp:388–399) e funcionam como expressões
   aninháveis — guard `test_universal_expr` já os cobra. Este doc DOCUMENTA paridade em vez de
   re-propor.
2. **`Grad[f,{x,y}]` só avalia com variadas nuas**; a forma de sistema de coordenadas `{{x,y}}`
   devolve a entrada intacta (medido em w2/w2b_out.txt). Paridade WL definida com a forma certa.
3. **`QRFactor` NÃO evalua** nem em matrizes racionais nem float nesta instalação wolframscript
   (w4/w5b/w6 outs) ⇒ `gram_schmidt` fica SEM paridade WL direta (justificado 'no-wl' em N6);
   o análogo WL mensurável é `Orthogonalize`.
4. **`n_integrate(sin(x),x,0,pi)` RECUSA** `<not-supported>` no REPL (repl_probe2_out.txt) —
   defecto medido da fatia atual, registrado em E6 como candidato a RED-first, mesmo fora do escopo
   de propostas novas.

---

<a id="1-tabela-mestra"></a>
## §1 Tabela mestra Mathematica ↔ SymMath ↔ REPL

| Matemática | Mathematica (MEDIDO) | SymMath hoje (MEDIDO) | REPL hoje (MEDIDO) | Status |
|---|---|---|---|---|
| produto vetorial u×v | `Cross[{2,0,0},{1,3/2,0}]={0,0,3}` | `cross()` exato (vector_geometry.hpp) | `cross([2,0,0],[1,3/2,0])` → `list(0,0,3)` | **E1 EXISTE** |
| norma ‖v‖ | `Norm[{3,4}]=5`, `Norm[{1,1}]=Sqrt[2]` | `norm()`: 5 exato / `pow(2,1/2)` fechado | `norm([3,4])+1` → `5 + 1` | **E1 EXISTE** |
| ângulo cos θ | `(a.b)/(‖a‖‖b‖)` → 3/5; `ArcCos` numérico | `angle_cos()` forma fechada exata | `angle_cos(...)` na kExprOps | **E1 EXISTE** |
| projeção ortogonal | `Projection[{1,3},{2,1}]={2,1}` | `project_onto()` + ZeroTest (`project_onto_zero_axis`) | funciona; recusa medida p/ eixo zero | **E1 EXISTE** |
| paridade f(±x) | `Simplify[f/.x->-x]==f[x]` (verdadeira p/ x²) | `parity()` provado Even/Odd; Unknown nomeado | `parity(x^2,x)` → `[exato] even` | **E2 EXISTE** |
| continuidade em ponto | sem classificador nativo (**no-wl**) | `classify_continuity_at()`: infinite/continuous/undetermined medidos | funciona | **E3 EXISTE** |
| buraco × assíntota | `Cancel[(x²−1)/(x²−x−2)]=(x−1)/(x−2)` | `analyze_rational()`: buraco (−1,2/3)+polo 2 ±∞ | `analyze_rational(e,x)` → list rotulada | **E4 EXISTE** |
| gráfico de função | `Plot[]` (gráfico real) | — (lib não plot-a) | `plot(x^2,-4..4)` ASCII funcional c/ rodapé honesto | **E5 EXISTE (ASCII)** |
| integral iterada | `Integrate[x y,{x,0,1},{y,0,x}]=1/8` | `integrate_iterated()` Closed=1/8 medido | **sem superficie** (recusa medida) | **E6 PARCIAL** |
| gradiente ∇f | `Grad[f,{x,y}]` ✓ | só manual via `differentiate` por componente | `gradient(...)` → nome-desconhecido | **N1 PROPÕE** |
| jacobiana | `D[{f1,f2},{{x,y}}]` = matriz ✓ | peças (`derive_vector`+Matrix), sem costura | ausente | **N1 PROPÕE** |
| hessiana | sem built-in; idioma `Table[D[h,x_i,y_j]]` (medido) | peças (`mixed_partial_of`), sem montador | ausente | **N1 PROPÕE** |
| div/curl | `Div[{x,y,z},{x,y,z}]=3`; `Curl[{-wy,wx,0},{x,y,z}]={0,0,2w}` ✓ | `derive_vector` dá componentes; sem operadores | ausente | **N2 PROPÕE** |
| Σ_{k≤n} k² | `Sum[k^2,{k,1,n}]=n(n+1)(2n+1)/6` ✓ (Gauss 5050 ✓) | só `n_sum` numérico | `finite_sum(...)` → desconhecido | **N3 PROPÕE** |
| convergência de série | `SumConvergence[1/k,k]=False`; `[1/k^2]=True` ✓; RAIO: sem funçao própria (**no-wl**, via razão: `Limit`) | `series_sum` fatia geométrica DEC-32; SER-RAD declarado pendente (series.hpp:96) | ausente | **N4 PROPÕE** |
| mínimos quadrados | `LeastSquares[M,b]={2/3,-1/3}` ✓ (pin Ex 11.10) | peças matmul+solve; sem AᵀA | ausente | **N5 PROPÕE** |
| Gram-Schmidt | `Orthogonalize` ✓; `QRFactor` **não evalua** (no-wl p/ QR) | zero ocorrências (grep medido) | ausente | **N6 PROPÕE** |
| diagonalização | `DiagonalizableMatrixQ[shear]=False` ✓; Eigensystem ✓ | `eigensystem`+`Eigenpair` (alg×geom já separados) | ausente | **N7 PROPÕE** |
| forma quadrática (definição/assinatura) | `PositiveDefiniteMatrixQ[K]=True` ✓; `Sign@Eigenvalues` dá assinatura | det/menores/exatos existem; sem critério nomeado | ausente | **N8 PROPÕE** |
| mudança de variável \|det J\| | sem canal direto em `Integrate` (**no-wl**; ver §N9) | substituição vive no solver; integração sem Φ | ausente | **N9 PROPÕE** |
| teste da 2ª derivada | sem built-in direto (via Eigenvalues de H) | consumidor natural de N1+N8 | ausente | **N10 PROPÕE** |

Legenda REPL "ausente": erro `erro[nome-desconhecido] coluna 1: unknown function name…` medido em
`repl_probe.script` para `gradient/hessian/divergence/curl/finite_sum/least_squares`.

---

<a id="2-paridade"></a>
## §2 Features JÁ EXISTENTES — paridade documentada (proibido re-propor)

Formato condensado: definição/livro → WL medido → API real (assinaturas do header) → REPL medido →
estado de testes → lacunas残余 (se houver).

### E1 — Geometria de vetores: `cross`/`norm_sq`/`norm`/`angle_cos`/`project_onto`

1. **Definição/livro:** A1 §§1.4–1.6 (‖v‖=√(v·v); u×v∈ℝ³, ‖u×v‖=área do paralelogramo;
   proj_u(v)=(v·u)/(u·u)·u; Thm 1.18 Cauchy-Schwarz). Pins do gabarito ch018: Ex 1.29
   (2,0,0)×(1,3/2,0)=(0,0,3); Ex 10.23 Pb(1,3|reta(2,1))=(2,1).
2. **WL medido (w1_out.txt):** `Cross[{2,0,0},{1,3/2,0}]={0,0,3}`; `Norm[{3,4}]=5`,
   `Norm[{1,1}]=Sqrt[2]`; `Projection[{1,3},{2,1}]={2,1}`; `FullSimplify[({3,4}.{1,0})/(Norm[{3,4}]Norm[{1,0}])]=3/5`.
   **Paridade FULL nas quatro faces**; única diferença: WL publica θ via `ArcCos` quando pedido, a
   casa publica sempre cosθ exato e reserva θ (decisão registrada no header — coerente com D29/T02).
3. **API existente** (`include/symmath/linalg/vector_geometry.hpp`, SPRINT-1/F1): `cross(a,b)→Vector`
   (dim≠3 é reject, nunca silencioso); `norm_sq(v)→Expression` Q-exato; `norm(v)` dobra raiz perfeita
   (`norm((3,4))==5`) e mantém `pow(2,1/2)` exato; `AngleCosResult{cos_theta,failure,reason}`;
   `ProjectionResult{value,conditions:Expression,failure,reason}` com ZeroTest injetável.
4. **REPL medido (repl_probe_out.txt):** `cross([1,2,3],[0,0,1])`→`[exato] list(2,-1,0)`;
   `norm([3,4])`→`5`; `project_onto([1,3],[2,1])`→`list(2,1)`; aninhamento prova a lei
   "tudo é expressão": `cross(cross([1,0,0],[0,1,0]),[0,0,1])`→`list(0,0,0)` e `norm([3,4])+1`→`5 + 1`.
5. **Testes:** `tests/linalg_vector_geometry_test.cpp` já registrado. Plano de corpus RESIDUAL
   sugerido (casos ainda não pinados): `angle_cos` simbólico (medido no probe: forma fechada sem
   falha — pin golden de formato) e Recusa de `project_onto` COM conditions (eixo simbólico:
   `project_onto([x,y],[a,b])` deve sair CondicionallyInvertible portando Nonzero(a²+b²)).
6. **Veredicto:** nenhuma proposal nova. Lacuna apenas de cobertura de corpus (barata, lista em §5).

### E2 — `parity` + ponte declaration↔proof

1. **Livro:** S17 cap 3 (f par ⇔ f(−x)=f(x) identicamente; §3.4 decomposição par+ímpar; Ex 3.3
   produto par×ímpar). Pins: Ex 11.27 x²/(x²−1) EVEN; Ex 11.23 x+1/x ODD.
2. **WL medido (w5/w5b):** não há predicado `EvenQ` para símbolos — paridade em WL é
   `Simplify[f/.x->-x]==f[x]` (medi: True p/ x²; p/ x+1/x a igualdade sai nao-normalizada ⇒ WL
   exige Simplify adicional). Classificador nomeado ⇒ **no-wl** (justificado: WL não tem face;
   nossa `parity()` é SUPERIOR à paridade WL ad-hoc).
3. **API existente** (`algebra/parity.hpp`, SPRINT-1/F2): `parity(f,x)→ParityReport{kind,verified,failure,reason}`;
   domínio racional/polynomial fecha em Even/Odd PROVADOS (substitute+expand+produto-crossado);
   transcendentais ⇒ `Unknown` + reason (`parity_not_proved` medido p/ sin x);
   `parity_assumption(report,subject)→optional<Assumption>` fecha o ciclo com `Assumptions::even/odd`.
4. **REPL medido:** `parity(x^2,x)` → `[exato] even`; também na kExprOps (aninhável).
5. **Testes:** suíte de paridade existe (`tests/calculus_continuity_parity_test.cpp`). Corpus
   residual sugerido: `.in` com `parity(x+1/x,x)` expect `odd`; borda recusa `parity(sin(x),x)`
   expect qualifier nomeado (medido: reason=parity_not_proved — o corpus deve pinar o LITERAL).
6. **Veredicto:** paridade completa. Nada a propor (nem `split_even_odd` — expressível hoje via
   `substitute`+aritmética; promoting seria re-pedir).

### E3 — `classify_continuity_at`

1. **Livro:** N3 cap 5 §5.1 (contínua ⇔ lim=f(a)); S17 cap 11 (buraco×salto×indefinida).
2. **WL medido:** sem classificador (limites laterais via `Limit[...,Direction->...]` medidos:
   Infinity/−Infinity p/ 1/x em 0 — peças, não veredito). **no-wl** justificado.
3. **API existente** (`calculus/continuity.hpp`, SPRINT-1/F2): enum `{Continuous,Removable,Jump,
   Infinite,Oscillatory(reservada),Undetermined}` + `classify_from_sides` pura + Report com os dois
   `LimitResult` completos. Medido: 1/x@0 ⇒ `infinite`; x²@2 ⇒ `continuous`; sin(1/x)@0 ⇒
   `undetermined` (pin POSITIVO de humildade — Oscillatory reservada append-only).
4. **REPL medido:** `classify_continuity_at(1/x,x,0)` → `[exato] infinite`.
5. **Testes:** suíte existente; corpus residual: caso Removable usando analyze_rational-style
   (buraco −1 em (x²−1)/(x²−x−2)) — cruzamento E3×E4 digno de golden.
6. **Veredicto:** completa; sem proposta.

### E4 — `analyze_rational` (a missão manda DOCUMENTAR paridade, não repedir)

1. **Livro:** S17 cap 11 — Thm 11.8 (polos+lados pelo sinal), Thm 11.12 (reduzida a termos mínimos
   decide buraco×polo), Thm 11.16 (horizontal por graus), Thm 11.21 (oblíqua via divisão).
2. **WL medido (w5/w5b):** `Cancel[(x^2-1)/(x^2-x-2)] = (x−1)/(x−2)` cancela o fator comum
   ⇒ buraco detectável por gcd; horizontal: `Limit[(3x²−1)/(2x²+x),x→∞]=3/2`; oblíqua:
   `PolynomialQuotient[x²+1,x−1,x]=x+1`, resto 2. **Paridade conceitual TOTAL**, distribuída em
   3 funções WL; SymMath concentra num único Report (VANTAGEM sobre WL — um objeto, não três).
3. **API existente** (`calculus/rational_shape.hpp`, SPRINT-2/F2): `analyze_rational(num,den,x)` e
   overload `analyze_rational(ratio,x)`; Report com `poles[]{location,multiplicity,side_above,side_below}`,
   `holes[]{location,height}`, `HorizontalAsymptoteCase` (append-only, inclui NoneByDegree=honesto),
   `slant_asymptote`, `crossings` (anti-ingenuidade Ex 11.19), `RealRootCompleteness`
   (completude NOMEADA da enumeração). Medido no probe: polo a=2 com lados +∞/−∞, buraco
   (−1, 2/3), obliqua y=x+1 — bate com gabaritos do livro.
4. **REPL medido:** `analyze_rational((x^2-1)/(x^2-x-2),x)` →
   `[exato] list(list(hole,list(-1,2/3)),list(pole,2,1,+infinity,-infinity),list(horizontal_asymptote,1))`.
   Aridade 2 obrigatória (argc=1 recusa `<analyze_rational_arity>` medido).
5. **Testes:** `tests/calculus_rational_shape_test.cpp` + `calculus_pole_audit_test.cpp` existem.
6. **Veredicto:** madura; nada a propor além de pins de corpus residuais (oblíqua CRUZADA
   Ex 11.19 como golden negativo de ingenuidade).

### E5 — Face `plot` ASCII (S17 × ui/) — veredicto ASCII vs gráfico real

1. **Livro:** S17 inteiro é sobre VER gráficos (cap 2 transformações, cap 3 simetrias, caps 10–11
   formas). O insight previa greenfield; **medido: JÁ IMPLEMENTOU** (SPRINT-1/F3 PLOT-FACE).
2. **WL:** `Plot[]` produz gráfico vetorial — irreplicável no alvo embarcado; comparação só de
   contrato (janela fixa + auto-escala y + ausência nomeada), ambos atendidos.
3. **Estado medido** (`repl_probe.script`, saída capturada): `plot(x^2,-4..4)` desenha grade ASCII
   com eixos, cabeçalho `plot [-4.0000 .. 4.0000] y:[0.0026 .. 16.0000] n=80` e rodapé honesto
   `~aproximado | auto-escala y pelas amostras finitas | *=curva -=eixo y |=eixo x ?=ausente(not-finite)`.
   Testes `ui/tests/test_plot.c` + corpus `tmp_150..154_plot_*` (parábola, polo, |x|, floor, recusas)
   já presentes no tree.
4. **DECISÃO pedida pela missão (ASCII vs gráfico real):** manter **ASCII**. Motivos medidos:
   (a) zero ROM na lib (tudo em ui/, C puro — size_ledger intocado); (b) perfil embed/terminal série
   é o alvo declarado; (c) gráfico real exigiria backend de render (fontes/raster/viewport) — custo
   L+ sem destino no ESP32; (d) a disciplina "?=ausente / ~aproximado" já materializa a honestidade
   que o valor pedagógico exige. **[ADIADO]**: modo gráfico (PBM/PNG via adapter desktop) pode ser
   face opcional futura sem tocar na lib — decisão do dono, nada depende dela.
5. **Veredicto:** existente e testada; este doc só registra o veredicto e evita re-propor.

### E6 — Integrais iteradas: `integrate_iterated` / `n_integrate` — núcleo existe, 3 lacunas medidas

1. **Livro:** N2 cap 10 (Fubini Thm 10.24 em caixa; regiões entre gráficos; ordem de integração).
2. **WL medido (w5):** `Integrate[x y,{x,0,1},{y,0,x}] = 1/8`;
   `Integrate[E^-(x²+y²),{x,-∞,∞},{y,-∞,∞}] = Pi` (fecha com √π·√π — pin da gaussiana §11.3).
3. **API existente:** `integrate_iterated(expr, vector<IteratedRange>, assumptions, options)` →
   `IntegrationResult` com status append-only (Unresolved…Unevaluated), `IntegrationRefusal` tipado,
   ProofOrigin. Semântica medida: PRIMEIRA entrada = mais externa (doc do header confirma);
   probe mediu `({x∈[0,1]}, {y∈[0,x]})` ⇒ `Closed 1/8` ✓; a lista INVÁLIDA (dependência invertida
   `({y∈[0,x]}, {x∈[0,1]})`) publicou `1/4·x²` com status ConditionalUnchecked — comportamento
   honesto-registrável, merecedor de pin RED-first próprio (§5.2). Numérico: `n_integrate(integrand,
   vector<IteratedRange>)` + black-box + contour existem na lib.
4. **REPL medido — lacunas REAIS (repl_probe/repl_probe2):**
   * `intg(x*y,[x,0,1],[y,0,x])` → `recusado: entrada invalida para esta operacao` (o CMD intg
     aceita só aridades 2 e 4 — ranges-lista não existe na superfície);
   * `n_integrate` do ADAPTADOR passa UM range só (symmath_adapter.cpp:770–772) — a capacidade
     n-dim da lib não é alcançável pelo REPL;
   * `n_integrate(sin(x),x,0,pi)` → `recusado: <not-supported>` (defecto medido — constante pi não
     atravessa a porta; RED-first candidato).
5. **Proposta mínima ligada a isto (sintaxe REPL, sem API nova):** extender `intg` com ranges-lista
   (item §2.E6 — superfície) — é a superfície que falta, não o motor.
6. **Veredicto:** motor EXISTE; registro de lacunas de superfície acima; hipóteses Fubini (I-2 do
   insight N2: BoxRegionProved vs JordanBoundaryAssumed) permanecem backlog de futuro com precedentes
   FTC-PARAM — registrado, não proposto agora (evita mexer em enum quente).

---

<a id="3-novas-propostas"></a>
## §3 Novas propostas — formato completo

Convenções aplicadas a TODAS: Result struct nomeada (molde IntegrationResult/AngleCosResult);
recusas append-only na failure_matrix com literal canônico único (`*_name()` na borda, política
`docs/politica_strings.md`); aproximações rotuladas `NumericOrigin` (machine_precision.hpp);
sintaxe `make_fn`/`D(y,x,n)`/`IteratedRange` preservada; compatível perfil embed (peso ROM
`[MEDIR-DEPOIS]` em todas — features de costura sobre differentiate/linalg existentes não adicionam
máquinas novas, mas o número é AFIRMADO SÓ APÓS medição pós-link conforme size_ledger §14).

### N1 — `gradient` / `jacobian` / `hessian`

#### N1.1 DEFINIÇÃO matemática (referência REAL)

N2 cap 4 §4.4–4.6 e cap 6 §6.1:
∇f = (∂₁f,…,∂ₙf); J_f (mapa F:ℝⁿ→ℝᵐ) com J_ij=∂ⱼF_i; H_f=[∂ᵢ∂ⱼf] simétrica sob C² (Thm Schwarz).
Exemplos reais do livro usados como acceptance criteria:
* Ex 4.2-style: f=x²y+sin(xy) ⇒ ∇f=(2xy+y·cos xy, x²+x·cos xy) — **mesma fórmula MEDIDA em WL**
  (w2b_out.txt: `Grad[f,{x,y}] = {2*x*y + y*Cos[x*y], x^2 + x*Cos[x*y]}`);
* Ex 6.1: h=x³y+y² ⇒ H=[[6xy,3x²],[3x²,2]] — WL medido componente a componente (w2b: `6*x*y | 3*x^2 | 2`);
* **Pin negativo de simetria (Ex 6.7 / cap 6):** g=xy(x²−y²)/(x²+y²) tem
  f_xy(0,0)=−1 ≠ f_yx(0,0)=+1 — ambos MEDIDOS por limite em WL (w2b_out.txt: `-1` e `1`).

#### N1.2 EQUIVALÊNCIA MATHEMATICA (medida)

| operação | WL | assinatura WL | comportamento medido |
|---|---|---|---|
| gradient | `Grad` | `Grad[expr, {x, y}]` | ✓ avaliado; forma `{{x,y}}` NÃO avalia (devolve entrada — medido w2_out) ⇒ paridade usa a forma nua |
| jacobian | `D` sobre listas | `D[{f1,f2}, {{x,y}}]` | ✓ `{{2xy,x²},{y²,2xy}}` (w2_out) |
| hessian | (idioma) | `Table[D[h,x_i,y_j],…]` ou `D[D[h,v],v]` | sem built-in ⇒ **no-wl** para face única; paridade component-wise via Table (medido) |

Casos que não traduzem: recusa de componente fora do domínio — WL devolve forma simbólica muda;
a casa DEVOLVE recusa tipada (superioridade registrada, padrão derive_vector).

#### N1.3 API SymMath proposta

Novo header `include/symmath/calculus/vector_ops.hpp` (costura pura sobre `differentiate`/
`mixed_partial_of`/`DerivativeVectorResult` + tipos linalg existentes — zero máquina nova):

```cpp
struct GradientResult {            // molde: DerivativeVectorResult/IntegrationResult
  std::vector<Expression> components;        // ∂₁f..∂ₙf (vazio sob recusa total)
  std::optional<std::size_t> blocked_at;     // índice do 1º componente bloqueado (verbatim derive_vector)
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;              // literal da failure_matrix (borda única)
  SYMMATH_API bool complete() const;         // idêntico ao contrato do DerivativeVectorResult
};
SYMMATH_API GradientResult gradient(const Expression& f,
                                    const std::initializer_list<DiffVar>& vars);
// vars aceitam DiffVar{v,ordem} — D²/dx dy vira componente de segunda ordem natural.

SYMMATH_API Expression jacobian(const Expression& field_or_list,   // List de campos OU campo único
                                const std::initializer_list<DiffVar>& vars);
// retorna Matrix (linha-major, J_ij = ∂ⱼ F_i via mixed_partial_of) — Matrix::from_rows já existe.
// Campo único ⇒ linha única (gradiente ASUMIDO como Jacobian 1×n — convenção declarada no header).

enum class HessianCertainty { VerifiedSymmetric, ReportedUnverified };  // append-only
struct HessianResult {
  Matrix hessian;                        // [i][j] = ∂ᵢ∂ⱼ f
  HessianCertainty certainty = HessianCertainty::ReportedUnverified;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};
SYMMATH_API HessianResult hessian(const Expression& f,
                                  const std::initializer_list<DiffVar>& vars);
```

Decisões de house-style embutidas:
* **Schwarz visível:** `VerifiedSymmetric` exige comprovar f_xᵢyⱼ ≡ f_yⱼxᵢ por expand+equivalent
  (canal existente); falha ⇒ `ReportedUnverified` (padrão ConditionalUnchecked da FTC-PARAM — o
  pin Ex 6.7 SAÍDA ReportedUnverified com as mistas legítimas apresentadas, jamais crash nem
  simetrização silenciosa). É exatamente o inverso do que WL faz (WL simetriza D duas vezes sem
  avisar — medido indirectly: D[g,x,y] sai como forma geral).
* **Sem strings internas:** motivos via `FailureKind` + literais na failure_matrix
  (`vector_ops_component_blocked`, `hessian_symmetry_unchecked` — APPEND-ONLY no fim das rows
  Calculus); nomes diagnósticos só via `*_name()` na borda.
* **Perfil embed:** costura; nenhuma tabela nova, nenhum radical novo. Peso `[MEDIR-DEPOIS]`.

#### N1.4 SINTAZE REPL proposta

Comandos (tabela `commands[]` do session.c) + contrapartes-expressão obrigatórias (guard
`test_universal_expr` falha caso contrário — lei da casa):

```
grad(x^2*y + sin(x*y), [x, y])
  esperado: [exato] list(2*x*y + y*cos(x*y), x^2 + x*cos(x*y))        ; GT w2b_grad
jac([x^2*y, x*y^2], [x, y])
  esperado: matrix/list-of-lists canônica {{2xy, x²}, {y², 2xy}}      ; formato de publicação TBD RED-first
hess(x^3*y + y^2, [x, y])
  esperado: H=[[6xy, 3x²], [3x², 2]] + marcador de certeza
grad(g, [x, y]); g = x*y*(x^2-y^2)/(x^2+y^2)   ; (via bindings a=expr medidos)
  recusa esperada quando mista falhar: qualifier <hessian_symmetry_unchecked>
```

Gramática: argumentos vírgula no nível zero (padrão CMD vigente); variáveis como lista literal
`[x,y]` (o parser já aceita `[…]` aninhado — medido em `cross([…],[…])`); declarações de sessão
opcionais (`a = expr` medido funcional). Aridade: `grad(f,[vars])`=2; recusas nomeadas:
`grad_vars_not_list` (argc-forma errada), propagação verbatim de `blocked_at` com o reason do
componente. **Tudo permanece expressão**: `simplify(grad(x^2*y,[x,y]))`,
`at(grad(f,[x,y]), sol)` devem funcionar sem rota especial.

#### N1.5 PLANO DE TESTES

Unitários (RED-first, pins de `tests/calculus_diff_operation_test.cpp`-irmã nova
`calculus_vector_ops_test.cpp`):
* pin positivo Ex 4.2/WL-GT (w2b_out.txt byte-a-byte após format canonical);
* pin Ex 6.1 hessiana exata [[6xy,3x²],[3x²,2]];
* **pin negativo Ex 6.7**: hessian(g) ⇒ ReportedUnverified com f_xy≠f_yx (GT: w2b limite −1/+1);
* recusa: componente |x|-like fora das regras ⇒ blocked_at indexado (mesma semântica derivada);
* **quadruplicidade DAS-style** para cada primitiva: parser(`grad(...)`) → estrutura ( nó List de
  Derivative) → canon (ordem canônica das variáveis) → diferença ≡ 0 contra `list(D(f,x),D(f,y))`
  construído à mão via `differentiate` (esperado: expansão idêntica).

Corpus REPL (`ui/tests/repl_corpus/`):
* `NN_grad_polomio.in.txt` `grad(x^2*y,x...)` / `.expect.txt` (saída determinística da sessão) /
  `.gt.wl` (`Grad[x^2*y+Sin[x*y],{x,y}]`) — moldes dos 150+ cases existentes;
* `NN_hess_neg.in.txt` (Ex 6.7) expect qualifier; `NN_jac_lista.in.txt` GT `D[{x^2*y,x*y^2},{{x,y}}]`;
* bordas: `grad(x,[x])` 1 variável; `grad([x,y],[x])` entrada-List em grad ⇒ recusa nomeada.

#### N1.6 VIABILIDADE

Custo **S** (cada peça existe e foi medida funcionando no probe: `differentiate` por DiffVar,
`mixed_partial_of`, `derive_vector`). Dependências: nenhuma externa; N10 consome N1+N8. Riscos:
(a) formato de publicação de Matrix no REPL (lista-aninhada? cabeçalho?) — resolver ANTES no RED
golden para não inventar convenção; (b) colisão de catálogo: `grad` vs futuro `gradient` — escolher
UM nome na implementação (sugestão: nomes longos `gradient/jacobian/hessian` alinhados com
`cross/norm/project_onto` já expostos por nome longo); (c) goldens: aditivo puro, impacto zero se
novos comandos não reordenarem tabelas varridas por testes de contagem (verificar test_session
count-based). Ordem: primeira sprint deste doc.

### N2 — `divergence` / `curl`

#### N2.1 DEFINIÇÃO (livro REAL)

N2 cap 12 §12.2 e cap 15: div F = Σ∂ᵢFᵢ; curl F = (∂ᵧF_z−∂_zFᵧ, ∂_zFₓ−∂ₓF_z, ∂ₓFᵧ−∂ᵧFₓ); curl
escalar plano ∂ₓQ−∂ᵧP (pré-Green, cap 13). Pins reais:
* Ex 15.3 rotação rígida F=(−ωy, ωx, 0) ⇒ curl=(0,0,2ω), div=0 — **WL medido idêntico**
  (w2_out: `curl rotacao: {0,0,2*w}`, `div rotacao: 0`);
* Ex 15.4 F=x ⇒ div=3, curl=0 — WL: `Div[{x,y,z},{x,y,z}]=3` ✓ (w2_out);
* Ex 12.29 F=(yz, xz+2y, xy) fechado ⇒ curl=0 — WL medido `{0,0,0}`; NOTE medido: div=F é 2≠0
  (fechado≠solenoidal — distinção que o doc deve pinar para não confundir os testes);
* pin de Polo (Ex 14.26/15.4 inverse-square): diverge-onde-definido mas salto de fluxo 4π na origem
  — classe de AUSÊNCIA honesta (recusa/topology nota), mesma lição I-4 (closed≠exact).

#### N2.2 EQUIVALÊNCIA WL (medida)

`Div[field,{x,y,z}]` e `Curl[field,{x,y,z}]` são built-ins avaliados (w2_out.txt completo acima).
Signature: `Div[list, coordspec]`. Traduz TOTALMENTE para as nossas entradas (campo=List,
variáveis=initializer list de symbols). Apenas a recusa de dimensão difere (WL assume contexto;
casa recusa nomeada — decision record no header).

#### N2.3 API proposta

```cpp
namespace symmath {
struct VectorFieldOutcome {
  std::vector<Expression> value;      // componentes (3 p/ curl; escalar-em-lista-de-1 p/ scalar curl 2D)
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;       // literal failure_matrix (append-only)
  SYMMATH_API bool ok() const { return failure == FailureKind::None && !value.empty(); }
};
SYMMATH_API VectorFieldOutcome divergence(const Expression& field /* List */,
                                          const std::initializer_list<DiffVar>& vars);
SYMMATH_API VectorFieldOutcome curl(const Expression& field,
                                    const std::initializer_list<DiffVar>& vars);          // exige exatamente 3 vars
SYMMATH_API Expression scalar_curl_2d(const Expression& p, const Expression& q,
                                      const Expression& x, const Expression& y);          // ∂ₓq−∂ᵧp (pré-Green)
}
```

Contratos: field MUST ser nó List (senão InvalidArgument — verbatim política derive_vector/N4);
`cross` de E1 NÃO é dependência (curl usa só parciais — a sinergia citada nos insights vale para
superfícies futuras, não para esta fatia); dimensões ≠3 para curl ⇒ recusa `curl_needs_3_vars`.
Componentes bloqueadas propagam o motivo próprio do derive_vector (bloqueio componente-a-componente
já é o contrato medido).

#### N2.4 SINTAZE REPL proposta

```
divergence([y*z, x*z + 2*y, x*y], [x, y, z])
  esperado: [exato] 2                          ; GT: Div[{y z, x z+2 y, x y},{x,y,z}] (w2_out)
curl([-w*y, w*x, 0], [x, y, z])
  esperado: list(0, 0, 2*w)                    ; GT w2_out
curl([y*z, x*z+2*y, x*y], [x, y, z])
  esperado: list(0,0,0) + marcador de certeza (mesma regra N1.3)
scalar_curl(x^2, y^3, x, y)                    ; pré-Green: esperado 2*x^2 - 3*y^2
recusas: curl([1,2],[x,y]) => <curl_needs_3_vars>;  divergence(x,[x]) => <field_not_list>
```

Guard universal: `simplify(divergence(F,[x,y,z]))` e `at(curl(F,[x,y,z]), sol)` devem avaliar —
contrapartes-expressão na kExprOps (senão test_universal_expr falha, como manda a lei).

#### N2.5 PLANO DE TESTES

Unitários RED-first (`calculus_vector_field_test.cpp`): Ex 15.3/15.4/12.29 com GT WL anexado
(w2_out.txt); pin duplo fechado≠solenoidal (curl=0 E div=2 no mesmo campo — impede regressão
"curl zero ⇒ tudo zero"); recusas dimensionais; propagação blocked_at. Quadruplicidade:
`diff(F[1],x)+diff(F[2],y)+diff(F[3],z)` ≡0-structure comparado com `divergence` parser→canon.
Corpus REPL: 4 casos (rotacao/div-campo/closed-field/recusa-dim) com .gt.wl
(`Curl[{-w y, w x, 0}, {x, y, z}]` etc.).

#### N2.6 VIABILIDADE

Custo **S** (derive_vector medido completo no probe; soma/combinação trivial). Depende de N1
apenas por convivência de header (vector_ops.hpp único abriga ambos). Risco: nome `curl`/
`divergence` vs futuros teoremas Green/Stokes (ADIADO §4) — nomes já no espaço disponível do
catálogo (medido: ambos desconhecidos hoje ⇒ zero colisão). Impacto goldens: nenhum (aditivo).
Ordem: junto de N1 (mesmo módulo, mesma revisão).

### N3 — `finite_sum` com certificate (S20)

#### N3.1 DEFINIÇÃO (livro REAL)

S20 Thm 3.8 (Σ_{k=1}^{n} k = n(n+1)/2 — Gauss Ex 3.1: Σ_{k≤100} k = 5050), Thm 5.2 (geométrica
finita, r≠1 e r=1), cap 9 (Σk², Σk³ via telescopagem §9.3), Thm 6.19 (telescopagem geral
Σ[g(k+1)−g(k)] = g(n+1)−g(1)), Ex 6.20 (Σ1/(k(k+1)) = 1−1/(n+1)); consumidores financeiros
Thms 5.12/5.17 (anuidade/present-value). Pin histórico: Ex 5.3 papiro Rhind 7+7²+…+7⁵ = 19607.

#### N3.2 EQUIVALÊNCIA WL (TUDO medido — w3_out.txt)

| WL | resultado medido |
|---|---|
| `Sum[k, {k, 1, n}]` | `(n*(1+n))/2` ✓ |
| `Sum[k^2, {k, 1, n}]` | `(n*(1+n)*(1+2*n))/6` ✓ |
| `Sum[k^3, {k, 1, n}]` | `(n^2*(1+n)^2)/4` ✓ |
| `Sum[a*r^k, {k,0,n}, Assumptions->r!=1]` | `(a*(-1+r^(1+n)))/(-1+r)` ✓ |
| `Sum[1/(k(k+1)), {k,1,n}]` | `1-(1+n)^(-1)` ✓ (= telescopia Ex 6.20) |
| `Sum[k, {k,1,100}]` | `5050` ✓ |

**Paridade quase-total:** WL resolve a FAMÍLIA genérica via Gosper/Zeilberger; a casa propõe fatia
DECLARADA honesta (DEC-32-style). Diferença metodológica maior: WL não publica a PROVA; nossa
proposta carrega `certificate` telescópico verificável (insight Bônus I-4 — a soma finita é uma
antiderivada discreta).

#### N3.3 API proposta

```cpp
enum class FiniteSumStatus { ClosedExact, RefusedOutOfFamily };   // espelho SeriesSumStatus (append-only)
struct FiniteSumCertificate {               // TELESKOPIA pública (opcional; null quando outro método)
  Expression g;                             // term(k) ≡ g(k+1)-g(k)
  bool verified;                           // true ⇔ expand(g(k+1)-g(k)-term)==0 PROVADO
};
struct FiniteSumOutcome {
  Expression value;            // fórmula EM `upper` (símbolo livre); nulo = AUSÊNCIA nomeada
  FiniteSumStatus status = FiniteSumStatus::RefusedOutOfFamily;
  FailureKind failure = FailureKind::NotSupported;    // motivo nominal (matriz normativa)
  std::optional<FiniteSumCertificate> certificate;
  Assumptions conditions;      // hipóteses tipo r≠1 viajam (molde DEC-32)
};
SYMMATH_API FiniteSumOutcome finite_sum(const Expression& term, const Expression& index,
                                        const Expression& lower, const Expression& upper);
```

Fatia inicial DECLARADA (cada uma com teste próprio, fora⇒RefusedOutOfFamily — nunca palpite):
(a) termo afim ak+b; (b) geométrica a·rᵏ com r literal≠1 (r=1 tratado como caso separado — Thm 5.2);
(c) polinomial grau ≤3 via tabela-diferenças/telescopagem (caps 3/9);
(d) telescope pattern-matchable g(k+1)−g(k) com certificate PROVADO por expand+equivalent.

#### N3.4 SINTAZE REPL proposta

```
finite_sum(k, k, 1, n)          -> [exato] 1/2 * n * (1 + n)         ; GT Sum[k,{k,1,n}]
finite_sum(k^2, k, 1, n)        -> [exato] 1/6 * n * (1 + n) * (1 + 2*n)
finite_sum(k, k, 1, 100)        -> [exato] 5050
finite_sum(1/(k*(k+1)), k, 1, n) -> [exato] 1 - 1/(1 + n)  (+certificate telescópico publicado)
finite_sum(1/k, k, 1, n)        -> recusa <refused_out_of_family>   ; ausência nomeada (DEC-32-style)
solve(finite_sum(k,k,1,n) == 5050, n)   ; composição valiosa (Ex 6.17 estilo) — deve fechar n=100
```

Guard: `finite_sum(...)` dentro de expressão (ex.: o solve acima É o teste de aninhamento).
Declaração útil de sessão: `s(n)` não existe; usar symbol literal `n` diretamente (medido: símbolos
livros são valores válidos — `y` não declarado em `x^2*y` passou no parse do repl_probe).

#### N3.5 PLANO DE TESTES

Unitários RED-first: os 6 GTs WL acima byte-a-byte (w3_out.txt) após canonical-format;
pin p/ Rhind (7+7²+…+7⁵=19607 — aritmética exata Integer); pin r=1 (caso Thm 5.2 parte 2:
valor n·a); certificate verificado ⇒ `verified==true` (expanda≡0) E certificado falsificado
⇒ `verified==false` (pin NEGATIVO de prova — nunca publicar prova quebrada como provada);
fora-da-fatia (1/k, k!) ⇒ RefusedOutOfFamily com failure nomeado.
Corpus REPL: 6 casos (.in/.expect/.gt.wl: `Sum[k,{k,1,n}]` etc.) + 1 recusa + 1 solve-composto.

#### N3.6 VIABILIDADE

Custo **M** (a machinery algébrica existe — expand/equivalent/canon_rat; o que é novo é o MOTOR de
famílias: tabela-diferenças + pattern-telescopia, código local pequeno). Riscos: (a) ambigüidade
upper-livre vs bound numérico — resolver SEMÂNTICA ÚNICA (upper é símbolo/forma; números caem no
modo computação direta); (b) colisão catálogo: `finite_sum` inexistente (medido); `n_sum` numérico
persiste — nomes DISTINTOS, docs cruzam; (c) goldens: zero (aditivo). Ordem: sprint 2 (após N1/N2
por valor demonstrável imediato no nível escolar S20).

### N4 — SER-RAD: `series_convergence` + raio de convergência

#### N4.1 DEFINIÇÃO (livro REAL + card da casa)

S20 cap 11 (Thm 11.2 a/(1−r) |r|<1), cap 10 (teste-do-termo Thm 10.15, harmônica Thm 10.13,
comparação Thm 10.19) + horizonte N3 cap 7; **card DECLARADO pendente pela própria casa**:
`series.hpp:96` — "RAIO DA FAMÍLIA… acessor público de raio de convergência segue no card SER-RAD
separado". Raio R de Σc_k(x−a)^k: converge |x−a|<R, diverge >R; teste-da-razão/raiz decidem em Q.

#### N4.2 EQUIVALÊNCIA WL (medida — w3/w5b)

| WL | medido | leitura |
|---|---|---|
| `SumConvergence[1/k, k]` | `False` | benchmark harmônica |
| `SumConvergence[1/k^2, k]` | `True` | p-série convergente |
| `SumConvergence[(-1)^k, k]` | `False` | termo-test (Thm 10.15) |
| `SumConvergence[x^k/k!, k]` | `True` | família de todo o rádio |
| raio direto | **SEM FUNÇÃO** | `Limit[1/(k+1),k→∞]=0` ⇒ R=∞ é caminho manual ⇒ RAIO é **no-wl** como face única |

Ou seja: WL dá o VEREDITO (boolean) mas não o OBJETO raio; a casa propõe o complementar
(raio + origem tipada do veredicto — insight I-3: termo→comparação→cota, economia crescente).

#### N4.3 API proposta

```cpp
enum class ConvergenceVerdict {          // append-only desde o primeiro lançamento
  ConvergesAbsolutely,                   // cota/witness publicado
  DivergesByTermTest,                    // termo não assenta em 0 (Thm 10.15) — refutação barata
  DivergesByComparison,                  // benchmark p-série com p literal declarado
  BoundaryUndecided,                     // |x−a|=R: indeterminado honesto
  NotDecided                            // fora das famílias — AUSÊNCIA nomeada
};
struct ConvergenceReport {
  ConvergenceVerdict verdict = ConvergenceVerdict::NotDecided;
  Expression radius;                     // R (Extended ∞ quando certável); nulo se NotDecided
  const char* decided_by_name;           // literal CANÔNICO da origem (TestOfRatio/RationalFamily/…)
                                         // — Single source of truth: *_name() na borda
  Assumptions conditions;                // hipóteses declaradas (letra DEC-32 reproduzida)
  FailureKind failure = FailureKind::NotSupported;
};
SYMMATH_API ConvergenceReport series_convergence(const Expression& term,
                                                 const Expression& index,
                                                 const Expression& about_var /* x em (x-a)^k */);
// Fatia 1: potências com coeficientes RACIONAIS literais + razão geométrica literal
// (reproduz a decidibilidade exata já provada no series_sum); símbolo livre ⇒ hipótese via Assumptions.
```

Ganho colateral declarado: transforma o `RefusedOutOfFamily` cego do harmônica/1/n² (medido no
probe: status=2, failure=1 — usuário não distingue divergente de fora-da-fatia) em VEREDICTO
fundado — insight P-D/I-3 do doc de análise.

#### N4.4 SINTAZE REPL proposta

```
series_convergence((1/2)^k, k, x)      -> ConvergedConditional-style: raio 1 + origin GeometricFamily
series_convergence(x^k/k!, k, x)       -> raio +inf (pin connects e^x); GT SumConvergence=True
series_convergence(1/k, k, k)          -> DivergesByComparison{p=1}   ; era RefusedOutOfFamily cego
series_convergence((-1)^k, k, k)       -> DivergesByTermTest
series_convergence(k!*x^k, k, x)       -> raio 0 (pin de colapso)
assume |r|<1 style: r simbolico exige hypothesis declared (assume r<1; assume r>-1) — senão
  ConvergedConditional + NotSupported (letra DEC-32 fail-closed)
```

Arity 3 fixa; guard universal: aninhável (`numv(series_convergence(...))` não — veredito não é
Expression numérica; CLASSIFICAÇÃO BORDA-COMANDO justificada como `parity/classify_continuity_at`
já fizeram: eles DEVOLVERAM átomo-veredito string-ish via format — seguir o MESMO molde medido
(`[exato] even`, `[exato] infinite`) ⇒ saída `[exato] radius:1 decided_by:geometric_family`).

#### N4.5 PLANO DE TESTES

Unitários RED-first: 5 GTs WL (w3_out: False/True/True) + raio via razão medido (w5b: Limit=0);
pin borda r=±1 da DEC-32 existente (divergente/oscilante nunca viram número — regressão proibida);
hipótese declarada vs ausente (dos mesmo pins do series_sum atual). Quadruplicidade: parser→
estrutura→canon da família `a*r^k` → diferença≡0 contra leitor privado já testado do series_sum.
Corpus REPL: 6 casos + 1 assume-flow (assume r<1; …) + recusa family-out.

#### N4.6 VIABILIDADE

Custo **M-L** (família geométrica decide HOJE; teste-da-razão simbólico exige limites de razões
c_{k+1}/c_k — limit() existe mas decidibilidade em famílias maiores é trabalho de motor). MITIGAÇÃO:
lançar com fatia-1 (razões literais + benchmarks p-série) e evoluir append-only. Riscos: (a) nome —
`series_convergence` vs command curto `conv`? (casa prefere longo explícito: convive com `series`
sem colisão medida); (b) impacto goldens do series_sum: NENHUM se for módulo separado consumindo
`series_coefficient` — preferir costura a editar series.hpp (enum SeriesSumStatus é quente);
(c) ROM: nenhum radical novo; `[MEDIR-DEPOIS]`. Ordem: sprint 2-3 (fecha card declarado pela casa).

### N5 — `least_squares` (equações normais com família honesta)

#### N5.1 DEFINIÇÃO (A1 cap 11)

A x ≈ b minimiza ‖Ax−b‖²; equações normais AᵀA x = Aᵀb; solução SEMPRE consistente; unicidade ⇔
colunas independentes; residual ⟂ col-space; área do span = √det(AᵀA) (Teor 11.x liga caps
11↔1↔13). Pins: Ex 11.10 colunas (1,1,0),(0,1,1), b=(1,0,0) ⇒ x̂=(2/3,−1/3); Ex 11.14 pin NEGATIVO
de unicidade (colunas iguais ⇒ família particular+null); Ex 11.11 (AᵀA=[[4,6],[6,14]], Aᵀb=[9,18]);
Ex 10.23 projeção (já coberta por E1).

#### N5.2 EQUIVALÊNCIA WL (medida — w4/w6)

`LeastSquares[Transpose[{{1,1,0},{0,1,1}}],{1,0,0}]` = **{2/3,−1/3}** ✓ (w6_out — bate com o
gabarito do livro Ex 11.10). Caso deficiente: WL devolve UMA solução sem declarar família
(medido: {-2,3} p/ A2/b2 arbitrário) — a casa PUBLICA a família (particular+null_space via
LinearSolution) = VANTAGEM declarada, moldando a decisão solve.hpp já documentada contra o
Eigenvectors da Wolfram. Veredicto: paridade de VALOR plena; paridade de METADADOS incompleta em
WL (no-wl para a família).

#### N5.3 API proposta

```cpp
struct LeastSquaresResult {
  Vector coefficients;            // uma solução particular (normal-equations resolvida)
  LinearSolution normal;          // AᵀA x = Aᵀb COMPLETO: rank/null_space/conditions (canal solve.hpp)
  Vector residual;                // b − A x̂ (certificado ⟂ col-space via dot com colunas)
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};
SYMMATH_API LeastSquaresResult least_squares(const Matrix& design, const Vector& y);
// unique() delega a LinearSolution::unique() (critério F8 existente) — ZERO taxonomia nova.
```

Montagem AᵀA/Aᵀb por transpose()+matmul()+vec-mul existentes (todos medidos compiláveis no probe
do insight algebra). Zero-divisibilidade none aqui (matmul não divide); o pivô da resolução linear
passa pelo ZeroTest injetável padrão.

#### N5.4 SINTAZE REPL proposta

Matrizes no REPL: listas-aninhadas `[[1,1],[0,1]]` (parser aceita `[` aninhado — forma medida em
`cross([…])`; nested-literal precisa de CONFIRMAÇÃO no RED antes de spec-final — risco mapeado).

```
least_squares([[1,1,0],[0,1,1]]\[Transpose?]...  ; ATENÇÃO: matriz LINHA-major needs convention
least_squares(T, [1,0,0]) onde T = transposed design
sugestão de syntax final (a confirmar no RED):
  ls = least_squares([[1,0],[1,1],[0,1]], [1,0,0])     ; linhas = observações; colunas = base
  expect: family/particular publishing per LinearSolution formatting
  recusa: least_squares([1,2],[3]) => <design_row_length_mismatch> (linhas ≠ len(y))
composição: solve(least_squares(...)...) — least_squares devolve LISTA reparseável? DECIDIR no RED
```

#### N5.5 PLANO DE TESTES

RED-first: Ex 11.10 (GT WL w6_out), Ex 11.11 (AᵀA/Aᵀb literais à mão — M1 CONVENTIONS), Ex 11.14
unicidade-false+null_space non-vazio, residual⟂colunas por dot==0 exato (molde do pin de
orthogonality já usado em project_onto), média-como-LS puro (Ex 11.3). Corpus REPL: 3 casos +
recusa de dimensional mismatch.

#### N5.6 VIABILIDADE

Custo **S-M** (costura mat+solve; ZeroTest/LinearSolution maduros). Riscos: (a) sintaxe de matriz
no REPL é a maior incógnita deste lote — fazer SPIKE parser antes de comprometer gramática;
(b) colisão: nenhuma medida; (c) ROM trivial. Ordem: sprint 3 (linalg-wave com N6–N8).

### N6 — `gram_schmidt` (+ QR simbólico)

#### N6.1 DEFINIÇÃO (A1 cap 10)

GS produz Q com colunas ortonormais e span preservado (A=QR com R triangular superior);
verificação independente QᵀQ=I exata em QQ+√racional. Pin: Ex 10.12 q₁=(3/5,4/5),
q₂=(−4/5,3/5); Ex 10.16 (coords de v=(1,2,3) na base {(1,1,1)/√3,(1,−1,0)/√2,(1,1,−2)/√6} ⇒
(2√3, −√2/2, −√6/2)); Ex 12.5 spectral A=[[2,1,1],[1,2,1],[1,1,2]] λ=4/1 com bases √normalizadas.

#### N6.2 EQUIVALÊNCIA WL (medida)

`Orthogonalize[{{3,4},{1,0}}]` = `{{3/5,4/5},{4/5,−3/5}}` ✓ (w4_out — ordem/columnar difere do
livro: WL normaliza v1 e ORTONORMALIZA v2 contra ele = convenção GS clássica columnwise com
transpose interno; documentar mapeamento no header). **QRFactor NÃO avaliou** em rational E float
(w4/w5b/w6 outs — medido 3×) ⇒ **face QR fica NO-WL**, justificativa: recurso presente no produto
WL 1.6 porém inevaluável neste ambiente script; paridade QR será ferida contra identidade
Q·R=A reconstruction (M1: esperado por OUTRO meio), não contra WL.

#### N6.3 API proposta

```cpp
struct GramSchmidtResult {
  Matrix q;                    // colunas ortonormalizadas (QQ+radicals EXATOS — nós sqrt, nunca decimal)
  Matrix original;             // preservado p/ reconstrução A = Q R
  Matrix r;                    // R = Qᵀ A (triangular superior; QR simbólico DERIVADO, sem máquina nova)
  bool orthonormal_verified;   // QᵀQ == I PROVADO via matmul+equivalent — ou false honesto
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;   // literal: gs_input_linearly_dependent (APPEND-ONLY)
};
SYMMATH_API GramSchmidtResult gram_schmidt(const std::vector<Vector>& vecs);
```

Dependência de zero-divisibilidade: ⟨w,w⟩=0 PROVADO ⇒ recusa nomeada (ZeroTest injetável, molde
project_onto medido em E1); dependentes ⇒ recusa (pin: vetor repetido não é base).

#### N6.4 SINTAZE REPL proposta

```
gram_schmidt([[3,4],[1,0]])    ; input VECTOR-as-elements ou MATRIX-columnwise — DECIDIR NO RED
expect: colunas/q publicada em formato de lista de vetores (molde cross/norm list(...))
verify interno visível: orthonormal_verified tag na saída (como <direct>/<closed> já existem)
recusa: gram_schmidt([[1,2],[2,4]]) => <gs_input_linearly_dependent>
```

Guard: aninhável como valor-lista (`norm(gram_schmidt(...)[1])` deve poder compor — confirmar no
RED; alternativa: classificar como borda-comando como n_sum, JUSTIFICANDO como E4/E2 fizeram).

#### N6.5 PLANO DE TESTES

RED-first: Ex 10.12 exato (3/5,4/5)…; Ex 10.16 radicals sobrevivem INTEIROS na árvore (pin
anti-decimal D29/T02); QᵀQ=I provado=true; reconstrução Q·R≡A por expand≡0 (quadruplicidade
parser→estrutura→canon→diff≡0); recusa-dependencia; recusa-eixo-nulo-zero-tested. Corpus: 3 casos
+recusa; GT WL só p/ Orthogonalize (w4_out), QR sem GT (no-wl declarado).

#### N6.6 VIABILIDADE

Custo **M** (radicals + prova de ortonormalidade exigem cuidado com formato canônico; nada de
libm/LAPACK — tudo simbólico exato). Riscos: (a) radical-composition já é fronteira conhecida do
poly_canon (registrado no header de vector_geometry: "radicais compostos ainda não prováveis") ⇒
`orthonormal_verified=false` é outcome LEGÍTIMO e o corpus deve pinar AMBOS resultados; (b) ROM:
sem máquinas novas (sqrt-node já existe — `pow(2,1/2)` medido em E1). Ordem: sprint 3.

### N7 — `diagonalize` (relatório de diagonalizabilidade)

#### N7.1 DEFINIÇÃO (A1 cap 8; A2 cap 5)

A diagonalizável ⇔ Σ dim E_λ = n (as bases dos autoespaços coladas formam base); A=PDP⁻¹;
Cayley-Hamilton p_A(A)=0. Pins: Ex 8.30 C=[[3,0,0],[1,2,0],[0,0,2]] ⇒ P=[[1,0,0],[1,1,0],[0,0,1]],
D=diag(3,2,2); **pins negativos prontos**: shear S=[[1,1],[0,1]] λ=1 duplo dim E₁=1 ⇒ false;
rotação [[0,−1],[1,0]] sem autovalor real. Insight I-2 do doc algebra: o par
(algébrica, geométrica) JÁ vive no Eigenpair — isto é POLÍTICA sobre dados existentes, não matemática nova.

#### N7.2 EQUIVALÊNCIA WL (medida — w4/w6)

`DiagonalizableMatrixQ[{{1,1},{0,1}}]` = **False**, eigenvalues {1,1} ✓ (w6_out);
`Eigenvalues[{{2,1,1},{1,2,1},{1,1,2}}]` = {4,1,1} ✓ (w4_out); `Diagonalize` tem pitfalls de
syMBOL protegido/shape (medido: Set::wrsym p/ `C`, shape-error no destructuring — uso confiável
exige renomear símbolos) ⇒ paridade via Eigensystem+construção, Diagonalize-only parcial
(**no-wl** para o REPORT único; our report publica diagonalizable+p+d+conditions+recusa — WL não).

#### N7.3 API proposta

```cpp
struct DiagonalizationReport {
  bool diagonalizable;          // PROVA: Σ dim E_λ == n (dados Eigenpair já medidos)
  Matrix p, d;                  // P (colunas=bases coladas), D=diag(autovalores); VAZIOS se false
  Assumptions conditions;       // pivôs decididos pelo ZeroTest viajam
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};
SYMMATH_API DiagonalizationReport diagonalize(const Matrix& a);
// Similaridade P⁻¹AP: composition inverse()+matmul() existentes — EXPRESSIONS prontas no Report? NÃO:
// quem quiser similaridade compõe; o Report publica P,D e a IDENTIDADE-check opcional
// (charpoly/trace/det concordantes em ambas as formas — fingerprint I-3, evidence não proof reversa).
```

#### N7.4 SINTAZE REPL proposta

```
diagonalize([[2,1,1],[1,2,1],[1,1,2]])   -> diagonalizable:true + P,D publicadas
diagonalize([[1,1],[0,1]])               -> diagonalizable:false (pin shear)
diagonalize([[0,-1],[1,0]])              -> diagonalizable:false REAL (autovalores ±i — recusa RealOnly?)
   DECISÃO DE ALCANCE NO RED: over ℂ entra? A casa opera Q/R/C+conditions ⇒ permitir complexos
   OU recusar nomeado <diagonalize_real_only> — AMBAS opções aceitáveis; recomendar RECUSA
   nomeada primeiro (fatia menor, consistência com RootOf policy)
```

#### N7.5 PLANO DE TESTES

RED-first: Ex 8.30 P/D exatos (Gauss do gabarito ch018 da A1); shear=false (GT WL w6);
rotação=false-real (pin de honestidade); charpoly(A)≡charpoly(PDP⁻¹) por equivalent quando
diagonalizable (prova estrutural interna — quadruplicidade completa possível aqui pois charpoly é
primitiva já testada); conditions quando parâmetro simbólico (pin A2 Ex 10.13-style diag(12x²−4,2)).
Corpus: 4 casos. GT WL: w4/w6 outputs citados.

#### N7.6 VIABILIDADE

Custo **S** pós-eigen (Eigenpair+Eigenvectors-base já medidos existem; é soma-dimensões + concat).
Riscos: base-de-autoespaço com Radical/RootOf não-enumerável ⇒ diagonalizable=false é WRONG —
cuidar: falsa ausência proibida; usar o MESMO critério alg×geom que Eigenpair já publica (se dims
somam n ⇒ true PROVADO; se root incompleto ⇒ Undecided-ish via conditions). Ordem: sprint 3.

### N8 — `classify_quadratic_form` (Sylvester + assinatura)

#### N8.1 DEFINIÇÃO (A1 cap 12; A2 cap 10; alimenta N2/N2 cap 7 do N2)

A simétrica real: positiva-definida ⇔ menores líderes positivos (Sylvester) ⇔ autovalores>0;
assinatura (p,q) ⇒ elipse/hipérbole/sela. Pins: Ex 12.14 K do gabarito passa os cinco testes com energia
xᵀKx decomposta; Ex 12.9 elipse 5x²+4xy+2y² ⇒ [[5,2],[2,2]] λ∈{6,1} pos-def; Ex 12.10 hipérbole
x²+4xy+y²=1 ⇒ det=−3<0 λ∈{3,−1}; A2 Ex 10.13 double-well (assinatura muda com símbolo x ⇒
condições explícitas).

#### N8.2 EQUIVALÊNCIA WL (medida — w4/w6)

`PositiveDefiniteMatrixQ[{{2,-1,0},{-1,2,-1},{0,-1,2}}]` = **True** ✓; assinatura: WL não tem
inércia direta — idioma `Sign/@Eigenvalues[...]` medido: elipse {1,1}, hipérbole {1,−1} (w6_out) ✓.
Paridade: PositiveDefiniteMatrixQ ≅ nosso PositiveDefinite; **signature/indefinite classification
= NO-WL como face única** (composição manual medida). Nota importante: PositiveDefiniteMatrixQ do
WL é NUMÉRICO; nossos menores Bareiss são EXATOS em QQ (vantagem; pin com frações exatas do livro).

#### N8.3 API proposta

```cpp
enum class Definiteness {                 // APPEND-ONLY desde o primeiro commit
  PositiveDefinite, NegativeDefinite, PositiveSemidefinite, NegativeSemidefinite,
  Indefinite, Undecided                   // Undecided carrega conditions — nunca falso-positivo
};
struct QuadraticFormReport {
  Definiteness kind = Definiteness::Undecided;
  long long signature_pos = 0, signature_neg = 0;      // pares (p,q) quando decidido
  std::vector<long long> leading_minors_ok;            // diagnóstico por menor (Sylvester auditável)
  Expression conditions;                              // sob quais fatos sobre parâmetros simbólicos
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;                       // literal: quadratic_form_non_symmetric_input etc.
};
SYMMATH_API QuadraticFormReport classify_quadratic_form(const Matrix& symmetric_a);
```

Método: menores líderes via block(Index,Index)+determinant() (Bareiss exato — solve.hpp medido);
ZeroTest::Unknown em qualquer menor ⇒ Undecided+conditions (molde ConditionallyInvertible);
caminho autovalores documented como alternativa concorrente (insight I-1: concordância de canais).

#### N8.4 SINTAZE REPL proposta

```
classify_quadratic_form([[2,-1,0],[-1,2,-1],[0,-1,2]])  -> positive_definite signature(3,0)
classify_quadratic_form([[5,2],[2,2]])                  -> positive_definite (elipse Ex 12.9)
classify_quadratic_form([[1,2],[2,1]])                  -> indefinite signature(1,1) (hipérbole)
classify_quadratic_form([[a,0],[0,a]])                  -> undecided + conditions nonzero(a)
entrada não-simétrica => <quadratic_form_non_symmetric_input>
```

Saída seguiu o molde átomo-veredito medido em parity/classify_continuity_at ([exato] + nome ASCII
estável via *_name()). Guard universal: aninhável como átomos (mesma classificação dos irmãos —
precedente já registrado na kExprOps).

#### N8.5 PLANO DE TESTES

RED-first: K 3×3 (5 menores todos ok — Sylvester auditável impresso caso-a-caso); elipse/hipérbole
2×2 com λ do gabarito ({6,1}/{3,−1} — GT WL w4/w6); SIMBÓLICA: diag(12x²−4, 2) ⇒ conditions com
raiz 1/√3 explicit conditions (pin A2 Ex 10.13); não-simétrica ⇒ recusa; menor-líder nulo ⇒ Undecided
(pin anti-Sylvester-falso-positivo). Corpus: 5 casos incl. 1 simbólico + 1 recusa. Quadruplicidade:
menores parser→block/det primitives→diferença≡0.

#### N8.6 VIABILIDADE

Custo **S-M** (det/block/ZeroTest maduros; a novidade é o CRITÉRIO composto + condições).
Riscos: (a) ambiguty semidefinite-vs-indefinite exige cuidado com zeros de menores — protocolo
decidido no RED; (b) ROM zero (sem máquina nova). Alavanca dupla: alimenta N10 E fecha caps 12/10.
Ordem: sprint 1 junto com N1 (mesma leva linalg-costure).

### N9 — Mudança de variáveis `|det J|` em integrais iteradas (N2 cap 11)

#### N9.1 DEFINIÇÃO (livro REAL)

Thm 11.2 (linear: v(A(D))=|det A|·v(D)) e Thm 11.8 (geral: ∫_{Φ(D)} f = ∫_D (f∘Φ)|det J_Φ|).
Pins reais: §11.3 gaussiana ∬e^{−(x²+y²)} dA = π via polares — **WL medido diretamente**:
`Integrate[E^-(x²+y²),{x,-∞,∞},{y,-∞,∞}] = Pi` (w5_out ✓ — cross-check do RESULTADO final);
Ex 11.3 elipse ⇒ πab; Ex 11.11 região entre hipérboles com u=xy, v=y/x ⇒ quadrado [1,2]²;
Ex 13.11 anel ∬(3x²+3y²) polares = 45π/2.

#### N9.2 EQUIVALÊNCIA WL (parcialmente traduzível)

WL NÃO tem canal Φ+|det J| em `Integrate` (não existe TransformedRegion-integration estável em
script simples — o caminho WL é coordenadas manuais reescrevendo o integrando, i.e., o USUÁRIO
faz o que propomos automaticizar com factor certificado) ⇒ **no-wl para a face**; paridade só do
RESULTADO final (gaussiana=π medido; 45π/2 não testado — accept pin do gabarito ch018 do N2).

#### N9.3 API proposta (extensão por OPTIONS — sem quebrar assinaturas)

```cpp
enum class ChangeOfVariablesMode { DeclaredUser, ComputedUncertified, ComputedVerified }; // append-only
struct ChangeOfVariables {
  std::vector<std::pair<Expression, Expression>> substitution;  // x = expr(u,v), y = expr(u,v)...
  std::vector<IteratedRange> new_ranges;                        // domínio em (u,v)
  Expression abs_det_jacobian;              // informado OU calculado (jacobian()+determinant() de N1!)
  ChangeOfVariablesMode mode = ChangeOfVariablesMode::DeclaredUser;
};
SYMMATH_API IntegrationResult integrate_iterated_with_change_of_variables(
    const Expression& integrand_original_coords,
    const ChangeOfVariables& cov);
```

Publicação: `(f∘Φ)·|det J|` como integrando da iteração nova; |det J| uncertificável ⇒ valor publicado +
status `ConditionalUnchecked` + causa tipada `JacobianFactorUnverified` (ESPELHO EXATO do padrão
FormalSubstitutionUnverified da FTC-PARAM — nada de placeholder silencioso nem recusa muda).
ComputedVerified exige determinant() Bareiss ≠0 decidido + expand do produto. Tabela estática de
difeomorfismos canônicos (polar: x=r cosθ,y=r sinθ,|J|=r) registrada como RewriteTable-style do
usuário/engine — coerente com differentiated(...,RewriteTable) já existente.

#### N9.4 SINTAZE REPL proposta

Fatia mínima (sem DSL novo — composição das peças vigentes):

```
intg(exp(-(x^2+y^2))*r, [r,0,Infinity]?, ...)   ; caminho MANUAL já expressível hoje (θ∈[0,2π] r∈[0,∞)
                                                  com integrando reescrito) — documentar COMO padrão
cov = change_of_variables(intg-args, phi-list, abs-J)  ; comando NOVO propos-to (argc formal no RED)
expect gaussiana: [exato] pi (fecha com GT WL w5_out Pi)
expect anel Ex 13.11: 45*pi/2 (GT ch018)
recusa: |det J| com zero-test indeciso => <jacobian_factor_unverified> ConditionalUnchecked
```

**ALTERNATIVA RECOMENDADA (custo S):** lançar SEM comando novo — publicar a RECEITA nos docs
(manual-reescreve + integrate_iterated) e deixar o canal ChangeOfVariables certificado para a onda
seguinte. Justificativa: a receita manual JÁ FUNCIONA hoje (peças E6 medidas) e o valor marginal
do automático é sobretudo CERTIFICAÇÃO — que é justamente o que merece seu próprio ciclo.
Registrado como split N9a(receita-documentada, imediato) / N9b(canal certificado, depois).

#### N9.5 PLANO DE TESTES

RED-first N9a: gaussiana via polares = π (GT WL w5_out); elipse πab paramétrica (symbolic a,b
⇒ conditions positive(a)&&positive(b)); anel 45π/2; Ex 11.11 quadrado [1,2]² (gabarito). N9b:
pin Certified/Unverified nos dois caminhos (|J|=r declarado vs calculado); pin de recusa de
J singular (Φ degenerada ⇒ |det J|=0 PROVADO ⇒ recusa nomeada, nunca π=0 silencioso). Corpus REPL:
3 casos + 1 recusa.

#### N9.6 VIABILIDADE

N9a custo **S** (documentação+pin); N9b custo **M** (depende de N1.jacobian + determinant() Bareiss
existentes). Riscos: (a) ranges infinitos/impróprios tocam veto de polo DEC-55 — registrar
interação; (b) ROM: determinant já pago. Ordem: N9a sprint 2 (docs+corpus), N9b sprint 4.

### N10 — `classify_critical_point` (teste da 2ª derivada simbólico)

#### N10.1 DEFINIÇÃO (N2 cap 7 §7.2–7.4, Thm 7.9)

Ponto crítico (∇f(p)=0) + H(p):正-def ⇒ mínimo estrito; neg ⇒ máximo; indef ⇒ sela; det H(p)=0 ⇒
Degenerate ("lines are not enough": x⁴+y⁴ vs −x⁴−y⁴ vs x⁴−y⁴ têm H=0 e comportamentos diferentes —
Thm 7.9 parte 4). Pins: Ex 7.3 f=x³−3x+y³−3y (4 pontos críticos, valores −4,4,0,0); trio
degenerado; Ex 7.4 caixa volume 32.

#### N10.2 EQUIVALÊNCIA WL

Sem built-in direto (composition: Solve[Grad==0] + Eigenvalues/Hessian manual) — **no-wl** para a
face única; peças mensuráveis individualmente (Grad✓ D✓ Eigenvalues✓). Justifica-se pelo mesmo
motivo de E3 (classificador nomeado não existe em WL; our Report carries a PROVA dos menores).

#### N10.3 API proposta

```cpp
enum class CriticalPointClass { StrictMin, StrictMax, Saddle, Degenerate, NotACriticalPoint, Unverified };
struct CriticalPointReport {
  CriticalPointClass klass = CriticalPointClass::Unverified;   // append-only
  Expression value_at_point;                    // f(p) quando evaluável
  QuadraticFormReport hessian_report;           // ReUSA N8 verbatim (assinatura/menores/conditions)
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};
SYMMATH_API CriticalPointReport classify_critical_point(const Expression& f,
                                                        const Vector& point,
                                                        const std::initializer_list<DiffVar>& vars);
// ∇f(p)=0 decidido por substitute+canonicalization (equivalence==0); gradiente de N1.
// Conexão opcional documentada: explica saídas de n_minimize(optimize scope Local) — optimize
// numérico GANHA explicação simbólica (fecho optimize↔cálculo do insight P6).
```

#### N10.4 SINTAZE REPL proposta

```
classify_critical_point(x^3-3*x+y^3-3*y, [1,1], [x,y])  -> strict_max value:-4? (gabarito Ex 7.3:
   valores −4(máx local em (-1,-1)? conferência: f(-1,-1)=-1+3-1+3... pin exato sai do ch018 na impl)
classify_critical_point(x^4+y^4, [0,0], [x,y])          -> degenerate (pin Thm 7.9-4)
classify_critical_point(x*y, [0,0], [x,y])              -> saddle (H=[[0,1],[1,0]] assinatura(1,1))
ponto NÃO-crítico => not_a_critical_point (recusa nomeada, never classifica H de grad≠0)
```

#### N10.5 PLANO DE TESTES

RED-first: trio degenerado x⁴+y⁴ / −x⁴−y⁴ / x⁴−y⁴ @0 (todos Degenerate despite behaviours
diferentes — o PIN é precisamente isso); Ex 7.3 quatro pontos; sela xy@0; ponto regular recusado;
simbólico-paramétrico (double-well A2 Ex 10.13: classificação conditional em x) propagate
conditions de N8. Corpus REPL: 4 casos + 1 recusa. GT: sem WL face (no-wl justificado); valor f(p)
por substituição direta (M1: esperado por outro meio — arithmetic à mão do gabarito ch018).

#### N10.6 VIABILIDADE

Custo **S** pós-N1+N8 (consumidor puro). Risco único: acordar com N8 o comportamento de H com
símbolos (conditions) antes de codar. Ordem: sprint 4 (deps diretas).

---

<a id="4-adiado"></a>
## §4 [ADIADO] — registrado com motivo (anti-bloqueio)

|Feature|Motivo do adiamento|
|---|---|
|Curvas parametrizadas/comprimento de arco/integrais de linha/Green/Stokes/Gauss (N2 caps 3,12–15; insight N2-P3/P8)|Custo L com CADEIA de dependências (cross→curl→surface patches→teoremas); o próprio insight marca P8 "por último"; nada deste doc bloqueia — cross(N2.3) e line-integral reduction ficam prontos como alicerce futuro|
|Taylor multivariado ordem k + Laplaciano (N2-P7 / insight)|Custo M; sem consumidor urgente; SeriesData truncado já cobre o univariado (existente)|
|Lagrange/KKT simbólico (N2 cap 9 / P5)|Custo M; depende de solve polinomial sistemático maduro; registrado|
|Piecewise/funções por partes (S17 cap 4)|Nó AST novo (custo L); Abs/Floor/Sign cobrem o essencial escolar (medido no catálogo)|
|Jordan/minimal_pol (A2 cap 6)|Segunda onda A2 registrada no insight algebra (O1); territories possivelmente shared com o doc irmão — NÃO pisar|
|SVD/pseudoinversa/Cholesky/PCA (A1 caps 12–14)|Domínio numérico-denso; ROM profile concern (size_ledger §15–17); decisão de escopo é do dono|
|Formas diferenciais/cap 16 N2; Lebesgue integral (N3 cap 13)|Horizonte longo; análogos Jordan/ConditionalUnchecked já governam|
|Grupos/anéis/recorrências|Território do agente irmão (api_propostas_abstrata.md) — cross-ref only|
|Modo gráfico REAL do plot (PBM/PNG no adapter desktop)|Decisão ASCII registrada em E5; opcional futuro sem tocar lib — dono decide|
|`split_even_odd`, `inverse_function`, chart-de-sinais|Re-pedir/features de módulos irmãos (inequalities Fase 3); registrados, não propostos aqui|

---

<a id="5-ordem-dependencias-riscos"></a>
## §5 Ordem sugerida, dependências e riscos

### §5.1 Grafo de dependências e ordem dentro do recorte

```
Sprint 1 (costuras baratas, maior alavancagem):  N1 gradient/jacobian/hessian
                                                 N2 divergence/curl        (mesmo header vector_ops.hpp)
                                                 N8 classify_quadratic_form (Sylvester+assinatura)
Sprint 2 (escolar S20/S17 + receita CoV):        N3 finite_sum(+certificate)
                                                 N4 SER-RAD series_convergence (fatia-1)
                                                 N9a receita mudança-de-variáveis (docs+corpus)
Sprint 3 (onda linalg A1/A2):                    N5 least_squares   (SPIKE parser matriz ANTES)
                                                 N6 gram_schmidt    (QRFactor no-wl declarado)
                                                 N7 diagonalize
Sprint 4 (consumidores + superfícies):          N10 classify_critical_point (N1+N8)
                                                 N9b canal ChangeOfVariables certificado
                                                 E6-superfície: intg com ranges-lista no REPL
                                                 (+fix defecto medido n_integrate(sin(x),…,pi))
```

Critério: cada sprint entregafeatures independentes testáveis; N10 e N9b só após suas deps.

### §5.2 Débitos/lacunas medidos fora das propostas (RED-first candidatos imediatos)

1. `n_integrate(sin(x),x,0,pi)` → `<not-supported>` (repl_probe2_medido) — constante pi não
   atravessa a porta numérica.
2. `integrate_iterated` com ranges de dependência INVÁLIDA publica `1/4·x²` ConditionalUnchecked
   (probe medido) — pin RED exigindo recusa/diagnóstico nomeado de dependência inválida.
3. Corpus residuais de E1–E4 (§2 de cada item) — cobertura, não features.

### §5.3 Surpresas da verificação Mathematica (pedido da missão)

1. `Grad` só com variáveis NUAS (`{x,y}`); com sistema-de-coordenadas `{{x,y}}` fica UNEVALUATED —
   a paridade precisa da forma certa (w2 vs w2b).
2. `QRFactor` não evalua NEM em floats nesta instalação (3 tentativas) ⇒ QR semanticamente
   coberto só por Orthogonalize + reconstrução; no-wl formalizado em N6.
3. `SumConvergence` dá boolean fundado mas NÃO o raio — o card SER-RAD da casa visa algo que o WL
   não tem como face única (validação da proposta N4 como object-rich, não cópia).
4. `LeastSquares` case-deficiente devolve uma solution muda SEM família — nossa publicação
   particular+null_space é estritamente mais informativa (decisão solve.hpp confirmada pelo produto).
5. Gaussiana 2-D = `Pi` direto em `Integrate` sem mudança de variável — dá GT externo independente
   para N9a sem precisar do canal Φ (economia de um GT).
6. `Diagonalize` tem pitfalls triviais (símbolos protegidos como `C`, shape do destructuring) —
   paridade robusta via Eigensystem; reforça que REPORT nomeado supera recipe WL.

### §5.4 Riscos transversais

| risco | mitigação |
|---|---|
| Sintaxe de MATRIZ no REPL (N5–N8) é convenção NOVA (hoje só vetores-listas medidos) | SPIKE parser RED antes de specs finais; alternativas: listas-aninhadas vs comando dedicado por face |
| Colisões de catálogo: nomes novos vs catalog_fns/parser | Todos os 10 nomes propostos medidos como DESCONHECIDOS hoje (repl_probe) — adicionar atomicamente com o guard test_universal_expr cobrando paridade comando↔expressão |
| Goldens: contagens de comandos/catálogo em testes existentes | Novos comandos são ADITIVOS; verificar test_session/test_regressions quanto a contadores fixos antes de merge (checklist da implementação) |
| ROM embed (lição ROM-04) | Todos os pesos `[MEDIR-DEPOIS]`; nenhuma feature propõe máquina nova (costuras sobre differentiate/eigen/solve/limit); medir pós-link por feature conforme size_ledger §14 |
| Simbolismo paramétrico (N4/N8/N9 conditions) | Molde único: Assumptions+ZeroTest+ConditionalUnchecked; NUNCA promoted silencioso de formal a provado (lição I-2 FTC-PARAM) |

### §5.5 Resumo executivo

**10 features especificadas** (N1–N10) + **6 existentes documentadas** (E1–E6) + 9 itens [ADIADO].
Top-5 por valor/viabilidade: **N1** (gradient/jacobian/hessian — S, alavanca máxima), **N2**
(div/curl — S, fecha o par com N1), **N8** (forma quadrática — S-M, alimenta N10 e A1 cap 12),
**N3** (finite_sum+certificate — M, valor escolar/financeiro imediato com GTs WL plenos), **N4**
(SER-RAD — fecha card declarado pela própria casa). N9 recommend-split (N9a agora/N9b depois).
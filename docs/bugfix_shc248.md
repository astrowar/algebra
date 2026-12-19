# bugfix_shc248 — portões de polo das integrais definidas vs polos irracionais algébricos

**Card:** SHC-248 (severity-1, sonoridade). Card original em `docs/TODO.md`, removido nas
sanitizações; descrição reconstruída das auditorias cycle-50/51. Missão desta sessão:
verificar/corrigir, restaurar cobertura perdida, triagem colateral (SHC-209, SHC-213/214).
**Build dedicado:** `C:/dev/algebra/build-shc248` (ctest --timeout 90, saídas em arquivo).

---

## 1. Veredito do probe inicial — O BUG JÁ ESTAVA CORRIGIDO NA ÁRVORE

Probe `evidence/probe_s248.cpp` compilado contra `build-shc248/libsymmath.a`, executado ANTES de
qualquer alteração local (HEAD limpo em `d3d6ba7`). Saída literal:

```
T01 int x/(x^2-2) [-2,2]    -> status=Divergent resolved=no value=null
T02 int x/(x^2-5) [-3,3]    -> status=Divergent resolved=no value=null
C01 int 1/x^2 [-1,1]        -> status=Divergent resolved=no value=null
C02 int (x+1)/x^2 [0,1]     -> status=Divergent resolved=no value=null
C03 int 1/(x^2-1) [-2,0.5]  -> status=Divergent resolved=no value=null
K01 int x/(x^2+2) [0,1]     -> status=Closed resolved=yes value=<non-rational>
K02 int x^-2 [1,2]          -> status=Closed resolved=yes value=1/2
P01 int x/(x^4-7x^2+10) [11/10,23/10] -> status=Other/Missing resolved=no failure=not-supported
M01 int x/(x^4-3x^2+2) [1/2,3/2]      -> status=Other/Missing resolved=no failure=not-supported
P02 int x/(x^2+2) [0,2]               -> status=Closed resolved=yes value=<non-rational>
```

Os gêmeos pinned (`±sqrt(2)`, `±sqrt(5)`) publicam **Divergent**, não mais `Closed 0`.
Evidência git: o alargamento foi aterrado no commit **`d343369` — "fix(calculus): [SHC-248] WIP
CHECKPOINT before machine shutdown — exact interior-pole widening for the definite FTC gate"**
(`git log -S audit_polynomial_base_roots`). O que as sanitizações removeram foi a
**cobertura de teste** associada (os comentários no código referenciam
`tests/calculus_integral_series_test.cpp` com pins `shc248_*`, arquivo que não existe mais).

### Mecanismo presente na árvore (Shape A da auditoria, já implementado)

`src/calculus/integrate.cpp` (~linhas 1547-1780): `root_placement_verdict` decide a colocação de
raízes REAIS da base polinomial em nós `Pow(base, negativo)` sobre o intervalo fechado com aritmética
Rational EXATA (zero floats): borda zero ⇒ polo; troca de sinal nos extremos ⇒ INSIDE via TVI;
grau ≤ 2 ⇒ decisão completa por completação mônica (comparar sqrt(m) com limites racionais vira
comparar m vs t²); grau ≥ 3 sem prova ⇒ `Inconclusive`. Disciplina de removibilidade: se a base
divide o numerador (resto nulo por divisão sintética), oClaims de polo é retido honestamente.
Consumidor em `integrate_definite` (~linha 1814): `proven_pole` entra no roteamento Divergent/PV
existente; `inconclusive` retorna `missing(FailureKind::NotSupported)` — **nunca Closed por omissão**.
Footprint: ~230 LOC (acima da estimativa 80-150 da auditoria, mas já landed e testado por probe).

## 2. RED-first: caracterização e restoration dos pins

Metodologia da casa pede RED primeiro. Medição honesta: **não há mais comportamento errado a
pinar** — o estado de hoje JÁ É o estado pós-fix (§1). A fase "RED characterize" fica satisfeita
pela saída literal acima (o que o binário publica hoje), e a lacuna real — suíte sem os pins —
foi preenchida em `tests/calculus_pole_audit_test.cpp` (+74 linhas, 5 cenários novos):

| cenário | pin |
|---|---|
| `shc248_gemeo_sqrt2_diverge` | ∫₋₂² x/(x²−2) = Divergent, valor nulo |
| `shc248_gemeo_sqrt5_diverge` | ∫₋₃³ x/(x²−5) = Divergent, valor nulo |
| `shc248_grau4_indecidivel_recusa` | x⁴−7x²+10 em [11/10,23/10] (polos ±√2,±√5 internos, extremos MESMO sinal ⇒ indecidível): JAMAIS Closed; ausência estruturada `failure=NotSupported` |
| `shc248_misto_jamais_closed` | x⁴−3x²+2 em [1/2,3/2] (polo racional 1 + √2 internos): nenhuma publicação Closed |
| `shc248_controle_completitude` | x/(x²+2) em [0,2]: continua Closed (sem over-refusal) |

Controles POSITIVOS de polos racionais já existiam e continuam verdes:
`polo_interno_diverge` (∫₋₁¹x⁻²), `polo_na_borda_diverge` (∫₀¹x⁻²), `rostoproduto_com_polo_interno`
(∫₀¹(x+1)/x²), `singularidade_removivel_nao_e_polo` (x²·x⁻²≡1 ⇒ ∫₀¹=1), `sem_polo_fecha_exato`
(∫₁²x⁻²=1/2 exato).

Resultado da suite após reterramento (saída literal):

```
[shc248_gemeo_sqrt2_diverge]
[shc248_gemeo_sqrt5_diverge]
[shc248_grau4_indecidivel_recusa]
[shc248_misto_jamais_closed]
[shc248_controle_completitude]

Verificacoes: 18, falhas: 0
auditoria de polos em integral definida valida
suite_resumo: suites=1 verificacoes=18 falhas=0
```

(antes: 10 verificações / 5 cenários; depois: 18 verificações / 10 cenários.)

## 3. Verificação independente (WolframScript local)

`evidence/verify_shc248.wls` via `"C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe"
-file`, saídas literais relevantes:

```
Integrate::idiv: Integral of x/(-2 + x^2) does not converge on {-2, 2}.     (T01)
Integrate::idiv: Integral of x/(-5 + x^2) does not converge on {-3, 3}.     (T02)
Integrate::idiv: ... does not converge on {11/10, 23/10}.                   (P01)
Integrate::idiv ... (M01 — mensagem suprimida pelo rate-limit do kernel, mesmo idiv)
K01 Integrate[x/(x^2+2),{x,0,2}] = Log[3]/2
K01N numeric = 0.54930614433405484569762261846126285232`20.
```

Todos os casos pinned como divergentes DIVERGEM de fato; o controle closed-form fecha em
Log[3]/2 = ½·ln 3, exatamente a forma que a FTC simbólica publica (F(2)−F(0) = ½ln6 − ½ln2).

## 4. Triage colateral

### 4a. SHC-209 — eigensystem 0x0: CONFIRMADO VIVO, corrigido com recusa nomeada

Probe `evidence/probe_s209.cpp` pré-fix (saída literal, abort cru):

```
0x0 rows=0 cols=0
calling eigensystem(0x0)...
...stl_vector.h:1272: Assertion '__n < this->size()' failed.
exit=127
```

Correção em `src/linalg/eigen.cpp` (+7 linhas): guarda `matrix.rows() == 0 || matrix.cols() == 0`
no topo de `eigensystem()` retornando `unsupported()` (**NotSupported** estruturado).
**Decisão semântica documentada:** matematicamente det(tI − A_vazio) = 1 (produto vazio) não tem
autovalores, então "sucesso com pares vazios" seria defensável; escolheu-se a RECUSA NOMEADA
fail-closed porque a casa não publica êxito de maquinaria que nunca provou nada naquele tamanho, e
consumidores conseguem distinguir "sem autovalores" (pares vazios + None) da recusa.

Pós-fix (saída literal):

```
0x0 rows=0 cols=0
calling eigensystem(0x0)...
returned: pairs=0 failure=1        <- NotSupported, sem abort
calling characteristic_polynomial(0x0, t)...
charpoly returned: null=no
exit=0
```

Colateral medido: `characteristic_polynomial(0x0, t)` retorna o polinômio constante 1 (convenção
det = produto vazio) SEM crash — comportamento convencional correto, intocado (probe curto, sem fix).

### 4b. SHC-213/214 — CONFIRMADOS JÁ CORRIGIDOS, NÃO refitos

Probe `evidence/probe_s213_214.cpp` (saída literal):

```
SHC-213 min x^2*10^-16 @start=1 -> status=converged point[0]=0 value=0
SHC-213 control x^2*10^-10 @start=1 -> status=converged point[0]=0 value=0
SHC-214 max 3-x^2 @start=1, max_evaluations=18 -> status=evaluation-limit failure=3 value=3 (point[0]=0)
```

- SHC-213: a descida coordenada AGORA desce em paisagem de magnitude 10⁻¹⁶ (pré-fix congelava no
  ponto de partida — cf. comentário cycle-43 em `src/numeric/optimize.cpp:102`). Evidência: convergiu.
- SHC-214: a face EvaluationLimit restaura o sinal do problema ORIGINAL (+3, não −3; pré-fix
  publicava −3 — comentário em `src/numeric/optimize.cpp:206-209`). Evidência: value=3 com
  status=evaluation-limit. Os fixes de código existentes foram mantidos como estão.

## 5. Status ctest e deltas

| etapa | comando | resultado | arquivo |
|---|---|---|---|
| baseline (ANTES de qualquer mudança) | `ctest --timeout 90` em build-shc248 | **13/13 Passed** (11.08 s) | `evidence/ctest_baseline.log` |
| pós-fix (pins + SHC-209) | `ctest --timeout 90` em build-shc248 | **13/13 Passed** (14.57 s) | `evidence/ctest_post_fix.log` |

Zero regressões. Deltas de tamanho (prioridade DONO):

- `src/linalg/eigen.cpp`: +7 linhas fonte; objeto `-O2`: text **99008 → 98940 B (−68 B)** — o
  early-return permitiu codegen ligeiramente menor; nenhum新增 caminho quente.
- SHC-248: **0 LOC de código alterado nesta sessão** (alargamento já landado em d343369; o delta
  dele ficou registrado ali: ~230 LOC em integrate.cpp).
- Testes: +74 linhas (`tests/calculus_pole_audit_test.cpp`), +8 verificações na suite calculus.
- Probes de evidência preservados em `evidence/` (não linkados na lib, footprint zero no shipped).

## 6. Estado final

- Working tree: `src/linalg/eigen.cpp` e `tests/calculus_pole_audit_test.cpp` modificados (SEM
  commit, conforme diretriz). Artefatos de evidencia: `evidence/probe_s248.cpp`, `evidence/probe_s209.cpp`,
  `evidence/probe_s213_214.cpp`, `evidence/verify_shc248.wls`, `evidence/ctest_baseline.log`,
  `evidence/ctest_post_fix.log`, `evidence/eigen_pre.o`, `evidence/eigen_post.o`.
- Limitação registrada (herdada do landing, agora PINADA): bases de grau ≥ 3 cujos polos interiores
  não são decidíveis por TVI nem por raízes racionais seguem recusa honesta NotSupported —
  fortalecimento (Sturm/bisseção sobre DensePoly, deflação de raízes racionais) pertence a um card
  follow-up, fora do escopo desta missão.
---

## 7. GRAU GERAL LANDED (card DEC-FUT-01 — apêndice WL, sequência passo 1+2)

**Build dedicado:** `C:/dev/algebra/build-sturm` (ctest --timeout 90, saídas em arquivo). Sem commit.
**Escopo:** fechar a limitação registrada no §6 acima — bases polinomiais de **grau ≥ 3** voltaram a
ser decidíveis quanto à colocação de raízes reais no intervalo fechado, completando a família SHC-248
e destravando o canal PV futuro (passo 3 da sequência DEC-FUT-01 continua FORA desta missão).

### 7.1 Estratégia de isolamento adotada (aritmética Rational pura, zero ponto-flutuante)

A ramificação `default:` (grau ≥ 3) de `root_placement_verdict` (`src/calculus/integrate.cpp`) deixou
de ser `Inconclusive` seco e passou a rodar três provas exatas em sequência:

| rota | mecânica | prova emitida |
|---|---|---|
| (a) deflação | `calc_integ::deflate_rational_roots` — dono único: teorema das raízes racionais + Ruffini sobre `DensePoly` (**novos** export em `integ_detail.hpp/.cpp`, reusando o sondador interno `next_rational_root`/`strip_factor`, sem segunda verdade) | cada raiz racional encontrada é testada por pertinência ao fechado; multiplicidade é irrelevante nessa rota |
| (b) bisseção dicotômica | `dyadic_bracket_scan` (novo, ~25 LOC): refinamento dyadic de `[lo,hi]` até profundidade 4 (orçamento `kBracketBudget = 64` avaliações), procurando nó-zero ou vizinhos de sinais opostos | TVI: giro de sinal ⇒ raiz real PROVADA dentro do semi-intervalo que gira |
| (c) completação mônica | cofator rebaixado a grau ≤ 2 volta ao `quadratic_placement` já landed (comparar m vs t²) | decisão COMPLETA do cofator quadrático |

Determinismo/fail-closed: nada disso usa float, amostragem probabilística ou estimativa. Sem prova em
nenhuma rota ⇒ `Inconclusive` ⇒ recusa nomeada `NotSupported` (nunca `Closed` por omissão — regra de
ouro da casa). Cofactor constante ⇒ `OutsideOrNone` **provado**.

**Fronteira registrada (ausência honesta, agora PINADA):** tangências de **multiplicidade par** dentro
do intervalo não giram sinal e escapam da bisseção (ex.: `(x²−2)²` em `[1,2]`, polo duplo em √2);
cofator de grau alto sob orçamento estourado também fica indeciso. Ambos seguem recusa nomeada.

**Mudança de ORDEM dos gates (necessária, medida):** o gate de sonoridade foi extraído para
`pole_gate_publication()` e passou a rodar ANTES de `verified_primitive`. Motivo medido: um integrando
sem primitiva disponível (quartica irredutível sobre Q) recusava por "sem primitiva", MASCARANDO a
divergência já provável pelos polos irracionais. Divergência é afirmação sobre o INTEGRANDO; a recusa
por falta de primitiva continua existindo para os casos SEM polo. O bloco normativo `[SHC-248]` no
topo dos helpers foi reescrito com `[DEC-FUT-01] GRAU GERAL LANDED` + a fronteira acima.

### 7.2 RED-first e o achado colateral das bordas fracionárias

Probe `evidence/probe_sturm.cpp` (mesma disciplina do `probe_s248`). Saída literal PRÉ-fix, mas com as
bordas construídas pela fábrica `rational(num, den)`:

```
G01 int x/(x^4-7x^2+10) [11/10,23/10] -> status=Other/Missing resolved=no value=null failure=not-supported
G02 int x/(x^4-3x^2+2) [1/2,3/2]      -> status=Other/Missing resolved=no value=null failure=not-supported
G03 int 1/(x^2-2)^2 [1,2]             -> status=Other/Missing resolved=no value=null failure=not-supported
G04 int 1/(x^3-2) [0,2]               -> status=Other/Missing resolved=no value=null failure=not-supported
K01/K02 gemeos -> Divergent ; K03/K04/K05 controles -> Closed (1/2, 1, <não-racional>)
```

**Achado colateral (registrado):** os pins antigos usavam `N(11)/N(10)` como fronteira, que constrói
`Mul(11, 10^-1)` — `try_rational()` NÃO dobra isso, e `integrate_definite` recusava em "limites
simbólicos" ANTES de qualquer gate de polo. Ou seja: `shc248_grau4_indecidivel_recusa` passava pelo
motivo errado. Os pins foram corrigidos para `rational(11, 10)` / `rational(1, 2)` (fábrica pública
exact-rational, mesma convenção dos demais testes da casa) e só então a medição RED ficou honesta.

Saída literal PÓS-fix (mesmo probe):

```
G01 int x/(x^4-7x^2+10) [11/10,23/10] -> status=Divergent resolved=no value=null
G02 int x/(x^4-3x^2+2) [1/2,3/2]      -> status=Divergent resolved=no value=null
G03 int 1/(x^2-2)^2 [1,2]             -> status=Other/Missing resolved=no value=null failure=not-supported   <- fronteira
G04 int 1/(x^3-2) [0,2]               -> status=Divergent resolved=no value=null
K01 int x/(x^2-2) [-2,2]              -> status=Divergent   (não-regressão)
K02 int x/(x^2-5) [-3,3]              -> status=Divergent   (não-regressão)
K03 int x/(x^2+2) [0,2]               -> status=Closed value=<não-racional>   (controle de completude)
K04 int x^-2 [1,2]                    -> status=Closed value=1/2              (controle racional)
K05 int x^2*x^-2 [0,1]                -> status=Closed value=1                (removível: claim retido)
```

**Veredicto do caso grau4: FLIPOU.** `shc248_grau4_indecidivel_recusa` virou
`shc248_grau4_bissecao_polo_interno_diverge` publicando **Divergent** — porque f gira de sinal entre
√2 e √5 dentro de `[11/10, 23/10]` (f(11/10) = 29941/10000 > 0, f(23/10) = 9541/10000 > 0, valores
negativos no meio), logo a TVI PROVA raiz real interna. É exatamente o tratamento uniforme que o WL
dá a todos os polos algébricos reais (DEC-FUT-01 passo 2), sem caso especial por grau.

### 7.3 Pins novos (`tests/calculus_pole_audit_test.cpp`, 20 → 23 verificações)

| cenário | pin | veredicto medido |
|---|---|---|
| `shc248_grau4_bissecao_polo_interno_diverge` | x⁴−7x²+10 em [11/10,23/10] (polos ±√2, ±√5 internos; extremos MESMO sinal) | **Divergent** (era recusa NotSupported) + jamais Closed |
| `shc248_deflacao_quadratica_residual_diverge` | 1/((x−1)(x²−2)) em [6/5,8/5]: raiz racional 1 FORA, √2 DENTRO, extremos mesmo sinal | **Divergent** — exercita deflação (Ruffini) + completação mônica do cofator x²−2 (RED: NotSupported) |
| `shc248_multiplicidade_par_recusa` | 1/(x²−2)² em [1,2]: tangência em √2, sem giro de sinal | ausência estruturada (recusa nomeada); JAMAIS Closed |
| `shc248_misto_jamais_closed` (estreado) | x/(x⁴−3x²+2) em [1/2,3/2] | permanece ausencia-com-motivo + check novo fixando **Divergent** medido |
| gemeos sqrt2/sqrt5, controles racionais/removível/completude | inalterados | verdes (não-regressão) |

### 7.4 Verificação independente (WolframScript local)

`evidence/verify_decfut01.wls` (+ `_b.._e.wls` para os casos cuja mensagem foi suprimida pelo rate-limit
`General::stop` do kernel). Saídas literais relevantes:

```
Integrate::idiv: Integral of -------------- does not converge on {--, --}.   (G01 = 1/(x^4-7x^2+10))
Integrate::idiv: Integral of ------------- does not converge on {-, -}.      (G02 = x/(x^4-3x^2+2))
Integrate::idiv: Integral of ------------------ does not converge on {-, -}. (I01 = 1/((x-1)(x^2-2)))
Integrate::idiv: Integral of ------- does not converge on {0, 2}.            (G04 = 1/(x^3-2))
Integrate::idiv ... {-2, 2} (K01) / {-3, 3} (K02)                            (gemeos confirmados)
Integrate::idiv: Integral of (-2 + x^2)^(-2) does not converge on {1, 2}.    (G03)
C01 Log[3]/2 ; C02 1/2 ; C03 1 ; C04 Pi/4 ; C05 0.54930614433405484569762261846126285232`20.
```

Todos os casos pinados como divergentes DIVERGEM de fato; os controles permanecem EXATOS e casam com
o que a FTC simbólica da casa publica (Log[3]/2 = ½·ln 3 = F(2)−F(0) de x/(x²+2); 1/2 em ∫₁²x⁻²; 1 na
singularidade removível). Sobre G03: o kernel confirma que a integral REALMENTE diverge — a recusa da
casa ali é incompletude honesta sob orçamento declarado, não erro matemático.

### 7.5 Matriz normativa — ZERO literais novos (justificativa)

Nenhum literal canônico nasce nesta missão: a recusa continua saindo pelo canal TIPADO da família
calculus (`IntegrationStatus::Unevaluated` + `FailureKind::NotSupported` via `missing()`, sem campo
`reason`). As quatro linhas `{FailureFamily::Calculus, ..., nullptr}` de `kFailureMatrix`
(`include/symmath/core/failure_matrix.hpp`) cobrem exatamente este caminho e continuam fiéis ao
código — regra 4 do bloco normativo ("famílias com canal tipado NÃO usam literal"). A paridade
runtime↔norma é verificada por `tests/core_failure_matrix_test.cpp`, que segue verde no ctest final;
logo nenhuma linha foi acrescentada (adicionar seria linha aspiracional, vedada pela regra 6).

### 7.6 Deltas medidos

| etapa | comando | resultado | arquivo |
|---|---|---|---|
| baseline (ANTES) | `ctest --timeout 90` em build-sturm | **13/13 Passed** (13.82 s) | `evidence/ctest_sturm_baseline.log` |
| pós-fix final | `ctest --timeout 90` em build-sturm | **13/13 Passed** (13.95 s) | `evidence/ctest_sturm_final.log` |

Zero regressões. Tamanho:

- `src/calculus/integrate.cpp.obj`: text **182656 → 184904 B (+2248 B)** (`evidence/sturm_integrate_pre.o`).
- `src/calculus/integ_detail.cpp.obj`: text **206028 → 209248 B (+3220 B)** (`evidence/sturm_integ_detail_pre.o`)
  — o export `deflate_rational_roots` força emissão fora-de-linha do sondador interno antes inline.
- Total produção: **+5468 B .text**; LOC de código puro adicionado em `src/`: **99** (73 integrate +
  19 integ_detail + 7 header), dentro do orçamento estimado de 80–150 do card. Em `integrate.cpp`
  37 linhas removidas são o bloco de gate MOVIDO (não perdido) para `pole_gate_publication`.
- Testes: `tests/calculus_pole_audit_test.cpp` +65/−16 linhas, +3 verificações (20 → 23).
- Evidência preservada em `evidence/` (fora do shipped): `probe_sturm.cpp`, `probe_sturm2/3/4.cpp`,
  `probe_ast.cpp`, `probe_rat_bounds.cpp`, `libsymmath_pre.a`, `sturm_*_pre.o`,
  `verify_decfut01*.wls|.out`, `probe_sturm_pre_correctbounds.txt`, `probe_sturm_post.txt`.

### 7.7 Próximo passo da sequência DEC-FUT-01 (NÃO feito aqui, por escopo)

Passo (3): canal **PV opt-in** publicando valor exato quando convergente em valor principal
(precedente WL registrado no apêndice: `PrincipalValue -> True` devolve forma exata com radiciais).
Hoje a fatia PV elegível é apenas a recíproca-linear `c/(ax+b)` com polo simples interno; polos
algébricos de grau geral caem em Divergent sem tentativa de PV. Abrir isso exige decisão própria de
API (`IntegrateOptions`) e foi deliberadamente deixado de fora para manter o diff cirúrgico.

---

## 8. CANAL PV OPT-IN LANDED (card DEC-FUT-01 — sequência passo 3)

**Build dedicado:** `C:/dev/algebra/build-pv` (baseline ctest 13/13 ANTES de qualquer edição;
saídas em arquivo por etapa). Sem commit. **Escolha de API documentada:** a missão permitia face
nova (`integrate_definite_pv`) OU campo opcional em options — escolhida a segunda via porque o
campo `IntegrateOptions::principal_value` JÁ EXISTIA (default `false`, semântica antiga "intenção
registrada") e agora ganha DONO: com `true` roteia para a rota larga; com `false` o caminho
antigo permanece BYTE-A-BYTE (medido: probe K01–K05 idênticos pré/pós em `evidence/probe_pv_pre.txt`
vs `evidence/probe_pv_post.txt`). Paridade com WL: opção `PrincipalValue -> True`.

### 8.1 Estratégia de prova de convergência (dono: `calc_integ::pv_definite_route`)

Disparo: gate de polos PROVOU polo interno e o chamador pediu PV explicitamente
(`pole_gate_publication`, integrate.cpp). Nada de nova álgebra polinomial — a rota compõe os donos
já landed: linearidade sobre a soma achatada → `split_improper` (divisão PROVADA por expand) →
`plan_proper_rational`/cover-up G&R 2.102 (raízes RACIONAIS exatas + aritmética Rational pura) →
classificação POR PARCELA elementar A·(x−r)^(-j):

| parcela | veredicto | justificativa |
|---|---|---|
| j = 1, r interno | contribui `A·log(|hi−r|/|lo−r|)` | exclusão LOCAL simétrica cancela os ±log(e) do polo (demonstração telescópica viva no comentário de `principal_value_form`) |
| j = 1, r externo | MESMA fórmula | FTC direta (bases de mesmo sinal lá fora) |
| j ≥ 2 interno, ou r na BORDA | **Divergent PROVADO mesmo-PV** | o cancelamento simétrico mata só o termo log; potências de ordem ≥ 2 explodem como e^(1−j); borda não tem par simétrico |
| cauda quadrática irredutível sobre Q | **Unsupported** (recusa tipada) | GAP v1 registrado abaixo |
| forma fora da família racional-Q | **Unsupported** | ausência honesta |

Publicação: Closed ⇒ `IntegrationStatus::PrincipalValueOnly` + valor EXATO (failure None);
Divergent ⇒ status Divergent (é resultado declarado); Unsupported ⇒ `missing(NotSupported)`.
**NUNCA** aproximação numérica publicada como Closed em lugar de forma exata.

### 8.2 Correção de premissa MEDIDA contra o card

O card sugería "PV só converge quando os polos casam em pares com resíduos opostos". A medição
live DESMENTIU: `Integrate[1/(x-1)+2/(x+1),{x,-2,2},PrincipalValue->True]` = **Log[3]** (resíduos
1 e 2, desiguais — CONVERGE; saída C2 em `evidence/verify_pv_measure.out`). O cancelamento é local por
polo, não global entre polos. O pin `decfut01_pv_residuos_desiguais_fecha` fixa o comportamento
MEDIDO (dump `add(log(1/3),mul(2,log(3)))` ≡ Log[3], diferença com o WL simplifica para 0).
O que de fato quebra a PV é ORDEM ≥ 2 ou polo na borda — pins dedicados, ambos idiv medidos no
kernel (C3 e V6 em `evidence/verify_pv_pins.out`).

### 8.3 Pins RED→GREEN (`tests/calculus_pole_audit_test.cpp`, 23 → 38 verificações)

RED capturado antes de qualquer código (`evidence/probe_pv.cpp` → `evidence/probe_pv_pre.txt`): com o campo
armado em `true` HOJE ele era ignorado — P01/P02/P03 tudo Divergent (flag morta). Pós-fix:

| cenário | caso | veredicto medido |
|---|---|---|
| `decfut01_pv_polos_racionais_internos_fecha` | 1/(x²−1) em [−3,3] (±1 internos simples) | PrincipalValueOnly `add(mul(1/2,log(1/2)),mul(-1/2,log(2)))` ≡ −Log[2] = WL A2 (diferença 0) |
| `decfut01_pv_residuos_desiguais_fecha` | [1/(x−1)+2/(x+1)] em [−2,2] | PrincipalValueOnly ≡ Log[3] = WL C2 |
| `decfut01_pv_improper_parte_inteira_fecha` | x²/(x²−1) em [0,2] | `add(2,mul(-1/2,log(3)))` ≡ 2−Log[3]/2 = WL V3; exercita split_improper + polo interno com razão 1 |
| `decfut01_pv_ordem_dois_exterior_fecha` | [1/(x−1)+1/(x−3)²] em [0,2] | 2/3 EXATO racional = WL V4; exercita FTC de potência exterior j≥2 |
| `decfut01_pv_golden_recusa_nomeada` | 1/(x²−x−1) em [−3,3] (polos golden) | Unevaluated+NotSupported ('pv_exact_form_unsupported'); JAMAIS Divergent nem Closed — flip desde RED (era Divergent) |
| `decfut01_pv_polo_duplo_interno_diverge` | 1/x² em [−1,1] | Divergent mesmo-PV (WL idiv C3) |
| `decfut01_pv_polo_na_borda_diverge` | 1/(x−1) em [1,2] | Divergent (WL idiv V6) |
| `decfut01_pv_default_inalterado` | flag OFF: gemeos/golden/fatia | Divergent/Divergent/PrincipalValueOnly 0 — byte-idêntico pré-card |

Nota sobre o caso (a) sugerido pelo card: `1/(x²−2)` em [−1,1] NÃO fecha nem com PV — os polos
±√2 estão FORAES do intervalo (gate correto: OutsideOrNone provado por completação mônica), mas a
primitiva de 1/(x²−2) exige √2 (fora do motor) ⇒ segue recusa NotSupported por FALTA DE PRIMITIVA
(canal K05 medido, inalterado). É lacuna de primitiva, não de PV — documentada, não pinada como PV.

### 8.4 Limits da forma exata suportada hoje vs gap registrado (honestidade > alcance)

FECHA HOJE (familia completa, aritmética ℚ pura): integrais racionais cujo denominador FATORA em
lineares sobre Q, com TODOS os polos reais internos simples — inclui somas, parte inteira
(imprópria), coeficientes racionais arbitrários e potências exteriores j≥2. GAP registrado
(follow-up card candidato **DEC-FUT-01b**): (1) caudas quadráticas irredutíveis sobre Q com polo
real interno potencial (ex.: 1/((x−1)(x²+1)) sob PV — precisa localização de raízes irracionais +
primitiva L8 ampla); (2) polos algébricos internos IRRACIONAIS com forma exata de radiciais (caso
golden WL `Log[(29−12√5)/11]/√5` — exigiria aritmética de surdos + oráculo que canonicize
(√5)²→5); (3) expoentes negativos NÃO-inteiros internos (permanecem no veredicto antigo). Todos
saem por recusa tipada nomeada — jamais publicação indevida.

### 8.5 Matriz normativa — ZERO literais novos (regra 4)

A recusa do canal PV sai pelo canal TIPADO da família calculus (`IntegrationStatus::Unevaluated` +
`FailureKind::NotSupported` via `missing()`); as linhas `{Calculus, *, nullptr}` de `kFailureMatrix`
cobrem exatamente esse caminho e permanecem fiéis ("famílias com canal tipado NÃO usam literal" —
regra 4; adicionar linha seria aspiracional, vedado pela regra 6). O token descritivo
`pv_exact_form_unsupported` vive em doc-comments/tracing/nomes de pin — não é literal de runtime.
Paridade runtime↔norma verificada por `tests/core_failure_matrix_test.cpp` (verde no ctest final).

### 8.6 Verificação independente (WolframScript 12.3) e deltas

`cards_pv_verify.wls` (cópias em `evidence/verify_pv_pins.out`): V1 −Log[2]; V1eq/V2eq/V3eq = **0**
(as três formas publicadas pela casa são EXATAMENTE iguais às do kernel); V4 2/3; V5/V6 idiv;
V7 golden com Sqrt (recusa nomeada correta — forma fora do alcançe do motor).

| etapa | comando | resultado | arquivo |
|---|---|---|---|
| baseline (ANTES) | `ctest --timeout 90` em build-pv | **13/13 Passed** | `evidence/ctest_pv_baseline.log` |
| pós-fix final | `ctest --timeout 90` em build-pv | **13/13 Passed** (suíte calculus: 38 verificações, 0 falhas) | `evidence/ctest_pv_final.log` |

Tamanho (MinGW Release `-O2`, seção `.text` por objeto via `size`):
- `integ_detail.cpp.obj`: 109320 → 123664 B (**+14344 B**) — dona da rota (`pv_definite_route` +
  helpers + docs-no-objeto de TRACE); probes/evidência preservados em `evidence/` (não linkados).
- `integrate.cpp.obj`: 108640 → 109920 B (**+1280 B**) — fiação do branch opt-in no gate.
- Total produção: **+15624 B .text**; LOC adicionado em `src/`: ~340 linhas (incluindo ~90 de
  doc-comentário PT); `include/` +5; testes +129. Zero regressões; DEC-35 respeitada (nenhum enum
  renumerado; `PvVerdict` é novo e append-only).

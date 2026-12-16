# bugfix_shc248 — portões de polo das integrais definidas vs polos irracionais algébricos

**Card:** SHC-248 (severity-1, sonoridade). Card original em `docs/TODO.md`, removido nas
sanitizações; descrição reconstruída das auditorias cycle-50/51. Missão desta sessão:
verificar/corrigir, restaurar cobertura perdida, triagem colateral (SHC-209, SHC-213/214).
**Build dedicado:** `C:/dev/algebra/build-shc248` (ctest --timeout 90, saídas em arquivo).

---

## 1. Veredito do probe inicial — O BUG JÁ ESTAVA CORRIGIDO NA ÁRVORE

Probe `tmp/probe_s248.cpp` compilado contra `build-shc248/libsymmath.a`, executado ANTES de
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

`tmp/verify_shc248.wls` via `"C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe"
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

Probe `tmp/probe_s209.cpp` pré-fix (saída literal, abort cru):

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

Probe `tmp/probe_s213_214.cpp` (saída literal):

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
| baseline (ANTES de qualquer mudança) | `ctest --timeout 90` em build-shc248 | **13/13 Passed** (11.08 s) | `tmp/ctest_baseline.log` |
| pós-fix (pins + SHC-209) | `ctest --timeout 90` em build-shc248 | **13/13 Passed** (14.57 s) | `tmp/ctest_post_fix.log` |

Zero regressões. Deltas de tamanho (prioridade DONO):

- `src/linalg/eigen.cpp`: +7 linhas fonte; objeto `-O2`: text **99008 → 98940 B (−68 B)** — o
  early-return permitiu codegen ligeiramente menor; nenhum新增 caminho quente.
- SHC-248: **0 LOC de código alterado nesta sessão** (alargamento já landado em d343369; o delta
  dele ficou registrado ali: ~230 LOC em integrate.cpp).
- Testes: +74 linhas (`tests/calculus_pole_audit_test.cpp`), +8 verificações na suite calculus.
- Probes de evidência preservados em `tmp/` (não linkados na lib, footprint zero no shipped).

## 6. Estado final

- Working tree: `src/linalg/eigen.cpp` e `tests/calculus_pole_audit_test.cpp` modificados (SEM
  commit, conforme diretriz). Artefatos de evidencia: `tmp/probe_s248.cpp`, `tmp/probe_s209.cpp`,
  `tmp/probe_s213_214.cpp`, `tmp/verify_shc248.wls`, `tmp/ctest_baseline.log`,
  `tmp/ctest_post_fix.log`, `tmp/eigen_pre.o`, `tmp/eigen_post.o`.
- Limitação registrada (herdada do landing, agora PINADA): bases de grau ≥ 3 cujos polos interiores
  não são decidíveis por TVI nem por raízes racionais seguem recusa honesta NotSupported —
  fortalecimento (Sturm/bisseção sobre DensePoly, deflação de raízes racionais) pertence a um card
  follow-up, fora do escopo desta missão.
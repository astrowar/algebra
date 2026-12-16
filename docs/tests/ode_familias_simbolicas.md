# Domínio `ode_families` — famílias simbólicas de EDO do roadmap §3

Documento da suíte nova `tests/ode_families_contract_test.cpp` (alvo ctest **`math_ode_families`**,
binário `symmath_math_ode_families`, runner local `tests/runner_math_ode_families.cpp`).

Escopo: materializar como **API declarada** as famílias de `docs/roadmap_edo.txt` §3 ("Soluções
simbólicas") que **ainda não existiam** como face pública, com **ausência honesta** onde a prova não
fecha. Superfície: `include/symmath/solver/ode_families.hpp` + `src/solver/ode_families.cpp`.
Referência matemática: `docs/catalog_edos_classicas.md` (§1.3 exata, §1.4 Bernoulli, §1.6 homogênea).

Convenções herdadas: [`tests/CONVENTIONS.md`](../../tests/CONVENTIONS.md) (M1 esperado calculado por
outro meio, M3 recusa é afirmação tipada, A5 status antes de valor) e a rotulagem DIR-2
(`[CONTRACT]` = promessa ao usuário; `[CHARACTERIZATION]` = retrato do estado medido hoje).

---

## 1. Triagem do roadmap §3 → estado real → ação

Medição feita em HEAD (`build-odesym`, MinGW 16.2.0), lendo
`include/symmath/solver/ode_exact.hpp` + `src/solver/ode_exact.cpp` (1341 linhas) e
`src/solver/ode_special.cpp` (869 linhas), e provando cada alegação por sonda própria.

| Família (roadmap §3) | Estado REAL medido | Fronteira (que casos recusam?) | Ação desta entrega |
|---|---|---|---|
| EDO separável `y' = x·y` | **JA-RESOLVIDA** (`OdeClass::Separable`, primitivas provadas `dG/dy≡1/g`, `dF/dx≡f`) | raízes irracionais de `g(y)=0` ficam fora das soluções singulares (gap declarado no próprio header EDO-006.2) | nada (pin de não-regressão na suíte) |
| Linear de 1ª ordem `y'+P y=Q` | **JA-RESOLVIDA** (`FirstOrderLinear`, fator integrante) | coeficientes cuja integral produz `e^{∫p}` não-colapsável: medido que `p = −2/x` **recusa** `NotSupported` (`e^{2 log x}` não dobra em `x²`) | nada (pin) |
| Homogênea `y' = F(y/x)` | **INEXISTENTE** (não havia redução `v=y/x`) | — | **NOVA** `ode_solve_homogeneous` (OAF-002) |
| Exata `M dx + N dy = 0` | **INEXISTENTE** | — | **NOVA** `ode_solve_exact_differential` (OAF-001) |
| Bernoulli `y'+P y = Q y^n` | **INEXISTENTE** | ver §4: regime `n∈{0,1}` publica; regime geral recusa `ResourceLimit` por normalização de Pow aninhado | **NOVA PARCIAL** `ode_solve_bernoulli` (OAF-003) |
| 2ª ordem `ay''+by'+cy=0` / coeficientes constantes | **JA-RESOLVIDA** (`ConstantCoefficients`: equação característica, bases reais/iguais/complexas) | independência da base não é provada máquina ⇒ `SolveStatus::Generic` sempre | nada (pin) |
| Variação de parâmetros | **PARCIAL** (implementada: `solve_nonhomogeneous` + Wronskiano por cofatores) | precisa de primitivas elementares do forçante; para ordem ≥3 com forçante exponencial o alcance é **ZERO** (registrado em `docs/TODO.md` §EDO-009 slice-1) | nada novo; follow-up OAF-006 |
| Transformada de Laplace (IVP) | **INEXISTENTE** — grep por "laplace" em `include/`+`src/` não acha **nenhuma** facility (única ocorrência é comentário do determinante por cofatores) | toda a rota | **FACE DECLARADA** `ode_solve_ivp_laplace` com recusa nomeada (OAF-005) |
| Séries de potências locais | **INEXISTENTE como face de EDO**. Existe `series()/taylor()` em `calculus/series.hpp`, mas isso **expande expressão conhecida**; a recursão de solução não existia | classe declarada estrita: coeficientes **constantes racionais**, ponto ordinal racional, dados iniciais completos | **NOVA** `ode_solve_power_series` (OAF-004) |
| Soluções particulares/gerais + constantes + CI | **JA-RESOLVIDA** (`ode_solve_ivp`: sistema linear exato + RREF; `inconsistent` ≠ ausência) | coeficientes fora de ℚ ⇒ recusa nomeada | nada (pin) |
| Verificação automática por substituição | **JA-RESOLVIDA** (contrato central do núcleo) | — | reusado por todas as faces novas |
| Soluções implícitas | **JA-RESOLVIDA** (`implicit_form`) | — | reusado (exata e homogênea publicam implícitas) |
| Soluções singulares | **PARCIAL** no núcleo (só raízes racionais provadas de `g=0`) | radicais/irracionais fora | estendido na homogênea: `y=v₀·x` só entra se a própria relação é re-provar pela derivada total |
| Riccati / Clairaut / Cauchy-Euler (catálogo §1.5/§1.7/§2.3) | **INEXISTENTES** | — | fora do escopo desta entrega; decisão de prioridade → OAF-007 |

Regra da casa aplicada em toda a tabela: **ausência ≠ palpite**. Onde a prova não fecha, a face
devolve canal nomeado (`FailureKind`) e o doc-comment diz qual é o passo que faltou.

---

## 2. Tabela das suítes

| Nome registrado (`SYM_MATH_REGISTER`) | Arquivo | Alvo ctest | Escopo |
|---|---|---|---|
| `ode_families` | `tests/ode_families_contract_test.cpp` | `math_ode_families` | seis grupos: quatro famílias novas + ausência Laplace + pin de não-regressão |

Seleção: `ctest -R math_ode_families` (registro obrigatório por CTest, decisão do dono 2026-12-16 /
INFRA-TEST-SPEED). Total medido: **68 verificações, 0 falhas** nos dois perfis
(embarcado padrão `SYMMATH_ALLOW_EXCEPTIONS=OFF` e diagnóstico `=ON`), sem warning novo.

### Como o alvo entra na build (APPEND-ONLY)
`CMakeLists.txt` recebeu apenas um bloco no fim: `target_sources(symmath PRIVATE
src/solver/ode_families.cpp)` (não reescreve a lista central de `add_library(symmath)`, zona
compartilhada), `add_executable(symmath_math_ode_families …)`, `add_test(NAME math_ode_families …)`
e `add_dependencies(check …)`. Em `include/symmath/symmath.hpp` foi apenas um `#include` novo no fim
(mesma regra DEC-35 usada pelo irmão `numeric/ode_advanced.hpp`). Nenhum arquivo existente foi
modificado além desses dois apêndices.

---

## 3. Grupos, esperado e porquê

### 3.1 `ode_families/exact_differential` — OAF-001
**Esperado.** `(2x+y)dx + (x−2y)dy = 0` publica a relação implícita `x² + x·y − y² = C#1` com
`residual_verified=true`, `implicit_form=true`, uma única constante fresca e `status=Generic`.
`y dx + x dy = 0` publica `x·y = C#1`. Não-exata (`y dx + x² dy = 0`, pois ∂M/∂y=1 ≠ ∂N/∂x=2x)
recusa `NotSupported` **sem carregar família**. Campos ausentes e as duas variáveis idênticas
recusam `InvalidArgument`.

**Por quê.** A condição de exatidão é a única coisa que autoriza existir potencial; publicá-la como
`NotSupported` transforma a recusa em informação ("sua forma pertence à classe dos fatores
integrantes", que está fora do escopo). O pin de dump é `[CHARACTERIZATION]`: fixa a apresentação
canônica medida, não a matemática — a matemática está no campo `residual_verified`.

**Nota de implementação (achada pela própria prova).** A correção do potencial usa `∂F₀/∂y`, não
`∂F₀/∂x`. A primeira versão usou `∂F₀/∂x` e o portão de resíduo **rejeitou** a publicação
(`ResourceLimit`) — exatamente o comportamento que o contrato pede. Registrado aqui porque é o tipo
de erro silencioso que viraria valor errado sem o oráculo.

### 3.2 `ode_families/homogeneous` — OAF-002
**Esperado.** `F(v)=1+v` (isto é `y' = 1 + y/x`) publica `y/x − log(x) = C#1` como relação em
`(x,y)`, com `residual_verified=true` e a hipótese `x ≠ 0` viajando em `conditions`. `F(v)`
contaminada com `x` ou `y` recusa `InvalidArgument`; `F(v)` ausente também. `F(v)=(v²+1)/(v²+v)`
devolve ausência tipada `[CHARACTERIZATION]` (o oráculo de primitivas não fecha `∫dv/(v²+v)` nessa
forma — espelha o integrador, nunca publica).

**Por quê.** A redução canônica `y=v·x ⇒ dv/(F(v)−v)=dx/x` cai exatamente na classe `Separable` já
landeada; a face **reusa** o núcleo verificado em vez de reimplementar integração. O passo
novo é auditável sem diferenciação total no motor: para a relação `R(x,y)=0` publicada confere-se
`∂R/∂x + F(y/x)·∂R/∂y ≡ 0`, que é precisamente `dR/dx` ao longo de uma solução. As soluções perdidas
pela divisão por `F(v)−v` só entram em `singular` quando cada candidata `y=v₀·x` passa no mesmo teste.

### 3.3 `ode_families/bernoulli` — OAF-003
**Esperado (dois regimes distintos).**
* `n=1`: `y'+y=y` vira `y'+(P−Q)y=0` — identidade de forma, família do núcleo publicada com prova.
* `n=0`: `y'+2y=x` já é `FirstOrderLinear`; prova herdada.
* `n=2` (`y'+y=x·y²`): a redução `z=y^{-1}` fecha **com** prova no núcleo, mas o resíduo da forma
  explícita `y=Z^{1/(1−n)}` **não** canonicaliza a zero ⇒ recusa `ResourceLimit` e família nula.
* Expoente fora de ℚ (`π`) ⇒ `NotSupported`; `P`/`Q` ausentes ⇒ `InvalidArgument`.

**Por quê.** Sem prova não há publicação. A causa da recusa foi isolada por sondas: a árvore do
resíduo carrega `pow(pow(Z,−1),2)` vs `pow(Z,−2)` e `exp(0)` não dobrado (famílias SHC-207/252 do
engine). Medido em **seis** instâncias (`y'=y²`, `y'+2y=2y²`, `y'+y=y²`, `y'−y=xy³`, `y'+y=xy²`,
`y'+y=2xy³`, incluindo expoente `1/2`): nenhuma fecha. Isso é follow-up **OAF-003b**, não defect da
face — a face está correta ao se recusar.

### 3.4 `ode_families/power_series` — OAF-004
**Esperado.** `y''+y=0`, `y(0)=A`, `y'(0)=B`, 6 termos ⇒ corpo `A + Bx − A x²/2! − B x³/3! + A x⁴/4!
+ B x⁵/5!` (= Taylor de `A cos x + B sin x`), `recurrence_verified=true`, `order=2`, `terms=6`,
`truncated_at=6`, e `D₂=−A`, `D₃=−B`, `D₄=A`. Segunda instance `y''+2y'+y=0` com dados racionais dá
`D₂=−1`, `D₃=2`, `D₄=−3` — cruzado manualmente com a solução fechada `(1+x)e^{−x}` (c₄=−1/8 ⇒ D₄=4!·
c₄=−3), ou seja, esperado calculado por **outro meio** (M1). Portões: `terms` fora de
`[1, kOdePowerSeriesMaxTerms=32]`, `initial_data` menor que a ordem, menos de dois coeficientes ⇒
`InvalidArgument`; coeficiente não-racional, líder nulo e ponto de expansão não-racional ⇒
`NotSupported`.

**Por quê.** A recorrência é a própria EDO **derivada nível a nível** avaliada em `x₀`:
`Σ_i p_i·D[i+t] = 0` determina `D[ordem+t]`. Essa deslocância (`t = k − ordem`) é sutil: a versão ingênua
"`D_k = −Σ p_j D_j / p_m` para todo `k`" foi medida e **errada** (repetia `D₂` em todos os níveis);
o portão de verificação independente pegou. A camada de verificação diferencia o corpo publicado `k`
vezes e avalia em `x₀`, comparando com o valor guardado pelo oráculo da casa — logo `recurrence_verified`
afirma algo conferido, não presumido.

### 3.5 `ode_families/laplace_absence` — OAF-005
**Esperado.** Forma válida (`y''+y=x`, CI `y(0)=1, y'(0)=0`) ⇒ `NotSupported`, com
`determined=false`, `inconsistent=false` e `general` nulo. Entrada malformada (ordem < 1, sem
condições, ponto nulo) ⇒ `InvalidArgument` — validação **antes** da recusa de capacidade.

**Por quê.** A rota de Laplace é pedida duas vezes pelos documentos do dono, mas a facility não existe
na casa. Deixar a lacuna na superfície pública com canal nomeado é mais honesto que (a) simular e
publicar valor não provado ou (b) omitir e deixar o usuário supor cobertura. Também mantém distinta a
pergunta "entrada errada" da pergunta "capacidade ausente".

### 3.6 `ode_families/non_regression` — pin das famílias tocadas
**Esperado.** `y''=x` (DirectIntegrate), `y'=x·y` (Separable), `y'+y=x` (FirstOrderLinear) e
`y''+y=0` (ConstantCoefficients) continuam publicando com `residual_verified=true` e as contagens de
constante esperadas; os seis literais de `ode_family_name` estão estáveis, inclusive `unspecified`.

**Por quê.** As faces novas chamam `ode_solve_exact` por dentro (homogênea → Separable; Bernoulli →
FirstOrderLinear). Se uma redução quebrar o vizinho, o valor errado apareceria primeiro aqui — este é o
pin que impede que "reuso" vire regressão silenciosa.

---

## 4. Fronteira medida de Bernoulli (evidência)

| Instância | Redução `z` no núcleo | Resíduo da forma explícita | Saída |
|---|---|---|---|
| `y' + y = x·y²` | provado | não fecha (Pow aninhado) | `ResourceLimit` |
| `y' = y²` | provado | não fecha (`exp(0)` não dobra) | `ResourceLimit` |
| `y' + 2y = 2y²` | provado | não fecha | `ResourceLimit` |
| `y' + y = y²` | provado | não fecha | `ResourceLimit` |
| `y' − y = x·y³` | provado | não fecha | `ResourceLimit` |
| `y' + y = 2x·y³` | provado | não fecha | `ResourceLimit` |
| `y' + y = y^{1/2}` | provado | não fecha | `ResourceLimit` |
| `n = 0` / `n = 1` | (é a própria linear) | — | **publicado** com prova herdada |

Leitura: a limitação está no **motor de normalização** (zona compartilhada engine/algebra), não na
redução. Corrigi-la é trabalho de outra frente → OAF-003b.

---

## 5. Estado da build e rodadas de verificação

Ambiente dedicado deste executor: `C:/dev/algebra/build-odesym` (+ subdiretório `profile-exc` para o
perfil de diagnóstico), toolchain MinGW-w64 GCC 16.2.0, Ninja, `-Wall -Wextra -Wpedantic`.

| Rodada | Comando | Resultado |
|---|---|---|
| baseline ANTES de qualquer mudança | `cmake --build build-odesym` + `ctest --timeout 60` | build verde; **`math_calculus` trava** (ver §6) — pré-existente |
| build completo após a entrega | `cmake --build build-odesym -j20` | verde, zero warning novo |
| suíte nova | `ctest -R math_ode_families --timeout 60` | **Passed** (68 verificações, 0 falhas) |
| portão parcial (sem o alvo travado) | `ctest --timeout 60 -E math_calculus -j12` | **12/12 Passed** |
| perfil de diagnóstico | `profile-exc` com `-DSYMMATH_ALLOW_EXCEPTIONS=ON` | build verde; `math_ode_families` Passed |

Zero regressões atribuíveis a esta entrega: nenhum arquivo existente foi alterado além dos dois
apêndices (`CMakeLists.txt`, `include/symmath/symmath.hpp`).

---

## 6. Fatos de baseline registrados (não são desta entrega)

`ctest -R math_calculus` **trava** (>300 s medidos, sem progresso após o caso
`rostoproduct_com_polo_interno` em `tests/calculus_pole_audit_test.cpp`). Reproduzido com binário
isolado, portanto não é contenção de CPU com outros executores. O arquivo-fonte implicado
(`src/calculus/integrate.cpp`) estava limpo em relação a HEAD no momento da medição, logo o travamento
existe em HEAD. Zona de outro front (family calculus / cards SHC-248..251). Registrado como
informação; nenhuma ação tomada aqui. Há também um warning pré-existente
(`integrate.cpp:1652 unused variable 'shift'`) — mesma zona.

---

## 7. Decisões pendentes para o dono (IDs novos, prefixo `OAF-`)

Colisão verificada por grep em `docs/TODO.md`, `docs/` e no código: nenhum `OAF-*` exists; as séries
vivas ali são `EDO-006/008/009`, `ROAD-003/012`, `SHC-*`, `SR-*`, `SLD-*`, `INFRA-*`.

| ID | Pergunta | Contexto mínimo |
|---|---|---|
| **OAF-001b** | Equações **não-exatas**: entrar como fator integrante na mesma face ou face própria (`ode_solve_linear_factor`)? | hoje `NotSupported` nomeado; a busca de μ(x)/μ(xy) é matemática distinta da exatidão |
| **OAF-002b** | Detecção automática de homogeneidade (`R(t x, t y) ≡ R(x,y)`) a partir de `M dx+N dy`, ou manter só a forma estruturada `F(v)`? | a forma estruturada é a disciplina da casa; detecção ampliaria alcance mas criaria dispatch ambíguo |
| **OAF-003b** | Priorizar a normalização de Pow aninhado / dobra `exp(0)` no motor para destravar a publicação de Bernoulli geral? | 7 instâncias medidas (tabelas §4) recusam por prova não fechada; zona engine/algebra compartilhada |
| **OAF-004b** | Série de potências: ampliar para coeficientes **variáveis** analíticos e ponto ≠ ℚ? Hoje a classe é estrita (Q×Q) e isso está pinado | ampliação exigiria motor de recorrência simbólica nova |
| **OAF-005b** | Construir a facility de transformada de Laplace em `calculus/` (nova superfície) antes de ativar a rota de IVP? | sem ela a face permanece `NotSupported` por design |
| **OAF-006** | Variação de parâmetros ordem ≥3 com forçante exponencial: alcance hoje ZERO (registrado em TODO §EDO-009 slice-1). Sequenciar com essa frente? | minha triagem confirmou o gap; coordenação necessária (mesma zona solver) |
| **OAF-007** | Prioridade das famílias do catálogo ainda inexistentes: Riccati (§1.5), Clairaut (§1.7), Cauchy-Euler (§2.3/§2.4)? | fora do escopo desta entrega; todas exigem método novo, não reuso |
| **OAF-008** | (informativo) `math_calculus` trava em HEAD no caso `rostoproduct_com_polo_interno` — abrir card na frente calculus? | ver §6; nada a fazer nesta zona |

---

## 8. Arquivos entregues

| Arquivo | Natureza |
|---|---|
| `include/symmath/solver/ode_families.hpp` | NOVO — superfície pública das cinco famílias + `ode_family_name` |
| `src/solver/ode_families.cpp` | NOVO — implementação com provas locais e ausências nomeadas |
| `tests/ode_families_contract_test.cpp` | NOVO — seis grupos, 68 verificações |
| `tests/runner_math_ode_families.cpp` | NOVO — entry-point local da família |
| `docs/tests/ode_familias_simbolicas.md` | NOVO — este documento |
| `CMakeLists.txt` | APPEND no fim (fonte via `target_sources` + alvo + `add_test` + deps de `check`) |
| `include/symmath/symmath.hpp` | APPEND no fim (um `#include`) |
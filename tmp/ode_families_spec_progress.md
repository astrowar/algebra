# Famílias de EDO — spec do dono × estado real (FASE 1, read-only)

Registro de progresso da missão "termine de implementar as familias de ODE".
Fase 1 = SOMENTE leitura/pesquisa/probes (nada em build/, src/, include/, tests/, ui/ foi alterado).
Sonda: `tmp/ode_familias_probe.cpp` → saída medida em `tmp/ode_familias_probe_out.txt`.
Tabela adversarial OAS-001 (spec do dono): `tmp/oas001_case_table.md`.

## 1. Matriz spec × estado-existente (medida, não presumida)

| Família (spec) | Estado NO repo hoje | Face concreta | Medido pela sonda |
|---|---|---|---|
| Separable | ✔ resolvido | `OdeClass::Separable` (núcleo EDO-006.2) | verde herdado |
| LinearFirstOrder | ✔ resolvido | `OdeClass::FirstOrderLinear` (+correção e^log LFO05–07) | verde herdado |
| LinearHigherOrder | ✔ parcial | `DirectIntegrate` (ordem n) + `ConstantCoefficients` ordens 2–4 | `y'''=x` (forcing ressonante) ⇒ **NotSupported** — espelha o gap declarado do oráculo (docs/odo_familias.md follow-up #6) |
| ConstantCoefficients | ✔ resolvido | `solve_constant_coefficients` (raizes característica, par conjugado √Δ) | verde herdado; forcing polinomial puro/ressonante é a lacuna medida |
| CauchyEuler | ✔ resolvido (d4a19a9) | equação indicial, raízes reais/compostas/múltiplas | forcante NOT SUPPORTED (documentado) |
| Riccati | ◐ com yp (18d3825) | z=y−yp, w=1/z → linear | SEM yp ⇒ `NotSupported` ✔ confirmado; COM yp RIC03 ⇒ publica com prova ✔ medido |
| Clairaut | ✔ família geral (b20271a) | y=C·x+f(C), residuo estrutural p/ qualquer f | envelope singular omitido honestamente |
| Logistic | ✘ SEM face própria | cobre só via `Autonomous`/`Separable` genéricos | **mediu verde com prova!** y'=y(1−y) ⇒ implícita verificada; fator-x `r` simbólico fecha; K simbólico fecha (`log(y)·...` verificado, residual_verified=1). Falta: RÓTULO nomeado + forma canônica K/(1+C·e^(−rx)) opcional |
| HomogeneousFirstOrder | ✔ já existe (OAF-002) | `ode_solve_homogeneous` F(v), v=y/x | F(v)=1+v ⇒ rela. provada ✔ |
| Lagrange | ✘ recusa nomeada | literal `lagrange` + `NotSupported` ✔ medido | futuro: paramétrica via x(p) |
| VariableCoefficients (genérica) | ◐ velado | hoje: `SpecialODE`/`ParametricCoefficients`/`CauchyEuler` cobriram fatias | sem face "variável genérica"; recusa elegante viável |
| ExactDifferential | ✔ (OAF-001) | `ode_solve_exact_differential` M dx+N dy | verde herdado |
| Bernoulli | ◐ (regimes n=0/1 delegados verdes; n geral ⇒ ResourceLimit medido) | `ode_solve_bernoulli` | n=1 ⇒ publica ✔ medido |
| PowerSeriesLocal | ◐ (OAF-004, truncamento honesto) | `ode_solve_power_series` | coef. fora de Q ⇒ NotSupported (contratual) |
| LaplaceInitialValue | ✘ face-declarada, facility ausente | `ode_solve_ivp_laplace` ⇒ `NotSupported` ✔ medido | spec confirma: migrar semântica p/ OdeMethod quando conveniente |
| Autonomous | ✔ roteamento | Separable fator-x unitário | logística cairá aqui |
| GreenFunction / OrderReduction | ✘ recusas nomeadas | literais estáveis ✔ medidos | fora do escopo imediato |

## 2. Achados estruturais da auditoria (bloqueios de design)

1. **COLISÃO DE NOME `OdeMethod`** — spec item (2) pede `OdeMethod{Unspecified, DirectIntegration, …}`
   para os métodos simbólicos, mas `include/symmath/numeric/ode.hpp:40` JÁ define
   `enum class OdeMethod {Auto, Adams, BDF, …}` (métodos NUMÉRICOS) no MESMO namespace `symmath`,
   e `symmath.hpp` inclui os dois headers ⇒ um segundo `OdeMethod` quebra o build inteiro.
   Opções: (a) `OdeSolutionMethod` no header solver (append-only, recomendado);
   (b) sub-namespace `symmath::symbolic`; (c) reaproveitar documentando equivalência.
   **DECISÃO PENDENTE DO DONO** — registro nesta linha para o VERDE.
2. **`OdeFamily` atual tem 6 valores** (ode_families.hpp:38) e é APPEND-SAFE: adicionar os novos
   nomes ao FIM preserva ordinais/literais existentes (`ode_family_name`).
3. **`OdeClass` (15 valores, ode_exact.hpp:30)** é o enumerador efetivo do núcleo/dispatch
   (`detect_class` quase vazio — só cai DirectIntegrate quando `order>1` + fx). A ENUMERACAO
   AMPLIADA da spec casa melhor como expansão append-only de `OdeFamily` + TABELA DE
   EQUIVALÊNCIA OdeClass↔OdeFamily (ex.: FirstOrderLinear ↔ LinearFirstOrder), em vez de tocar
   `OdeClass` (values são pinados por guard strings/literais ASCII — append-only neles também).
4. **`OdeSupportStatus` e `OdeProblemType` NÃO existem** — aditivos 100% seguros.
5. Dispatch atual: `src/solver/ode_exact.cpp:2135-2163` (cadeia de ifs por classe) + faces irmãs
   em `ode_families.cpp` / `ode_special.cpp`. Ponto único de extensão: essa cadeia + tabela de status.

## 3. Regra de ouro — desenho do OdeSupportStatus

```
enum class OdeSupportStatus { Unsupported, Recognized, Solvable, Solved };
SYMMATH_API const char* ode_support_status_name(OdeSupportStatus);
SYMMATH_API OdeSupportStatus ode_family_support_status(OdeFamily);   // tabela medida por familia
```
Semantica proposta: `Recognized` = classificador reconhece a forma mas a rota pode recusar
(Riccati sem yp ⇒ `Recognized` + motivo; CauchyEuler forcante ⇒ idem); `Solvable` = a rota pública
quando aceita a entrada contratual; `Solved` = só com `residual_verified=true` na publicação.
NUNCA derivar "suportada" de reconhecimento — cada face reporta pelo canal que REALMENTE devolve.

## 4. Plano de commits (FASE 2 — pós VERDE)

- **C1 [ODO-API]** — aditivos públicos: expandir `OdeFamily` (append-only, 16 nomes da spec mapeados
  sobre os 6 atuais + classes do núcleo via equivalência documentada), `OdeSolutionMethod` (nome a
  confirmar pelo dono), `OdeProblemType`, `OdeSupportStatus` + `*_name` + tabela
  `ode_family_support_status`. Literais ASCII novos; nenhum existente muda. RED-first: pins de
  ordenais/ordinais-antigos intactos + literais novos. ctest raiz+ui verdes.
- **C2 [ODO-LOGISTIC]** — família Logistica nomeada (P1): reconhecedor estruturado
  y'=r·y·(1−y/K) com r,K ∈ Q ⇒ publica forma canônica IMPLÍCITA com prova de resíduo (sonda já
  mostra o caminho verde via Autonomous); parâmetros simbólicos ⇒ publicar somente se o oráculo
  fechar (medido: fecha!), senão `Recognized`+ResourceLimit honesto. Corpus REPL novo com GT
  Wolfram (oráculo respondedor). Refusals append-only.
- **C3 [ODO-STATUSES]** — religar o Riccati-sem-yp e Lagrange/etc. ao OdeSupportStatus
  (Riccati ⇒ `Recognized` + motivo "yp ausente"; Lagrange/GreenFunction/OrderReduction ⇒
  `Unsupported` declarativo). Sem mudança de comportamento das rotas — só visibilidade da regra de ouro.
- **C4 [ADIADO ou fatia]** — VariableCoefficients: recomendação = face RECONHECIDA (status
  `Recognized`, recusa nomeada mantida) + registro `[ADIADO]` motivado; Lagrange paramétrico cara
  demais ⇒ `[ADIADO]`. Documentado aqui conforme anti-bloqueio do dono.

Anti-bloqueio: se C2-canônica ou algo de C4 custar caro, publico o estado `Recognized` legítimo e
registro `[ADIADO]` neste arquivo seguindo direto (autorização da spec item anti-bloqueio).
- **C5 [ODO-OAS]** — suíte ctest `math_ode_adversarial` materializando `tmp/oas001_case_table.md`
  na organização §19 (`tests/ode/**` + struct `OdeTestCase`, recusa-correta = resultado esperado).
  Sequência pós-VERDE: C1 → C2(logística) → C3(statuses) → C5 blocos A–G → C4/[ADIADO].

## 5. Guardas respeitadas na Fase 1

- Nenhum rebuild de `build/`; sonda compilada em `tmp/` contra `build/libsymmath.a` existente.
- `git status` limpo fora de `tmp/`; nenhum edit em src/include/tests/ui/docs.
## 6. Execução da Fase 2 (pós-VERDE)

- **C1 [ODO-API]** ✔ commit d6f1734 — enums ortogonais + OdeSupportStatus + tabela declarada +
  medição por chamada + equivalências. Pins 38/38 verdes; ctest raiz 22/22; ui 127/127.
  Nome escolhido p/ métodos simbólicos: `OdeSolutionMethod` (colisão com numeric/ode.hpp documentada;
  aguardando confirmação final do dono — rename barato).
- **C2 [ODO-LOGISTIC]** — face `ode_solve_logistic` implementada: forma canônica EXPLÍCITA
  y=K/(1+C·e^(−r·x)) publicada só com prova de substituição direta; plano B = implícita verificada
  do núcleo; equilíbrios y=0/y=K em `singular` só quando verificados ([OAD-102]); K≡0/r ausente ⇒
  InvalidArgument. Medição: r=1,K=1 ⇒ implícita+{0,1}; r=2,K=3 e par simbólico(r,K) ⇒ EXPLÍCITA
  provada+equilíbrios. Status Logistica ⇒ Solvable.
- **C3 [Riccati degeneradas]** — delegação append-only no dispatch Riccati ANTES da recusa sem-yp:
  q2≡0 ⇒ rota Linear preferida (spec R3); q1≡0 ⇒ rota Separável (caso-resolvível extra natural,
  família PSY07 y'=a+b·y²). ATENÇÃO: dois pins antigos de ode_target_families_test.cpp mudam de canal
  (esperavam recusa em y'=1+y² sem yp) — justificativa escrita na atualização (autorização da spec
  item 4 "considerar casos-resolviveis extra se naturais").
- **C4 [ADIADO]** — VariableCoefficients genérica e Lagrange paramétrico: mantêm recusa nomeada;
  status na tabela = Recognized/Unsupported respectivamente. Motivo: Lagrange exige face paramétrica
  (x(p),ψ(p)) e eliminação Root — dedicação grande sem retorno na prioridade P1-P9 do dono;
  VariableCoefficients genérica colide com a classe SpecialODE já publicada (fatias cobertas:
  Airy/Bessel/paramétrico/Euler). Reconhecido-ainda-nao-Solvable é resultado legítimo (regra de ouro).
  PSY07-tan-path genérico (Riccati não-degenerada sem yp): permanece NotSupported nomeado +
  Recognized na medição por chamada (showcase da regra de ouro, OAS-18).
- **C5 [ODO-OAS]** — suíte math_ode_adversarial registrada (CMake append-only): grupos
  api ✔ / logistic ✔ / riccati · classification · domain · exact pendentes de medição
  (sonda tmp/oas_char_probe.cpp). Blocos caros (LH1 multiplicidade-4 se faltar suporte, envoltória
  Clairaut singular, Frobenius, Delta/Heaviside) seguem a política recognized-not-solved com recusa
  nomeada = aprovação na dimensão correta da matriz (§20).

## 7. Fechamento da Fase 2

- Commits locais (push NÃO autorizado): **d6f1734** C1 · **b9b780e** C2+C3+blocos OAS ·
  **f7c58cb** C4/docs. Gate por grupo: ctest raiz **22/22**, ui **131/131** (estado fresco do
  lote irmão numv-expfold: 6dbbd12+1d339bf), guard strings verde em todos.
- Coordenação com 'numv-expfold': janelas de rebuild avisadas por agent_send; colisão transitória
  (WIP transcendent.cpp + Riccati em voo) resolvida sem conflito de arquivos.
- Suíte math_ode_adversarial: 5 grupos, **79 verificações verdes** (api/logistic/riccati/domain/
  classification-negative). Pendências OAS materializáveis futuras: blocos separable/exact/higher-
  order como pins adicionais quando o dono revisar tmp/oas001_case_table.md.
- Regra de ouro comprovada na API: Riccati-degenerada⇒Solved, Riccati-genérica-sem-yp⇒Recognized,
  Lagrange/Laplace⇒Unsupported, malformada⇒Unsupported — todos pinados.

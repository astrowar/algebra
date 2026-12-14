# Missão DESIGN — Solve Engine completo (SymMath)

> **STATUS (higiene documental):** GO só F1+F2 conforme decisão vinculante — **CONCLUÍDO**;
> report-síntese canônico: `docs/solver_engine_report_fecho.md` (sub-lotes A/TRG-03 `a955f3e`,
> B `884773c`, C `16a2c67`, D `94ce26b`, F1 poly `08a3ce8`, fechamento `cbd34f1`). FASE 3 (exp/log)
> e FASE 4/5 (EDO/GM/Bloco-5) **ADIADAS** por decisão do usuário (linha SOLV-F3/F4/F5 no TODO);
> este plano permanece válido como briefing futuro dessas frentes. Briefings de contrato
> consumados: `docs/solver_engine_prep_f{1,2}.md` (caminhos citados por proveniência em código).

> **Status: DOCUMENTO DE PLANEJAMENTO — read-only no produto.** Nada aqui foi implementado.
> Este doc é o briefing para agentes workers futuros. Regras duras de `docs/mission_rules.md`
> valem integralmente para qualquer worker que executar as fases abaixo (additive-only em
> include/, funções ≤30 linhas preferir ≤15, NO_EXCEPTIONS, sem estado global, manifest+CMake,
> zero escritas git, comandos longos sob `timeout 480`).
> Fonte do escopo: pedido do usuário (estrutura de 5 blocos: polynomial / trigonométrico /
> exponencial-logarítmico / EDOs / general solution manager).

---

## 0. Contexto e restrições estruturais (ler antes de tudo)

### 0.1 Superfície pública existente (o ÚNICO que os workers podem usar/consumir)

`include/symmath/solver/solve.hpp`:
- `SolveMode { Generic, Complete }` — Complete ⇒ conjunto completo **com condições**
  (contrato do header; violação já auditada como SOLV-002).
- `SolveDomain { Complex, Real, Integer }`.
- `SolveStatus { Complete, Generic, BranchLimited, Unknown }`.
- `ClosedFormPolicy { Radicals, RootObjects }`.
- `SolutionSet { solutions: vector<vector<Replacement>>, status, conditions: Assumptions,
  failure: FailureKind }` + `proven_empty()` (Complete ∧ failure=None ∧ vazio ⇒ ausência vira FATO).
- `ReductionResult { statement: Expression booleana (cond_and/or/not/equal), status,
  conditions, failure }` — forma lógica completa (análogo de Reduce).
- Núcleo `solve(equations, unknowns, assumptions, options)` + projeções `solve_values`,
  `reduce_equations`, `find_instance`.

`include/symmath/solver/numeric.hpp` (isolado do núcleo exato):
- `bounded_roots` / `bracketed_root` (bisseção racional → cota **Rigorous**),
  `bounded_roots_outcome` (canal FailureKind+NumericStatus), `definite_integral` (Simpson → **Estimated**),
  `approximation_of`/`to_approximation` (DEC-07=B: BoundKind **jamais promovido**, F10).

`include/symmath/numeric/ode.hpp` — EDO **NUMÉRICA apenas**: `OdeSystem`, `OdeOptions`
(Adams/BDF/RK4…), `OdeSolution` com `Interpolant` (nós racionais + Approximation por valor),
`reached`, StepTooSmall. O header declara explicitamente: EDP e **valor de contorno fora**.

Assunções (`core/assumptions.hpp`): `PredicateKind { Real, Integer, Positive, Nonzero, Greater,
Less, Equal }` com fábricas puras `real()/integer()/positive()/nonzero()/greater()/less()/equal()`,
conjunção imutável, `ConditionPolicy` tri-state. **`Integer(k)` já existe** — a chave para famílias
paramétricas n∈ℤ sem API nova.

Fábricas elementares existentes (`core/expression.hpp`): `sin/cos/tan/exp/log/sqrt/pow`,
`sinh…arctan`, `complex_number`, `constant("pi"/"e"/"i")` (átomo opaco — TRG-03 pendente),
nó `RootOf` (`root_of(p,k)`), `Derivative` com DiffVar (diferenciação formal), `GuardedExpression`
em `algebra/rational.hpp`.

### 0.2 Regra dura de superfície

Regra 1 do mission_rules: **não criar headers públicos novos**; adições **dentro de headers
existentes** já foram prática aceita (precedentes: `derive_vector`, `bounded_roots_outcome`,
`approximation_of`, campos aditivos com default). Qualquer fase abaixo que precisar de declaração
nova **adiciona ao header existente** (preferência: `solver/solve.hpp`) e roda os ctests
`api_docs_inventory`/`api_surface_signatures` + regen dos scripts de superfície. Toda superfície
pública nova exige aprovação humana prévia (seção 7, decisões DEC-S1..S3).

### 0.3 Infra reutilizável confirmada

- `src/internal/poly_canon.hpp`: `canon_rat_functions_equal` (única verdade da normalização
  racional-funcional; oráculo de substituição), canon polinomial com átomos livres.
- Motor de identidades `src/internal/trig_identities.*` + rewrite engine (`engine/rules.*`).
- `cardano_detail` (Cardano/Ferrari/sondagem Ruffini), `solve_detail` (Bhaskara paramétrica SLD-02,
  casus N1/OPCAO_B, deflação, `exact_sqrt`/`signed_sqrt`).
- Numéricos: bisseção racional (Rigorous), Simpson adaptativo (Estimated), RK4/Adams/BDF (ODE),
  `equivalent()` por canonicalização.
- Oráculo de derivação nos testes (F′−f≡0 via `equivalent`) — padrão consagrado p/ verificar EDOs.

### 0.4 Estado de orçamento (tools/module_report.txt, teto 200 KiB/módulo compilado)

| módulo | bytes | kiB | folga |
|---|---|---|---|
| solver-symbolic (solve.cpp, solve_detail.cpp, cardano_detail, numeric.cpp) | 42.272 | 41 | ~159 KiB |
| numeric-methods (ode.cpp, optimize.cpp) | 17.552 | 17 | ~183 KiB |
| canonical-kernel (poly_canon, trig_identities) | 61.840 | 60 | DONO ATIVO: fix-s1-lote |
| calculus-integral-series | 134.864 | 131 | perto do teto — não inflar |

`solve.cpp` tem 560 linhas e `solve_detail.cpp` 470; o gate real é função≤30 linhas, mas o plano
previsivelmente extrai unidades privadas novas (padrão `src/solver/*_detail.{hpp,cpp}` ou
`src/solver/trig_solve.cpp` etc.), registradas em `tools/modules.manifest` **+** `add_library` do
CMakeLists (releitura logo antes da edição — arquivos compartilhados quentes). Se o solver-symbolic
estourar 200 KiB durante as fases, particionar em módulo novo de manifesto (só então).

---

## (a) Inventário ESTADO-ACTUAL por bloco

### Bloco 1 — Polynomial Solver: **MATURIDADE ALTA (≈85%)**

Já resolve (todos com goldens em `tests/modules/solver_solve_test.cpp`):
- Linear: raiz única via `canon_rat_div` exata em ℚ. `closed_set` ⇒ Complete.
- Quadrática: fórmula direta (racionais / radicais canônicos c·√r / par complexo); filtragem por
  domínio Real descarta complexos; **paramétrica SLD-02** (Bhaskara simbólica, lider não-nulo
  estrutural, publica `Nonzero(A)` — SOLV-002/regressão fixada pelo agente fix-solv001);
  **casus N1/OPCAO_B** por sign-do-discriminant sob hypotheses (Greater/Less casando D com zero,
  `Real(coeficientes)`, `Nonzero(A)`) fechando COMPLETO classificado por casus.
- Grau ≥3: sondagem de raízes racionais (divisores de ±coeficiente líder, teto = ResourceLimit
  honesto) + deflação Ruffini; resíduo cúbico Cardano (três-reais-trig, um-real-radicais,
  múltiplas-racionais); quártico bicustrata-aninhada ou Ferrari com resolvente racional quadrada.
- Irredutíveis grau ≥5 / quarticas sem resolvente: enumeração formal completa `root_of(p,k)`,
  k=0..grau−1, sob `ClosedFormPolicy::RootObjects` (domínio não-Real); sob Radicals → Abel-Ruffini
  = `NotSupported` honesto (gap declarado).
- Sistemas: multi-equação univariada fecha por interseção quando TODAS as raízes são racionais
  (avaliação Horner exata). Sistemas lineares multi-incógnita com coeficientes racionais via Gauss
  exato; inconsistência PROVADA ⇒ `closed_set({})` (proven_empty legítimo); posto-deficitário ⇒
  `NotSupported` (famílias paramétricas pedem a forma de Reduce — hoje só projetada em
  `reduce_equations` para casos singulares).

Status honesto vigente: `Unknown` quando parcial por construção (Cardano δ<0 sob Complex = gap D28);
`BranchLimited` para ambiguidade de ramo genuína; `proven_empty()` reservado a Complete+None+vazio.

**Gaps do bloco (verificados em código/TODO):**
1. **SM-1** (docs/TODO.md): `proven_empty==TRUE` enganoso em multiplicidade — x²+2x+1=(x+1)²
   colapsa e o campo sugere "vazio provado" onde há raiz dupla. PENDENTE, classificação final
   aguarda retomada da auditoria profunda do solve (solve_deep_probe SE1–SE5).
2. Classificação REAL de raízes algébricas exige Sturm (SLD-01 pendente; bloqueia Real-completo de
   cúbicos/quárticos paramétricos — hoje caem em Unknown).
3. Domínio `Integer` ⇒ NotSupported total.
4. Sistemas lineares NÃO-racionais / símbolo-livre nas entradas (SLD-05) e famílias paramétricas
   de sistemas (forma Reduce de sistema) ⇒ NotSupported.
5. Equações RACIONAIS (não-polinomiais, ex.: x + 1/x = c): `univariate_coeffs` recusa → hoje
   NotSupported; nenhuma redução numerador/denominador common-denominator antes da factoração.
6. SOLV-001/SOLV-002 (achados da auditoria de soundness): correção a cargo do agente **fix-solv001**
   (idle, missão dedicada). **Gate desta missão: esses commits devem estar dentro antes das fases.**
7. **Linear Solve com coeficientes simbólicos** (VERIFICADO executando por test-cilindro):
   `solve({p = (3/2)·m·xd}, {xd})` ⇒ solutions vazio + `NotSupported` MESMO com
   `assumptions({nonzero(m)})`. É o padrão de isolar velocidade/momentum em TODO fluxo hamiltoniano
   (e das famílias exp/log) — Blocks 1 e 3 dependem dele. Casa com SLD-05; a F1 deve absorver o
   análogo grau-1 da Bhaskara formal: x → c/a sob condition Nonzero(a) publicável.

### Bloco 2 — Trigonometric Solver: **ESTADO = DIAGNÓSTICO PURA (≈5% da meta)**

Existe exatamente UM comportamento (solve.cpp `refusal_solution` + `branch_ambiguous_equation`,
entregue pela DEC-04=B / commit 16a3444): equação `g(x)=c` com g ∈ {sin,cos,tan} aplicada à
incógnita e c livre de x ⇒ `status = BranchLimited`, conjunto VAZIO, sem valores publicados,
failure None (ausência ≠ prova de vazias). Nenhum palpite — correto, mas nada RESOLVE.

Infra adjacente: DEC-04=B entregou ramos ABERTOS via Greater/Less (TRG-02 CONCLUÍDO); motor de
identidades trig condicionado por hypothesis existe (mas EQU-001 `collapse_hit` invertido está sendo
corrigido AGORA por **fix-s1-lote** — dependência dura da Fase 2); `constant("pi")` é átomo opaco
(TRG-03 pendente — aritmética π·k não colapsa, o que ACEITAMOS: família sai simbólica, verificação
é numérica M-host); TRG-04 (`trig_factor`/`function_expand` reais) pendente.

**Não existe:** família paramétrica n∈ℤ; caso sin(c)=sen(a) com args diferentes; cos/tan com
períodos próprios; prova de vaziedade (|c|>1 sob Real); distinção tan (período π, polos) vs sen/cos.

Evidência executada (test-box; pins em tests/modules/cross_domain_test.cpp + DES-09 no TODO):
`solve(sin(k·L)=0,{k})` devolve size=0 + `Unknown` + `NotSupported` — ausência honesta PINADA;
k=nπ/L entra só como valor esperado da verificação independente (nunca hardcode como resposta do
solver). Vizinho já funcional: ∫cos(ax)=sin(ax)/a fecha com frequência simbólica a — a matéria-prima
de integração trig existe; falta a camada solve. **Consequência para a F2:** a verificação numérica
da família precisa de π avaliável (hoje `constant("pi")` é opaco e o caminho Numeric RECUSA amostrar
π — src/numeric/value.cpp:74, DES-11): até DES-11, os goldens simbólicos pinam a FORMA (não o valor
numérico de π) e a verificação M-host usa double-local host como referência, padrão dos testes
físicos já landed.

### Bloco 3 — Exponential/Logarithmic Solver: **INEXISTENTE (0%)**

`exp`/`log` em equação ⇒ recusa do canon polinomial ⇒ `refusal_solution` ⇒ nem Bhaskara nem
diagnóstico trig ⇒ `NotSupported`. Não há raciocínio de injetividade (e^x=c ⇔ x=log c), nem
injeção de domínio (`Positive`), nem casuística de base/expoente. A fábrica `exp()/log()` existe e
o motor de identidades já trata log(a·b), log(exp x)=x etc. CONDICIONALMENTE (transcendentes) —
a matéria-prima algébrica está disponível; falta o roteamento do solve.

Fallback numérico JÁ existe e é honesto: `bounded_roots` (bisseção, Rigorous) amostra e^x−c,
log(x)−c etc. — candidatos a camada auxiliar rotulada, nunca promovida (F10/DEC-07=B).

### Bloco 4 — Differential Equation Solver: **SIMBÓLICO INEXISTENTE; NUMÉRICO REAL**

- Simbólico: ZERO. Não há nó AST de "função-desconhecida-de-t" (x[t] inerte); `solve` não conhece
  derivadas; `Derivative` só existe como resultado de diferenciação formal. Gaps estes CONFIRMADOS
  em voo pelos testes físicos: job do **test-cilindro** (DSolve de hamiltonEquations decomposto em
  integrações manuais ṗ=mg·sinθ → p(t)=mg·t·sinθ, x(t)=⅓g·t²·sinθ porque dsolve simbólico não
  existe) e do **test-box** (ψ''+k²ψ=0 verificado por diferenciação formal; quantização k=nπ/L
  exige families trigêtricas — provavelmente pinado como ausência honesta). Pedidos de agent_send
  para ambos já expedidos (respostas followUp RECEBIDAS e incorporadas nesta revisão):
  - **CILINDRO (lote APPROVED)**: o DSolve foi decomposto em `integrate(m·g·sinθ,t)` +
    `integrate(2p/(3m),t)` com C→0 via substitute codificando as CI — esse padrão
    "pipeline integrate+solve com IC por constante" FUNCIONOU liso e valida na prática a proposta
    F4a; resíduos reconfirmados DIFFERENCIANDO as soluções (`differentiate(pt,t) ≡ mg·sinθ` via
    equivalent). O cilindro é o caso-gatilho oficial da F4.
  - **BOX**: ψ''+k²ψ=0 verificado por diferenciação formal; quantização k=nπ/L pinada como ausência
    honesta do solve (ver Bloco 2); normalização ∫₀ᴸ ψₙ²dx exigiu decompor sen²→(1−cos2·)/2 À MÃO
    antes de integrate fechar com oráculo EXATO — a F4b deve planejar trig_reduce automático no
    integrando + avaliação nos limites tropeçando em sin(2nπ)=0/sin(0)=0 (DES-10: colapso de trig
    em pontos especiais sob hypothesis).
  - Rota alternativa (test-anarmonico): eigensystem só cobre charpoly ≤grau 4 (Abel-Ruffini
    inviabiliza FD fina); DES-08 (autovalores iterativos) desbloquearia rotas hamiltonianas —
    relate junto com F4b se couber no escopo.
- Numérico: `ode.hpp` completo (RK4/Adams/BDF, Interpolant com Approximation por nó, reached,
  StepTooSmall) — pertence à camada Estimated/NumericStatus, jamais Rigorous.
- Condições de contorno/bordas: explicitamente FORA até hoje (declaração do header). O caso-gatilho
  real (partícula-na-caixa: ψ(L)=0 ⇒ sin(kL)=0 ⇒ k=nπ/L) **depende do Bloco 2** — sequência
  obrigatória F2 → F4-BVP.

### Bloco 5 — General Solution Manager: **PEÇAS EXISTEM SEM DONO (≈30%)**

Existem: `SolutionSet.conditions` (Assumptions), `ReductionResult` (statement booleano),
`SolveMode::Complete` exigindo condições, `Generic` para espaço genérico, `GuardedExpression`,
`ConditionPolicy`. Existe precedente de publicação de condições (MAT-03/DEC-05=C, COR-05 phase 1).

**Não existe:** composição entre famílias (união de soluções polinomiais ∪ famílias trig sob
casus), registro de parâmetros livres (C, k, n) com escopo/quantificador, agregação de restrições
de validade (domínios de log, denominadores ≠ 0, signs de discriminante, polos de tan), nem uma
entidade que combine saída de solve + integrate + apply de condições iniciais num objeto coerente.
Hoje o "manager" é ad-hoc por consumer (ex.: teste físico de cilindro faz a composition à mão).
Evidência concreta (test-cilindro): `integrate` publica constante NAMED "C" como símbolo comum —
**duas integrais no mesmo sistema COLIDEM** (duas C's idênticas; indexed C[1] sem representação);
o fluxo só funcionou porque cada integral fez C→0 antes da próxima. Logo, o registry de parâmetros
livres da F5 é PRÉ-REQUISITO para sistemas multi-integral, não luxo. Sugestão de contrato do próprio
worker: Manager devolve família paramétrica COM condições avaliáveis (canal IC estruturado).

**Dependência dura:** SM-1 precisa ser resolvido ANTES — o manager vai construir semantics sobre
`proven_empty()`, e enquanto "vazio provado" for mentiroso em multiplicidade, toda composição herda
o bug. Além disso o canal nonzero da DEC-05 (COR-05 overload, marcado EXECUTÁVEL) deve existir para
que condições de validity viajem entre blocos.

---

## (b) Faseamento proposto

Ordem = dependências técnicas + mapa de conflito (§e). Estimativas em LOC de src/include/testes
e KiB compilados; cada fase termina com portões completos + ciclo revisao-redundancia→mantenedor.

### FASE 0 — Pré-condições (NÃO são worker desta missão; são gates externos)

| item | dono atual | por quê bloqueia |
|---|---|---|
| fix-s1-lote (EQU-001 collapse_hit trig + permutações; CAL-001) | agente ativo | F2 depende do motor de identidades sonoro (famílias trig validam via equivalent) |
| fix-solv001 (SOLV-001 b-ausente; SOLV-002 complete-sem-condições) | agente idle dedicado | F1/F5 constroem sobre solve_detail/solve.cpp; contraditórios se rodarem em paralelo |
| Retomada auditoria profunda solve (solve_deep_probe SE1–SE5) + decisão **SM-1** | auditoria-soundness + decisão humana | F5 depende da semântica correta de proven_empty; F1 pinna regressão pós-decisão |
| COR-05 (canal nonzero downstream, DEC-05=C fase 1) | fila autopiloto-todo | cadeia registrada: DEC-05 → DEC-09(A) → DEC-11(A); F3/F5 usam Nonzero viajante |
| Decisões humanas DEC-S1..S3 (seção 7) | usuário | veículos de superfície das F2/F3/F4 |

Produção desta missão: este documento. Execução só após ack do orquestrador (go/no-go humano).

### FASE 1 — Polynomial: fechar contrato + consolidação (Bloco 1)

Alvo: cobertura 100% do contrato DECLARADO + catálogos dourados por sub-família; SM-1 corrigido
conforme a decisão da auditoria (executada POR quem ganhar a retomada — esta fase consome).
Escopo técnico adicional (baixo risco, dentro de signatures existentes):
1. **Equações racionais simples**: antes de recusar no canon, tentar `together` + igualdade de
   numutores quando denominator ≠ 0 é publicável via conditions (reuse `collect_poles`-like +
   `nonzero(denom)` — padrão anti-SOLV-003: coletar domínios, nunca hardcode).
2. Interseção multi-equação estendida a radicais via substituição+canonicalização (opcional, só
   se barato sobre `canon_rat_functions_equal`; senão gap documentado).
Arquivos-alvo: `src/solver/solve.cpp`, `src/solver/solve_detail.cpp`, possível extração
`src/solver/rational_reduce.{hpp,cpp}` (privada, MESMO módulo solver-symbolic).
Budget estimado: +~250 LOC ≈ +8–12 KiB (folga confortável). Testes: cenários nomeados em
`tests/modules/solver_solve_test.cpp`.

### FASE 2 — Trigonométrico: famílias completas (Bloco 2) ← DECISÃO DEC-S1

Nova unidade privada `src/solver/trig_solve.{hpp,cpp}` (registration manifest+CMake; module
solver-symbolic). Comportamento interno do `solve()` substitui hoje o diagnóstico puro:
- Reconhecer somas lineares de trig (sen/cos/tan de afins) —apenas na primeira sub-fase `f(ax+b)=c` mono-termo;
  combinações (a·sen+ b·cos) ficam para sub-fase 2b (forma R·sen(ax+φ)).
- Publicar FAMÍLIA paramétrica: um Replacement por gerador com parâmetro inteiro livre k (símbolo
  reservado `k`, condition `integer(k)`), exemplo sen: x → arcsin(c)+2·pi·k e x → pi−arcsin(c)+2·pi·k;
  status **Complete** SOMENTE com as condições de completude publicadas (domain Real ⇒ |c|≤1 via
  Greater/Less; c fora ⇒ `proven_empty` legítimo); fora das hypotheses ⇒ mantém `BranchLimited`
  vazio (não degradar o contrato DEC-04=B — additive behavior gated por availability of hypotheses,
  exatamente como N1/OPCAO_B fez com a Bhaskara).
- tan: período π + exclusão de polos implícita em conditions; cos: par ± com período 2π.
- arg não-mono (sin(x)=sen(2x)): casuística racional-dependente (k∈ℚ vs símbolo) — seção (c).
Budget: +~400 LOC ≈ +15–25 KiB. Se solver-symbolic passar de 200 KiB ⇒ novo módulo de manifesto
(`solver-trig`), decisão no próprio PR via medição module_budget.sh.

### FASE 3 — Exponencial/Logarítmico (Bloco 3) ← DECISÃO DEC-S2

Unidade privada `src/solver/exp_solve.{hpp,cpp}`, mesmo padrão de gating da Fase 2:
- Injetividade: exp(a)=exp(b) ⇔ a=b (sempre, Real); log injetivo sob `positive`.
- Formas: `exp(ax+b)=c` → x=(log c − b)/a sob `positive(c)` ∧ `nonzero(a)`; `log(ax+b)=c` →
  ax+b=exp(c) sob `positive(ax+b)`; `a^x=c` → log(c)/log(a) sob positive(a)∧nonzero(a−1)∧positive(c)
  (base 1 = CASUS separada: 1^x=1 Generic-infinito; 1^x=c≠1 proven_empty).
- Casuística expoente Possivelmente-nulo (GAP-01/DEC-09=A): `x^n=c` exige `nonzero(n)` antes de
  nth-root; n=0 vira casus publicado, nunca silenciado.
- Fallback numérico rotulado: integração opcional com `bounded_roots_outcome` como evidência
  auxiliar APENAS em testes (BoundKind respeitado; jamais promovido).
Budget: +~350 LOC ≈ +12–20 KiB.

### FASE 4 — EDO simbólica (Bloco 4) ← DECISÃO DEC-S3; depende de F1+F2

Dois degraus:
- **4a (independente):** EDOs de 1ª ordem separáveis/lineares com CI: y′=a·y+b → y=(y₀−b/a)e^{a(t−t₀)}
  +b/a, resolvida como *pipeline* solve+simplify+substitute usando integrate existente — sem nó novo
  na AST: a equação chega como expressão em y(t) via convenção de teste/consumer OR como sistema
  algébrico reduzido. Superfície mínima proposta (DEC-S3): função aditiva `solve_ode(equations,
  unknown_functions, variable, conditions)` em `solver/solve.hpp` (OU sem surface nova: documentar
  pattern pipeline helper interno + examples — alternativa mais conservadora, recomendada primeiro).
  Verificação: oráculo de derivação (derivar candidato e provar F′−f≡0 via equivalent) — padrão
  test-box; a decomposição do cilindro (integrate→C→0→próxima integral→reconfirmar derivando)
  VALIDOU este pipeline na prática e é o teste de aceitação da 4a.
- **4b (depende de F2):** problemas de valor de CONTORNO com autovalores: ψ″+k²ψ=0 + ψ(0)=ψ(L)=0 →
  k=nπ/L (família trig, DES-09) + energia E_n. Pré-requisitos auxiliares do test-box: DES-10
  (colapso sin(2nπ)/sin(0) sob hypothesis para avaliação nos limites) e trig_reduce automático no
  integrando (normalização ∫ψₙ²=1). Escopo estreito proposital (caso-gatilho real dos testes
  físicos). Numérica permanece a de ode.hpp (Estimated); rota de autovalores iterativos (DES-08,
  reportada pelo test-anarmonico) citada como extensão opcional.
Budget: 4a +~250 LOC; 4b +~200 LOC. Módulos: solver-symbolic + consumo de calculus (integrate)
SEM editar integ_detail (dono INT-02/03).

### FASE 5 — General Solution Manager (Bloco 5); depende de F0(SM-1,COR-05)+F2+F3

Entidade interna `src/solver/solution_manager.{hpp,cpp}` (privada):
- Combinação: união/interseção de SolutionSets de domínios distintos (polynomial ∪ trig sob casus);
- Registro de parâmetros livres (k,n,C): nomes reservados, escopo por solução, detecção de colisão
  com símbolos do problema;
- Agregação de restrições de validade: merge de `conditions` (domains nonzero/positive/Greater-Less)
  + exportação para `ReductionResult.statement` (cond_and/cond_or) — hoje `build_statement` só
  cobre disjunção de roots; generalizar para statements com parâmetros;
- Apply de condições (IC/BC) sobre famílias: substitute k/k₀ → discretiza família, mantendo condição.
Superfície pública: preferência ZERO (tudo interno consumed pelas Fases 2–4); projection aditiva
somente se medição mostrar necessidade (decisão humana).
Budget: +~400 LOC ≈ +15 KiB.

**Ordem de execução resumida:** F0 gates → F1 → F2 → F3 → F4a → F4b → F5.
F1 e F3 podem paralelizar APÓS F2 iniciar (arquivos disjuntos: solve.cpp vs exp_solve.cpp novo);
F4a pode andar com F3 se nenhum tocar solve.cpp simultaneamente (regra 9: checar WIP antes).

---

## (c) CONTRATO DE CADA FAMÍLIA + exemplos dourados

Princípios transversais (herdados e obligatórios):
1. **Complete ⇒ argumento de completude visível**: `conditions` cobrem todo caso degenerado
   (contrato do header + SOLV-002). Sem hipótese ⇒ Generic/Unknown/BranchLimited conforme dobra.
2. **Famílias trig expõem parâmetro n∈ℤ COM condição** `integer(k)`; substituição k→inteiro concreto
   deve devolver solução verificável; `proven_empty` só com domínio+limites provados.
3. **Estimated nunca Rigorous** (F10/DEC-07=B): resultados numéricos auxiliares carregam BoundKind
   original; V-scan é EVIDÊNCIA em teste, jamais status do motor.
4. Ausência > palpite em toda dobra; recusa estruturada com FailureKind explícito.
5. Determinismo: ordem canônica de saídas (gerador principal primeiro, depois ±/períodos).
6. **Armadilha de construção de forma esperada (verificada por test-cilindro)**: `equivalent()`
   prova identidade forte em produtos/somas com cancelamento cruzado, mas NÃO distribui potências
   sobre produto em denominadores isolados — `2p·(3m)⁻¹ ≢ (2/3)·p·m⁻¹` (falha!), embora cancele
   quando há fatores comuns no numerador. Goldens devem construir a forma esperada com estrutura
   idêntica ao LHS ou recorrer à amostragem numérica — regra para contract-testing dos Blocos 1–3.
7. **Fronteira avaliativa (D29 visível)**: `evaluate_numeric` reduz racionais EXATOS e só avalia
   trig/log em nós `approximate(Numeric)` explícitos — não é um avaliador; pins M-host montam os
   nós approximate consumer-side (convenção usada nos testes físicos landed).

### Família POLY (F1) — exemplos dourados

| entrada | esperado | verificação |
|---|---|---|
| 2x−6=0 | {x→3}, Complete, conditions=∅ | exato |
| x²−5=0 | {±√5} canônico (ALG-03), Complete | substituição exata |
| x²+z−4=0 (z símbolo) | ±√(4−z), Complete + Nonzero(lider) | regressão SOLV-001 (audit) |
| x³−x²−4x+4 | deflação Ruffini {−2? …} catálogo old C-series | exato+subst |
| x⁴−4x²+2 | ±√(2±√2) aninhado | exato |
| x⁵−x−1 (Radicals) | NotSupported honesto | pin ausência |
| x⁵−x−1 (RootObjects) | root_of(p,k) k=0..4 enumeração COMPLETA | contagem=grau |
| x²+2x+1 | pós-SM-1: {x→−1} Complete e proven_empty()==false | REGRESSÃO SM-1 (red→green pós-decisão) |
| x+1/x=2 | x→1 + condition nonzero(x) (F1 novo) | subst + dom |
| Sistema x+y=3,x−y=1 | {x→2,y→1} Complete via Gauss | exato |
| Sistema inconsistente | proven_empty()==true (PROVA de Gauss) | manter golden atual |

### Família TRIG (F2) — DEC-04=B governa; pegadinhas incluídas

| entrada (+hypotheses) | esperado | pegadinha coberta |
|---|---|---|
| sin(x)=1/2, domain Real | Complete: {arcsin(½)+2πk, π−arcsin(½)+2πk}, cond integer(k)∧(−1≤c≤1) | dois geradores, NÃO só arcsin |
| sin(x)=2, domain Real | **proven_empty()==true** Complete | |c|>1 provado ≠ BranchLimited |
| sin(x)=c sem hypotheses | BranchLimited vazio (COMPORTAMENTO HOJE preservado) | não publicar família sem domínio Real+cotado |
| cos(x)=0 | Complete: {π/2+πk, −π/2+πk} (ou forma única com shift) | polo/tan distinto |
| tan(x)=1 | {π/4+πk} período π | confusão com período 2π |
| sin(x)=sin(2x) | sub-fase 2b: k=2 racionalmente-dependente — soluções x=nπ (via identidade) + casus isolados; k símbolo livre ⇒ ausência honesta (Generic/NotSupported) com razão publicada | **racional-dependência**: se k∈ℚ é decidido, a estrutura das soluções MUDA (isoladas vs família) |
| sin(x)=sin(kx), k=2 | soluções isoladas x=nπ (tan identidade) + casus | rational-dependent trap classic |
| sen/cos de afim: sin(2x−π/3)=0 | x=π/6+πk/2 | escala do argumento divide período |
| sin(k·L)=0 (k incógnita, L símbolo) | Complete: k=nπ/L família integer(n) sob Real(L)∧nonzero(L) — HOJE Unknown/NotSupported pinado pelo test-box; DES-09 casa | caso-gatilho real da quantização; nunca hardcode como resposta |
| sin(x)=c + interval hypothesis (DEC-04=B abertos) | ramo único quando intervalo força | usa Greater/Less já existentes |

Verificação porgolden: substituir x→(gerador[k→n]) em pontos concretos n∈{−2,0,1} e avaliar
numericamente contra std::sin/cos do host, tol 1e-10 (M-host duplo padrão do repo).

### Família EXP/LOG (F3) — pegadinhas

| entrada | esperado | pegadinha |
|---|---|---|
| exp(x)=e² | x→2 | injetividade sempre-ok (Complex-injectivo restrito a faixa; manter Real-first honesto) |
| exp(x)=c, positive(c) | x→log(c), Complete+condition | sem positive ⇒ ausência honesta (log de negativo em Real) |
| log(x)=3 | x→exp(3) + condition published implicitamente satisfeita (exp>0 automático? se não decidível ⇒ publicar positive requirement) | **domínio log**: recíproca exige x>0 |
| log(x)=log(y), x símbolo desconhecido | x→y sob positive | DEC-09 coerência: sem hypothesis ⇒ não colapsa |
| a^x=2, a símbolo | x→log(2)/log(a) + positive(a)∧nonzero(a−1) | **base 1**: nonzero(a−1) evita divisão por log(1)=0 |
| 1^x=1 | Generic (infinito) — nunca lista fabricada | casus degenerado publicado |
| 1^x=c≠1 | proven_empty | dual do anterior |
| x^n=4 | n≥1/n≠0: casus; n símbolo ⇒ nonzero(n) exigido ANTES da nth-root | **expoente possivelmente-nulo** (GAP-01/DEC-09=A) |
| x^x=2 | ausência honesta tipada | fora da dobra Lambert — documentar, não forçar |

Fallback auxiliar (somente teste): `bounded_roots([exp(x)-2],{x})` ⇒ bracket Rational contendo 2·log-base-e; comparar midpoint vs ln2 host 1e-10 — rotulado estimatório quando Simpson.

### Família ODE (F4) — oráculo de derivação obrigatório

| entrada | esperado | verificação independente |
|---|---|---|
| y′=2y, y(0)=3 | y→3·exp(2t) | derivar: y′−2y≡0 via equivalent (oráculo F′−f≡0) + pin t=0 → 3 exato |
| y′=ay+b, a≠0 | y→(y₀+b/a)exp(a t)−b/a + Nonzero(a) | oráculo + subst IC |
| ẋ=2p/(3m), ṗ=mg·sinθ, ICs 0 (cilindro) | p=mg t sinθ; x=⅓g t² sinθ | caso-gatilho real do test-cilindro; oráculo por componente |
| ψ″+k²ψ=0, ψ(0)=0, ψ(L)=0 (box) | k=nπ/L, ψ=A sin(nπx/L) family | depende F2; energy E_n=n²π²ħ²/(2mL²) conferido à mão (job test-box) |
| y′=−1/y², IVP perto de singularidade | numérica: StepTooSmall/reached parcial (ode.hpp) | pin comportamento já existente (Estimated) |

Todas as EDO simbólicas devolvem ALÉM disso a gestão da constante de integração: C livre visível ou fixado por
CI — DEC-S3 decide se `solve_ode` expõe `free_constants`.

### Manager (F5) — contratos

- Composição: `union(poly_solution, trig_family_under_casus)` ⇒ statement cond_or com guards por casus;
- Parâmetro livre: nunca vaza entre ramos (rename/rescope determinístico);
- Validity aggregate: `nonzero(denom₁) ∧ positive(arg₂) ∧ integer(k) ∧ …` exportado em
  ReductionResult.statement — consumível por humanos e por testes;
- proven_empty composto: soa válido somente se TODOS os ramos provaram vazio (SM-1 resolvido é pré-requisito).

---

## (d) Testes por fase (goldens novos + regressões; red→green pinado por fase)

Padrão do repo: cenários nomeados em binários existentes (`tests/modules/solver_solve_test.cpp`,
`numeric_solver_test.cpp`, `physics_scenarios_test.cpp`), harness `scenario/check/EXPECT_REJECT`,
tolerâncias explícitas (exato=igualdade estrutural; decimal/trig 1e-10; complexo 1e-6).

- **F1**: catálogo polynomials acima (~20 goldens). RED→GREEN: cada golden de lacuna (eq. racional,
  interseção-radical) escrito ANTES da implementação falhando; regressões SM-1/SOLV-001/002 citando
  "auditoria soundness failures.jsonl". Fontes: algebra_old expression_solve_tests.cpp (C1–C9),
  test_conformance_plan §1.13/1.14.
- **F2**: tabela trig acima (~25 goldens incluindo 3 pegadinhas obrigatórias: sin=sin(kx) racional,
  |c|>1 vazio-provado, BranchLimited-preservado-sem-hypotheses). Red→green: BranchLimited hoje ⇒
  green pós-F2 SOMENTE com hypotheses; sem hypotheses continua BranchLimited (golden NEGATIVO que
  prova não-regressão do contrato DEC-04=B). Cross-check numérico M-host para cada gerador.
- **F3**: tabela exp/log (~20 goldens; pegadinhas: base-1, log-domain, expoente-nulo GAP-01).
  Red→green idem. Fallback numérico como cenário separado rotulado `numeric-evidence`.
- **F4**: oráculo de derivação por caso (auto-verificável, sem lookup); casos-gatilho físicos reais
  vindos de test-cilindro/test-box (importar os gaps map deles — agent_send followUp enviado);
  BVP só após green de F2 (sequência pinada).
- **F5**: goldens de composição/statement (statement booleano comparado estruturalmente + avaliação
  de modelo pequeno por atribuição); regressão: proved-empty-compose não pode mentir (teste negativo
  pós-SM-1).
- Cada fase: suíte inteira do build-dir 100%, `function_length.py --check`, `module_budget.sh
  --check build-embed`, compilação NO_EXCEPTIONS limpa (-Wall -Wextra -Wpedantic).

Fontes douradas primárias: `C:/dev/algebra_old` (FORMULA_MANIPULATION_TEST_MATRIX.csv ids,
algebra/tests/*, INVERSE_TRIG_VALIDATION.md); G&R tables para formas transcendentais.

---

## (e) Mapa de conflito / agenda com frentes pendentes

| frente | estado | interação com esta missão | ação |
|---|---|---|---|
| fix-s1-lote (EQU-001 trig collapse_hit; CAL-001) | **ATIVO agora** | F2 depende do motor de identidades corrigido | NON-BLOCKING p/ este doc; BLOCKING p/ execução de F2. Reconfirmar hash antes de spawn de F2 |
| auditoria profunda solve (retomada SE1–SE5 via tools/audit/solve_deep_probe.cpp) + SM-1 | retomada programada pelo orquestrador logo após fix-s1-lote | dona da classificação SM-1; minha F1/F5 consomem o veredito | COORDENAR donos: worker F1/F5 só toca solve.cpp/solve_detail.cpp APÓS commits da retomada; regra 9 (checar git diff/WIP antes de editar) |
| fix-solv001 (SOLV-001/002) | idle, missão pronta p/ disparo | mexe em solve_detail.cpp:267/393 + parametric_refusal_set | disparar ANTES de F1; F1 herda tree verde |
| DEC-05 canal nonzero (COR-05 overload) | EXECUTÁVEL na fila | cadeia DEC-05→DEC-09(A)→DEC-11(A); F3/F5 precisam Nonzero viajante | agendar COR-05 antes de F3 |
| DEC-04=B | CONCLUÍDO (TRG-02) | GOVERNA F2: ramos abertos via Greater/Less | respeito absoluto: BranchLimited-preservado sem hypothesis é golden negativo |
| TRG-03 (π especial) / TRG-04 (trig_factor) | PENDENTE | F2 funciona com π opaco (família simbólica + verif. numérica) | não-bloqueante; nota no header da F2 |
| INT-02/INT-03 (parciais) | outros donos | F4a consome integrate SEM editar integ_detail | proibição escrita no brief do worker F4 |
| otimizacao-tamanho / lto-missao | idle | podem particionar módulos/medições | releitura de modules.manifest+CMakeLists antes de registrar arquivos novos (âncoras estáveis) |
| test-cilindro / test-box | CONCLUÍDOS (APPROVED; commit em curso via mantenedor) | mapas de gaps reais p/ F1/F2/F4/F5 — RECEBIDOS e incorporados | gap map aplicado nesta revisão: Bloco 1 gap #7, Bloco 2 evidência sin(kL)=0 + DES-09/11, Bloco 4 padrão-decomposição + cilindro-gatilho + DES-10/08, Bloco 5 colisão-C, princípios 6–7 (§c). Workers F1–F5 citam os pins em tests/modules/{physics_scenarios,cross_domain_test}.cpp |
| DES-09/10/11 (novas no TODO, do test-box) | registradas com pins red/honestos | DES-09 = famílias trig n∈ℤ É a F2; DES-10 (sin(0)/cos(0) sob hypothesis) afeta goldens F2 + limites F4b; DES-11 (π avaliável no Numeric) afeta verificação da F2 | não duplicar IDs: worker F2 consome/entrega DES-09; DES-10/11 listados como pré-requisitos auxiliares na F0 |
| autopiloto-todo | permanente | pode despachar itens que tocam solve.cpp | coordenação via orquestrador; prioridade desta missão sobre duplicatas |

Regra geral anti-conflito: cada worker-da-missão verifica `git status`/diff dos alvos antes
de escrever; ZERO escritas git por agentes desta missão (mantenedor-docs comita); ciclo revisao-redundancia→ack serial.
de escrever; ZERO escritas git por agentes desta missão (mantenedor-docs comita); ciclo revisao-redundancia→ack serial.

---

## (f) Verificação independente por fase (oráculos)

1. **Substituição na equação ORIGINAL para TODAS as raíze**s — universal às F1–F3: para cada
   solution devolvida, `canon_rat_functions_equal(lhs|subst, rhs|subst)` OU equivalência sob as
   conditions publicadas; radicais via forma canônica; complexos via parts+ℚ(i) (tol 1e-6 se double).
   Este verifier é um helper de teste reutilizável (um por arquivo de teste, padrão casa).
2. **Oráculo de derivação** (F′−f≡0) para F4: diferencial o candidato e prove identicamente zero
   contra a EDO — padrão já consagrado nos testes G&R/físicos; NÃO confiar no valor esperado externo.
   O cilindro já validou o padrão na prática (differentiate(pt,t)≡mg·sinθ via equivalent).
3. **V-scan numérico como evidência AUXILIAR rotulada** (F1–F4): `bounded_roots_outcome`/bisseção
   como segunda opinião; divergência sintomática investigada, NUNCA promovida a status Rigorous;
   BoundKind::Estimated preservado wherever Simpson (F10/DEC-07=B). Para adversariais audit-style,
   fallback mpmath ≥50 dígitos rotulado numeric-evidence. **Restrição conhecida (DES-11)**: o caminho
   Numeric RECUSA amostrar π (src/numeric/value.cpp:74) — expressões com π (famílias trig!) não têm
   fallback interno até DES-11; nesse intervalo a verificação usa double-local host (M-host) ou pin
   apenas simbólico de FORMA, sempre rotulado.
4. **Contagens estruturais**: enumeração RootOf ⇒ count==grau; família trig ⇒ substituindo k por
   {−2,0,1,2} gera 4 instâncias distintas verificadas; CASUS publishes ⇒ cada branch exercitado.
5. **Portões mecânicos** por fase: ctest 100% + function_length + module_budget + embedded clean.

---

## 7. Decisões humanas necessárias antes da execução (checkboxes)

- [ ] **DEC-S1** — Veículo de família trig: (A) parametric Replacement em SolutionSet.solutions
  com symbol livre k + condition integer(k) [menor superfície, recommended]; (B) statement Booleano
  Rich em reduce_equations only; (C) ambos. Impacto: F2/F5.
- [ ] **DEC-S2** — Expoente possivelmente-nulo sob GAP-01/DEC-09=A: F3 publica casus n=0 ou exige
  nonzero(n) de entrada (sem hypothesis ⇒ ausência)? Recomendação: casus publicado (coerente com N1).
- [ ] **DEC-S3** — Superfície EDO: (A) sem API nova — pattern-pipeline documentado + helpers internos
  [mais conservador, recommended p/ primeira entrega]; (B) função aditiva `solve_ode` em solve.hpp;
  (C) header novo (VIOLA mission_rules — listado só para completeness, NÃO executável).
- [ ] Confirmação de SEQUENCIAMENTO: F0 (fix-s1-lote + fix-solv001 + retomada auditoria/SM-1 +
  COR-05) fechado antes do primeiro worker de F1.

---

## 8. Resumo de riscos

| risco | mitigação |
|---|---|
| solve_detail.cpp/solve.cpp quente (auditoria+fix-solv001+wip alheio) | regra 9: git diff antes; serialização via orquestrador; F2/F3 em ARQUIVOS NOVOS minimizam colisão |
| Budget 200 KiB solver-symbolic apertado se F2+F3+F5 cabem juntos | medição module_budget por fase; particionamento p/ módulo próprio só se estourar (pré-autorizado pelo mission_rules) |
| Family publication quebrar goldens BranchLimited atuais | golden negativo explícito: sem hypotheses ⇒ BranchLimited intacto |
| π opaco impede simplificação de família | aceite: verificação numérica M-host; TRG-03 fica enhancement futuro |
| Estimated vazar como Rigorous | F10/DEC-07 pinados; reviewer checa BoundKind em todo diff numérico |
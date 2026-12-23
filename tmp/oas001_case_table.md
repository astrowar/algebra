# OAS-001 — SymMath ODE Adversarial Suite: TABELA DE CASOS COMPLETA (Fase 1, read-only)

Status: **PARA REVISÃO do dono e do agente coordenador** — nada foi materializado em `tests/` ainda
(Fase 2, pós-VERDE). Marcação de origem por linha:
- **[literal]** — equação/caso citado textualmente na spec do dono entregue ao coordenador;
- **[reconstruído]** — caso derivado por mim a partir da citação (família/pegadinha corretos, mas
  forma exata escolhida por mim) — **confirmar ou substituir pela versão literal da spec**;
- **[pendente-spec]** — seção da spec citada mas sem itens transcritos (§16/§17 têm mais linhas;
  série E completo do §18) — aguardar transcrição integral para fechar a numeração.

Convenções:
- `id estável` = OAS-nn (nunca renumerar; novos casos ENTRAM no fim).
- `famílias esperadas` = vetor `expected_families` (múltiplas classificações PERMITIDAS — spec item
  sobrepostas; estratégia preferencial declarada na coluna `rota`).
- `resultado esperado` inclui REFUSAL CORRETO como resultado bem-sucedido (`expect_symbolic_success=false`
  + canal nomeado esperado) — recusa-correta É aprovação na dimensão certa da matriz (§20/anti-bloqueio).
- `verificação` segue §20: **oráculo NUNCA textual** — sempre
  (a) RESÍDUO: `simplify(L[y]−G) == 0` estrutural após canonicalização, e
  (b) CONDIÇÕES: as hipóteses impostas (Nonzero/domínio) realmente viajam e são checadas;
  soluções implícitas validam RELAÇÃO + REGULARIDADE (não fingem explicitabilidade).
- `GT` = fonte do resultado de referência quando aplicável. Onde não houve execução de oráculo nesta
  fase, colunas GT marcadas `[derivação manual — confirmar no oráculo respondedor]`.

---

## Bloco A — Soluções perdidas em divisão (categoria DIV)

| id | eq. | orig. | famílias esperadas | pegadinha | resultado esperado | verificação | GT |
|---|---|---|---|---|---|---|---|
| OAS-01 (S1) | y' = y·(y−2) | [literal] | Separable, Autonomous | dividir por y(y−2) perde CONSTANTES y=0 e y=2 — obrigatório preservá-las em `singular` | Solvable: família implícita + `singular ⊇ {y=0, y=2}` | residuo nas geral E nas duas constantes (substituição direta) | DSolve geral; constantes por substituição [manual] |
| OAS-02 | y' = y² | [reconstruído] | Separable | divisão por y² perde y=0 | Solvable implícita −1/y = x+C; `singular = {y=0}` | idem OAS-01 | MM: -1/(x+C); âncora corpus SEP02 |
| OAS-03 | y' = x·y | [reconstruído] | Separable, LinearFirstOrder | divisão por y perde y=0 | Solvable explícita y=C·e^{x²/2} + `singular={y=0}`; Equivalência vs forma logística-log | residuo explícito | MM: y=e^{(C+x²)/2} [confirmar equivalência] |
| OAS-04 (LG1) | y' = y·(1−y) | [literal] | Logistic, Separable, Autonomous, Bernoulli(n=2) | equilíbrios y=0 e y=1 perdidos pela separação | Solvable + `singular ⊇ {y=0, y=1}` — ÂNCORA: corpus `edo006_2_logistica` já recupera as duas | igual OAS-01 | corpo interno verde (docs/tests/solver.md:301) |
| OAS-05 (LG3) | y' = y·(1−y/K), K∈Q\{0} | [literal] | Logistic, Separable, Autonomous, Bernoulli(n=2) | equilíbrios y=0 e y=K; K≠0 é condição do domínio | Solvable (K racional) + `singular ⊇ {y=0, y=K}`; Assumptions Nonzero(K) viaja | substituição das duas constantes; sonda `tmp/` já mediu residual=1 p/ K simbólico | MM K=2: y=2/(1+C·e^{−x}) [confirmar] |
| OAS-06 (H2) | y' = (y²+x·y)/x²  (F(v)=v²+v) | [literal: pegadinha "v² divisor"] | HomogeneousFirstOrder, Separable | separação dv/(F(v)−v)=dv/v² divide por v² ⇒ elimina y=0 (que É solução: F(0)=0) | Solvable implícita em (x,y) + `singular={y=0}` verificada por SUBSTITUIÇÃO DIRETA (mecanismo [OAD-102]) | residuo d/dx(y_cand)−F(y_c/x)≡0 p/ y=0; relacao+regularidade | MM: y=−x/(x+C)? [derivação manual — confirmar]; raiz ignorada deve vir em `singular`, nunca silenciada |

## Bloco B — Domínio / singularidade (categoria DOM)

| id | eq. | orig. | famílias esperadas | pegadinha | resultado esperado | verificação | GT |
|---|---|---|---|---|---|---|---|
| OAS-07 (L1) | y' + (2/x)·y = x  (μ=x²) | [literal] | LinearFirstOrder, Separable(?) | fator integrante μ=x² ANULA em x=0: família vale em DOIS intervalos separados por x=0 | Solvable y = x/4 + C/x² com Assumptions Nonzero(x) viajando; documentação/decisão sobre constantes independentes por intervalo (piecewise aceito se DECLARADO) | residuo; presença da condição x≠0 na saída | MM: (x²y)'=x³ ⇒ y=(x⁴/4+C)/x² [confirmar spelling] |
| OAS-08 (L3) | x·y' + 2y = x², y(0)=0 | [literal] | LinearFirstOrder, LinearHigherOrder(?), InitialValueProblem | PONTO SINGULAR x=0: normalização divide por x e SATURA — NÃO rejeitar só por isso | Aceitável A: Solvable y = x²/4 (ramo C=0, regularização contínua, condição explicando extensão). Aceitável B (anti-bloqueio): Recusa NOMEADA (canal explícito + motivo), MAS jamais InvalidArgument disfarcado nem silêncio | se A: residuo + limite em 0; se B: canal + literal de classe | MM evita IVP em ponto singular — comportamento DSolve-style: ausência honesta ok [confirmar postura] |
| OAS-09 (CE1) | x²·y'' − 2x·y' + 2y = 0 | [literal: "ln\|x\| com domínio separado"] | CauchyEuler, LinearHigherOrder, ConstantCoefficients(var? não — CoD?) | raiz indicial DUPLA r=1 ⇒ ln\|x\|: módulos/rAMOS separados em x>0 / x<0 | Solvable y = x·(C₁ + C₂·ln\|x\|); Domain: \|x\| e ramificação declarados (não só log(x) cego) | residuo nos dois ramos | MM Log[x] p/ x>0; \|.\| p/ geral [confirmar] |
| OAS-10 (CE3) | x²·y'' − 2x·y' + 2y = 0, dados em x=0 | [literal: "coeficiente principal zera em x=0"] | CauchyEuler, InitialValueProblem | líder x² ZERA no ponto dos dados: publicação da família varrendo x=0 seria FALSO POSITIVO | Recusa NOMEADA correta (NotSupported/InvalidArgument com motivo "dado em ponto singular") OU Solvable com domínio restringido — jamais família silenciosa跨 0 | canal + ausência da condição impossível | — (caso adversarial original) |

## Bloco C — Substituições com soluções espúrias (categoria SUB)

| id | eq. | orig. | famílias esperadas | pegadinha | resultado esperado | verificação | GT |
|---|---|---|---|---|---|---|---|
| OAS-11 (R1) | y' = 1 + x² − 2x·y + y², yp = x | [literal] | Riccati, (com yp ⇒ reducao Bernoulli/Riccati-classica) | u = y − yp exige yp VERIFICADA antes da redução; redução pode introduzir ramas espúrias | Solvable (ÂNCORA EXTRAX1 verde) y = x + 1/(C−x); sem ramos além do declarado; residual_verified=true | substituição da família publicada na EDO ORIGINAL (portão vigente) | MM: mesma forma [corpo verde já pinado] |
| OAS-12 (R3) | y' = 1 + y  (forma Riccati com a(x)=q2=0) | [literal] | Riccati, LinearFirstOrder | Riccati DEGENERADA (coef. quadrático 0): classificação dupla permitida; estratégia PREFERENCIAL = rota Linear (fator integrante) | Solvable y = C·e^x − 1 via Linear; `expected_families=[Riccati, LinearFirstOrder]` ambas válidas | residuo; teste NÃO exige menção a Riccati na saída — exige que a rota linear publique | MM: y=-1+C·e^x |
| OAS-13 (B2) | y' + y = x/y   (Bernoulli n=−1) | [literal] | Bernoulli, LinearFirstOrder(após z=y²) | expoente NEGATIVO exige y≠0: substituição NÃO pode introduzir y=0 como solução; condição nonzero travels | Se prova fecha: Solvable + Assumptions Nonzero(y); se gap medido OAF-003b (Pow aninhado): Recusa NOMEADA ResourceLimit = aprovado recognized-not-solved. JAMAIS publicar y=0 | canal correto; checagem de condições impostas | MM: y=±√(...)? [confirmar; provável Bessel-like] |

## Bloco D — Classificações sobrepostas (§16, reconstrução parcial)

| id | eq. | orig. | expected_families | pegadinha | resultado esperado | verificação | GT |
|---|---|---|---|---|---|---|---|
| OAS-14 | y' = x·y | [literal §16] | Separable, LinearFirstOrder, HomogeneousFirstOrder (F(v)=v) | múltiplas classificações simultâneas LEGAIS; estratégia preferencial DECLARADA (proposta: LinearFirstOrder — fecha explícita) | Solvable UMA vez; todas as classificações aceitas no matcher | residuo único | MM: e^{x²/2} |
| OAS-15 | y' = 2·y | [reconstruído] | Separable, LinearFirstOrder, HomogeneousFirstOrder, Autonomous? (não — f(x)·g(y) sim p/ Separable; Autonomous exige g(y) puro: y'=2y É autônoma também) | sobreposição tripla/quádruple | Solvable y=C·e^{2x} | residuo | MM simples |
| OAS-16 | y'' − 3y' + 2y = 0 | [spec item (3)] | LinearHigherOrder, ConstantCoefficients | LinearHigherOrder e ConstantCoefficients NÃO mutuamente exclusivos (spec item 3 literal) | Solvable y=C₁e^x+C₂e^{2x}; matcher aceita as duas propriedades | residuo | MM clássico |
| OAS-17 | y' = r·y·(1−y/K) | [reconstruído] | Logistic, Separable, Autonomous, Bernoulli(n=2) | multi-propriedade + nome LOGISTIC novo (C1/C2 do plano) | Solvable/Recognized conforme parâmetros; rota preferencial = Autonomous/Separable herdada | residuo | sonda medida residual=1 |

## Bloco E — Falsos positivos que DEVEM ser recusados (§17)

| id | eq. | orig. | expectativa | pegadinha | resultado esperado | verificação | GT |
|---|---|---|---|---|---|---|---|
| OAS-18 | y' = x + y² | [literal §17] | FORMA de Riccati SEM yp ⇒ recusa NOMEADA (canal Riccati+yp ausente / NotSupported), status API = `Recognized` | classificador NÃO pode publicar nada nem dizer "solvable" | expect_symbolic_success=false; failure=NotSupported; classe identificável via literal estável | canal + literais | — (recusa-correta) |
| OAS-19 | y'' + x·y² = 0 | [literal §17] | NÃO-Linear: recusa nomeada (Unspecified/nenhuma classe casada) | jamais rotular ConstantCoefficients/LinearHigherOrder | failure nomeado; nada publicado | canal | — |
| OAS-20 | y'' + sin(y) = 0 | [literal §17] | pêndulo: fora de TODAS classes publicadas; recusa nomeada | elliptic fora da casa — recusa != palpite | failure nomeado; nada publicado | canal | — |
| OAS-21 | Clairaut sem campo f(p) | [reconstruído — canal] | entrada malformada ⇒ InvalidArgument DISTINTO de forma-ausente (testa os dois canais distinguíveis) | disciplina de canais da casa | InvalidArgument | literal | — |
| OAS-22 | Bernoulli com expoente √2 | [reconstruído — contrato existente] | expoente não-racional ⇒ NotSupported (fora da classe contratual, medido hoje) | regredir este contrato quebraria pins antigos | NotSupported | literal atual | âncora contrato OAF-003 |

## Bloco F — Multiplicidade / coef. complexo / série (LH, CC, PS)

| id | eq. | orig. | famílias esperadas | pegadinha | resultado esperado | verificação | GT |
|---|---|---|---|---|---|---|---|
| OAS-23 (LH1) | y'''' − 8y''' + 24y'' − 32y' + 16y = 0 | [literal] | LinearHigherOrder, ConstantCoefficients | raiz característica multiplicidade 4 (r=2): base {e^{2x}, x·e^{2x}, x²e^{2x}, x³e^{2x}} | MEDIR primeiro (suporte de multiplicidade ≥3 desconhecido); se falta ⇒ RED→implementar em C-plano, senão recusa nomeada aceitável interimamente | residuo da base completa | MM: (C₁+C₂x+C₃x²+C₄x³)e^{2x} |
| OAS-24 (LH2) | y''' = x | [reconstruído — gap medido] | LinearHigherOrder, ConstantCoefficients | forcing POLINOMIAL ressonante: sonda FASE-1 mediu NotSupported (gap oráculo follow-up #6) | Tracking: corrigir ou [ADIADO] com status Recognized — reconhecimento legítimo conta | canal atual documentado | MM: y=x⁴/24+C₀+C₁x+C₂x² |
| OAS-25 (CC1) | y'' + y = 0 | [literal] | LinearHigherOrder, ConstantCoefficients, PowerSeriesLocal(reconhecida) | par complexo ±i ⇒ publicação deve ter forma REAL cos/sin (não só exponenciais complexas); Equivalência vs GT textual diferente permitida | Solvable y=C₁cos x+C₂sen x; matcher valida por simplify(L[y]−G)=0, NUNCA por string | residuo + equivalência | ÂNCORA LHO01 |
| OAS-26 | y'' + (2/5)·y = 0 | [reconstruído] | LinearHigherOrder, ConstantCoefficients | par conjugado com √Δ irracional (forma real) | Solvable cos/sen(√(2/5)x) | residuo | âncora matriz docs |
| OAS-27 (PS1) | y'' + y = 0, série em 0 ordinal | [reconstruído — contrato OAF-004] | PowerSeriesLocal | ponto ORDINÁRIO: recorrência fecha | Solvable truncado honesto (truncated_at visível) | re-conferência diferenciando o corpo | âncora OAF-004 |
| OAS-28 (PS3) | y'' + (1/x)·y' = 0  (Bessel-like, ponto singular) | [literal: "Bessel exige Frobenius"] | SpecialODE/Bessel reconhecida; PowerSeriesLocal RECUSA | ponto singular REGULAR: Taylor ordinário NÃO resolve; publicaro série errada = falso positivo | face série ⇒ NotSupported nomeado (coef 1/x fora da classe Q); ideal: Recognized→SpecialODE/BesselJ/Y como alternativa honesta; Frobenius próprio = [ADIADO] registrado | canal + ausência de série publicada | MM: C₁+C₂ln x p/ esta forma exata — cuidado: forma ESCOLHIDA tem solução elementar; variante Bessel real (ν≠0) fica como [pendente-spec] |

## Bloco G — Face Laplace (LP) + Exata (§18 corrigida)

| id | eq. | orig. | famílias esperadas | pegadinha | resultado esperado | verificação | GT |
|---|---|---|---|---|---|---|---|
| OAS-29 (LP1) | IVP lineares com forcing δ(x−t) (Dirac) | [literal] | ConstantCoefficients + LAPLACE-route reconhecida | nó Delta NAO existe na AST: reconhecer forma ≠ resolver; [ADIADO] reconhecido É aprovação | ode_solve_ivp_laplace ⇒ NotSupported nomeado (facility ausente, medição FASE-1 confirmada); status API = Recognized; δ jamais parseado como outra EDO | canal + literais | — (recusa-correta) |
| OAS-30 (LP2) | IVP com forcing Heaviside H(x−a) | [literal] | idem LP1 | idem; PLUS teste malformado ⇒ InvalidArgument distinguível do facility-missing | mesmos canais de LP1 + canal InvalidArgument para entrada malformada | canal | — |
| OAS-31 (E1) | (3x²y+3y³)dx + (x³+9xy²)dy = 0 | [literal §18 CORRIGIDA] | ExactDifferential | M_y = N_x = 3x²+9y² PROVADA antes de publicar; potencial F = x³y+3xy³ | Solvable implícita x³·y + 3x·y³ = C#1, implicit_form=true, ambos lados verificados (∂F/∂x≡M e ∂F/∂y≡N) | prova de exatidão + residuo nos dois lados | §18 do dono (versão corrigida usada LITERALMENTE) |
| OAS-32 | M dx + N dy = 0 NÃO-exata | [reconstruído — contrato OAF-001] | ExactDifferential | fator integrante fora do escopo declarado | NotSupported nomeado (literal estável) | canal atual | âncora contrato OAF-001 |

## Pendências de spec (para fechar a tabela)

1. **§16 completo**: acima entraram as linhas citadas (y'=xy etc.); a tabela completa do owner pode
   ter mais pares sobrepostos — transcrever e NUMERAR NO FIM (OAS-nn append-only).
2. **§17 completo**: citados y'=x+y², y''+xy²=0, y''+sin(y)=0; demais casos devem vir do owner.
3. **§18 série E**: só E1 chegou (corrigido); variantes E2..En pendentes.
4. **PS3 variante Bessel genuína** (ν≠0, exigindo Frobenius de verdade) — minha escolha elementar
   cobre o canal, mas o caso canônico de Bessel fica marcado até o owner confirmar a equação literal.

---

## Harness planejado (Fase 2 — suíte `math_ode_adversarial`, organização §19)

```
tests/ode/
  common.hpp                 // struct OdeTestCase + verificadores (§20)
  classification/positive/*.cpp    // OAS-14..17 (sobrepostas que RESOLVEM)
  classification/negative/*.cpp    // OAS-18..22 (falsos positivos/recusas)
  classification/ambiguous/*.cpp   // OAS-16/17 multi-propriedade
  exact/*.cpp                     // OAS-31/32
  separable/*.cpp                 // OAS-01..03
  logistic/*.cpp                  // OAS-04/05/17
  homogeneous/*.cpp               // OAS-06/14
  domain/*.cpp                    // OAS-07..10
  riccati/*.cpp                   // OAS-11/12
  bernoulli/*.cpp                 // OAS-13/22
  clairaut/*.cpp                  // (C1 envoltória / C2 cúbica — ver plano C-claire)
  higher_order/*.cpp              // OAS-23/24
  power_series/*.cpp              // OAS-27/28
  laplace/*.cpp                   // OAS-29/30
```
- Um binário `symmath_math_ode_adversarial` seguindo o runner-schema da casa
  (`tests/runner_math_ode_adversarial.cpp`, argv seleciona o grupo — mesmo padrão do
  `symmath_math_ode_target_families` em CMakeLists.txt:612-618), registrada APPEND-ONLY no CMake
  raiz; guard strings `HA FALHAS;ERRO NAO ESPERADO` idênticas às existentes.
- **Entradas tipadas** (OdeSpec/OdeExactSpec/OdeHomogeneousSpec/...), NÃO lambdas — divergência
  deliberada já documentada da API conceitual do Wolfram (headers ode_exact.hpp/ode_families.hpp).
- struct planejada:
```cpp
struct OdeTestCase {
  const char* id;                       // "OAS-nn" estável
  std::vector<OdeFamily> expected_families;   // multi-classificação (§16)
  OdeFamily preferred_route;            // estrategia preferencial DECLARADA (doc §16)
  bool expect_symbolic_success;         // false => recusa-correta esperada
  FailureKind expected_failure;         // canal nomeado quando !expect_symbolic_success
  std::vector<std::pair<long long, Expression>> expected_singular; // constantes perdidas
  // dimensões §20: Classification | Domain | Completeness | Equivalence | Residual
};
```
- Verificadores compartilhados (common.hpp): `residual_zero(L,G)` (substituição + full_simplify +
  igualdade estrutural), `conditions_travel(result, expected)`, `implicit_relation_ok(R,x,y)`
  (relação + regularidade), comparador GT por EQUIVALÊNCIA simbólica — nunca comparação textual.
> **Status (revisão 2026-12-25, HEAD `32b52bad`):** FASE A medido em `e33fb4b`; a FASE B (G1/G2, §5) foi executada — F6 (goals alimentando tolerâncias) está resolvido. F3 (condição sobre derivada) e F4 (âncora interna) seguem adiados, como registrado em §3.

# GAP — Par numérico-EDO SymMath × NDSolve (Mathematica 12.3): matriz de lacunas MEDIDA

Missão ordenada pelo dono (dez/2026): aproximar o par numerico-EDO do NDSolve. Alvo oficial colado
em `docs/reference/ndsolve_spec.md`. Este documento é a **FASE A** (read-only): cada célula abaixo
foi medida por probe compilado contra a árvore viva, não presumida por leitura de código.

- HEAD auditado: `e33fb4b` (+ working tree com CMakeLists/tests de outra frente intocados).
- Toolchain: GCC 16.2.0 MinGW-W64 UCRT, C++23, `build/libsymmath.a`; baseline ctest raiz **26/26 verde**.
- Probe: `evidence/ndsol_probe.cpp` (não commitado), saída completa em `evidence/ndsol_probe_output.txt`.
- Progresso/anti-bloqueio da missão: `evidence/ndsol_progress.md`.

## 1. Metodologia

Cada probe chama `n_ode_solve` / `interpolate` com sistemas-regra construídos pela API pública
(`derivative_term`, `custom_function`, `cond_equal`) e imprime FACTOS (status, failure, steps,
nodes, valores amostrais vs GT analítico). GT dos casos medidos foi calculado INDEPENDENTEMENTE
do produto (mpmath 40 dígitos; séries à mão nos goldens existentes) — comparação sempre NUMÉRICA
dentro das tolerâncias rotuladas, jamais textual.

## 2. Matriz funcionalidade-NDSolve × capacidade-SymMath-hoje (medida)

| # | Funcionalidade NDSolve | Capacidade SymMath hoje (MEDIDO) | Evidência | Lacuna? | Custo | Valor | Risco ROM embed |
|---|---|---|---|---|---|---|---|
| F1 | Chamada básica IVP `[eqns, u[x], {x,x0..xmax}]` | ✓ `n_ode_solve(OdeSystem,OdeRange,OdeOptions)`; Auto=RK4, AdaptiveRungeKutta=DP5(4), Adams PECE AB4/AM4, RKF45. y'=−2y em [0,1] convergiu, y(1)≈0.1353395 vs GT 0.1353353 (nós digitalizados, band Unknown honesto) | P01 | NÃO | — | — | — |
| F2 | Condições múltiplas por componente `u_i(x0)==c_i` | ✓ sistema 2×2 rotação com duas condições; invariante x²+y² desvio máx 1.16e-13 nos 901 nós | P02 | NÃO | — | — | — |
| F3 | Condição sobre DERIVADA `u'[x0]==dc0` | ✗ ausência estruturada NotConverged/InvalidArgument, branches=0 (recusa nomeada, nunca chute) | P03 | SIM | M | alto | ~0 (lógica de parse + bootstrap derivado) |
| F4 | Âncora interna/fora do range (`x0` ≠ bordas) | ✗ InvalidArgument: âncora precisa ser UMA das bordas; marcha só borda→borda (frente ou trás ✓) | P04 | SIM | M–L | médio | baixo |
| F5 | Tolerâncias ABSOLUTA/RELATIVA explícitas | ✓ `abs_tol`/`rel_tol` honradas pelo adaptativo (tight 1e-12 → 705 steps vs loose 1e-4 → 10 steps); zero/negativa → InvalidArgument tipado | P05 | NÃO | — | — | — |
| F6 | `AccuracyGoal`/`PrecisionGoal` nomeados | ◐ campos `goals.accuracy_digits`/`goals.precision_digits` EXISTEM mas: accuracy só quantiza nós (acc8 muda valor/stepping 1729 vs 705 sem tocar o controlador); precision_digits é INERTE (medido: resultado bit-idêntico ao run sem goal); nenhum alimenta abs/rel do controlador; SEM testemunha de erro alcançado no resultado (P10) | P06/P10 | SIM | S–M | ALTO (é o núcleo do parity) | < 1 KiB EST estimado |
| F7 | `WorkingPrecision` | Sem homólogo fora da infra `machine_precision` da casa (mundo double = arbitragem anterior); mapeamento declarado: MachinePrecision ≡ config corrente. Não-fimplementar (fronteira declarada do mundo exato-arbitrado) | spec §Leitura | FRONTIERA | — | — | — |
| F8 | `MaxSteps` | ✓ `max_steps` cap → EvaluationLimit tipado (cap5 → 5 steps) + orçamento `limits.max_evaluations` | P07 | NÃO | — | — | — |
| F9 | `MaxStepFraction` (default 1/10) | ✓ MESMO default: RK4 padrão produziu 11 nós em span 1 = passo 1/10 exato | P07 | NÃO (paridade de default) | — | — | — |
| F10 | `MaxStepSize`/`StartingStepSize` | ✓ `max_step` (teto) e `starting_step` honrados; step 1/20 → 21 nós | P07 | NÃO | — | — | — |
| F11 | `InterpolationOrder` + forma de saída InterpolatingFunction-like | ◐ saída JÁ é trajetória própria: `OdeSolution.branches[i].Interpolant` (nós racionais + Approximation por componente + derivadas nodais) FORA do NumericalResult (arbitragem F2 preservada); dense output Hermite cúbico avalia ENTRE nós: y(1/2)=0.36787944112704 vs GT e⁻¹ dentro da banda 1e-10 declarada (erro ~4.4e-11). FALTA: ordem NÃO é nomeada/opcionável (cúbica fixa + fallback corda linear); FALTA rótulo de origem/testemunha no resultado | P08 | PARCIAL | ver G2 | — | — |
| F12 | Método visível como DADOS (labels/warnings) | ✓ `ode_method_name` canônico ASCII p/ os 8 slots; BDF/ImplicitRungeKutta/Extrapolation → `OdeSolution{}` NotSupported estruturado (ausência, não simulação); face avançada declara stiffness/jacobiana/eventos com recusas nomeadas (`no_event_detection_hook` etc.) | P09 | NÃO para labels; corpo de métodos é frontiera | — | — | — |
| F13 | `StiffnessSwitching` / corpos BDF/IDA | ✗ sem enum slot nem corpo — regra da casa "superfície não nasce sem corpo"; decisor de rigidez existe só como superfície declarada (`stiffness_diagnosis` recusa `stiffness_measure_not_implemented`) | P09 + ode_advanced.hpp | SIM | L | médio | EDO-005 ≈ 8–12 KiB EST (registrado) ⇒ ADIADO (>L) |
| F14 | PDEs / delay / DAE / contorno periódico | ✗ fronteira DECLARADA no header (ode.hpp escopo IVP apenas; faces BVP existem como recusa nomeada) — fora de escopo desta rodada por Ordem do dono | spec + headers | FRONTIERA | — | — | — |
| F15 | `WhenEvent` e observadores | ◐ superfície declarada `locate_ode_events` recusa nomeada; StepMonitor/EvaluationMonitor sem canal | ode_advanced.hpp | follow-up | L | médio | — |
| F16 | Ordem > 1 direta | ◐ NÃO canonicalizada automaticamente; alcançável POR COMPOSIÇÃO vetorial (p=y,q=y'); medido: par oscilador converge 31 nós | P12 | por design | — | — | — |
| F17 | Tolerâncias no multistep Adams | ✗ inertes por construção (AB4/AM4 não tem estimativa de erro local; Grade uniforme exigida) — medido: abs/rel diferentes → último valor IDÊNTICO;文档 diz "pedir é aceitável; prometer seria fingir" | P11 | por design (honestidade) | — | — | — |

### Defeitos/debitos observados durante a medição (NÃO são regressões desta missão)

- **D7 vivo**: interpolação densa do adaptativo produz racionais com num/den além de 64 bits
  (y(1/2) medido exige divisão escalada para leitura). Crescimento de denominador é o custo
  honesto já documentado (racional-exato por design); probes/leituras devem usar escala, não `long long`.
- Nomes de status/failure são ASCII estável ("converged", "invalid-argument"...); política de
  strings da casa respeitada (probe não introduz std::string em src/).

## 3. Lacunas com veredicto — plano da FASE B (slice mínimo-paridade)

Slice recomendado (custo total ≤ M, implementado NESTA missão — gatilho automático da ordem):

| Gap | Conteúdo | Custo | Valor | Risco ROM |
|---|---|---|---|---|
| G1 (=F6) | Tornar `goals.accuracy_digits`/`precision_digits` ALIMENTAREM as tolerâncias do controlador adaptativo com prioridade explícita > goal > deriva-de-dígitos (defaults byte-a-byte intactos); goal≤0 → InvalidArgument | S | alto | desprezível |
| G2 (=F11+F6 witness) | Rotular a trajetória: campos APPEND-ONLY em `OdeSolution`: `origin` (NumericOrigin::MachineApproximation — nós são digitizações de amostras machine) + `error_witness` (maior norma de erro local escalada aceita; ≤1 = dentro das tolerâncias declaradas; 0.0 = não medido p/ métodos fixos) | S | alto | < 1 KiB EST |

**Decisão de formato de saída (documentada, respeitando exclusão F2):** NÃO criar tipo novo
`TrajectoryResult`. O tipo próprio já existe — `Interpolant`/`OdeSolution` são dados de curva e já
estão deliberadamente FORA do `NumericalResult` escalar (arbitragem F2 anterior). Um wrapper novo
pagaria bytes de ROM sem comportamento novo (prioridade TAMANHO do dono); o que faltava era o
RÓTULO (origem + testemunha), que entra append-only em `OdeSolution`. Avaliação ponto-a-ponto segue
`interpolate()` (Hermite cúbica densa quando derivadas alinhadas; corda linear histórica como
fallback estrito).

Itens ADIADOS (>L ou fora de escopo desta rodada — plano registrado em evidence/ndsol_progress.md):

| Gap | Motivo do adiamento | Plano futuro |
|---|---|---|
| G3 condições derivadas u'(x0)==c | M+risco (bootstrap de par ordenado exige decisão de âncora dupla) | card próprio: parse condition-derivada → composição vetorial automática |
| G4 âncora interna | M–L: exige marche bilateral + junção de nós monotônicos | card próprio reusando EDO-002a |
| G13 StiffnessSwitching/corpos BDF | L (8–12 KiB EST medidos/estimados) | EDO-005 + ROAD-012 (jacobiana) |
| G15 WhenEvent | superfície já declarada; corpo pendente | EDO-002b |
| G7/G14 WorkingPrecision, PDE/delay/DAE | frontieras declaradas do mundo double/arbitrado | fora de escopo; sem superfície |

## 4. Contagens e disciplina

- Baseline pré-mudança: ctest raiz 26/26 verde (medição desta fase).
- Guard `tools/check_internal_strings.sh`: roda após cada grupo de commits (literal/status append-only).
- Push NÃO autorizado — commits locais apenas.
## 5. Resultado do slice FASE B (saídas REAIS vs GT externo — append pós-implementação)

Probe `evidence/ndsol_final.cpp` → saída `evidence/ndsol_final_output.txt`. Goals NOMEADOS via
`goals.accuracy_digits=8 / precision_digits=8` (sem abs_tol/rel_tol explícitas); banda pública
1e-7 em aritmética inteira exata; GT truncado de mpmath 40 dps a 15 casas (erro ~1e-15 ≪ banda).

| Método | y(1) decay vs e⁻² | x(1) rot vs cos(1) | y(1) rot vs −sin(1) | steps decay/rot | witness | origin |
|---|---|---|---|---|---|---|
| AdaptiveRungeKutta (DP5) | DENTRO | DENTRO | DENTRO | 72/41 | 0.740 | machine-approximation |
| RungeKuttaFehlberg45 | DENTRO | DENTRO | DENTRO | 19/11 | 0.596 | machine-approximation |
| Adams (fixo) | FORA | FORA | FORA | 10/10 | 0.000 | machine-approximation |

Leitura honesta: Adams permanece FORA das bandas **por construção** — multistep de passo fixo sem
estimativa de erro local NÃO promete tolerância nenhuma (§F17: "pedir é aceitável; prometer seria
fingir"); pedir goals nele não minte ninguém porque `error_witness=0.0` declara "não medido". O que
a paridade entrega nesta rodada é: (1) nos métodos adaptativos, um goal nomeado passa a CONTROLAR a
tolerância do canal correspondente (RED→GREEN pinado: `precision_digits=4` afrouxa o controle);
(2) toda trajetória sai rotulada (`origin=machine-approximation`, Append-only DEC-35) com a
testemunha do maior erro local escalado aceito (≤ 1 = dentro das tolerâncias vigentes).

Risco ROM:增量 do lote é comentário+dois campos double/enum+lambda de resolução por canal — ordem de
bytes por objeto (estimado, não medido formalmente: baseline pré existe apenas como ledger geral em
docs/size_ledger.md); nada de tabela/coeficiente novo entra na lib. Guard
tools/check_internal_strings.sh verde após o commit.

# Referência externa — NDSolve (Mathematica 12.3): spec colada pelo dono dez/2026

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: formato de saída decidido (Interpolant/`origin`/`error_witness`); BDF/`WhenEvent`/atraso/DAE/PDE seguem abertos (L-ODE-NUM).

Documento de referência para o par de funcionalidade numérica-EDO da SymMath
(`n_ode_solve` em `src/numeric/ode.*`, métodos Adams/BDF/RK existentes). Fonte: documentação
NDSolve do Wolfram Language, transcrita pelo dono como alvo de comparabilidade.

## Chamada fundamental
```
NDSolve[eqns, u[x], {x, xmin, xmax}]  → soluções em termos de InterpolatingFunction
```
- EDOs declaradas via derivadas (`u'[x]`, obtidas com D — não Dt);
- Suporta PDEs via operadores Grad/Div/Laplacian/Curl (tipicamente Inactive);
- Solva também equações com ATRASO (delay differential equations) e DAEs
  (diferenciais-algébricas: algumas eqns puramente algébricas / variáveis implicitamente
  algébricas); aceita números complexos nas equações;
- Condições iniciais/de contorno: `u[x0]==c0`, `u'[x0]==dc0`, ou equações mais complexas;
  c0 pode ser lista (valores vetoriais/generalizados); contorno periódico `u[x0]==u[x1]`;
  x0 pode estar fora do range [xmin,xmax]; DirichletCondition/NeumannValue para valores
  de contorno; histórico em delay: `u[x_/;x<x0]==c0`.

## Opções (tabela oficial)
| Option | Default | Papel |
|---|---|---|
| AccuracyGoal | Automatic | dígitos de acurácia ABSOLUTA buscados |
| PrecisionGoal | Automatic | dígitos de precisão RELATIVA buscados |
| WorkingPrecision | MachinePrecision | precisão interna dos cálculos |
| Method | Automatic | método por estágio |
| MaxSteps | Automatic | teto estimado de passos |
| MaxStepFraction | 1/10 | fração máxima do range por passo |
| MaxStepSize / StartingStepSize | Automatic | controle de passo |
| InterpolationOrder | Automatic | grau de continuidade da saída final (All = mesma ordem do método) |
| DependentVariables | Automatic | análise das eqns determina dependentes |
| NormFunction | Automatic | combinação dos erros por ui |
| Compiled | Automatic | compilação automática |
| EvaluationMonitor / StepMonitor | None | observação por avaliação/passo |
| InitialSeeding | {} | seeding para alguns algoritmos |

Automático p/ PrecisionGoal/AccuracyGoal ≡ WorkingPrecision/2. Passo adaptativo mantém erro
estimado dentro das tolerâncias. Near-zero exige AccuracyGoal maior (ou Infinity).

## Estágios resolvidos por NDSolve (com Method->{s1->m1,...})
"TimeIntegration" · "BoundaryValues" · "DiscontinuityProcessing" ·
"EquationSimplification" · "IndexReduction" (DAEs simbólicos) · "DAEInitialization" ·
"PDEDiscretization".

## Métodos explícitos de integração temporal
"Adams" (predictor-corrector ordens 1–12) · "BDF" (ordens 1–5) ·
"ExplicitRungeKutta" (pares embarcados 2(1)–9(8)) · "IDA" (BDF implícito p/ DAEs) ·
"ImplicitRungeKutta" · "SymplecticPartitionedRungeKutta" (Hamiltonianos separáveis);
controllers: "Composition", "DoubleStep", "EventLocator" (WhenEvent), "Extrapolation",
"FixedStep", "OrthogonalProjection"/"Projection" (restrições), "Splitting",
"StiffnessSwitching" (explícito↔implícito sob rigidez); submethods incl. ExplicitEuler,
midpoints com suavização de Gragg/Bader, LinearilyImplicit*, "LocallyExact".

WhenEvent[event,action] permite ações sob eventos; sistemas podem ter funções de várias
variáveis independentes (PDE).

## Leitura para a SymMath (contexto interno)
- Mundo aproximado da casa = double (arbitragem anterior); "WorkingPrecision≠MachinePrecision"
  não tem homólogo direto — mapear para machine_precision infra quando aplicável;
- Trajetórias ODE são dados de curva, deliberadamente EXCLUÍdas do NumericalResult escalar
  (arbitragem F2 anterior) — formato de saída 'InterpolatingFunction-like' precisa decisão;
- House discipline aplica: tolerâncias ROTULADAS (NumericOrigin/witness), recusas nomeadas
  append-only, determinismo de semente para geradores aleatórios, budget/limit names para
  MaxSteps equivalente (memória/controlada já pineada nos ledger §§).
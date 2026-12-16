# Consulta Wolfram Language — como o Mathematica resolve as decisoes pendentes

**Procedencia:** sondagens ao vivo no kernel WolframScript 12.3 (`C:/Users/astro/consulta_decisoes.wls`),
cruzadas com `docs/tests/ode_avancado_numerico.md` (OAD-015..021) e `docs/tests/ode_familias_simbolicas.md`
(OAF-001b..008). Objetivo: informar as decisoes do dono com base em comportamento MEDIDO, nao memoria.

---

## 1. Eventos durante integracao — resumo OAD-015 (refinamento / tangencia)

**Como o WL resolve (medido):** `WhenEvent[event, action]` tem QUATRO opcoes proprio:

```
Options[WhenEvent] = {DetectionMethod -> Automatic,   (* como detectar: mudanca de sinal vs zero-crossing *)
                      IntegrateEvent -> Automatic,    (* tratar no passo ou parar+refinar *)
                      LocationMethod -> Automatic,    (* Brent / Bissecao / StepEnd *)
                      Priority -> Automatic}          (* ordem quando varios disparam no mesmo passo *)
Attributes[WhenEvent] = {HoldAll, Protected}
```

O resultado de `NDSolve[... WhenEvent[...]]` eh um `List` normal de solucoes — evento eh
ciadao de primeira classe, nao canal paralelo.

**Leitura para SymMath:** o WL separa tres eixos que SymMath ainda mistura na ausencia:
(a) DETECÇÃO (mudanca de sinal entre nos — barato), (b) REFINAMENTO (Brent/bissecao apos detectar),
(c) TANGENCIA (evento que toca mas nao cruza — indistinguivel por sinal; WL exige
`IntegrateEvent->True` ou detecao por zero isolado). Recomendacao alinhada a casa: implementar
detecao por sinal primeiro (motivo `no_event_detection_hook` vira `event_detected_unrefined`?),
com refinamento Brent opcional e tangencia RECUSADA por nome ate haver criterio — nunca fingir.

## 2. Backend BVP + bordas irracionais — OAD-016

**Como o WL resolve (medido):** BVP com borda EXATA irracional funciona:

```mathematica
NDSolve[{y''[x]+y[x]==0, y[0]==0, y[Pi]==1}, y, {x,0,Pi}, WorkingPrecision->20]
(* -> InterpolatingFunction[{{0, 3.1415926535897932385}}, <>]  -- dominio preservado a 20 digitos *)
```

Ou seja: WL NAO exige bordas racionais — converte Pi internamente para o intervalo numerico,
mantendo precisao arbitraria via `WorkingPrecision`. Method invalido gera mensagem nomeada
`NDSolve::bdmtd` ("not a known built-in method, **a symbol that could be a user-defined
method**") — extensibilidade explicita por contrato.

**Leitura para SymMath:** a recusa atual `non_rational_interval_bounds` e MAIS ESTRICTA que o WL
e legitimamente defensavel (sem backend numerico ainda). Quando o backend chegar, o caminho WL
sugere: aceitar irracionais por conversao controlada com digitos declarados, mantendo a ausencia
nomeada ate la. Padrao `bdmtd` vale como modelo para nossa mensagem de backend inexistente.

## 3. Criterio de rigidez — OAD-017

**Como o WL resolve:** `"StiffnessSwitching"` e method de primeira classe aceito sem config
(medido: problema lambda=-1000 integra direto). Internamente o WL troca explicito<->implicito
monitorando o passo necessario; a escolha e AUTOMATICA por padrao (`Method -> Automatic`,
uma das 16 opcoes de NDSolve medidas).

**Leitura para SymMath:** `stiffness_diagnosis` ja expoe o canal honesto. A decisao do dono
(e critério) pode seguir o WL: ratio passo-estavel/passo-de-estabilidade estimado empiricamente
durante marcha, publicado como diagnostico (nao como gate silencioso) — coerente com "ausencia
auditada, jamais Converged fingido".

## 4. Jacobiana publica — OAD-018 / ROAD-012

**Como o WL resolve:** nao ha face publica de jacobiana em NDSolve — a convencao estado→simbolo
e interna (igual a nossa `ode.cpp`). Quem quer jacobiana usa `D[System` ...]` sobre o sistema
explicitamente. Confirmado: `Options[NDSolve]` (16 chaves medidas) nao contem nada de jacobiano.

**Leitura para SymMath:** manter `ode_jacobian` como face DECLARADA (recusa nomeada
`state_back_substitution_not_implemented`) e alinhar com ROAD-012: uma cara so, depois. O precedent
WL valida "nao prometer o que nao existe publicamente".

## 5. Bernoulli general / canonicalizacao — OAF-003b

**Como o WL resolve (medido):** `DSolve[y'[x] == a y[x] + b y[x]^2, y[x], x]` devolve forma
EXPLICITTA canonica com exponencial:

```
y[x] -> -(a E^(a x + a C[1]))/(a x + a C[1] - 1 + b E^(a x + a C[1]))
```

Note: WL NORMALIZA para `E^...` (exponencial canonica), nunca deixa Pow aninhado solto —
exatamente a canonicalizacao que nosso portao de resíduo flagged como faltante
(`Pow aninhado + exp(0)` nao canoniciza → ResourceLimit honesto hoje).

**Leitura para SymMath:** o follow-up OAF-003b tem alvo definido: regra de normalizacao
exp(0)->1 + achatamento de Pow aninhado ANTES da comparacao de resíduo. Sem isso, a reducao
Bernoulli→linear permanece correta mas nao-canonicalizada (recusa ResourceLimit continua honesta).

## 6. Familias exata/homogenea — OAF-001/002

**Como o WL resolve (medido):** DSolve classifica sozinho e devolve AS DUAS ramas da solucao
implicita quando quadratica ((2x+y)+(x-2y)y'=0 medido: duas soluções com Sqrt[-4E^{C1}+5x²]).
Confirmacao: WL trata familia por CLASSIFICADOR, nao por face manual — analogia direta com nosso
`OdeClass`/`ode_class_name` ja existentes. Nossas faces novas (exata/homogenea) sao layer fino
sobre esse classificador — arquitetura alinhada.

## 7. Renomes propostos no design_review — precedentes WL

Padroes do WL relevantos as 8 propostas de renome:
- WL usa UM estilo de status: mensagens nomeadas `funcao::tag` (ex.: `NDSolve::bdmtd`), nunca
  tres canais paralelos — apoia a unificacao `*_report` vs `*_with_status` vs `try_*` proposta.
- WL aceita extension por usuario explicitly ("a symbol that could be a user-defined method")
  — precedento para nossos canais de falha abertos nomeados.
- Prefixo `n_` (numeric) divergente em `nroots`/`ode_solve_numeric`: WL seria `NSolve`
  (case), nao prefixo — reforca que a unificacao deve escolher UM dos dois estilos.

---

## Resumo executivo para o dono

| Decisao | Resposta WL (medida) | Direcao recomendada |
|---|---|---|
| OAD-015 eventos | 4 opcoes separando deteccao/refinamento/tangencia | Sinal primeiro; Brent opcional; tangencia recusada por nome |
| OAD-016 BVP+bordas | Irracionais aceitos via WorkingPrecision; metodo-invalido nomeado | Racional-only ate backend; depois conversao com digitos declarados |
| OAD-017 rigidez | StiffnessSwitching automatico, criterio interno | Diagnostico empirico publicado, nunca gate silencioso |
| OAD-018 jacobiana | SEM face publica no WL | Manter declarada; fundir com ROAD-012 |
| OAF-003b bernoulli | Canonicalizacao E^... obrigatoria no DSolve | Regras exp(0)/Pow antes do residuo |
| Renomes | Um canal de status nomeado so | Unificar em *_report |

*Gerado em 2026-12-16 por consulta ao kernel local; todas as saidas citadas foram executadas.*
---

# APENDICE — CARD FUTUROS: evidencias WL e DECISOES DO DONO (2026-12-16)

Sondagens executadas (`C:/Users/astro/cards_wl.wls`, kernel 12.3). Decisoes registradas
por delegacao explicita do dono nesta data; formato DEC-* alinhado a convencao da casa.

## DEC-FUT-01 — Polo de grau >= 3 em integrais definidas
**Evidencia WL (medida):** o Wolfram Language trata TODOS os polos algébricos reais
uniformemente, sem caso especial por grau:
- `Integrate[1/(x^2-x-1),{x,-3,3}]` (raizes golden) -> `Integrate::idiv` "does not converge"
- `Integrate[1/(x^4-x^3-1),{x,-2,2}]` (quartico irredutivel) -> idiv tambem
- `PrincipalValue -> True` devolve forma EXATA com radiciais: `(29-12 Sqrt[5])/11 Log[...]`

**Decisao:** manter o gate fail-closed atual (recusa nomeada para indecidiveis) como
contrato estavel. O card Sturm/bisseção NAO e feature nova: é o que DESTRAVA o canal PV
que ja existe mas fica inacessivel atrás do gate cego a irracionais. Sequencia registrada:
(1) isolamento de raizes reais do denominador via Sturm/bisseção sobre DensePoly;
(2) veredicto Divergent quando ha polo real interno (igualdade de tratamento com racionais);
(3) PV opt-in publicando valor exato quando convergente em PV (precedente WL acima).
Gatilho de execucao: proxima sobra de orcamento-TAMANHO ou primeiro consumidor real.
Custo estimado herdado da auditoria SHC-248 shape-A: ~80-150 LOC.

## DEC-FUT-02 — Corps dos metodos BDF / Rosenbrock
**Evidencia WL (medida):** `Method -> "BDF"` aceito direto em problema stiff (lambda=-1000);
opcao invalida gera mensagem que ENUMERA as validas
(`NDSolve::moptx: ImplicitOrder is not one of {MaxDifferenceOrder, VariableStepCoefficients}`).

**Decisao:** adiar corps (slots continuam recusando nomeadamente - NUM-03 preservada).
Quando implementados, obrigar: (a) opcoes proprias por metodo; (b) erro nomeado que enumera
o acepto (padrao moptx, ja imitado pelo bdmtd); (c) stiffness switching automatico apenas
depois de criterio empírico publicado (alinha com OAD-017). Sem mudanca de API agora.

## DEC-FUT-03 — select_subexpressions (face carimbo)
**Evidencia WL (medida):** nao existe verbo dedicado - extracao eh COMPOSICAO de primitivas:
`Extract[e, Position[e, Log[_]]]` e `Select[List @@ e, MatchQ[#, _Sin|_Log] &]`.
Pegadinha registrada: `Cases[e, Sin[_]]` devolve {} porque `Sin[z]^2` tem cabeca Power.

**Decisao (CORRIGIDA apos verificacao no codigo):** a face NAO e carimbo — `select_subexpressions`
esta IMPLEMENTADA em src/engine/composition.cpp:381 (coleta por ExpressionPredicate tipado,
via collect_matching) com canal try_select_subexpressions e recusa nomeada
"select_null_expression"; vazio legitimo = classe-L documentada. O enumerador publico
(Operation::SelectSubexpressions em status.cpp) casa com a funcao real.
Lacuna REAL restante vs WL: selecao por PADRAO estrutural (em vez de lambda-predicado em C++).
Card concreto: overload `select_subexpressions(expr, pattern)` apoiado no engine de patterns
ja landado (patterns.hpp Fase 2+: match/match_with_bindings/match_q reais) — ~50-80 LOC
reusando matcher + traversal existente. A pegadinha WL registrada (Sin[z]^2 tem cabeca Power)
deve inspirar pin de paridade nos testes do card.

## DEC-FUT-04 — fila "normatizar" do MIGRATION.md
**Estado:** ~centenas de sitios usam reject()/reject_overflow() com prosa livre;
composition.cpp:229 publica frase; fixed_point_structural_cycle sai com FailureKind::None.

**Decisao:** SEM migracao em massa agora (custo-TAMANHO + risco de churn em goldens).
Politica normativa: a matriz kFailureMatrix cobre somente motivos publicados por canais
TIPADOS (*_report/FailureKind); prosa livre permanece fora da norma ate ser tocada por
outro card (normatizar-on-touch). Os dois casos especiais ficam pinados como
conhecidos-registrados, sem acao.

*Apendice gerado em 2026-12-16; todas as saidas citadas foram executadas no kernel local.*

### DEC-FUT-01 etapa 3 — STATUS (atualização append-only, missão build-pv)

Passo (3) da sequência LANDED em `build-pv` (detalhe completo em `docs/bugfix_shc248.md` §8):
canal PV opt-in via campo existente `IntegrateOptions::principal_value` (default false intacto).
Medição adicional que CORRIGE a simetria suposta no apêndice: a PV NÃO exige "pares de polos com
resíduos opostos" — o cancelamento é LOCAL por polo simples; medido: `1/(x−1)+2/(x+1)` em [-2,2]
com PrincipalValue->True = Log[3] (resíduos desiguais convergem). O que permanece divergente com
flag é polo de ordem ≥ 2 ou na borda (idiv medido). Caso golden fecha só no WL (forma com Sqrt);
a casa recusa nomeadamente 'pv_exact_form_unsupported' — gap registrado como follow-up DEC-FUT-01b.

## DEC-FUT-05 — exact principal values over TRANSCENDENTAL pole lattices (future card, OPEN)

**Status:** registered by the OAD-104 session (owner ruling, option C). `integrate_definite` with
`IntegrateOptions::principal_value = true` currently issues a NAMED refusal (`Unevaluated` +
`NotSupported`, trace cause `pv_transcendental_unsupported`) whenever the integrand belongs to the catalog
TRANSCENDENTAL family (tan, sec, csc, cot and products/powers of them) and the lattice {pi/2+k*pi} or {k*pi}
intersects the interval. Nothing is claimed about convergence: the capability is absent and the refusal
says exactly that.

**What remains out of scope here (option A):** proving PV existence through a Laurent-order argument at each
lattice pole — mirroring the proof already used by the rational route — and publishing `PrincipalValueOnly`
with the exact logarithmic/secant form. Measured kernel witnesses (targets, not assumptions):
`Integrate[Tan[x],{x,0,8/5},PrincipalValue->True] = Log[-Sec[8/5]]`;
`Integrate[Sec[x],{x,0,8/5},PrincipalValue->True] = Log[1 + 2/(-1 + Tan[4/5])]`.
EVEN orders diverge even under the flag (`tan^2`, `Integrate::idiv` measured) and that verdict is already
published correctly as `Divergent` — it is not part of this future card.

**Trigger to schedule:** a real consumer requesting `PrincipalValue` on definite integrals whose integrands
are trigonometric. Without a trigger the gap stays visible through the typed channel and is never laundered
into a divergence claim. Full details: `docs/audit_ode_cycle.md`, section "OAD-104 — RESOLVED-per-owner-ruling-C".

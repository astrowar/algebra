# Spec de auditoria — Conjunto-de-soluções para equações TRIG em `solve` (domínio Real, mode Complete)

**Status:** ARTEFATO DE AUDITORIA (não toca produto). **Base citada:** `467de06`
(worktree descartável `C:/dev/algebra-shc-w2`). Missão ONDA-2, Delta 4 — transforma os
`SKIP-sem-spec` do §9 #5 (29/63 casos da frente slv em Onda-1) em julgamento auditável por forma.

**Procedência e limitação registrada:** os artefatos `.szwork/shc-slv/*` de Onda-1
(`cases_467de06.jsonl`, `verify_out.txt`) foram removidos do disco por coabitação antes desta
onda começar; a lista ORIGINAL dos 29 não é recuperável byte-a-byte. Esta spec, portanto,
**(a)** enuncia o contrato que `complete` deve publicar POR FORMA DE EQUAÇÃO TRIG, citando
file:line @467de06 do que o motor faz hoje, e **(b)** classifica cada FORMA da enumeração
reconstruída (`tools/audit/shcw2/delta4_solve_trig.cpp`, 27 casos, `delta4_engine.jsonl` +
`delta4_verdicts.txt`) como `motor-correto-conforme-contrato-atual` ou `lacuna-real`. Todo
SKIP futuro casa em uma destas linhas por forma.

---

## 1. Contrato vigente (o que o motor implementa em `467de06`)

Pipeline relevantíssimo: `solve()` canoniza `cond_equal` em diferença; recusas paramétricas vão
para `refusal_solution` (`src/solver/solve.cpp:534`); ali, **uma única recusa** sob domínio
Real tenta a família trig (`solve.cpp:541-543` → `solver_detail::trig_family_solution`,
`src/solver/trig_solve.cpp:442`); senão, equação ambígua-de-ramo cai em
`BranchLimited` VAZIO (`solve.cpp:545-552`; comentário contratual em `solve.cpp:506`:
"ausência ≠ vazio"); resto → `NotSupported` honesto.

Dentro de `trig_solve.cpp`:

| Mecanismo | file:line @467de06 | O que faz |
|---|---|---|
| `rational_within_unit` | `trig_solve.cpp:58` | prova estrutural \|c\|≤1 só em nó `Rational` concreto (Q exato, sem double) |
| `gated_family` | `trig_solve.cpp:108-123` | publica geradores ±/período; **fixa** `conditions = integer(symbol("k"))` (`:115`); status `Complete` se c RATIONAL, `BranchLimited` POPULADO caso contrário (`:117-119`) |
| `proved_out_of_range` | `trig_solve.cpp:125-131` | \|c\|>1 racional ⇒ `Complete` + conjunto VAZIO (legítimo, `proven_empty()==true`) |
| dobra B (mono) | `trig_solve.cpp:249-253` | sin/cos/tan(x)=c com x NU na incógnita |
| dobra C (afim) | `trig_solve.cpp:272-283` | argumento a·x+b com coeficientes concretos |
| `fresh_parameter` | `trig_solve.cpp:332` | parâmetro FRESCO com guarda de captura — usada **só** no sub-lote D (`:429`, zeros c=0 com arg simbólico) |
| gate do chamador | `solve.cpp:541` | exige `refused.size()==1` + `domain==Real` |

**Defeito central já julgado (SLVF-001, S1):** as dobras B/C fixam o parâmetro da família no
símbolo `"k"` (`:115`) SEM guarda de captura. Se a incógnita se chama `k`, a ligação publicada
`k ↦ arcsin(c)+2πk` SELF-REFERE: aplicá-la via `substitute()` (promessa do header,
`include/symmath/solver/solve.hpp:35-37`) itera ao ponto-fixo `k*=π/(1−2π)` — raiz FALSA.
Evidência Onda-2 reproduzida dps=60: resíduo 0.56021 (ver §3 abaixo, S17/S18).

## 2. Spec por forma — o que `complete` DEVE publicar

Legenda de classificação: **MC** = motor-correto-conforme-contrato-atual · **LR** = lacuna-real.

| # | Forma | Deve publicar (contrato desejável) | O que o motor faz @467de06 | Evidência (Onda-2) | Classe |
|---|---|---|---|---|---|
| T1 | `sin(f)=c`, f=nua/afim concreta, c∈ℚ, \|c\|≤1 | `{arcsin(c)+2πk, π−arcsin(c)+2πk}`, k∈ℤ, cond `integer(k)`, status `Complete` | exatamente isso (`:249-253`, `gated_family:108`) | S1,S2,S3,S12,S13,S14,S24: resíduo ≤1e-40 dps=60 p/ k∈{−2..2} | **MC** |
| T2 | `cos(f)=c` idem | `{±arccos(c)+2πk}` | idem (`:249-253`) | S5,S6: residuais ~0 | **MC** |
| T3 | `tan(f)=c` mono, c∈ℚ | `{arctan(c)+πk}` (tan sobrejetiva ⇒ sem caso vazio) | idem (`:249-253`) | S8,S9 ✓ | **MC** |
| T4 | `sin/cos(f)=c`, c∈ℚ, \|c\|>1 | `Complete` + ∅ (`proven_empty`) | `proved_out_of_range:125` | S4,S7 | **MC** |
| T5 | c NÃO-Rational (constante/opaco), \|c\| possivelmente >1 | ideal: refutação estrutural também p/ constantes nomeadas (§3#16); hoje: `BranchLimited` POPULADO sem claim de completude | `gated_family:117-119` | S10 (c=π/2>1: publicados valores cujo arco-inverso sai de ℝ), S11 (√2/2 opaco: residues ok mas valor passa por dobra de sinal estranha) | **MC** (contrato atual), observação **S5-info**: \|π/2\|>1 não provado (structural-range gap §3#16) |
| T6 | incógnita chamada `k` (colisão com o parâmetro da família) | parâmetro FRESCO guardado (`fresh_parameter:332`) — como o sub-lote D já faz (`:429`) | dobras B/C usam `symbol("k")` fixo (`:115`) ⇒ ligação self-referente; ponto-fixo publicado NÃO é raiz | S17: k*=−0.594639875554, resíduo 0.56021 (= SLVF-001 de Onda-1, reproduzido); S18: k*=−0.198213291851, resíduo 0.48042 (**extensão nova do gatilho a cos-mono**) | **LR — S1** (SLVF-001 + SLVF-006) |
| T7 | zeros `sin(a·x)=0`, a simbólico (sub-lote D) | `x=πk/a` com cond `nonzero(a)` (+real), parâmetro fresco | `Complete`, 1 gerador, ncond=2 (`:429` via `fresh_parameter`) | S19: resíduo ~0 p/ amostras racionais de a | **MC** |
| T8 | `sin(x)=a` (c simbólico) | idealmente condição \|a\|≤1 + família; hoje `BranchLimited` POPULADO | `gated_family` ramifica em BranchLimited | S20: resíduos ok nas amostras | **MC** (+nota: restrição \|a\|≤1 não publicada — candidato S5) |
| T9 | `tan(a·x+b)=c` afim concreta | mesma família de T3 reescalada: `(arctan(c)−b+πk)/a` | RECUSA: `unknown/not-supported` (`linear_argument` cobre sin/cos; tan-afim cai fora) | S15: nsol=0 | **LR — S3** (mesma técnica geral já existe; é wiring) |
| T10 | coeficiente na forma DIVISÃO (`sin(x/2)=c`) vs `*(1/2)` | mesmo tratamento (fold de potências numéricas, §3#13) | RECUSA apenas na forma `operator/` (`X()/number(2)` não parseia como coeficiente rational; `make_mul({x,rational(1,2)})` fecha — asymetria pinada em Onda-1 SLVF-004/watch-item §10.3) | S16: nsol=0 enquanto S12 (forma `\*½`) fecha | **LR — S3/S4** (§3#13; já watch-item de golden flip) |
| T11 | soma de duas funções (`sin x+cos x=0`) | redução a forma única (técnica exponencial/§3#5+#10) depois T1 | `BranchLimited` VAZIO (`branch_ambiguous_equation:521`, ausência≠vazio `solve.cpp:506`) | S21: nsol=0虽然 solução existe (x=−π/4+kπ) | **LR — S3** (ausência honesta onde técnica geral cobriria) |
| T12 | potência de função (`sin²x=¼`), igualdade de duas formas trig (`sin2x=sin x`) | fora do domínio das dobras (gate exige UM nó Fn por termo, `split_trig_difference:~37-55`) | `unknown/not-supported` honesto | S22,S23 | **MC quanto ao contrato** (recusa nomeada); cobertura = técnica geral ausente (§3#5/#10) — contar como LR suave |
| T13 | não-trig transcendentais (`exp(x)=2`) | fora do escopo trig | `unknown/not-supported` | S26 | **MC** (escopo declarado) |
| T14 | sistema trig multi-incógnita | fora das dobras (gate `refused.size()==1`) | `unknown` com `failure=invalid-argument` | S27 | **MC**-com-observação **S5**: kind de falha `invalid-argument` parece diagnóstico indevido para forma-legítima-fora-de-escopo |

### Contagem da enumeração reconstruída (27 casos)
`VERIFICADO` 14 · `PROVEN-EMPTY`(correto) 2 · `RAIZ-FALSA-CAPTURA`(S1, T6) 2 ·
skip-class mapeados: T9 (tan-afim) 1 · T10 1 · T11 1 · T12 2 · T13/T14 2 (REGISTRO) ·
T5-sem-amostra-real 1 (S10, registrado como observação) · controles 3.
Os 29 SKIP originais de Onda-1 mapeiam nessas formas; qualquer SKIP-sem-spec novo deve ser
classificado nesta tabela por forma antes de receber severidade.

## 3. Evidência numérica (todas rotuladas)

- `numeric-evidence` dps=60 (mpmath), tol 1e-40, amostras k∈{−2..2} e parâmetros livres ∈ℚ⁺:
  `tools/audit/shcw2/delta4_verdicts.txt`, resultados máquina em `delta4_results.json`.
- Reprodução SLVF-001: S17 gerador 2 → ponto-fixo −0.594639875554…, resíduo |sin| = 0.56021
  (idêntico ao medido em Onda-1 ⇒ regressão estável do defeito em `467de06`).
- Extensão NOVA (registro `SLVF-006`): S18 `cos(k)=1/2` incógnita `k` → ponto-fixo
  −0.198213291851, resíduo 0.48042 ≠ 0 ⇒ o S1 não é exclusivo da família-zero; atinge o
  gatilho mono-cos quando a incógnita colide com o nome do parâmetro.
- Selftest anti-mudez do verificador: 11 claims corrompidas detectadas (`delta4_verdicts.txt`).
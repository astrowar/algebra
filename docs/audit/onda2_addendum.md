# Addendum ONDA-2 — fechamento dos deltas pendentes (§9 de `shortcut_masking_report.md`)

**Base auditada:** `467de06` (worktree descartável próprio `C:/dev/algebra-shc-w2`; builds e
binários untracked ali; patches NUNCA commitados). **Escrita desta onda:** apenas
`tools/audit/shcw2/**`, `docs/audit/**`. Numeração de fichas CONTINUA a da Onda-1 por frente.
Vereditos por variante em `tools/audit/shcw2/delta{1,2,3,4}_verdicts.txt` (saídas do motor em
`delta{1,3,4}_engine.jsonl`, `probes_g6g9.jsonl`).

> Nota de procedência: os artefatos `.szwork/shc-*` da Onda-1 foram removidos do disco por
> coabitação antes desta onda. Os dois itens que dependiam deles (§9 #5 lista original dos 29
> skips; corpo das fichas antigas) foram reativados a partir do relatório consolidado + nova
> enumeração re-executada em `467de06`; nada foi reinventado a partir de memória não verificável.

---

## SHC-LIM-06 — Delta 1: os 4 casos paramétricos de LIMITES destravam UNVERIFIABLE-PARAMETRIC

Frente shc-lim · registros `SHC-LIM-06` (+ gap nomeado `G-HYP-LIM`) · evidência em
`delta1_engine.jsonl` / `delta1_verdicts.txt` (sympy.limit exato + numeric-evidence dps=80).

Método: instanciar `a`,`b`,`z` em racionais concretos (o limite resultante ganha referência
numérica independente) e, separadamente, exercitar a rota ASSUMPTIONS (`positive(a)` etc.).

| Caso | Simbólico (sem hipótese) | Instanciado | Veredito |
|---|---|---|---|
| A13 `sin(a·x)/x@0=a` | motor publica `Exists a` SEM nenhuma hipótese | a∈{2, −7/3, 1/5}: motor==sympy EXATO | **resolvido-ganhamente / verificado** ×3 |
| B09 `(e^{ax}−1)/x@0=a` | idem, publica `a` | a∈{2, −7/3}: EXATO | **resolvido-ganhamente / verificado** ×2 |
| B02 `(e^{ax}−e^{bx})/x@0=a−b` | `unknown` | (2,−3)→5; (7/3,1)→4/3 — forma fechada existe (sympy), motor `unknown` | **permanece ausente = AUSÊNCIA-LACUNA** (S3, §3#4 reforçada: valor exato conhecido) |
| A16 `(1+z/x)^x@0` | `unknown` | z∈{5, ½} em 0+: limite=1 (sympy+numérico); z=−5: base negativa ⇒ fora de ℝ (ausência coerente c/ domínio) | **permanece AUSÊNCIA-LACUNA** ×2 + 1 DOMÍNIO-FORA-de-ℝ |

Rota ASSUMPTIONS (**gap nomeado `G-HYP-LIM`, candidacy a decisão — NÃO bloqueio silencioso**):
a API `limit(expr, point, assumptions, options)` (`include/symmath/calculus/limit.hpp:78`)
ACEITA `Assumptions` (`positive(a)`, `nonzero(a)`), porém `src/calculus/limit_detail.cpp` não
consulta `has_positive/has_nonzero` em NENHUM caminho (grep @467de06: únicos consumidores são
`diff_detail.cpp:180/:185` e `integ_detail.cpp:741`). Behaviour idêntico com/sem hipóteses nas
8 variantes simbólicas (`ncond=0` sempre). Ou seja: declarar `a>0` não muda nada hoje — para os
casos A13/B09 isso é inócuo (o motor já publica o valor simbólico), mas para B02/A16 a ausência
persistiria mesmo com hipóteses declaradas. Decisão de produto pendente: consumar Assumptions em
limit ou remover/restringir o parâmetro da API. Severidade proposta: S3-API (não conta como S1–S5
do produto central; registrada como candidacy).

Selftest anti-mudez: 5 claims corrompidas detectadas (`delta1_verdicts.txt`).

## SHC-LIM-07 — Delta 3/F3: técnica serie+termo-líder AUSENTE confirmado em 6 formas NÃO-paramétricas

Frente shc-lim · registro `SHC-LIM-07` (S3) · `delta3_engine.jsonl` linhas F3-*.

B3 comparendo os ganchos CPL contra o caminho geral independente (sympy.limit bilateral,
laterais concordantes): `sin(3x)/(2x)→3/2`, `(sec x−1)/x²→1/2`, `tan x/x→1`, `log(1+2x)/x→2`,
`(√(1+x)−1)/x@0+→1/2` — TODOS `unknown` no motor onde a técnica série cobriria;
`(e^x−1−e^{−x})/(3x)` diverge ±∞ (laterais discordantes — também sem resposta). Isto quantifica
§3#4 (consumir series.ts) e reforça a shape-dependência §3#14: a MESMA família `sin(kx)/(mx)`
fecha quando o gancho casa (Delta-1: `sin(2x)/x→2` OK) e cai em unknown quando a estrutura muda
(`sin(3x)/(2x)`). Nenhuma publicação ERRADA observada → severidade mantida S3, sem S1 novo.

## SHC-DIF-11 — Delta 2: DER-G6/DER-G9 destravam SKIP (catálogo `Sign` no verificador)

Frente shc-dif · registro `SHC-DIF-11` (OK — resolvido-ganhamente) ·
`verify_diff_w2.py` + `probes_g6g9.jsonl` + `delta2_verdicts.txt`.

O SKIP de Onda-1 era limitação do VERIFICADOR ("sign nativo fora do catálogo"), não do produto.
Correção dentro de `tools/audit/`: cópia do `verify_diff.py` da frente dif com três extensões
documentadas no cabeçalho: (i) catálogo `sign` em `ev()` por ramificação (x≠0: ±1 via mpmath;
**x=0: Skip explícito "no-ditio"** — nunca valor inventado); (ii) tradução `sign→sp.sign` em
`to_sp` e símbolos reais na rota de derivação exata (d/dx|x| via sympy = `sign(x)` para x real);
(iii) correção herdada `arcsin→sp.asin` (AttributeError latente no original degradava casos
arcsin a BLOQUEADO-exatica). Resultado:

- `DER-G6-abs-x-nonzero`: d/dx|x| = sign(x) → **OK** nos pontos ±3/5 (value-sign check).
- `DER-G9-abs-x-times-x`: d/dx(|x|·x) = sign(x)·x + |x| → **OK (exact-evidence)** em 2 pontos.

Selftest anti-mudez específico: sign(+1) em x<0 → FAIL; +1 no topo → FAIL; sign(0) → Skip
honrado. Verificador provado não-mudo antes dos vereditos acima.
Consequência para ficha `SHC-DIF-02` (catálogo FnKind): o nó Sign permanece AUSENTE DO PRODUTO
(`diff_detail.cpp:232-254`), mas agora temos confirmação independente do comportamento observado
pelo probe; a lacuna S3 da ficha permanece válida como lacuna de cobertura do produto.

## ALG-007 — Delta 3/F1: famílias impróprias de `apart` provam o descarte de Q(x) ALÉM do golden

Frente shc-alg · registro `ALG-007` (S1 — família do ALG-001) · `delta3_verdicts.txt` linhas F1-*.

B3 com referencia EXATA (sympy `apart` completo vs motor): em toda fração IMPRÓPRIA sob SUCESSO
(`reason==nullptr`), motor-publicado − caminho-geral = **Q(x) polinomial EXATO**:

| Variante | Motor (SUCESSO) | ref−motor = Q(x) |
|---|---|---|
| F1-00 `(x²+1)/(x²+x)` [golden cristulado] | `1/x − 2/(x+1)` | `1` |
| F1-01 `x²/(x+1)` | `1/(x+1)` | `x − 1` |
| F1-03 `(2x²+3x+1)/(x+2)` | `3/(x+2)` | `2x − 1` |
| F1-04 `(x⁴+x)/(x²−1)` | `1/(x−1)` | `x² + 1` |

Controles PRÓPRIOS (F1-06/07) coincidem com o caminho geral ⇒ o defeito é exclusivo de
impróprias, exatamente o padrão "descarte silencioso de informação já calculada"
(`proper_part` calcule-o-via `canon_poly_div` em `src/algebra/rational.cpp:265-270` e devolve só
o resto a `partial_fractions` `:300-303`). Recusas honestas preservadas: F1-02
(`partial_fractions_failed`), F1-05/F1-08 (`pole_shape_unsupported`). Confirma §3#1 (rank 1) sem
mudança de ranking; handoff §10.1 (repinar golden + contrato `:62` no mesmo lote) inalterado.

## INT-006 — Delta 3/F2: parciais paramétricas — lacunas confirmadas com forma fechada; fechamentos verificados

Frente shc-int · registro `INT-006` (S3, corrobora INT-001) · `delta3_verdicts.txt` linhas F2-*.

- F2-01 `(ax+b)/(x²+bx)` (disc=b², quadrado de símbolo simples — o caso-base Symbol ausente):
  motor `unevaluated/not-supported`; sp.integrate fecha `log(x)+(a−1)·log(x+b)` ⇒ **AUSÊNCIA-LACUNA**.
- F2-05 `1/(x²+ax+1)` (disc genérico simbólico): idem, forma fechada existe (ramos log) ⇒ Ausência-Lacuna.
- Fechamentos do motor TODOS verificados pelo oráculo de derivação (d/dx(valor)==integrando em
  amostras racionais finitas, domínio respeitado): F2-02 `(ax+b)/(x²−b²)` (paramétrica!),
  F2-03 `1/(x²−a²)`, F2-04 `x/(x²−a²)`, F2-06 `(2x+1)/(x²+x)`, F2-07 `(x+1)/(x²+x)`,
  F2-08 `1/(x²−4)` ⇒ **ZERO WRONG** nas rotas que disparam; a assimetria F2-01-vs-F2-02
  (disc chega como `Pot` vs soma) reproduz exatamente o mecanismo nomeado em INT-001.

Sem mudança de ranking em §3 (#3 mantém-se rank 3 da coluna impacto; evidencia maior).

## SLVF-006 — Delta 4: extensão do S1 de captura (mono-cos com incógnita `k`)

Frente shc-slv · registro `SLVF-006` (S1) · `delta4_verdicts.txt` S17/S18, dps=60 tol 1e-40.

`cos(k)=1/2` com incógnita chamada `k`: gerador publicado `k ↦ arccos(½)+2πk` self-refere;
ponto-fixo da auto-aplicação literal = **−0.198213291851**, resíduo |cos(k*)−½| = **0.48042 ≠ 0**.
Reproduz também o caso original `sin(k)=0` byte-idêntico ao de Onda-1 (k*=−0.594639875554,
resíduo 0.56021). Conclusão: o gatilho NÃO é exclusivo da família-zero — atinge as dobras B/C
quando unknown==`k`, confirmando a técnica geral §3#2 (generalizar `fresh_parameter()`
`trig_solve.cpp:332/:429` às dobras `:115/:252/:277`). Pré-requisito de golden continua:
nenhum goldenexercita unknown==`k` (verificado em Onda-1 §10.2).

## SLVF-007 — Delta 4: spec pública producida; classes dos skips classificadas

Frente shc-slv · registro `SLVF-007` (classificado-auditável) · artefato
**`docs/audit/solver_solution_set_spec.md`** (contrato por forma T1–T14 + classificação
MC/LR + file:line @467de06).

Da enumeração reconstruída de 27 casos: 14 VERIFICADO, 2 PROVEN-EMPTY corretos, 2 RAIZ-FALSA
(SLVF-006), lacunas reais classadas: tan-afim (S15 → LR-S3), coeficiente-forma-divisão (S16 →
LR-S3/S4, watch-item §10.3), soma-duas-fns (S21 → LR-S3), potência-de-função/duas-formas
(S22/S23 → recusa nomeada contratual, cobertura = técnica geral §3#5/#10), sistema multi-incógnita
(S27 → `failure=invalid-argument` sobre forma legítima: observação S5-diagnóstico). Controles
não-trig fora de escopo declarado. Limitação registrada: a lista ORIGINAL dos 29 SKIP foi perdida
com os `.szwork` (coabitação); a spec mapeia SKIPs por FORMA, cobrindo qualquer instância futura.

---

## Itens que PERMANECEM bloqueados (motivos concretos, re-confirmados nesta onda)

| §9 item | Estado após Onda-2 | Motivo |
|---|---|---|
| #1 `DER-A12-user-rule-h` | **BLOQUEADO** (inalterado) | nó opaco `cfn:h`; verificar exigiria reimplementar a regra do usuário → viola independência. Por design. |
| #3 `DER-E7`/`DER-G10` | SKIP intencional (inalterado) | son somente-registro por design do probe. |
| #4 quatro paramétricos | **RESOLVIDO-GANHAVAMENTE** (ver SHC-LIM-06) — B02/A16 permanecem AUSÊNCIA-LACUNA com valor exato conhecido (não mais "unverificável"); gap G-HYP-LIM nomeado p/ decisão | — |
| #5 29 SKIP-sem-spec | **RESOLVIDO-VIA-SPEC** (ver SLVF-007 + `solver_solution_set_spec.md`); caveat: lista original perdida, spec opera por forma | — |
| #7 `ALG-003`/`SHC-DIF-04` | PENDENTE triagem humana (INALTERADO — não promovido) | decisão de contrato é do dono do produto |

## Placar de severidade ATUALIZADO (cross-frente, pós-Onda-2)

| Severidade | Onda-1 | Onda-2 | Onde (novidades em negrito) |
|---|---|---|---|
| S1 | 2 | **3 (+famílias)** | `ALG-001` **+ALG-007** (família Q(x): 4 variantes exatas) · `SLVF-001` **+SLVF-006** (captura estende a mono-cos) |
| S2-candidato | 1 | 1 | `ALG-003` (triagem humana, inalterado) |
| S3 | 9 | 9 (+3 regs novos) | anteriores + **SHC-LIM-06** · **SHC-LIM-07** · **INT-006** (+LRs classificados em SLVF-007); **+G-HYP-LIM** como candidacy API fora da escala S1–S5 |
| S4 | 3+1 cand. | 3+1 cand. | sem mudanças de classe |
| S5 | 6 | 6+2 info | + observações T5 (\|π\|>1 não provado) e S27 (`invalid-argument` diagnóstico) na spec |
| OK/fechados | 6+2 fixed | +**2** | **SHC-DIF-11** (G6/G9 verificados) · resolvido-ganhamente A13/B09 (Deltas 1) |
| BLOQUEADO | 1 | 1 | apenas #1 (`DER-A12`), por design |

Linhas novas em `shortcut_failures.jsonl`: **7** (`SHC-LIM-06`, `SHC-LIM-07`, `SHC-DIF-11`,
`ALG-007`, `INT-006`, `SLVF-006`, `SLVF-007`) → total 41. Orçamento Delta-3 (**≤60 variantes novas**): gastas **23**
(F1=9 · F2=8 · F3=6), priorizando fronteira/S1 — nada diferido por estouro; as demais evidências
desta onda (Deltas 1/2/4) não consomem esse orçamento.
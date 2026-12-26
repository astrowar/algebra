# Caça de bugs no REPL com `tools/repl_gen_mutate.py` — 2026-12-26

> Caça guiada pelo gerador combinatório do REPL (`ui/build-adapter/smu_adapter -c`).
> Achado = `CRASH` (rc < 0), `TIMEOUT` (sem resposta em `--timeout`) ou `NONDET`
> (duas execuções divergem). Recusa honesta (`rc 1`, "recusado") e resposta
> normal contam como OK. **Caça encerrada em 2026-12-26 (16:54 -0300):** 3
> agentes paralelos (`hunt-repl-20`) concluíram — ver apêndice §6.

## 1. Melhoria do gerador (pré-requisito da caça)

`tools/repl_gen_mutate.py` foi estendido antes da caça (mesmo diff não
commitado em `tools/repl_gen_mutate.py`):

- **Variáveis além de `x`:** `make_leaves(var)` / `leaves_for_vars()` e flag
  `--vars` (padrão `x,u,y,t`; universo `x,u,y,t,z,v`). `random_tree` é
  centrada numa variável por árvore, com contaminação cruzada (ex.:
  `diff(...,u)` de expressão em `x`).
- **Wrappers por variável e aninhados (~45 novos):** `diff_u/t/z/v`,
  `intg_u/t/z/y`, `lim_u/t/z`, `lim_x_m1`/`lim_x_p1`, `taylor_u/t/z`,
  `solve_u/t/z/v`, `diff_x3`, `D_x/D_u/D_t/D_x2`, `substitute`
  (`sub_x_u`, `sub_u_x`, `sub_x_2x`, `sub_u_x2`), `diff(intg(E,x),x)`,
  `intg(diff(E,u),u)`, `apart`, `full_simplify`, `power_expand`,
  `trig_factor`, `refine`, `numv20`…
- **Estranheza (`--weird`, ativo por padrão):** folhas `x^0`, `1/x`, `3!`,
  `-x`, `x²−1`, decimais, `pi/e/I`, coeficientes `A/a/b/k/n`, produtos
  cruzados; transformações recíproco `1/n`, potência de nó, menos de nó,
  renomeação de variável no modo `expand`.
- **`parse_seed` reescrito** como parser recursivo-descendente (atomos,
  `Fn(args)`, parens, `+ - * / ^`, `!`, menos unário). O anterior só aceitava
  cadeias `Fn(Fn(x))` e quebrava em seeds binárias como
  `arccos(x)^2*cosh(x)`.

## 2. Lotes executados (adapter em `ui/build-adapter/smu_adapter`)

| Lote | Modo | Depth | Seed | Variantes | Achados | Desfechos |
|---|---|---:|---:|---:|---:|---|
| `hunt_r3_s1.json` | random | 3 | 1 | 6000 | 0 | OK 4289 / REFUSAL 1711 |
| `hunt_r4_s2.json` | random | 4 | 2 | 6000 | 0 | OK 4678 / REFUSAL 1322 |
| `hunt_exp_s3.json` | expand | 2 | 3 | 2800 | **28** | OK 2208 / REFUSAL 564 / TIMEOUT 28 |
| `hunt_exp_s4.json` | expand | 2 | 4 | 3600 | **39** | OK 2874 / REFUSAL 687 / TIMEOUT 39 |
| `hunt_a1_random_d3_s11.json` | random | 3 | 11 | 2560 | 0 | OK 1961 / REFUSAL 599 |
| `hunt_a1_random_d4_s12.json` | random | 4 | 12 | 2560 | 0 | OK 1974 / REFUSAL 586 |
| `hunt_a1_random_d4_s13.json` | random | 4 | 13 | 2880 | 0 | OK 2311 / REFUSAL 569 |
| `hunt_pilot2.json` | gen | 3 | 21 | 1500 | 0 | OK 963 / REFUSAL 537 |
| `hunt_a3_31.json` | expand | 2 | 31 | 1000 | 0 | OK 762 / REFUSAL 238 |
| (probes `hunt_*probe.json`, `hunt_pilot.json`) | misto | — | — | 580 | 0 | — |

Parâmetros comuns: `--jobs 10 --timeout 3`, `--funcs` = catálogo completo
(`sin,cos,tan,exp,sinh,cosh,arctan,abs,log,tanh,arcsin,arccos,gamma,erf,floor,sign`),
`--vars x,u,y,t,z,v`. Os lotes `expand` usaram seeds de funções de domínio
restrito: `arccos(x)*cosh(x)`, `arcsin(x)*exp(x)`, `exp(x^2)`, `log(x^2-1)`,
`gamma(x)`, `erf(x)*cos(x)`, `floor(x)*sin(x)`, `sign(x)*exp(x)`, `abs(x)^2`,
`1/(x^2+1)`, `log(1/x)`, `arcsin(u)*exp(u)`, `arccos(t)*sinh(t)`…

**Total medido: 28.440 variantes, 67 achados (todos `TIMEOUT`), 0 `CRASH`,
0 `NONDET`.**

## 3. Achados — uma única classe de causa-raiz

Deduplicando por `(status, expr, wrapper)`: **67 achados distintos, 23
expressões distintas**. Todos são `intg` (indefinida, `,x,0,1` e `,x,-1,1`)
de produtos envolvendo **`arcsin`/`arccos` multiplicados por `cosh`/`sinh`/
`exp`** — ou seja, integração por partes em loop/semi-loop, não 20 bugs
independentes:

```text
TIMEOUT intg(arcsin(x)*cosh(x),x)          # verificado: rc 124 em 8s
TIMEOUT intg(arccos(x)*cosh(x),x)          # verificado: rc 124 em 8s
TIMEOUT intg(arcsin(x)*exp(x),x)           # verificado: rc 124 em 8s
TIMEOUT intg(arcsin(x)*cos(x),x)           # verificado: rc 124 em 8s
TIMEOUT intg(arccos(x)*cosh(x),x,0,1)      # verificado: rc 124 em 8s
```

As 23 expressões distintas (todas `TIMEOUT` em `intg`/`intg01`/`intg_m11`):

1. `(((arccos(x)*cosh(x))*sin(x))*(arccos(x)*cosh(x)))`
2. `(((arccos(x)*cosh(x))+erf((x/3)))+erf((x/3)))`
3. `(((arccos(x)*cosh(x))+exp(x))+(arccos(x)*cosh(x)))`
4. `(((arccos(x)*cosh(x))+gamma(x))+(arccos(x)*cosh(x)))`
5. `(((arccos(x)*cosh(x))+tan((A*x)))+arcsin(x))`
6. `(((arccos(x)*sinh(x))*arccos(x))+(arccos(x)*cosh(x)))`
7. `(((arcsin(x)*cosh(x))+arccos((x/3)))+exp(x))`
8. `(((arcsin(x)*cosh(x))+arctan(x))+(arcsin(x)*cosh(x)))`
9. `(((arcsin(x)*cosh(x))+cos((A*x)))+(arcsin(x)*cosh(x)))`
10. `(((arcsin(x)*cosh(x))+exp(x))+(arcsin(x)*cosh(x)))`
11. `(((arcsin(x)*cosh(x))+gamma(x))+(arcsin(x)*cosh(x)))`
12. `(((arcsin(x)*exp((x/3)))*arcsin(x))*(arcsin(x)*arcsin(x)))`
13. `((cosh(x)*(cosh(x)*arcsin(x)))*sinh((x/3)))`
14. `((cosh(x)*(cosh(x)*arcsin(x)))+cos((x/3)))`
15. `((cosh(x)*(cosh(x)+arccos(x)))+(arccos(x)*cosh(x)))`
16. `((cosh(x)*(cosh(x)+cosh((x/3))))*(arcsin(x)*cosh(x)))`
17. `((cosh(x)*(cosh(x)+exp(x)))*(arccos(x)*cosh(x)))`
18. `((cosh(x)*arcsin(x))*((cosh(x)*arcsin(x))+exp((x/3))))`
19. `((cosh(x)*arcsin(x))*((cosh(x)+abs(x))*cosh(x)))`
20. `((cosh(x)*arcsin(x))*(arcsin(x)*(arcsin(x)+floor(x))))`
21. `((cosh(x)+arcsin((A*x)))*((cosh(x)+arccos((x/3)))+cosh(x)))`
22. `((floor((A*x))+(floor((A*x))+sinh((x/3))))*(arcsin(x)+floor((A*x))))`
23. `(exp((x/3))+(exp((x/3))*arccos(x)))`

Os 5 repros mínimos acima foram re-verificados isoladamente (sem pipe):
`timeout 8 … ; rc=124` (sem saída). O menor achado expandido é #23
(`(exp((x/3))+(exp((x/3))*arccos(x)))`, 35 chars).

## 4. Resultados negativos (também são evidência)

- `gen`/`random` depth 3–4 com todas as funções/variáveis: **0 achados em
  ~23 mil variantes** — o motor é robusto a aninhamento/permutações
  aleatórias e a derivadas/limites/taylor/solve fora de `x`.
- `expand` depth 2 com seeds sem `arcsin`/`arccos` (`log`, `gamma`, `erf`,
  `floor`, `sign`, `exp(x^2)`, `tan^2`, `1/(x^2+1)`): **0 achados** no lote
  inicial (`hunt_a3_31.json`, 1000 variantes). As caçadas paralelas
  (`hunt-repl-20`) acharam uma **segunda família** — ver §6.

## 5. Próximos passos

1. **Corrigir a causa-raiz** (não os 23 sintomas): investigar o loop de
   `integrate`/`ibp` para `arcsin`/`arccos` × exponencial/hiperbólica —
   custo explosivo em vez de recusa honesta ou primitiva verificada.
   Precedente no HEAD `36be544d`: guarda afim de `ibp_alone_row` (só
   `ArcSin`/`ArcCos`) e `next_orbit_element` → `optional` em
   `integ_closure`.
2. Ao corrigir, pin de regressão C++ com os 5 repros mínimos e re-rodar
   `hunt_exp_s3`/`hunt_exp_s4` (seeds 3/4, depth 2, `--timeout 3`) até
   `TIMEOUT: 0`.
3. Manter `tools/repl_gen_mutate.py` versionado com a melhoria (§1) e
   re-rodar a caça após cada fix de `intg`.
4. Segunda família (§6): investigar o custo de `diff(...,x,3)` em
   `exp(base^expoente)` — hoje termina em recusa honesta
   (`text_capacity_exceeded`), mas acima de 3s; o teto de custo precisa
   ser atingido mais cedo (ou a derivada se expandir sem explodir).

## 6. Apêndice — caça paralela `hunt-repl-20` (concluída)

Três agentes rodaram lotes independentes (`--jobs 6 --timeout 3`, alguns
com `--twice`), totalizando **61 arquivos de resultados em `/tmp/hunt_*.json`,
188.400 variantes somadas**. Deduplicado por `(status, expr, wrapper)`:
**81 achados distintos, 37 expressões distintas — todos `TIMEOUT`, nenhum
`CRASH`/`NONDET`**:

| Wrapper | Achados distintos |
|---|---:|
| `intg` | 23 |
| `intg01` | 22 |
| `intg_m11` | 22 |
| `diff_x3` | 13 |
| `intg_diff` | 1 |

Por agente:

- **`hunt-diff-taylor`** — 63.200 variantes, **11 achados** (todos `diff_x3`).
- **`hunt-gen-vars`** — 91.200 variantes (24 lotes, seeds 21–44), **1 achado**:
  `intg_diff` de `arcsin(cos((0-x)))` (TIMEOUT, re-verificado: `rc 124` em
  8s). Mesma família `arcsin`.
- **`hunt-expand-nonarcsin`** — 14.000 variantes (14 lotes, seeds 31–44),
  **2 achados**, ambos `diff_x3`.

### Segunda família: `diff_x3` lento em `exp(base^expoente)`

13 expressões distintas, padrão `exp( f(x)^g(x) )` com base/expoente
dependentes de `x` (nada de `arcsin`/`arccos`, nada de `intg`):

```text
exp((((x*sin((x/3)))+x)^(x+tan((A*x)))))
exp((((x+cos(x))*sin((A*x)))^(x+cos(x))))
exp((((x*tan((A*x)))*tanh((A*x)))^(x*tan((A*x)))))
exp((((x+cosh((x/3)))+sin(x))^(x+cosh((x/3)))))
exp((((x+erf((A*x)))^2)^(x+erf((A*x)))))
erf(((((x*u)+(pi*x))+((x*u)*(x*u)))/tanh(exp(((2*x)+1)))))
erf(((exp((1-x))^(((2*x)+1)*(x-1)))-sinh(((2*x)+1)))))
… (ver /tmp/hunt_a1_*.json e /tmp/hunt_a3_*.json)
```

**Nuance de severidade (re-verificado isoladamente):** diferente da família
`intg`/`arcsin`, que pendura além de 8s (`rc 124`), os casos `diff_x3`
**terminam** — em até 8s devolvem recusa honesta:

```text
$ diff(exp((x+cosh(x))^(x+cosh(x))),x,3)   # rc=1, <text_capacity_exceeded>
$ diff(exp((x^2)^(x^2)),x,3)               # rc=1, <text_capacity_exceeded>
```

Ou seja: é um problema de **custo** (explosão de texto antes do teto), não
um hang. Ainda conta como `TIMEOUT` no critério de `--timeout 3` do gerador,
mas a correção é de performance, não de loop infinito.

## 7. Modo `bound` complicado (2026-12-26, após a caça paralela)

`--mode bound`: core `intg(E, v, lo, hi)` com `hi` = parâmetro simbólico
(`x, x², sin(x), exp(x), a, b, 1/x, tan(x)`…) ou numérico (1, −1, π —
~40%, onde o motor entra na integração), depois 1–3 camadas (`^2`, `1/…`,
`exp/log/sin/gamma/erf(…)`, soma/produto com outra integral, integral DE
integral) e só então `diff/lim/taylor/solve/simplify/numv`.

| Lote | Seed | Timeout | Variantes | Achados |
|---|---|---:|---:|---:|
| bound (FUNCS base) | 99 | 3s | 300 | 0 |
| bound (FUNCS base) | 100 | 2s | 300 | 0 |
| bound (catálogo completo, seeds de integrando) | 101 | 2s | 300 | 0 |
| bound (catálogo completo, 40% limites numéricos) | 102 | 2s | 300 | 0 |
| **bound (seeds `arcsin/arccos × exp/cosh` em 30% dos núcleos)** | **103** | **2s** | **300** | **43 TIMEOUT** |

O ponto cego era o integrando: `random_tree` raramente gera o produto exato
`arcsin(x)*cosh(x)`. Com seeds de integrando de custo alto semeados
(`arcsin(x)*cosh(x)`, `arccos(x)*exp(x)`, `arcsin(x)^2*cosh(x)`, `log(x)*exp(x)`…,
`BOUND_SEED_INTEGRANDS`), o modo `bound` achou **43 comandos distintos**
(8 `eval`, 6 `diff`, 14 `lim`, 4 `taylor`, 6 `solve`, 3 `simplify`, 2 `numv`),
**todos** contendo `arcsin`/`arccos` no integrando — mesma causa-raiz da §3,
mas agora propagada por integrais aninhadas com limites simbólicos:

```text
TIMEOUT diff(((((intg(arcsin(x)*cosh(x),x,-x,pi))^1/2)^-2)-...),x)
TIMEOUT eval((intg(intg(intg(arcsin(x)^2*cosh(x),x,-1,-1),u,0,b),x,-1,1/x))^-2)
TIMEOUT lim((1/(intg(arcsin(u)^2*cosh(u),u,0,x^2))),x,0)
TIMEOUT solve(((1/(intg(arccos(t)*cosh(t),t,0,x^3))))^3==1,x)
```

Ou seja: complicar **expõe** a família, não cria família nova. Corrigir o
loop de `intg` para `arcsin`/`arccos` × exponencial/hiperbólica deve zerar
os 67 achados da §3 **e** os 43 do `bound` — critério de regressão:
re-rodar `hunt_exp_s3`, `hunt_exp_s4` e `/tmp/bound_hunt_s103.json`
(seed 103, `--timeout 2`, `--twice`) até `TIMEOUT: 0`.

## 8. Correção da causa-raiz (2026-12-26, após instrumentação)

**Diagnóstico (medido com instrumentação temporária em `integrate_node`):**
`intg(arcsin(x)*cosh(x),x)` fazia ~300 chamadas de `row_parts` a profundidade
15–17, com o expoente de `(1−x²)` subindo −1/2 → −3/2 → −5/2 → −7/2 → −9/2 →
−15/2 e coeficientes 105, 945, 135135 — cadeia sem progresso.

**Causa:** `pick_liate` ordena Radicate (3) antes de Trig (4); em
`cosh(x)·(1−x²)^(−3/2)`, `u` virava o radical e `du` carregava o mesmo
`(1−x²)` com expoente um passo mais negativo — residual estritamente pior.
LIATE pressupõe `du` mais simples; para radicais de expoente negativo, não é.

**Fix (2 pontos, em `src/calculus/integrate.cpp`, sem tetos/gambiarras):**

1. `pick_liate`: radical de expoente **negativo** nunca é `u` (expoente
   positivo continua elegível — `√x → 1/(2√x)` simplifica).
2. `row_parts` e `ibp_alone_row`: a trilha por caminho agora empurra também
   o integrando **filho** (`v_prim` e `rest_expr`), cortando reingresso
   imediato do mesmo subproblema.

**Verificação:**

- `intg(arcsin(x)*cosh(x),x)`, `arccos(x)*cosh(x)`, `arcsin(x)*exp(x)`,
  `arcsin(x)*cos(x)` e o definido `,0,1`: hang (>8s) → recusa honesta
  `<no_verified_primitive>` em <6s (sem primitiva elementar verificável).
- Casos fecháveis intactos: `intg(arcsin(x),x)`, `sin(x)*cosh(x)`, `log(x)`,
  `exp(x)*cos(x)`, `x·√(1−x²)`.
- Regressão C++: cenário `arcsin_cosh_nao_travando` em
  `tests/integration_closure_abs_test.cpp` (5 checks).
- Caça re-rodada: `hunt_exp_s3` 28 → **0** achados (2800 variantes);
  `bound` seed 103: 43 → **0** achados (300 variantes, `--twice`).
- Suíte `ctest -j10`: 43/45 — as 2 falhas (`math_algebra`,
  `math_algebra_rational_reduce`, `algebra_rr_tamanho_corte_256`) são
  **pré-existentes no HEAD limpo** (verificado com `git stash`).

## 9. Linhas do G&R implementadas (páginas `dev/integrals/transcricoes/`)

Levantamento das transcrições do Gradshteyn & Ryzhik (994 páginas): as
famílias que o motor recusava tinham fórmula fechada explícita em
§2.81–2.83 (`pagina_0290–0291.md`):

| Linha G&R | Forma | Estado antes | Implementação |
|---|---|---|---|
| 2.811/2.812 | `(arcsin(x/a))ⁿ`, `(arccos(x/a))ⁿ` (somas com fatoriais duplos) | `n≥3` recusava | `row_arcsin_power` |
| 2.831/2.832 | `xⁿ·arcsin(x/a)`, `xⁿ·arccos(x/a)` → resíduo `∫x^{n+1}/√(a²−x²)` | recusava | `row_xn_arcsin` + `row_xn_sqrt_quadratic` (recorrência `I_m = [−x^{m−1}√Q + (m−1)a²·I_{m−2}]/m`) |
| 2.822.1 | `arctan(c·x)`, `arctan(x/a)` | `x/a` simbólico recusava (residual `a⁻¹(1+(x·a⁻¹)²)⁻¹` não normalizado) | `row_arctan_scaled` |

Verificação (adapter): `arcsin(x)³` → `x·arcsin³ − 6x·arcsin + 3√(1−x²)·arcsin² − 6√(1−x²)`,
`x·arcsin(x)` → `x²/2·arcsin − ¼(−x√(1−x²)+arcsin)`, `x²/√(1−x²)`,
`arctan(x/a)` → `x·arctan(x/a) − (a/2)ln(a²+x²)` — todos `Closed` via
oráculo. Regressões: cenário `gr_arcsin_powers` em
`tests/integration_closure_abs_test.cpp` e pins `inv012`/`inv020`/`rad015`
de `tests/integration_campaign_test.cpp` (antes “recusa documentada”,
agora `Closed`). Suíte: 43/45 (só as 2 falhas pré-existentes de
`math_algebra`).

## 10. §2.85x e §2.15x implementados (2026-12-26)

- **§2.85x** (`pagina_0294.md`): `row_arctan_over_square` (2.855),
  `row_arctan_sqrt_one_minus` (2.858), `row_arctan_x2_over_one_plus`
  (2.856.2), `row_arctan_over_sqrt_cubed` (2.859, só o caso `a<b` em
  forma `arctan`; `a>b` log permanece adiado — o oráculo não prova
  `log((√Q−√(a−b))/(√Q+√(a−b)))` sem a identidade de produto).
- **`erfi` novo no catálogo** (append-only): `FnKind::Erfi`,
  `DerivShape::ImaginaryGaussianExp` (`(2/√π)e^{u²}u′`), nome `"erfi"`,
  parser, avaliação numérica por série (`|x| ≤ 3`, fora disso ausência
  honesta) e cota Lipschitz. `∫erfi(u) du = u·erfi(u) − e^{u²}/√π`
  (`row_erfi_primitive`).
- **`row_erf_gauss` generalizada (2.15x)**: expoente quadrático
  `a·x²+b·x+c` por quadrado completo — `erf` se `a<0`, `erfi` se `a>0`
  (fallback histórico `−x²+C` livre preservado p/ gaussiana 2D).
  Ex.: `exp(x²)` → `√π/2·erfi(x)`, `exp(x²+2x)` → `½e⁻¹√π·erfi(1+x)`,
  `exp(−2x²)` → `√π/(2√2)·erf(√2·x)`.
- Regressões: cenário `gr_arctan_and_erfi` em
  `tests/integration_closure_abs_test.cpp`; pins antigos que afirmavam
  recusa de `exp(x²)`/`exp(−2x²)` atualizados para `Closed`
  (`tests/calculus_pole_audit_test.cpp`, `integration_campaign_test.cpp`).
  Suíte: 43/45 (só as 2 falhas pré-existentes de `math_algebra`).

Restante do levantamento (não feito): §2.74x (`arcsinh`/`arccosh` com
`xⁿ`) — exige novos `FnKind::ArcSinh`/`ArcCosh` no catálogo (hoje não
são digitáveis no REPL).

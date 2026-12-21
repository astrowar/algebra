# Auditoria profunda de conteúdo — lib `symmath`

> **Escopo:** `include/symmath/**` + `src/**` — 236 arquivos, 60.660 linhas.
> **HEAD auditado:** `c1a50b5` (migrações `args()` → `ast_arg_count`/`ast_arg_at` mergeadas).
> **Modo:** read-only. Nenhum código editado, nenhum commit/push, `docs/livros/*` não tocado.
> Único arquivo criado: este relatório.
> **Estado pré-existente ao início (não causado por esta auditoria):** `git status` já mostrava
> `M src/internal/pattern_match.hpp`, `M src/internal/rat_detail.hpp`, um PDF removido em
> `docs/livros/` e arquivos não rastreados em `docs/`/`tools/`/`tmp/`. Nada disso foi tocado.
>
> **Método (conforme cobrado):** leitura de conteúdo em lotes por diretório
> (core, internal, algebra, calculus, solver, inequalities, linalg, numeric, engine), com
> inventário de funções por extrator de brace-matching sobre os corpos (não só assinaturas)
> e cruzamento entre módulos por propósito — varreduras de símbolos livres, rebuild de nós,
> helpers racionais/inteiros, degree/sign, extração de fator/coeficiente, tabelas de valores
> especiais e normalização. Corpos de todos os candidatos de duplicidade abaixo foram lidos e
> comparados linha a linha; onde a semelhança era só de nome, isso é dito explicitamente.
> **Caveat do inventário:** a contagem de definições é do extrator (inclui construtores,
> stringifiers de enum e lambdas aninhadas; headers públicos são quase só declarações).
> Trate-a como ordem de grandeza, não como contagem de API. Os LOC e os trechos citados são exatos.

---

## 1. Resumo executivo

- A lib **não é um amontoado de cópias**: as camadas mais centrais já foram unificadas
  (ver §6 — `poly_canon`/`canon_rat_*`, `walk`/`node_build`, `gauss_detail`, `rat_detail`,
  `fn_catalog`, `notable_angles`, `dense_rat_poly`, `ast_args`). A duplicidade restante é
  **periférica e pontual**: ~20 grupos, quase todos em `solver/`, `numeric/` e `algebra/`,
  com corpos de 3 a 25 linhas.
- **Top-5 (detalhe em §3):**
  1. **Raízes inteiras exatas** — 4 implementações de `integer_nth_root`/`isqrt`/`icbrt`
     (Newton + busca binária) + 4 de raiz racional (`sqrt_detail`, `complex`, `cardano`,
     `algebraic` vs `solve`) — o maior grupo, com divergências de teto e de sinal.
  2. **`collect_ids` + `fresh_constants`** — `ode_exact` e `ode_special` são cópias
     byte-a-byte (só o nome da coletora muda); `ode_families` tem a terceira cópia ainda
     sobre `args()`.
  3. **Varreduras "tem símbolo livre"** — 5 corpos idênticos em propósito
     (`poly_canon`, `structural`, `integrate`, `solve`, `solve_detail`), mais 4 coletoras
     de símbolos livres quase idênticas.
  4. **Potência inteira racional** — 6 versões (`rat_pow_integer`, `exact_power`,
     `rational_integer_power` ×2, `rational_power`, `rational_pow`) com tetos
     (1e6 / 64 / 32 / sem teto) e até `0^0` divergente.
  5. **Horner / Cauchy / degree / keys** — Horner em 6 formas, Cauchy em 2 com guards
     diferentes, `degree_in` em 6 variantes com semânticas de "ausente" distintas,
     `sorted_variables`/`canon_keys`/`atom_keys_of` idênticos em 3 TUs.
- **Três divergências de comportamento foram encontradas de passagem** (não são só
  duplicidade — §5): sinal em `ode_exact::rational_integer_power:402`, ramo `!lv` em
  `vector_geometry::fold_product:190`, e Horner sobre mapa esparso em
  `numeric/roots.cpp:207`. **Confirmar com teste antes de qualquer fusão** — se
  confirmadas, são bugs, não estilo.
- **Ordem de ataque recomendada:** primeiro as fusões de risco baixo e valor alto
  (keys, `rat_abs`/`decimal_unit`, `collect_ids`/`fresh_constants`, resíduos mod π,
  `isqrt`/`icbrt`); Horner/potência/raiz-n-ésima só depois, com pin de comportamento
  por teto — teto é política, não pode ser unificado às cegas. Ver §7.

---

## 2. Inventário resumido (por diretório)

| Diretório | Arquivos | Linhas | Defs. (extrator*) | Principais (arquivos de maior massa / papel) |
|---|---|---|---|---|
| `include/symmath/core` (+ `symmath.hpp`) | 27 | 2.746 | ~110 | `expression.hpp` (601 L: `Node`, `Expression`, `IntrusivePtr::make:156`), `integer.hpp`, `rational_value.hpp`, `failure_matrix.hpp` |
| `src/core` | 26 | 3.833 | ~294 | `expression.cpp` (594 L: fábricas), `integer.cpp` (627 L: `Limbs`, `gcd:546`, `pow:534`), `nodes.cpp`, `format.cpp` (511 L) |
| `include/symmath/engine` | 7 | 979 | ~25 | `patterns.hpp`, `composition.hpp`, `rules.hpp`, `traversal.hpp` |
| `src/engine` | 9 | 2.401 | ~169 | `patterns.cpp` (626 L), `composition.cpp` (593 L), `rules.cpp`, `term_apply.cpp` (redução beta, `free_symbols_of:49`) |
| `src/internal` | 52 | 6.124 | ~335 | `poly_canon.cpp` (1.136 L: normalizador único), `rat_detail`, `dense_rat_poly`, `fn_catalog`, `notable_angles`, `sqrt_detail`, `walk`, `node_build`, `ast_args.hpp` (39 L) |
| `include/symmath/algebra` | 10 | 1.075 | ~6 | `groebner.hpp`, `polynomial.hpp` |
| `src/algebra` | 15 | 7.259 | ~472 | `groebner.cpp` (1.406 L), `polynomial.cpp` (1.013 L), `simplify.cpp` (739 L), `trigonometric.cpp` (656 L), `expand_factor_detail.cpp` (604 L) |
| `include/symmath/calculus` | 7 | 1.071 | ~15 | `integrate.hpp`, `vector_ops.hpp`, `differentiate.hpp` |
| `src/calculus` | 21 | 11.925 | ~530 | `integrate.cpp` (3.269 L), `integ_detail.cpp` (2.079 L), `limit_detail.cpp` (1.237 L), `series.cpp` (1.168 L), `calc_detail.cpp` |
| `include/symmath/solver` | 7 | 1.010 | ~13 | `ode_exact.hpp`, `ode_families.hpp`, `solve.hpp` |
| `src/solver` | 15 | 9.787 | ~429 | `ode_exact.cpp` (2.347 L), `solve.cpp` (1.729 L), `ode_special.cpp` (1.299 L), `cardano_detail.cpp`, `solve_detail.cpp` (841 L) |
| `include/symmath/linalg` | 5 | 450 | ~12 | `solve.hpp`, `matrix.hpp` |
| `src/linalg` | 7 | 3.527 | ~219 | `solve.cpp` (1.059 L), `eigen.cpp` (920 L), `linear_programming.cpp`, `lp_detail.cpp` |
| `include/symmath/numeric` | 9 | 1.034 | ~13 | `ode_advanced.hpp`, `roots.hpp`, `transcendent.hpp` |
| `src/numeric` | 11 | 5.152 | ~269 | `ode.cpp` (1.062 L), `integrate.cpp` (935 L), `transcendent.cpp` (822 L), `roots.cpp` (769 L), `num_detail.cpp` |
| `include/symmath/inequalities` | 4 | 363 | ~2 | `inequality_solve.hpp`, `inequality.hpp` |
| `src/inequalities` | 4 | 1.806 | ~63 | `inequality_solve.cpp` (655 L), `analysis.cpp`, `transformations.cpp` |
| **Total** | **236** | **60.660** | **2.976** | — |

\* Extrator de brace-matching sobre corpos (inclui construtores/stringifiers/lambdas);
headers públicos contribuem poucas definições inline — a massa está em `src/`.

Observação transversal: após as migrações do HEAD, restam **263 usos de `.args()`** contra
**812 usos de `ast_arg_count`/`ast_arg_at`**. Não é pendência uniforme: `.args()` é
legítimo onde a cópia mutável é consumida (ex.: `walk.cpp:30-32`, `calc_detail.cpp:29-46`)
ou em chamada única; os alvos restantes são os loops de varredura listados em D2/D3.

---

## 3. Já tratado — NÃO re-auditar como pendente

| Item | Evidência | Estado |
|---|---|---|
| `args()` → `ast_args` | `f67760e` (calculus), `43668f4` (algebra/poly_canon), `c1a50b5` (solver/inequalities/numeric) | Migrado em massa; residuais são os 263 usos legítimos/pendentes pontuais de D2/D3 |
| `coth` | `80db1a7`: fábrica em `src/core/expression.cpp:548`, decl. `include/symmath/core/expression.hpp:578` | Na lib; `integrate.cpp:423` aposentou a regra `row_coth_log` (passa por `row_log_ratio`) |
| `groebner_solve_system` | `104488b`: `include/symmath/algebra/groebner.hpp:190`, `src/algebra/groebner.cpp:1323` | Na lib (214 L), adapter reduzido a 3 linhas |
| `classify_ode_equation` | `cfe0016` ("feat(ode): classify_ode_equation migrado para a lib") | Migrado; **não há símbolo com esse nome em `include/`/`src/`/`ui/` no HEAD** — verificar o nome atual antes de citar localização |
| `reduce_inequality` | `dc62680`: `include/symmath/inequalities/inequality_solve.hpp:61`, `src/inequalities/inequality_solve.cpp:637` | Na lib |

---

## 4. Tabela de duplicidades

Grau: **idêntico** (corpo igual salvo nomes), **quase-idêntico** (mesma estrutura, teto/
guarda/forma divergentes), **mesmo propósito, implementação divergente** (mesma tarefa,
algoritmo ou semântica diferente — fusão exige decisão, não cópia).

### D1 — Raízes inteiras/racionais exatas (o maior grupo) — **quase-idêntico / divergente**

| Função | Local |
|---|---|
| `isqrt_floor` (Newton) | `src/internal/sqrt_detail.cpp:9-21` |
| `isqrt_floor` (Newton, chute inicial diferente) | `src/algebra/expand_factor_detail.cpp:93-104` |
| `int_sqrt` (busca binária por dobra) | `src/algebra/complex.cpp:126-137` |
| `icbrt_floor` (Newton cúbico) | `src/solver/cardano_detail.cpp:44-56` |
| `integer_nth_root` (busca binária, com `budget`) | `src/solver/solve.cpp:614-628` |
| `integer_nth_root` (busca binária, sem budget) | `src/linalg/vector_geometry.cpp:27-41` |
| `integer_root` (busca binária, teto 4096 bits, ímpar sobre negativo) | `src/numeric/num_detail.cpp:58-76` |
| `rational_nth_root` (sem budget; `value.is_zero()` → `nullopt`) | `src/solver/algebraic.cpp:28-52` |
| `rational_nth_root` (com `budget`) | `src/solver/solve.cpp:630-637` |
| `exact_sqrt` | `src/internal/sqrt_detail.cpp:23-30` |
| `exact_rat_sqrt` | `src/algebra/complex.cpp:141-149` |
| `exact_cbrt` | `src/solver/cardano_detail.cpp:58-71` |

Trechos (Newton, `sqrt_detail.cpp:12-18` vs `expand_factor_detail.cpp:95-100`):

```cpp
Integer guess = Integer{2}.pow(static_cast<unsigned>((value.bit_length() + 1) / 2)); // vs (n.bit_length() / 2)
while (true) { const Integer next = (guess + value / guess) / Integer{2};
               if (!(next < guess)) break; guess = next; }
while (guess * guess > value) guess = guess - Integer{1};
while ((guess + Integer{1}) * (guess + Integer{1}) <= value) guess = guess + Integer{1};
```

O segundo chute pode começar **abaixo** da raiz (ex.: `n=5`: `2^1=2 < √5`); só os laços de
correção o salvam. Comportamento final provavelmente igual, mas a invariante de partida
difere — **não apagar um sem provar equivalência nos dois extremos**.
`exact_sqrt` e `exact_rat_sqrt` são o mesmo esqueleto (raiz de num e den, confere quadrados,
`nullopt` se negativo); `icbrt_floor` é o mesmo Newton generalizado para `k=3`
(`next = (2·guess + value/guess²)/3`), e `exact_cbrt` o mesmo esqueleto com sinal.

**Plano de fusão:** dono único em `src/internal/sqrt_detail.hpp` (ou `rat_detail`):
template de Newton `int_root_floor<T>` parametrizado por `k` (2 e 3; `k` genérico só se
custar pouco) + `exact_root<R>(value, k)` sobre num/den. Migrar `complex::int_sqrt` e
`expand_factor_detail::isqrt_floor` para ele. **Manter separados** os três `integer_nth_root`
de busca binária até decidir política de budget/teto (ver §5 e G2): `solve` tem budget,
`num_detail` tem teto de 4096 bits e aceita negativo ímpar, `vector_geometry` recusa
negativos. **Risco: MÉDIO-ALTO** (raízes exatas alimentam `solve`, `factor`, `complex`;
erro de chute/teto muda completude de prova).

### D2 — `collect_ids` + `fresh_constants` (ODE) — **idêntico**

| Função | Local |
|---|---|
| `collect_ids` | `src/solver/ode_exact.cpp:65-74` |
| `collect_special_ids` (renomeada) | `src/solver/ode_special.cpp:858-867` |
| `collect_ids` (ainda sobre `args()`) | `src/solver/ode_families.cpp:189-195` |
| `fresh_constants` | `src/solver/ode_exact.cpp:78-94` |
| `special_constants` | `src/solver/ode_special.cpp:883-896` |
| `fresh_constant_pair` (variante de índice único) | `src/solver/ode_families.cpp:199-212` |

Corpos de `collect_ids` (`ode_exact.cpp:65` vs `ode_special.cpp:858`) são idênticos salvo
pelo nome; `fresh_constants` vs `special_constants` idênticos salvo a chamada à coletora.
`fresh_constant_pair` é a mesma máquina (`IdentifierGenerator("C", Generated, 1)` + laço
`while (find(taken, candidate) != end) advance()`) indexada por `index` em vez de `count`.

**Plano:** promover `collect_ids` e `fresh_constants` para um header interno de solver
(ex.: `src/solver/ode_common.hpp`) e migrar `ode_families` para `ast_arg_*` de quebra.
`fresh_constant_pair` vira caso `count=1`/`index`-ésimo da mesma função (preservar a
semântica de "avançar `index` vezes antes de gerar" — não é só `fresh_constants(...,1)`).
**Risco: BAIXO** (puro/determinístico; sem estado global; pinável por igualdade de saída).

### D3 — Varreduras de símbolos livres — **idêntico / quase-idêntico**

| Função | Local | Observação |
|---|---|---|
| `has_free_symbol` | `src/internal/poly_canon.cpp:417-423` | guarda `is_null()` |
| `has_free_symbol` | `src/algebra/structural.cpp:327-332` | **sem** guarda de nulo (confiar em `type()` de nulo) |
| `contains_free_symbol` | `src/calculus/integrate.cpp:78-85` | guarda de nulo; `ast_arg_*` |
| `sld05_has_symbol` | `src/solver/solve.cpp:1420-1427` | sem guarda de nulo |
| `collect_symbol_leaves` → `Expression` | `src/solver/solve_detail.cpp:476-484` | dedupe por igualdade estrutural |
| `collect_symbols` → `Expression*` | `src/solver/solve_detail.cpp:786-795` | mesma dedupe, ponteiro de saída |
| `ineq_collect_symbols` | `src/inequalities/inequality_solve.cpp:48-59` | comentário admite: "varredura própria" |
| `collect_symbols` → `Identifier` | `src/numeric/num_detail.cpp:357-370` | dedupe por identidade (F11) |
| `free_symbol_of` (primeiro, não lista) | `src/calculus/integ_trigpow.cpp:119-128` | inclui `Constant` como "símbolo livre" |
| `free_symbols_of` (com binders) | `src/engine/term_apply.cpp:49-52` (`collect_free_into:30-47`) | **não é duplicata**: respeita `Lambda` |

**Plano:** um predicado genérico `any_symbol(node, predicate)` + coletor `collect_symbols`
parametrizado por chave (`Expression` vs `Identifier`) em `src/internal/walk.hpp` ou
`ast_args.hpp`-adjacente. **Não fundir** `term_apply::collect_free_into` (semântica de
binder é outra) nem `free_symbol_of` sem decidir se `Constant` conta. **Risco: BAIXO**
para o predicado puro; **MÉDIO** para coletoras se a ordem de primeira aparição mudar
(hoje preservada em todas — manter).

### D4 — Potência inteira de racional — **mesmo propósito, implementação divergente**

| Função | Local | Teto / `0^0` |
|---|---|---|
| `rat_pow_integer` | `src/internal/poly_canon.cpp:68-79` | `|exp| ≤ 1e6`; `0^0` e `0^neg` → `nullopt` |
| `exact_power` | `src/numeric/num_detail.cpp:34-56` | `|exp| ≤ 64`, base ≤ 4096 bits; **`0^0` → 1** |
| `rational_integer_power` | `src/internal/special_values.cpp:73-82` | `|exp| ≤ 32`; chamado só com potências pequenas |
| `rational_integer_power` | `src/solver/ode_exact.cpp:402-413` | **sem teto**; ver §5 (sinal) |
| `rational_power` (iterativo) | `src/calculus/series.cpp:896-904` | sem teto; `exp<0` via `canon_rat_div(1, acc)` |
| `rational_pow` (iterativo, `exp ≥ 0`) | `src/solver/recurrence.cpp:66-69` | sem teto; `Rational` de retorno (não `optional`) |

**Plano:** núcleo genérico com política de teto explícita (parâmetro `max_exp` +
`zero_zero` flag) em `poly_canon` (dono de `canon_rat_*`); os chamadores declaram o
teto que hoje está embutido. **Não unificar os tetos** sem arbitragem: 64 e 4096 bits
são defesas de workload da ilha numérica (SHC-046), 1e6 é do normalizador. **Risco:
MÉDIO** (mudar teto muda recusas observáveis; `0^0` diverge entre `poly_canon` e
`num_detail` — §5).

### D5 — Horner / avaliação polinomial — **quase-idêntico, 6 formas**

| Função | Local | Forma |
|---|---|---|
| `horner` | `src/internal/dense_rat_poly.cpp:17-24` | densa ascendente; `empty → 0` |
| `horner` | `src/algebra/expand_factor_detail.cpp:226-229` | densa ascendente, `acc=0`, `rbegin` |
| `poly_value` | `src/solver/solve_detail.cpp:733-739` | densa ascendente (`DensePoly`) |
| `poly_value` | `src/numeric/roots.cpp:207-211` | **mapa esparso** `flat_ordered_map` — ver §5 |
| `eval_dense_desc` | `src/calculus/integrate.cpp:2381-2386` | **descendente**, iteração direta |
| `evaluate_at` | `src/solver/algebraic.cpp:18-24` | coeficientes `Integer`, ascendente |

Mais 3 deflações Ruffini: `densepoly::ruffini_deflate` (`dense_rat_poly.cpp:26-32`),
`solver_detail::deflate_by_root` (`solve_detail.cpp:741-756`, com conferência de resto),
`numeric::synth_divide` (`roots.cpp:215-232`, sobre mapa esparso).

**Plano:** `densepoly::horner` é o dono declarado (consumido por `rational_shape`,
`root_isolation`, `recurrence`); migrar `expand_factor_detail` e `solve_detail` para ele
(ambos já densos ascendentes — fusão mecânica). **Não fundir** `eval_dense_desc`
(descendente é a forma natural do chamador; adaptar a entrada é mais seguro que
reverter o vetor) nem `numeric::poly_value`/`synth_divide` sem pin que prove densidade
do mapa (§5). **Risco: BAIXO** (densos) / **MÉDIO** (esparso).

### D6 — Cota de Cauchy — **quase-idêntico, guards divergentes**

`src/numeric/roots.cpp:180-198` (`cauchy_bound(degree, CoeffMap)`: `optional`, procura
`lead` por `find(degree)`, recusa se ausente/zero) vs
`src/solver/root_isolation.cpp:177-187` (`cauchy_bound(const Dense&)`: `Rational`,
assume `coeffs.back()` líder, sem guarda de vazio/zero). Fórmulas idênticas
(`1 + max |c_i/c_n|`); `roots` corrigiu o bug de sinal em SHC-239 (usa `rat_abs` antes
do `max`); `root_isolation` inlineia o `abs` — equivalente, mas a correção não viajou
como código compartilhado.

**Plano:** dono em `dense_rat_poly` (versão densa, com guarda de vazio/líder zero);
`roots` mantém a versão esparsa delegando ao mesmo núcleo sobre a lista de
coeficientes, ou vice-versa. **Risco: BAIXO-MÉDIO** (guard de líder zero muda recusa
vs valor; pinar).

### D7 — Degree de monômio/polinômio — **mesmo propósito, semântica de "ausente" divergente**

| Função | Local | "Ausente" / particularidade |
|---|---|---|
| `degree_in` | `src/algebra/simplify_detail.cpp:94-97` | `-1` |
| `degree_of_x` | `src/calculus/series.cpp:48-56` | `-1` se houver átomo estrangeiro |
| `s_degree` | `src/calculus/integ_radical.cpp:157-164` | **`0`** (não `-1`) |
| `total_degree_of` | `src/internal/poly_canon.cpp:732-735` | soma de expoentes |
| `mono_degree` | `src/algebra/expand_factor_detail.cpp:130-133` | idêntica a `total_degree_of` |
| `poly_degree_in` | `src/algebra/simplify_detail.cpp:122-127` | `max` de `degree_in` |
| `degree_in_var` | `src/calculus/integ_detail.cpp:104-110` | assume `mono[0]` é o átomo |
| `up_degree` | `src/calculus/limit_detail.cpp:243-250` | assume `mono[0]`, pula coeficientes zero |

**Plano:** `degree_in` (dono: `simplify_detail.hpp`, já exportado) + `total_degree_of`
(→ `poly_canon.hpp`) cobrem 4 dos 6; `degree_of_x`/`s_degree` são wrappers de 1 linha
com política própria (`-1` estrangeiro / `0` ausente) — manter como wrappers, não
"corrigir" o `-1`/`0` sem ler os chamadores. `degree_in_var`/`up_degree` só são
seguras se o invariante "átomo único em `mono[0]`" for garantido pelo chamador
(polivalente: `integ_detail` assume unário). **Risco: MÉDIO** (mudar `-1`→`0` muda
ramificações de série/radical).

### D8 — Chaves ordenadas de `CanonPoly` — **idêntico ×3**

`sorted_variables` (`src/algebra/polynomial.cpp:117-125`), `canon_keys`
(`src/algebra/rational.cpp:93-101`) e `atom_keys_of`
(`src/algebra/simplify_detail.cpp:167-175`): corpo byte-a-byte idêntico (coleta todos
os `key` dos monômios, `internal::small_sort` com `atom_key_less`, `unique`).
`trigonometric.cpp:427-454` (`monomial_content`) reusa o mesmo pré-lúpulo de universo
de chaves, com `std::sort` em vez de `small_sort`.

**Plano:** `poly_canon.hpp`: `sorted_atom_keys(poly)`. **Risco: BAIXO.**
(Similarmente trivial: `predicate_kind_name` `src/core/assumptions.cpp:13-35` vs
`predicate_label` `src/core/format.cpp:370-395` — switch idêntico de 16 casos; dono:
`assumptions.cpp`, `format.cpp` chama. **Risco: BAIXO**, mas cuidado: `format` é a
única face de texto — pin de saída.)

### D9 — Helpers racionais de 1 linha — **idêntico, espalhado**

| Função | Ocorrências |
|---|---|
| `rat_abs` / `abs_rational` | `src/linalg/solve.cpp:36`, `src/numeric/roots.cpp:46`, `src/numeric/ode.cpp:296`, `src/numeric/sum.cpp:71-73` (usa `Rational(-num, den)` em vez de `canon_rat_neg` — equivalente) |
| `rat_neg` | `src/internal/poly_canon.cpp:36` (dono, via `canon_rat_neg`), `src/linalg/vector_geometry.cpp:123` (cópia comentada "molde de rat_neg") |
| `rat_div` | `src/internal/poly_canon.cpp:649` (dono, via `canon_rat_div`), `src/algebra/expand_factor_detail.cpp:85-87` (cópia; `canon_rat_div` já existe) |
| `rat_sub` | `src/internal/dense_rat_poly.cpp:15`, `src/internal/rat_detail.cpp:108` (idênticos: `canon_rat_add(a, canon_rat_neg(b))`) |
| `rat_diff` | `src/calculus/integrate.cpp:2377-2379` (idêntico, comentado "via shared primitives") |
| `decimal_unit` | `src/numeric/{integrate:87, ode:80, optimize:41, roots:57}` — 4 cópias byte-idênticas (`10^digits`) |
| `effective_digits` / `value_digits` / `node_digits` | `src/numeric/{integrate:92, roots:49, optimize:46, ode:85}` — clamp `max(1, min(requested, machine_working_digits()))`; `integrate`/`ode` leem `goals.accuracy_digits`, `roots`/`optimize` só `working_digits` |
| `half_of` | `src/solver/root_isolation.cpp:172-175` vs `rat_half` `src/internal/rat_detail.cpp:112-114` (idênticos, inclusive fallback `value_or(value)`) |
| `reciprocal_of` / `reciprocal` | `src/algebra/expand_factor_detail.cpp:89,555-556` (um é alias do outro, no mesmo TU) |

`rat_detail.hpp:56-57` já documenta que `rat_half` é o "dono único do 'halved'
replicado em 5 TUs" — a migração ficou pela metade. `expand_factor_detail.cpp`
declara "aritmética racional escalar privada" no cabeçalho: é a TU que mais
reimplementa o que `canon_rat_*` já faz.

**Plano:** `rat_abs`, `decimal_unit` e `clamp_digits(requested)` em `num_detail`/
`rat_detail`; `expand_factor_detail` passa a usar `canon_rat_div`/`canon_rat_neg`.
**Risco: BAIXO** (exceto `effective_digits`: a fonte de `requested` difere por TU —
parametrizar, não igualar).

### D10 — Leitura de ângulo `c·π` e resíduo mod período — **quase-idêntico ×3**

| Função | Local | Cobre |
|---|---|---|
| `pi_coefficient` | `src/internal/special_values.cpp:83-120` | `Add` de termos `u·π`, `Pow` (`π^1`, `2^(-1)`) |
| `pi_angle` | `src/calculus/calc_detail.cpp:353-368` | só `Mul` achatado |
| `angle_coefficient` | `src/inequalities/analysis.cpp:44-65` | só `Mul` (sem achatar), folha `pi` |

Resíduo: `periodic_residue` (`special_values.cpp:122-131`) e `residue_mod`
(`inequalities/analysis.cpp:67-77`) são **idênticos** (guarda `LLONG_MAX/period`,
`(n mod d·P)/d`). `angle_residue` (`calc_detail.cpp:370-378`) diverge: teto de
denominador **4096** e devolve `Rational(Integer(rem), denominator)` (preserva
`Integer` grande) — política de recurso diferente, não bug evidente.

**Plano:** dono em `src/internal/` (`pi_coefficient` é o mais geral; os outros dois
viram wrappers com o escopo que hoje têm). Resíduo: unificar `periodic_residue`/
`residue_mod` agora; `angle_residue` só depois de decidir se o teto 4096 é política
de recurso da calculus ou resíduo acidental. **Risco: MÉDIO** (um `Pow` aceito de
mais em `calc_detail`/`inequalities` muda valores publicados; manter o escopo de
cada chamador explícito).

### D11 — Flatten de `Add`/`Mul` — **quase-idêntico, mas `canon_flatten` aloca**

`canon_flatten` (`src/internal/poly_canon.cpp:722-729`, dono declarado, usado por
~80 sítios) usa `expr.args()` (aloca vetor). As reimplementações em `ast_arg_*`:
`flatten_sum` (`ode_exact.cpp:170-180`), `collect_mul_factors`
(`ode_exact.cpp:1870-1879`), `flatten_mul_factors` (`ode_special.cpp:734-749`,
**poda `Rational(1)`)** e `trig_identities::flatten_mul/flatten_add`
(`trig_identities.cpp:43-52`, wrappers de volta para `canon_flatten`).

**Plano:** `canon_flatten` ganha versão `ast_arg_*` interna (mesma semântica) e os
três loops locais são deletados; `flatten_mul_factors` vira `canon_flatten` +
filtro de unidade, **não** o contrário. **Risco: BAIXO** (semântica idêntica; o
ganho é perf, já medido nas migrações do HEAD).

### D12 — `fold_product` / `scale_by` — **mesmo nome, semânticas divergentes**

`fold_product` (`src/linalg/matrix.cpp:29-41`) vs
(`src/linalg/vector_geometry.cpp:127-198`): o segundo é um **superconjunto** —
adiciona combinação de potências de mesma base (POW-COMBINE) e usa
`rational_tree_value` (recursivo em `Add`/`Mul`/`Pow`) em vez de `exact_rational`
(só literal). **Não fundir sem extrair o núcleo literal**; e o ramo `!lv` de
`vector_geometry.cpp:190` diverge do de `matrix.cpp:38` — ver §5.
`scale_by` (`src/calculus/calc_detail.cpp:529-534`: rejeita nulo, dobra `Rational`,
`fold_exact`) vs (`src/solver/cardano_detail.cpp:81-84`: só atalho `coeff==1`,
`make_mul` puro). Mesma assinatura, comportamento observável diferente.

**Plano:** extrair `fold_product_literal` (o de `matrix`) e fazer `vector_geometry`
chamar o núcleo + POW-COMBINE por cima; `cardano::scale_by` fica local até os
chamadores provarem que dobrar mais não muda o certificado. **Risco: MÉDIO-ALTO**
(está no caminho de `dot`/`norm`/`project_onto` e de Cardano).

### D13 — Reconhecimento literal gaussiano — **quase-idêntico, camadas diferentes**

`flat_real` (`src/algebra/complex.cpp:51-58`) vs `gauss_flat_real`
(`src/numeric/num_detail.cpp:384-392`): mesma política ("literal racional OU
`Complex` com imaginário literal zero"), mas o segundo é recursivo (aceita
`Complex` aninhado) e usa `args()`; `lit_of_depth` (`complex.cpp:90-103`) vs
`gauss_lit` (`num_detail.cpp:395-445`) espelham Add/Mul/Pow/Complex com teto de
profundidade 8 e expoente 4096 nos dois. A **aritmética** já é dona única
(`internal/gauss_detail.hpp` + `core/gaussian_value.cpp`); duplicado é só o
reconhecimento léxico.

**Plano:** `flat_real` parametrizado por "recursivo ou não" em `gauss_detail` ou
`num_detail`; os dois `*_lit` viram um só sobre `GaussianValue`/`Gauss`. **Risco:
MÉDIO** (profundidade/teto idênticos hoje — pinar antes de mexer).

### D14 — `content_of` vs `poly_constant_content` — **quase-idêntico**

`src/algebra/expand_factor_detail.cpp:537-546` vs
`src/internal/poly_canon.cpp:625-637`: ambos = gcd dos numeradores / lcm dos
denominadores. Diferenças: `poly_constant_content` retorna `Rational{0}` se vazio
e semeia com o primeiro termo; `content_of` semeia `common=1`, `numer=Integer()`
(0) e depende de `igcd(0, x)`. Para polinômio não-vazio parecem equivalentes;
vazio/zero é o caso a pinar. `content_of` é o caminho de `factor.cpp:132,204`.

**Plano:** `factor` passa a usar `poly_constant_content` (dono). **Risco: BAIXO**
com pin de vazio/zero.

### D15 — Leitura de racional literal — **mesmo propósito, 3 escopos**

`detail::try_rational_entry` (`src/internal/rat_detail.cpp:63-66`, só
`NodeType::Rational`) vs `matrix::exact_rational` (`matrix.cpp:23-27`, idêntico) vs
`complex::rat_atom` (`complex.cpp:44-48`, idêntico). A generalização já existe:
`vector_geometry::rational_tree_value` (recursivo) e `lp::rational_of_entry`
(literal + `CanonPoly` constante). **Plano:** os três literais viram
`try_rational_entry` (já exportado); **não** fundir com `rational_tree_value`
(escopo diferente, intencional). **Risco: BAIXO.**

### D16 — Enum → `*_name` — **padrão repetido, tabelas distintas (não é duplicidade de dados)**

~30 switches `*_name` (`assumptions.cpp:13`, `format.cpp:370`, `ode_exact.cpp:41`,
`ode_families.cpp:28/51/79`, `numeric/result.cpp:11`, `numeric/value.cpp:17/26`,
`engine/patterns.cpp:44`, `engine/status.cpp:63`…). Cada um é uma tabela distinta;
o padrão (switch + `SYMMATH_UNREACHABLE`) é a disciplina da casa, não cópia de
dados. **Exceção real:** D8 (`predicate_kind_name`/`predicate_label`).

**Plano:** nada, salvo tabela X-macro se um enum novo nascer (decisão de estilo,
não de correção). **Risco de "generalizar": ALTO** (macro quebra `-Wswitch`
fail-loud que os comentários defendem). **Não atacar.**

### D17 — `contains_*` genéricos — **padrão, não duplicidade**

`contains_free_symbol`, `has_free_symbol`, `contains_numeric_leaf`
(`solve_detail.cpp:488`), `contains_approximated_node` (`ode_exact.cpp:1882`),
`contains_extended_value` (`engine/rules.cpp:142`), `contains_negative_power`
(`rules.cpp:117`)… compartilham o esqueleto "recursão sobre filhos, `return true`
na folha" mas cada predicado de folha é distinto. É o caso de G1 (walker genérico),
não de fusão de corpos. **Risco de fusão ingênua: MÉDIO** (predicado de folha
errado muda prova).

---

## 5. Divergências de comportamento encontradas de passagem (confirmar, não assumir)

Estes achados **não são duplicidade** — são pontos onde cópias divergentes podem
ser bug. Não foram corrigidos (auditoria read-only); cada um pede um teste
regressão antes de qualquer fusão que os toque.

1. **`ode_exact::rational_integer_power` (`src/solver/ode_exact.cpp:402-413`)**:
   `Integer::pow` (`src/core/integer.cpp:534-544`) já preserva o sinal
   (`(-2)^3 = -8`), mas a função nega de novo quando `numerator().is_negative() &&
   magnitude % 2u != 0u` → `(-2)^3` sairia `+8`. Confirmar com teste; se confirmado,
   é bug (não estilo) e a fusão D4 deve adotar a forma de `rat_pow_integer`.
2. **`vector_geometry::fold_product` (`src/linalg/vector_geometry.cpp:190`)**:
   `if (!lv) return folded_unit ? right_factor : …` — quando o lado esquerdo é o
   não-racional e o coeficiente dobra para 1, deve devolver `left_factor`
   (assim faz `matrix.cpp:38`); o código devolve `right_factor`. O comentário do
   ramo seguinte (`:193-196`) mostra que o mesmo erro já foi corrigido no ramo
   simétrico. Confirmar com `fold_product(1/√2, 1)`.
3. **`numeric/roots.cpp:207-211` (`poly_value` sobre `flat_ordered_map`)**:
   itera `rbegin()` somando `acc = acc*x + it->second` **sem pular expoentes
   ausentes** — Horner sobre mapa esparso só é correto se as chaves forem densas
   (`0..degree`). `cauchy_bound` no mesmo arquivo usa `coeffs.find(degree)`, sugerindo
   mapa esparso. Confirmar invariante de densidade nos chamadores; se não houver,
   é bug latente (mesmo padrão em `synth_divide:215`).
4. **`0^0` divergente**: `rat_pow_integer` (`poly_canon.cpp:68-79`) → `nullopt`;
   `exact_power` (`num_detail.cpp:34-56`) → `1`. São políticas de domínio
   diferentes (simbólico vs numérico), mas hoje nada documenta a fronteira.
5. **`s_degree` retorna `0` onde `degree_in`/`degree_of_x` retornam `-1`**
   (`integ_radical.cpp:157` vs `simplify_detail.cpp:94`). Pode ser intencional
   (resíduo sem `S` é grau 0), mas está sem comentário justificando a assimetria.
6. **`has_free_symbol` sem guarda de nulo** em `structural.cpp:327` e
   `solve.cpp:1420` (vs `poly_canon.cpp:417`, `integrate.cpp:78` com guarda).
   Se `type()`/`args()` de `Expression()` nulo forem seguros por construção,
   é só ruído; confirmar.

---

## 6. O que NÃO duplicar (já unificado de fato)

Evidência de leitura, não de grep:

- **`IntrusivePtr::make`** — único construtor de posse:
  `include/symmath/core/expression.hpp:156-161` (uma alocação, `count=1`, placement-new);
  os únicos chamadores são `node_build.cpp:68` (`new_node`) e `node_build.cpp:74`
  (`rebuild_node`, cópia fiel do nó-fonte). Nenhum `make_shared`/`new Node` solto.
- **`ast_args.hpp`** — `ast_arg_count`/`ast_arg_at` (`src/internal/ast_args.hpp:22-37`)
  sobre `node()->args` diretamente; 812 usos no HEAD. Restam 263 `.args()`, legítimos
  onde a cópia mutável é consumida.
- **`poly_canon`** — dono do normalizador: `canon_rat_add/mul/neg/div` (`poly_canon.cpp:655-664`),
  `canon_rat_expr` (única conversão `Rational→Expression`, `poly_canon.hpp:158-159`),
  `canon_flatten` (única definição de achatamento, `poly_canon.cpp:722-729`),
  `canon_render`, `canon_poly_div`, `poly_monomial_content`, `rational_gcd`.
  `rat_detail.hpp:7-9` e `gauss_detail.hpp:6-10` declaram explicitamente "nenhuma
  segunda verdade aritmética vive aqui".
- **`walk`/`node_build`** — `rewrite_levels`/`rewrite_postorder`
  (`src/internal/walk.cpp`) reconstruem via `rebuild_node` (`node_build.cpp:72-79`),
  que preserva o payload escalar por cópia do `Node` (sem listas de campos por
  walker). `term_apply::subst_node` e `calc_detail::subst_node` também usam
  `rebuild_node`. `walk.hpp:6-10` documenta que os dois motores consomem o mesmo
  header — nenhuma segunda traversal.
- **`gauss_detail` (Q(i)) / `rat_detail` (Gauss/Bareiss sobre Q)** —
  `internal/gauss_detail.hpp` é dona única da aritmética em pares de `Rational`
  (consumida por `algebra/complex.cpp`, `core/gaussian_value.cpp`, `numeric/num_detail`);
  `internal/rat_detail.hpp` é dona de `rat_rref`/`rat_gauss_solve`/`bareiss_determinant`
  (consumida por `linalg/{solve,eigen,linear_programming}`, `lp_detail`, `solver/solve`,
  `calculus/integ_closure`). `complex.cpp:39-42` faz `using LitC = detail::Gauss` —
  alias, não cópia.
- **`fn_catalog` / `notable_angles`** — `fn_catalog.cpp:43-55` funde as linhas
  TRA-11≡TRA-43 (derivada/primitiva/notáveis de FnKind em uma tabela);
  `notable_angles.cpp` é dona única das marcas TRG-03 (quartos + sextos racionais)
  e das linhas das inversas, consumida por `special_values.cpp:139` (`pi_special_at`)
  e `calc_detail.cpp:385` (`trig_pi_value`) — o cabeçalho de `notable_angles.cpp`
  registra a extração sem mudança semântica dos dois sítios-fonte.
- **`dense_rat_poly`** — `horner`/`ruffini_deflate`/`scan_rational_roots`/
  `poly_gcd_monic`/`poly_div` (`src/internal/dense_rat_poly.cpp`), consumidos por
  `calculus/rational_shape`, `solver/{recurrence,root_isolation}`, `solver/solve_detail`
  (via `deflate_by_root` sobre `DensePoly`).
- **`calc_detail::fold_exact`/`scale_by`** — já é o dono da dobra exata de
  `calculus/` (consumido por `integrate`, `series`, `integ_detail`); a cópia fraca
  de `cardano_detail::scale_by` é o resíduo (D12), não a norma.
- **Migrações do HEAD** — ver §3. `coth`, `groebner_solve_system`,
  `classify_ode_equation`, `reduce_inequality` e a leva `args()`→`ast_args`
  não são pendências desta auditoria.

---

## 7. Candidatos de generalização (especialização → genérico)

Ordem dentro de cada item é por valor × risco; "fallback só no último caso"
significa: só criar abstração nova quando os dois caminhos especiais provarem
que compartilham mais do que o esqueleto (D16/D17 são o contra-exemplo).

| # | Generalização | Cobre | Forma sugerida | Risco |
|---|---|---|---|---|
| G1 | Walker genérico de predicado de folha | D3, D17 | `template <class Pred> bool any_node(node, Pred)` + coletor com chave `Expression`/`Identifier` em `internal/walk.hpp` | Médio: predicado de folha errado muda prova; manter `term_apply` (binders) fora |
| G2 | Raiz n-ésima genérica (Newton `k` + busca binária com política) | D1 | `int_root_floor(value, k)` Newton + `exact_root(value, k)`; busca binária parametrizada por `budget`/`max_bits`/`allow_negative_odd` | Médio-alto: tetos/budgets são políticas de recurso (SHC-046, SLD-08) |
| G3 | Potência inteira racional com política | D4 | `rat_pow_integer(base, exp, Policy{max_exp, zero_zero})` em `poly_canon`; chamadores declaram o teto | Médio: `0^0` e tetos divergentes (§5.4) |
| G4 | Horner sobre acessor | D5 | `horner(accessor, coeffs, x)` ou `densepoly::horner` + adapter descendente | Baixo (denso) / Médio (esparso, §5.3) |
| G5 | `degree_in` / `total_degree_of` como donos | D7 | Exportar de `simplify_detail`/`poly_canon`; `degree_of_x`/`s_degree` viram wrappers documentados | Médio: `-1` vs `0` |
| G6 | Leitor `c·π` + resíduo | D10 | `pi_coefficient` (o mais geral) em `internal/`; wrappers preservam escopo | Médio: aceitação a mais muda valores |
| G7 | `decimal_unit` + `clamp_digits` | D9 | `num_detail`: `decimal_unit(digits)`, `clamp_digits(requested)`; TUs passam a fonte | Baixo |
| G8 | `fold_product_literal` núcleo | D12 | Extrair de `matrix.cpp`; `vector_geometry` = núcleo + POW-COMBINE | Médio-alto: §5.2 |
| G9 | `flat_real`/`gauss_lit` únicos | D13 | Parametrizar recursão; dono em `gauss_detail` | Médio |
| — | **Fallback (só se G1–G9 falharem):** tabela X-macro para `*_name` (D16) | D16 | Macro gerando switch | **Alto** — quebra `-Wswitch` fail-loud; não recomendado |

Restrições que valem para **todas** as fusões acima: lib e REPL sem RTTI
(`-fno-rtti`) e embed sem exceções — templates de função e funções comuns
são seguros; **não** introduzir `typeid`/`dynamic_cast`/`throw` nem `std::function`
novo em caminho quente (o `LevelVisitor` de `walk.hpp` já existe e é exceção
justificada). Preservar os canais de ausência (`nullopt`/`Expression()`/`reject()`/
`reject_overflow()`), o determinismo (ordem de primeira aparição, orçamentos) e
o comportamento observável byte-a-byte onde a semântica é idêntica. Exceções
só existem como opção de diagnóstico em host (`SYMMATH_ALLOW_EXCEPTIONS`, OFF por
padrão — `CMakeLists.txt`); `trap.cpp` lança apenas sob essa opção.

---

## 8. Ordem sugerida de ataque (valor × risco)

**P0 — baixo risco, valor alto (fusões mecânicas, pinável):**
1. D8: `sorted_atom_keys` (3 TUs idênticas) + `predicate_kind_name` (1 dono).
2. D9: `rat_abs`, `decimal_unit`, `clamp_digits`, `half_of`→`rat_half`,
   `expand_factor_detail` passa a usar `canon_rat_*` (D9/D15).
3. D2: `collect_ids`/`fresh_constants` em header de solver + `ode_families` para `ast_arg_*`.
4. D11: `canon_flatten` em `ast_arg_*` + deletar `flatten_sum`/`collect_mul_factors`
   (manter poda de unidade de `flatten_mul_factors` como filtro).
5. D14: `content_of` → `poly_constant_content` (pin de vazio/zero).

**P1 — médio risco, exige pin de comportamento por teto/guarda:**
6. D1 (parcial): `isqrt_floor`/`icbrt_floor` → Newton genérico `k`; `complex::int_sqrt`
   → mesmo dono. **Antes:** teste que fixe §5.1 e a invariante de chute.
7. D10: unificar `periodic_residue`/`residue_mod`; `pi_coefficient` como dono
   (preservar escopos de `calc_detail`/`inequalities`).
8. D5 (parcial): Horner denso → `densepoly::horner`; D6: Cauchy densa com guarda.
9. D4: potência inteira com política de teto explícita (preservar `0^0` por chamador).
10. D7: donos `degree_in`/`total_degree_of`; wrappers documentados.

**P2 — decisão de política antes do código:**
11. D1 (restante): unificar os 3 `integer_nth_root` (budget/teto/negativo ímpar).
12. D12: núcleo de `fold_product`; **antes:** confirmar §5.2. `cardano::scale_by` só
    após pin de que `fold_exact` não muda o certificado.
13. D13: `gauss_lit` único. D3: walker genérico G1 (exceto `term_apply`).

**P3 — não atacar sem arbitragem do dono:** D16 (X-macro de enums), D4/D6 tetos
unificados, qualquer fusão que mude guarda de recusa observável.

**Verificar primeiro (antes de qualquer fusão que toque o arquivo):** §5.1–§5.3.
Se algum for bug confirmado, corrigir isolado, com teste, antes de unificar —
unificar sobre bug apenas espalha o bug.

---

## Apêndice — o que foi lido

Todos os 236 arquivos foram inventariados (LOC/defs.) e os corpos de todos os
candidatos acima foram lidos integralmente, incluindo os donos já unificados
(`poly_canon.hpp/.cpp`, `walk`, `node_build`, `ast_args`, `rat_detail`,
`gauss_detail`, `dense_rat_poly`, `fn_catalog`, `notable_angles`,
`special_values`, `num_detail`, `calc_detail`, `term_apply`). Arquivos lidos só
pelo cabeçalho/trechos de cruzamento (sem candidato de duplicidade próprio):
os headers públicos de `include/symmath/**` (declarações) e os TUs de enum
stringifier (D16). Nenhuma afirmação deste relatório depende de grep puro
sem leitura do corpo.

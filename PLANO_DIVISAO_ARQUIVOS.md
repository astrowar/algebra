# Plano — Divisão de arquivos (>200 linhas é limite duro, >150 é alvo)

> **Estado 2026-12-11 (ler antes de usar este documento como guia):** a árvore mudou desde
> que ele foi escrito — módulos moram em `src/core/<módulo>/` e a fronteira (parser, APIs que
> aceitam texto, report) em `src/frontend/<módulo>/`; o build produz `algebra_core` +
> `algebra_frontend`. O módulo de integração legado (`src/integration/`, opção
> `ALGEBRA_WITH_INTEGRATION`) foi DELETADO: só existe o Engine v2
> (`algebra::engine::integrate`). Referências antigas a esses caminhos/opção são históricas.
> Visão corrente: `README.md`, `ARCHITECTURE.md`, `TODO_PRIORITARIO.md`,
> `CORE_TEXT_INVENTORY.md`, `SIZE_PROFILER_BLOATY.md`.

Regra proposta: **nenhum `.cpp`/`.hpp` da árvore excede 200 linhas**; arquivos entre
150–200 são candidatos naturais a quebrar na próxima mudança que os tocar (preferência,
não bloqueio). Este arquivo é o plano de execução; marque os lotes conforme avançam.

## 1. Inventário (medido hoje, `wc -l`)

| Região | Arquivos >200 | Destaques (linhas) |
|---|---|---|
| `src/integration/` (**legado, OFF por default**) | 7 | parts 575, radical 432, subst_kernels 424, rational 421 |
| Testes do legado (`integration*_tests`, adversariais) | ~4 | integration_tests 621 |
| `src/integration_engine/` | 1 | **engine.cpp 1866** |
| `src/` restante | 24 | polynomial_gcd 1018, elementary_trig 538, factor 448, eliminate_resultant 437, expr_eval_2 425, simplify 361, solve_2 347, matching_ac 344, solve_solvers_2 343, product_pairs 315, equality_check_1 315, elementary_rules_1 315 … |
| `include/algebra/` | 6 | equality_types.hpp 391, num_value.hpp 369, expr.hpp 355, condition.hpp 200 … |
| Testes ativos | ~33 | complex 657, formula_matrix 556, formula 550, solve 497, rewrite 471, elementary 451, defensive 438, rewrite_rules 400 … |
| `tools/` | 3 | gcd_bench 362, diff_probe 251, integ_matrix_probe 208 |

Total: **73 arquivos >200**, dos quais **62 ativos** (excluído o legado).

### Exclusão registrada: módulo legado

`src/integration/*` + seus testes estão atrás do gate `#error`
(`ALGEBRA_WITH_INTEGRATION=OFF` por default, retirement em `34ee2b2`). **Refatorar código
morto é desperdício**: eles ficam fora da regra e viram candidato a *remoção* própria
(decisão do dono — registrar em `TODO_ROBUSTEZ_E_HIGIENE.md` se confirmado). O gate
(§5 abaixo) isenta `src/integration/` e `tests/integration{,_100,_table_coverage,_adversarial*}*.cpp`.

## 2. Estratégia — padrões que já existem na casa

Nenhuma técnica nova; apenas aplicar os padrões consolidados:

1. **Split-TU com header de detalhe interno** (precedente: `equality/equality_detail.hpp`,
   `rewrite/rewrite_common.hpp`, `solver` `_detail_N`): quando o arquivo tem funções em
   namespace anônimo compartilhadas entre seções, a divisão cria `X_detail.hpp` (interna,
   não pública) declarando o que cruza de TU, e cada seção vira `X_a.cpp`, `X_b.cpp`…
   Regras da casa mantidas: sem `throw`, `-Wshadow`/`-Werror` limpos, ODR-check pelo build.
2. **Inline para fora** nos headers (precedente: `7a258fe` "move real inline bodies out of
   headers"): `num_value.hpp`/`expr.hpp` encolhem movendo corpos inline grandes para um
   `.cpp` irmão — a superfície pública **não muda** (mesmos símbolos, mesmo namespace).
3. **Testes dividem por seção**: cada arquivo novo define mais um `run_*()` registrado no
   driver (`expression_tests.cpp` / driver de igualdade) + entrada em `ALGEBRA_TEST_SRCS`.
   Mover corpo de teste entre arquivos é refactor puro — zero risco lógico.
4. **Divisão por banner**: os maiores arquivos já têm marcas `// ── seção ──`; cada banner
   vira uma fronteira de TU. Nada de reinventar coesão.

## 3. Mapas de divisão propostos (piores ofensores)

### `src/integration_engine/engine.cpp` (1866) → ~7 TUs + `engine_detail.hpp`
Fronteiras já marcadas por banner:
- `engine_detail.hpp` — declara helpers anônimos compartilhados (`num1..3`, `app1`, `same_up_to_factors`, `scale_match`, `confirmed`, Context-aware callbacks…)
- `engine_core.cpp` (~180) — solve/dispatch, first_of, helpers de fator
- `engine_rules_basic.cpp` (~180) — direct rules + registry-driven + recursive/linear + affine
- `engine_trig.cpp` (~200) — inverse-trig, identidades trig, power reduction, reduction formulas §10
- `engine_by_parts_usub.cpp` (~200) — by-parts + u-sub base
- `engine_usub_quotients.cpp` (~200) — grouped u-sub + quotients Phases 1+2
- `engine_formulas_202.cpp` (~200×2) — recognidores §2.02 (#11, #15/#13 bridge, #17, extra kernels)
- `engine_verify.cpp` (~120) — oráculo de derivação §14

### `src/polynomial/polynomial_gcd.cpp` (1018) → 5 TUs + `gcd_detail.hpp`
- `gcd_univariate.cpp` (~150) — helpers univariados + conversions públicas + monic/content
- `gcd_frac_field.cpp` (~200) — Frac/FUni arithmetic + field_divide + field_gcd
- `gcd_int_kernel.cpp` (~200) — kernel inteiro §6/§8 (gsub/gmul/trim/primitive PRS)
- `gcd_mod_p.cpp` (~150) — F_p[x] machine-word arithmetic
- `gcd_crt.cpp` (~150) — §9 CRT reconstruction
- Top-level (`gcd_checked_impl` etc.) fica no TU das conversions.

### Headers públicos grandes (superfície intacta)
- `num_value.hpp` (369) → mover operators aritméticos inline para `num_value.cpp` (~150);
  header fica com tipos + fábricas (~180).
- `expr.hpp` (355) → estáticos factories já vivem na classe; mover `evaluate/print/N` inline
  wrappers para `expr.cpp` se necessário; senão dividir `Extra`/accessors para
  `expr_shape.hpp` (já existe!) sem mudar o que `expr.hpp` inclui.
- `equality_types.hpp` (391) → dividir em `equality_types.hpp` (facades: enums/Result) +
  `equality_trace_types.hpp` (TraceStepKind/records) — mesmo padrão dos tier headers.

### Demais `src/` 300–550 (mapear banner a banner ao executar)
elementary_trig 538 (famílias de identidades), factor 448 (padrões vs motor recursivo vs
consumer square-free), eliminate_resultant 437 (Sylvester vs diagóstico), expr_eval_2 425
(pow_rational/iroot vs resto), simplify 361 (case Add/Mul/Pow), solve_2 347 (gauss vs cramer),
matching_ac 344, solve_solvers_2 343, product_pairs 315, elementary_rules_1 315.

### Testes 300–660 (mecânico)
complex 657 → `run_complex_ct/_parse` separados; formula_matrix 556 → por tier do hub;
formula 550 → blocos PV/A/B; solve 497 → C*/S* grupos; rewrite 471; elementary 451;
defensive 438; rewrite_rules 400; eliminate 371; engine 361; adversarial_mt 418 …
Cada corteMove blocos de `test::check` inteiros + seu setup; IDs preservados.

### `tools/` (3 arquivos)
gcd_bench 362 → grid + regress por TU ou tabela extraída; diff_probe/diff probe 251/208 →
modo de saída separado. Baixa prioridade (não linkam na lib).

## 4. Ordens de execução (lotes)

- **Lote 0 — gate automático** (pré-requisito de tudo): `tests/check_line_limits.sh`,
  integrado ao job `hygiene` mentalmente ao lado do `check_ownership.sh`:
  falha se qualquer `.cpp/.hpp` (exceto legado) passa de **200**; imprime *warning*
  informativo acima de **150**. Começa com allowlist `tests/line_limit_allow.txt`
  listando os 62 violadores atuais; **cada lote remove entradas** — o arquivo morre vazio
  no fim e a regra nunca regrediu. Commit único, verde imediato.
- **Lote 1 — library perversa**: engine.cpp, polynomial_gcd.cpp (os dois acima). Maior
  valor, maior cuidado; um commit por arquivo-dividido.
- **Lote 2 — headers**: num_value.hpp, expr.hpp, equality_types.hpp (+ condition/domain
  se tocados). Superfície pública verificada por `api_gate`/compilação dos consumidores.
- **Lote 3 — src restante >300**: ~12 arquivos, banner-a-banner.
- **Lote 4 — testes >300**: mecânico, ~20 arquivos; valida só rebuild+ctest.
- **Lote 5 — tools + faixa 201–300 remanescente**: fecha a allowlist.
- **Pós-plano (preferência)**: na próxima edição de qualquer arquivo 150–200, avaliar
  corte junto; nada de varredura obrigatória nessa faixa.

## 5. Critérios de aceitação (todo commit de divisão)

1. `cmake --build build-gcc` verde, **zero warnings** (`-Werror` disponível).
2. Build `ALGEBRA_EMBEDDED=ON` verde (contrato exceptions/RTTI-free intacto).
3. `ctest` verde, com **as mesmas entradas de antes**: nenhuma seção nova,
   nenhuma removida, IDs intactos (`ctest -N` conta uma entrada por seção;
   `<suíte>.sections_listed` confirma que a lista registrada é a que o binário tem).
4. Os dois gates shell verdes — hoje rodam dentro do próprio `ctest`
   (`hygiene.ownership`, `hygiene.line_limits`), com a allowlist menor.
5. Diff é **movimento puro**: nenhuma linha de lógica alterada (revisão por banner/seção);
   renomeações só de nomes de TU/arquivo. Headers públicos idênticos em símbolos.
6. Gate §6 do ownership (exceptions/RTTI) continua valendo nos TUs novos automaticamente.

## 6. Riscos registrados

- **Namespace anônimo → header de detalhe**: helpers compartilhados ganham linkage externa;
  `-Wshadow`/ODR do build pegam colisões; nomear com prefixo de módulo (`engine_`, `gcd_`).
- **Coroutines** (`generator<UExpr>` em engine/product_pairs): o TU que *define* a coroutine
  carrega o frame; dividir mantém definição e declaração no mesmo par — sem mudança de
  semantics, mas os testes preguiçosos (entrada viva durante iteração) devem continuar
  passando como estão.
- **Headers públicos**: qualquer mudança de símbolo visível exige menção no `API.md`;
  objetivo é *não* ter nenhuma.
- **Legado**: intocado de propósito; se for removido someday, os números deste plano
  mudam (para melhor).

## Status

- [ ] Lote 0 — gate + allowlist
- [x] Lote 1 — engine.cpp (16 TUs, aa6b5ce), polynomial_gcd.cpp (9 TUs)
- [ ] Lote 2 — headers (num_value, expr, equality_types)
- [ ] Lote 3 — src >300 (12 arquivos)
- [ ] Lote 4 — testes >300 (~20 arquivos)
- [ ] Lote 5 — tools + 201–300 (allowlist vazia)
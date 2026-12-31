# Código morto — auditoria estática (somente leitura)

**Data:** 2026-12-31 · **Repo:** `/home/astro/dev/algebra` (SymMath, C++23) ·
**Escopo:** definições em `src/` e `include/`; referências em `src`, `tests`, `examples`,
`ui`, `docs`. **Nenhum arquivo de código foi editado, deletado ou compilado.** O único
arquivo criado neste trabalho é este relatório. `build/` foi usado apenas para leitura
(`nm`, `compile_commands.json`); `build-cov-20261231/` e as cópias vendorizadas em
`esp32/` foram **excluídas** do corpus (duplicam código e inflariam as contagens).

> **Conclusão em uma frase:** o projeto tem quase nenhum código morto interno
> confirmado — apenas **7 funções** com confiança Alta (todas com 0 referências em
> código e verificação manual) — e uma cauda longa de API pública/inline *não
> exercida*, que **não é código morto**. Zero de `#if 0`, zero de declarações sem
> definição confirmadas e zero de código inalcançável real.

---

## 1. Metodologia

### 1.1 Extração de definições (heurística, não AST)

Scripts em `/tmp` (fora do repo): `/tmp/extract3.py`, `/tmp/count_refs.py`,
`/tmp/decl_def.py`, `/tmp/unreach.py`.

- Varredura de `src/**/*.cpp|hpp|h` + `include/**/*.hpp|h` (308 arquivos).
- Uma definição é um cabeçalho de função terminando em `{` (corpo) ou
  `= default/delete`, com nome resolvido para trás (incl. `Class::name`, `~Dtor`).
  Protótipos terminados em `;`, chamadas, lambdas e inicializadores de construtor
  são filtrados. Saída: **4.432 definições** (4.184 em `src/`, 248 em `include/`).
- O texto é limpo antes da análise (comentários e literais viram espaços,
  preservando linhas). **Correção registrada:** separadores de dígito
  `0xFFFF'FFFFu` / `1'000'000'000u` (6 arquivos) foram inicialmente tratados
  como literal `char` e apagaram trechos de arquivo; a correção (apóstrofo
  entre alfanuméricos não abre `char`) foi aplicada e tudo foi re-extraído
  (4.409 → 4.432 definições; ex.: 4 helpers de `src/core/integer.cpp`
  só apareceram depois).

### 1.2 Contagem de referências

- Corpus limpo de 2.105 arquivos: `src` 203, `include` 105, `tests` 122,
  `examples` 10, `ui` 46, `docs` 1.619. Referências são ocorrências por
  fronteira de palavra do nome **fora do span do próprio cabeçalho** da
  definição (declarações em headers contam como referência — por isso a
  tabela de "API não exercida" filtra por *área*: só `include` = declaração,
  sem chamador em `src/tests/examples/ui`).
- `docs` é reportado **separado** de código: menção em documentação não é
  uso. "code_excl" = referências fora do próprio cabeçalho em
  `src+include+tests+examples+ui`.
- Classificação: `public_header_inline` (`include/`), `internal_header`
  (`src/**/*.hpp`), `internal_cpp_anon_static` (namespace anônimo/`static`
  em `.cpp`), `qualified_cpp` (`Class::name` em `.cpp`), `free_cpp_unqualified`.
- Limitações conhecidas da heurística: contagem por **nome nu** funde
  sobrecargas e membros com o mesmo nome (`ok`, `resolved`, `format`);
  nomes de membro usados via `.name()` contam como ocorrência do nome nu
  (conservador — evita falso morto), mas a qualificação `Class::` não é
  propagada para o uso. Funções geradas por macro não são extraídas
  (§4.4). Construtores/destrutores/`operator` são subcontados.

### 1.3 Cruzamento com `nm`

- `nm -C --defined-only build/libsymmath.a build/libsymmath_localize.a`
  (8.559 linhas parseadas: `T` 1.815, `t` 1.605, `W` 2.086, `r` 2.439).
  `names.cpp` pertence a `libsymmath_localize.a`, não a `libsymmath.a` —
  cruzamento só com a primeira gerava 183 falsos "sem símbolo".
- Padrão de busca no símbolo desmangled: `::nome` seguido de `<`, `(` ou
  `[` (cobre `[abi:cxx11]`). Ausência de símbolo **não prova morto**:
  inlining em `-O3`, templates/inline em header, funções sob `#if` desligado
  e — neste build — nem LTO nem `--gc-sections`
  (`SYMMATH_OPTIMIZE_SIZE=OFF`, conferido em `CMakeLists.txt:302-303` e no
  `compile_commands.json` de `polynomial.cpp`: só `-O3`, sem `-flto`).
  Presença de símbolo **não prova uso** (linker não descarta função de
  ligação externa nunca chamada).

### 1.4 Resultados agregados

| Classe | Definições | code_excl = 0 | code_excl = 1 | Sem símbolo `nm` |
|---|---|---|---|---|
| `internal_cpp_anon_static` | 2.396 | 5 | 1.051 | 1.305 |
| `public_header_inline` | 248 | 18 | 7 | 207 |
| `internal_header` | 123 | 3 | 4 | 42 |
| `free_cpp_unqualified` | 1.443 | 3 | 146 | 19 |
| `qualified_cpp` | 222 | 0 | 2 | 0 |
| **Total** | **4.432** | **29** | **1.210** | — |

Os 1.051 helpers internos com exatamente 1 referência são frágeis (um
chamador), **não mortos**. Os 1.305 `internal_cpp` sem símbolo são, na
grande maioria, inlined em `-O3` (ver §5).

### 1.5 clang-tidy — tentado, inviável neste toolchain

Comando tentado: `clang-tidy -p build -checks='-*,misc-unused-parameters,bugprone-unused-return-value,modernize-use-nodiscard'`
sobre `src/engine/status.cpp`, `src/algebra/polynomial.cpp`, `src/core/trap.cpp`.
**Não executou:** clang-tidy 14 (Ubuntu) não aceita `-std=c++23` (só até
`c++2b`), rejeita o PCH `.gch` gerado pelo GCC e, com `compile_commands.json`
sanitizado em `/tmp/ctd` (`-std=c++2b`, PCH removido), ainda falha contra
a libstdc++ 13 (`auto(__p)` — sintaxe C++23). Portanto clang-tidy foi
**pulado por incompatibilidade de toolchain, não por custo**; nenhuma
conclusão deste relatório depende dele.

---

## 2. Candidatos — Confiança Alta (remover só após verificação)

Critério: 0 referências em código fora do próprio cabeçalho, conferido por
`grep -rnw` bruto (não só pela heurística) e sem declaração em header.
Remoção exige confirmação de que não há chamador via macro/template/callback.

| # | Arquivo:linha | Função | Tipo | Refs código | `nm` | Ação |
|---|---|---|---|---|---|---|
| 1 | `src/core/integer.cpp:411` | `span_bit_length` | anon ns | 0 | ausente | Remover bloco inteiro (ver #2–4) |
| 2 | `src/core/integer.cpp:430` | `compare_padded` | anon ns | 0 | ausente | Remover bloco inteiro |
| 3 | `src/core/integer.cpp:447` | `shift_left_one` | anon ns | 0 | ausente | Remover bloco inteiro |
| 4 | `src/core/integer.cpp:463` | `sub_padded` | anon ns | 0 | ausente | Remover bloco inteiro |
| 5 | `src/algebra/polynomial.cpp:474` | `divide_full` | anon ns | 0 | ausente | Remover (wrapper) |
| 6 | `src/algebra/arith_fold.cpp:1055` | `as_powered_factor` (+ struct `BasePower`, :1045) | `calc_detail` | 0 | `T` | Remover função e tipo |
| 7 | `src/engine/definitions.cpp:279` | `definition_table` | `symmath` | 0 | `T` | Remover **ou** declarar em `definitions.hpp` + teste |

Detalhes:

1. **Bloco anônimo de `src/core/integer.cpp:403–479`.** Contém *somente* as
   quatro funções acima — nenhum outro código. `grep -rnw` em
   `src include tests examples ui` encontra apenas as próprias definições.
   Provável resíduo de refactor (versões "padded" substituídas por
   `compare_magnitude`/`add_magnitude`/`sub_magnitude`/`mul_magnitude`,
   `integer.cpp:195–252`, que têm chamadores). Remoção do bloco é a ação
   mais segura da lista.
2. **`divide_full` (`polynomial.cpp:474`)** apenas empacota
   `divide_full_report` (mesma TU, :444), que é o que os chamadores reais
   usam (:782, :795, :823). Nenhum chamador do wrapper.
3. **`as_powered_factor` (`arith_fold.cpp:1055`)** vive em
   `namespace symmath::calc_detail`, sem declaração em
   `src/algebra/arith_fold.hpp` (que declara `merge_same_base_powers`,
   :235). O único consumidor histórico era a versão esp32 de
   `calc_detail.cpp`, fora do repo principal. O símbolo `T` no `.a` prova
   apenas que a compilação manteve a função de ligação externa.
4. **`definition_table` (`definitions.cpp:279`)** já é flaggeada por um
   comentário no próprio código (`REVIEW(contract)[LIKELY]`, :277–278):
   "defined here but declared in no header, so external callers cannot
   name it". Zero chamadores; o header só a menciona num exemplo
   (`include/symmath/engine/definitions.hpp:135`). Decidir: declarar +
   teste de uso, ou remover.

---

## 3. Candidatos — Confiança Média (API não exercida / completude — não remover sem decisão)

### 3.1 API pública sem chamador (manter; adicionar teste ou documentar)

Estas têm declaração `SYMMATH_API` (ou `inline` em header público), símbolo
ou corpo no header e **zero chamadores em `src/tests/examples/ui`** —
são superfície pública intencional, não código morto.

| Arquivo:linha | Função | Evidência |
|---|---|---|
| `src/linalg/matrix.cpp:118` | `Matrix::from_function` | Só a declaração em `include/symmath/linalg/matrix.hpp:60`; `nm T`; refs código = 1 (declaração). Em cópias esp32 antigas era usada internamente; no principal passou a usar `build_function` |
| `src/linalg/matrix.cpp:161` | `Matrix::with_entry` | Idem (`matrix.hpp:116`) |
| `include/symmath/core/expression_enums.hpp:22,24,26,28,30,32,34,36,40` | `is_numeric`, `is_atomic`, `is_algebraic`, `is_functional`, `is_evaluation`, `is_structural`, `is_calculus`, `is_linear_algebra`, `is_logic` | `constexpr` inline; refs só em `docs` |
| `include/symmath/core/interval.hpp:75` | `RationalInterval::is_point` | Inline `SYMMATH_API`; refs só em `docs` |
| `include/symmath/core/numeric_facade.hpp:91` | `NumericValue::is_exact` | Inline `SYMMATH_API`; refs só em `docs` |
| `include/symmath/engine/traversal.hpp:21,32` | `every_level()`, `at_depth()` | `SYMMATH_API inline`; refs só em `docs` |
| `include/symmath/solver/solve.hpp:155` | `SolutionSet::is_generic` | Inline `SYMMATH_API`; refs só em `docs` |
| `src/engine/status.cpp:36` | `is_debug_stub_build()` (sempre `false`) | Declarado em `status.hpp:133`; comentário explícito: "A funcao PERMANECE para diagnosticos de builds futuros parcialmente-stub" |
| `include/symmath/core/expression.hpp:132–135` | `Node::arg_begin` (×2), `Node::arg_end` (×2) | Inline em header público; 0 refs em código. Provavelmente resíduo da API de operandos (`arg_data`/`arg_at` são usados). **Média-baixa** — verificar se `Node` é superfície pública ou interna antes de remover |
| `include/symmath/calculus/integrate.hpp:330` | `IntegralElementarityDecision::proven_non_elementary` | 1 ref, em `tests` |
| `include/symmath/core/intrusive_ptr.hpp:49,52` | `node_heap_charge`, `node_heap_discharge` | `inline` free; 1 ref em `include` (o próprio canal de alocação) |

### 3.2 Container interno — completude, não morto

| Arquivo:linha | Função | Evidência |
|---|---|---|
| `src/internal/canon_flat_map.hpp:97` | `flat_ordered_map::size_is_zero` | 0 refs textuais, mas símbolo `W` instanciado (2) no `.a` — instância por uso genérico/probing do stdlib; manter como acesso equivalente a `empty()` |
| `src/internal/canon_flat_map.hpp:137,142` | `cbegin`, `cend` | Idem (12 símbolos `W` de `std::vector`/`flat_ordered_map`); sem chamada textual no repo, mas instanciados. Não há prova de morto — provavel chamada via `std::cbegin`/algoritmo genérico |

### 3.3 Macro definida e nunca usada

| Arquivo:linha | Item | Evidência |
|---|---|---|
| `include/symmath/core/api.hpp:46` | `#define SYMMATH_STUB SYMMATH_EXPORT` | Única ocorrência no repo é a própria definição. Macro de marcação de superfície stub, documentada em `api.hpp:39–46`; manter se for contrato de ferramenta externa, senão remover. Confiança **Baixa** |

---

## 4. Outras buscas (resultados negativos verificados)

### 4.1 `#if 0` / branches mortos por macro

- `#if 0`: **0 ocorrências** em `src/` + `include/`.
- Macros condicionais encontradas (só estas): `SYMMATH_TRACE`,
  `SYMMATH_NO_EXCEPTIONS`, `SYMMATH_NO_IO`, `SYMMATH_NODE_HEAP_BUDGET_BYTES`,
  `SYMMATH_BUILD_SHARED`, `SYMMATH_TRAP`, `__GNUC__`/`_MSC_VER`/`__clang__`.
- `SYMMATH_TRACE`, `SYMMATH_NO_IO` e `SYMMATH_NODE_HEAP_BUDGET_BYTES` são
  definidos via CMake (`CMakeLists.txt:282–286`), padrão `OFF` — código
  atrás deles (ex.: `src/internal/trace.cpp`, os no-ops `trace_*` em
  `#else` de `simplify.cpp:516+`, `integrate.cpp:189`, `roots.cpp:115`)
  é opt-in intencional, não morto.
- `SYMMATH_TRAP` (`src/core/trap.cpp:27`) **nunca é definido no repo**:
  gancho de plataforma intencional; o padrão é `std::abort()`. Manter.
- `SYMMATH_BUILD_SHARED` (`include/symmath/core/api.hpp:27`): só em
  builds compartilhados; este build é `STATIC`. Não é morto.

### 4.2 Declarações sem definição / definições sem declaração

- **Declarações sem definição: 0 confirmadas.** A varredura heurística
  listou 10, todas artefatos do parser (ex.: `match_q` em
  `include/symmath/engine/patterns.hpp:313` — definida em
  `src/engine/patterns.cpp:844`; os demais são corpos inline/calls
  capturados como declaração).
- **Definições sem declaração em header: 287 por nome nu.** Quase todas
  são helpers internos em namespace de TU (`namespace {` ou namespace
  interno como `calc_detail`) com chamadores — padrão de projeto, não
  morto. **Exceções com 0 refs são exatamente os itens Alta #6 e #7**
  (`as_powered_factor`, `definition_table`).

### 4.3 Blocos comentados e código inalcançável

- **Código comentado: nenhum bloco de código desativado.** As sequências
  `//` longas são documentação de contrato (a maior: 241 linhas em
  `src/core/assumptions_sos.cpp:236`, especificação de bases Gram — texto
  normativo, não código). Nenhum `/* … */` com código.
- **Inalcançável: 0 casos reais.** A heurística de profundidade de
  chaves gerou 26 hits, todos inspecionados: `break` após `return` em
  `switch` exaustivos (`src/algebra/complex.cpp:525+`, `structural.cpp:1043+`)
  e `return` de corpo de lambda (`src/engine/rules.cpp:331,348`,
  `src/calculus/sum_product.cpp:1201+`). O `break` pós-`return` é
  cosmético (Baixa) — não há código após `return`/`throw` em bloco
  incondicional.
- `TODO`/`FIXME` (palavra, case-sensitive): **0 TODO/FIXME de ação** —
  ocorrências de "TODO" são a palavra portuguesa ("para todo x",
  `TODO-ZERO`, `TODO o plano`). `STUB`/`stub` é o catálogo
  `operation_is_stub` (funcionando, com testes em
  `tests/algebra_trig_structural_test.cpp:1308+`).

### 4.4 Falso-positivos conhecidos (por que `grep`/cobertura não bastam)

| Falso positivo | Exemplo verificado | Por quê |
|---|---|---|
| Inlining `-O3` remove símbolo mesmo com ligação externa | `src/algebra/polynomial.cpp:501` `collected_term`, `:522` `collect_powers`, `src/calculus/integrate.cpp:4806` `integrate_definite_symmetric_odd` | 1 chamador em `src`, mas 0 símbolo no `.o`/`.a` — o compilador inline-ou e descartou a cópia. Ausência de `nm` ≠ morto |
| Templates/inline em header | 207 `public_header_inline` sem símbolo | `W`/`inline`/`constexpr` não geram `T` por TU; instanciados sob demanda |
| Função gerada por macro | `src/core/assumptions.cpp:1132` `SYMMATH_PREDICATE`, `src/core/expression.cpp:1083` `SYMMATH_FN` | A definição vive na macro (`assumptions.cpp:1124–1130`); o extrator vê a invocação, não as 8 funções geradas (`real`, `complex`, …) |
| Nome nu funde sobrecargas/membros | `ok` (`src/internal/poly_canon.cpp:1257`), `format` | Centenas de ocorrências de nomes idênticos em classes distintas; contagem por nome nu não prova uso *deste* overload |
| Estrutura local | `src/algebra/expand.cpp:746` `DepthGuard` | Struct local usada imediatamente via `guard`; nome não reaparece no corpus |
| Callback / `std::function` | `Matrix::from_function` usa `std::function<Expression(long long,long long)>` | Chamadas por tipo de callback não aparecem como ocorrência do nome da função |
| `nm` presente ≠ usado | `as_powered_factor` (`T`), `definition_table` (`T`) | Funções de ligação externa nunca chamada permanecem no arquivo |
| Docs inflando refs | `is_*` de `expression_enums.hpp` | Só menções em `docs/`; por isso "code_excl" separa `docs` |

---

## 5. Recomendações (ordem sugerida)

1. **Remover (Alta)** — após uma passada final de `grep -rnw` por nome em
   todo o repo (incl. `ui/` e `esp32/` como checagem, sem depender delas):
   bloco `src/core/integer.cpp:403–479`, `divide_full`,
   `as_powered_factor`+`BasePower`, e decidir `definition_table`
   (remover ou declarar+testar). Rebuild + suíte de testes.
2. **Adicionar teste / exercitar (Média)** — `Matrix::from_function`,
   `Matrix::with_entry`, e os acessores `is_*`/`is_point`/`is_exact`/
   `every_level`/`at_depth`/`is_generic` (um teste por família; ou
   aceitar como superfície pública documentada).
3. **Manter** — `is_debug_stub_build`, `SYMMATH_TRAP`, `SYMMATH_STUB`
   (salvo decisão de remover o macro), `canon_flat_map::cbegin/cend/
   size_is_zero`, todo código atrás de `SYMMATH_TRACE`/`SYMMATH_NO_IO`.
4. **Higiene cosmética (Baixa)** — remover `break` após `return` em
   `switch` exaustivos (`complex.cpp:525–555`, `structural.cpp:1043–1081`,
   `simplify_detail.cpp:316,319`) se o estilo do projeto preferir; não é
   correção de correção. Evitar extrair `Node::arg_begin`/`arg_end`
   sem antes decidir se `Node` é API pública.

---

## 6. Artefatos e reprodutibilidade

- Scripts (fora do repo, somente leitura sobre o código): `/tmp/extract3.py`
  (extração), `/tmp/count_refs.py` (refs + `nm`), `/tmp/decl_def.py`
  (decl/def), `/tmp/unreach.py` (inalcançável). Saídas intermediárias:
  `/tmp/defs.jsonl`, `/tmp/defs_counted.jsonl`, `/tmp/nm_demangled.txt`.
- Ambientes: `nm` GNU Binutils 2.38, `clang-tidy` 14 (não executável
  neste toolchain, §1.5), `python3` 3.x, `grep`. Nenhuma compilação foi
  feita neste trabalho.

# L-MATCHER — Redesign assessment (matcher de expressões)

> Estado: avaliação + uma fatia implementada (flattening AC-atom em
> `match_flat`). Não é um patch do motor inteiro. Não commitar nesta
> entrega; `docs/PENDENCIAS.md` não foi editado (atualização do lead).
> Fonte normativa: `docs/EXPRESSION_MATCHER_TEST_SUITE.md` §§1–5, 13 e 16
> (contratos, propriedades P01–P12, casos §5) e `docs/PENDENCIAS.md` §L,
> item **L-MATCHER**.

## 0. Nota sobre a “seção 15”

A seção 15 foi **removida na limpeza de 2026-12-27**: o arquivo
`docs/EXPRESSION_MATCHER_TEST_SUITE.md` (linhas 2041–2043) contém apenas

> Seção removida na limpeza 2026-12-27 — pendência viva centralizada em
> `docs/PENDENCIAS.md` §L (L-MATCHER).

Portanto esta avaliação não cita um texto §15 inexistente. Ela reconstrói o
despacho a partir de: (a) o cabeçalho de re-auditoria do próprio documento
(estado: “spec da suíte do matcher ainda não implementada —
`unify_expressions` ausente do código (L-MATCHER)”); (b) `PENDENCIAS.md`
§L, que classifica L-MATCHER como **REDESENHO** — “só existe em harness
órfão `tools/mutation_match_harness.cpp:236`; matcher vivo é
`patterns.cpp:547`” (numeração anterior à fatia desta entrega); e
(c) inspeção direta do código vivo. Onde a spec e o código divergem, o
código vale como contrato atual e a spec vale como alvo — ver §1.3.

## 1. Estado atual (inspecionado)

### 1.1 O que existe

| Peça | Local | Comportamento |
|---|---|---|
| Matcher estrutural | `src/engine/patterns.cpp:464` (`match_node`), `match_with_bindings` (l. 548) | Casamento nó-a-nó, ordem e aridade posicionais; ligações via `bind_consistent` (l. 256): repetição do mesmo nome exige `expr_equal` estrutural. `Alternative` commita na primeira branch; `Sequence`/`SequenceAny` fazem backtracking de contagem; `Except`, `OptionalPart`, `Conditional`, `Satisfying` usam cópias-trial. Contrato documentado no cabeçalho do TU (l. 1–22). |
| Matcher AC (flat) | `src/engine/patterns.cpp:561` (`match_flat_parts`), `match_flat` (l. 609, pós-fatia) | Somente padrões `headed("add"\|"mul", …)` sobre nós `Add`/`Mul`. Backtracking de multiconjunto sobre os argumentos, cada parte consome um argumento distinto, ligações via cópias-trial (rollback por ramo preservado). |
| Entrada de reescrita | `src/engine/patterns.cpp:666` (`first_rewrite`) | Tenta o casamento estrutural; só se ele **falhar** no nó, tenta `match_flat`. `replace_all`/`replace_at_levels` passam por aqui. |
| Demais consumidores | `src/engine/definitions.cpp:129`, `src/engine/composition.cpp:74` | Só `match_with_bindings`/`match` estrutural — **sem** fallback flat. |
| API pública | `include/symmath/engine/patterns.hpp` | `Pattern`, `MatchResult` (imutável), `match`, `match_with_bindings`, `match_q`, `match_flat`, `replace_list`, `replace_all`, `replace_at_levels`, `replace_part`, `apply_at_levels`. **Não há** `unify`, `unify_expressions`, `unify_canonical`, `instantiate`, `lift`, `match_pattern`, `TermPattern`, `Unifier`. |

### 1.2 O que não existe (confirmado por busca em `include/`, `src/`, `tests/`)

- **Nenhum unificador.** `tools/mutation_match_harness.cpp` inclui
  `"internal/pattern_match.hpp"` (l. 6) — arquivo inexistente no repo — e
  usa `unify_expressions`, `unify_canonical`, `unify`, `instantiate_term`,
  `lift`, `match_pattern`, `rewrite_first` (l. 234–386). É um harness
  órfão, não compilado pela build (não aparece no `CMakeLists.txt`).
- **Nenhum oráculo independente ligado aos testes C++.** Existe
  `tools/matcher_oracle.py` (host, `ref_match`/`ref_unify`, com
  `norm()` que achata os dois lados — §3.3 da spec), mas nenhum teste de
  `tests/` o invoca; `tests/engine_patterns_test.cpp` só confere ligações
  selecionadas com `is_equal`/`expr_equal` e não re-instancia o padrão
  contra o sujeito original (propriedade P01 da spec).

### 1.3 Construtores: por que “achatamento” é uma questão real

`make_add`/`make_mul` (`src/core/expression.cpp:923,925`) delegam a
`build_add`/`build_mul` (l. 770, 779), que são `build_nary` puro:
**sem flatten, sem ordenação, sem fold**. `Add(a, Add(b,c))` é
representável e distinto de `Add(a,b,c)`. Logo, um matcher AC que só
compara `expression.args()` com `pattern.parts` (estado pré-fatia)
falhava em `Mul(a, Mul(b,c))` contra `mul{x_,y_,z_}` e em padrões com
`headed` aninhado de mesmo operador — o gap concreto desta fatia (§3).

## 2. Gaps (classificados pela spec)

1. **Dois motores, sem semântica unificada (P02/P08).** `match` é
   estritamente estrutural; o modo AC só existe em `match_flat` e só é
   alcançado por `replace_all`/`replace_at_levels`. `match_with_bindings`,
   `replace_list` e `definitions.cpp` nunca veem permutações. A resposta
   depende da porta de entrada, não do padrão — exatamente o que a spec
   §2.2 pede para declarar explicitamente por operação.
2. **Só AC-atom; faltam os modos declarados em §2.2.** Sem AC-group
   (variável imediatamente sob `Add`/`Mul` consumindo um multiconjunto
   não-vazio, recombinado pelo operador — casos A17–A23), sem ACU
   (unidade `Add→0`/`Mul→1`, A25–A26), sem partial AC (resto preservado,
   A24/R15). `match_flat` exige aridade exata e um operando por parte.
3. **Sem flattening (corrigido nesta fatia, §3).**
4. **Consistência de ligação repetida é estrutural, não AC.** `f(u,u)`
   contra `f(Add(a,b), Add(b,a))` falha (§5.2 A09), e `Add(u,u)` só casa
   sob `expr_equal` de operandos achatados. Na fatia, o AC-atom achatado
   cobre a repetição *entre operandos achatados*; a repetição sob um
   operador AC aninhado dentro de outro cabeça (ex.: `f`) segue residual.
5. **Sem unificação bilateral (P04–P06, §5.3 U01–U28).** Sem
   occurs-check, sem composição transitiva de substituições, sem estado
   inicial de bindings (T01/T02 in-testáveis: a API não aceita bindings
   de entrada). Qualquer “unify” hoje seria `match` unilateral disfarçado
   — a spec §2.1 proíbe confundir os dois.
6. **Status binário.** `bool` / `std::optional<MatchResult>` não
   distinguem `NO_MATCH` de `UNSUPPORTED`/`RESOURCE_LIMIT`/`INVALID_INPUT`
   (§2.4). `match_flat` devolve `nullopt` para cabeça errada, aridade,
   ausência de casamento e expressão nula indistintamente. O orçamento de
   `ResourceLimits` só governa iterações/nós do `rewrite_to_stable`, não
   a busca do matcher (sem teto de passos; `match_flat_parts` é
   exponencial em permutações).
7. **Escopo/Lambda sem modelo.** `Lambda` é tratado como nó comum com
   argumentos posicionais; sem equivalência alfa, sem binders, sem
   captura (§5.4). Identidade de ligação é apenas `Identifier`
   (texto + procedência); não há namespace de metavariável distinto de
   símbolo rígido além da espécie do `Pattern`.
8. **Soundness sem testemunho independente (P01, §13.3).** Nenhum teste
   re-instancia o padrão com os bindings e compara com o sujeito
   original; um binding errado que “volta a casar” passaria.

Itens **não** considerados gap: identidade de função customizada
(`head_identifier` usa identidade; catálogo usa nome canônico de
`FnKind`, `patterns.cpp:243–253`); `pattern_equal`/`pattern_equality`
distinguem predicados anônimos como `Indeterminate`; rollback por ramo
em `match_flat_parts`/`match_alternative`/`match_sequence_part` já era
correto — foi **pinado** nesta fatia em vez de reimplementado.

## 3. Fatia implementada (AC-atom com achatamento dos dois lados)

**Arquivo:** `src/engine/patterns.cpp` (`match_flat`, l. 609–628;
helpers `flatten_subject_args` l. 590, `flatten_pattern_parts` l. 599).
Documentação atualizada em `include/symmath/engine/patterns.hpp`
(`match_flat`). Nenhum `.cpp` novo; nenhum `CMakeLists.txt` alterado.

**Antes:** `if (expression.args().size() != pattern.parts.size()) return
std::nullopt;` e backtracking sobre `args()`/`parts` brutos.

**Agora:** (1) achatar recursivamente os argumentos do sujeito cujos
filhos são do mesmo tipo (`Add` em `Add`, `Mul` em `Mul`); (2) achatar
recursivamente as partes do padrão que são `headed` do mesmo operador;
(3) comparar aridade **depois** do achatamento (fail-closed); (4)
backtracking de multiconjunto existente, inalterado (trial copies →
repetição consistente e rollback). Operadores distintos nunca são
splicados. Casos sem aninhamento produzem exatamente as listas originais,
logo nenhum casamento prévio muda.

**Testes:** `tests/engine_patterns_test.cpp::test_match_flat_nested_ac_atom`
(13 checks): sujeito aninhado `Mul(a,Mul(b,c))` e permutado
`Mul(Mul(c,b),a)` (A06), padrão aninhado `mul{Mul(x_,y_),z_}`, literal
profundo em `add{Add(x_,b),y_}`, repetição com rollback
(`add{x_,x_,b}` vs `add{b,a,a}` → `x=a`), aridade fail-closed nos dois
lados, fronteira Mul-dentro-Add, e fallback em `replace_all` para sujeito
e padrão aninhados. Antes da fatia: 7 dos 13 falhavam; depois: 59/59
na suíte.

**Decisão de escopo:** achatar só o *raiz* de `match_flat`. O
achatamento não atravessa outras cabeças (`f(Add(...))` continua
posicional dentro de `match_node`), nem `Named`/`Conditional` envolvendo
`headed` de mesmo operador. Isso é residual explícito (§4, fase 2), não
silêncio: o pin de fronteira Mul-dentro-Add documenta o limite.

## 4. Arquitetura escolhida (redesign, por fases)

Princípios (spec §§2, 16): contrato antes de otimização; P01/P02/P04/
P06/P07 primeiro; oráculo antes do motor; nada de fuzzy/semântica
numérica no matcher; ROM só com o núcleo.

### Fase 1 — Unificar o núcleo do casamento (próxima)

- Um único `match_impl(expr, pattern, Bindings&, MatchMode)` com
  `MatchMode ∈ {Ordered, ACAtom}` threadado por `match_node` /
  `match_arguments` (hoje `match_flat_parts` é um segundo laço, fora do
  laço principal). `match_flat` vira *adapter* sobre `match_impl` ACAtom
  no nó raiz; `match_with_bindings` permanece `Ordered` por compat
  (decisão: **não** mudar a semântica de `match` de uma vez — pins
  existentes e consumidores `definitions.cpp`/`composition.cpp` dependem
  dela).
- Consistência de ligação repetida passa a usar a igualdade do modo:
  `Ordered` → `expr_equal`; `ACAtom` → igualdade de multiset achatado
  (helper `ac_equal_flat`, só `Add`/`Mul` de mesmo operador, multiplicidade
  preservada). Isso resolve A09/A10 sem tocar `bind_consistent` dos
  demais modos.
- Status interno `MatchStatus {Matched, NoMatch, Unsupported,
  ResourceLimit, InvalidInput}`; as faces públicas `bool`/`optional`
  viram adapters (`false`/`nullopt` só para `NoMatch`+`Unsupported`,
  documentado), sem mudar assinatura nesta fase.
- Orçamento de passos/nós na busca (contagem em `match_flat_parts`
  generalizado), estourando em `ResourceLimit` — distinto de `NoMatch`.

### Fase 2 — AC-group / ACU / partial (só com oráculo)

- AC-group: variável sob cabeça AC consome subconjunto não-vazio dos
  operandos achatados e é recombinada com `make_add`/`make_mul` (nunca
  `List`); enumeração por partições como em `tools/matcher_oracle.py`
  `ref_match(..., "ac_group")` (§3.3). ACU só com flag explícita
  (unidade `0`/`1` + colapso do nó). Partial AC devolve o restante
  consumido/contexto — exige nova face de resultado, não `bool`.
- Só entra com pins de §5.2 A17–A27 e A24/R15 derivados do oráculo.

### Fase 3 — Unificação (motor separado)

- Bilateral, por equações pendentes (§3.4): resolver via substituição,
  occurs-check com detecção de ciclo indireto, composição transitiva.
  `unify_expressions` = `lift` (só termos rígidos) + igualdade
  estrutural/AC — testado como tal, nunca como unificador. `instantiate`
  com detecção de ciclo. Só depois do núcleo da fase 1 estabilizar.

### Testes/oráculo (transversal)

- Portar `ref_match`/`ref_unify` de `tools/matcher_oracle.py` para um
  harness host-only (sem tocar a ROM), gerando os casos §5.1–§5.5 como
  pins fixos em `tests/engine_patterns_test.cpp` (ou TU novo registrado
  pelo lead, se necessário — fora do escopo desta entrega). Cada caso
  positivo verifica binding esperado; cada sucesso verifica
  instânciação independente contra o sujeito original (P01).

## 5. Residual (não feito, deliberadamente)

- `match`/`match_with_bindings`/`replace_list`/`definitions.cpp`/
  `composition.cpp` sem fallback flat (ainda só `replace_all`).
- AC sob cabeças não-AC (`f(Add(...))`), AC-group, ACU, partial AC,
  Lambda/alfa, `simplify`/`full_simplify` usando `match_flat`.
- Unificação inteira (`unify*`, `instantiate`, `lift`), status
  público, teto de busca, oráculo host ligado ao C++.

## 6. Verificação

```bash
cmake --build --preset host-dev -j8
timeout 480 ctest --preset host-dev -R math_algebra_engine_patterns --output-on-failure  # 59/59
timeout 480 ctest --preset host-dev -R sympy_parity --output-on-failure                  # Passed
```

Pré-fatia, a nova suíte falhava em 7 checks (gap reproduzido antes da
correção). Nenhum comando excedeu o limite de 8 minutos; nenhum commit
foi feito.

# Réplica do tutorial Wolfram "Patterns" — subconjunto medido no oráculo

Fonte: https://reference.wolfram.com/language/tutorial/Patterns.html
Oráculo local: Mathematica/WolframScript 12.3.0 (Windows 64-bit), sonda
`tmp/patterns_oracle.wl` (149 exemplos do tutorial extraídos; os medidos
abaixo são os que viraram pins). Réplica no motor público
`include/symmath/engine/patterns.hpp` + `src/engine/patterns.cpp`, testada
em `tests/engine_patterns_test.cpp` (ctest `math_algebra_engine_patterns`,
32 verificações).

## Medido no oráculo (12.3)

| Exemplo do tutorial | Saída medida | Réplica |
|---|---|---|
| `{f[h[4], h[4]], f[h[4], h[5]]} /. f[x : h[_], x_] -> r[x]` | `{r[h[4]], f[h[4], h[5]]}` | `named(x, headed(h, {any()}))` + `variable(x)` |
| `f[a^b] /. f[x : _^n_] -> p[x, n]` | `p[a^b, b]` | `named` sobre `of_type(Pow)` com parts |
| `{a, b, c} /. (a \| b) -> p` | `{p, p, c}` | `alternative({literal(a), literal(b)})` |
| `Cases[{1,0,2,0,3}, Except[0]]` | `{1, 2, 3}` | `except(literal(0))` |
| `Cases[{a,b,0,1,2,x,y}, Except[_Integer]]` | `{a, b, x, y}` | `except(of_type(Rational))` |
| `Cases[..., Except[0, _Integer]]` | `{1, 2}` | `except(literal(0), of_type(Rational))` |
| `MatchQ[f[a], f[x__]]` / `MatchQ[f[], f[x__]]` | `True` / `False` | `sequence_one_or_more` (min 1) |
| `MatchQ[f[1,2], f[__Integer]]` / `f[1,a]` | `True` / `False` | elemento tipado casa TODOS |
| `MatchQ[f[], f[x___]]` | `True` | `sequence_zero_or_more` (min 0) |
| `Cases[{f[a], f[a,b,a], f[a,a,a]}, f[a..]]` | `{f[a], f[a,a,a]}` | `repeated(literal(a), 1, -1)` |
| `Cases[..., f[a.., b..]]` | `{f[a,a,b], f[a,b,b]}` | dois `repeated` sequenciais |
| `Cases[..., f[Repeated[a, {2,3}]]]` | `{f[a,a], f[a,a,a]}` | `repeated(literal(a), 2, 3)` |
| `Cases[..., f[Repeated[a, {2}]]]` | `{f[a,a]}` | `repeated(literal(a), 2, 2)` |
| `ReplaceList[f[a,b,c,d], f[Longest[x__], y__]]` | primeiro `g[{a,b,c},{d}]` | `sequence_one_or_more(..., longest=true)` |
| `ReplaceList[..., f[___, Shortest[x__], ___]]` | primeiro `g[a]` | `longest=false` (ordem ascendente) |
| `{f[a,a], f[a,b]} /. f[x_, x_] -> p[x]` | `{p[a], f[a,b]}` | `headed` + `replace_all` |

## Fábricas novas

- `headed(head, {args…})` — `f[x_, y_]`: identidade da cabeça + argumentos
  posicionais. Antes só existia `of_type(t)` + parts (ignora a cabeça).
- `literal(value)` — expressão concreta, só `expr_equal` (estrutural).
- `named(name, inner)` — `x : pattern`: liga o todo o candidato.
- `except(exception)` / `except(exception, inner)` — `Except[c]` / `Except[c, patt]`.
- `sequence(element, min, max, name, longest)`, `sequence_one_or_more` (`__`),
  `sequence_zero_or_more` (`___`), `repeated` (`..`/`...`/`Repeated[p, {min, max}]`).
  `match_arguments` virou busca recursiva com backtracking: a primeira contagem
  que permite casar o RESTO vence (o `SequenceAny` legado preserva o comportamento
  guloso de antes).

## Contrastes honestos (não réplica)

- **Binding de sequência é um nó `List`** dos consumidos (inclusive `List{}` no
  caso vazio), não `Sequence[...]`. Templates Wolfram fazem *splice* de
  `Sequence` no lado direito; aqui o lado direito é função sobre ligações e
  recebe o List inteiro. O teste de `x__` em `f[a,b,c]` liga `List{a,b,c}`.
- **`Verbatim` não tem análogo**: padrões aqui são valores tipados, não
  expressões que possam conter blanks. `literal()` cobre o uso "expressão
  concreta"; medir `f[x_] -> x^2` em `{f[x_]}` não se aplica.
- **Flat/Orderless não implementado**: `Plus`/`Times` não são achatados nem
  reordenados no casamento (o motor é estrutural puro). `g[x_ + y_]` em
  `g[a+b+c]` e `a + b + c /. a + c -> p` do tutorial ficam fora.
- **`Cases`/`Count`/`Position`/`DeleteCases`/`ReplaceList`** não viraram
  funções novas: o análogo existente é `select_subexpressions` (pré-order,
  inclui a raiz) + `replace_all`; `ReplaceList` (enumeração de TODOS os
  matches) não tem equivalente — `match_with_bindings` devolve o primeiro.
- **REPL exposto** (`[PATTERNS-REPL]`, `ui/adapter/adapter_patterns.cpp`):
  `matchq`/`match`/`cases`/`replace` com argv de padrão em texto cru — a
  gramática C99 não tem blanks nem cabeças arbitrárias, então o padrão é
  lido por um parser dedicado do adaptador (comandos-único, como `dsolve`;
  sem forma-expressão aninhável). Corpus 416–420 com GT medido. `Repeated(p, n)`
  no REPL é exato (WL: até n); `x : p` dentro de alternativa com nomes
  diferentes por ramo não emula o preenchimento `Sequence[]` do WL.
- `x : pattern` dentro de `alternative` com nomes diferentes por ramo (o WL
  preenche o não casado com `Sequence[]`) não é emulado: o ramo que casa
  define os bindings.

## Testes de mutação (medido 2026-12)

Duas frentes, ambas reproduzíveis:

- **Diferencial REPL × Mathematica** — `tools/pattern_mutation.py`: gera
  pares (sujeito, padrão) de uma gramática pequena, aplica UMA mutação
  estrutural por caso (swap/rename/literal/tipo/min-max/Longest-Except/
  cabeça...) e compara `matchq` com `MatchQ` (wolframscript 12.3, lote único).
  Divergências permitidas são só as documentadas: Flat/Orderless (raiz
  Add/Mul), `_Rational` incluindo inteiros (WL separa `Integer`), e avaliação
  prévia do WL (`0^2`, `{1,2}^2`). Medido: seeds 1337/42/7/2026/99,
  120 casos cada — **115–117 AGREE, 3–5 DIVERGE-EXPECTED, 0 inesperados**.
- **Mutantes clássicos** — `tools/mutation_patterns.py`: 11 mutantes
  semânticos em `src/engine/patterns.cpp` (rebind, Except, Named, min/max
  de sequência, Longest, cabeça, literal, predicados...), mortos pela
  suíte `math_algebra_engine_patterns`. Medido: **11/11 mortos**.
  (P11 expôs que `Satisfying` não tinha pin — `test_satisfying_and_conditional`
  adicionado antes da campanha.)

## Fora do subconjunto (tutorial inteiro)

Seções não replicadas: `OptionsPattern`/`OptionValue`, `PatternSequence`
explícito (coberto de fato pelas sequências acima), definições com `:=`,
`FreeQ`/`MemberQ` como predicados (usar `conditional`/`satisfying` com
`NamedPredicate` próprio), e o exemplo `integrate` (usa `x_^n_.` com default
— `optional(inner, fallback)` já existe).

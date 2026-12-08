# TODO — Números complexos (mapeamento do que muda)

Análise 2026-12: o que precisa mudar para o `algebra` suportar complexos.
Dois níveis posibles, em camadas — recomendação: **A primeiro, B depois**.

- **Nível A — `NumValue` complexo**: a *avaliação* pode produzir um valor
  complexo (`N(sqrt(-4))` → `2i`). A árvore continua real; o complexo mora
  só no tipo de folha. Barato, toca um tipo.
- **Nível B — árvore complexo**: constantes `I`, funções `conj/re/im/abs`
  como `Apply`, regras de simplificação (`I*I → -1`, `conj(a+b) → conj(a)+conj(b)`).
  Toca parser, simplify, printing, equality. Só depois de A estar sólido.

## 0. Status (2026-12): Nível A implementado — decisões tomadas

- **Partes como `NumValue` escalar** (Int/Rational/Real), storage flat (`Part`:
  Rational exato OU double Real por parte) — uma classe não pode conter membro
  do próprio tipo. Nada de `std::complex`: o Complex do algebra é (Re, Im) com
  kinds próprios. Exatidão preservada: `z1/z2 = -5/17 + 14/17 i` sem float.
- `==` component-wise e kind-agnostic; ordenação é `false` definido em todos
  os operadores; poison propaga (parte complexa ou veneno → valor veneno).
- `N(sqrt(-x))` → complexo puro; `evaluate()` mantém contrato exact-only.
- Level B recusado honestamente: transcendental/sqrt/sign/floor/ceil de
  complexo. `abs` → módulo (Real).
- `ExprCons`: hash consistente com `==` (2 == 2+0i intera junto; CX-12).
- Print: `"3 + 2i"`, `"3/4 + 1/2i"` — sem round-trip (parser sem literal).
- Testes: seções CX (14 checagens) e CB (6 checagens, nível B parcial:
  constante `i` reservada e exata, `conj/re/im`, raiz principal exata
  quando |z| e (|z|±Re)/2 são quadrados perfeitos — `sqrt(3+4i)=2+i` —
  e aproximação Real honesta senão).
- Nível B (2º incremento): simplificação estrutural de potências de `i`
  (`i*i → -1`, `i^3 → -i`, `2*i*i → -2`, `x*i^2 → -x`, `i^-2 → -1` —
  período 4 com expoentes negativos; o combine que cria `i^2` é
  re-despachado apenas quando carrega uma potência de `i`, então nenhum
  outro resultado de combine muda de comportamento). `conj/re/im` dobram
  sobre constantes já dobradas. Testes CB-07..09.
- Nível B restante: transcendentais de complexo, `sign/floor/ceil`,
  factorização sobre ℂ (`x^2+1 → (x-i)(x+i)`), distribuição de `conj`
  sobre somas/produtos simbólicos.
- Custos registrados: `NumValue` cresceu (~48 → ~112 B) pelas duas `Part`;
  otimização futura (union/variant) só com profiling do alvo.

## 1. `numeric/num_value.hpp` — o núcleo da mudança

| O quê | Decisão proposta |
|---|---|
| `Kind` novo | `ComplexValue` com componentes `re`/`im` como **`NumValue`** (não doubles): preserva a exatidão — `1/2 + 3/4·i` fica exato, `N` só degrada para Real quando forçado |
| Construtores | `NumValue(re, im)`; literais complexos só via avaliação (parser não ganha literal `i` no nível A) |
| Aritmética | `+ -` por componente; `*` = `(ac−bd) + (ad+bc)i`; `/` via conjugado. **Guardas de overflow por componente** (o padrão `check_add/check_mul` com `__int128` + fallback), veneno propaga se qualquer componente for `bad` |
| Comparação | `==` component-wise (já existe o ponto de extensão). **`<` é indefinido**: complexos não são ordenados — hoje `operator<` existe e é usado (paridade, ordenação de roots). Cada call site precisa recusar/gatear complexo explicitamente. Auditar: `grep -rn "operator<\| < NV\|a < b" src` |
| `as_int/to_real/to_rational` | `nullopt`/recusa em complexo (não são integrais, não são reais, não são racionais) — o contrato "exact only" do `to_rational` já lanca para Real; complexo lança/recusa igual |
| `ok()` | veneno se qualquer componente for veneno |

## 2. Avaliação (`expr_eval`)

- `N(sqrt(-4))` → `2i` (no modo numérico; `sqrt` negativo deixa de ser veneno
  e vira complexo — **mudança de comportamento do N**, não do `evaluate`)
- Constante `i`: no nível A, `i` só existe como resultado de avaliação
  (`sqrt(-1)`); no nível B, vira `Variable("i")` com regra `i² = −1`

## 3. Printing (`to_string`, `Expr::print`)

- Formato: `(a, b)` ou `a + b·i` — decidir com o round-trip do **DEF-04** na
  mão: `parse(print(e))` deve devolver o mesmo valor. Se o parser não ganha
  literal complexo (nível A), o print de folha complexa não round-tripa —
  documentação honesta ou parênteses reservados. **Isso quebra um gate
  existente; é a mudança mais sutil da lista.**

## 4. `ExprCons` (hash-consing)

- `num_hash` precisa cobrir o kind complexo **consistente com `==`**
  (component-wise; o invariante dourado CONS-11 varre pares — estender a
  amostra com complexos). Sem isso, árvores "iguais" hashizam diferente e o
  interning vira lento (nunca erra: a verificação é `structurally_equal`).

## 5. Equality / domain / tiers exatos

- Folha complexa **porta os tiers exatos** (poly/rational/elementary), igual
  folha Real hoje: `to_exact`/`coerce` recusa, `UnknownReason` explícito.
- `==` component-wise já decide `Equal` estrutural; witnesses numéricos
  precisamamostrar em ℂ ou pular.

## 6. Call sites de ordenação (o risco real)

`operator<` em `NumValue` é usado em: paridade de expoente, ordenação de
roots (`solve`), comparadores de sort. Complexo não é ordenável — cada um
desses sítios precisa de um guarda explícito ("recusa honesta"), não de um
`<` silencioso. Este é o item que mais defeito pode introduzir se for
tratado como detalhe.

## 7. Testes (seção CX)

- Aritmética exata: `(1/2 + 3/4 i) + (1/4 − 1/4 i)` = `3/4 + 1/2 i` (Rational!)
- `(a+bi)(a−bi)` = `a²+b²` exato
- `N(sqrt(-4))` = `2i`; `N(sqrt(-1))` = `i`
- Overflow: `(2^62)² ` em componente → veneno, nunca wrap
- `<` com complexo: recusa em todos os sítios que hoje ordenam
- CONS-11 estendida com complexos (invariante dourado)
- DEF-04: decisão de printing documentada e pinada

## 8. Docs

- `API.md` § NumValue (kind novo, comparação parcial), README tabela de
  design, `ARCHITECTURE.md` (promotion `Int < Rational < Real < Complex?`)

## Ordem de implementação sugerida

1. `NumValue` complexo + aritmética + guardas (com testes CX de aritmética)
2. Guards nos call sites de ordenação (grep + testes de recusa)
3. `N`/`evaluate`: sqrt negativo → complexo no modo numérico
4. `ExprCons` + extensão do CONS-11
5. Gates nos tiers exatos (`to_exact` recusa)
6. Printing + decisão DEF-04
7. (Nível B, depois) `I`, `conj/re/im/abs`, regras de simplify
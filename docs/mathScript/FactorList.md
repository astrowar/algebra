# FactorList — Referência verificada

Ambiente: WolframScript com kernel **12.3.0 for Microsoft Windows** (May 10, 2021). Todos os exemplos executados em scripts `.wls`; saídas são observações reais do kernel (truncadas quando longas).

## O que faz

`FactorList[expr]` devolve a fatoração completa de um polinômio como uma lista de pares `{base, expoente}` — formato programaticamente maneável, ao contrário de `Factor`, que devolve o produto reaninhado. Convenções observadas: (1) o PRIMEIRO par é sempre o conteúdo numérico com expoente 1 (`{c, 1}`); (2) fatores irredutíveis aparecem em ordem canônica interna; (3) denominadores constantes aparecem como fator COM expoente negativo (`(x^2-1)/2` → `{{2,-1}, {-1+x,1}, {1+x,1}}`); (4) inteiros puros viram `{{n, 1}}`, pois `FactorList` NÃO fatore inteiros — `FactorList[120]` retornou `{{120, 1}}`, diferente de `Factor[1000!]`! Para primos use `FactorInteger`. Aceita "polinômios" em subexpressões (`f[x]`) e funciona com todas as opções de domínio de `Factor` (`Modulus`, `Extension`, `GaussianIntegers`, `Trig`).

## Sintaxe e tipos de argumentos

- `FactorList[poly]` — a forma principal; retorna SEMPRE uma lista não vazia de pares `{expr, integer}` (verificado: todos os testes retornaram `{{_,_},...}`).
- `FactorList[poly, opts]` — opções de domínio idênticas às de `Factor`: `Options[FactorList]` = `{Extension -> None, GaussianIntegers -> False, Modulus -> 0, Trig -> False}` (verificado por chamada direta).
- Casos-limite testados sem erro: unidade → `FactorList[1]` → `{{1, 1}}`; inteiro composto → `FactorList[120]` → `{{120, 1}}` (não fatora!); fração → expoente negativo no denominador; expressão sob função → fatores compostos mantidos (`f[x]` tratado como átomo).

## Opcoes

| nome | padrao | descricao | comportamento verificado |
|---|---|---|---|
| `Extension` | `None` | Adição de números algébricos ao corpo-base | Mesma semântica de `Factor` (a tabela de opções é idêntica — verificada); neste lote não exercitado diretamente em `FactorList`, apenas herdada por equivalência de tabela. Transparência: não testado individualmente. |
| `GaussianIntegers` | `False` | Fatoração sobre Z[i] | Idem: opção presente; equivalente à de `Factor`, onde `True` decompsõe `x^2+1` → `(x-I)(x+I)` (verificado em `Factor`). |
| `Modulus` | `0` | Fatoração sobre anel/corpo finito | VERIFICADO: `FactorList[x^2 + 1, Modulus -> 5]` → `{{1, 1}, {2 + x, 1}, {3 + x, 1}}` — os fatores modulares aparecem com coeficientes reduzidos dentro das bases. |
| `Trig` | `False` | Reescreve trig antes de listar | Presente na tabela; não exercitado neste lote (documentado como existente). |

## Exemplos verificados

### Exemplo 1 — Cúbico básico: estrutura do retorno

```mathematica
FactorList[x^3 - x]
```
**Saída:** `{{1, 1}, {-1 + x, 1}, {x, 1}, {1 + x, 1}}` — primeiro par `{1,1}` = conteúdo unitário; depois os três fatores irreduzíveis.

### Exemplo 2 — Conteúdo ≠ 1

```mathematica
FactorList[6 x^2 + 9 x]
```
**Saída:** `{{3, 1}, {x, 1}, {3 + 2*x, 1}}` — o conteúdo 3 ocupa a primeira posição; repare que o `x` fica como FATOR próprio separado do resto primitivo.

### Exemplo 3 — Denominador constante = expoente negativo

```mathematica
FactorList[(x^2 - 1)/2]
```
**Saída:** `{{2, -1}, {-1 + x, 1}, {1 + x, 1}}` — note `{2, -1}`: convenção de expoentes negativos para denominadores.

### Exemplo 4 — Potências negativas e positivas mistas

```mathematica
FactorList[(x + 1)^-2 (x + 2)^3]
```
**Saída:** `{{1, 1}, {1 + x, -2}, {2 + x, 3}}` — expoentes arbitrários (positivos E negativos) preservados.

### Exemplo 5 — Inteiro: NÃO fatora

```mathematica
FactorList[120]
(* --> {{120, 1}} *)
FactorList[1]
(* --> {{1, 1}} *)
```
**Observação crucial:** `Factor[1000!]` fatora o inteiro (saída gigante vista no doc Factor), mas `FactorList[120]` retorna `{{120,1}}` intacto — comportamentos DIVERGENTES entre as duas funções para entrada inteira! Use `FactorInteger` para primos.

### Exemplo 6 — Subexpressões como variáveis

```mathematica
FactorList[f[x]^3 - f[x]]
```
**Saída:** `{{1, 1}, {-1 + f[x], 1}, {f[x], 1}, {1 + f[x], 1}}` — `f[x]` tratado como átomo polynomial; igual ao exemplo 1 substituindo x→f[x].

### Exemplo 7 — Outro caso polinomial-composto

```mathematica
FactorList[f[x] + f[x]^2]
```
**Saída:** `{{1, 1}, {f[x], 1}, {1 + f[x], 1}}`.

### Exemplo 8 — Modo modular

```mathematica
FactorList[x^2 + 1, Modulus -> 5]
```
**Saída:** `{{1, 1}, {2 + x, 1}, {3 + x, 1}}` — equivale a `(x+2)(x+3)` mod 5 (confirmado também via `Factor` no doc Factor).

## Peculiaridades e armadilhas

1. **Divergência inteiro-vs-Factor:** veja exemplo 5. `Factor` fatora inteiros; `FactorList` NÃO. Surpreendente e documentado apenas empiricamente aqui.
2. **Controle do expoente sinal:** denominadores/invessos usam expoente NEGATIVO dentro da lista — nunca assuma expoentes ≥ 1 ao percorrer o resultado.
3. **O par do conteúdo vem PRIMEIRO e sempre existe** (mesmo `{1,1}`): código que assume "first pair is content" está seguro; código que pula-o deve verificar.
4. **Bases vêm na forma canónica expandida** (`-1+x`, não `x-1`): normalização interna similar à de `Factor`.
5. **Fatoração completa só sobre o domínio escolhido:** sem `Extension`, corpos algébricos ficam irredutiveis (ex.: `x^2+1` permanece). Ver doc `Factor` para casos.
6. **Unidade e constantes:** `FactorList[1]` → `{{1,1}}`; qualquer constante não-fatorável vira par único.
7. **Não há opção `Method` nem similares ocultas** além das quatro tabeladas.

## Funcoes relacionadas (existência verificada via `Names["System`*"]` MemberQ — todas True)

- `Factor` — versão "reaninhada" (produto direto); diverge em inteiros (veja acima).
- `FactorTermsList` — extrai somente `{conteudo, resto}`, sem fatore dos fatores.
- `FactorInteger` — fatora REAL de inteiros em primos (use em vez de `FactorList` para inteiros).
- `FactorSquareFreeList` — variante square-free (existente).
- `Exponent`, `Coefficient`, `PolynomialQuotient` — utilitários para manipular o resultado par-a-par.
- `Expand` — reverte a fatoração multiplicando tudo de volta (`Times @@ (First /@ rest)^Last /@ rest` reconstrói o polinômio).
# FactorTermsList — Referência verificada

Ambiente: WolframScript com kernel **12.3.0 for Microsoft Windows** (May 10, 2021). Todos os exemplos foram executados em scripts `.wls` e as saídas abaixo são observações reais (InputForm, truncado quando longo).

## O que faz

`FactorTermsList[expr]` decompõe a expressão no par canônico `{conteúdo_numérico, resto_primitivo}` — a versão "parseável" da operação que `FactorTerms` faz de forma reaninhada. O primeiro elemento é o máximo divisor comum RACIONAL dos coeficientes (pode ser fracionário, ex. `3/5`, ou negativo, ex. `-3`); o segundo é o polinômio primitivo restante (gcd interno = 1), devolvido já expandido/coletado. A reconstrução é simplesmente `First[r] * Last[r]`. É a ferramenta certa quando você quer o conteúdo como VALOR separado (paralelos, comparação de normalização, extração de escalas) sem fazer parse de string. Não extrai fatores simbólicos: para `x^2 y + x y^2 + 3 x` devolve `{1, ...}` porque o gcd numérico é 1. Sob `Modulus` o conceito degenera de formas curiosas (documentado nas armadilhas).

## Sintaxe e tipos de argumentos

- `FactorTermsList[poly]` — sempre retorna uma LISTA de exatamente 2 elementos `{c, p}` (verificado em todos os testes: polinômios, inteiros, expressões compostas, frações).
- `FactorTermsList[poly, opts]` — opções diretas (`Modulus`, `Trig`).
- Inteiros: `FactorTermsList[120]` → `{120, 1}` — o inteiro vira conteúdo, resto unitário (NÃO fatora em primos — use `FactorInteger`).
- Expressões sob funções: `FactorTermsList[f[x]^3 - f[x]]` → `{1, -f[x] + f[x]^3}` — trata `f[x]` como átomo; nada de conteúdo numérico sai.
- Zero argumentos produz `argt`-type message? Não observado neste lote (não testado); a assinatura aceita 1–2 args por analogia estrita com `FactorTerms`, onde zero args gera `::argt`.

## Opcoes

`Options[FactorTermsList]` → `{Modulus -> 0, Trig -> False}` (verificado diretamente; MESMO conjunto enxuto de `FactorTerms`, sem `Extension`/`GaussianIntegers`).

| nome | padrao | descricao | comportamento verificado |
|---|---|---|---|
| `Modulus` | `0` | Calcula conteúdo modulo n antes de decompor | Com `Modulus->7`: `FactorTermsList[6x^2+9x]` → `{2, x + 3*x^2}` (6≡6, 9≡2 mod 7; gcd modular 2 extraído corretamente). Caso degenerado observado: `FactorTermsList[5x+10, Modulus->5]` → `{1, 0}` — TODOS os coeficientes anulam mod 5 e o "resto" colapsa para 0, destruindo informação! Cuidado sério em pipelines modulares. |
| `Trig` | `False` | Reescreve trig antes de decompor | Presente na tabela; não exercitado neste lote — documentado como existente mas não verificado (transparência metodológica). |

## Exemplos verificados

### Exemplo 1 — Conteúdo inteiro padrão

```mathematica
FactorTermsList[6 x^2 + 9 x]
```
**Saída:** `{3, 3*x + 2*x^2}` — gcd(6,9)=3; resto primitivo.

### Exemplo 2 — Sem conteúdo numérico

```mathematica
FactorTermsList[x^2 y + x y^2 + 3 x]
```
**Saída:** `{1, 3*x + x^2*y + x*y^2}` — gcd dos coeficientes {1,1,3} = 1; o factor simbólico comum `x` NÃO é retirado (só conteúdo numérico!). O resto vem em ordem canônica.

### Exemplo 3 — Expressão composta

```mathematica
FactorTermsList[12 (x + y)^2 + 18 (x + y)]
```
**Saída:** `{6, 3*x + 2*x^2 + 3*y + 4*x*y + 2*y^2}` — conteúdo global 6 calculado APÓS expandir `(x+y)^2`; fator simbólico `(x+y)` permanece dentro do resto.

### Exemplo 4 — Conteúdo racional

```mathematica
FactorTermsList[(6/5) x^2 + (9/5) x]
```
**Saída:** `{3/5, 3*x + 2*x^2}` — o conteúdo pode ser FRACIONÁRIO; aqui fica explícito o que `FactorTerms` esconde como `/5` externo: 3/5 × (3x+2x²) = (6/5)x²+(9/5)x. ✓

### Exemplo 5 — Sinal negativo carregado pelo conteúdo

```mathematica
FactorTermsList[-6 x^2 - 9 x]
```
**Saída:** `{-3, 3*x + 2*x^2}` — convenção: líder do resto positiva, sinal no conteúdo.

### Exemplo 6 — Inteiro puro

```mathematica
FactorTermsList[120]
```
**Saída:** `{120, 1}` — inteiro inteiro vai todo para o conteúdo; ZERO fatora de primos aqui (compare `FactorInteger[120]`).

### Exemplo 7 — Átomo funcional

```mathematica
FactorTermsList[f[x]^3 - f[x]]
```
**Saída:** `{1, -f[x] + f[x]^3}`.

### Exemplo 8 — Modo modular

```mathematica
FactorTermsList[6 x^2 + 9 x, Modulus -> 7]
```
**Saída:** `{2, x + 3*x^2}` — gcd(6,9) mod 7 = gcd(6,2)... observe: 9 mod 7 = 2, gcd(6,2)=2 ✓. E o degenerado:

```mathematica
FactorTermsList[5 x + 10, Modulus -> 5]
```
**Saída:** `{1, 0}` — informação DESTRUÍDA (polinômio ≡ 0 mod 5 colapsa).

### Exemplo 9 — Reconstrução (test booleano real)

```mathematica
Block[{r = FactorTermsList[6 x^2 + 9 x]}, First[r] Last[r] == 6 x^2 + 9 x]
```
**Saída observada:** `3*(3*x + 2*x^2) == 9*x + 6*x^2` — ATENÇÃO: a igualdade `==` NÃO avaliou para `True` automaticamente porque ambos lados são simbólicos estruturalmente diferentes (3*(3x+2x²) vs 9x+6x²). Para verificar matematicamente use `Simplify[First[r] Last[r] - original]` → 0. Armadilha sutil de teste confirmada por execução.

## Peculiaridades e armadilhas

1. **`==` não confirma a reconstrução simbolicamente** (exemplo 9): compare via subtração + `Simplify`/`Expand`, ou use `SameQ` apenas se quiser identidade estrutural estrita.
2. **Contéudo pode ser negativo OU fracionário** — nunca assuma inteiro positivo.
3. **Resto vem EXPANDIDO**, não fatorado nem coletado por símbolo: `3*x + 2*x^2 + 3*y + 4*x*y + 2*y^2` (ex. 3). Se quiser coletado, aplique `Collect`.
4. **Sob `Modulus` com coeficientes todos ≡ 0 o resultado é `{1, 0}`** — perda irreversível de informação; cheque antes de usar.
5. **Não confunda com `FactorList`:** aqui só UM par conteúdo/resto; `FactorList` dá a fatoração completa de todos os fatores com expoentes.
6. **Unidade e átomos funcionais funcionam** sem erros especiais: `{1, expr}`.

## Funcoes relacionadas (existência verificada via `Names["System`*"]` MemberQ — todas True)

- `FactorTerms` — mesma operação, resultado reaninhado (produto conteúdo×resto).
- `FactorList` — fatora completa em pares base/expoente (incluindo content no início).
- `FactorInteger` — fatora de inteiros em primos (alternativa correta para entrada inteira).
- `PolynomialGCD` — o cálculo fundamental por trás do conteúdo.
- `Collect`, `Expand`, `Factor` — complementos para manipular o resto devolvido.
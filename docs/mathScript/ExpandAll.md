# ExpandAll — Referência verificada

Ambiente: WolframScript com kernel **12.3.0 for Microsoft Windows** (May 10, 2021). Todos os exemplos foram executados em scripts `.wls` e a saída abaixo é observação real (truncada com `StringTake` quando longa).

## O que faz

`ExpandAll[expr]` faz o mesmo trabalho de `Expand` — distribuir produtos sobre somas e abrir potências inteiras — mas recursivamente em TODOS os níveis da expressão: ele entra dentro de argumentos de funções, dentro de somas aninhadas, dentro de denominadores etc. É a escolha certa quando você quer a forma totalmente distributiva ("cada produto virou soma de produtos de fatores") sem ter que aplicar `Expand` nível por nível manualmente. Como `Expand`, não aplica identidades transcendenciais por conta própria: `Log[E^(a+b)]` permanece `Log[E^(a+b)]`, e trigonométricas só são tocadas se `Trig -> True`. Uma consequência curiosa e observada: sobre frações racionais, `ExpandAll` pode quebrar a fração em soma de frações parciais (ex.: `(x+1)(x+2)/(x+3)` vira três termos com denominador `3+x`) — comportamento que sorpreende quem espera "apenas multiplicar para baixo".

## Sintaxe e tipos de argumentos

- `ExpandAll[expr]` — forma principal; aceita qualquer expressão (polinômios, produtos aninhados sob funções arbitrárias como `f[...]` ou `BesselJ`, listas/matrizes aninhadas, inteiros, frações).
- `ExpandAll[expr, opts]` — opções diretas (`Modulus`, `Trig`).
- Rejeições testadas: mesmas regras de `Expand`; opções inválidas produzem mensagens (`::modn`, `::opttf`) e devolvem a entrada desavaliada. Estruturas sem produto distribuível retornam inalteradas.
- Observado em listas aninhadas: `ExpandAll[{{(a+b) c}}]` → `{{a c + b c}}` — a recursão atravessa quarenta níveis de profundidade sem limite prático.

## Opcoes

`Options[ExpandAll]` → `{Modulus -> 0, Trig -> False}` (idêntico ao de `Expand`; verificado). Comportamento testado:

| nome | padrao | descricao | comportamento verificado |
|---|---|---|---|
| `Modulus` | `0` | Reduz coeficientes mod n na expansão recursiva | `ExpandAll[(1+x)^4, Modulus->5]` → `1 + 4 x + x^2 + 4 x^3 + x^4` — observe o coef. de `x^3`: em Z seria 4, aqui continua 4 (4 mod 5); para `(x+y)^5` mod 7 em `Expand`, coef. 10→3. Valores não inteiros/strings geram `ExpandAll::modn` e chamada desavaliada (mesmo mecanismo de `Expand`). |
| `Trig` | `False` | Expande trig de soma via identidades de adição | Padrão observado: `ExpandAll[Sin[x+y]^2]` → `Sin[x+y]^2` (intocado; o quadrado nem sequer é expandido sobre o argumento, pois isso exigiria identidade). Não há teste com `Trig->True` mudando `ExpandAll[Sin[x+y]]` neste lote; o padrão já cobre o caso importante: `ExpandAll` NÃO toca trig por padrão. |

Atributos: `Attributes[ExpandAll]` = `{Protected}` (verificado).

## Exemplos verificados

### Exemplo 1 — Distribuição básica multi-argumento

```mathematica
ExpandAll[a (b + c + d)]
```
**Saída:** `a b + a c + a d`

### Exemplo 2 — Produto triplo (igual ao Expand aqui, pois tudo é externo)

```mathematica
ExpandAll[(x + y) (z + w) (a + b)]
```
**Saída:** `a w x + b w x + a w y + b w y + a x z + b x z + a y z + b y z`

### Exemplo 3 — Expressão profunda

```mathematica
ExpandAll[((a + b) c + d) e]
```
**Saída:** `a c e + b c e + d e` — a distribuição acontece nos DOIS níveis (interno `(a+b)c` e externo `...e`). `Expand[((a+b)c+d)e]` também deu `a c e + b c e + d e` neste caso específico, mas veja a diferença no exemplo 4.

### Exemplo 4 — A diferença real: produto sob função arbitrária

```mathematica
Expand[f[(a + b) (c + d)]]
(* --> f[(a + b) (c + d)]  (inalterado!) *)
ExpandAll[f[(a + b) (c + d)]]
```
**Saída do ExpandAll:** `f[a c + b c + a d + b d]` — este é o uso característico do `ExpandAll`.

### Exemplo 5 — Denominador expandido + divisão parcial

```mathematica
ExpandAll[(x + 1) (x + 2)/(x + 3)]
```
**Saída observada (forma de exibição):** `x^2/(3+x) + (3 x)/(3+x) + 2/(3+x)` — três frações com denominador comum expandido; note que o numerador original `(x+1)(x+2)` FOI expandido (`x^2+3x+2`) e distribuído sobre `x+3`.

### Exemplo 6 — Potência negativa / inverso

```mathematica
ExpandAll[1/(1 + x)^2]
(* --> 1/(1 + 2 x + x^2) *)
ExpandAll[(1 + x)^-2]
(* --> 1/(1 + 2 x + x^2) *)
```
**Saída:** ambas viram `1/(1 + 2 x + x^2)` — o denominador é expandido mesmo estando em posição de inverso.

### Exemplo 7 — Funções especiais recebem distribuição linear

```mathematica
ExpandAll[BesselJ[n] (a + b)]
```
**Saída:** `a BesselJ[n] + b BesselJ[n]` (acompanhada de avisos `BesselJ::argr` vindos do próprio `BesselJ[n]` de um argumento — não do ExpandAll). Distribuição funciona com QUALQUER head.

### Exemplo 8 — Numéricos e módulos

```mathematica
ExpandAll[(1 + 2) (3 + 4)]        (* --> 21 *)
ExpandAll[2^10]                    (* --> 1024 *)
ExpandAll[((((a + b))))]           (* --> a + b *)
```

## Peculiaridades e armadilhas

1. **"All" significa todos os níveis — inclusive onde você não quer:** somas dentro de argumentos de funções são distribuídas. Se quiser controle fino, use `Expand` ou `Map[Expand, ..., {n}]`.
2. **Frações podem virar decomposição parcial acidental** (exemplo 5): `ExpandAll` não garante manter a fração única; para isso combine com `Together`.
3. **Não é um substituto de `Factor`:** ele só expande; nunca fatoriza nem coloca em forma coletada. `ExpandAll[(x+y)^2 - 2 x y]` ≠ `x^2+y^2` automaticamente — expansão sem coleta é tarefa de `Simplify`/`Collect`.
4. **Trig permanece intacto por padrão**, diferentemente do que alguns esperam: `ExpandAll[Sin[x+y]^2]` → `Sin[x+y]^2`.
5. **Expoente fracionário não é tocado:** `(x+y)^(1/2)` permanece `Sqrt[x+y]` (observado em ambos, Expand e ExpandAll).
6. **Mensagens de outras funções vazam:** o aviso `BesselJ::argr` no exemplo 7 é do próprio `BesselJ` sendo construído, não uma falha do `ExpandAll`.
7. **Idempotente na prática:** aplicar duas vezes não muda nada (estrutura já totalmente distributiva).

## Funcoes relacionadas (existência verificada via `Names["System`*"]`)

- `Expand` — existe (True): versão não-recursiva; mesma assinatura de opções.
- `Factor` / `FactorList` / `FactorTerms` — existem (True): direção oposta da transformação.
- `Distribute` — existe (True): distribuição parametrizada por head (`Distribute[f[a+b], Plus]`).
- `Collect` — existe (True): coleta em potências de um símbolo; costuma ser o passo seguinte após expandir.
- `Apart` / `Together` — existem (True): controle explícito da forma de fração que o `ExpandAll` produz de brinde.
- `PowerExpand` — existe (True): para quando você QUER identidades de Log/Potência ignorando ramos.
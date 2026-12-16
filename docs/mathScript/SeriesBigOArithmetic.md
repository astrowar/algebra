# SeriesBigOArithmetic — algebra de `O[x]^n` e campos internos de `SeriesData`

Ambiente verificado: **WolframScript kernel 12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Saídas reais de scripts `.wls` executados com `-file`; todos os campos foram inspecionados com `InputForm`.
Existência confirmada por `MemberQ[Names["System`*"], "O"]` → `True` (e `"SeriesData"`, `"Series"`).

---

## O que faz

`O[x]^n` **não é** um símbolo inerte: é açúcar sintático para truncamento e tem `Head -> SeriesData`.
Toda aritmética de séries no Mathematica é aritmética de `SeriesData`, e o termo `O[x]^n` é a parte
"descartada" codificada como um `SeriesData` sem coeficientes (`coeffs = {}`) cuja ordem mínima é `n`.

Estrutura real observada:

```mathematica
InputForm[List @@ Series[Sin[x], {x, 0, 5}]]
```

**Saída:** `{x, 0, {1, 0, -1/6, 0, 1/120}, 1, 6, 1}`

Ou seja, seis campos:

| Campo | Significado | Valor no exemplo |
|---|---|---|
| 1 | variável | `x` |
| 2 | ponto de expansão | `0` |
| 3 | lista de coeficientes `c[[i]]` ↔ potência `min + (i-1)*span` | `{1, 0, -1/6, 0, 1/120}` |
| 4 | `nmin` (menor expoente) | `1` |
| 5 | `nmax` (expoente máximo **+1**, exclusivo) | `6` |
| 6 | `span` (passo entre expoentes) | `1` |

Consequências imediatas e verificadas:

- `nmax` é **exclusivo**: `Series[Exp[x],{x,0,5}]` tem `nmax = 6` e 6 coeficientes.
- `sin x` tem `nmin = 1` (começa em `x`), `exp x` tem `nmin = 0`.
- `O[x]^3` → `SeriesData[x, 0, {}, 3, 3, 1]`: coeficiente vazio, `nmin = nmax = 3`.
- `O[x]^2 · O[x]^3` → `SeriesData[x, 0, {}, 5, 5, 1]`: ordens **se somam**.
- `O[x]^2 + O[x]^3` → `SeriesData[x, 0, {}, 2, 2, 1]`: fica a **menor** ordem (o maior é absorvido).
- `O[x]^3 - O[x]^3` → `SeriesData[x, 0, {}, 3, 3, 1]`: **não** cancela a zero (é um objeto de truncamento, não um número).
- `O[y]^3` → `SeriesData[y, 0, {}, 3, 3, 1]`: variável preservada; somar `O[x]^n` com `O[y]^m` mistura variáveis.

---

## Sintaxe e tipos

```mathematica
Series[f, {x, x0, n}]                 (* -> SeriesData *)
Normal[sd]                           (* revela o polinômio (descarta O) *)
sd1 + sd2 ; sd1 sd2 ; sd1/sd2 ; sd1^k(* aritmética fechada em SeriesData *)
SeriesCoefficient[sd, {x, x0, k}]     (* lê campo 3 diretamente *)
List @@ sd                           (* inspeção dos 6 campos *)
SeriesDataQ[sd]                      (* predicado *)
O[x]^n                              (* truncamento puro *)
HoldForm[O[x]^3]                    (* versão inerte: Head -> HoldForm, aritmética DESLIGADA *)
```

Tipos observados:

- `Series[expr,{x,x0,n}]` → `SeriesData` (ou expressão inerte se `expr` não é expansível, ex. `Abs[x]`).
- `Normal[SeriesData]` → polinômio/racional elementar.
- `HoldForm[O[x]^3]` → `HoldForm` (verificado); dentro de `HoldForm` não há soma de ordens.
- `N[SeriesData, d]` não é necessário: coeficientes já são exatos (racionais).

---

## Opcoes

`O[x]^n` **não tem opções próprias** — todo o controle vem de `Series`. Saída literal do kernel:

```
Options[Series] -> {Analytic -> True, Assumptions :> $Assumptions, SeriesTermGoal -> Automatic}
```

### Analytic (padrão `True`)
Controla se funções não analíticas podem ser expandidas. Verificado nas três variantes:

```mathematica
Series[Abs[x], {x, 0, 3}]                      (* -> Abs[x] *)
Series[Abs[x], {x, 0, 3}, Analytic -> False]   (* -> Abs[x] *)
Series[Abs[x], {x, 0, 3}, Analytic -> True]    (* -> Abs[x] *)
```

Todas devolvem `Abs[x]` inalterado e **sem mensagem**: `|x|` não é expansível em Maclaurin e o kernel apenas
desiste silenciosamente. Teste de detecção: `MatchQ[res, _SeriesData]` → `False`.

### Assumptions (padrão `$Assumptions`)
Repasse hipóteses para escolher ramos/condições na expansão (útil sobretudo em ponto infinito — ver
`SeriesAtInfinity.md`). Não observado alterar resultados nos casos elementares deste doc.

### SeriesTermGoal (padrão `Automatic`)
**Ignorado em 12.3** para controlar a quantidade de termos (Exemplo 9 dos exemplos abaixo): pedir 3 termos em
ordem 8 devolve 9 coeficientes. Controle a ordem apenas pelo terceiro argumento de `Series`.

### Aridade e valores inválidos de `O` (mensagens literais)

| Chamada | Mensagem | Retorno |
|---|---|---|
| `O[x, y, z, w]` | `O::argt: O called with 4 arguments; 1 or 2 arguments are expected.` | inexato |
| `O[]` | `O::argt: O called with 0 arguments; 1 or 2 arguments are expected.` (+ `General::stop: Further output of O::argt will be suppressed…`) | inexato |
| `O[x, 3]` | *(sem mensagem)* | `SeriesData` — forma de 2 args aceita |
| `O[x]^Rational[1,2]` | *(sem mensagem)* | `SeriesData[x, 0, {}, 1, 1, 2]` — passo `span = 2` ⇒ expoente ½ |
| `O[x]^0` | *(sem mensagem)* | `1` — colapsa para o neutro multiplicativo |
| `O[x]^n` (expoente simbólico) | *(sem mensagem)* | `x^n*SeriesData[x, 0, {}, 0, 0, 1]` — **não** simplifica |

Regra prática derivada dos testes: `O[x]^k` só se comporta como truncamento quando `k` é **inteiro ≥ 1**;
expoente simbólico produz um produto residual `x^n·SeriesData[...]` que polui contas.

Outra opção que aparece por perto e **não existe** aqui: `GenerateConditions` não está em `Options[Series]`,
mas é aceita silenciosamente (ver `GenerateConditions.md`, Exemplo 9).

---

## Exemplos verificados

### Exemplo 1 — soma de duas séries (campo a campo)

```mathematica
s1 = Series[Sin[x], {x, 0, 5}]; s2 = Series[Exp[x], {x, 0, 5}];
InputForm[s1 + s2]
```

**Saída:** `SeriesData[x, 0, {1, 2, 1/2, 0, 1/24, 1/60}, 0, 6, 1]`

Note a mudança de `nmin` de `1` para `0` (herdado de `exp`) e a convolução `1+1=2` em `x`,
conferindo campo a campo: `x⁰`: `0 + 1 = 1`; `x¹`: `1 + 1 = 2`; `x²`: `0 + 1/2 = 1/2`; `x³`: `-1/6 + 1/6 = 0`; `x⁴`: `0 + 1/24`;
`x⁵`: `1/120 + 1/120 = 1/60` ✔. Em OutputForm imprime `1 + 2x + x²/2 + x⁴/24 + x⁵/60` (termo cúbico ausente).

### Exemplo 2 — produto de duas séries (multiplicação de Cauchy + corte)

```mathematica
InputForm[s1 s2]
```

**Saída:** `SeriesData[x, 0, {1, 1, 1/3, 0, -1/30}, 1, 6, 1]`

Aqui `nmin = 1` prevalece (pois `sin x` começa em `x`), e `nmax` continua `6`: o corte é pela **menor**
estrutura pedida, nunca cresce além do maior operando.

### Exemplo 3 — produtos de ordens: regra das ordens mínimas/somadas

```mathematica
InputForm[O[x]^2 O[x]^3]      -> SeriesData[x, 0, {}, 5, 5, 1]   (* 2+3 = 5 *)
InputForm[(O[x]^3)^2]         -> SeriesData[x, 0, {}, 6, 6, 1]   (* dobra *)
InputForm[5 O[x]^3]           -> SeriesData[x, 0, {}, 3, 3, 1]   (* constante escala, ordem preservada *)
InputForm[O[x]^2 + O[x]^4]    -> SeriesData[x, 0, {}, 2, 2, 1]   (* fica a menor *)
InputForm[O[x]^3 + O[x]^5 + O[x]^2] -> SeriesData[x, 0, {}, 2, 2, 1]
```

Estas cinco linhas são a álgebra completa de `O`: **produto soma as ordens, soma escolhe a mínima,
escalar preserva**. É exatamente a razão pela qual `O[x]^2 · O[x]^3` devolve ordem 5 e nunca colapsa para zero.

### Exemplo 4 — série em ponto não-nulo: `O` continua sendo sobre `(x - x0)`

```mathematica
InputForm[Normal[Series[Exp[x], {x, 1, 3}]]]
```

**Saída:** `E + E*(-1 + x) + (E*(-1 + x)^2)/2 + (E*(-1 + x)^3)/6`

O `O` correspondente é implicitamente `O[x-1]^4`; internamente os coeficientes são reexpandidos em potências
de `(-1 + x)`, o que assusta ao ler mas é matematicamente correto.

### Exemplo 5 — divisão e inversão de séries

```mathematica
InputForm[Series[Exp[x], {x, 0, 4}] / Series[1 - x, {x, 0, 4}]]
```

**Saída:** `SeriesData[x, 0, {1, 2, 5/2, 8/3, 65/24}, 0, 5, 1]`

Note `nmax = 5` (não 6): o divisor tinha 4 coeficientes, então o resultado encurta — a ordem efetiva é a
**menor** entre os operandos. Inversões:

```mathematica
InputForm[1/Series[1 + x, {x, 0, 3}]]              -> SeriesData[x, 0, {1, -1, 1, -1}, 0, 4, 1]
InputForm[Series[1 + x, {x, 0, 5}]^(-1)]           -> SeriesData[x, 0, {1, -1, 1, -1, 1, -1}, 0, 6, 1]
```

`= 1 − x + x² − x³ + …` ✔ (série geométrica). Dividir por algo com termo constante nulo gera Laurent
(`nmin < 0`), ver Exemplo 7.

### Exemplo 6 — Laurent e termos negativos

```mathematica
InputForm[List @@ Series[1/Sin[x], {x, 0, 2}]]
```

**Saída:** `{x, 0, {1, 0, 1/6}, -1, 3, 1}`

`nmin = -1`, três coeficientes correspondendo a `x^-1`, `x^0`, `x^1`: `1/x + x/6` ✔.
Outro caso limite: `Series[Log[x], {x, 0, 2}]` → `{x, 0, {Log[x]}, 0, 3, 1}` — o próprio `Log[x]` fica
como "coeficiente", demonstrando que o campo 3 admite expressões simbólicas, não só números.

### Exemplo 7 — composição mantendo o truncamento

```mathematica
Normal[Series[Exp[Sin[x]], {x, 0, 4}]]
```

**Saída:** `1 + x + x^2/2 - x^4/8`

`= e^{sin x}` até ordem 4 ✔ (o termo `x³` é nulo na expansão real). Composição explícita em dois passos
(documentada em `ComposeSeries.md`) chega ao mesmo: `log(1 + (eˣ−1))` colapsa em `x`.

Passar um `SeriesData` **dentro** de outra série também funciona e re-trunca:

```mathematica
InputForm[List @@ Series[Series[Exp[x], {x, 0, 3}], {x, 0, 2}]]
```

**Saída:** `{x, 0, {1, 1, 1/2}, 0, 3, 1}` — cortado em ordem 2 ✔.

### Exemplo 8 — combinação de pontos diferentes falha com mensagem exata

```mathematica
Series[Exp[x], {x, 0, 2}] + Series[Exp[x], {x, 1, 2}]
```

**Mensagem:** `Series::icm: Series in x to be combined have unequal expansion points 0 and 1.`
A chamada volta **inalterada**. Isso vale para qualquer operador binário entre `SeriesData` de pontos distintos.

Já variáveis diferentes **não** geram erro — geram estrutura aninhada estranha:

```mathematica
InputForm[Series[Exp[x], {x, 0, 2}] + Series[Exp[y], {y, 0, 2}]]
```

**Saída:** `SeriesData[x, 0, {SeriesData[y, 0, {2, 1, 1/2}, 0, 3, 1], 1, 1/2}, 0, 3, 1]`

Um `SeriesData` inteiro aparece como *coeficiente* do outro. Resultado legal mas inutilizável — armadilha real.

### Exemplo 9 — `SeriesTermGoal` **não** reduz a quantidade de termos neste kernel

```mathematica
InputForm[List @@ Series[Exp[x], {x, 0, 8}, SeriesTermGoal -> 3]]
```

**Saída:** `{x, 0, {1, 1, 1/2, 1/6, 1/24, 1/120, 1/720, 1/5040, 1/40320}, 0, 9, 1}`

Espera-se corte em 3 termos; o kernel devolveu **9**. Conclusão operacional: em 12.3 controle a ordem pelo
terceiro argumento de `Series`, não por `SeriesTermGoal`. Idem em `AsymptoticSolve`
(ver doc `AsymptoticSolve.md`), onde `SeriesTermGoal -> 3` sobre ordem 6 devolveu a série completa até `x^6`.

### Exemplo 10 — ordem negativa e casos degenerados

```mathematica
InputForm[Series[Exp[x], {x, 0, -1}]]     -> SeriesData[x, 0, {}, 0, 0, 1]
InputForm[O[x]^0]                         -> 1
InputForm[O[x]^1]                         -> SeriesData[x, 0, {}, 1, 1, 1]
InputForm[2*Sqrt[x] + O[x]^3]             -> SeriesData[x, 0, {2}, 1, 6, 2]
```

Interpretações:

- ordem `-1` produz série **vazia** (`nmin = nmax = 0`), não erro;
- `O[x]^0 = 1`: escrever `f + O[x]^0` não adiciona truncamento algum;
- `2 Sqrt[x] + O[x]^3` usa `span = 2`: os expoentes são `1, 3, 5, …` em unidades de meia potência,
  logo o coeficiente único `{2}` representa `2x^{1/2}` e o truncamento real é até `x^{5/2}`. Esse é o uso
  canônico de `span ≠ 1` (séries de Puiseux).

### Exemplo 11 — identidade verificada entre duas formas da mesma série

```mathematica
Simplify[Series[Sin[x], {x, 0, 3}] == Series[x - x^3/6, {x, 0, 3}]]
```

**Saída:** `True`

Padrão útil de teste automatizado: comparar `SeriesData` com `Series` do polinômio conjecturado em vez de
comparar strings impressas.

### Exemplo 12 — `O` dentro da função expandida

```mathematica
InputForm[List @@ Series[Normal[Series[Exp[x], {x, 0, 3}]] + O[x]^4, {x, 0, 3}]]
```

**Saída:** `{x, 0, {1, 1, 1/2, 1/6}, 0, 4, 1}`

Um `O[x]^4` misturado numa expressão expandida é reconhecido e normalizado para `nmax = 4` — o truncamento
sobrevive ao caminho `Normal` → `+ O` → `Series`.

### Exemplo 13 — leitura direta de coeficientes

```mathematica
SeriesCoefficient[SeriesData[x, 0, {1, 2, 3}, 0, 4, 1], {x, 0, 2}]
```

**Saída:** `3`

Confirma a indexação `c[[k - nmin + 1]]` quando `span = 1` (para `span = 2`, multiplicar por meio).

---

## Peculiaridades

1. **`nmax` é exclusivo.** `Series[f,{x,0,n}]` → `nmax = n+1`. Contar coeficientes = `nmax − nmin`.
2. **`O[x]^n` nunca é zero.** `O[x]^3 − O[x]^3` permanece `SeriesData[x,0,{},3,3,1]`; quem quer zero deve
   usar `Normal` antes de subtrair.
3. **`HoldForm[O[x]^3]` desliga toda a álgebra** (`Head -> HoldForm`); útil só para exibição.
4. **Pontos diferentes → `Series::icm` (mensagem exata acima); variáveis diferentes → nesting silencioso.**
   Nenhum dos dois é detectado automaticamente por `SeriesDataQ` simples.
5. **`span > 1` aparece espontaneamente** em raízes (`Sqrt[x]` → `span 2`) e em `O[x]^(1/2)` → `span 2`
   com `nmin=nmax=1`. Não confunda `span` com grau de truncate: `nmax` está em unidades de `span`.
6. **`SeriesTermGoal -> k` é ignorado em 12.3** para controle de quantidade de termos (Exemplo 9).
7. **Coeficientes podem ser expressões simbólicas** (`Log[x]`, outro `SeriesData`), então "coeficiente"
   não implica número: cheque `NumberQ` antes de aritmética numérica.
8. **`Normal` é destrutivo para fins de truncamento:** depois de `Normal` não há mais como saber a ordem
   original, exceto reconstruindo com `Series`.
9. **Fracionário/expoente simbólico em `O[x]^e`** gera produto residual, não truncamento (§ tabela de `O`).
10. **Ordem negativa em `Series` dá série vazia**, não exceção: verifique `coeffs === {}` para detectar
    pedidos degenerados.

---

## Funcoes relacionadas

- `Series` — produtor de `SeriesData` (opções `Analytic`, `Assumptions`, `SeriesTermGoal`).
- `SeriesData`, `SeriesDataQ` — construtor e predicado dos 6 campos.
- `Normal` — revelação do polinômio (doc `NormalSeries.md`, aqui Exemplo 4/5).
- `SeriesCoefficient` — leitura puntual de coeficientes (Exemplo 13).
- `SeriesAtInfinity.md` — mesmo mecanismo com ponto `Infinity` e `span/fracionário` associado.
- `AsymptoticSolve.md` — consome `SeriesData` para resolver equações implícitas.
- `ComposeSeries.md` — composição/produto de `SeriesData` com convolução explicitamente verificada.
- `InverseSeries`, `CoefficientList`, `Collect`, `Expand` — manipulações pós-`Normal`.
- `FunctionExpand`, `SeriesTermGoal`-like em `Limit` — para converter saídas parciais.

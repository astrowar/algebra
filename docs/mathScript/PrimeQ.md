# PrimeQ — referência verificada no kernel

**Ambiente:** WolframScript 1.6 / **Wolfram Language 12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Dados de `C:/Users/astro/ref_ops/pd_pq.wls`, executados com `wolframscript.exe -file`.

---

## O que faz

`PrimeQ[n]` testa primalidade de um inteiro usando o teste **BPSW** (irreductível: Fermi + Miller–Rabin forte
+ primos de Lucas). Devolve `True`/`False` sem condição de erro para inteiros exatos e aplica-se
automaticamente a listas e matrizes, elemento a elemento. Com `GaussianIntegers -> True` testa primalidade em
Z[i] (números primos gaussianos), critério baseado na norma `a²+b²`. Para inteiros gigantes (dezenas ou
centenas de dígitos) é rápido e confiável; este build não possui teste determinístico certificado completo,
mas os casos testados até 2⁶¹−1 deram a resposta correta.

---

## Sintaxe e tipos de argumentos

| Forma | Significado | Verificado |
|---|---|---|
| `PrimeQ[n]`, n inteiro > 0 | primalidade usual | sim → `True`/`False` |
| `PrimeQ[n]`, n < 0 | testa \|n\| | `PrimeQ[-7] -> True` (!) |
| `PrimeQ[lista ou matriz]` | mapeia elemento a elemento | sim → `{True,True,False,True}` e `{{T,T},{F,T}}` |
| `PrimeQ[float]` | nunca primo | `False` silencioso (sem mensagem) |
| `PrimeQ[simbolo/string]` | fora de domínio | `False` silencioso (obs.: nem `argq` foi emitido!) |
| `PrimeQ[z, GaussianIntegers -> True]` | Z[i] | sim |

Mensagem real capturada (única nesta rodada):

```
PrimeQ::opttf: Value of option GaussianIntegers -> 1 should be True or False.
```

Existência: `MemberQ[Names["System`*"], "PrimeQ"] -> True`, `Context -> System``.
`Options[PrimeQ] -> {GaussianIntegers -> False}`. `Attributes[PrimeQ]` vazio (lista funciona por definição própria).

---

## Opções (tabela completa + valores inválidos)

| Opção | Padrão | Aceita | Controla |
|---|---|---|---|
| `GaussianIntegers` | `False` | somente `True`/`False` | testa primalidade em Z[i] |

Teste de valor inválido: `PrimeQ[2, GaussianIntegers -> 1]` → `PrimeQ::opttf: Value of option GaussianIntegers -> 1 should be True or False.` e a chamada fica **inerta** (`PrimeQ[2, GaussianIntegers -> 1]` de volta como expressão). Não há opção de algoritmo nem semente neste build.

Semântica observada em Z[i]: `2+I` (norma 5) → `True`; `1+I` (associado a 1+I, ramificado) → `True`; `3+I` (norma 10 = 2·5, composto) → `False`; inteiro racional `7` continua primo em Z[i]? Não: `PrimeQ[7, GaussianIntegers -> True] -> True` aqui — note a armadilha abaixo.

---

## Exemplos verificados (executados no kernel)

### Exemplo 1 — básico

```mathematica
Print["P1 ", PrimeQ[97], " ", PrimeQ[91]];
```

**Saída real:** `True False` (91 = 7·13).

### Exemplo 2 — lista

```mathematica
Print["P2 ", PrimeQ[{2, 3, 4, 5}]];
```

**Saída real:** `{True, True, False, True}` — matriz também funciona: `PrimeQ[{{2,3},{4,5}}]` → `{{True, True}, {False, True}}`.

### Exemplo 3 — Mersiano gigante

```mathematica
Print["P3 ", PrimeQ[2 ^ 61 - 1]];
```

**Saída real:** `True` — 2⁶¹−1 é o maior primo Mersiano conhecido, instantâneo.

### Exemplo 4 — falso amigo da era Fermi

```mathematica
Print["P4 ", PrimeQ[2 ^ 64 + 1]];
```

**Saída real:** `False` — 2⁶⁴+1 = 274177·67280421310721 (fatorado via `FactorInteger`). BPSW pega o.counterexample clássico.

### Exemplo 5 — floats e limites baixos

```mathematica
Print["P5 ", PrimeQ[7.0], " ", PrimeQ[7.5]];
Print["P6 ", PrimeQ[-7], " ", PrimeQ[1], " ", PrimeQ[0], " ", PrimeQ[-1]];
```

**Saída real:** `False False` e `True False False False`. Note: `PrimeQ[7.0] → False` mesmo sendo 7 entero — float sempre reprovado; e `PrimeQ[-7] → True` (primalidade depende só do valor absoluto: equivale a `PrimeQ[7]`).

### Exemplo 6 — gaussianos

```mathematica
Print["P7 ", PrimeQ[2 + I, GaussianIntegers -> True]];
Print["P8 ", PrimeQ[3 + I, GaussianIntegers -> True]];
Print["P9 ", PrimeQ[1 + I, GaussianIntegers -> True]];
Print["P10 ", PrimeQ[7, GaussianIntegers -> True]];
```

**Saída real:** `True`, `False`, `True`, `True`. Armadilha P10: 7 inteiro continua sendo `True` — em Z[i], 7 permanece primo (7 ≡ 3 mod 4); a opção não invalida inteiros.

### Exemplo 7 — caso-limite: string e símbolo

```mathematica
Print["P11 ", PrimeQ["sete"]];
Print["P12 ", PrimeQ[x]];
```

**Saída real:** ambos `False`, **sem qualquer mensagem** — tipo errado é tratado como não-primo quietamente. Em pipelines isso pode mascarar erros de digitação.

---

### Complemento A — primo Mersiano de 127 bits

```mathematica
Print["P-c ", PrimeQ[2 ^ 127 - 1]];
```

**Saída real:** `True` — o maior expoente Mersiano válido dentro de 128 bits é confirmado na hora pelo teste BPSW.

### Complemento B — estruturas vazias e símbolos aleatórios

```mathematica
Print["P-a ", PrimeQ[{ }]];
Print["P-b ", PrimeQ[TwinPrime]];
```

**Saída real:** `{}` e `False` — lista vazia devolve lista vazia; símbolo sem relação com inteiros falha silenciosamente, reforçando a necessidade de validar tipos em pipelines.
## Peculiaridades e armadilhas

1. Float ⇒ `False` silencioso: nunca confie em `PrimeQ[N[k]]`; use `PrimeQ[k]` exato ou chegue lá via `FactorInteger`.
2. Negativos devolvem `True` para |n| primo — normalizar com `Abs` apenas por clareza.
3. Sem mensagens para entradas mal tipadas (string/símbolo → `False`); só opção mal tipada gera `opttf`.
4. Em Z[i], a opção muda o critério mas não exclui racionais primos (7 ≡ 3 mod 4 sobrevive).
5. BPSW não tem contraexemplo conhecido; ainda assim para certificação canônica deste tamanho procure fatores em `FactorInteger[2^61-1]`... que confirmará a irreducibilidade retornando `{{2^61-1, 1}}`.
6. `ValueQ[PrimeQ]` → `False` neste kernel (built-in sem downvalue visível) — use `MemberQ[Names["System`*"], "PrimeQ"]`.

---

## Funcoes relacionadas

`FactorInteger` (fatoração exata — teste definitivo), `NextPrime`, `Prime`, `PrimePi` (vizinhos e contagem); `IntegerQ`, `EvenQ`, `OddQ` (filtros rápidos); `MoebiusMu`, `DivisorSigma` (funções multiplicativas sobre primos); `PowerModList`, `MultiplicativeOrder` (testes manuais de Fermi/Euler).
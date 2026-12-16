# Divisors — referência verificada no kernel

**Ambiente:** WolframScript 1.6 / **Wolfram Language 12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Dados de `C:/Users/astro/ref_ops/pd_div.wls`, executados com `wolframscript.exe -file`.

---

## O que faz

`Divisors[n]` devolve a lista **ordenada crescente de todos os divisores positivos** de um inteiro `n`. Para
negativos usa |n|; para `n = 1` dá `{1}`; para `n = 0` fica **inerte sem mensagem**. Aceita gaussianos com
`GaussianIntegers -> True` (divisores em Z[i], omitindo as quatro unidades ±1, ±I e seus múltiplos canônicos)
e mapeia listas. É o consumo direto da estrutura fatorial: `Length[Divisors[n]]` é a função τ(n) = d(n).

---

## Sintaxe e tipos de argumentos

| Forma | Significado | Verificado |
|---|---|---|
| `Divisors[n]`, n > 0 inteiro | divisores crescentes | sim → `{1, 2, 3, ...}` |
| `Divisors[-n]` | como \|n\| | `Divisors[-36]` idêntico a `Divisors[36]` |
| `Divisors[{n1,…}]` | lista: mapeia | sim → `{{1,2,3,6}, {1,...,12}}` |
| `Divisors[z, GaussianIntegers -> True]` | divisores em Z[i] | sim |
| `Divisors[]` | inválido | `Divisors::argx` ("1 argument is expected") |
| `Divisors[36, All]`, `Divisors[36, 2]` | segundo arg não-opção | `Divisors::nonopt`, inerte |
| `Divisors[0]`, `Divisors[n]`, `Divisors[3.]` | fora de domínio | **inertes silenciosamente, sem mensagem** |

Mensagens reais capturadas:

```
Divisors::argx: Divisors called with 0 arguments; 1 argument is expected.
Divisors::nonopt: Options expected (instead of All) beyond position 1 in Divisors[36, All]. An option must be a rule or a list of rules.
Divisors::nonopt: Options expected (instead of 2) beyond position 1 in Divisors[36, 2]. An option must be a rule or a list of rules.
```

Existência: `MemberQ[Names["System`*"], "Divisors"] -> True`, `Context -> System``.
`Options[Divisors] -> {GaussianIntegers -> False}`.

---

## Opções (tabela completa + valores inválidos)

| Opção | Padrão | Aceita | Controla |
|---|---|---|---|
| `GaussianIntegers` | `False` | booleano | divisores em Z[i] |

Testes de valor inválido nesta rodada: qualquer segundo argumento posicional não-regra dispara `nonopt` com
texto exato acima (`All` e `2` testados). Não há opção de ordenação nem de incluir/excluir trivial: a saída
é sempre crescente e positiva. Em rounds anteriores observou-se que `GaussianIntegers -> False` explícito
mantém o comportamento padrão.

---

## Exemplos verificados (executados no kernel)

### Exemplo 1 — altamente composto

```mathematica
Print["D1 ", Divisors[36]];
```

**Saída real:** `{1, 2, 3, 4, 6, 9, 12, 18, 36}` — τ(36) = 9.

### Exemplo 2 — negativo

```mathematica
Print["D2 ", Divisors[-36]];
```

**Saída real:** `{1, 2, 3, 4, 6, 9, 12, 18, 36}` — sinal ignorado.

### Exemplo 3 — casos-limite 1, 0, primo

```mathematica
Print["D3 ", Divisors[1], " ", Divisors[0], " ", Divisors[7]];
```

**Saída real:** `{1} Divisors[0] {1, 7}` — `Divisors[0]` fica **inerte e silente**; nenhum aviso acompanha.

### Exemplo 4 — gaussianos

```mathematica
Print["D4 ", Divisors[3 + I, GaussianIntegers -> True]];
```

**Saída real:** `{1, 1 + I, 1 + 2*I, 3 + I}` — observe que as quatro unidades (±1, ±I) não são listadas; os divisores aparecem como representantes de associação.

### Exemplo 5 — lista

```mathematica
Print["D5 ", Divisors[{6, 12}]];
```

**Saída real:** `{{1, 2, 3, 6}, {1, 2, 3, 4, 6, 12}}`.

### Exemplo 6 — divisor de Mersiano gigante

```mathematica
Print["D8 ", Divisors[2 ^ 61 - 1]];
```

**Saída real:** `{1, 2305843009213693951}` — confirma via divisor-enumeração que 2⁶¹−1 é primo (τ = 2), instantaneamente.

### Exemplo 7 — 120 e funções irmãs

```mathematica
Print["D9 ", Divisors[120]];
Print["D10 ", DivisorSigma[0, 36], " ", DivisorSigma[1, 36], " ", MoebiusMu[36]];
```

**Saída real:** `{1, 2, 3, 4, 5, 6, 8, 10, 12, 15, 20, 24, 30, 40, 60, 120}` (τ(120)=16) e `9 91 0`
(soma dos divisores de 36 = 91; μ(36) = 0 por fator quadrático).

### Exemplo 8 — caso-limite float

```mathematica
Print["D12 ", Divisors[3.0]];
```

**Saída real:** `Divisors[3.]` — inerte, **sem mensagem alguma** (compare com `FactorInteger`, que emite `exact`). Silêncio total aqui.

---

### Complemento A — potência de 2: contagem e soma exatas

```mathematica
Print["D-len ", Length[Divisors[2 ^ 20]], " ", Total[Divisors[2 ^ 20]]];
Print["D-rev ", Take[Reverse@Divisors[720], 5]];
Print["D-euler ", EulerPhi[36], " ", Length[Divisors[36]]];
```

**Saída real:** `21 2097151` (τ(2²⁰) = 21 e Σ = 2²¹−1), top-5 decrescente de 720 = `{720, 360, 240, 180, 144}`, e `EulerPhi[36] = 12` enquanto `Length[Divisors[36]] = 9` — as duas funções contam coisas diferentes sobre o mesmo inteiro.
### Complemento B — primo via contagem de divisores

```mathematica
Print["D ", Divisors[97], " ", Divisors[96]];
```

**Saída real:** `{1, 97}` e `{1, 2, 3, 4, 6, 8, 12, 16, 24, 32, 48, 96}` — τ(p) = 2 identifica primalidade por enumeração (útil para p pequeno); τ(96) = 12 espelha 96 = 2⁵·3 via fórmula dos expoentes.
## Peculiaridades e armadilhas

1. **Zero é o buraco negro:** `Divisors[0]` inerte sem aviso; teste `n != 0` antes.
2. Floats/símbolos também ficam inertes quietos — pipeline numérico pode passar 3.0 direto e receber expressão de volta em cálculos posteriores.
3. Segundo argumento posional ⇒ `nonopt` (ela só aceita opções após a primeira posição); não existe o "`Divisors[n, k]`" que alguns esperam de outras CAS.
4. Em Z[i] a saída representa classes sem unidades — para contagem multiplicativa correta considere as 4 unidades.
5. Ordenação garantida crescente; se quiser antiturma inverta você mesmo (`Reverse`).
6. Custo: enumeração trial-division a partir da fatoração; para primos gigantes (Exemplo 6) é rápida porque a fatoração interna resolve primeiro.

---

## Funcoes relacionadas

`FactorInteger` (base da computação), `DivisorSigma[k, n]`, `MoebiusMu`, `EulerPhi`, `PrimeNu`, `PrimeOmega`, `Divisors`-como-tau via `Length`; `Permutations`? não — use `Subsets` apenas conceitualmente; `Times @@`/`Total` sobre a lista; `GaussianIntegers` aparece também em `PrimeQ` e `FactorInteger` com semântica análoga.
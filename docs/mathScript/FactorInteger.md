# FactorInteger — referência verificada no kernel

**Ambiente:** WolframScript 1.6 / **Wolfram Language 12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Dados de `C:/Users/astro/ref_ops/pd_fi.wls`, executados com `wolframscript.exe -file`.

---

## O que faz

`FactorInteger[n]` devolve o **fatoramento em primos** de um inteiro `n` na forma canônica
`{{p1, e1}, {p2, e2}, …}`, com expoentes positivos e primos em ordem crescente. É a pedra angular da
aritmética neste kernel: alimenta `Divisors`, `DivisorSigma`, `MoebiusMu`, `EulerPhi`, testes de PrimoQ via
re-fatoração etc. Aceita negativos (a unidade aparece como fator `-1` ou como primo gaussiano), inteiros de
centenas de dígitos (ECM + P−1 internos faturam 2¹⁰⁰+1 rapidamente) e inteiros gaussianos com
`GaussianIntegers -> True`. Para polinômios existe o análogo `FactorList`.

---

## Sintaxe e tipos de argumentos

| Forma | Significado | Verificado |
|---|---|---|
| `FactorInteger[n]`, n ∈ Z | fatoração usual | sim → `{{2,3},{3,2},{5,1}}` para 360 |
| `FactorInteger[{n1,…}]` | lista: mapeia | sim → `{{{2,1},{3,1}}, {{5,1},{7,1}}}` |
| `FactorInteger[n, GaussianIntegers->True]` | fatoração em Z[i] | sim |
| `FactorInteger[]` | inválido | `FactorInteger::argt` ("1 or 2 arguments are expected") |
| argumento não-exato (float, símbolo) | recusa | `FactorInteger::exact`, fica inerte |

Mensagens reais capturadas:

```
FactorInteger::argt: FactorInteger called with 0 arguments; 1 or 2 arguments are expected.
FactorInteger::exact: Argument 3. in FactorInteger[3.] is not an exact number.
FactorInteger::exact: Argument n in FactorInteger[n] is not an exact number.
General::stop: Further output of FactorInteger::exact will be suppressed during this calculation.
```

Existência: `MemberQ[Names["System`*"], "FactorInteger"] -> True`, `Context -> System``.
`Options[FactorInteger] -> {GaussianIntegers -> False}`. Não há opção `Modulus` (`optx` em rounds anteriores confirmou).

---

## Opções (tabela completa + valores inválidos)

| Opção | Padrão | Aceita | Controla |
|---|---|---|---|
| `GaussianIntegers` | `False` | booleano | fatoreia em Z[i] |

Testes de valor inválido observados nesta rodada:

* segundo argumento posicional não-opção (`FactorInteger[6, Foo]`): **sem mensagem** — retornou inerte `FactorInteger[6, Foo]` silenciosamente (diferente de `Divisors`, que dispara `nonopt`; armadilha de assimetria entre funções irmãs).
* não-exato (`3.0`, `n`, até com `GaussianIntegers -> True`): `FactorInteger::exact` + retenção inert; após a segunda ocorrência vem `General::stop` cortando repetições da mesma mensagem.

---

## Exemplos verificados (executados no kernel)

### Exemplo 1 — inteiro composto padrão

```mathematica
Print["F1 ", FactorInteger[360]];
```

**Saída real:** `{{2, 3}, {3, 2}, {5, 1}}` (360 = 2³·3²·5).

### Exemplo 2 — negativo

```mathematica
Print["F2 ", FactorInteger[-12]];
```

**Saída real:** `{{-1, 1}, {2, 2}, {3, 1}}` — a unidade −1 vira "primo" formal com expoente.

### Exemplo 3 — casos-limite 0, 1, −1

```mathematica
Print["F3 ", FactorInteger[1], " ", FactorInteger[0], " ", FactorInteger[-1]];
```

**Saída real:** `{{1, 1}} {{0, 1}} {{-1, 1}}` — todos inertes conceitualmente: nem 1 nem 0 têm fatoração de primos, mas o kernel devolve pares auto-referenciais em vez de erro.

### Exemplo 4 — gaussianos: unidades extraídas

```mathematica
Print["F4 ", FactorInteger[2, GaussianIntegers -> True]];
Print["F5 ", FactorInteger[5, GaussianIntegers -> True]];
```

**Saída real:** `{{-I, 1}, {1 + I, 2}}` e `{{-I, 1}, {1 + 2*I, 1}, {2 + I, 1}}`. Leitura: 2 = (−I)(1+I)²; 5 = (−I)(1+2I)(2+I) — a unidade −I é fixada como primeiro fator sempre que há fatoração não-trivial.

### Exemplo 5 — lista de inteiros

```mathematica
Print["F6 ", FactorInteger[{6, 35}]];
```

**Saída real:** `{{{2, 1}, {3, 1}}, {{5, 1}, {7, 1}}}`.

### Exemplo 6 — grande: aurifeuiliano 2¹⁰⁰+1

```mathematica
Print["F7 ", FactorInteger[2 ^ 100 + 1]];
```

**Saída real:** `{{17, 1}, {401, 1}, {61681, 1}, {340801, 1}, {2787601, 1}, {3173389601, 1}}` — seis fatores distintos faturados algebricamente em milissegundos (forma de factorização de Aurifeuillian).

### Exemplo 7 — semiprimo de 7 dígitos

```mathematica
Print["F8 ", FactorInteger[1000003 * 1000033]];
```

**Saída real:** `{{1000003, 1}, {1000033, 1}}` — ambos primos; ECM os encontra imediatamente.

### Exemplo 8 — caso-limite: float/símbolo recusados

```mathematica
Print["F9 ", FactorInteger[3.0]];
Print["F10 ", FactorInteger[n]];
```

**Saída real:** mensagens `exact` acima; saídas inertes `FactorInteger[3.]` e `FactorInteger[n]`. Converta com `Rationalize`/`Round` antes.

---

## Peculiaridades e armadilhas

1. **Segundo argumento não-opção é mudo** (inert sem `nonopt`) — ao contrário de `Divisors`, que reclama. Cheque seus scripts contra essa assimetria.
2. Zero e um ganham pares esquisitos (`{{0,1}}`, `{{1,1}}`): trate-os antes de alimentar código que soma expoentes.
3. Em Z[i] espere a unidade `−I` no topo; para reconstruir o número multiplique tudo (`Times @@ (First /@ fac)^...`).
4. Primalidade pode ser verificada retroativamente: se `FactorInteger[n] == {{n, 1}}`, então n é primo (teste definitivo, mais lento que `PrimeQ` para números enormes).
5. `FactorList[int]` NÃO é o mesmo: `FactorList[360]` → `{{360, 1}}` (só a estrutura trivial); use `FactorInteger` para inteiros e `FactorList[poly]` para polinômios.
6. Mensagens repetidas são suprimidas por `General::stop` — non guarde a contagem de avisos.

---

## Funcoes relacionadas

`PrimeQ` (teste rápido de candidato), `Divisors`, `DivisorSigma[k,n]`, `MoebiusMu`, `EulerPhi`, `PrimeNu`, `PrimeOmega` (consumidores diretos da fatoração); `FactorList`, `Factor`, `FromDigits` (polinômios); `PowerMod`, `MultiplicativeOrder` (critérios de Euler); `Rationalize`, `Round` (arrumar entradas inexatas antes da chamada).
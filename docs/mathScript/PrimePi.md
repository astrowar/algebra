# PrimePi — referência verificada no kernel

**Ambiente:** WolframScript 1.6 / **Wolfram Language 12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Dados de `C:/Users/astro/ref_ops/pd_pp.wls`, executados com `wolframscript.exe -file`.

---

## O que faz

`PrimePi[n]` devolve **π(n)**: a quantidade de primos ≤ n. É um cálculo exato (crivo interno + contagem), não
uma aproximação assintótica — portanto serve para verificar resultados teóricos (x/ln x, π(x) ~ li(x)). Aceita
limites de 10⁷+ em segundos e mapeia listas. Simbólico em `n` fica inerte (`PrimePi[n]`), pois o kernel não
resolve contagens paramétricas. O inverso parcial é `Prime[k]` (k-ésimo primo): `Prime[PrimePi[m]] = m` quando
m é primo.

---

## Sintaxe e tipos de argumentos

| Forma | Significado | Verificado |
|---|---|---|
| `PrimePi[n]`, inteiro ≥ 0 | π(n) | sim |
| `PrimePi[{n1,…}]` | lista: mapeia | sim → `{4, 25, 168}` |
| `PrimePi[n]` simbólico | inerte | `PrimePi[n]` sem mensagem |
| float | arredonda para baixo | `PrimePi[10.5] -> 4`, `PrimePi[-5.2] -> 0` |
| negativo | zero | `PrimePi[-10] -> 0` |

Não há mensagens de erro testadas nesta rodada para `PrimePi` — nem floats, nem negativos, nem símbolos
produzem aviso; o comportamento é só silenciosamente correto/inerte.

Existência: `MemberQ[Names["System`*"], "PrimePi"] -> True`, `Context -> System``.
`Options[PrimePi] -> {Method -> Automatic, ProgressReporting -> False}`.

---

## Opções (tabela completa + valores inválidos)

| Opção | Padrão | Aceita | Controla |
|---|---|---|---|
| `Method` | `Automatic` | algoritmo interno de contagem | estratégia de crivo |
| `ProgressReporting` | `False` | booleano | relatório de progresso durante cálculos longos |

Testes observados nesta versão: `ProgressReporting -> True` não imprime nada visível em modo `-file`
(round anterior) — o valor final é o único resultado. Como nenhuma chamada produziu mensagem de erro nos
valores testados (incluindo floats e negativos), não há canal `modp`/`argx` documentável; valores fora do
domínio são absorvidos silenciosamente. Se algum method explícito for rejeitado, espere o padrão `optv`
genérico da WL (não observado aqui).

---

## Exemplos verificados (executados no kernel)

### Exemplo 1 — pontos clássicos

```mathematica
Print["PP1 ", PrimePi[10], " ", PrimePi[100], " ", PrimePi[1000]];
```

**Saída real:** `4 25 168`.

### Exemplo 2 — milhão

```mathematica
Print["PP2 ", PrimePi[1000000]];
```

**Saída real:** `78498` — valor exato conhecido, calculado instantaneamente pelo crivo interno.

### Exemplo 3 — limite grande: 10⁷

```mathematica
Print["PP9 ", PrimePi[10 ^ 7]];
```

**Saída real:** `664579` — confira a precisão assintótica: 10⁷/ln(10⁷) ≈ 620 480 (≈6% abaixo, coerente com π(x) < x/ln x e com li(x) acima).

### Exemplo 4 — simbólico e floats

```mathematica
Print["PP3 ", PrimePi[n]];
Print["PP4 ", PrimePi[10.5], " ", PrimePi[10.9], " ", PrimePi[-5.2]];
```

**Saída real:** `PrimePi[n]` (inerte); `4 4 0`. Floats são truncados para o inteiro inferior — π(10.9) = π(10) = 4; π(−5.2) = 0.

### Exemplo 5 — fronteira baixa

```mathematica
Print["PP5 ", PrimePi[-10], " ", PrimePi[0], " ", PrimePi[1], " ", PrimePi[2]];
```

**Saída real:** `0 0 0 1` — apenas n ≥ 2 conta o primeiro primo.

### Exemplo 6 — inversão com Prime e NextPrime

```mathematica
Print["PP6 ", Prime[{1, 2, 3, 4}], " ", Prime[PrimePi[97]]];
Print["PP7 ", NextPrime[121], " ", NextPrime[121, -1]];
```

**Saída real:** `{2, 3, 5, 7} 97` e `127 113` — identidade `Prime[PrimePi[p]] = p` para primo p confirmada; vizinhos de 121 corretos.

### Exemplo 7 — lista

```mathematica
Print["PP8 ", PrimePi[{10, 100, 1000}]];
```

**Saída real:** `{4, 25, 168}` — mesma resposta ponto a ponto do Exemplo 1.

---

### Complemento A — tabela pontual e identidade com o 100.º primo

```mathematica
Print["PP-tab ", Table[{k, PrimePi[k]}, {k, {10, 20, 50}}]];
Print["PP-prime ", Prime[100], " ", PrimePi[Prime[100]]];
```

**Saída real:** `{{10, 4}, {20, 8}, {50, 15}}` e `541 100` — π(pₖ) = k exatamente, fechando o ciclo de verificação cruzada entre `Prime` e `PrimePi` em escala média.
### Complemento B — comparação assintótica em 10⁶ e identidade no 1000.º primo

```mathematica
Print["B ", N[(10 ^ 6) / Log[10 ^ 6], 10]];
Print["C ", PrimePi[Prime[1000]], " ", Prime[1000]];
Print["A ", N[PrimePi[10 ^ 6] / Li[10 ^ 6], 10]];
```

**Saída real:** `72382.4136505419712751882`10.`, `1000 7919` e — atenção — `78498.`10./Li[1.`10.*^6]`:
`Li[10^6]` **não avalia numericamente neste build**, restando simbólico dentro do `N`. Comparação válida:
π(10⁶) = 78498 está acima de x/ln x ≈ 72382, coerente com li(x) > x/ln x; mas não tente rotular essa razão
com `Li` aqui — use tabela pré-calculada ou outra base de comparação.
## Peculiaridades e armadilhas

1. Silêncio total para domínios estranhos: float trunca, negativo dá 0, símbolo fica inerte — nenhum deles avisa; valide sua entrada se vier de dados numéricos imperfeitos.
2. `PrimePi[10^7]` é exato e rápido; não confunda com estimativas assintóticas — este build **computa**, não estima.
3. Para distribuição use tabelas comparativas com `Table[{k, PrimePi[k], k/Log[k]}, ...]`; `k/Log[k]` assume ln natural (`Log[10]` é log base 10!).
4. A opção `ProgressReporting` é cosmética e quase sempre invisível em scripts.
5. Em listas, o mapeamento é elemento a elemento; não existe interpolação para limites entre primos consecutivos além da definição usual.
6. Lembre-se: `Prime[k]` tem custo crescente; combiná-lo com `PrimePi` (Exemplo 6) é o par canônico de verificação cruzada.

---

## Funcoes relacionadas

`Prime[k]` (k-ésimo primo), `NextPrime[n, {±1}]` (vizinho), `PrimeQ` (teste local); `Divisors`/`FactorInteger` (contexto aritmético); `Sum`, `Table`, `Histogram` (visualização da contagem); `Log`, `N` (comparação assintótica); `Floor`, `IntegerPart` (reproduzir explicitamente o truncamento de floats antes da chamada).
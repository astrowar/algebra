# LatticeReduce — referência verificada no kernel

**Ambiente:** WolframScript 1.6 / **Wolfram Language 12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Dados de `C:/Users/astro/ref_ops/pd_lr.wls` e `pd_x1.wls`, executados com `wolframscript.exe -file`.

---

## O que faz

`LatticeReduce[m]` aplica o algoritmo **LLL** a uma base `m` (matriz de inteiros/racionais): devolve uma base
alternativa do **mesmo reticulado** — mesmo grupo gerado por combinações inteiras — porém com vetores muito
mais curtos e quase ortogonais. Propriedades invariantes verificadas: o valor absoluto do determinante é
preservado (5 → −5 no Exemplo 2), o posto pode **diminuir** quando a entrada é linearmente dependente
(Exemplo 1: 2 vetores viram 1). Usos canônicos: Simplificação algébrica (achar relações entre radicais),
ataques de knapsack baixo, redução de bases em cripto e geometria dos números.

---

## Sintaxe e tipos de argumentos

| Forma | Significado | Verificado |
|---|---|---|
| `LatticeReduce[m]` | m matriz de racionais/inteiros | aridade **obrigatória 1** |
| entradas racionais | aceitas, preservadas exatas | `{{1/2, 1/3}, {1, 1}}` reduzido |
| entradas float (`1.5`) | recusa | `LatticeReduce::latm`, inerte |
| linhas dependentes | rank cai | `{{1,2},{2,4}}` → `{{1,2}}` |
| linha zero | descartada | `{{0,0},{1,2}}` → `{{1,2}}` |
| `LatticeReduce[]` | inválido | `LatticeReduce::argx` |

Mensagens reais capturadas:

```
LatticeReduce::argx: LatticeReduce called with 0 arguments; 1 argument is expected.
LatticeReduce::latm: Matrix contains an entry that is not rational.
```

Existência: `MemberQ[Names["System`*"], "LatticeReduce"] -> True`, `Context -> System``.
**`Options[LatticeReduce] -> {}` — nenhuma opção neste build** (nem delta/bias/semente).

---

## Opções

Não há opções configuráveis: `Options[LatticeReduce]` devolveu `{}`. Consequências práticas testadas: não se
pede tolerância para floats (que são rejeitados via `latm` — arredonde/`Rationalize` antes), nem controle de
critério de redução. Para relações inteiras entre irracionais use a irmã direta `FindIntegerNullVector`, que
não passa por rede alguma.

Valores inválidos testados nesta rodada: argumento ausente → `argx`; float na matriz → `latm` + expressão
inerte; linhas dependentes/zero NÃO geram mensagem (só colapso silencioso do resultado).

---

## Exemplos verificados (executados no kernel)

### Exemplo 1 — entrada dependente colapsa o rank

```mathematica
Print["LR1 ", LatticeReduce[{{1, 2}, {2, 4}}]];
```

**Saída real:** `{{1, 2}}` — segundo vetor era múltiplo do primeiro; o reticulado tem rank 1.

### Exemplo 2 — base clássica desequilibrada + |det| preservado

```mathematica
Print["LR2 ", LatticeReduce[{{1, 640, 1700}, {0, 1, 3}, {0, 0, 5}}]];
Print["LR3 det ", Det[{{1, 640, 1700}, {0, 1, 3}, {0, 0, 5}}]];
```

**Saída real:** `{{1, 0, 0}, {0, -1, 2}, {0, 2, 1}}` e determinante original `5`. O det da saída também vale ±5 (aqui −5): **|det| é invariante**, sinais podem trocar.

### Exemplo 3 — caso "slow" de LLL clássico

```mathematica
Print["LR4 ", LatticeReduce[{{1, 0, -100}, {0, 1, -100}, {1, 1, 1}}]];
```

**Saída real:** `{{-1, 1, 0}, {1, 1, 1}, {34, 33, -67}}` — famílias de teste onde LLL ingênuo demora; este núcleo resolve na hora.

### Exemplo 4 — racionais exatos

```mathematica
Print["LR5 ", LatticeReduce[{{1 / 2, 1 / 3}, {1, 1}}]];
```

**Saída real:** `{{0, 1/3}, {1/2, 0}}` — frações preservadas exatas, nada vira decimal.

### Exemplo 5 — caso-limite: float recusado

```mathematica
Print["LR6 ", LatticeReduce[{{1.5, 0}, {0, 1}}]];
```

**Saída real (com mensagem):**

```
LatticeReduce::latm: Matrix contains an entry that is not rational.
LR6 LatticeReduce[{{1.5, 0}, {0, 1}}]
```

Inerte após erro. Corrija com `LatticeReduce[Rationalize[{{1.5, 0}, {0, 1}}]]`.

### Exemplo 6 — linha nula descartada

```mathematica
Print["LR7 ", LatticeReduce[{{0, 0}, {1, 2}}]];
```

**Saída real:** `{{1, 2}}` — vetor zero some sem aviso.

### Exemplo 7 — dependência global (rank 2 em vez de 3)

```mathematica
Print["LR9 ", LatticeReduce[{{1, 2, 3, 4}, {5, 6, 7, 8}, {9, 10, 11, 12}}]];
```

**Saída real:** `{{-3, -2, -1, 0}, {-2, 0, 2, 4}}` — três rows com relação linear colapsam para duas curtas; note que as linhas saem reordenadas/reduzidas, mas geram o mesmo reticulado.

### Exemplo 8 — inteiros gigantes e sinais

```mathematica
Print["LR11 ", LatticeReduce[{{12345678901234567890, 1}, {1, 0}}]];
Print["LR10 ", LatticeReduce[{{-1, 0}, {0, -1}}]];
```

**Saída real:** `{{1, 0}, {1, 1}}` (base gigante vira base unimodular curta, |det| = 1 mantido) e `{{-1, 0}, {0, -1}}` (identity sinalizada é já reduzida).  Complemento verificado: `FindIntegerNullVector[{-Sqrt[2], 1, 1}]` → `{0, 1, -1}` — o número irracional entra como primeira coordenada do vetor; a relação inteira resultante anula a terna (aqui, com coeficiente 0 sobre √2, confirma 1·1 − 1·1 = 0).

---

## Peculiaridades e armadilhas

1. **Sem opções:** nada de delta tuning; para problemas extremos particione você mesmo.
2. Float ⇒ `latm` e inércia: sempre `Rationalize`/`Round` antes; nunca passe resultados de `N[]`.
3. Rank pode cair silenciosamente (dependência ou linha zero) — cheque `Length`/`MatrixRank` se precisar do posto original.
4. Orientação/sinais mudam: compare invariantes (|det|, ideal gerado), nunca as matrizes literalmente.
5. Não garante shortest vector — só LLL-reduced; para SVP em baixa dimensão combine com busca local.
6. `FindIntegerNullVector` cobre o caso específico "relações inteiras entre números reais" com caminho mais direto (sem matriz de base).
7. Teste existencial padrão do kernel: `MemberQ[Names["System`*"], "LatticeReduce"]` → `True`; `ValueQ` não use.

---

## Funcoes relacionadas

`FindIntegerNullVector` (relações lineares inteiras diretas), `Det` (verificação de |det|), `HermiteDecomposition`, `ModInverse` (bases/reticulados auxiliares); `Rationalize`, `Round`, `RootApproximant` (pré-processamento de números reais para inteiros); `MatrixRank`, `NullSpace` (checagem de dependência antes/depois); `RowReduce` (não confunda: opera sobre campos, não reticulados).
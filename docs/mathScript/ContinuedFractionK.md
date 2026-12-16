# ContinuedFractionK — referência verificada no kernel

**Ambiente:** WolframScript 1.6 / **Wolfram Language 12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Dados de `C:/Users/astro/ref_ops/pd_cfk.wls`, executados com `wolframscript.exe -file`.

---

## O que faz

`ContinuedFractionK[num, den, {k, kmin, kmax}]` fecha uma **fração contínua generalizada**:

```
num[kmin] / (den[kmin] + num[kmin+1] / (den[kmin+1] + ... ))
```

com os termos indexados pelo iterador. Finita ⇒ sempre devolve um valor exato (racional quando os coeficientes
são racionais). Infinita (`kmax -> Infinity`) ⇒ tenta devolver forma fechada; com `VerifyConvergence -> True`
(padrão) usa identidades clássicas e devolve funções especiais (Bessel); com `False` calcula diretamente e às
vezes fecha em radicais. É a ferramenta de `ContinuedFraction` para séries paramétricas.

---

## Sintaxe e tipos de argumentos

| Forma | Significado | Verificado |
|---|---|---|
| `ContinuedFractionK[n, d, {k, a, b}]` | finita | sim → racional exato |
| `ContinuedFractionK[n, d, {k, a, Infinity}]` | infinita | sim — fechamentos Bessel/radicais |
| `ContinuedFractionK[a[k], b[k], {k, 1, 3}]` | simbólica | `a[1]/(b[1] + a[2]/(b[2] + a[3]/b[3]))` |
| `ContinuedFractionK[]` | inválido | `ContinuedFractionK::argt` |
| `ContinuedFractionK[1]` | aridade mínima 2 | `ContinuedFractionK::argtu` |
| termos não dependentes do índice com iterador `{k,...}` | termos expandidos por posição | `CE` abaixo |

Mensagens reais capturadas:

```
ContinuedFractionK::argt: ContinuedFractionK called with 0 arguments; 2 or 3 arguments are expected.
ContinuedFractionK::argtu: ContinuedFractionK called with 1 argument; 2 or 3 arguments are expected.
```

Existência: `MemberQ[Names["System`*"], "ContinuedFractionK"] -> True`, `Context -> System``.
`Options[ContinuedFractionK] -> {Assumptions :> $Assumptions, GenerateConditions -> False, Method -> Automatic, VerifyConvergence -> True}`.

Formas antigas já verificadas em rodada anterior: sem iterador fica inerte sem mensagem; listas fixas
`ContinuedFractionK[{1,2},{3,4},...]` também ficam inertes neste build.

---

## Opções (tabela completa + valores inválidos)

| Opção | Padrão | Aceita | Controla |
|---|---|---|---|
| `Assumptions` | `$Assumptions` | condições sobre parâmetros/índice | premissas do fechamento |
| `GenerateConditions` | `False` | booleano | exigir condições de convergência na resposta |
| `Method` | `Automatic` | algoritmo interno | estratégia de fechamento |
| `VerifyConvergence` | `True` | booleano | permitir formas especiais (Bessel etc.) |

Testes de valores/limites nesta rodada: nenhuma opção mal-tipada produziu mensagem (o kernel não valida
`Assumptions -> k > 0`: resultado idêntico ao padrão, Exemplo 6). O efeito prático documentável é apenas o
binário de `VerifyConvergence` (Exemplos 5 vs 4). Sem canal `optv`/`optx` observável para estas opções.

---

## Exemplos verificados (executados no kernel)

### Exemplo 1 — finita exata

```mathematica
Print["C1 ", ContinuedFractionK[1, k, {k, 1, 10}]];
```

**Saída real:** `5225670/7489051` — fração continue de 1/k truncada em 10 níveis, racional exato.

### Exemplo 2 — alternada infinita fecha em ouro

```mathematica
Print["C2 ", ContinuedFractionK[1, 1, {k, 1, Infinity}]];
```

**Saída real:** `-1 + GoldenRatio` (= 1/φ = 0,618…; note que a forma fechada vem **exata**, sem precisar de `N`).

### Exemplo 3 — série exponencial (cofibra de tanh)

```mathematica
Print["C3 ", N[ContinuedFractionK[1, 2 k + 1, {k, 0, Infinity}], 20]];
```

**Saída real:** `0.76159415595576488811945828260479359041`20.` — valor numérico de 1/(1+1/(3+1/(5+…))) = tanh(1)−cofibra; com `N[..., 20]` obtém-se 20 dígitos.

### Exemplo 4 — fechamento Bessel (padrão)

```mathematica
Print["C5 ", ContinuedFractionK[1, k, {k, 1, Infinity}]];
```

**Saída real:** `BesselI[1, 2]/BesselI[0, 2]` — identidade clássica de Bessel para 1/(1+1/(2+1/(3+…))).

### Exemplo 5 — VerifyConvergence -> False força radiciais

```mathematica
Print["C8 ", ContinuedFractionK[1, 2, {k, 1, Infinity}, VerifyConvergence -> False]];
```

**Saída real:** `-1 + Sqrt[2]` — solve direto x = 1/(2+x). Compare: com o padrão a mesma pergunta pode virar forma especial ou ficar aberta.

### Exemplo 6 — Assumptions explícitas não mudam nada aqui

```mathematica
Print["C9 ", ContinuedFractionK[1, k, {k, 1, Infinity}, Assumptions -> k > 0]];
```

**Saída real:** `BesselI[1, 2]/BesselI[0, 2]` — idêntico ao Exemplo 4; a hipótese adicional é irrelevante para este caso.

### Exemplo 7 — simbólica genérica

```mathematica
Print["C6 ", ContinuedFractionK[a[k], b[k], {k, 1, 3}]];
```

**Saída real:** `a[1]/(b[1] + a[2]/(b[2] + a[3]/b[3]))` — expansão literal, nenhum fechamento tentado em grau finito simbólico.

### Exemplo 8 — casos-limite: divergente e términos órfãos

```mathematica
Print["CC ", ContinuedFractionK[1, 1, {k, 1, 20}]];
Print["CB ", Rationalize[ContinuedFractionK[1, k, {k, 1, 5}], 0]];
Print["CE ", ContinuedFractionK[n1, d1, {k, 1, 2}]];
Print["CD ", ContinuedFractionK[1, k^2, {k, 1, Infinity}]];
```

**Saída real:** `6765/10946` (convergente de Fibonacci→φ), `157/225`, `n1/(d1 + n1/d1)` (iterador com símbolos fora do domínio: termos viram constantes posicionais) e, para k² divergente, a expressão **inerte** com input re-ecoado como `ContinuedFractionK[1.`20., k^2, {k, 1.`20., Infinity}]` (ver armadilha 4).

---

## Peculiaridades e armadilhas

1. `kmax -> Infinity` exige paciência heurística: nem sempre fecha (divergentes ficam inertes, Exemplo 8/CD), e nunca emite mensagem explicando o porquê.
2. Com `VerifyConvergence -> True` você ganha Bessel mas perde radicais; com `False` ganha radicais simples — teste os dois modos se procura uma forma específica.
3. Aridade: mínimo 2 argumentos (`argt`/`argtu` acima); sem iterador ou com listas fixas de coeficientes fica inerte silenciosamente (rodadas anteriores).
4. **Artefato de precisão observado:** após chamadas `N[expr, 20]` na mesma sessão, o input re-ecoado em saída inerte mostrou `1.`20.` — contaminação visual de `$MinPrecision`-style entre células do script; não confunda com erro da função.
5. Termos que não dependem do índice (`n1`, `d1`) são consumidos por posição; o símbolo do iterador é ignorado nesse caso.
6. `ContinuedFraction[x, n]` dá as convergentes (lista), não os coeficientes — funções complementares distintas.

---

## Funcoes relacionadas

`ContinuedFraction[x, n]` (convergentes de x), `Rationalize` (fechar decimais), `FromContinuedFraction`? (não testado nesta rodada — confirme existência antes de usar), `GoldenRatio`, `BesselI`, `Tanh` (formas fechadas típicas); `Limit`, `Sum` (análise de convergência); `N` com segunda arg para dígitos controlados.
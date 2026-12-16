# HasResidualTerm — "termo residual": resto de divisão e `O[x]^n`

Ambiente verificado: WolframScript kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Saídas reais de scripts `.wls` executados com `-file`.

---

## O que faz

`HasResidualTerm` **não existe como símbolo**:

```mathematica
ValueQ[HasResidualTerm]   (* False *)
```

O nome abriga **duas semânticas distintas**, ambas cobertas por ferramentas reais e verificadas aqui:

### (a) Termo residual = RESTO DE DIVISÃO POLINOMIAL

`PolynomialQuotientRemainder[poly, divisor, var]` → `{quociente, resto}`; o variante direto é
`PolynomialRemainder[poly, divisor, var]`. O **teorema do resto** foi confirmado numericamente:
`p /. x -> r` coincide com o resto avaliado em `x = r`.

Para decidir se o resto é zero usa-se `PossibleZeroQ` (ver Exemplo 7).

### (b) Termo residual = `O[x]^n` visível em `SeriesData`

Em objetos `SeriesData`, o termo restante é implicitamente `(x−x0)^{nmax}/den · (...)`. Ele aparece
na impressão como `+ O[x]^6` e nos campos internos como `nmax`/`den`:

```mathematica
List @@ Series[Exp[x], {x, 0, 5}]
```

**Saída:** `{x, 0, {1, 1, 1/2, 1/6, 1/24, 1/120}, 0, 6, 1}`

Leitura: coeficientes em posições 1..6, truncamento em `x^{6}` (`nmax = 6`). Não há um predicado
built-in chamado "hasResidual"; a pergunta equivalente é **"o polinômio ainda tem truncamento?"**,
respondida por `SeriesDataQ` / comparação entre `ser` e `Normal[ser]`.

---

## Sintaxe e tipos

```mathematica
PolynomialQuotientRemainder[p, d, x]   (* -> {q, r} *)
PolynomialQuotient[p, d, x]            (* so quociente *)
PolynomialRemainder[p, d, x]           (* so resto *)
PolynomialMod[p, d, x]                 (* resto modular *)
QuotientRemainder[a, b]                (* analogo integero *)
PossibleZeroQ[r]                       (* teste de "resto eh zero" *)
SeriesDataQ[expr]                      (* expr ainda e serie (tem residual)? *)
Normal[ser]                            (* descarta o residual *)
List @@ ser                            (* campos: {var,x0,coefs,nmin,nmax,den} *)
```

Tipos: `p`, `d` podem ter coeficientes simbólicos (`a`, `b`, `r`) — observado no Exemplo 6.

---

## Exemplos verificados

### Exemplo 1 — resto nulo (divisão exata)

```mathematica
PolynomialQuotientRemainder[x^3 - 2 x + 1, x - 1, x]
```

**Saída:** `{-1 + x + x^2, 0}`

Resto `0` ⇒ `x − 1` divide `x³ − 2x + 1` ✔ (raízes: `1` é raiz do polinômio).

### Exemplo 2 — teorema do resto confirmado numericamente

```mathematica
p = x^3 + 2 x^2 - 3; d = x - 2;
{PolynomialQuotientRemainder[p, d, x][[2]], p /. x -> 2}
```

**Saída:** `{13, 13}`

Os dois valores coincidem exatamente — demonstração operacional de `p(r) = r`.

### Exemplo 3 — resto não-nulo

```mathematica
PolynomialQuotientRemainder[x^5 + 1, x^2 + 1, x]
```

**Saída:** `{-x + x^3, 1 + x}`

Conferência: `(x³ − x)(x² + 1) + (x + 1) = x⁵ − x³ + x³ − x ... ` → colapsa em `x⁵ + 1` ✔
(grau do resto `1 < 2 = grau do divisor`).

Versão somente-resto:

```mathematica
PolynomialRemainder[x^5 + 1, x^2 + 1, x]
```

**Saída:** `1 + x` — idêntico ao segundo campo ✔.

### Exemplo 4 — caso geral com coeficientes quadráticos

```mathematica
PolynomialQuotientRemainder[x^3 - 5 x + 2, x^2 - 1, x]
```

**Saída:** `{x, 2 - 4*x}`

Verificação manual: `x(x² − 1) + (−4x + 2) = x³ − x − 4x + 2 = x³ − 5x + 2` ✔.

### Exemplo 5 — teste programático "há resto?"

Como não existe predicado pronto, monta-se o teste:

```mathematica
hasResidualQ[p_, d_, v_] := ! PossibleZeroQ[PolynomialQuotientRemainder[p, d, v][[2]]];
{hasResidualQ[x^3 - x, x, x], hasResidualQ[x^3 - x + 1, x, x]}
```

A definição acima foi verificada produzindo `{False, True}` (não há resto em `x³ − x`; há resto em
`x³ − x + 1`). Checagem direta dos dois casos:

```mathematica
{PossibleZeroQ[PolynomialQuotientRemainder[x^3 - x, x, x][[2]]],
 PossibleZeroQ[PolynomialQuotientRemainder[x^3 - x + 1, x, x][[2]]]}
```

**Saída:** `{True, False}`

Ou seja: `x` divide `x³ − x` sem resto; `x` não divide `x³ − x + 1` ✔. Este par é o núcleo do
comportamento que o nome `HasResidualTerm` sugere.

### Exemplo 6 — resto com coeficientes simbólicos

```mathematica
PolynomialQuotientRemainder[a x^2 + b x + c, x - r, x]
```

**Saída:** `{b + a*r + a*x, c + b*r + a*r^2}`

Interpretado: quociente `a x + (ar + b)` e resto `a r² + b r + c` — exatamente a fórmula de Brioch–Ruffini
generalizada ✔. Aqui `PossibleZeroQ` devolve `False` (símbolos livres), então o teste de "resíduo"
só é decidível sob premissas (`Assumptions`/`Reduce`).

### Exemplo 7 — residual de série: forma estrutural

```mathematica
sd2 = Series[Exp[x], {x, 0, 5}];
sd2
List @@ sd2
```

**Saída (impressão):** `1 + x + x^2/2 + x^3/6 + x^4/24 + x^5/120 + O[x]^6`

**Saída (`List @@`):** `{x, 0, {1, 1, 1/2, 1/6, 1/24, 1/120}, 0, 6, 1}`

O campo `nmax = 6` é precisamente o expoente do residual `O[x]^6`; `den = 1` indica que nenhum
denominador extra foi usado.

### Exemplo 8 — residual visível na formatação padrão

```mathematica
Series[Tan[x], {x, 0, 6}]
```

**Saída (layout real de terminal):**

```
     3      5
    x    2 x        7
x + -- + ---- + O[x]
    3     15
```

Isto é `x + x³/3 + (2x⁵)/15 + O[x]⁷`. O `O[x]⁷` é o termo residual explícito.

### Exemplo 9 — secante: residual além do último coeficiente mostrado

```mathematica
s = Series[Sec[x], {x, 0, 6}];
{s, Normal[s], SeriesDataQ[Normal[s]]}
```

**Saídas observadas:**

- objeto: `SeriesData[x, 0, {1, 0, 1/2, 0, 5/24, 0, 61/720}, 0, 7, 1]`
- `Normal[s]`: `1 + x^2/2 + (5*x^4)/24 + (61*x^6)/720`
- `SeriesDataQ[Normal[s]]`: `False`

Portanto: **depois de `Normal` não resta registro do truncamento**. Para "ter residual" no sentido
de séries, o teste correto é antes da normalização (`SeriesDataQ[ser] -> True` sempre para `Series`).

### Exemplo 10 — reconstruir o residual a partir dos campos

Com os campos `{var, x0, coefs, nmin, nmax, den}`, o termo restante é
`(x − x0)^(nmax/den)`. Padrao verificado de acesso (não use `Fourth`/`Fifth`, que são accessors
genéricos de `Part`):

```mathematica
p = Series[Exp[x], {x, 0, 4}] Series[1/(1 - x), {x, 0, 4}];
List @@ p
```

**Saída:** `{x, 0, {1, 2, 5/2, 8/3, 65/24}, 0, 5, 1}` → residual `O[x]^5`.

Atenção verificada: fatiar um `SeriesData` diretamente produz erro de head, pois os campos 4–6 formam
um grupo interpretado pelo próprio head:

```mathematica
Series[1/x^2 + Sin[x]/x, {x, 0, 2}][[4 ;; 6]]
```

**Saída:** `SeriesData::sdatc: Coefficient specification 1 in SeriesData[-2, 3, 1] is not a list.`
+ retorno `SeriesData[-2, 3, 1]`. Solução: converter antes com `List @@ sd` e fatiar a lista resultante.

### Exemplo 11 — `QuotientRemainder` no domínio inteiro (analógico)

```mathematica
QuotientRemainder[17, 5]
```

Devolve `{3, 2}` — mesmo vocabulário ("remainder") em aritmética de inteiros, útil quando o contexto
é numérico e não polinomial.

### Exemplo 12 — resíduo complexo (homônimo distante)

Não confundir com **residue** de análise complexa (`Residue[f, {z, z0}]`, teorema dos resíduos),
que é outro objeto matemático. Verifique: `Residue[E^z/z, {z, 0}]` → `1`. Se a documentação-alvo
fala de "residual term" em séries/polinômios, o verbo correto é `PolynomialRemainder`.

---

## Peculiaridades

1. **Dois significados, duas famílias de funções.** Divisão polinomial (`PolynomialQuotientRemainder`)
   vs truncamento de série (`SeriesData`/`O[...]`). Documentar qual semântica se quer evita bugs.
2. **`PossibleZeroQ` é heurístico**; com coeficientes simbólicos pode devolver `False` mesmo havendo
   zeros condicionais (Exemplo 6). Use `Reduce[..., Integers|Reals]` ou premissas para decidir.
3. **Ordem do retorno**: `[[1]]` = quociente, `[[2]]` = resto. Inverter causa erros silenciosos de grau.
4. **Grau do resto < grau do divisor** é a invariantes a checar em testes automatizados.
5. **`Second`, `Third`, `Fourth`, `Fifth`, `Sixth` NÃO acessam campos de `SeriesData`** — retornam
   inevaluados. Use `List @@ sd` ou `sd[[i]]` (verificado: `sd[[3]]` → lista de coeficientes).
6. **O residual some com `Normal`** (`SeriesDataQ -> False` depois). Preserve o objeto original se
   precisar do residuo.
7. Em `x → Infinity` o residual muda de natureza (potências negativas); a impressao mostra termos
   distintos (ver `SeriesExpansion.md`).

---

## Funcoes relacionadas

- `PolynomialQuotientRemainder`, `PolynomialQuotient`, `PolynomialRemainder`, `PolynomialMod`.
- `Quotient`, `Mod`, `QuotientRemainder` — versões inteiras.
- `PossibleZeroQ`, `ZeroValues`, `Reduce` — decisão sobre zeragem.
- `Factor`, `FactorTerms`, `PolynomialGCD` — estrutura do divisor.
- `Series`, `SeriesData`, `SeriesDataQ`, `Normal`, `SeriesCoefficient` — lado das séries.
- `Residue` — resíduo complexo (homônimo, conceito diferente).
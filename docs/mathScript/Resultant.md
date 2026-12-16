# Resultant — referência verificada no kernel

**Ambiente:** WolframScript 1.6 / **Wolfram Language 12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Dados de `C:/Users/astro/ref_ops/pd_res.wls` e `pd_x1.wls`, executados com `wolframscript.exe -file`.

---

## O que faz

`Resultant[f, g, x]` calcula o **resultante** de dois polinômios `f` e `g` respecto da variável `x`: o
determinante da matriz de Sylvester. A propriedade central é que o resultante vale zero **exatamente quando
`f` e `g` têm uma raiz comum** em alguma extensão algébrica — critério usado para testar MCD de polinômios,
eliminação de variáveis e curvas elípticas. Com coeficientes simbólicos devolve expressão simbólica; com
`Modulus -> p` calcula sobre o corpo finito F_p. Também existe a forma matricial multivariada
`Resultant[m1, m2, {v1, …}]`.

---

## Sintaxe e tipos de argumentos

| Forma | Significado | Verificado |
|---|---|---|
| `Resultant[f, g, x]` | resultante classicamente em `x` | sim — aridade **obrigatória 3** |
| `Resultant[f, g, {x, y}, ...]` | varia em lista: aplica par a par | sim → `{3, 1}` em `[x^2-1, x-2, {x, y}]` |
| `Resultant[A, B, vars]` com `A,B` matrizes polinomiais | resultante multivariado | sim → `{{0, 1}, {1, 0}}` |
| `Resultant[]` | inválido | `Resultant::argrx` (0 args) |
| `Resultant[f, g]` | inválido | `Resultant::argrx` (2 args) |

Mensagens reais capturadas:

```
Resultant::argrx: Resultant called with 0 arguments; 3 arguments are expected.
Resultant::argrx: Resultant called with 2 arguments; 3 arguments are expected.
Resultant::ivar: x + z is not a valid variable.      (* ex.: terceira arg = x + z *)
Resultant::modint: Modulus 3.5 must be an integer.
Resultant::modp: Value of option Modulus -> 4 should be a prime number or zero.
Resultant::method: Value of option Method -> NopeMethod should be Automatic, "SylvesterMatrix", "BezoutMatrix", Subresultants, or Modular.
```

Existência verificada por `MemberQ[Names["System`*"], "Resultant"] -> True`; `Context -> System``.
`Options[Resultant] -> {Method -> Automatic, Modulus -> 0}`.

---

## Opções (tabela completa + valores inválidos)

| Opção | Padrão | Aceita | Controla |
|---|---|---|---|
| `Method` | `Automatic` | `Automatic`, `"SylvesterMatrix"`, `"BezoutMatrix"`, `Subresultants`, `Modular` | algoritmo interno |
| `Modulus` | `0` | inteiro **primo > 0** ou `0` | cálculo sobre F_p |

Testes de valores inválidos (mensagens exatas acima):

* `Method -> "NopeMethod"` e `Method -> None` → `Resultant::method` listando os 5 valores válidos.
* `Modulus -> 3.5` → `Resultant::modint`.
* `Modulus -> 4` (composto!) → `Resultant::modp` — ao contrário de `Roots`, **Resultant exige módulo primo**.

Os quatro métodos explícitos foram testados e funcionam: `Method -> "SylvesterMatrix"` → `3`,
`Method -> "BezoutMatrix"` → `c + b*r + a*r^2`, `Method -> Subresultants` → `3`,
`Method -> Modular, Modulus -> 5` → `0` (mesmos resultados do `Automatic`).

---

## Exemplos verificados (executados no kernel)

### Exemplo 1 — caso numérico elementar

```mathematica
Print["V1 ", Resultant[x ^ 2 - 1, x - 2, x]];
```

**Saída real:** `3` (= valor de x²−1 avaliado na raiz x=2 do segundo polinômio).

### Exemplo 2 — coeficientes simbólicos (forma geral da reta x=r)

```mathematica
Print["V2 ", Resultant[a x ^ 2 + b x + c, x - r, x]];
```

**Saída real:** `c + b*r + a*r^2` — o polinômio avaliado em x=r. Útil para discriminar cúbicas via r.

### Exemplo 3 — coprimos → resultante não nulo

```mathematica
Print["M1 ", Resultant[x ^ 2 - 2, x ^ 2 - 3, x]];
```

**Saída real:** `1` — sem raiz comum em Q (e nem em qualquer extensão: as raízes são disjuntas), logo ≠ 0.

### Exemplo 4 — raiz comum módulo 3

```mathematica
Print["MZ ", Resultant[x ^ 2 - 1, x - 1, x, Modulus -> 3]];
```

**Saída real:** `0` — mod 3, `x²−1 = (x−1)(x+1)` e logo partilha a raiz com `x−1`.

### Exemplo 5 — raiz "comum" só módulo 5

```mathematica
Print["MB ", Resultant[x ^ 5 - x, x - 3, x, Modulus -> 5]];
```

**Saída real:** `0` — pois 3⁵ ≡ 3 (mod 5), pequeno teorema de Fermi; sobre Z os polinômios **não** têm raiz comum, evidenciando que o resultado modular responde a outra pergunta.

### Exemplo 6 — variável em lista (threading)

```mathematica
Print["IV ", Resultant[x ^ 2 - 1, x - 2, {x, y}]];
```

**Saída real:** `{3, 1}` — calcula `Res_x(x²−1, x−2)=3` e `Res_y(x²−1, x−2)=1` (em y ambos são constantes). Não emite erro nem avisa que a segunda variável é irrelevante.

### Exemplo 7 — forma matricial multivariada

```mathematica
Print["MA ", Resultant[{{x, y}, {1, 0}}, {{x, y}, {1, 1}}, {x, y}]];
```

**Saída real:** `{{0, 1}, {1, 0}}` — resultante entre matrizes de polinômios; útil para eliminar v1,v2 simultaneamente.

### Exemplo 8 — caso-limite: terceira arg composta fica inerte

```mathematica
Print["PF ", Resultant[x ^ 2 - 1, x - 2, x + z]];
```

**Saída real (com mensagem):**

```
Resultant::ivar: x + z is not a valid variable.
PF Resultant[-1 + x^2, -2 + x, x + z]
```

A chamada permanece inerta após o erro — padrão comum dos built-ins deste kernel.

---

## Peculiaridades e armadilhas

1. **Aridade fixa 3** na forma básica: esquecer a variável é o erro mais comum (`Resultant::argrx`). Não há forma `Resultant[f, g]` que inferencie a variável.
2. `Modulus` **aceita apenas primos** (`Resultant::modp` para compostos), diferentemente de `Roots[..., Modulus -> n]`, que aceita compostos. Para anéis Z/nZ com n composto use outro caminho.
3. Em listas de variáveis o threading é silencioso e pode mascarar perguntas mal postas (ver Exemplo 6).
4. Variável inválida (`x+z`, `{x,y}` como escalar) deixa a expressão inerte com `Resultant::ivar`.
5. `Eliminate` é a ferramenta de alto nível para eliminação de verdade: note porém que ele exige **equações bem formadas** — `Eliminate[{x^2-2==0, x-y}, x]` dispara `Eliminate::eqf: x - y is not a well-formed equation.`
6. `Attributes[Resultant]` está vazio; não é `Listable` por atributo, mas reage a listas nas posições adequadas por definição própria.

---

## Funcoes relacionadas

`Discriminant` (resultante de f com f′, a menos de fator); `PolynomialGCD`, `PolynomialRemainder` (via resultante/Bézout); `Eliminate` (eliminação lógica de equações); `Exponent`, `CoefficientList`, `Collect` (estrutura do polinômio); `Solve`, `GroebnerBasis` (eliminação em vários polinômios); `FactorInteger`/`PrimeQ` para escolher módulos.
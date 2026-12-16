# Discriminant — referência verificada no kernel

**Ambiente:** WolframScript 1.6 / **Wolfram Language 12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Dados de `C:/Users/astro/ref_ops/pd_disc.wls` e `pd_x1.wls`, executados com `wolframscript.exe -file`.

---

## O que faz

`Discriminant[poly, x]` devolve o **discriminante** do polinômio em `x`: produto (com sinais) das diferenças
ao quadrado das raízes, equivalente a `Res(f, f′)/lc(f)`. A propriedade decisiva: o discriminante é **zero
exatamente quando o polinômio tem raiz múltipla**; para quadrática `ax²+bx+c` é o famoso `b²−4ac`; para a
cúbica deprimida `x³+px+q` vale `−(4p³+27q²)`, cujo sinal separa casos de uma ou três raízes reais. Sobre
corpo finito F_p (`Modulus -> p`) dá informação sobre a boa redução da curva/polinômio módulo p.

---

## Sintaxe e tipos de argumentos

| Forma | Significado | Verificado |
|---|---|---|
| `Discriminant[poly, x]` | aridade **obrigatória 2** | sim |
| `Discriminant[{p1, p2}, x]` | mapeia elemento a elemento | sim → `{4, -27}` |
| `Discriminant[]` | inválido | `Discriminant::argrx` |
| `Discriminant[poly]` | falta variável | `Discriminant::argr` (fica inerte) |

Mensagens reais capturadas:

```
Discriminant::argrx: Discriminant called with 0 arguments; 2 arguments are expected.
Discriminant::argr: Discriminant called with 1 argument; 2 arguments are expected.
Discriminant::optx: Unknown option Foo in Discriminant[c + b x + x^2, x, Foo -> 1].
Discriminant::modp: Value of option Modulus -> 4 should be a prime number or zero.
Discriminant::modint: Modulus 3.5 must be an integer.
```

Existência: `MemberQ[Names["System`*"], "Discriminant"] -> True`, `Context -> System``.
`Options[Discriminant] -> {Method -> Automatic, Modulus -> 0}`. Não existem opções como
`DiscriminantForm` ou `NoRepeatedFactors` neste build (`optx`).

---

## Opções (tabela completa + valores inválidos)

| Opção | Padrão | Aceita | Controla |
|---|---|---|---|
| `Method` | `Automatic` |aceita `Automatic`; `"SylvesterMatrix"` testado e funciona | algoritmo |
| `Modulus` | `0` | inteiro **primo > 0** ou `0` | corpo F_p |

Testes de valores inválidos (mensagens exatas acima): opção inventada → `optx`; módulo composto `4` → `modp`;
módulo não-inteiro `3.5` → `modint`. Após cada erro a expressão fica **inerta** (não retorna lixo).

Verificação adicional: `Discriminant[x ^ 2 + b x + c, x, Method -> "SylvesterMatrix"]` → `b^2 - 4*c`,
ou seja, o método explícito reproduz o padrão.

---

## Exemplos verificados (executados no kernel)

### Exemplo 1 — quadrática genérica

```mathematica
Print["D1 ", Discriminant[x ^ 2 + b x + c, x]];
```

**Saída real:** `b^2 - 4*c`.

### Exemplo 2 — cúbica deprimida genérica

```mathematica
Print["D2 ", Discriminant[x ^ 3 - a x + b, x]];
```

**Saída real:** `4*a^3 - 27*b^2` — forma canônica usada no estudo da elíptica (note o sinal negativo nos termos quadráticos).

### Exemplo 3 — cúbica com 3 raízes simples inteiras

```mathematica
Print["D3 ", Discriminant[x ^ 3 - 6 x ^ 2 + 11 x - 6, x]];
```

**Saída real:** `4` (polinômio = (x−1)(x−2)(x−3); ∏(ri−rj)² = 4). Não é quadrado perfeito → grupo S3.

### Exemplo 4 — raiz múltipla ⇒ zero

```mathematica
Print["D5 ", Discriminant[x ^ 4 - 4 x ^ 3 + 6 x ^ 2 - 4 x + 1, x]];
```

**Saída real:** `0` — o polinômio é (x−1)⁴; todo expoente ≥ 2 gera discriminante nulo.

### Exemplo 5 — lista (mapeamento)

```mathematica
Print["DL ", Discriminant[{x ^ 2 - 1, x ^ 3 - 1}, x]];
```

**Saída real:** `{4, -27}`.

### Exemplo 6 — modular

```mathematica
Print["DM ", Discriminant[x ^ 3 + x + 1, x, Modulus -> 5]];
```

**Saída real:** `4` — sobre F5 o polinômio tem boa redução (disc ≠ 0 mod 5).

### Exemplo 7 — caso-limite: variável omitida e módulo inválido

```mathematica
Print["DC ", Discriminant[c + b x + x ^ 2]];                    (* argr -> inert *)
Print["MC ", Discriminant[c + b x + x ^ 2, x, Modulus -> 4]];  (* modp -> inert *)
```

**Saída real:** as mensagens citadas na seção Sintaxe; ambas as expressões retornam sem avaliar.

---

### Complemento A — grau 5 irredutível

```mathematica
Print["X1 ", Discriminant[x ^ 5 - x - 1, x]];
```

**Saída real:** `2869` — não é quadrado perfeito, coerente com grupo S5 (verificado antes como irredutível via `IrreduciblePolynomialQ`).

### Complemento B — modular em p = 3 e detecção de raiz dupla via MCD

```mathematica
Print["X2 ", Discriminant[x ^ 2 - 2, x, Modulus -> 3]];
Print["X3 ", PolynomialGCD[x ^ 2 - 4, x ^ 2 - 4 x + 4]];
Print["X4 ", Discriminant[(x - r) ^ 2 (x - s), x]];
```

**Saída real:** `2`, `-2 + x` e `0`. Leitura: mod 3 o discriminante vale 2 ≠ 0 (boa redução); o MCD devolve exatamente o fator repetido (x−2); e um polinômio com raiz dupla simbólica dá discriminante nulo — os dois testes concordam, como a teoria exige.
## Peculiaridades e armadilhas

1. **Aridade 2 fixa.** Sem a variável há mensagem `argr` e retorno inerte; não existe inferência automática de `x`.
2. `Modulus` aceita **apenas primos**, diferente de funções como `Roots`. Composto → `modp`; racional → `modint`.
3. Opção desconhecida dispara `optx` (diferente de `MinimalPolynomial`, onde `Foo -> 1` também falhou mas por outro canal — aqui a mensagem é limpa e localiza a chamada).
4. Graus ≥ 5 aceitos normalmente, mas o valor simbólico cresce rápido; prefira `Modulus` ou `FactorInteger` pós-cálculo para interpretar.
5. Para detectar raiz dupla de `f` de modo direto, o caminho idiomático é combinar com MCD: `PolynomialGCD[f, D[f, x]] ≠ 1`; o discriminante nulo equivale a isso.
6. Retorna inteiros/polinômios canonicamente ordenados (`ExpandAll`-style): espere saídas já expandidas como `4*a^3 - 27*b^2`, não fatoradas. Fatore você mesmo se precisar: `FactorInteger[4] -> {{2,2}}`.

---

## Funcoes relacionadas

`Resultant` (discriminant = ±Res(f,f′)/lc); `D` e `PolynomialGCD` (teste direto de raiz múltipla); `FactorList`, `Factor` (raízes explícitas); `Roots`, `Solve` (raízes exatas); `IrreduciblePolynomialQ` (discriminant ≠ 0 não garante irredutibilidade, mas combina bem com ele); `Exponent`, `Coefficient`.
# Pegadinhas de domínio com argumento composto

O defeito típico é o motor guardar a restrição da **função** (`log` exige argumento `> 0`) mas não propagá-la para o **argumento**. Se `log(x)` recebe a condição `x > 0` por um caminho de código que casa o símbolo `x` literal, `log(x+1)` e `log(−x)` podem passar sem condição alguma. É o padrão SOLV-003 de novo, agora para domínio. Não testei nada no seu código.

**Legenda:** ✅ resultado correto ou condição correta · ❌ deve recusar ou não provar · ⚠️ só vale sob hipótese · ❔ ausência aceitável, valor errado não.

## 1. Domínio da própria expressão (o motor deveria saber)

| # | Expressão | Domínio real | A pegadinha |
|---|---|---|---|
| 1 | `log(x)` | `x > 0` | Linha de base. |
| 2 | `log(x+1)` | `x > −1` | A condição **desloca**. Reportar `x > 0` é ❌. |
| 3 | `log(−x)` | `x < 0` | A condição **inverte**. Reportar `x > 0` é ❌. |
| 4 | `log(2x−6)` | `x > 3` | Coeficiente e deslocamento juntos. |
| 5 | `log(−2x+6)` | `x < 3` | Coeficiente negativo inverte a desigualdade. O erro típico é esquecer de inverter o sentido. |
| 6 | `log(x²)` | `x ≠ 0` | Não é `x > 0`: o argumento é positivo para `x<0` também. |
| 7 | `log(x²+1)` | todo ℝ | Nenhuma restrição. Inventar `x ≠ 0` é ❌. |
| 8 | `log(x²−4)` | `x < −2` ou `x > 2` | Dois intervalos, nem `x ≠ ±2` nem um só. |
| 9 | `log(1−x²)` | `−1 < x < 1` | Parábola invertida. |
| 10 | `log(abs(x))` | `x ≠ 0` | Contraste com o 1. |
| 11 | `log(log(x))` | `x > 1` | **Composição**: `log x > 0` implica `x > 1`. Reportar `x > 0` é ❌. |
| 12 | `log(sin x)` | `sin x > 0` (intervalos periódicos) | Domínio infinito, por intervalos. Aceitável dizer a condição sem enumerar. |
| 13 | `log(x−a)` com `a` simbólico | `x > a` | Parâmetro na fronteira. |
| 14 | `log(a·x)` com `a` simbólico | `a·x > 0` | Depende do **sinal de `a`**. Sem hipótese, não colapsar para `x > 0`. |

## 2. Outras funções com restrição

| # | Expressão | Domínio real | A pegadinha |
|---|---|---|---|
| 15 | `sqrt(x)` | `x ≥ 0` | Note o **≥**, diferente de `log`. |
| 16 | `sqrt(x−1)` | `x ≥ 1` | Desloca. |
| 17 | `sqrt(−x)` | `x ≤ 0` | Inverte. |
| 18 | `1/sqrt(x)` | `x > 0` | Combina as duas: `≥` do radical e `≠ 0` do denominador dão **`>`**. |
| 19 | `1/(x−2)` | `x ≠ 2` | Linha de base de racional. |
| 20 | `1/(x²−1)` | `x ≠ ±1` | Dois pontos. |
| 21 | `1/(x²+1)` | todo ℝ | Nenhum ponto excluído. |
| 22 | `arcsin(x)` | `−1 ≤ x ≤ 1` | Fechado nos dois lados. |
| 23 | `arcsin(2x)` | `−1/2 ≤ x ≤ 1/2` | A escala **encolhe** o intervalo. |
| 24 | `arcsin(x−3)` | `2 ≤ x ≤ 4` | Desloca. |
| 25 | `arccos(1−x)` | `0 ≤ x ≤ 2` | Inverte e desloca. |
| 26 | `arctan(x)` | todo ℝ | Nenhuma restrição. |
| 27 | `tan(x)` | `x ≠ π/2 + kπ` | Infinitos pontos. |
| 28 | `tan(2x)` | `x ≠ π/4 + kπ/2` | O período **muda** com o argumento. Manter `π/2 + kπ` é ❌. |
| 29 | `1/cos(x)` | `x ≠ π/2 + kπ` | Mesmo domínio do 27, por outro caminho. |
| 30 | `x^(1/2)` e `x^(1/3)` | `x ≥ 0` e todo ℝ (raiz real) | Depende da convenção (DEC-04/DEC-10). |
| 31 | `x^x` | `x > 0` | No real, `(−2)^(−2)` existe mas `(−1/2)^(−1/2)` não, então o domínio é só `x > 0`. |
| 32 | `a^x` | `a > 0` | Condição sobre o **parâmetro**, não sobre `x`. |
| 33 | `x^n`, `n` simbólico | `x > 0` em geral | Para `n` inteiro vale todo ℝ (e `x ≠ 0` se `n < 0`). |

## 3. Domínio muda após simplificar, substituir ou derivar

| # | Operação | Esperado | A pegadinha |
|---|---|---|---|
| 34 | `substitute(log(x), x → x+1)` | `log(x+1)` com `x > −1` | A substituição precisa **transportar** a condição. |
| 35 | `substitute(log(x), x → −x)` | `log(−x)` com `x < 0` | Inverte. |
| 36 | `d/dx log(x+1)` | `1/(x+1)` com `x ≠ −1` | A derivada vale em `x > −1`, mas a expressão racional resultante tem domínio **maior** (`x ≠ −1`). O resultado deve avisar que só vale onde a original existe. |
| 37 | `d/dx log(−x)` | `1/x` | **Regra da cadeia com sinal**: `(−1)·1/(−x) = 1/x`. Esquecer o `−1` dá `−1/x`, ❌. |
| 38 | `d/dx log(abs(x))` | `1/x` com `x ≠ 0` | Vale nos dois lados, mesmo `log(x)` só existindo à direita. |
| 39 | `integrate(1/(x+1))` | `log(x+1)` para `x > −1`; `log(abs(x+1))` em geral | Sem hipótese, a forma correta é com `abs`. Publicar `log(x+1)` sem condição é ❌ (família CAL-003). |
| 40 | `integrate(1/x)` | `log(abs(x))` ou `log(x)` com `x > 0` | Comparação com o 39: as duas devem se comportar **do mesmo jeito**. |
| 41 | `integrate(1/(2x+3))` | `(1/2)·log(2x+3)` com `2x+3 > 0` | O fator `1/2` e a condição vêm do mesmo argumento. |
| 42 | `integrate(1/(1−x))` | `−log(1−x)` com `x < 1` | O sinal e a direção da condição. O erro típico é `log(1−x)` sem o menos. |
| 43 | `limit(log(x), x → 0)` bilateral | não existe | Só lateral à direita vale: `−∞`. Contraste com `log(x²)` que dá `−∞` nos dois lados. |
| 44 | `limit(log(x+1), x → −1)` | `−∞` só de `x → −1⁺` | O ponto de fronteira **desloca**. Reutilizar a lógica de `x → 0` literal é o atalho típico. |
| 45 | `integrate_definite(log(x+1), x, −1, 0)` | `−1` | Integrável na fronteira `−1`, que é singularidade logarítmica. O limite inferior **é** o ponto fora do domínio. |
| 46 | `integrate_definite(log(−x), x, −2, −1)` | valor real | Intervalo todo em `x < 0`: correto. Com o intervalo `[−1, 1]` o motor deve recusar. |
| 47 | `series(log(1+x), x, 0, 4)` | `x − x²/2 + x³/3 − x⁴/4` | Série válida **só para `−1 < x ≤ 1`**. Declarar o raio, ou ao menos não avaliar fora. |
| 48 | `series(log(x), x, 0, n)` | ausência | Não há série de Taylor em 0 (já na lista de séries). |

## 4. Equivalência e simplificação (onde a condição some)

| # | Par | Veredito | A pegadinha |
|---|---|---|---|
| 49 | `log(x²) == 2·log(x)` | ❌ sem hipótese; ✅ com `x > 0` | Clássico. Com `x < 0` o lado direito não existe. |
| 50 | `log(x²) == 2·log(abs(x))` | ✅ com `x ≠ 0` | Forma correta. |
| 51 | `log(x·y) == log(x) + log(y)` | ⚠️ `x > 0` e `y > 0` | Basta **uma** das duas ser positiva para o motor atual? A regra da casa diz `positive(b)`, e isso ainda pode estar errado. |
| 52 | `log(x(x+1)) == log(x) + log(x+1)` | ⚠️ `x > 0` | A hipótese do argumento **composto** `x+1 > 0` precisa ser derivada de `x > 0`. |
| 53 | `log(1/x) == −log(x)` | ⚠️ `x > 0` | |
| 54 | `exp(log(x)) == x` | ⚠️ `x > 0` | Não vale para `x ≤ 0`. |
| 55 | `exp(log(x+1)) == x+1` | ⚠️ `x > −1` | Com `positive(x)` declarado, a condição `x+1 > 0` é consequência: o motor deve **inferir**. |
| 56 | `log(exp(x)) == x` | ✅ para `x` real | No complexo, não. |
| 57 | `sqrt(x²) == x` | ⚠️ `x ≥ 0` | Sem hipótese, é `abs(x)`. |
| 58 | `sqrt((x−1)²) == x−1` | ⚠️ `x ≥ 1` | O motor não pode ter só a regra para o símbolo `x` literal. |
| 59 | `sqrt(x)·sqrt(x) == x` | ⚠️ `x ≥ 0` | Para `x < 0` o lado esquerdo não é real. |
| 60 | `sqrt(x−1)·sqrt(x+1) == sqrt(x²−1)` | ⚠️ `x ≥ 1` | Para `x ≤ −1` o lado esquerdo não é real e o direito sim. |
| 61 | `(x−1)/(x−1) == 1` | ⚠️ `x ≠ 1` | D01 com um argumento deslocado. |
| 62 | `(x²−1)/(x−1) == x+1` | ⚠️ `x ≠ 1` | A condição vem do fator **cancelado**, e o resultado não pode vir sem ela (família do `cancel_with_domain`). |
| 63 | `arcsin(sin(x)) == x` | ⚠️ `−π/2 ≤ x ≤ π/2` | Já na lista de pegadinhas. Com `arcsin(sin(2x))` o intervalo muda para `±π/4`. |
| 64 | `tan(arctan(x)) == x` | ✅ incondicional | E `tan(arctan(x+1)) == x+1` também, sem condição. |
| 65 | `sin(arcsin(x)) == x` | ⚠️ `−1 ≤ x ≤ 1` | `sin(arcsin(2x)) == 2x` exige `−1/2 ≤ x ≤ 1/2`. |

## 5. Solve (raiz fora do domínio)

| # | Equação | Esperado | A pegadinha |
|---|---|---|---|
| 66 | `log(x+1) = 0` | `x = 0` | Linha de base. |
| 67 | `log(x) + log(x−2) = log(3)` | só `x = 3` | `x = −1` anula `x² − 2x − 3` mas viola o domínio de `log(x)`. |
| 68 | `log(x+1) + log(x−1) = 0` | só `x = √2` | `x = −√2` satisfaz a equação polinomial mas está fora de `x > 1`. |
| 69 | `log(−x) = 1` | `x = −e` | A raiz é **negativa** e **válida**. Descartar por "log exige positivo" é ❌ (raiz perdida por usar o domínio errado). |
| 70 | `log(x²) = 2` | `x = ±e` | Duas raízes, ambas válidas. Perder a negativa é ❌. |
| 71 | `sqrt(x+2) = x` | só `x = 2` | Domínio e extranha ao mesmo tempo. |
| 72 | `sqrt(2−x) = x` | só `x = 1` | O argumento é invertido. `x = −2` dá `√4 = 2 ≠ −2`. |
| 73 | `1/(x−1) = 1/(x−1)` | todo `x ≠ 1` | A identidade **não** vale em `x = 1`. Responder "todo ℝ" é ❌. |
| 74 | `(x−1)/(x−1) = 1` | todo `x ≠ 1` | Mesma ideia (D01). |
| 75 | `arcsin(2x) = π/2` | ausência (`x = 1/2` pertence ao domínio, e vale) | `arcsin(1) = π/2`, então `x = 1/2` ✅. Esse é o limite do domínio e deve ser **incluído**. |
| 76 | `arcsin(x) = 2` | sem solução | `2` está fora da imagem. |

## 6. Propriedades (rodam sobre qualquer entrada)

| # | Propriedade |
|---|---|
| 77 | **Domínio é invariante sob renomear** a variável. |
| 78 | **Soundness do domínio:** para cada ponto da condição reportada, a expressão é avaliável; para pontos fora, não é (verifique em ≥ 50 pontos racionais exatos). |
| 79 | **Composição:** o domínio de `f(g(x))` é `{x : x ∈ dom g, g(x) ∈ dom f}`. Gerar `g` afins (`a·x + b`, `a` positivo e negativo) e conferir contra a fórmula. |
| 80 | **Simetria:** `dom(log(−x))` é o espelho de `dom(log(x))`. |
| 81 | **Reuso:** a condição obtida por `substitute` coincide com a obtida computando o domínio da expressão resultante diretamente. |

## Como verificar cada linha

- **Teste afim sistemático:** gere `log(a·x + b)` para `a ∈ {−3, −1, 1, 2}` e `b ∈ {−2, 0, 1, 5}`. O domínio esperado é `x > −b/a` se `a > 0` e `x < −b/a` se `a < 0`. Essa tabela de 16 casos pega o erro de sentido e o de deslocamento ao mesmo tempo.
- **Verificador independente:** mpmath avaliando em pontos racionais dentro e fora do domínio declarado. Dentro, a expressão deve ser real; fora, complexa ou indefinida.
- **Mesma lógica, funções diferentes:** repita o teste afim para `sqrt`, `arcsin` e `1/(a·x+b)`. Se só `log` for tratado, é o padrão SOLV-003.
- **O mesmo domínio por rotas diferentes:** `integrate`, `limit`, `solve` e `simplify` devem concordar para o mesmo argumento. Se `solve` descarta `x=−1` em `log(x)` mas a condição em `integrate(1/(x+1))` não aparece, há duas implementações de domínio, o que é risco de divergência.

## O que o resultado deve mostrar (usabilidade)

- A condição é **legível**: `x > −1`, não uma expressão interna do tipo `positive(x+1)` sem tradução.
- A condição chega ao usuário **junto** do resultado, sem ser descartada na passagem entre APIs (o problema F4 que a DEC-05 quer fechar).
- Se o motor não consegue **decidir** o domínio (`log(a·x)` com `a` livre), devolve condição composta (`a·x > 0`) ou ausência, nunca uma suposição.

## Ordem de execução sugerida

1. **Itens 1 a 5 e 15 a 17:** a tabela afim, que revela se o domínio é calculado ou só casado por forma.
2. **Itens 34 a 42:** substituição e cálculo, onde a condição costuma sumir.
3. **Itens 49 a 62:** equivalência, onde o erro é silencioso e vira S1.
4. **Itens 67 a 72:** solve, que fecha a conexão com as raízes estranhas.

Não rodei nenhum item. Os valores são matemática e vale conferir os de `arcsin` e `tan(2x)` antes de virarem golden. Se quiser, gero os 81 em JSON Lines, no formato do `probe.cpp`, com veredito e verificador por linha.
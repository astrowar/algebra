# Catálogo de EDOs Clássicas

**Proveniência:** documento de referência fornecido pelo DONO do projeto em 2026-12-15, transcrito aqui como
material de trabalho para a frente EDO (cards `EDO-006`, `EDO-008`, `EDO-009` em `docs/TODO.md`). Companion do
`docs/catalog_equacoes_especiais.md` (funções especiais); este cobre as famílias **elementares**, resolvidas por
integração, separação, fator integrante e substituições.

Este arquivo é REFERÊNCIA MATEMÁTICA — não é contrato de implementação nem dado de referência (golden); nada aqui
autoriza publicar resultado sem oráculo independente, conforme as regras da casa.

---

## 1. EDOs de primeira ordem

### 1.1. Equação de variáveis separáveis

**Fórmula**

```
dy/dx = f(x)·g(y)
```

**Solução**

```
∫ dy/g(y) = ∫ f(x) dx + C
```

**Propriedades**

- Primeira ordem.
- Não linear em geral.
- Permite separar as variáveis.
- Verificar também soluções constantes provenientes de `g(y) = 0`.

### 1.2. Equação linear de primeira ordem

**Fórmula**

```
y' + P(x)y = Q(x)
```

**Solução**

```
y = e^{-∫Pdx} · [ C + ∫ Q(x) e^{∫Pdx} dx ]
```

**Propriedades**

- Linear.
- Homogênea quando `Q(x) = 0`.
- Resolvida por fator integrante.
- Solução geral com uma constante arbitrária.

### 1.3. Equação exata

**Fórmula**

```
M(x,y) dx + N(x,y) dy = 0
```

Condição de exatidão:

```
∂M/∂y = ∂N/∂x
```

**Solução**

```
F(x,y) = C
```

Onde:

```
F_x = M,   F_y = N
```

**Propriedades**

- Primeira ordem.
- Pode ser não linear.
- Solução implícita.
- Admite fatores integrantes quando não é exata.

### 1.4. Equação de Bernoulli

**Fórmula**

```
y' + P(x)y = Q(x) y^n
```

**Solução**

Utiliza a substituição:

```
z = y^{1-n}
```

Obtendo:

```
z' + (1-n)P(x) z = (1-n)Q(x)
```

**Propriedades**

- Não linear para `n ≠ 0, 1`.
- Redutível a uma EDO linear.
- `n = 0` e `n = 1` são casos lineares.
- Deve-se verificar separadamente soluções eventualmente perdidas pela substituição.

### 1.5. Equação de Riccati

**Fórmula**

```
y' = a(x)y² + b(x)y + c(x)
```

**Solução**

Conhecendo uma solução particular `y_p`, utiliza-se:

```
y = y_p + 1/u
```

Resultando em uma EDO linear para `u`.

**Propriedades**

- Primeira ordem.
- Não linear.
- Pode ser reduzida a uma EDO linear de segunda ordem.
- Sem solução particular conhecida, não existe método elementar universal.

### 1.6. Equação homogênea de primeira ordem

**Fórmula**

```
y' = F(y/x)
```

**Solução**

Substituição:

```
y = v x
y' = v + x v'
```

**Propriedades**

- Primeira ordem.
- Homogênea no sentido de dependência da razão `y/x`.
- Redutível a variáveis separáveis.

### 1.7. Equação de Clairaut

**Fórmula**

```
y = x y' + f(y')
```

**Solução geral**

```
y = C x + f(C)
```

**Propriedades**

- Primeira ordem.
- Não linear na derivada.
- Pode apresentar solução singular.
- Importante para equações diferenciais geométricas.

---

## 2. EDOs lineares de segunda ordem

Esta é uma das classes mais importantes para um solucionador simbólico.

### 2.1. Linear homogênea com coeficientes constantes

**Fórmula**

```
a y'' + b y' + c y = 0
```

**Solução — equação característica**

```
a r² + b r + c = 0
```

Três possibilidades:

- Raízes reais distintas:

  ```
  y = C_1 e^{r_1 x} + C_2 e^{r_2 x}
  ```

- Raízes reais iguais:

  ```
  y = (C_1 + C_2 x) e^{r x}
  ```

- Raízes complexas `r = α ± iβ`:

  ```
  y = e^{αx} (C_1 cos βx + C_2 sin βx)
  ```

**Propriedades**

- Linear e homogênea.
- Coeficientes constantes.
- Solução obtida por equação característica.
- Duas constantes arbitrárias.

### 2.2. Linear não homogênea com coeficientes constantes

**Fórmula**

```
a y'' + b y' + c y = f(x)
```

**Solução**

```
y = y_h + y_p
```

Onde:

- `y_h` — solução homogênea;
- `y_p` — solução particular.

Métodos: coeficientes a determinar; variação dos parâmetros; transformada de Laplace; função de Green.

**Propriedades**

- Linear.
- Não homogênea.
- Solução geral composta pela solução complementar e uma particular.

### 2.3. Equação de Cauchy-Euler

**Fórmula**

```
a x² y'' + b x y' + c y = 0
```

**Solução — usa-se `y = x^m`**

```
a m(m-1) + b m + c = 0
```

**Propriedades**

- Coeficientes variáveis.
- Estrutura especial de potências.
- Pode ser transformada em equação de coeficientes constantes com `t = ln|x|`.
- Raízes complexas geram soluções com seno e cosseno de `ln|x|`.

### 2.4. Equação de Euler-Cauchy não homogênea

**Fórmula**

```
a x² y'' + b x y' + c y = f(x)
```

**Solução**

```
y = y_h + y_p
```

**Propriedades**

- Generalização não homogênea da anterior.
- Pode ser resolvida por variação dos parâmetros ou transformação logarítmica.
- Soluções dependem da forma de `f(x)`.

---

## 3. Métodos gerais para EDOs lineares

Estas não são necessariamente novas famílias de equações, mas métodos que um motor deve reconhecer.

### 3.1. Variação dos parâmetros

Para:

```
y'' + P(x) y' + Q(x) y = R(x)
```

Conhecendo duas soluções homogêneas `y_1, y_2`:

```
y_p = -y_1 ∫ (y_2 R / W) dx + y_2 ∫ (y_1 R / W) dx
```

Onde:

```
W = y_1 y_2' - y_1' y_2
```

### 3.2. Redução de ordem

Se uma solução `y_1` é conhecida:

```
y'' + P(x) y' + Q(x) y = 0
```

Uma segunda solução pode ser obtida por:

```
y_2 = y_1 ∫ e^{-∫P(x)dx} / y_1² dx
```

### 3.3. Transformada de Laplace

```
L{y'}  = s Y(s) - y(0)
L{y''} = s² Y(s) - s y(0) - y'(0)
```

**Propriedades**

- Especialmente útil para problemas de valor inicial.
- Trata condições iniciais diretamente.
- Útil para funções descontínuas e excitações impulsivas.
- Permite resolver EDOs com coeficientes constantes.

---

## 4. EDOs de ordem superior

### 4.1. Linear homogênea com coeficientes constantes

**Fórmula**

```
a_n y^(n) + ⋯ + a_1 y' + a_0 y = 0
```

**Solução — equação característica**

```
a_n r^n + ⋯ + a_1 r + a_0 = 0
```

**Propriedades**

- Solução baseada nas raízes características.
- Raízes repetidas geram fatores `x^k e^{rx}`.
- Raízes complexas geram termos trigonométricos.
- Possui `n` constantes arbitrárias em condições regulares.

### 4.2. Sistemas lineares de EDOs

**Fórmula**

```
x' = A x + f(t)
```

Solução homogênea:

```
x(t) = e^{At} c
```

**Propriedades**

- Sistema de primeira ordem.
- Matriz de coeficientes.
- Solução depende dos autovalores e autovetores.
- Pode ser resolvido por exponencial matricial.

---

## 5. EDOs não lineares comuns

| Tipo | Fórmula | Método |
|---|---|---|
| Separável | `y' = f(x) g(y)` | Separação |
| Bernoulli | `y' + Py = Q y^n` | Substituição |
| Riccati | `y' = ay² + by + c` | Solução particular e linearização |
| Homogênea | `y' = F(y/x)` | `y = vx` |
| Clairaut | `y = x y' + f(y')` | Diferenciação |
| Abel | `y' = a_0 + a_1 y + a_2 y² + a_3 y³` | Casos especiais |
| Emden-Fowler | `y'' + a x^m y^n = 0` | Substituições especiais |

---

## 6. Ordem recomendada para implementar no motor

| Prioridade | Família | Complexidade |
|---|---|---|
| 1 | Separação de variáveis | Baixa |
| 2 | Linear de primeira ordem | Baixa |
| 3 | Homogênea de primeira ordem | Baixa |
| 4 | Exata | Baixa |
| 5 | Bernoulli | Média |
| 6 | Linear de segunda ordem constante | Média |
| 7 | Cauchy-Euler | Média |
| 8 | Linear não homogênea | Média |
| 9 | Riccati | Alta |
| 10 | Clairaut | Média |
| 11 | Ordem superior | Alta |
| 12 | Sistemas lineares | Alta |
| 13 | Abel e outras não lineares | Alta |

---

## 7. Estrutura de dados sugerida

Para cada EDO reconhecida, recomenda-se armazenar:

```
ODE_Type
    name
    order
    linear
    homogeneous
    formula
    conditions
    substitution
    solution_method
    general_solution
    special_cases
    domain_restrictions
```

Observação: a classificação da equação deve ser separada do método de resolução. Uma EDO pode pertencer
simultaneamente a várias categorias, e um mesmo método pode resolver diferentes famílias.

---

## Recomendação do autor do catálogo

Começar pelas sete primeiras famílias de primeira ordem e as duas famílias lineares de segunda ordem com
coeficientes constantes e Cauchy-Euler. Essas classes cobrem uma parcela muito grande dos exercícios clássicos e
fornecem uma base sólida antes de avançar para Bessel, Legendre, Heun e outras funções especiais.

---

## 8. Estado atual da repo (medido em 2026-12-15 contra `480c10f`)

Registro verificado por busca neste repositório, para que a prioridade deste catálogo não seja lida como
inventário existente. Cada linha abaixo é resultado de `grep` sobre `src/**` e `include/**`.

### 8.1. Superfície pública já existente

`enum class OdeClass` (`include/symmath/solver/ode_exact.hpp:30-39`) contém exatamente seis valores:

| Valor | Cobertura do catálogo | Situação medida |
|---|---|---|
| `Unspecified` | detecção automática entre as formas suportadas | presente |
| `DirectIntegrate` | integração direta `y^(n) = f(x)` (EDO-006.1) | presente |
| `Separable` | §§1.1 | **implementada**: despacha para `solve_separable` (`ode_exact.cpp:978`) |
| `FirstOrderLinear` | §1.2 com fator integrante μ=e^{∫p} (EDO-006.3) | **implementada**: comentário e primitivas I=∫p, J=∫q·e^{I} em `:551`–`:561`, família `y = e^{-I}(C#1 + ∫q e^{I})` |
| `ConstantCoefficients` | §§2.1, 2.2, 3.1, 4.1 (EDO-006.4/.5/.6) | presente; inclui `variation_primitives` (:881) consumido em :929 |
| `SpecialODE` | companion de funções especiais (EDO-008) | presente |

### 8.2. Ausências medidas (nomes zero ocorrências em src/include)

| Item do catálogo | Resultado da varredura | Observação honesta |
|---|---|---|
| Bernoulli (§1.4) | **zero ocorrências** em `src/**`+`include/**` como classe de EDO — o único match de "bernoulli" no repo é `src/numeric/sum.cpp:19`, que fala de corretivos de Euler–Maclaurin (GAP declarado), nada a ver | ausência total |
| Riccati (§1.5) | zero ocorrências | ausência total |
| Clairaut (§1.7) | zero ocorrências | ausência total |
| Abel (§5) / Emden-Fowler (§5) | zero ocorrências | ausência total |
| Exata `M dx + N dy` (§1.3) | zero ocorrências como família pública; machinery vizinho pronto (parciais BUG-05c, ∫ com parâmetro simbólico provado) | ausência da classe, não das peças |
| Cauchy-Euler / Euler (§2.3, §2.4) | zero ocorrências como classe de EDO (matches de "cauchy"/"euler" existem em integração numérica e somas, fora do solver) | ausência total |
| Transformada de Laplace (§3.3) | zero ocorrências | ausência total |
| Função de Green (§2.2) | zero ocorrências | ausência total |
| Variacão de ordem ≥3 (§4.1) | gate `NotSupported` **declarado e honesto** em `:814-815`, removível; prova de resíduo multi-ordem já genérica (:907-916) | única classe com gate aberto e machinery parcial |

Rótulo de alcance: esta é **busca por termos nominais**, não prova de inexistência semântica — uma família
poderia existir sob outro vocabulário. Onde a afirmação é forte, ela vem com file:line do dispatch ou do gate.

### 8.3. Consequências operacionais registradas

1. As prioridades 1, 2 e 6 deste catálogo (separáveis, linear de primeira ordem, linear de segunda ordem com
   coeficientes constantes) estão **já implementadas**; a fila real começa na prioridade 3 e adiante.
2. Bernoulli, Riccati, Clairaut, Euler-Cauchy, Exata e ordem ≥3 exigem decisão de escopo antes de código — enum
   novo em header público é território HIGH pela §4.3 da missão e carrega pin atômico de superfície + regen no
   MESMO commit (precedentes DEC-35/Bug-05/BUG-07). Ordem ≥3 é a exceção: remove só um gate, sem superfície nova.
3. A observação do §7 (classificação separada do método) casa com o desenho existente: `OdeClass` nomeia a forma
   e o dispatcher escolhe o método; qualquer evolução deve preservar essa separação em vez de codificar método na
   enumeração.
4. Os campos sugeridos (`conditions`, `domain_restrictions`, `special_cases`) têm correspondência direta no canal
   de hipóteses da casa: condição matemática viaja declarada e verificável (padrão DEC-32/DEC-36), nunca como
   comentário solto. Publicar "solução polinomial" ou "válid@ em ℝ" sob condição de parâmetro não verificada seria
   claim maior que a prova.

Nenhuma regra da casa é alterada por este documento. Toda publicação requer oráculo independente com esperados
calculados à parte, recusa nomeada permanece contrato, e dado de referência continua intocável.
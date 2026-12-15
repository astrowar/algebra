# Catálogo de Equações Diferenciais e Funções Especiais

Versão: 1.0
Objetivo: Referência matemática para reconhecimento e resolução simbólica de equações diferenciais ordinárias (EDOs).

**Proveniência:** documento de referência fornecido pelo DONO do projeto em 2026-12-15, transcrito aqui
como material de trabalho para a frente EDO-009 (`docs/TODO.md §2`) e o design doc `tmp/orch-design/design_edo009.md`.
Este arquivo é REFERÊNCIA MATEMÁTICA — não é contrato de implementação nem dado de referência (golden); nada aqui
autoriza publicar resultado sem oráculo independente, conforme as regras da casa.

Cada família contém:

- **Fórmula:** Forma canônica da equação diferencial.
- **Solução:** Solução geral ou solução especial.
- **Propriedades:** Condições dos parâmetros, características e relações matemáticas importantes.

---

## 1. Polinômios ortogonais

### 1.1. Equação de Legendre

**Fórmula**

```
(1-x^2)y'' - 2xy' + n(n+1)y = 0
```

**Solução**

```
y = C_1 P_n(x) + C_2 Q_n(x)
```

Onde:

- `P_n(x)` — polinômio de Legendre.
- `Q_n(x)` — função de Legendre de segunda espécie.

**Propriedades**

- Parâmetro: `n`.
- Para `n = 0, 1, 2, …`, `P_n(x)` é um polinômio.
- Domínio usual: `[-1, 1]`.
- Ortogonalidade:

  ```
  ∫_{-1}^{1} P_n(x) P_m(x) dx = 0    (n ≠ m)
  ```

- Paridade:

  ```
  P_n(-x) = (-1)^n P_n(x)
  ```

### 1.2. Equação de Hermite

**Fórmula**

```
y'' - 2xy' + 2ny = 0
```

**Solução**

```
y = C_1 H_n(x) + C_2 y_2(x)
```

Onde `H_n(x)` é o polinômio de Hermite.

**Propriedades**

- Parâmetro: `n`.
- Para `n = 0, 1, 2, …`, existe solução polinomial.
- Ortogonalidade com peso `e^{-x^2}`:

  ```
  ∫_{-∞}^{∞} e^{-x^2} H_n(x) H_m(x) dx = 0    (n ≠ m)
  ```

- Paridade:

  ```
  H_n(-x) = (-1)^n H_n(x)
  ```

- Relação de recorrência:

  ```
  H_{n+1}(x) = 2x H_n(x) - 2n H_{n-1}(x)
  ```

### 1.3. Equação de Laguerre

**Fórmula**

```
x y'' + (1-x) y' + n y = 0
```

**Solução**

```
y = C_1 L_n(x) + C_2 y_2(x)
```

Onde `L_n(x)` é o polinômio de Laguerre.

**Propriedades**

- Parâmetro: `n`.
- Para `n = 0, 1, 2, …`, existe solução polinomial.
- Domínio usual: `x ≥ 0`.
- Ortogonalidade:

  ```
  ∫_0^∞ e^{-x} L_n(x) L_m(x) dx = 0    (n ≠ m)
  ```

- Relação de recorrência:

  ```
  (n+1) L_{n+1}(x) = (2n+1-x) L_n(x) - n L_{n-1}(x)
  ```

### 1.4. Equação de Laguerre associado

**Fórmula**

```
x y'' + (α+1-x) y' + n y = 0
```

**Solução**

```
y = C_1 L_n^{(α)}(x) + C_2 y_2(x)
```

**Propriedades**

- Parâmetros: `n, α`.
- Para `n = 0, 1, 2, …`, existe solução polinomial.
- Em geral, `α > -1` para a ortogonalidade usual.
- Peso:

  ```
  w(x) = x^α e^{-x}
  ```

- Ortogonalidade:

  ```
  ∫_0^∞ x^α e^{-x} L_n^{(α)}(x) L_m^{(α)}(x) dx = 0    (n ≠ m)
  ```

### 1.5. Equação de Chebyshev

**Fórmula**

```
(1-x^2) y'' - x y' + n^2 y = 0
```

**Solução**

```
y = C_1 T_n(x) + C_2 y_2(x)
```

Onde `T_n(x)` é o polinômio de Chebyshev de primeira espécie.

**Propriedades**

- Parâmetro: `n`.
- Para `n = 0, 1, 2, …`, existe solução polinomial.
- Definição:

  ```
  T_n(x) = cos(n arccos x)
  ```

- Domínio usual: `[-1, 1]`.
- Ortogonalidade com peso:

  ```
  w(x) = 1/sqrt(1-x^2)
  ```

- Relação de recorrência:

  ```
  T_{n+1}(x) = 2x T_n(x) - T_{n-1}(x)
  ```

### 1.6. Equação de Jacobi

**Fórmula**

```
(1-x^2) y'' + [β - α - (α+β+2)x] y' + n(n+α+β+1) y = 0
```

**Solução**

```
y = P_n^{(α,β)}(x)
```

A solução geral da EDO também admite uma segunda solução linearmente independente.

**Propriedades**

- Parâmetros: `n, α, β`.
- Para `n = 0, 1, 2, …`, existe solução polinomial.
- Condição usual de ortogonalidade: `α > -1`, `β > -1`.
- Peso:

  ```
  w(x) = (1-x)^α (1+x)^β
  ```

- Domínio usual: `[-1, 1]`.
- Casos particulares:
  - Legendre: `α = β = 0`;
  - Gegenbauer: `α = β = λ − 1/2`;
  - Chebyshev: parâmetros particulares de Jacobi, por limite e normalização.

---

## 2. Funções cilíndricas

### 2.1. Equação de Bessel

**Fórmula**

```
x^2 y'' + x y' + (x^2 - ν^2) y = 0
```

**Solução**

```
y = C_1 J_ν(x) + C_2 Y_ν(x)
```

Onde:

- `J_ν(x)` — função de Bessel de primeira espécie.
- `Y_ν(x)` — função de Bessel de segunda espécie.

**Propriedades**

- Parâmetro: ordem `ν`.
- Para ordem inteira, `J_n(x)` e `Y_n(x)` são soluções independentes.
- `x = 0` é ponto singular regular.
- Para `x` real positivo, as soluções são oscilatórias.
- Relação de recorrência:

  ```
  J_{ν-1}(x) + J_{ν+1}(x) = (2ν/x) J_ν(x)
  ```

- Wronskiano:

  ```
  W[J_ν, Y_ν] = 2/(π x)
  ```

### 2.2. Equação de Bessel modificada

**Fórmula**

```
x^2 y'' + x y' - (x^2 + ν^2) y = 0
```

**Solução**

```
y = C_1 I_ν(x) + C_2 K_ν(x)
```

Onde:

- `I_ν(x)` — Bessel modificada de primeira espécie.
- `K_ν(x)` — Bessel modificada de segunda espécie.

**Propriedades**

- Parâmetro: ordem `ν`.
- `I_ν(x)` apresenta crescimento exponencial para `x` positivo grande.
- `K_ν(x)` apresenta decaimento exponencial para `x` positivo grande.
- Aplicações em problemas de difusão, calor e geometria cilíndrica.

---

## 3. Funções especiais adicionais

### 3.1. Equação de Airy

**Fórmula**

```
y'' - x y = 0
```

**Solução**

```
y = C_1 Ai(x) + C_2 Bi(x)
```

**Propriedades**

- Não possui parâmetro livre.
- Duas soluções linearmente independentes.
- As funções apresentam comportamentos assintóticos distintos.
- Aplicações em óptica, mecânica quântica e aproximações assintóticas.

### 3.2. Equação hipergeométrica de Gauss

**Fórmula**

```
x(1-x) y'' + [c - (a+b+1)x] y' - a b y = 0
```

**Solução**

```
y = C_1 · ₂F₁(a, b; c; x)
  + C_2 · x^{1-c} ₂F₁(a-c+1, b-c+1; 2-c; x)
```

Esta expressão corresponde ao caso genérico, com parâmetros não degenerados.

**Propriedades**

- Parâmetros: `a, b, c`.
- Pontos singulares regulares: `0, 1, ∞`.
- Se `a` ou `b` for inteiro não positivo, a série pode terminar e gerar um polinômio.
- Diversas equações clássicas podem ser reduzidas a essa forma.
- Convergência da série em `|x| < 1`.

### 3.3. Equação hipergeométrica confluente (Kummer)

**Fórmula**

```
x y'' + (b-x) y' - a y = 0
```

**Solução**

```
y = C_1 M(a, b, x) + C_2 U(a, b, x)
```

Onde:

- `M(a, b, x) = ₁F₁(a; b; x)`.
- `U(a, b, x)` — solução confluente de segunda espécie.

**Propriedades**

- Parâmetros: `a, b`.
- Se `a = -n`, com `n` inteiro não negativo, a solução `M` pode ser um polinômio.
- Relaciona-se aos polinômios de Laguerre.
- Ponto singular regular em `x = 0`.
- Ponto singular irregular em `x = ∞`.

---

## 4. Observações gerais para reconhecimento simbólico

### 4.1. Ordem das equações

Todas as equações deste catálogo são de segunda ordem e lineares.

Forma geral:

```
a_2(x) y'' + a_1(x) y' + a_0(x) y = 0
```

### 4.2. Identificação dos parâmetros

O motor deverá identificar:

- Coeficientes de `y''`, `y'` e `y`;
- Parâmetros livres;
- Singularidades regulares e irregulares;
- Transformações de variável necessárias;
- Condições de existência de soluções polinomiais.

### 4.3. Solução geral versus solução polinomial

É importante distinguir:

1. **Solução geral** — combinação de duas soluções linearmente independentes;
2. **Solução especial** — uma solução particular associada a uma função especial;
3. **Solução polinomial** — ocorre somente sob determinadas condições dos parâmetros.

Por exemplo, a equação de Legendre possui uma solução polinomial quando `n` é inteiro não negativo, mas sua
solução geral não é necessariamente polinomial.

Esta distinção importa diretamente para as regras da casa: publicar "solução polinomial" sob condição de
parâmetro não verificada seria claim maior que a prova (classe S2 de overclaim), e a condição precisa viajar no
canal de hipóteses como qualquer outra (`positive`, `integer`, declarado pelo chamador).

### 4.4. Prioridade de implementação

Ordem recomendada:

1. Legendre;
2. Hermite;
3. Laguerre;
4. Chebyshev;
5. Jacobi;
6. Bessel;
7. Bessel modificada;
8. Airy;
9. Hipergeométrica de Gauss;
10. Hipergeométrica confluente.

Objetivo final: permitir que o solucionador identifique uma EDO pela sua estrutura algébrica, determine os
parâmetros e apresente a solução usando a notação convencional das funções especiais.

Esse primeiro catálogo já pode servir como base para o reconhecimento de padrões do motor. Uma próxima evolução
importante será acrescentar, para cada família, as regras de transformação para a forma canônica, permitindo
reconhecer equações equivalentes mesmo quando os coeficientes não aparecem na forma padrão.

---

## 5. Estado atual da repo (medido em 2026-12-15 contra `c99c799`)

Registro verificado por busca neste repositório, para que o catálogo não seja lido como inventário existente:

| Item | Situação medida |
|---|---|
| Enum público `SpecialFunction` | existe em `include/symmath/solver/ode_exact.hpp:102` com exatamente `None, BesselJ, BesselY, ModifiedBesselI, ModifiedBesselK` — quatro famílias cilíndricas do catálogo §§2.1–2.2 já têm nome público |
| API relacionada | `special_function_name` (:104, diagnóstico), `special_function(kind, order, …)` (:107), `special_function_kind(expr)` (:110, devolve `None` se não é) |
| Legendre / Hermite / Laguerre / Chebyshev / Jacobi / Airy / hipergeométrica | **nenhuma ocorrência** desses nomes em `src/**` nem `include/**` (varredura `grep -rln` sobre os termos) ⇒ ausência total hoje, não partial |
| Card correspondente no TODO | **EDO-009** (`docs/TODO.md §2`) agrega as classes simbólicas adicionais pós-núcleo e exige decisão de escopo antes de implementação |
| Design doc aberto | `tmp/orch-design/design_edo009.md` — inventário medido file:line, custo por classe, ordem de fatiamento recomendada e perguntas para arbitragem |

Consequência operacional: as famílias §§1.x (polinômios ortogonais), 3.1 (Airy) e 3.2–3.3 (hipergeométricas)
exigem superfície pública nova (valores de enum) — território HIGH pela §4.3 da missão, portanto card +
arbitragem antes de código. As cilíndricas (§§2.1–2.2) já têm enum landed, logo aí a lacuna é de RECONHECIMENTO
da equação e de publicação condicionada a parâmetro, não de nomes ausentes.

Nenhuma regra da casa é alterada por este documento: ausência sobre chute permanece, recusa nomeada é contrato,
dado de referência continua intocável, e toda publicação requer oráculo independente com esperados calculados
à parte.
# Workflow REPL: gravidade de um disco uniforme em coordenadas cilíndricas

Script executável: `gravidade_disco_cilindrico.repl` (o REPL não tem comentários
`#` — cada linha é um comando; a explicação mora aqui). Execute com:

```sh
./ui/build-adapter/smu_adapter --script docs/workflows/gravidade_disco_cilindrico.repl
```

## Física

Disco de raio `R` e densidade superficial uniforme `sigma` (massa
`M = pi·R²·sigma`). Ponto de campo no **eixo** (`r = 0`), altura `z > 0`.
Por simetria axial, `g_r = 0` no eixo; calcula-se `g_z(z)` somando anéis
concêntricos. Um anel de raio `rho` e largura `drho` tem massa
`dm = 2·pi·sigma·rho·drho` e contribui, no eixo,

```
dg_z = G·dm·z / (rho² + z²)^(3/2) = 2·pi·G·sigma · z · rho·drho / (rho²+z²)^(3/2)
```

Integrando `rho` de `0` a `R`:

```
g_z(z) = 2·pi·G·sigma · z · [ 1/z − 1/sqrt(R² + z²) ]
       = 2·pi·G·sigma · (1 − z/sqrt(R² + z²))
```

## Passo a passo no REPL

1. **Primitiva do anel via `dsolve`** (classe `direct`, primitiva do integrando
   em `rho`):

   ```
   dsolve(D(F, rho) == rho/(rho^2+z^2)^(3/2), F)
   → -(rho^2+z^2)^(-1/2) + C1
   ```

   Nota: sem o 3º argumento, o `dsolve` extrai a variável do primeiro `D(...)`
   (bug corrigido nesta rodada: antes publicava a família em `x`).

2. **Verificação da primitiva** por derivação, com oráculo numérico
   (`rho=2`, `z=3`): derivada da primitiva e integrando valem o mesmo número.

   ```
   numv(substitute(substitute(diff(-(rho^2+z^2)^(-1/2), rho), rho, 2), z, 3)) → ~0.042669
   numv(substitute(substitute(rho/(rho^2+z^2)^(3/2), rho, 2), z, 3))          → ~0.042669
   ```

3. **Integral definida** (o fator `2·pi·G·sigma·z` entra na montagem da forma
   fechada acima):

   ```
   intg(rho/(rho^2+z^2)^(3/2), rho, 0, R)
   → -(R^2+z^2)^(-1/2) + (z^2)^(-1/2)   [= 1/z − 1/sqrt(R²+z²), p/ z > 0]
   ```

   Campo próximo (`z → 0`): folha infinita, `g_z → 2·pi·G·sigma` (constante):

   ```
   lim(1 - z/(R^2+z^2)^(1/2), z, 0) → 1
   ```

4. **Campo distante — comparação com a gravidade pontual.** Com
   `M = pi·R²·sigma`, a razão é

   ```
   g_z / (G·M/z²) = (2·z²/R²)·(1 − z/sqrt(R²+z²))
   ```

   Substituindo `epsilon = R/z`, a razão vira
   `(2/epsilon²)·(1 − 1/sqrt(1+epsilon²))`, e o limite `epsilon → 0` é
   `2 · 1/2 = 1` (o motor resolve o limite em `epsilon`, não diretamente em
   `z → ∞`):

   ```
   lim((1 - 1/sqrt(1+u^2))/u^2, u, 0) → 1/2
   ```

   Tabela numérica (`R = 1`), razão `g_z/(GM/z²)`:

   | `z/R` | 1 | 2 | 5 | 10 | 100 |
   |---|---|---|---|---|---|
   | razão | 0.5858 | 0.8446 | 0.9710 | 0.9926 | 0.9999 |

   Expansão do campo distante (correção de ordem `(R/z)²`):

   ```
   taylor(1/sqrt(1+u^2), u, 0, 4) → 1 − 1/2·u² + O(u⁴)
   ```

   logo `g_z = (GM/z²)·(1 − (1/4)·(R/z)² + …)` — o disco vira massa pontual
   quando `z >> R`, com correção quadrática no raio do disco.

## Limites honestos

- Off-axis (`r ≠ 0`) o campo exige integrais elípticas — fora do vocabulário
  do motor; o workflow cobre o eixo, onde `g_r = 0` por simetria.
- `eq` não decide a identidade da derivada simbolicamente; a verificação usa
  instanciação numérica (oráculo independente), como manda a disciplina da
  casa.
- `dsolve` em forma de equação só cobre classes linear/direta/constcoef
  (separável/homogênea exigem a forma por-classe `dsolve(separable, ...)`).

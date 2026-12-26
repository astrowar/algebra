# Bug: abort em `residual_is_zero` — `full_simplify` sobre resultado nulo de `complex_expand`

**Status:** corrigido (guarda de nulo em `src/solver/ode_exact.cpp:619`).
**Achado em:** 2026-12-26, durante o fechamento do gap D28 (par conjugado complexo em
cúbicas de raiz única real), ao verificar `dsolve(D(y,x,3)+D(y,x,2)+2*D(y,x)+y==0,y)`
(raízes `-1/3 + ∛A`, `-(u+v)/2 - 1/3 ± i·√3/2·(u-v)` com `A, B` irracionais).
**Severidade:** crash do processo (SIGABRT), não resposta errada. Nenhum resultado
incorreto foi publicado — o abort é um encerramento sem retorno.

---

## 1. Sintoma

Ao resolver a EDO homogênea de coeficientes constantes

```
y''' + y'' + 2y' + y = 0      (característica r³ + r² + 2r + 1)
```

o processo terminava com `Aborted` (rc 134) em vez de publicar a família ou recusar
honestamente. O caminho de execução até o crash:

```
ode_solve_exact → solve_constant_coefficients → build_homogeneous_basis
  (sucesso: base de 3 membros, ok=1)
  → publish_basis → constant_coeffs_residual_proven
    → nth_derivative(família, 0..3)        (todas OK)
    → residual_is_zero(resíduo)            ← abort aqui
```

O abort ocorria **sempre** para famílias cuja base usa raízes de Cardano com cubos
irracionais (`∛(-11/54 ± √69/18)`), e **nunca** para bases com partes racionais
(`y'''+y''+y'+y=0`, raízes `-1, ±i`) — que passam pela mesma prova sem truncar.

---

## 2. Causa raiz

### 2.1 O contrato de `complex_expand`

`complex_expand` (`src/algebra/complex.cpp:464`) é um passe de expansão sobre um
orçamento e uma profundidade máxima (`ctx.budget`, `ctx.depth >= 128`). Quando o
percurso é truncado, ele **devolve `Expression()` nulo** — ausência honesta, nunca
forma parcial:

```cpp
Expression walk(const Expression& expression, WalkCtx& ctx) {
  if (ctx.budget-- == 0 || ctx.depth >= 128) {
    ctx.truncated = true;
    return expression;
  }
  ...
}
Expression complex_expand(const Expression& expression) {
  WalkCtx ctx{};
  const Expression expanded = walk(expression, ctx);
  return ctx.truncated ? Expression() : expanded;   // [COR-02] truncado => ausência
}
```

O resíduo da família com raízes de Cardano contém `exp(αx)·cos(βx)` e
`exp(αx)·sin(βx)` com `α, β` lineares em `u = ∛A`, `v = ∛B` (radicandos com
`√69`). A expansão desses termos estoura o teto de profundidade/orçamento, e
`complex_expand` devolve **nulo**.

### 2.2 O chamador sem guarda

`residual_is_zero` (`src/solver/ode_exact.cpp`, antes da correção) consumia o
resultado sem testar nulidade:

```cpp
const Expression expanded = complex_expand(simplified);
if (!expr_equal(expanded, simplified)) {          // expanded == null: expr_equal é false
  if (residual_candidate_zero(full_simplify(expanded)) ||   // ← full_simplify(nulo)
      residual_candidate_zero(normalize_powers(expanded)))
    return true;
}
return residual_oracle_zero(simplified);
```

`full_simplify` chama `simplify_recursive`, que acessa `expression.type()` no nó
nulo. `Expression::type()` sobre `Expression` nula é uma **invariante de
programação quebrada** e chama `reject()` (`include/symmath/core/trap.hpp`):

```cpp
[[noreturn]] void reject(const char* context);   // padrão: std::abort()
```

Mensagem medída (com `SYMMATH_TRAP` instrumentado temporariamente):

```
TRAP kind=0 context=Expression: type() sobre Expression nula (propagacao proibida)
```

Ou seja: um resultado de *ausência* (truncamento legítimo de `complex_expand`)
era tratado como se fosse uma expressão válida, e a camada de invariantes
encerrava o processo em vez de devolver `false` (ausência honesta).

### 2.3 Por que só agora

O bug é **latente desde sempre**, mas só se manifestava quando um resíduo de
família atingia o teto de `complex_expand` *e* a prova de resíduo era exigida.
Antes do fechamento do D28 (commit `fdfb2257`), cúbicas com par conjugado
irracional caíam em `<resource-limit>` na construção da base — nunca chegavam a
`publish_basis`. Ao publicar o par conjugado via `cubic_roots_one_real` (ω sobre
os termos de Cardano), a base passou a ser construída e a prova de resíduo a ser
tentada — expondo o caminho sem guarda.

---

## 3. Correção

Guarda de nulidade antes do consumo, no mesmo padrão do resto do arquivo:

```cpp
const Expression expanded = complex_expand(simplified);
// complex_expand devolve NULO em truncamento (orçamento/profundidade): chamar
// full_simplify(nulo) aborta por type() sobre Expression nula (medido no resíduo
// da família com raízes de Cardano, onde a expansão trunca).
if (!expanded.is_null() && !expr_equal(expanded, simplified)) {
  if (residual_candidate_zero(full_simplify(expanded)) ||
      residual_candidate_zero(normalize_powers(expanded)))
    return true;
}
return residual_oracle_zero(simplified);
```

Com a guarda, o caso degenera para a última camada (`residual_oracle_zero`),
que devolve `false` honestamente — a família é recusada com `<resource-limit>`
em vez de abortar. O abort desapareceu (verificado: o probe completa sem
SIGABRT e devolve `failure=3`).

> A correção é de *segurança*, não de capacidade: ela impede o crash, mas não
> faz a prova da família fechar (ver §5).

---

## 4. Contexto: o gap D28 e as camadas de prova

O fechamento do D28 adicionou `cubic_roots_one_real`
(`src/solver/cardano_detail.cpp`), que constrói o par conjugado a partir dos
mesmos dois termos de raiz cúbica `u, v` da raiz real:

```
t₁ = u + v
t₂ = ω·u + ω²·v        ω = e^{2πi/3} = -1/2 + i·√3/2
t₃ = ω²·u + ω·v
```

e `cardano_root_verified` (`src/solver/ode_exact.cpp`), que verifica cada raiz
pelas identidades de construção (`A + B = -q`, `A·B = -p³/27`, casa estrutural
com as três formas canônicas). Com isso, `build_homogeneous_basis` passou a
construir bases de cúbicas com par conjugado irracional — e a prova da família
em `constant_coeffs_residual_proven` passou a ser exercida nesses casos.

A prova de resíduo da família diferencia a família completa e exige que
`Σ p_k·y^(k)` canonicalize em zero. Com `α, β` lineares em `u, v`, a redução
precisa do anel de Cardano `Q(u, v, √3, I)` com `u³ = A`, `v³ = B`, `uv = -p/3`.
As camadas existentes (`full_simplify`, `expand`, `combined_coefficients_vanish`,
`radical_forms_equal`) não reduzem esse anel: tratam `∛A`, `∛B` como átomos
opacos e não aplicam `u³ → A`, `v³ → B`, `uv → -p/3`.

---

## 5. Estado atual (pós-correção)

| Caso | Estado |
|---|---|
| `y''' - y = 0` (par `-1/2 ± i√3/2`, racional) | ✔ resolve com resíduo provado |
| `y''' + 2y'' + 2y' + y = 0` (par `-1/2 ± i√3/2`) | ✔ resolve com resíduo provado |
| `y''' + y'' + 2y' + y = 0` (par com cubos irracionais) | ⚠️ base construída, prova da família **não fecha** → `<resource-limit>` honesto (sem crash) |
| Quárticas em forma trigonométrica (`y'''' + 8y''' + 12y'' + 4y' = 0`) | ⚠️ `solve()` completo (4 raízes), prova da família não fecha → `<resource-limit>` honesto |

Um provador dedicado no anel de Cardano (`cardano_residual_is_zero`) foi
implementado para o caso irracional, mas ainda não fecha todos os grupos de
coeficientes da redução (termos `u²`, `v²` residuais que exigem a redução
completa do anel, incluindo a relação entre `u²` e `v²` via `t₁ = u + v`).
Ele está ligado em `constant_coeffs_residual_proven` e não altera nenhum
resultado publicado — quando falha, a recusa honesta permanece.

---

## 6. Lição

Chamadores de funções que devolvem nulo por truncamento/orçamento
(`complex_expand`, e por analogia qualquer passe com `WalkCtx`) **precisam**
testar `is_null()` antes de consumir o resultado. O padrão seguro já existe em
outros sítios (`expand` é testado com `!expanded.is_null()` em
`constant_coeffs_residual_proven`); o caminho de `complex_expand` em
`residual_is_zero` era a exceção. A suíte de testes não cobria esse caminho
porque nenhuma família chegava a `publish_basis` com resíduo truncante até o
fechamento do D28 — cobertura de *camada* (prova de resíduo com raízes de
Cardano irracionais) estava ausente, não a de operação.

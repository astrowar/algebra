# Achados: função de Lambert W e auditoria de recusas

Documento de aprendizado para tarefas futuras. Registra o que foi implementado,
o que era bug disfarçado de recusa, e os padrões recorrentes que devem ser
checados primeiro em problemas parecidos. Commits: `e2380bd7` (W principal +
solve), `7f234607` (numérico W_0), `4f5eb0a0` (W_−1 + primitiva),
`e46f9b4b` (dois ramos sob Complex), `87c4fde4` + `c37142d2` (identidade
própria alargada).

## 1. O que o W resolveu

- `solve(log(x) == (x+1)/(e+1), x)` — antes: `<transcendental_unsolved>`.
  Agora: dois ramos reais em forma `W`/`Wm1` (status `Unknown`, réplicas
  complexas infinitas fora). A raiz `W_0` avalia numericamente para `e`;
  a raiz `W_−1` para `≈ 4.937793`.
- Catálogo: `FnKind::LambertW` / `LambertWm1` (append-only), nome `W`/`Wm1`
  no parser do adapter, `DerivShape::LambertW`
  (`W'(u) = W(u)/(u(1+W(u)))·u'`, vale nos dois ramos — o builder usa o
  kind do próprio spec, não fixado).
- Numérico (`fn_double`): Newton-Raphson em `w·e^w − x`, com salvaguardas
  do motor — domínio `x ≥ −1/e` (`W_−1`: `[−1/e, 0)`), chute inicial robusto,
  teto de 100 iterações + checagem de passo **e** de resíduo, não-convergência
  → `DomainError` (nunca NaN vazando).
- Primitiva: `row_lambert` — `∫W(u)du = (u/W(u))·(W(u)² − W(u) + 1)` para
  `u` afim. A forma `u/W` (equivalente a `e^W·(…)`) é a que o oráculo
  `verified_primitive` verifica só com a regra de derivada — a forma `e^W`
  exigiria a identidade `W·e^W = u` na camada canônica.

## 2. Por que a primeira solução não sai como `e` (caso aberto)

`solve(log(x) == (x+1)/(e+1))` retorna `-W(-(e+1)^(-1) * exp((e+1)^(-1))) * (e+1)`,
que **é** `e` — mas a dobra simbólica não dispara por dois motivos:

1. **O pré-imagem não é visível na fatoração.** O argumento é
   `-(e+1)^(-1)·exp((e+1)^(-1))`; a pré-imagem é `w = -e/(e+1)`, expressão
   diferente dos dois fatores. Nenhum casamento estrutural `u·e^u` a vê.
2. **A guarda de faixa é indecidível localmente.** Dobre-se só quando
   `u ≥ -1` (W_0) / `u ≤ -1` (W_−1) é decidível: `u` racional literal
   (aritmética exata) ou `finite_real_sign(u+1)` decidível (produto/potência
   de literais). Para `u = -e/(e+1)`, `u+1 = 1/(e+1) > 0` exige comparar
   frações de somas — `finite_real_sign` devolve `nullopt` para `Add`.

**Lição:** identidade `W(u·e^u) = u` deve casar por **equivalência** (produto
dos fatores não-exp vs. argumento do exp), nunca por igualdade estrutural —
`4·(a+1)` casa com `4a+4` só via `equivalent()`. Mas a guarda de faixa
permanece: dobrar sem ela é unsound (para `u < -1`, `W_0(u·e^u)` é o outro
pré-imagem). Fechamento completo exigiria um decisor de sinal para funções
racionais de `e`/`π` — fora de escopo.

## 3. Recusas que eram bugs (não gaps) — auditoria

Cada um fechou com machinery já existente; o defeito era dispatch/gate:

| Recusa | Causa real | Fix |
|---|---|---|
| `expand((√2·x)²)` intacto | `poly_canon` recusa `2^(1/2)` como fator; fallback de `expand` não distribuía | Distribuir potência inteira sobre `Mul` e binomial sobre `Add` no fallback |
| `solve((√3·x+1)²-1==0)` | Coeficientes radicais fora do canon (só ℚ); Bhaskara paramétrica nunca via a forma expandida | Pré-expansão no `solve` (lados separados) + diferença expandida alimenta a Bhaskara paramétrica |
| `x^(1/2)==2` recusava, `sqrt(x)==2` fechava | `1/2` digitada chega como `Mul(1, Pow(2,-1))`; leitor radical só aceitava `Rational` | Normalizar expoentes `Pow(q, inteiro)` e `Mul(1, Pow(q,-1))` |
| `2^x==2^1` recusava, `2^x==8` funcionava | `power_value_route` nunca checava RHS `Pow` da mesma base | Injetividade `a^u==a^v` ⇔ `u−v ∈ (2πi/ln a)·ℤ` |
| `√x==√4` | `radical_rhs_set` só tratava RHS literal | Injetividade da raiz principal: `pow(u,r)==pow(w,r)` → `u==w` |
| `exp(x)+exp(-x)==2` | Nenhuma rota para soma de exps opostas | Rota dedicada: quadrática em `t=exp(A)` |
| `log(x)==1` | Gate `positive(A)` over-conservador: sob log **principal**, `log(A)=c` literal tem solução única `A=exp(c)>0` por aritmética | Gate só para `c` simbólico (faixa `Im(c)` indecidível) |
| `1==log(x)`, `4==sqrt(x)` | Rotas de exp/log/radicais só liam o **LHS** como lado funcional | Retry com lados trocados quando o fluxo direto devolve `nullopt` |
| `a=b-1, b=2; solve(a==log(x))` | Bindings são **texto bruto** (`a=1+1` expande para `1+1`, não `2`); `try_rational()` falha no `Add` | Dobrar `value` com `expand()` antes do teste de literal em `exp/log_value_route` |

## 4. Padrões recorrentes — checar primeiro em tarefas parecidas

1. **Dispatch assimétrico (LHS-only).** Qualquer rota que trata um lado da
   equação como "funcional" precisa do retry invertido. Sintoma: `f(x)==c`
   funciona, `c==f(x)` recusa.
2. **Representação dupla do mesmo termo.** O parser produz `Pow(x, 1/2)`
   (via `sqrt`) e `Mul(1, Pow(2,-1))` (via `1/2` digitada). Leitores devem
   normalizar expoentes/valores literais antes de testar forma — nunca
   assumir `Rational` direto. (Ver `literal_rational_exponent`.)
3. **Bindings textuais.** Expansão de bindings no REPL insere texto
   não-avaliado. Qualquer `try_rational()` sobre valor vindo de binding
   precisa dobrar primeiro (`expand`/`fold_exact`).
4. **Canon só-ℚ.** `poly_canon`/`univariate_coeffs` recusam coeficientes
   não-racionais (radicais, `e`, `π`). O caminho correto é pré-expandir e
   cair na maquinaria paramétrica (Bhaskara com coeficientes em expressão),
   não alargar o canon (átomos de `Pow` fracionário quebrariam `find_roots`).
5. **Identidade ≠ igualdade estrutural.** Casamentos de padrão que exigem
   `expr_equal` falham em formas equivalentes (`4(a+1)` vs `4a+4`). Use
   `equivalent()` + coleta de produto. E a guarda de faixa/domínio é parte
   da identidade — sem ela, a dobra é unsound mesmo com o padrão certo.
6. **`simplify` não usa `fold_fn`.** `simplify` decide via rewrite functors
   (`identity_transform` → `trig_id_candidate`); `fold_fn` só roda em
   `fold_exact` (expand/diff/intg). Dobra de identidade nova precisa viver
   num helper compartilhado chamado dos dois lados.
7. **Ordem das portas importa.** Portas parciais (ex.: `verified_partial_roots`,
   que publica raiz verificada com `Unknown`) devem rodar **depois** das
   portas completas (famílias trig, Bhaskara). Regressão capturada pelo pin
   `solver_canon_nonzero` (`sin(k·x)=0` degradou de família `Complete` para
   `x=0` parcial).
8. **Convenções de ramo.** O `log` da casa é **principal** (injetivo em
   ℂ\{0}); `exp` tem núcleo `2πiℤ`. O downgrade `Complete → Unknown` sob
   não-Real existe para rotas de valor de `exp` (faltam ramos) e deve
   **eximir** famílias com `integer(k)` e `log(A)=c` literal (completos).
9. **Pins de caracterização.** Quando um fix move uma fronteira medida
   (ex.: ODE homogênea `(v²+1)/(v²+v)` passou a fechar), verificar o novo
   resultado por prova independente (`residual_verified=1`) **antes** de
   atualizar o pin — atualizar pin para forçar verde é proibido.

## 5. Gaps legítimos restantes (não bugs)

- `solve` sob **Real** com `log(A)==afim`: publicar o ramo `W_−1` exigiria
  decidir `argumento ∈ [-1/e, 0)` — indecidível em geral (funções de `e`).
- `intg(sin(exp(x)))`, `intg(erf(x²))` — machinery nova (Weierstrass /
  primitiva erf não-afim). ~~`intg(1/(1+x²)²)`~~ — corrigido (gaps B2).
- `solve(sin(x²)==0)` — fronteira SLD-07 (famílias trig não-lineares).
- `solve(exp(x³)==exp(1))` — **parcialmente corrigido**: fatia `p=0`
  fechada (`docs/gaps.md` B3); cúbicas com `p≠0` seguem recusadas.
- ~~`lim(exp(x)/x², ∞)`, `lim((1+x)^(1/x), 0)`~~ — corrigidos (gaps B4).
- `solve(log(A)==c)` com `c` simbólico — gate DEC-28 permanece.

## 6. Tabela de notáveis — correção

A tabela de referência enviada tinha um erro: `W_−1(−1/e²) = −2` está
**errado**; o correto é `W_−1(−2/e²) = −2` (pois `(−2)·e^(−2) = −2/e²`).
O motor confirma `numv(Wm1(-2/exp(2))) → -2.000000`. A tabela corrigida
vive em `tools/expr_mutation_test.py` (`lambert_notables`), com a identidade
`W(x)·e^W(x) ≈ x` verificada numericamente nos dois ramos.

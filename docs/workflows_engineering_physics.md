# Workflows de engenharia/física a partir dos livros — achados e designs

Data: 19/dez/2026 · Casos: corpus 386–392 (`ui/tests/repl_corpus/`, cada um
com `.md` próprio) · Fontes: série Math 3.0 em `docs/livros/` (N2 cálculo
multivariado, A1 álgebra linear; gabaritos conferidos à mão, não só contra o
próprio REPL).

## O que foi feito

Sete sessões scriptadas que resolvem problemas clássicos de ponta a ponta
(no REPL, não só em comandos isolados): oscilador harmônico (EDO),
descarga de capacitor (RC), mínimos quadrados (AᵀA), Lagrange por
parametrização, integral gaussiana, descida do gradiente e área/volume de
revolução. Todos os goldens foram conferidos contra o gabarito calculado à
mão antes de `--record`.

## Achados

Status (19/dez/2026): **W1 e W5 corrigidos**; W2, W3 e W4 são fronteiras
de lib (sistemas não-lineares, avaliação numérica de transcendentes,
digitação de `erf`) — documentadas abaixo como ausência honesta, não como
bugs de borda.

### W1 — `simplify` erra ao combinar saída de `diff` aninhada (ALTO) — CORRIGIDO

`diff(cos(x)*C1+sin(x)*C2, x, 2)` é correto, mas `simplify(diff(...) + (cos(x)*C1+sin(x)*C2))`
produzia um resultado não nulo. Causa raiz (na borda, não na lib): o caminho
sem declarações de `eval_expression_op` chamava `differentiate_with_reason`
**sem passar `order`** — derivada aninhada virava sempre a primeira
(`simplify(diff(x^2,x,2)-2)` publicava `-2 + 2*x`). Correção: iterar a
fábrica `order` vezes, preservando os literais de recusa. Casos 350 e 386
regenerados; verificação por substituição fecha em `0`.

### W2 — Sistemas não-lineares recusados (MÉDIO, ausência honesta)

`solve([x^2+y^2==1, x^2*y==0],[x,y])` → `nonlinear_system_out_of_slice`.
Consequência prática: Lagrange não se resolve diretamente — o workflow 389
precisa parametrizar. Não é bug (recusa nomeada), é fronteira de slice.
Melhor design: porta de Lagrange nomeada (`lagrange(f, g, vars)`) que monta
o sistema e chama o mesmo solver, ou ampliação do slice para sistemas
polinomiais 2×2 via eliminação. Custo alto; o contorno paramétrico já é
ensino padrão.

### W3 — `solve`/`find_root` de trigonométricas recusados (MÉDIO, ausência honesta)

`solve(diff(cos(t)^2*sin(t),t)==0, t)` e `find_root(2*cos(t)^2*sin(t)-2*cos(t)*sin(t)^2, t, 0, 1)`
→ `not-supported`. O contorno usado (substituição s = sin t, equação
polinomial) funciona, mas exige o usuário conhecer a identidade. Melhor
design: `find_root` aceitar qualquer função avaliável numericamente (hoje
parece restrito a polinomiais/racionais) — desbloqueia otimização numérica
de funções trigonométricas e verificação de raízes de derivadas.

### W4 — `numv(erf(1))` não digitado (BAIXO)

`intg(exp(-x^2),x,0,1)` fecha em `erf(1)`, mas `numv` recusa. O valor
numérico só vem por `n_integrate` (quadratura, com aviso honesto). Melhor
design: digitar `erf` (e conferir `gamma`) no canal de transcendentes —
fecha o ciclo exato → numérico sem sair do REPL.

### W5 — `grad` publica coeficientes crus (COSMÉTICO) — CORRIGIDO

`grad(x^2+3*y^2,[x,y])` publicava `list(2 * x, 3 * 2 * y)`. Correção:
`fold_coeffs` nas faces de cálculo (grad/jac/hess/divergence/curl/
scalar_curl) — fold de subárvores fechadas + combinação de fatores
numéricos de cada `Mul` (com exceção de produtos ±1, que preservam a
forma de sinal). Casos 310 e 391 regenerados.

## Designs positivos (o que já funciona bem)

- **EDO**: as três rotas (equação 2 args, equação 3 args, classe
  `constcoef`) concordam no oscilador; `linear` resolve o RC. A forma
  `constcoef` funciona, mas a ajuda `:help` (`constcoef [p0..],q`) não diz
  que os coeficientes vão do termo de menor derivada ao maior — documentar.
- **Matrizes**: `transpose`/`matmul`/`inverse` fecham mínimos quadrados
  exatos (AᵀA, Aᵀy, solução `[9/10, 9/10]`). Candidato barato: porta
  nomeada `least_squares` sobre essas peças.
- **Integração definida**: área/volume fecham exatos; `n_integrate` cobre
  o que não fecha (gaussiana) com aviso de precisão honesto.
- **Bindings + designadores (F4)**: a descida do gradiente manual funciona
  porque `grad` não substitui o binding das variáveis designadoras — o
  design de escopo lexical paga aqui.

## Lacuna estrutural: não há laço

Nenhum workflow de otimização/numérico consegue iterar de verdade: a
descida do gradiente é desenrolada à mão com bindings (`x1`, `y1`). Se o
REPL quer workflows de engenharia, um laço mínimo (`for k in 1..3`?) ou um
comando `iterate`/`gd` é o maior ganho de usabilidade — mas é feature de
sessão, não de motor, e merece decisão própria (escopo, segurança de
terminação, bindings por iteração).

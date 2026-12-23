# 396 — Pêndulo de pequena amplitude (limites como justificativa)

**Problema.** Pêndulo de comprimento L = 1, g = 4: θ'' + (g/L)·sin(θ) = 0.
Para amplitudes pequenas, sin(θ) ≈ θ e a EDO linearizada tem solução
θ(t) = C1·cos(2t) + C2·sin(2t), período T = π. Gabarito: lim sin θ/θ = 1,
série sin θ = θ − θ³/6 + …, ω = √(g/L) = 2.

**Encadeamento.** O limite `lim(sin(theta)/theta,theta,0)` → `1` justifica a
linearização; `series` exibe o termo desprezado (−θ³/6); `L`, `g`, `w`
entram como parâmetros; `dsolve` da EDO linearizada fecha em cos(2t)/sin(2t);
verificação por substituição (`simplify(diff(...)+4*cos(...))` → `0`);
`T = 2*pi/w` e `numv(2*pi/2)` → π.

**Fronteiras (achado W10 — derivada por limites, lib).** A definição de
derivada `lim(((x+h)^2−x^2)/h, h, 0)` devolve `<unknown>`: o motor de
limites é mono-variável (`CanonPoly` com coeficientes `Rational`; `eval_at`
rejeita qualquer símbolo que não seja a variável do limite), então
diferenças quocientes com parâmetro livre `x` estão fora do alcance.
`lim(exp(-t),t,inf)` agora resolve como `exp(-inf)`: `inf` é símbolo livre
(≠ `infinity`/`oo`, que viram `+∞`), e a camada de continuidade simbólica
devolve a forma parâmetro-dependente — mesma classe de `lim(x^2, x, a)` →
`a^2`. Calcular derivada *só* com limites exigiria generalizar o motor de
limites para coeficientes simbólicos — feature de lib, não de borda.

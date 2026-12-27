# 396 — Pêndulo de pequena amplitude (limites como justificativa)

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste caso: W10 (limites mono-variável, `CanonPoly` só `Rational`) segue aberto (L-LIMITS).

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
`lim(exp(-t),t,inf)` resolve como `0`: `inf` é alias de `+∞` na borda
(como `infinity`/`oo`), então a cauda exponencial decide — não é mais
símbolo livre. Calcular derivada *só* com limites exigiria generalizar o
motor de limites para coeficientes simbólicos — feature de lib, não de borda.

# Trigonometric Functions
**504** ... **3.954**

3. $$\begin{aligned} \int_0^\infty x e^{-\gamma x - \beta x^2} \sin ax \, dx = \frac{i\sqrt{\pi}}{8\sqrt{\beta^3}} &\Bigg\{ (\gamma - ia) \exp\left[ -\frac{(\gamma - ia)^2}{4\beta} \right] \left[ 1 - \Phi\left( \frac{\gamma - ia}{2\sqrt{\beta}} \right) \right] \\ &- (\gamma + ia) \exp\left[ -\frac{(\gamma + ia)^2}{4\beta} \right] \left[ 1 - \Phi\left( \frac{\gamma + ia}{2\sqrt{\beta}} \right) \right] \Bigg\} \end{aligned}$$
$$[\operatorname{Re} \beta > 0, \quad a > 0] \qquad \text{ET I 74(28)}$$

4. $$\begin{aligned} \int_0^\infty x e^{-\gamma x - \beta x^2} \cos ax \, dx = -\frac{\sqrt{\pi}}{8\sqrt{\beta^3}} &\Bigg\{ (\gamma - ia) \exp \frac{(\gamma - ia)^2}{4\beta} \left[ 1 - \Phi\left( \frac{\gamma - ia}{2\sqrt{\beta}} \right) \right] \\ &+ (\gamma + ia) \exp \frac{(\gamma + ia)^2}{4\beta} \left[ 1 - \Phi\left( \frac{\gamma + ia}{2\sqrt{\beta}} \right) \right] \Bigg\} + \frac{1}{2\beta} \end{aligned}$$
$$[\operatorname{Re} \beta > 0, \quad a > 0] \qquad \text{ET I 16(17)}$$

**3.954**

1.$^{11}$ $$\int_0^\infty e^{-\beta x^2} \sin ax \frac{x \, dx}{\gamma^2 + x^2} = -\frac{\pi}{4} e^{\beta \gamma^2} \left[ 2 \sinh a\gamma + e^{-\gamma a} \Phi\left( \gamma\sqrt{\beta} - \frac{a}{2\sqrt{\beta}} \right) - e^{\gamma a} \Phi\left( \gamma\sqrt{\beta} + \frac{a}{2\sqrt{\beta}} \right) \right]$$
$$[\operatorname{Re} \beta > 0, \quad \operatorname{Re} \gamma > 0, \quad a > 0] \qquad \text{ET I 74(26)a}$$

2.$^{11}$ $$\int_0^\infty e^{-\beta x^2} \cos ax \frac{dx}{\gamma^2 + x^2} = \frac{\pi}{4\gamma} e^{\beta \gamma^2} \left[ 2 \cosh a\gamma - e^{-\gamma a} \Phi\left( \gamma\sqrt{\beta} - \frac{a}{2\sqrt{\beta}} \right) - e^{\gamma a} \Phi\left( \gamma\sqrt{\beta} + \frac{a}{2\sqrt{\beta}} \right) \right]$$
$$[\operatorname{Re} \beta > 0, \quad \operatorname{Re} \gamma > 0, \quad a > 0] \qquad \text{ET I 15(15)}$$

**3.955** $$\int_0^\infty x^\nu e^{-\frac{x^2}{2}} \cos\left( \beta x - \nu \frac{\pi}{2} \right) \, dx = \sqrt{\frac{\pi}{2}} e^{-\frac{\beta^2}{4}} D_\nu(\beta) \qquad [\operatorname{Re} \nu > -1] \qquad \text{EH II 120(4)}$$

**3.956** $$\int_0^\infty e^{-x^2} (2x \cos x - \sin x) \sin x \frac{dx}{x^2} = \sqrt{\pi} \frac{e - 1}{2e} \qquad \text{BI (369)(19)}$$

**3.957**

1. $$\begin{aligned} \int_0^\infty x^{\mu - 1} \exp\left( \frac{-\beta^2}{4x} \right) \sin ax \, dx &= \frac{i}{2^\mu} \beta^\mu a^{-\frac{\mu}{2}} \left[ \exp\left( -\frac{i}{4}\mu\pi \right) K_\mu\left( \beta e^{\frac{\pi i}{4}} \sqrt{a} \right) - \exp\left( \frac{i}{4}\mu\pi \right) K_\mu\left( \beta e^{-\pi i/4} \sqrt{a} \right) \right] \end{aligned}$$
$$[\operatorname{Re} \beta > 0, \quad \operatorname{Re} \mu < 1, \quad a > 0] \qquad \text{ET I 318(12)}$$

2. $$\begin{aligned} \int_0^\infty x^{\mu - 1} \exp\left( \frac{-\beta^2}{4x} \right) \cos ax \, dx &= \frac{1}{2^\mu} \beta^\mu a^{-\frac{\mu}{2}} \left[ \exp\left( -\frac{i}{4}\mu\pi \right) K_\mu\left( \beta e^{\pi i/4} \sqrt{a} \right) + \exp\left( \frac{i}{4}\mu\pi \right) K_\mu\left( \beta e^{-\pi i/4} \sqrt{a} \right) \right] \end{aligned}$$
$$[\operatorname{Re} \beta > 0, \quad \operatorname{Re} \mu < 1, \quad a > 0] \qquad \text{ET I 320(32)a}$$

**3.958**

1. $$\begin{aligned} \int_{-\infty}^\infty x^n e^{-(ax^2 + bx + c)} \sin(px + q) \, dx &= -\left( \frac{-1}{2a} \right)^n \sqrt{\frac{\pi}{a}} \exp\left( \frac{b^2 - p^2}{4a} - c \right) \sum_{k=0}^{\lfloor n/2 \rfloor} \frac{n!}{(n - 2k)! \, k!} a^k \\ &\quad \times \sum_{j=0}^{n - 2k} \binom{n - 2k}{j} b^{n - 2k - j} p^j \sin\left( \frac{pb}{2a} - q + \frac{\pi}{2} j \right) \end{aligned}$$
$$[a > 0] \qquad \text{GW (37)(1b)}$$

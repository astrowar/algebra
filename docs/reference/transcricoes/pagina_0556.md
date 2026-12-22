# Trigonometric and exponentials functions and powers
**507** ... **3.972**

3. $$\int_0^\infty x^2 e^{-\beta x^2} \cos ax^2 \, dx = \frac{\sqrt{\pi}}{4 \sqrt[4]{(a^2 + \beta^2)^3}} \cos\left(\frac{3}{2} \arctan \frac{a}{\beta}\right)$$
$$[\operatorname{Re} \beta > 0]$$ ET I 14(3)a

**3.968**
1. $$\int_0^\infty e^{-\beta x^2} \sin ax^4 \, dx = -\frac{\pi}{8} \sqrt{\frac{\beta}{a}} \left[ J_{\frac{1}{4}}\left(\frac{\beta^2}{8a}\right) \cos\left(\frac{\beta^2}{8a}\right) + \frac{\pi}{8} + Y_{\frac{1}{4}}\left(\frac{\beta^2}{8a}\right) \sin\left(\frac{\beta^2}{8a}\right) + \frac{\pi}{8} \right]$$
$$[\operatorname{Re} \beta > 0, \quad a > 0]$$ ET I 75(34)

2. $$\int_0^\infty e^{-\beta x^2} \cos ax^4 \, dx = \frac{\pi}{8} \sqrt{\frac{\beta}{a}} \left[ J_{\frac{1}{4}}\left(\frac{\beta^2}{8a}\right) \sin\left(\frac{\beta^2}{8a} + \frac{\pi}{8}\right) - Y_{\frac{1}{4}}\left(\frac{\beta^2}{8a}\right) \cos\left(\frac{\beta^2}{8a} + \frac{\pi}{8}\right) + \frac{\pi}{8} \right]$$
$$[\operatorname{Re} \beta > 0, \quad a > 0]$$ ET I 16(24)

**3.969**
1. $$\int_0^\infty e^{-p^2 x^4 + q^2 x^2} \left[ 2px \cos\left(2pq x^3\right) + q \sin\left(2pq x^3\right) \right] \, dx = \frac{\sqrt{\pi}}{2}$$ BI (363)(7)

2. $$\int_0^\infty e^{-p^2 x^4 + q^2 x^2} \left[ 2px \sin\left(2pq x^3\right) - q \cos\left(2pq x^3\right) \right] \, dx = 0$$ BI (363)(8)

**3.971** Notation: In formulas **3.971** 1 and 2, $p \geq 0$, $q \geq 0$, $r = \sqrt[4]{a^2 + p^2}$, $s = \sqrt[4]{b^2 + q^2}$, $A = \arctan \frac{a}{p}$, and $B = \arctan \frac{b}{q}$.

1. $$\begin{aligned} \int_0^\infty \exp\left(-px^2 - \frac{q}{x^2}\right) \sin\left(ax^2 + \frac{b}{x^2}\right) \frac{dx}{x^2} &= \frac{1}{2} \int_{-\infty}^\infty \exp\left(-px^2 - \frac{q}{x^2}\right) \sin\left(ax^2 + \frac{b}{x^2}\right) \frac{dx}{x^2} \\ &= \frac{\sqrt{\pi}}{2s} \exp\left[-2rs \cos(A+B)\right] \sin\left[A + 2rs \sin(A+B)\right] \end{aligned}$$
BI (369)(16, 17)

2. $$\begin{aligned} \int_0^\infty \exp\left(-px^2 - \frac{q}{x^2}\right) \cos\left(ax^2 + \frac{b}{x^2}\right) \frac{dx}{x^2} &= \frac{1}{2} \int_{-\infty}^\infty \exp\left(-px^2 - \frac{q}{x^2}\right) \cos\left(ax^2 + \frac{b}{x^2}\right) \frac{dx}{x^2} \\ &= \frac{\sqrt{\pi}}{2s} \exp\left[-2rs \cos(A+B)\right] \cos\left[A + 2rs \sin(A+B)\right] \end{aligned}$$
BI (369)(15, 18)

**3.972**
1. $$\begin{aligned} \int_0^\infty \exp\left[-\beta \sqrt{\gamma^4 + x^4}\right] \sin ax^2 \frac{dx}{\sqrt{\gamma^4 + x^4}} &= \sqrt{\frac{a\pi}{8}} \, I_{1/4}\left[\frac{\gamma^2}{2}\left(\sqrt{\beta^2 + a^2} - \beta\right)\right] K_{1/4}\left[\frac{\gamma^2}{4}\left(\sqrt{\beta^2 + a^2} + \beta\right)\right] \\ &\quad \left[\operatorname{Re} \beta > 0, \quad |\arg \gamma| < \frac{\pi}{4}, \quad a > 0\right] \end{aligned}$$
ET I 75(37)

2. $$\begin{aligned} \int_0^\infty \exp\left[-\beta \sqrt{\gamma^4 + x^4}\right] \cos ax^2 \frac{dx}{\sqrt{\gamma^4 + x^4}} &= \sqrt{\frac{a\pi}{8}} \, I_{-1/4}\left[\frac{\gamma^2}{2}\left(\sqrt{\beta^2 + a^2} - \beta\right)\right] K_{1/4}\left[\frac{\gamma^2}{4}\left(\sqrt{\beta^2 + a^2} + \beta\right)\right] \\ &\quad \left[\operatorname{Re} \beta > 0, \quad |\arg \gamma| < \frac{\pi}{4}, \quad a > 0\right] \end{aligned}$$
ET I 17(28)

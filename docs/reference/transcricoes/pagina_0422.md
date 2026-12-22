# Hyperbolic functions
**373** ... **3.516**

4. $$\int_0^\infty \frac{dx}{a + b \cosh x + c \sinh x} = \frac{2}{\sqrt{b^2 - a^2 - c^2}} \left[ \arctan \frac{\sqrt{b^2 - a^2 - c^2}}{a + b + c} + \epsilon \pi \right]$$

$$\left[ \text{when } b^2 > a^2 + c^2; \text{ and } \begin{cases} \epsilon = 0 & \text{for } (b-a)(a+b+c) > 0 \\ |\epsilon| = 1 & \text{for } (b-a)(a+b+c) < 0 \\ \epsilon = 1 & \text{for } a < b+c \\ \epsilon = -1 & \text{for } a > b+c \end{cases} \right]$$

$$= \frac{1}{\sqrt{a^2 - b^2 + c^2}} \ln \frac{a + b + c + \sqrt{a^2 - b^2 + c^2}}{a + b + c - \sqrt{a^2 - b^2 + c^2}}$$

$$\left[ b^2 < a^2 + c^2, \quad a^2 \neq b^2 \right]$$

$$= \frac{1}{c} \ln \frac{a + c}{a}$$

$$[a = b \neq 0, \quad c \neq 0]$$

$$= \frac{2(a - b)}{c(a - b - c)}$$

$$[b^2 = a^2 + c^2, \quad c(a - b - c) < 0]$$

GW (351)(6)

**3.514**

1. $$\int_0^\infty \frac{dx}{\cosh ax + \cos t} = \frac{t}{a} \operatorname{cosec} t \qquad [0 < t < \pi, \quad a > 0] \qquad \text{BI (27)(22)a}$$

2. $$\int_0^\infty \frac{\cosh ax - \cos t_1}{\cosh bx - \cos t_2} \, dx = \frac{\pi}{b} \frac{\sin \frac{a(\pi t_2)}{b}}{\sin t_2 \sin \frac{a}{b}\pi} - \frac{\pi t_2}{b \sin t_2} \cos t_1$$

$$[0 < |a| < b, \quad 0 < t_2 < \pi] \qquad \text{BI (6)(20)a}$$

3. $$\int_0^\infty \frac{\cosh ax \, dx}{(\cosh x + \cos t)^2} = \frac{\pi (-\cos t \sin at + a \sin t \cos at)}{\sin^3 t \sin a\pi}$$

$$[0 < a^2 < 1, \quad 0 < t < \pi] \qquad \text{BI (6)(18)a}$$

4. $$\int_0^\infty \frac{\sinh ax \sinh bx}{(\cosh ax + \cos t)^2} \, dx = \frac{b\pi}{a^2} \operatorname{cosec} t \operatorname{cosec} \frac{b\pi}{a} \sin \frac{bt}{a} \qquad [0 < |b| < a, \quad 0 < t < \pi] \qquad \text{BI (27)(27)a}$$

**3.515** $$\int_{-\infty}^\infty \left( 1 - \frac{\sqrt{2} \cosh x}{\sqrt{\cosh 2x}} \right) dx = -\ln 2 \qquad \text{BI (21)(12)a}$$

**3.516**

1. $$\int_0^\infty \frac{dx}{\left( z + \sqrt{z^2 - 1} \cosh x \right)^\mu} = \frac{1}{2} \int_{-\infty}^\infty \frac{dx}{\left( z + \sqrt{z^2 - 1} \cosh x \right)^\mu} = Q_{\mu - 1}(z)$$

$$[\operatorname{Re} \mu > -1]$$

For a suitable choice of a single-valued branch of the integrand, this formula is valid for arbitrary values of $z$ in the $z$-plane cut from $-1$ to $+1$ provided $\mu < 0$. If $\mu > 0$, this formula ceases to be valid for points at which the denominator vanishes.

CO, WH

1. $$\int_0^\infty \frac{dx}{\left( \beta + \sqrt{\beta^2 - 1} \cosh x \right)^{n+1}} = Q_n(\beta) \qquad \text{EH II 181(32)}$$

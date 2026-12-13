# Integrals with $\sqrt{a \pm b \sin x}$ or $\sqrt{a \pm b \cos x}$
**179** ... **2.571**

**2.57 Integrals containing $\sqrt{a \pm b \sin x}$ or $\sqrt{a \pm b \cos x}$**

Notation:

$$
\alpha = \arcsin \sqrt{\frac{1 - \sin x}{2}}, \qquad \beta = \arcsin \sqrt{\frac{b\,(1 - \sin x)}{a + b}},
$$

$$
\gamma = \arcsin \sqrt{\frac{b\,(1 - \cos x)}{a + b}}, \qquad \delta = \arcsin \sqrt{\frac{(a + b)\,(1 - \cos x)}{2\,(a - b \cos x)}}, \qquad r = \sqrt{\frac{2b}{a + b}}
$$

**2.571**

1. $$
\begin{aligned}
\int \frac{dx}{\sqrt{a + b \sin x}} &= \frac{-2}{\sqrt{a + b}}\, F(\alpha, r) \qquad \left[a > b > 0, \quad -\frac{\pi}{2} \le x < \frac{\pi}{2}\right] \\
&= -\sqrt{\frac{2}{b}}\, F\left(\beta, \frac{1}{r}\right) \qquad \left[0 < |a| < b, \quad -\arcsin \frac{a}{b} < x < \frac{\pi}{2}\right]
\end{aligned}
$$
BY (288.00, 288.50)

2. $$\int \frac{\sin x \, dx}{\sqrt{a + b \sin x}}$$
$$
\begin{aligned}
&= \frac{2a}{b\sqrt{a + b}}\, F(\alpha, r) - \frac{2\sqrt{a + b}}{b}\, E(\alpha, r) \qquad \left[a > b > 0, \quad -\frac{\pi}{2} \le x < \frac{\pi}{2}\right] \qquad \text{BY (288.03)} \\
&= \sqrt{\frac{2}{b}} \left\{ F\left(\beta, \frac{1}{r}\right) - 2\, E\left(\beta, \frac{1}{r}\right) \right\} \qquad \left[0 < |a| < b, \quad -\arcsin \frac{a}{b} < x < \frac{\pi}{2}\right] \qquad \text{BY (288.54)}
\end{aligned}
$$

3. $$
\begin{aligned}
\int \frac{\sin^2 x \, dx}{\sqrt{a + b \sin x}} &= \frac{4a\sqrt{a + b}}{3b^2}\, E(\alpha, r) - \frac{2\left(2a^2 + b^2\right)}{3b^2\sqrt{a + b}}\, F(\alpha, r) - \frac{2}{3b} \cos x \sqrt{a + b \sin x} \\
&\quad \left[a > b > 0, \quad -\frac{\pi}{2} \le x < \frac{\pi}{2}\right] \\
&= \sqrt{\frac{2}{b}} \left\{ \frac{4a}{3b}\, E\left(\beta, \frac{1}{r}\right) - \frac{2a + b}{3b}\, F\left(\beta, \frac{1}{r}\right) \right\} - \frac{2}{3b} \cos x \sqrt{a + b \sin x} \\
&\quad \left[0 < |a| < b, \quad -\arcsin \frac{a}{b} < x < \frac{\pi}{2}\right]
\end{aligned}
$$
BY (288.03, 288.54)

4. $$
\begin{aligned}
\int \frac{dx}{\sqrt{a + b \cos x}} &= \frac{2}{\sqrt{a + b}}\, F\left(\frac{x}{2}, r\right) \qquad [a > b > 0, \quad 0 \le x \le \pi] \\
&= \sqrt{\frac{2}{b}}\, F\left(\gamma, \frac{1}{r}\right) \qquad \left[b \ge |a| > 0, \quad 0 \le x < \arccos\left(-\frac{a}{b}\right)\right]
\end{aligned}
$$
BY (289.00)

5. $$\int \frac{dx}{\sqrt{a - b \cos x}} = \frac{2}{\sqrt{a + b}}\, F(\delta, r) \qquad [a > b > 0, \quad 0 \le x \le \pi] \qquad \text{BY (291.00)}$$

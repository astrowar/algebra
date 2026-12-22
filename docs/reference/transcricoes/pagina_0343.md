# Power and Algebraic Functions
**294** ... **3.165**

**3.165** Notation: $\alpha = \arccos \frac{u^2 - a^2}{u^2 + a^2}, \quad r = \frac{\sqrt{a^2 - b^2}}{a\sqrt{2}}$.

1. $$\begin{aligned} \int_u^a \frac{dx}{\sqrt{x^4 + 2b^2x^2 + a^4}} &= \frac{\sqrt{2}}{a\sqrt{2} + \sqrt{a^2 + b^2}} \\ &\quad \times F\left[ \arctan\left( \frac{a\sqrt{2} + \sqrt{a^2 - b^2}}{\sqrt{a^2 + b^2}} \frac{a - u}{a + u} \right), \frac{2\sqrt{a\sqrt{2}\,(a^2 - b^2)}}{a\sqrt{2} + \sqrt{a^2 - b^2}} \right] \\ &\quad [a > b, \quad a > u \geq 0] \qquad \text{BY (264.00)} \end{aligned}$$

2. $$\begin{aligned} \int_u^\infty \frac{dx}{\sqrt{x^4 + 2b^2x^2 + a^4}} &= \frac{1}{2a}\, F(\alpha, r) \\ &\quad [a^2 > b^2 > -\infty, \quad a^2 > 0, \quad u \geq 0] \\ &\quad \text{BY (263.00, 266.00)} \end{aligned}$$

3. $$\begin{aligned} \int_u^\infty \frac{dx}{x^2\sqrt{x^4 + 2b^2x^2 + a^4}} &= \frac{1}{2a^3}\, [F(\alpha, r) - 2E(\alpha, r)] + \frac{\sqrt{u^4 + 2b^2u^2 + a^4}}{a^2 u\,(u^2 + a^2)} \\ &\quad [a > b > 0, \quad u > 0] \qquad \text{BY (263.06)} \end{aligned}$$

4. $$\begin{aligned} \int_u^\infty \frac{x^2\, dx}{(x^2 + a^2)^2 \sqrt{x^4 + 2b^2x^2 + a^4}} &= \frac{1}{4a\,(a^2 - b^2)}\, [F(\alpha, r) - E(\alpha, r)] \\ &\quad [a^2 > b^2 > -\infty, \quad a^2 > 0, \quad u \geq 0] \\ &\quad \text{BY (263.03, 266.05)} \end{aligned}$$

5. $$\begin{aligned} \int_u^\infty \frac{x^2\, dx}{(x^2 - a^2)^2 \sqrt{x^4 + 2b^2x^2 + a^4}} &= \frac{u\sqrt{u^4 + 2b^2u^2 + a^4}}{2\,(a^2 + b^2)\,(u^4 - a^4)} - \frac{1}{4a\,(a^2 + b^2)}\, E(\alpha, r) \\ &\quad [a^2 > b^2 > -\infty, \quad u^2 > a^2 > 0] \\ &\quad \text{BY (263.05, 266.02)} \end{aligned}$$

6. $$\begin{aligned} \int_u^\infty \frac{x^2\, dx}{\sqrt{(x^4 + 2b^2x^2 + a^4)^3}} &= \frac{a}{2\,(a^4 - b^4)}\, E(\alpha, r) - \frac{1}{4a\,(a^2 - b^2)}\, F(\alpha, r) \\ &\quad - \frac{u\,(u^2 - a^2)}{2\,(a^2 + b^2)\,(u^2 + a^2)\,\sqrt{u^4 + 2b^2u^2 + a^4}} \\ &\quad [a^2 > b^2 > -\infty, \; a^2 > 0, \quad u \geq 0] \qquad \text{BY (263.08, 266.03)} \end{aligned}$$

7. $$\begin{aligned} \int_u^\infty \frac{(x^2 - a^2)^2\, dx}{\sqrt{(x^4 + 2b^2x^2 + a^4)^3}} &= \frac{a}{a^2 - b^2}\, [F(\alpha, r) - E(\alpha, r)] + \frac{u^2 - a^2}{u^2 + a^2}\, \frac{u}{\sqrt{u^4 + 2b^2u^2 + a^4}} \\ &\quad \left[|b^2| < a^2, \quad u \geq 0\right] \qquad \text{BY (266.08)} \end{aligned}$$

8. $$\begin{aligned} \int_u^\infty \frac{(x^2 + a^2)^2\, dx}{\sqrt{(x^4 + 2b^2x^2 + a^4)^3}} &= \frac{a}{a^2 + b^2}\, E(\alpha, r) - \frac{a^2 - b^2}{a^2 + b^2} \cdot \frac{u^2 - a^2}{u^2 + a^2} \cdot \frac{u}{\sqrt{u^4 + 2b^2u^2 + a^4}} \\ &\quad \left[|b^2| < a^2, \quad u \geq 0\right] \qquad \text{BY (266.06)a} \end{aligned}$$

9. $$\begin{aligned} \int_u^\infty \frac{(x^2 - a^2)^2\, dx}{(x^2 + a^2)^2 \sqrt{x^4 + 2b^2x^2 + a^4}} &= \frac{a}{a^2 - b^2}\, E(\alpha, r) - \frac{a^2 + b^2}{2a\,(a^2 - b^2)}\, F(\alpha, r) \\ &\quad [a^2 > b^2 > -\infty, \quad a^2 > 0, \quad u \geq 0] \\ &\quad \text{BY (263.04, 266.07)} \end{aligned}$$

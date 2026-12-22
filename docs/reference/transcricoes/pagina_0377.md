# Power and Algebraic Functions
**328** ... **3.256**

**3.256**

1. $$\int_0^1 \frac{x^{p-1} + x^{q-1}}{(1 - x^2)^{\frac{p+q}{2}}}\, dx = \frac{1}{2} \cos\left(\frac{q-p}{4}\pi\right) \sec\left(\frac{q+p}{4}\pi\right) \mathrm{B}\left(\frac{p}{2}, \frac{q}{2}\right)$$
$$[p > 0, \quad q > 0, \quad p + q < 2] \qquad \text{BI (8)(25)}$$

2. $$\int_0^1 \frac{x^{p-1} - x^{q-1}}{(1 - x^2)^{\frac{p+q}{2}}}\, dx = \frac{1}{2} \sin\left(\frac{q-p}{4}\pi\right) \operatorname{cosec}\left(\frac{q+p}{4}\pi\right) \mathrm{B}\left(\frac{p}{2}, \frac{q}{2}\right)$$
$$[p > 0, \quad q > 0, \quad p + q < 2] \qquad \text{BI (8)(26)}$$

**3.257**$^{9}$

$$\int_0^\infty \left[\left(ax + \frac{b}{x}\right)^2 + c\right]^{-p-1} dx$$
$$\begin{aligned} &= \frac{\sqrt{\pi}\; \Gamma\left(p + \frac{1}{2}\right)}{2 a c^{p+\frac{1}{2}}\; \Gamma(p+1)} \qquad [a > 0, \quad b < 0, \quad c > 0, \quad p > -\tfrac{1}{2}] \qquad \text{BI (20)(4)} \\ &= \frac{1}{2}\; \frac{\mathrm{B}\left(p + \frac{1}{2}, \frac{1}{2}\right)}{a\, (4ab + x)^{p+\frac{1}{2}}} \qquad [a > 0, \quad b > 0, \quad c > -4ab, \quad p > -\tfrac{1}{2}] \end{aligned}$$

**3.258**

1. $$\int_b^\infty \left(x - \sqrt{x^2 - a^2}\right)^n dx = \frac{a^2}{2(n-1)} \left(b - \sqrt{b^2 - a^2}\right)^{n-1} - \frac{1}{2(n+1)} \left(b - \sqrt{b^2 - a^2}\right)^{n+1}$$
$$[0 < a \le b, \quad n \ge 2] \qquad \text{GW (215)(5)}$$

2. $$\int_b^\infty \left(\sqrt{x^2 + 1} - x\right)^n dx = \frac{\left(\sqrt{b^2 + 1} - b\right)^{n-1}}{2(n-1)} + \frac{\left(\sqrt{b^2 + 1} - b\right)^{n+1}}{2(n+1)}$$
$$[n \ge 2] \qquad \text{GW (214)(7)}$$

3. $$\int_0^\infty \left(\sqrt{x^2 + a^2} - x\right)^n dx = \frac{n a^{n+1}}{n^2 - 1}$$
$$[n \ge 2] \qquad \text{GW (214)(6a)}$$

4. $$\int_0^\infty \frac{dx}{\left(x + \sqrt{x^2 + a^2}\right)^n} = \frac{n}{a^{n-1} (n^2 - 1)}$$
$$[n \ge 2] \qquad \text{GW (214)(5a)}$$

5. $$\int_0^\infty x^m \left(\sqrt{x^2 + a^2} - x\right)^n dx = \frac{n \cdot m!\, a^{m+n+1}}{(n - m - 1)(n - m + 1) \ldots (m + n + 1)}$$
$$[a > 0, \quad 0 \le m \le n - 2] \qquad \text{GW (214)(6)}$$

6. $$\int_0^\infty \frac{x^m \, dx}{\left(x + \sqrt{x^2 + a^2}\right)^n} = \frac{n \cdot m!}{(n - m - 1)(n - m + 1) \ldots (m + n + 1) a^{n-m-1}}$$
$$[a > 0, \quad 0 \le m \le n - 2] \qquad \text{GW (214)(5)}$$

7. $$\int_a^\infty (x - a)^m \left(x - \sqrt{x^2 - a^2}\right)^n dx = \frac{n \cdot (n - m - 2)!\, (2m + 1)!\, a^{m+n+1}}{2^m (n + m + 1)!}$$
$$[a > 0, \quad n \ge m + 2] \qquad \text{GH (215)(6)}$$

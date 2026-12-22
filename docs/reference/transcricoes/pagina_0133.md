# Algebraic Functions
**84** ... **2.215**

**2.215**
$$\begin{aligned}
\int \frac{\sqrt{x}\, dx}{z_2} &= \frac{1}{b\alpha\sqrt{2}} \left[ -\ln \frac{x + \alpha\sqrt{2x} + \alpha^2}{\sqrt{z_2}} + \arctan \frac{\alpha\sqrt{2x}}{\alpha^2 - x} \right] \quad \left[\frac{a}{b} > 0\right] \\
&= \frac{1}{2b\alpha'} \left[ \ln \frac{\alpha' - \sqrt{x}}{\alpha' + \sqrt{x}} + 2\arctan \frac{\sqrt{x}}{\alpha'} \right] \quad \left[\frac{a}{b} < 0\right]
\end{aligned}$$

**2.216**

1. $$\int \frac{x\sqrt{x}\, dx}{z_2} = \frac{2\sqrt{x}}{b} - \frac{a}{b} \int \frac{dx}{z_2\sqrt{x}} \qquad \text{(see } \mathbf{2.214})$$

2. $$\int \frac{x^2\sqrt{x}\, dx}{z_2} = \frac{2x\sqrt{x}}{3b} - \frac{a}{b} \int \frac{\sqrt{x}\, dx}{z_2} \qquad \text{(see } \mathbf{2.215})$$

3. $$\int \frac{dx}{z_2^2\sqrt{x}} = \frac{\sqrt{x}}{2az_2} + \frac{3}{4a} \int \frac{dx}{z_2\sqrt{x}} \qquad \text{(see } \mathbf{2.214})$$

4. $$\int \frac{\sqrt{x}\, dx}{z_2^2} = \frac{x\sqrt{x}}{2az_2} + \frac{1}{4a} \int \frac{\sqrt{x}\, dx}{z_2} \qquad \text{(see } \mathbf{2.215})$$

5. $$\int \frac{x\sqrt{x}\, dx}{z_2^2} = -\frac{\sqrt{x}}{2bz_2} + \frac{1}{4b} \int \frac{dx}{z_2\sqrt{x}} \qquad \text{(see } \mathbf{2.214})$$

6. $$\int \frac{x^2\sqrt{x}\, dx}{z_2^2} = -\frac{x\sqrt{x}}{2bz_2} + \frac{3}{4b} \int \frac{\sqrt{x}\, dx}{z_2} \qquad \text{(see } \mathbf{2.215})$$

7. $$\int \frac{dx}{z_2^3\sqrt{x}} = \left( \frac{1}{4az_2^2} + \frac{7}{16a^2z_2} \right) \sqrt{x} + \frac{21}{32a^2} \int \frac{dx}{z_2\sqrt{x}} \qquad \text{(see } \mathbf{2.214})$$

8. $$\int \frac{\sqrt{x}\, dx}{z_2^3} = \left( \frac{1}{4az_2^2} + \frac{5}{16a^2z_2} \right) x\sqrt{x} + \frac{5}{32a^2} \int \frac{\sqrt{x}\, dx}{z_2} \qquad \text{(see } \mathbf{2.215})$$

9. $$\int \frac{x\sqrt{x}\, dx}{z_2^3} = \frac{(bx^2 - 3a)\sqrt{x}}{16abz_2^2} + \frac{3}{32ab} \int \frac{dx}{z_2\sqrt{x}} \qquad \text{(see } \mathbf{2.214})$$

10. $$\int \frac{x^2\sqrt{x}\, dx}{z_2^3} = -\frac{2x\sqrt{x}}{5bz_2^2} + \frac{3a}{5b} \int \frac{\sqrt{x}\, dx}{z_2^3} \qquad \text{(see } \mathbf{2.216} \ 8)$$

**2.22–2.23 Forms containing $\sqrt[n]{(a+bx)^k}$**

**Notation:** $z = a + bx$.

**2.220** $$\int x^n \sqrt[l]{z^{lm+f}}\, dx = \left\{ \sum_{k=0}^{n} \frac{(-1)^k \binom{n}{k} z^{n-k} a^k}{ln - lk + l(m+1) + f} \right\} \frac{l\sqrt[l]{z^{l(m+1)+f}}}{b^{n+1}}$$

**The square root**

**2.221** $$\int x^n \sqrt{z^{2m-1}}\, dx = \left\{ \sum_{k=0}^{n} \frac{(-1)^k \binom{n}{k} z^{n-k} a^k}{2n - 2k + 2m + 1} \right\} \frac{2\sqrt{z^{2m+1}}}{b^{n+1}}$$

**2.222**

1. $$\int \frac{dx}{\sqrt{z}} = \frac{2}{b} \sqrt{z}$$

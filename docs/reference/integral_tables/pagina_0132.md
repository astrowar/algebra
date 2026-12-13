# Forms containing the binomial $a + bx^k$ and $\sqrt{x}$
**83** ... **2.214**

## 2.21 Forms containing the binomial $a + bx^k$ and $\sqrt{x}$

**Notation:** $z_1 = a + bx$.

**2.211**
$$\begin{aligned}
\int \frac{dx}{z_1 \sqrt{x}} &= \frac{2}{\sqrt{ab}} \arctan \sqrt{\frac{bx}{a}} & [ab > 0] \\
&= \frac{1}{i\sqrt{ab}} \ln \frac{a - bx + 2i\sqrt{xab}}{z_1} & [ab < 0]
\end{aligned}$$

**2.212**
$$\int \frac{x^m \sqrt{x}}{z_1}\, dx = 2\sqrt{x} \sum_{k=0}^{m} \frac{(-1)^k a^k x^{m-k}}{(2m - 2k + 1) b^{k+1}} + (-1)^{m+1} \frac{a^{m+1}}{b^{m+1}} \int \frac{dx}{z_1 \sqrt{x}}$$
(see **2.211**)

**2.213**

1. $$\int \frac{\sqrt{x}\, dx}{z_1} = \frac{2\sqrt{x}}{b} - \frac{a}{b} \int \frac{dx}{z_1 \sqrt{x}} \qquad \text{(see 2.211)}$$

2. $$\int \frac{x\sqrt{x}\, dx}{z_1} = \left(\frac{x}{3b} - \frac{a}{b^2}\right) 2\sqrt{x} + \frac{a^2}{b^2} \int \frac{dx}{z_1 \sqrt{x}} \qquad \text{(see 2.211)}$$

3. $$\int \frac{x^2\sqrt{x}\, dx}{z_1} = \left(\frac{x^2}{5b} - \frac{xa}{3b^2} + \frac{a^2}{b^3}\right) 2\sqrt{x} - \frac{a^3}{b^3} \int \frac{dx}{z_1 \sqrt{x}} \qquad \text{(see 2.211)}$$

4. $$\int \frac{dx}{z_1^2 \sqrt{x}} = \frac{\sqrt{x}}{a z_1} + \frac{1}{2a} \int \frac{dx}{z_1 \sqrt{x}} \qquad \text{(see 2.211)}$$

5. $$\int \frac{\sqrt{x}\, dx}{z_1^2} = -\frac{\sqrt{x}}{b z_1} + \frac{1}{2b} \int \frac{dx}{z_1 \sqrt{x}} \qquad \text{(see 2.211)}$$

6. $$\int \frac{x\sqrt{x}\, dx}{z_1^2} = \frac{2x\sqrt{x}}{b z_1} - \frac{3a}{b} \int \frac{\sqrt{x}\, dx}{z_1^2} \qquad \text{(see 2.213 5)}$$

7. $$\int \frac{x^2\sqrt{x}\, dx}{z_1^2} = \left(\frac{x^2}{3b} - \frac{5ax}{3b^2}\right) \frac{2\sqrt{x}}{z_1} + \frac{5a^2}{b^2} \int \frac{\sqrt{x}\, dx}{z_1^2} \qquad \text{(see 2.213 5)}$$

8. $$\int \frac{dx}{z_1^3 \sqrt{x}} = \left(\frac{1}{2a z_1^2} + \frac{3}{4a^2 z_1}\right) \sqrt{x} + \frac{3}{8a^2} \int \frac{dx}{z_1 \sqrt{x}} \qquad \text{(see 2.211)}$$

9. $$\int \frac{\sqrt{x}\, dx}{z_1^3} = \left(-\frac{1}{2b z_1^2} + \frac{1}{4ab z_1}\right) \sqrt{x} + \frac{1}{8ab} \int \frac{dx}{z_1 \sqrt{x}} \qquad \text{(see 2.211)}$$

10. $$\int \frac{x\sqrt{x}\, dx}{z_1^3} = -\frac{2x\sqrt{x}}{b z_1^2} + \frac{3a}{b} \int \frac{\sqrt{x}\, dx}{z_1^3} \qquad \text{(see 2.213 9)}$$

11. $$\int \frac{x^2\sqrt{x}\, dx}{z_1^3} = \left(\frac{x^2}{b} + \frac{5ax}{b^2}\right) \frac{2\sqrt{x}}{z_1^2} - \frac{15a^2}{b^2} \int \frac{\sqrt{x}\, dx}{z_1^3} \qquad \text{(see 2.213 9)}$$

**Notation:** $z_2 = a + bx^2, \quad \alpha = \sqrt[4]{\dfrac{a}{b}}, \quad \alpha' = \sqrt[4]{-\dfrac{a}{b}}$.

**2.214**
$$\begin{aligned}
\int \frac{dx}{z_2 \sqrt{x}} &= \frac{1}{b\alpha^3 \sqrt{2}} \left[ \ln \frac{x + \alpha\sqrt{2x} + \alpha^2}{\sqrt{z_2}} + \arctan \frac{\alpha\sqrt{2x}}{\alpha^2 - x} \right] & \left[\frac{a}{b} > 0\right] \\
&= \frac{1}{2b\alpha'^3} \left( \ln \frac{\alpha' - \sqrt{x}}{\alpha' + \sqrt{x}} - 2 \arctan \frac{\sqrt{x}}{\alpha'} \right) & \left[\frac{a}{b} < 0\right]
\end{aligned}$$

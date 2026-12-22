# Forms containing the binomial $a + b x^k$
**73** ... **2.133**

**2.129**

1. $$\int \frac{dx}{x z_3} = \frac{1}{3a} \ln \frac{x^3}{z_3}$$

2. $$\int \frac{dx}{x^2 z_3} = -\frac{1}{ax} - \frac{b}{a} \int \frac{x \, dx}{z_3} \quad \text{(see \textbf{2.126} 2)}$$

3. $$\int \frac{dx}{x^3 z_3} = -\frac{1}{2ax^2} - \frac{b}{a} \int \frac{dx}{z_3} \quad \text{(see \textbf{2.126} 1)}$$

**2.131**

1. $$\int \frac{dx}{x z_3^2} = \frac{1}{3a z_3} + \frac{1}{3a^2} \ln \frac{x^3}{z_3}$$

2. $$\int \frac{dx}{x^2 z_3^2} = -\left[ \frac{1}{ax} + \frac{4bx^2}{3a^2} \right] \frac{1}{z_3} - \frac{4b}{3a^2} \int \frac{x \, dx}{z_3} \quad \text{(see \textbf{2.126} 2)}$$

3. $$\int \frac{dx}{x^3 z_3^2} = -\left[ \frac{1}{2ax^2} + \frac{5bx}{6a^2} \right] \frac{1}{z_3} - \frac{5b}{3a^2} \int \frac{dx}{z_3} \quad \text{(see \textbf{2.126} 1)}$$

**Forms containing the binomial $z_4 = a + bx^4$**

**Notation:** $\alpha = \sqrt[4]{\frac{a}{b}} \quad \alpha' = \sqrt[4]{-\frac{a}{b}}$

**2.132**

1. $$\begin{aligned} \int \frac{dx}{z_4} &= \frac{\alpha}{4a\sqrt{2}} \left\{ \ln \frac{x^2 + \alpha x \sqrt{2} + \alpha^2}{x^2 - \alpha x \sqrt{2} + \alpha^2} + 2 \arctan \frac{\alpha x \sqrt{2}}{\alpha^2 - x^2} \right\} \quad \text{for } ab > 0 \quad \text{(see also \textbf{2.141} 4)} \\ &= \frac{\alpha'}{4a} \left\{ \ln \frac{x + \alpha'}{x - \alpha'} + 2 \arctan \frac{x}{\alpha'} \right\} \quad \text{for } ab < 0 \quad \text{(see also \textbf{2.143} 5)} \end{aligned}$$

2. $$\begin{aligned} \int \frac{x \, dx}{z_4} &= \frac{1}{2\sqrt{ab}} \arctan x^2 \sqrt{\frac{b}{a}} \quad \text{for } ab > 0 \quad \text{(see also \textbf{2.145} 4)} \\ &= \frac{1}{4i\sqrt{ab}} \ln \frac{a + x^2 i \sqrt{ab}}{a - x^2 i \sqrt{ab}} \quad \text{for } ab < 0 \quad \text{(see also \textbf{2.145} 8)} \end{aligned}$$

3. $$\begin{aligned} \int \frac{x^2 \, dx}{z_4} &= \frac{1}{4b\alpha\sqrt{2}} \left\{ \ln \frac{x^2 - \alpha x \sqrt{2} + \alpha^2}{x^2 + \alpha x \sqrt{2} + \alpha^2} + 2 \arctan \frac{\alpha x \sqrt{2}}{\alpha^2 - x^2} \right\} \quad \text{for } ab > 0 \\ &= -\frac{1}{4b\alpha'} \left\{ \ln \frac{x + \alpha'}{x - \alpha'} - 2 \arctan \frac{x}{\alpha'} \right\} \quad \text{for } ab < 0 \end{aligned}$$

4. $$\int \frac{x^3 \, dx}{z_4} = \frac{1}{4b} \ln z_4$$

**2.133**

1. $$\int \frac{x^n \, dx}{z_4^m} = \frac{x^{n+1}}{4a(m-1)z_4^{m-1}} + \frac{4m - n - 5}{4a(m-1)} \int \frac{x^n \, dx}{z_4^{m-1}} \quad \text{LA 134 (1)}$$

2. $$\int \frac{x^n \, dx}{z_4^m} = \frac{x^{n-3}}{z_4^{m-1}(n+1-4m)b} - \frac{(n-3)a}{b(n+1-4m)} \int \frac{x^{n-4} \, dx}{z_4^m}$$

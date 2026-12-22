# Rational Functions
**72** ... **2.125**

**Forms containing the binomial $z_3 = a + bx^3$**

Notation: $\alpha = \sqrt[3]{\frac{a}{b}}$

**2.125**

1. $$\int \frac{x^n \, dx}{z_3^m} = \frac{x^{n-2}}{z_3^{m-1}(n+1-3m)b} - \frac{(n-2)a}{b(n+1-3m)} \int \frac{x^{n-3} \, dx}{z_3^m}$$

2. $$\int \frac{x^n \, dx}{z_3^m} = \frac{x^{n+1}}{3a(m-1)z_3^{m-1}} - \frac{n+4-3m}{3a(m-1)} \int \frac{x^n \, dx}{z_3^{m-1}}$$ LA 133 (1)

**2.126**

1. $$\begin{aligned} \int \frac{dx}{z_3} = \frac{\alpha}{3a} \left\{ \frac{1}{2} \ln \frac{(x+\alpha)^2}{x^2 - \alpha x + \alpha^2} + \sqrt{3} \arctan \frac{x\sqrt{3}}{2\alpha - x} \right\} \\ = \frac{\alpha}{3a} \left\{ \frac{1}{2} \ln \frac{(x+\alpha)^2}{x^2 - \alpha x + \alpha^2} + \sqrt{3} \arctan \frac{2x - \alpha}{\alpha\sqrt{3}} \right\} \end{aligned}$$

(see also **2.141 3** and **2.143**)

2. $$\int \frac{x \, dx}{z_3} = -\frac{1}{3b\alpha} \left\{ \frac{1}{2} \ln \frac{(x+\alpha)^2}{x^2 - \alpha x + \alpha^2} - \sqrt{3} \arctan \frac{2x - \alpha}{\alpha\sqrt{3}} \right\}$$

(see also **2.145 3.** and **2.145 7**)

3. $$\int \frac{x^2 \, dx}{z_3} = \frac{1}{3b} \ln \left(1 + x^3 \alpha^{-3}\right) = \frac{1}{3b} \ln z_3$$

4. $$\int \frac{x^3 \, dx}{z_3} = \frac{x}{b} - \frac{a}{b} \int \frac{dx}{z_3}$$ (see **2.126 1**)

5. $$\int \frac{x^4 \, dx}{z_3} = \frac{x^2}{2b} - \frac{a}{b} \int \frac{x \, dx}{z_3}$$ (see **2.126 2**)

**2.127**

1. $$\int \frac{dx}{z_3^2} = \frac{x}{3az_3} + \frac{2}{3a} \int \frac{dx}{z_3}$$ (see **2.126 1**)

2. $$\int \frac{x \, dx}{z_3^2} = \frac{x^2}{3az_3} + \frac{1}{3a} \int \frac{x \, dx}{z_3}$$ (see **2.126 2**)

3. $$\int \frac{x^2 \, dx}{z_3^2} = -\frac{1}{3bz_3}$$

4. $$\int \frac{x^3 \, dx}{z_3^2} = -\frac{x}{3bz_3} + \frac{1}{3b} \int \frac{dx}{z_3}$$ (see **2.126 1**)

**2.128**

1. $$\int \frac{dx}{x^n z_3^m} = -\frac{1}{(n-1)ax^{n-1}z_3^{m-1}} - \frac{b(3m+n-4)}{a(n-1)} \int \frac{dx}{x^{n-3}z_3^m}$$

2. $$\int \frac{dx}{x^n z_3^m} = \frac{1}{3a(m-1)x^{n-1}z_3^{m-1}} + \frac{n+3m-4}{3a(m-1)} \int \frac{dx}{x^n z_3^{m-1}}$$ LA 133 (2)

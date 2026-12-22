# Arctangent and arccotangent with algebraic functions
**245** ... **2.859**

3.$^{9}$ $$\int x^2 \arctan \frac{x}{a} \, dx = \frac{x^3}{3} \arctan \frac{x}{a} + \frac{a^3}{6} \ln \left(x^2 + a^2\right) - \frac{ax^2}{6}$$

4.$^{9}$ $$\int x^2 \operatorname{arccot} \frac{x}{a} \, dx = -\frac{x^3}{3} \arctan \frac{x}{a} - \frac{a^3}{6} \ln \left(x^2 + a^2\right) + \frac{\pi x^3}{6} + \frac{ax^2}{6}$$

**2.854** $$\int \frac{1}{x^2} \arctan \frac{x}{a} \, dx = -\frac{1}{x} \arctan \frac{x}{a} - \frac{1}{2a} \ln \frac{a^2 + x^2}{x^2}$$

**2.855** $$\int \frac{\arctan x}{(\alpha + \beta x)^2} \, dx = \frac{1}{\alpha^2 + \beta^2} \left\{ \ln \frac{\alpha + \beta x}{\sqrt{1 + x^2}} - \frac{\beta - \alpha x}{\alpha + \beta x} \arctan x \right\}$$

**2.856**

1. $$\int \frac{x \arctan x}{1 + x^2} \, dx = \frac{1}{2} \arctan x \ln \left(1 + x^2\right) - \frac{1}{2} \int \frac{\ln \left(1 + x^2\right) \, dx}{1 + x^2}$$ TI (689)

2. $$\int \frac{x^2 \arctan x}{1 + x^2} \, dx = x \arctan x - \frac{1}{2} \ln \left(1 + x^2\right) - \frac{1}{2} (\arctan x)^2$$ TI (405)

3. $$\int \frac{x^3 \arctan x}{1 + x^2} \, dx = -\frac{1}{2} x + \frac{1}{2} \left(1 + x^2\right) \arctan x - \int \frac{x \arctan x}{1 + x^2} \, dx$$

(see **2.8511**)

4. $$\int \frac{x^4 \arctan x}{1 + x^2} \, dx = -\frac{1}{6} x^2 + \frac{2}{3} \ln \left(1 + x^2\right) + \left(\frac{x^3}{3} - x\right) \arctan x + \frac{1}{2} (\arctan x)^2$$

**2.857** $$\begin{aligned} \int \frac{\arctan x \, dx}{(1 + x^2)^{n+1}} = \left[ \sum_{k=1}^{n} \frac{(2n - 2k)!! (2n - 1)!!}{(2n)!! (2n - 2k + 1)!!} \frac{x}{(1 + x^2)^{n-k+1}} + \frac{1}{2} \frac{(2n - 1)!!}{(2)!!} \arctan x \right] \arctan x \\ + \frac{1}{2} \sum_{k=1}^{n} \frac{(2n - 1)!! (2n - 2k)!!}{(2n)!! (2n - 2k + 1)!! (n - k + 1)} \frac{1}{(1 + x^2)^{n-k+1}} \end{aligned}$$

**2.858** $$\int \frac{x \arctan x}{\sqrt{1 - x^2}} \, dx = -\sqrt{1 - x^2} \arctan x + \sqrt{2} \arctan \frac{x \sqrt{2}}{\sqrt{1 - x^2}} - \arcsin x$$

**2.859** $$\begin{aligned} \int \frac{\arctan x}{\sqrt{(a + bx^2)^3}} \, dx = \frac{x \arctan x}{a \sqrt{a + bx^2}} - \frac{1}{a \sqrt{b - a}} \arctan \sqrt{\frac{a + bx^2}{b - a}} \qquad [a < b] \\ = \frac{x \arctan x}{a \sqrt{a + bx^2}} + \frac{1}{2a \sqrt{a - b}} \ln \frac{\sqrt{a + bx^2} - \sqrt{a - b}}{\sqrt{a + bx^2} + \sqrt{a - b}} \qquad [a > b] \end{aligned}$$

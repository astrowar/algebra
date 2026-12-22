# Hyperbolic Functions
**120** ... **2.425**

5. $$\begin{aligned} \int \coth^{2n+1} x \, dx &= -\sum_{k=1}^{n} \frac{1}{2n} \binom{n}{k} \frac{1}{\sinh^{2k} x} + \ln \sinh x \\ &= -\sum_{k=1}^{n} \frac{\coth^{2n-2k+2} x}{2n - 2k + 2} + \ln \sinh x \end{aligned}$$

6. $$\int \coth^{2n} x \, dx = -\sum_{k=1}^{n} \frac{\coth^{2n-2k+1} x}{2n - 2k + 1} + x$$ GU (351)(14)

For formulas containing powers of $\tanh x$ and $\coth x$ equal to $n = 1, 2, 3, 4$, see **2.423** 17, **2.423** 22, **2.423** 27, **2.423** 32, **2.423** 33, **2.423** 38, **2.423** 43, **2.423** 48.

**Powers of hyperbolic functions and hyperbolic functions of linear functions of the argument**

**2.425**

1. $$\begin{aligned} \int \sinh(ax+b)\sinh(cx+d)\, dx &= \frac{1}{2(a+c)} \sinh[(a+c)x + b + d] \\ &\quad - \frac{1}{2(a-c)} \sinh[(a-c)x + b - d] \\ &\quad\quad \left[a^2 \neq c^2\right] \end{aligned}$$ GU (352)(2a)

2. $$\begin{aligned} \int \sinh(ax+b)\cosh(cx+d)\, dx &= \frac{1}{2(a+c)} \cosh[(a+c)x + b + d] \\ &\quad + \frac{1}{2(a-c)} \cosh[(a-c)x + b - d] \\ &\quad\quad \left[a^2 \neq c^2\right] \end{aligned}$$ GU (352)(2c)

3. $$\begin{aligned} \int \cosh(ax+b)\cosh(cx+d)\, dx &= \frac{1}{2(a+c)} \sinh[(a+c)x + b + d] \\ &\quad + \frac{1}{2(a-c)} \sinh[(a-c)x + b - d] \\ &\quad\quad \left[a^2 \neq c^2\right] \end{aligned}$$ GU (352)(2b)

When $a = c$:

4. $$\int \sinh(ax+b)\sinh(ax+d)\, dx = -\frac{x}{2} \cosh(b-d) + \frac{1}{4a} \sinh(2ax + b + d)$$ GU (352)(3a)

5. $$\int \sinh(ax+b)\cosh(ax+d)\, dx = \frac{x}{2} \sinh(b-d) + \frac{1}{4a} \cosh(2ax + b + d)$$ GU (352)(3c)

6. $$\int \cosh(ax+b)\cosh(ax+d)\, dx = \frac{x}{2} \cosh(b-d) + \frac{1}{4a} \sinh(2ax + b + d)$$ GU (352)(3b)

**2.426**

1. $$\begin{aligned} \int \sinh ax \sinh bx \sinh cx \, dx &= \frac{\cosh(a+b+c)x}{4(a+b+c)} - \frac{\cosh(-a+b+c)x}{4(-a+b+c)} \\ &\quad - \frac{\cosh(a-b+c)x}{4(a-b+c)} - \frac{\cosh(a+b-c)x}{4(a+b-c)} \end{aligned}$$ GU (352)(4a)

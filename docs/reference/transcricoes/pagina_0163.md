# Hyperbolic Functions
**114** ... **2.417**

**2.417**

1. $$\int \frac{\sinh^p x}{\cosh^{2n+1} x}\, dx = \frac{\sinh^{p+1} x}{2n} \left[ \begin{aligned} &\operatorname{sech}^{2n} x \\ &+ \sum_{k=1}^{n-1} \frac{(2n-p-1)(2n-p-3)\ldots(2n-p-2k+1)}{2^k (n-1)(n-2)\ldots(n-k)} \operatorname{sech}^{2n-2k} x \\ &+ \frac{(2n-p-1)(2n-p-3)\ldots(3-p)(1-p)}{2^n n!} \int \frac{\sinh^p x}{\cosh x}\, dx \end{aligned} \right]$$

This formula is applicable for arbitrary real $p$. For $n = 0$ and $p$ integral, we have

2. $$\begin{aligned} \int \frac{\sinh^{2m+1} x}{\cosh x}\, dx &= \sum_{k=1}^{m} \frac{(-1)^{m+k}}{2k} \sinh^{2k} x + (-1)^m \ln \cosh x \\ &= \sum_{k=1}^{m} \frac{(-1)^{m+k}}{2k} \binom{m}{k} \cosh^{2k} x + (-1)^m \ln \cosh x \qquad [m \ge 1] \end{aligned}$$

3. $$\int \frac{\sinh^{2m} x}{\cosh x}\, dx = \sum_{k=1}^{m} \frac{(-1)^{m+k}}{2k-1} \sinh^{2k-1} x + (-1)^m \arctan(\sinh x)$$

$$[m \ge 1]$$

4. $$\int \frac{dx}{\sinh^{2m+1} x \cosh x} = \sum_{k=1}^{m} \frac{(-1)^k \operatorname{cosech}^{2m-2k+2} x}{2m-2k+2} + (-1)^m \ln \tanh x$$

5. $$\int \frac{dx}{\sinh^{2m} x \cosh x} = \sum_{k=1}^{m} \frac{(-1)^k \operatorname{cosech}^{2m-2k+2} x}{2m-2k+1} + (-1)^m \arctan \sinh x$$

**2.418**

1. $$\int \frac{\cosh^p x}{\sinh^{2n} x}\, dx = -\frac{\cosh^{p+1} x}{2n-1} \left[ \begin{aligned} &\operatorname{cosech}^{2n-1} x \\ &+ \sum_{k=1}^{n-1} \frac{(-1)^k (2n-p-2)(2n-p-4)\ldots(2n-p-2k)}{(2n-3)(2n-5)\ldots(2n-2k-1)} \operatorname{cosech}^{2n-2k-1} x \\ &+ \frac{(-1)^n (2n-p-2)(2n-p-4)\ldots(-p+2)(-p)}{(2n-1)!!} \int \cosh^p x\, dx \end{aligned} \right]$$

This formula is applicable for arbitrary real $p$. For the integral $\int \cosh^p x\, dx$, where $p$ is a natural number, see **2.413** 2 and **2.413** 3. If $p$ is a negative integer, we have for this integral:

2. $$\int \frac{dx}{\cosh^{2m} x} = \frac{\sinh x}{2m-1} \left\{ \operatorname{sech}^{2m-1} x + \sum_{k=1}^{m-1} \frac{2^k (m-1)(m-2)\ldots(m-k)}{(2m-3)(2m-5)\ldots(2m-2k-1)} \operatorname{sech}^{2m-2k-1} x \right\}$$

3. $$\int \frac{dx}{\cosh^{2m+1} x} = \frac{\sinh x}{2m} \left\{ \begin{aligned} &\operatorname{sech}^{2m} x + \sum_{k=1}^{m-1} \frac{(2m-1)(2m-3)\ldots(2m-2k+1)}{2^k (m-1)(m-2)\ldots(m-k)} \operatorname{sech}^{2m-2k} x \\ &+ \frac{(2m-1)!!}{(2m)!!} \arctan \sinh x \end{aligned} \right\}$$

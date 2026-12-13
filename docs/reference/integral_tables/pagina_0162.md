# Powers of hyperbolic functions
**113** ... **2.416**

10. $$\int \sinh x \cosh^3 x \, dx = \frac{1}{4} \cosh^4 x$$

11. $$\int \sinh^2 x \cosh^3 x \, dx = \frac{1}{5} \left( \cosh^2 x + \frac{2}{3} \right) \sinh^3 x$$

12. $$\begin{aligned} \int \sinh^3 x \cosh^3 x \, dx &= -\frac{3}{64} \cosh 2x + \frac{1}{192} \cosh 6x = \frac{1}{48} \cosh^3 2x - \frac{1}{16} \cosh 2x \\ &= \frac{\sinh^6 x}{6} + \frac{\sinh^4 x}{4} = \frac{\cosh^6 x}{6} - \frac{\cosh^4 x}{4} \end{aligned}$$

13. $$\int \sinh^4 x \cosh^3 x \, dx = \frac{1}{7} \sinh^3 x \left( \cosh^4 x - \frac{3}{5} \cosh^2 x - \frac{2}{5} \right) = \frac{1}{7} \left( \cosh^2 x + \frac{2}{5} \right) \sinh^5 x$$

14. $$\int \sinh x \cosh^4 x \, dx = \frac{1}{5} \cosh^5 x$$

15. $$\int \sinh^2 x \cosh^4 x \, dx = -\frac{x}{16} - \frac{1}{64} \sinh 2x + \frac{1}{64} \sinh 4x + \frac{1}{192} \sinh 6x$$

16. $$\int \sinh^3 x \cosh^4 x \, dx = \frac{1}{7} \cosh^3 x \left( \sinh^4 x + \frac{3}{5} \sinh^2 x - \frac{2}{5} \right) = \frac{1}{7} \left( \sinh^2 x - \frac{2}{5} \right) \cosh^5 x$$

17. $$\int \sinh^4 x \cosh^4 x \, dx = \frac{3x}{128} - \frac{1}{128} \sinh 4x + \frac{1}{1024} \sinh 8x$$

**2.416**

1.$^{10}$ $$\begin{aligned} \int \frac{\sinh^p x}{\cosh^{2n} x} \, dx &= \frac{\sinh^{p+1} x}{2n-1} \left[ \operatorname{sech}^{2n-1} x \right. \\ &\quad + \sum_{k=1}^{n-1} \frac{(2n-p-2)(2n-p-4) \ldots (2n-p-2k)}{(2n-3)(2n-5) \ldots (2n-2k-1)} \operatorname{sech}^{2n-2k-1} x \right] \\ &\quad \left. + \frac{(2n-p-2)(2n-p-4) \ldots (-p+2)(-p)}{(2n-1)!!} \int \sinh^p x \, dx \right. \end{aligned}$$

This formula is applicable for arbitrary real $p$. For $\int \sinh^p x \, dx$, where $p$ is a natural number, see **2.412** 2 and **2.412** 3. For $n = 0$ and $p$ a negative integer, we have for this integral:

2. $$\begin{aligned} \int \frac{dx}{\sinh^{2m} x} &= \frac{\cosh x}{2m-1} \left[ -\operatorname{cosech}^{2m-1} x \right. \\ &\quad + \sum_{k=1}^{m-1} (-1)^{k-1} \cdot \frac{2^k (m-1)(m-2) \ldots (m-k)}{(2m-3)(2m-5) \ldots (2m-2k-1)} \operatorname{cosech}^{2m-2k-1} x \right] \end{aligned}$$

3. $$\begin{aligned} \int \frac{dx}{\sinh^{2m+1} x} &= \frac{\cosh x}{2m} \left[ -\operatorname{cosech}^{2m} x \right. \\ &\quad + \sum_{k=1}^{m-1} (-1)^{k-1} \cdot \frac{(2m-1)(2m-3) \ldots (2m-2k+1)}{2^k (m-1)(m-2) \ldots (m-k)} \operatorname{cosech}^{2m-2k} x \right] \\ &\quad \left. + (-1)^m \frac{(2m-1)!!}{(2m)!!} \ln \tanh \frac{x}{2} \right. \end{aligned}$$

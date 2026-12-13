# Powers of hyperbolic functions
**111** ... **2.414**

**2.413**

1. $$\begin{aligned} \int \cosh^p x \sinh^{2n} x \, dx &= \frac{\cosh^{p+1} x}{2n+p} \left[ \sinh^{2n-1} x \right. \\ &\quad + \left. \sum_{k=1}^{n-1} (-1)^k \frac{(2n-1)(2n-3)\ldots(2n-2k+1)\sinh^{2n-2k-1} x}{(2n+p-2)(2n+p-4)\ldots(2n+p-2k)} \right] \\ &\quad + (-1)^n \frac{(2n-1)!!}{(2n+p)(2n+p-2)\ldots(p+2)} \int \cosh^p x \, dx \end{aligned}$$

This formula is applicable for arbitrary real $p$, except for the following negative even integers: $-2$, $-4$, $\ldots$, $-2n$. If $p$ is a natural number and $n=0$, we have

2. $$\int \cosh^{2m} x \, dx = \binom{2m}{m} \frac{x}{2^{2m}} + \frac{1}{2^{2m-1}} \sum_{k=0}^{m-1} \binom{2m}{k} \frac{\sinh(2m-2k)x}{2m-2k}$$ TI (541)

3. $$\int \cosh^{2m+1} x \, dx = \frac{1}{2^{2m}} \sum_{k=0}^{m} \binom{2m+1}{k} \frac{\sinh(2m-2k+1)x}{2m-2k+1}$$ TI (542)
$$= \sum_{k=0}^{m} \binom{m}{k} \frac{\sinh^{2k+1} x}{2k+1}$$ GU (351) (8)

4. $$\begin{aligned} \int \cosh^p x \sinh^{2n+1} x \, dx &= \frac{\cosh^{p+1} x}{2n+p+1} \left[ \sinh^{2n} x \right. \\ &\quad + \left. \sum_{k=1}^{n} (-1)^k \frac{2^k n(n-1)\ldots(n-k+1)\sinh^{2n-2k} x}{(2n+p-1)(2n+p-3)\ldots(2n+p-2k+1)} \right] \end{aligned}$$

This formula is applicable for arbitrary real $p$, except for the following negative odd integers: $-1$, $-3$, $\ldots$, $-(2n+1)$.

**2.414**

1. $$\int \sinh ax \, dx = \frac{1}{a} \cosh ax$$

2. $$\int \sinh^2 ax \, dx = \frac{1}{4a} \sinh 2ax - \frac{x}{2}$$

3. $$\int \sinh^3 x \, dx = -\frac{3}{4} \cosh x + \frac{1}{12} \cosh 3x = \frac{1}{3} \cosh^3 x - \cosh x$$

4. $$\int \sinh^4 x \, dx = \frac{3}{8} x - \frac{1}{4} \sinh 2x + \frac{1}{32} \sinh 4x = \frac{3}{8} x - \frac{3}{8} \sinh x \cosh x + \frac{1}{4} \sinh^3 x \cosh x$$

5. $$\begin{aligned} \int \sinh^5 x \, dx &= \frac{5}{8} \cosh x - \frac{5}{48} \cosh 3x + \frac{1}{80} \cosh 5x \\ &= \frac{4}{5} \cosh x + \frac{1}{5} \sinh^4 x \cosh x - \frac{4}{15} \cosh^3 x \end{aligned}$$

6. $$\begin{aligned} \int \sinh^6 x \, dx &= -\frac{5}{16} x + \frac{15}{64} \sinh 2x - \frac{3}{64} \sinh 4x + \frac{1}{192} \sinh 6x \\ &= -\frac{5}{16} x + \frac{1}{6} \sinh^5 x \cosh x - \frac{5}{24} \sinh^3 x \cosh x + \frac{5}{16} \sinh x \cosh x \end{aligned}$$

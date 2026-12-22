# Hyperbolic Functions
**140** ... **2.472**

2. $$\int x^n \sinh^{2m} x\, dx = (-1)^m \binom{2m}{m} \frac{x^{n+1}}{2^{2m}(n+1)} + \frac{1}{2^{2m-1}} \sum_{k=0}^{m-1} (-1)^k \binom{2m}{k} \int x^n \cosh(2m-2k)x\, dx$$

3. $$\int x^n \sinh^{2m+1} x\, dx = \frac{1}{2^{2m}} \sum_{k=0}^{m} (-1)^k \binom{2m+1}{k} \int x^n \sinh(2m-2k+1)x\, dx$$

4. $$\int x^n \cosh^{2m} x\, dx = \binom{2m}{m} \frac{x^{n+1}}{2^{2m}(n+1)} + \frac{1}{2^{2m-1}} \sum_{k=0}^{m-1} \binom{2m}{k} \int x^n \cosh(2m-2k)x\, dx$$

5. $$\int x^n \cosh^{2m+1} x\, dx = \frac{1}{2^{2m}} \sum_{k=0}^{m} \binom{2m+1}{k} \int x^n \cosh(2m-2k+1)x\, dx$$

**2.472**

1. $$\begin{aligned} \int x^n \sinh x\, dx =\; & x^n \cosh x - n \int x^{n-1} \cosh x\, dx \\ =\; & x^n \cosh x - n x^{n-1} \sinh x + n(n-1) \int x^{n-2} \sinh x\, dx \end{aligned}$$

2. $$\begin{aligned} \int x^n \cosh x\, dx =\; & x^n \sinh x - n \int x^{n-1} \sinh x\, dx \\ =\; & x^n \sinh x - n x^{n-1} \cosh x + n(n-1) \int x^{n-2} \cosh x\, dx \end{aligned}$$

3. $$\int x^{2n} \sinh x\, dx = (2n)! \left\{ \sum_{k=0}^{n} \frac{x^{2k}}{(2k)!} \cosh x - \sum_{k=1}^{n} \frac{x^{2k-1}}{(2k-1)!} \sinh x \right\}$$

4. $$\int x^{2n+1} \sinh x\, dx = (2n+1)! \sum_{k=0}^{n} \left\{ \frac{x^{2k+1}}{(2k+1)!} \cosh x - \frac{x^{2k}}{(2k)!} \sinh x \right\}$$

5.$^{11}$ $$\int x^{2n} \cosh x\, dx = (2n)! \left\{ \sum_{k=0}^{n} \frac{x^{2k}}{(2k)!} \sinh x - \sum_{k=1}^{n} \frac{x^{2k-1}}{(2k-1)!} \cosh x \right\}$$

6. $$\int x^{2n+1} \cosh x\, dx = (2n+1)! \sum_{k=0}^{n} \left\{ \frac{x^{2k+1}}{(2k+1)!} \sinh x - \frac{x^{2k}}{(2k)!} \cosh x \right\}$$

7. $$\int x \sinh x\, dx = x \cosh x - \sinh x$$

8. $$\int x^2 \sinh x\, dx = (x^2+2) \cosh x - 2x \sinh x$$

9. $$\int x \cosh x\, dx = x \sinh x - \cosh x$$

10. $$\int x^2 \cosh x\, dx = (x^2+2) \sinh x - 2x \cosh x$$

**2.473** **Notation:** $z_1 = a + bx$

1. $$\int z_1 \sinh kx\, dx = \frac{1}{k} z_1 \cosh kx - \frac{b}{k^2} \sinh kx$$

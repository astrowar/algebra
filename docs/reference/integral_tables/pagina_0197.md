# Hyperbolic Functions
**148** ... **2.479**

**2.479**

1. $$\int x^p \frac{\sinh^{2m} x}{\cosh^n x}\, dx = \sum_{k=0}^{m} (-1)^{m+k} \binom{m}{k} \int \frac{x^p\, dx}{\cosh^{n-2k} x} \quad \text{(see 4.477 2)}$$

2. $$\int x^p \frac{\sinh^{2m+1} x}{\cosh^n x}\, dx = \sum_{k=0}^{m} (-1)^{m+k} \binom{m}{k} \int x^p \frac{\sinh x}{\cosh^{n-2k} x}\, dx$$
$$[n > 1] \quad \text{(see 2.479 3)}$$

3. $$\int x^p \frac{\sinh x}{\cosh^n x}\, dx = -\frac{x^p}{(n-1)\cosh^{n-1} x} + \frac{p}{n-1} \int \frac{x^{p-1}\, dx}{\cosh^{n-1} x}$$
$$[n > 1] \quad \text{(see 2.477 2)} \quad \text{GU (353)(12)}$$

4. $$\int x^p \frac{\cosh^{2m} x}{\sinh^n x}\, dx = \sum_{k=0}^{m} \binom{m}{k} \int \frac{x^p \cosh x}{\sinh^{n-2k} x} \quad \text{(see 2.477 1)}$$

5. $$\int x^p \frac{\cosh^{2m+1} x}{\sinh^n x}\, dx = \sum_{k=0}^{m} \binom{m}{k} \int \frac{x^p \cosh x}{\sinh^{n-2k} x}\, dx \quad \text{(see 2.479 6)}$$

6. $$\int x^p \frac{\cosh x}{\sinh^n x}\, dx = -\frac{x^p}{(n-1)\sinh^{n-1} x} + \frac{p}{n-1} \int \frac{x^{p-1}\, dx}{\sinh^{n-1} x}$$
$$[n > 1] \quad \text{(see 2.477 1)} \quad \text{GU (353)(13c)}$$

7. $$\int x^p \tanh x\, dx = \sum_{k=1}^{\infty} \frac{2^{2k}(2^{2k}-1)B_{2k}}{(2k+p)(2k)!} x^{p+2k} \quad \left[p > -1,\ \ |x| < \frac{\pi}{2}\right] \quad \text{GU (353)(12d)}$$

8. $$\int x^p \coth x\, dx = \sum_{k=0}^{\infty} \frac{2^{2k} B_{2k}}{(p+2k)(2k)!} x^{p+2k} \quad [p \geqslant +1,\ \ |x| < \pi] \quad \text{GU (353)(13d)}$$

9. $$\int \frac{x \cosh x}{\sinh^2 x}\, dx = \ln \tanh \frac{x}{2} - \frac{x}{\sinh x}$$

10. $$\int \frac{x \sinh x}{\cosh^2 x}\, dx = -\frac{x}{\cosh x} + \arctan(\sinh x) \quad \text{MZ 263}$$

**2.48 Combinations of hyperbolic functions, exponentials, and powers**

**2.481**

1. $$\int e^{ax} \sinh(bx+c)\, dx = \frac{e^{ax}}{a^2-b^2} [a \sinh(bx+c) - b \cosh(bx+c)]$$
$$[a^2 \neq b^2]$$

2. $$\int e^{ax} \cosh(bx+c)\, dx = \frac{e^{ax}}{a^2-b^2} [a \cosh(bx+c) - b \sinh(bx+c)]$$
$$[a^2 \neq b^2]$$

# Powers of hyperbolic functions
**123** ... **2.433**

**2.431**

1. $$\int \cosh^p x \cosh ax \, dx = \frac{1}{p+a} \left\{ \cosh^p x \sinh ax + p \int \cosh^{p-1} x \cosh(a-1)x \, dx \right\}$$

2. $$\begin{aligned} \int \cosh^p x \cosh(2n+1)x \, dx = \frac{\Gamma(p+1)}{\Gamma\left(\frac{p+3}{2}+n\right)} \Bigg[ &\sum_{k=0}^{n-1} \frac{\Gamma\left(\frac{p+1}{2}+n-k\right)}{2^{k+1}\Gamma(p-k+1)} \cosh^{p-k} x \sinh(2n-k+1)x \\ &+ \frac{\Gamma\left(\frac{p+3}{2}\right)}{2^n \Gamma(p-n+1)} \int \cosh^{p-n} x \cosh(n+1)x \, dx \Bigg] \end{aligned}$$

$[p \text{ is not a negative integer}]$

3. $$\begin{aligned} \int \cosh^p x \cosh 2nx \, dx = \frac{\Gamma(p+1)}{\Gamma\left(\frac{p}{2}+n+1\right)} \Bigg[ &\sum_{k=0}^{n-1} \frac{\Gamma\left(\frac{p}{2}+n-k\right)}{2^{k+1}\Gamma(p-k+1)} \cosh^{p-k} x \sinh(2n-k)x \\ &+ \frac{\Gamma\left(\frac{p}{2}+1\right)}{2^n \Gamma(p-n+1)} \cosh^{p-n} x \cosh nx \, dx \Bigg] \end{aligned}$$

$[p \text{ is not a negative integer}]$ GU (352)(8)a

**2.432**

1. $$\int \sinh(n+1)x \sinh^{n-1} x \, dx = \frac{1}{n} \sinh^n x \sinh nx$$

2. $$\int \sinh(n+1)x \cosh^{n-1} x \, dx = \frac{1}{n} \cosh^n x \cosh nx$$

3. $$\int \cosh(n+1)x \sinh^{n-1} x \, dx = \frac{1}{n} \sinh^n x \cosh nx$$

4. $$\int \cosh(n+1)x \cosh^{n-1} x \, dx = \frac{1}{n} \cosh^n x \sinh nx$$

**2.433**

1. $$\int \frac{\sinh(2n+1)x}{\sinh x} \, dx = 2 \sum_{k=0}^{n-1} \frac{\sinh(2n-2k)x}{2n-2k} + x$$

2. $$\int \frac{\sinh 2nx}{\sinh x} \, dx = 2 \sum_{k=0}^{n-1} \frac{\sinh(2n-2k-1)x}{2n-2k-1}$$ GU (352)(5d)

3. $$\int \frac{\cosh(2n+1)x}{\sinh x} \, dx = 2 \sum_{k=0}^{n-1} \frac{\cosh(2n-2k)x}{2n-2k} + \ln \sinh x$$

4. $$\int \frac{\cosh 2nx}{\sinh x} \, dx = 2 \sum_{k=0}^{n-1} \frac{\cosh(2n-2k-1)x}{2n-2k-1} + \ln \tanh \frac{x}{2}$$ GU (352)(6d)

5. $$\int \frac{\sinh(2n+1)x}{\cosh x} \, dx = 2 \sum_{k=0}^{n-1} (-1)^k \frac{\cosh(2n-2k)x}{2n-2k} + (-1)^n \ln \cosh x$$

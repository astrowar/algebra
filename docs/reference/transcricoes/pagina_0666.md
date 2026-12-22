# Multiple integrals
**617** ... **4.648**

**4.645** Suppose that two functions $f\left(x_{1},x_{2},\ldots ,x_{n}\right)$ and $g\left(x_{1},x_{2},\ldots ,x_{n}\right)$ are continuous in a closed, bounded region $D$ and that the smallest and greatest values of the function $g$ in $D$ are $m$ and $M$, respectively. Let $\varphi(u)$ denote a function that is continuous for $m \leq u \leq \mathrm{M}$. We denote by $\psi(u)$ the integral

1. $$\psi(u) = \int\int \cdots \int_{m \leq g(x_{1},x_{2},\ldots ,x_{n}) \leq u} f\left(x_{1},x_{2},\ldots ,x_{n}\right)\,dx_{1}\,dx_{2}\ldots \,dx_{n},$$

over that portion of the region $D$ on which the inequality $m \leq g\left(x_{1},x_{2},\ldots ,x_{n}\right) \leq u$ is satisfied. Then

2. $$\int\int \cdots \int_{m \leq g(x_{1},x_{2},\ldots ,x_{n}) \leq M} f\left(x_{1},x_{2},\ldots ,x_{n}\right) \varphi\left[g\left(x_{1},x_{2},\ldots ,x_{n}\right)\right]\,dx_{1}\,dx_{2}\ldots \,dx_{n}$$
$$= (S)\int_{m}^{M}\varphi(u)d\psi(u) = (R)\int_{m}^{M}\varphi(u)\frac{d\psi(u)}{du}\,du$$

where the middle integral must be understood in the sense of Stieltjes. If the derivative $\frac{d\psi}{du}$ exists and is continuous, the Riemann integral on the right exists.

$M$ may be $+\infty$ in formulas **4.645** 2, in which case $\int_{m}^{+\infty}$ should be understood to mean $\lim_{M \to +\infty}\int_{m}^{M}$.

**4.646**$^{8}$ $$\int\int \cdots \int_{\substack{x_{1} \geq 0, x_{2} \geq 0, \ldots, x_{n} \geq 0 \\ x_{1}+x_{2}+\cdots +x_{n} \leq 1}} \frac{x_{1}^{p_{1}-1}x_{2}^{p_{2}-1}\ldots x_{n}^{p_{n}-1}}{(q_{1}x_{1} + q_{2}x_{2} + \cdots + q_{n}x_{n})^{r}}\,dx_{1}\,dx_{2}\ldots \,dx_{n}$$
$$= \frac{\Gamma\left(p_{1}\right)\Gamma\left(p_{2}\right)\ldots \Gamma\left(p_{n}\right)}{\Gamma\left(p_{1}+p_{2}+\cdots +p_{n}-r+1\right)\Gamma(r)} \int_{0}^{\infty} \frac{x^{r-1}\,dx}{(1+q_{1}x)^{p_{1}}(1+q_{2}x)^{p_{2}}\ldots (1+q_{n}x)^{p_{n}}}$$
$$= [p_{1} > 0, \quad p_{2} > 0, \ldots, p_{n} > 0, \quad q_{1} > 0, \quad q_{2} > 0, \ldots, q_{n} > 0, \quad p_{1}+p_{2}+\cdots +p_{n} > r > 0]$$

FI III 493

**4.647** $$\int\int \cdots \int_{0 \leq x_{1}^{2}+x_{2}^{2}+\cdots +x_{n}^{2} \leq 1} \exp\left\{\frac{p_{1}x_{1} + p_{2}x_{2} + \cdots + p_{n}x_{n}}{\sqrt{x_{1}^{2}+x_{2}^{2}+\cdots +x_{n}^{2}}}\right\}\,dx_{1}\,dx_{2}\ldots \,dx_{n}$$
$$= \frac{2\sqrt{\pi^{n}}}{n\left(p_{1}^{2}+p_{2}^{2}+\cdots +p_{n}^{2}\right)^{\frac{n}{4}-\frac{1}{2}}} I_{\frac{n}{2}-1}\left(\sqrt{p_{1}^{2}+p_{2}^{2}+\cdots +p_{n}^{2}}\right)$$

FI III 495

**4.648**$^{8}$ $$\int_{0}^{\infty}\int_{0}^{\infty}\cdots \int_{0}^{\infty} \exp\left[-\left(x_{1}+x_{2}+\cdots +x_{n} + \frac{\lambda^{n+1}}{x_{1}x_{2}\ldots x_{n}}\right)\right]$$
$$\times x c_{1}^{\frac{1}{n+1}-1} x_{2}^{\frac{2}{n+1}-1} \ldots x_{n}^{\frac{n}{n+1}-1}\,dx_{1}\,dx_{2}\ldots \,dx_{n}$$
$$= \frac{1}{\sqrt{n+1}}(2\pi)^{\frac{n}{2}}e^{-(n+1)\lambda}$$

FI III 496

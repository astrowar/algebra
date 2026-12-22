# Hyperbolic Functions
**110** ... **2.411**

## 2.4 Hyperbolic Functions

### 2.41–2.43 Powers of $\sinh x$, $\cosh x$, $\tanh x$, and $\coth x$

**2.411**
$$
\begin{aligned}
\int \sinh^p x \cosh^q x \, dx = \frac{\sinh^{p+1} x \cosh^{q-1} x}{p+q} &+ \frac{q-1}{p+q} \int \sinh^p x \cosh^{q-2} x \, dx \\
= \frac{\sinh^{p-1} x \cosh^{q+1} x}{p+q} &- \frac{p-1}{p+q} \int \sinh^{p-2} x \cosh^q x \, dx \\
= \frac{\sinh^{p-1} x \cosh^{q+1} x}{q+1} &- \frac{p-1}{q+1} \int \sinh^{p-2} x \cosh^{q+2} x \, dx \\
= \frac{\sinh^{p+1} x \cosh^{q-1} x}{p+1} &- \frac{q-1}{p+1} \int \sinh^{p+2} x \cosh^{q-2} x \, dx \\
= \frac{\sinh^{p+1} x \cosh^{q+1} x}{p+1} &- \frac{p+q+2}{p+1} \int \sinh^{p+2} x \cosh^q x \, dx \\
= -\frac{\sinh^{p+1} x \cosh^{q+1} x}{q+1} &+ \frac{p+q+2}{q+1} \int \sinh^p x \cosh^{q+2} x \, dx
\end{aligned}
$$

**2.412**

1. $$
\begin{aligned}
\int \sinh^p x \cosh^{2n} x \, dx = \frac{\sinh^{p+1} x}{2n+p} \Bigg[ &\cosh^{2n-1} x \\
&+ \sum_{k=1}^{n-1} \frac{(2n-1)(2n-3)\dots(2n-2k+1)}{(2n+p-2)(2n+p-4)\dots(2n+p-2k)} \cosh^{2n-2k-1} x \Bigg] \\
&+ \frac{(2n-1)!!}{(2n+p)(2n+p-2)\dots(p+2)} \int \sinh^p x \, dx
\end{aligned}
$$
This formula is applicable for arbitrary real $p$, except for the following negative even integers: $-2$, $-4$, $\dots$, $-2n$. If $p$ is a natural number and $n=0$, we have

2. $$\int \sinh^{2m} x \, dx = (-1)^m \binom{2m}{m} \frac{x}{2^{2m}} + \frac{1}{2^{2m-1}} \sum_{k=0}^{m-1} (-1)^k \binom{2m}{k} \frac{\sinh(2m-2k)x}{2m-2k} \quad \text{TI (543)}$$

3. $$
\begin{aligned}
\int \sinh^{2m+1} x \, dx &= \frac{1}{2^{2m}} \sum_{k=0}^{m} (-1)^k \binom{2m+1}{k} \frac{\cosh(2m-2k+1)x}{2m-2k+1}; \quad \text{TI (544)} \\
&= (-1)^n \sum_{k=0}^{m} (-1)^k \binom{m}{k} \frac{\cosh^{2k+1} x}{2k+1} \quad \text{GU (351) (5)}
\end{aligned}
$$

4. $$
\begin{aligned}
\int \sinh^p x \cosh^{2n+1} x \, dx &= \frac{\sinh^{p+1} x}{2n+p+1} \Bigg\{ \cosh^{2n} x + \sum_{k=1}^{n} \frac{2^k n(n-1)\dots(n-k+1) \cosh^{2n-2k} x}{(2n+p-1)(2n+p-3)\dots(2n+p-2k+1)} \Bigg\}
\end{aligned}
$$
This formula is applicable for arbitrary real $p$, except for the following negative odd integers: $-1$, $-3$, $\dots$, $-(2n+1)$.

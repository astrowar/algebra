# Trigonometric Functions
**152** ... **2.511**

**2.511**

1. $$\begin{aligned} \int \sin^p x \cos^{2n} x \, dx \\ = \frac{\sin^{p+1} x}{2n+p} \left\{ \cos^{2n-1} x + \sum_{k=1}^{n-1} \frac{(2n-1)(2n-3)\ldots(2n-2k+1)\cos^{2n-2k-1} x}{(2n+p-2)(2n+p-4)\ldots(2n+p-2k)} \right\} \\ + \frac{(2n-1)!!}{(2n+p)(2n+p-2)\ldots(p+2)} \int \sin^p x \, dx \end{aligned}$$

This formula is applicable for arbitrary real $p$, except for the following negative even integers: $-2$, $-4$, $\ldots$, $-2n$. If $p$ is a natural number and $n=0$, we have:

2. $$\begin{aligned} \int \sin^{2l} x \, dx \\ = - \frac{\cos x}{2l} \left\{ \sin^{2l-1} x + \sum_{k=1}^{l-1} \frac{(2l-1)(2l-3)\ldots(2l-2k+1)}{2^k(l-1)(l-2)\ldots(l-k)} \sin^{2l-2k-1} x \right\} \\ + \frac{(2l-1)!!}{2^l l!} x \end{aligned}$$

(see also **2.513 1**)

TI (232)

3. $$\int \sin^{2l+1} x \, dx = - \frac{\cos x}{2l+1} \left\{ \sin^{2l} x + \sum_{k=0}^{l-1} \frac{2^{k+1} l(l-1)\ldots(l-k)}{(2l-1)(2l-3)\ldots(2l-2k-1)} \sin^{2l-2k-2} x \right\}$$

(see also **2.513 2**)

TI (233)

4. $$\int \sin^p x \cos^{2n+1} x \, dx = \frac{\sin^{p+1} x}{2n+p+1} \left\{ \cos^{2n} x + \sum_{k=1}^{n} \frac{2^k n(n-1)\ldots(n-k+1)\cos^{2n-2k} x}{(2n+p-1)(2n+p-3)\ldots(2n+p-2k+1)} \right\}$$

This formula is applicable for arbitrary real $p$, except for the negative odd integers: $-1$, $-3$, $\ldots$, $-(2n+1)$.

**2.512**

1. $$\begin{aligned} \int \cos^p x \sin^{2n} x \, dx \\ = - \frac{\cos^{p+1} x}{2n+p} \left\{ \sin^{2n-1} x + \sum_{k=1}^{n-1} \frac{(2n-1)(2n-3)\ldots(2n-2k+1)\sin^{2n-2k-1} x}{(2n+p-2)(2n+p-4)\ldots(2n+p-2k)} \right\} \\ + \frac{(2n-1)!!}{(2n+p)(2n+p-2)\ldots(p+2)} \int \cos^p x \, dx \end{aligned}$$

This formula is applicable for arbitrary real $p$, except for the following negative even integers: $-2$, $-4$, $\ldots$, $-2n$. If $p$ is a natural number and $n=0$, we have

2. $$\begin{aligned} \int \cos^{2l} x \, dx = \frac{\sin x}{2l} \left\{ \cos^{2l-1} x + \sum_{k=1}^{l-1} \frac{(2l-1)(2l-3)\ldots(2l-2k+1)}{2^k(l-1)(l-2)\ldots(l-k)} \cos^{2l-2k-1} x \right\} \\ + \frac{(2l-1)!!}{2^l l!} x \end{aligned}$$

(see also **2.513 3**)

TI (230)

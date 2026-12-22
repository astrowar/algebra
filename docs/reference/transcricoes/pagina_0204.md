# Powers of trigonometric functions
**155** ... **2.516**

26. $$\int \sin^3 x \cos^3 x \, dx = \frac{1}{32} \left( \frac{1}{6} \cos 6x - \frac{3}{2} \cos 2x \right)$$

27. $$\int \sin^3 x \cos^4 x \, dx = \frac{1}{7} \cos^3 x \left( -\frac{2}{5} - \frac{3}{5} \sin^2 x + \sin^4 x \right)$$

28. $$\int \sin^4 x \cos x \, dx = \frac{\sin^5 x}{5}$$

29. $$\int \sin^4 x \cos^2 x \, dx = \frac{1}{16}x - \frac{1}{64} \sin 2x - \frac{1}{64} \sin 4x + \frac{1}{192} \sin 6x$$

30. $$\int \sin^4 x \cos^3 x \, dx = \frac{1}{7} \sin^3 x \left( \frac{2}{5} + \frac{3}{5} \cos^2 x - \cos^4 x \right)$$

31. $$\int \sin^4 x \cos^4 x \, dx = \frac{3}{128}x - \frac{1}{128} \sin 4x + \frac{1}{1024} \sin 8x$$

**2.514** $$\int \frac{\sin^p x}{\cos^{2n} x} \, dx$$
$$
\begin{aligned}
= \frac{\sin^{p+1} x}{2n-1} \quad & \Bigg\{ \sec^{2n-1} x + \sum_{k=1}^{n-1} \frac{(2n-p-2)(2n-p-4)\dots(2n-p-2k)}{(2n-3)(2n-5)\dots(2n-2k-1)} \sec^{2n-2k-1} x \Bigg\} \\
& + \frac{(2n-p-2)(2n-p-4)\dots(-p+2)(-p)}{(2n-1)!!} \int \sin^p x \, dx
\end{aligned}
$$

This formula is applicable for arbitrary real $p$. For $\int \sin^p x \, dx$, where $p$ is a natural number, see **2.511** 2, 3 and **2.513** 1, 2. If $n=0$ and $p$ is a negative integer, we have for this integral:

**2.515**

1. $$\int \frac{dx}{\sin^{2l} x} = -\frac{\cos x}{2l-1} \left\{ \operatorname{cosec}^{2l-1} x + \sum_{k=1}^{l-1} \frac{2^k(l-1)(l-2)\dots(l-k)}{(2l-3)(2l-5)\dots(2l-2k-1)} \operatorname{cosec}^{2l-2k-1} x \right\}$$
TI (242)

2. $$
\begin{aligned}
\int \frac{dx}{\sin^{2l+1} x} = & -\frac{\cos x}{2l} \left\{ \operatorname{cosec}^{2l} x + \sum_{k=1}^{l-1} \frac{(2l-1)(2l-3)\dots(2l-2k+1)}{28^k(l-1)(l-2)\dots(l-k)} \operatorname{cosec}^{2l-2k} x \right\} \\
& + \frac{(2l-1)!!}{2^l l!} \ln \tan \frac{x}{2}
\end{aligned}
$$
TI (243)

**2.516**

1. $$\int \frac{\sin^p x \, dx}{\cos^{2n+1} x}$$
$$
\begin{aligned}
= \frac{\sin^{p+1} x}{2n} \quad & \Bigg\{ \sec^{2n} x + \sum_{k=1}^{n-1} \frac{(2n-p-1)(2n-p-3)\dots(2n-p-2k+1)}{2^k(n-1)(n-2)\dots(n-k)} \sec^{2n-2k} x \Bigg\} \\
& + \frac{(2n-p-1)(2n-p-3)\dots(3-p)(1-p)}{2^n n!} \int \frac{\sin^p x}{\cos x} \, dx
\end{aligned}
$$

This formula is applicable for arbitrary real $p$. For $n=0$ and $p$ a natural number, we have

2. $$\int \frac{\sin^{2l+1} x \, dx}{\cos x} = -\sum_{k=1}^{l} \frac{\sin^{2k} x}{2k} - \ln \cos x$$

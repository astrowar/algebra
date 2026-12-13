# Trigonometric Functions
**156** ... **2.517**

3. $$\int \frac{\sin^{2l} x \, dx}{\cos x} = -\sum_{k=1}^{l} \frac{\sin^{2k-1} x}{2k-1} + \ln \tan \left( \frac{\pi}{4} + \frac{x}{2} \right)$$

**2.517**

1. $$\int \frac{dx}{\sin^{2m+1} x \cos x} = -\sum_{k=1}^{m} \frac{1}{(2m-2k+2) \sin^{2m-2k+2} x} + \ln \tan x$$

2. $$\int \frac{dx}{\sin^{2m} x \cos x} = -\sum_{k=1}^{m} \frac{1}{(2m-2k+1) \sin^{2m-2k+1} x} + \ln \tan \left( \frac{\pi}{4} - \frac{x}{2} \right)$$

**2.518**

1. $$\int \frac{\sin^{p} x}{\cos^{2} x} \, dx = \frac{\sin^{p-1} x}{\cos x} - (p-1) \int \sin^{p-2} x \, dx$$

2. $$\int \frac{\cos^{p} x \, dx}{\sin^{2n} x} = \frac{\cos^{p+1} x}{2n-1} \left\{ \begin{aligned} &\operatorname{cosec}^{2n-1} x \\ &\quad + \sum_{k=1}^{n-1} \frac{(2n-p-2)(2n-p-4) \ldots (2n-p-2k)}{(2n-3)(2n-5) \ldots (2n-2k-1)} \operatorname{cosec}^{2n-2k-1} x \\ &\quad + \frac{(2n-p-2)(2n-p-4) \ldots (2-p)(-p)}{(2n-1)!!} \int \cos^{p} x \, dx \end{aligned} \right\}$$

This formula is applicable for arbitrary real $p$. For $\int \cos^{p} x \, dx$ where $p$ is a natural number, see **2.512** 2, 3 and **2.513** 3, 4. If $n=0$ and $p$ is a negative integer, we have for this integral:

**2.519**

1. $$\int \frac{dx}{\cos^{2l} x} = \frac{\sin x}{2l-1} \left\{ \sec^{2l-1} x + \sum_{k=1}^{l-1} \frac{2^{k}(l-1)(l-2) \ldots (l-k)}{(2l-3)(2l-5) \ldots (2l-2k-1)} \sec^{2l-2k-1} x \right\}$$ TI (240)

2. $$\int \frac{dx}{\cos^{2l+1} x} = \frac{\sin x}{2l} \left\{ \begin{aligned} &\sec^{2l} x + \sum_{k=1}^{l-1} \frac{(2l-1)(2l-3) \ldots (2l-2k+1)}{2^{k}(l-1)(l-2) \ldots (l-k)} \sec^{2l-2k} x \\ &\quad + \frac{(2l-1)!!}{2^{l} l!} \ln \tan \left( \frac{\pi}{4} + \frac{x}{2} \right) \end{aligned} \right\}$$ TI (241)

**2.521**

1. $$\int \frac{\cos^{p} x \, dx}{\sin^{2n+1} x} = -\frac{\cos^{p+1} x}{2n} \left\{ \begin{aligned} &\operatorname{cosec}^{2n} x \\ &\quad + \sum_{k=1}^{n-1} \frac{(2n-p-1)(2n-p-3) \ldots (2n-p-2k+1)}{2^{k}(n-1)(n-2) \ldots (n-k)} \operatorname{cosec}^{2n-2k} x \\ &\quad + \frac{(2n-p-1)(2n-p-3) \ldots (3-p)(1-p)}{2^{n} \cdot n!} \int \frac{\cos^{p} x}{\sin x} \, dx \end{aligned} \right\}$$

This formula is applicable for arbitrary real $p$. For $n=0$ and $p$ a natural number, we have

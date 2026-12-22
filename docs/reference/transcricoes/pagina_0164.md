# Powers of hyperbolic functions
**115** ... **2.423**

**2.419**

1. $$\begin{aligned} \int \frac{\cosh^p x}{\sinh^{2n+1} x} \, dx &= - \frac{\cosh^{p+1} x}{2n} \left[ \operatorname{cosech}^{2n} x \right. \\ &\quad + \sum_{k=1}^{n-1} \frac{(-1)^k (2n-p-1)(2n-p-3) \dots (2n-p-2k+1)}{2^k (n-1)(n-2) \dots (n-k)} \operatorname{cosec} h^{2n-2k} x \Bigg] \\ &\quad + \frac{(-1)^n (2n-p-1)(2n-p-3) \dots (3-p)(1-p)}{2^n n!} \int \frac{\cosh^p x}{\sinh x} \, dx \end{aligned}$$

This formula is applicable for arbitrary real $p$. For $n=0$ and $p$ an integer

2. $$\int \frac{\cosh^{2m} x}{\sinh x} \, dx = \sum_{k=1}^{m} \frac{\cosh^{2k-1} x}{2k-1} + \ln \tanh \frac{x}{2}$$

3. $$\begin{aligned} \int \frac{\cosh^{2m+1} x}{\sinh x} \, dx &= \sum_{k=1}^{m} \frac{\cosh^{2k} x}{2k} + \ln \sinh x \\ &= \sum_{k=1}^{m} \binom{m}{k} \frac{\sinh^{2k} x}{2k} + \ln \sinh x \end{aligned}$$

4. $$\int \frac{dx}{\sinh x \cosh^{2m} x} = \sum_{k=1}^{m} \frac{\operatorname{sech}^{2m-2k+1} x}{2m-2k+1} + \ln \tanh \frac{x}{2}$$

5. $$\int \frac{dx}{\sinh x \cosh^{2m+1} x} = \sum_{k=1}^{m} \frac{\operatorname{sech}^{2m-2k+2} x}{2m-2k+2} + \ln \tanh x$$

**2.421** In formulas **2.421** 1 and **2.421** 2, $s=1$ for $m$ odd and $m < 2n+1$; in all other cases, $s=0$.
GI (351)(11, 13)

1.$^{10}$ $$\int \frac{\sinh^{2n+1} x}{\cosh^m x} \, dx = \sum_{\substack{k=0 \\ k \neq \frac{m-1}{2}}}^{n} (-1)^{n+k} \binom{n}{k} \frac{\cosh^{2k-m+1} x}{2k-m+1} + s(-1)^{n+\frac{m-1}{2}} \binom{n}{\frac{m-1}{2}} \ln \cosh x$$

2. $$\int \frac{\cosh^{2n+1} x}{\sinh^m x} \, dx = \sum_{\substack{k=0 \\ k \neq \frac{m-1}{2}}}^{n} \binom{n}{k} \frac{\sinh^{2k-m+1} x}{2k-m+1} + s \binom{n}{\frac{m-1}{2}} \ln \sinh x$$

**2.422**

1. $$\int \frac{dx}{\sinh^{2m} x \cosh^{2n} x} = \sum_{k=0}^{m+n-1} \frac{(-1)^{k+1}}{2m-2k-1} \binom{m+n-1}{k} \tanh^{2k-2m+1} x$$

2. $$\int \frac{dx}{\sinh^{2m+1} x \cosh^{2n+1} x} = \sum_{\substack{k=0 \\ k \neq m}}^{m+n} \frac{(-1)^{k+1}}{2m-2k} \binom{m+n}{k} \tanh^{2k-2m} x + (-1)^m \binom{m+n}{m} \ln \tanh x$$

GI (351)(15)

**2.423**

1. $$\int \frac{dx}{\sinh x} = \ln \tanh \frac{x}{2} = \frac{1}{2} \ln \frac{\cosh x - 1}{\cosh x + 1}$$

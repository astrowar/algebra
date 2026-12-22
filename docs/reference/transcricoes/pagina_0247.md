# Trigonometric Functions
**198** ... **2.587**

5. $$\int \frac{dx}{(1 \pm \sin x)\,\Delta} = \frac{\mp \cos x\,\Delta}{k'^2\,(1 \pm \sin x)} + F(x,k) - \frac{1}{k'^2}\,E(x,k)$$ GU (241)(6c)

6. $$\begin{aligned}\int \frac{dx}{(1 \pm \sin x)^2\,\Delta} = \frac{1}{3k'^4}\Bigg\{ &\mp \frac{k'^2 \cos x\,\Delta}{(1 \pm \sin x)^2} \mp \frac{(1 - 5k^2)\cos x\,\Delta}{1 \pm \sin x} \\ &+ (1 - 3k^2)\,k'^2\,F(x,k) - (1 - 5k^2)\,E(x,k)\Bigg\}\end{aligned}$$ GU (241)(6b)

For $a = \pm \frac{1}{k}$, we have

7. $$\begin{aligned}\int \frac{dx}{(1 \pm k \sin x)^n\,\Delta} = \frac{1}{(2n-1)k'^2}\Bigg[ &\pm \frac{k \cos x\,\Delta}{(1 \pm k \sin x)^n} + (n-1)(5-k^2) \int \frac{dx}{(1 \pm k \sin x)^{n-1}\,\Delta} \\ &- 2(2n-3) \int \frac{dx}{(1 \pm k \sin x)^{n-2}\,\Delta} + (n-2) \int \frac{dx}{(1 \pm k \sin x)^{n-3}\,\Delta}\Bigg]\end{aligned}$$ GU (241)(7a)

This integral can be reduced to the following integrals:

8. $$\int \frac{dx}{(1 \pm k \sin x)\,\Delta} = \pm \frac{k \cos x\,\Delta}{k'^2\,(1 \pm k \sin x)} + \frac{1}{k'^2}\,E(x,k)$$ GU (241)(7b)

9. $$\begin{aligned}\int \frac{dx}{(1 \pm k \sin x)^2\,\Delta} = \frac{1}{3k'^4}\Bigg[ &\pm \frac{k k'^2 \cos x\,\Delta}{(1 \pm k \sin x)^2} \pm \frac{k(5-k^2)\cos x\,\Delta}{1 \pm k \sin x} \\ &- 2k'^2\,F(x,k) + (5-k^2)\,E(x,k)\Bigg]\end{aligned}$$ GU(241)(7c)

**2.587**

1. $$\begin{aligned}\int \frac{(b + \cos x)^{p+3}\,dx}{\Delta} \quad &= \frac{1}{(p+2)k^2}\Bigg[ (b + \cos x)^p \sin x\,\Delta + 2(2p+3)bk^2 \int \frac{(b + \cos x)^{p+2}\,dx}{\Delta} \\ &\quad -(p+1)\left(k'^2 - k^2 + 6b^2k^2\right) \int \frac{(b + \cos x)^{p+1}\,dx}{\Delta} \\ &\quad +(2p+1)b\left(k'^2 - k^2 + b^2k^2\right) \int \frac{(b + \cos x)^p\,dx}{\Delta} \\ &\quad + p\left(1 - b^2\right)\left(k'^2 + k^2b^2\right) \int \frac{(b + \cos x)^{p-1}\,dx}{\Delta}\Bigg] \\ &\quad\quad \left[p \neq -2, \quad b \neq \pm 1, \quad b \neq \frac{ik'}{k}\right]\end{aligned}$$

For $p = n$ a natural number, this integral can be reduced to the following three integrals:

2. $$\int \frac{b + \cos x}{\Delta}\,dx = b\,F(x,k) + \frac{1}{k}\arcsin(k \sin x)$$

3. $$\int \frac{(b + \cos x)^2}{\Delta}\,dx = \frac{b^2k^2 - k'^2}{k^2}\,F(x,k) + \frac{1}{k^2}\,E(x,k) + \frac{2b}{k}\arcsin(k \sin x)$$

4. $$\int \frac{dx}{(b + \cos x)\,\Delta} = \frac{b}{b^2 - 1}\,\Pi\left(x, \frac{1}{b^2 - 1}, k\right) + \int \frac{\cos x\,dx}{(1 - b^2 - \sin^2 x)\,\Delta},$$
where

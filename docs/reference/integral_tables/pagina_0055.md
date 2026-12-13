# Numerical Series and Infinite Products
**6** ... **0.160**

2. $$\sum_{k=0}^{n}\left[\binom{2n}{n-k}-\binom{2n}{n-k-1}\right]k^{2}=\frac{1}{2}\left[(2n+1)\binom{2n}{n}-4^{n}\right]$$

3. $$\sum_{k=0}^{n}\left[\binom{2n}{n-k}-\binom{2n}{n-k-1}\right]k^{3}=\frac{(3n+2)}{4}\cdot 4^{n}-\frac{1}{2}\binom{2n}{n}(3n+1)$$

**0.160**$^{10}$

1. $$\sum_{k=n+1}^{2n}\binom{2n}{k}\alpha^{k}+\frac{1}{2}\binom{2n}{n}\alpha^{n}+\frac{(1+\alpha)^{2n-1}(1-\alpha)}{2}\sum_{k=0}^{n-1}\binom{2k}{k}\left[\frac{\alpha}{(1+\alpha)^{2}}\right]^{k}=\frac{1}{2}(1+\alpha)^{2n}$$

2. $$\sum_{r=0}^{n}(-1)^{r}\binom{n}{r}\frac{\Gamma(r+b)}{\Gamma(r+a)}=\frac{\mathrm{B}(n+a-b,b)}{\Gamma(a-b)}$$

## 0.2 Numerical Series and Infinite Products

### 0.21 The convergence of numerical series

The series

**0.211** $$\sum_{k=1}^{\infty}u_{k}=u_{1}+u_{2}+u_{3}+\cdots$$

is said to *converge absolutely* if the series

**0.212** $$\sum_{k=1}^{\infty}|u_{k}|=|u_{1}|+|u_{2}|+|u_{3}|+\cdots,$$

composed of the absolute values of its terms converges. If the series **0.211** converges and the series **0.212** diverges, the series **0.211** is said to *converge conditionally*. Every absolutely convergent series converges.

### 0.22 Convergence tests

Suppose that

$$\lim_{k\to\infty}|u_{k}|^{1/k}=q$$

If $q<1$, the series **0.211** converges absolutely. On the other hand, if $q>1$, the series **0.211** diverges. (Cauchy)

**0.222** Suppose that

$$\lim_{k\to\infty}\left|\frac{u_{k+1}}{u_{k}}\right|=q$$

Here, if $q<1$, the series **0.211** converges absolutely. If $q>1$, the series **0.211** diverges. If $\left|\frac{u_{k+1}}{u_{k}}\right|$ approaches 1 but remains greater than unity, then the series **0.211** diverges. (d'Alembert)

**0.223** Suppose that

$$\lim_{k\to\infty}k\left\{\left|\frac{u_{k}}{u_{k+1}}\right|-1\right\}=q$$

Here, if $q>1$, the series **0.211** converges absolutely. If $q<1$, the series **0.211** diverges. (Raabe)

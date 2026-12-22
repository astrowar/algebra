# 3–4 Definite Integrals of Elementary Functions
**247** ... **3.01**

## 3.0 Introduction

## 3.01 Theorems of a general nature

**3.011** Suppose that $f(x)$ is integrable$^{\dagger}$ over the largest of the intervals $(p,q)$, $(p,r)$, $(r,q)$. Then (depending on the relative positions of the points $p$, $q$, and $r$) it is also integrable over the other two intervals, and we have
$$\int_{p}^{q} f(x)\,dx = \int_{p}^{r} f(x)\,dx + \int_{r}^{q} f(x)\,dx.$$
FI II 126

**3.012** *The first mean-value theorem.* Suppose (1) that $f(x)$ is continuous and that $g(x)$ is integrable over the interval $(p,q)$, (2) that $m \le f(x) \le M$, and (3) that $g(x)$ does not change sign anywhere in the interval $(p,q)$. Then, there exists at least one point $\xi$ (with $p \le \xi \le q$) such that
$$\int_{p}^{q} f(x)g(x)\,dx = f(\xi) \int_{p}^{q} g(x)\,dx.$$
FI II 132

**3.013** *The second mean-value theorem.* If $f(x)$ is monotonic and non-negative throughout the interval $(p,q)$, where $p <q$, and if $g(x)$ is integrable over that interval, then there exists at least one point $\xi$ (with $p \le \xi \le q$) such that

1. $$\int_{p}^{q} f(x)g(x)\,dx = f(p) \int_{p}^{\xi} g(x)\,dx$$

Under the conditions of Theorem **3.013** 1, if $f(x)$ is nondecreasing, then

2. $$\int_{p}^{q} f(x)g(x)\,dx = f(q) \int_{\xi}^{q} g(x)\,dx$$
$[p \le \xi \le q]$.

If $f(x)$ is monotonic in the interval $(p,q)$, where $p <q$, and if $g(x)$ is integrable over that interval, then

---

$^{*}$We omit the definition of definite and multiple integrals since they are widely known and can easily be found in any textbook on the subject. Here we give only certain theorems of a general nature which provide estimates, or which reduce the given integral to a simpler one.

$^{\dagger}$A function $f(x)$ is said to be integrable over the interval $(p,q)$, if the integral $\int_{p}^{q} f(x)\,dx$ exists. Here, we usually mean the existence of the integral in the sense of Riemann. When it is a matter of the existence of the integral in the sense of Stieltjes or Lebesgue, etc., we shall speak of integrability in the sense of Stieltjes or Lebesgue.

247

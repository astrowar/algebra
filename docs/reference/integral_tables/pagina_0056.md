# Convergence tests
**7** ... **0.229**

**0.224** Suppose that $f(x)$ is a positive decreasing function and that
$$\lim_{k\to\infty} \frac{e^k f\left(e^k\right)}{f(k)} = q$$
for natural $k$. If $q < 1$, the series $\sum_{k=1}^{\infty} f(k)$ converges. If $q > 1$, this series diverges. (Ermakov)

**0.225** Suppose that
$$\left| \frac{u_k}{u_{k+1}} \right| = 1 + \frac{q}{k} + \frac{|v_k|}{k^p},$$
where $p > 1$ and the $|v_k|$ are bounded, that is, the $|v_k|$ are all less than some $M$, which is independent of $k$. Here, if $q > 1$, the series **0.211** converges absolutely. If $q \leq 1$, this series diverges. (Gauss)

**0.226** Suppose that a function $f(x)$ defined for $x \geq q \geq 1$ is continuous, positive, and decreasing. Under these conditions, the series
$$\sum_{k=1}^{\infty} f(k)$$
converges or diverges accordingly as the integral
$$\int_{q}^{\infty} f(x) \, dx$$
converges or diverges (the Cauchy integral test).

**0.227** Suppose that all terms of a sequence $u_1, u_2, \ldots, u_n$ are positive. In such a case, the series
1. $$\sum_{k=1}^{\infty} (-1)^{k+1} u_k = u_1 - u_2 + u_3 - \ldots$$
is called an *alternating series*.

If the terms of an alternating series decrease monotonically in absolute value and approach zero, that is, if
2. $$u_{k+1} < u_k \quad \text{and} \quad \lim_{k\to\infty} u_k = 0,$$
the series **0.227** 1 converges. Here, the remainder of the series is
3. $$\sum_{k=n+1}^{\infty} (-1)^{k-n+1} u_k = \left| \sum_{k=1}^{\infty} (-1)^{k+1} u_k - \sum_{k=1}^{n} (-1)^{k+1} u_k < u_{n+1} \right|$$
(Leibniz)

**0.228** If the series
1. $$\sum_{k=1}^{\infty} v_k = v_1 + v_2 + \ldots + v_k + \ldots$$
converges and the numbers $u_k$ form a monotonic bounded sequence, that is, if $|u_k| < M$ for some number $M$ and for all $k$, the series
2. $$\sum_{k=1}^{\infty} u_k v_k = u_1 v_1 + u_2 v_2 + \ldots + u_k v_k + \ldots$$
converges. (Abel)
FI II 354

**0.229** If the partial sums of the series **0.228** 1 are bounded and if the numbers $u_k$ constitute a monotonic sequence that approaches zero, that is, if

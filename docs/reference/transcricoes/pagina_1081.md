# Meijer's $G$-Function
**1032** ... **9.301**

3. $z = \Phi_3(\beta, \gamma, x, y)$ EH I 235(25)

$$
\begin{aligned}
x \frac{\partial^2 z}{\partial x^2} + y \frac{\partial^2 z}{\partial x \partial y} + (\gamma - x) \frac{\partial z}{\partial x} - \beta z = 0, \\
y \frac{\partial^2 z}{\partial y^2} + x \frac{\partial^2 z}{\partial x \partial y} + \gamma \frac{\partial z}{\partial y} - z = 0
\end{aligned}
$$

## 9.3 Meijer's $G$-Function

### 9.30 Definition

**9.301** $$G_{p,q}^{m,n} \left( x \left| \begin{matrix} a_1, \ldots, a_p \\ b_1, \ldots, b_q \end{matrix} \right. \right) = \frac{1}{2\pi i} \int \frac{\prod_{j=1}^{m} \Gamma(b_j - s) \prod_{j=1}^{n} \Gamma(1 - a_j + s)}{\prod_{j=m+1}^{q} \Gamma(1 - b_j + s) \prod_{j=n+1}^{p} \Gamma(a_j - s)} x^s \, ds$$

$[0 \le m \le q, \quad 0 \le n \le p$, and the poles of $\Gamma(b_j - s)$ must not coincide with the poles of $\Gamma(1 - a_k + s)$ for any $j$ and $k$ (where $j = 1, \ldots, m; \quad k = 1, \ldots, n$). Besides **9.301**, the following notations are also used:

$$G_{pq}^{mn} \left( x \left| \begin{matrix} a_r \\ b_s \end{matrix} \right. \right), \quad G_{pq}^{mn}(x), \quad G(x)$$ EH I 207(1)

**9.302** Three types of integration paths $L$ in the right member of **9.301** can be exhibited:

1. The path $L$ runs from $-\infty$ to $+\infty$ in such a way that the poles of the functions $\Gamma(1 - a_k + s)$ lie to the left, and the poles of the functions $\Gamma(b_j - s)$ lie to the right of $L$ (for $j = 1, 2, \ldots, m$ and $k = 1, 2, \ldots, n$). In this case, the conditions under which the integral **9.301** converges are of the form

$$p + q < 2(m + n), \quad |\arg x| < \left(m + n - \frac{1}{2} p - \frac{1}{2} q\right) \pi.$$ EH I 207(2)

2. $L$ is a loop, beginning and ending at $+\infty$, that encircles the poles of the functions $\Gamma(b_j - s)$ (for $j = 1, 2, \ldots, m$) once in the negative direction. All the poles of the functions $\Gamma(1 - a_k + s)$ must remain outside this loop. Then, the conditions under which the integral **9.301** converges are:

$$q \ge 1 \text{ and either } p < q \text{ or } p = q \text{ and } |x| < 1.$$ EH I 207(3)

3. $L$ is a loop, beginning and ending at $-\infty$, that encircles the poles of the functions $\Gamma(1 - a_k + s)$ (for $k = 1, 2, \ldots, n$) once in the positive direction. All the poles of the functions $\Gamma(b_j - s)$ (for $j = 1, 2, \ldots, m$) must remain outside this loop.
The conditions under which the integral in **9.301** converges are

$$p \ge 1 \text{ and either } p > q \text{ or } p = q \text{ and } |x| > 1.$$ EH I 207(4)

The function $G_{pq}^{mn} \left( x \left| \begin{matrix} a_r \\ b_s \end{matrix} \right. \right)$ is analytic with respect to $x$; it is symmetric with respect to the parameters $a_1, \ldots, a_n$ and also with respect to $a_{n+1}, \ldots, a_p$; $b_1, \ldots, b_m$; $b_{m+1}, \ldots, b_q$.

EH I 208

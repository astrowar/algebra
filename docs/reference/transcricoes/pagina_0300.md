# Improper integrals
**251** ... **3.045**

4. $$\int_0^\infty \frac{f_2(r,x)}{x(p^2+x^2)} dx = \frac{\pi}{2p^2} [f(r) - f(r e^{-p})]$$ LA 230(22)

**3.038** $$\begin{aligned} \int_{-\infty}^{\infty} \frac{x \, dx}{\sqrt{1+x^2}} F\left(qx + p\sqrt{1+x^2}\right) &= \int_{-\infty}^{\infty} F(p\cosh x + q\sinh x) \sinh x \, dx \\ &= 2q \int_0^\infty F'\left(\operatorname{sign} p \cdot \sqrt{p^2 - q^2} \cosh x\right) \sinh^2 x \, dx \end{aligned}$$

[If $F$ is a function with a continuous derivative in the interval $(-\infty, \infty)$, all these integrals converge.]

**3.04 Improper integrals**

**3.041** Suppose that a function $f(x)$ is defined on an interval $(p, +\infty)$ and that it is integrable over an arbitrary finite subinterval of the form $(p, P)$. Then, by definition

$$\int_p^{+\infty} f(x) dx = \lim_{P \to +\infty} \int_p^P f(x) dx,$$

if this limit exists. If it does exist, we say that the integral $\int_p^{+\infty} f(x) dx$ exists or that it converges. Otherwise, we say that the integral diverges.

**3.042** Suppose that a function $f(x)$ is bounded and integrable in an arbitrary interval $(p, q - \eta)$ (for $0 < \eta < q - p$) but is unbounded in every interval $(q - \eta, q)$ to the left of the point $q$. The point $q$ is then called a *singular point*. Then, by definition,

$$\int_p^q f(x) dx = \lim_{\eta \to 0} \int_p^{q-\eta} f(x) dx,$$

if this limit exists. In this case, we say that the integral $\int_p^q f(x) dx$ exists or that it *converges*.

**3.043** If not only the integral of $f(x)$ but also the integral of $|f(x)|$ exists, we say that the integral of $f(x)$ converges *absolutely*.

**3.044** The integral $\int_p^{+\infty} f(x) dx$ converges absolutely if there exists a number $\alpha > 1$ such that the limit

$$\lim_{x \to +\infty} \{x^\alpha |f(x)|\}$$

exists. On the other hand, if

$$\lim_{x \to +\infty} \{x |f(x)|\} = L > 0,$$

the integral $\int_p^{+\infty} |f(x)| dx$ diverges.

**3.045** Suppose that the upper limit $q$ of the integral $\int_p^q f(x) dx$ is a singular point. Then, this integral converges absolutely if there exists a number $\alpha < 1$ such that the limit

$$\lim_{x \to q} [(q - x)^\alpha |f(x)|]$$

exists. On the other hand, if

$$\lim_{x \to q} [(q - x) |f(x)|] = L > 0,$$

the integral $\int_p^q f(x) dx$ diverges.

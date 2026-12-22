# Functional Series
**18** ... **0.316**

**0.316** Multiplication of power series

$$\sum_{k=0}^{\infty} a_k x^k \sum_{k=0}^{\infty} b_k x^k = \sum_{k=0}^{\infty} c_k x^k \qquad c_n = \sum_{k=0}^{n} a_k b_{n-k}$$

FI II 372

**Taylor series**

**0.317** If a function $f(x)$ has derivatives of all orders throughout a neighborhood of a point $\xi$, then we may write the series

1. $$f(\xi) + \frac{(x-\xi)}{1!} f'(\xi) + \frac{(x-\xi)^2}{2!} f''(\xi) + \frac{(x-\xi)^3}{3!} f'''(\xi) + \ldots,$$

which is known as the *Taylor series* of the function $f(x)$.

The Taylor series converges to the function $f(x)$ if the remainder

2. $$R_n(x) = f(x) - f(\xi) - \sum_{k=1}^{n} \frac{(x-\xi)^k}{k!} f^{(k)}(\xi)$$

approaches zero as $n \to \infty$.

The following are different forms for the remainder of a Taylor series:

3. $$R_n(x) = \frac{(x-\xi)^{n+1}}{(n+1)!} f^{(n+1)}(\xi + \theta(x-\xi)) \qquad [0 < \theta < 1] \qquad \text{(Lagrange)}$$

4. $$R_n(x) = \frac{(x-\xi)^{n+1}}{n!} (1-\theta)^n f^{(n+1)}(\xi + \theta(x-\xi)) \qquad [0 < \theta < 1] \qquad \text{(Cauchy)}$$

5. $$\begin{aligned} R_n(x) = \frac{\psi(x-\xi) - \psi(0)}{\psi'[(x-\xi)(1-\theta)]} \frac{(x-\xi)^n (1-\theta)^n}{n!} f^{(n+1)}(\xi + \theta(x-\xi)) \\ [0 < \theta < 1], \qquad \text{(Schlömilch)} \end{aligned}$$

where $\psi(x)$ is an arbitrary function satisfying the following two conditions: (1) It and its derivative $\psi'(x)$ are continuous in the interval $(0, x-\xi)$; and (2) the derivative $\psi'(x)$ does not change sign in that interval. If we set $\psi(x) = x^{p+1}$, we obtain the following form for the remainder:

$$R_n(x) = \frac{(x-\xi)^{n+1} (1-\theta)^{n-p-1}}{(p+1) n!} f^{(n+1)}(\xi + \theta(x-\xi)) \qquad [0 < p \le n; \quad 0 < \theta < 1] \qquad \text{(Rouché)}$$

6. $$R_n(x) = \frac{1}{n!} \int_{\xi}^{x} f^{(n+1)}(t) (x-t)^n \, dt$$

**0.318** Other forms in which a Taylor series may be written:

1.$^{11}$ $$f(a+x) = \sum_{k=0}^{\infty} \frac{x^k}{k!} f^{(k)}(a) = f(a) + \frac{x}{1!} f'(a) + \frac{x^2}{2!} f''(a) + \ldots$$

2. $$\sum_{k=0}^{\infty} \frac{x^k}{k!} f^{(k)}(0) = f(0) + \frac{x}{1!} f'(0) + \frac{x^2}{2!} f''(0) + \ldots \qquad \text{(Maclaurin series)}$$

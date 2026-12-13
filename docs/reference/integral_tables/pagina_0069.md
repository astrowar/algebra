# Functional Series
**20** ... **0.324**

$$\sum_{k=1}^{n} \left| f\left(x_k\right) - f\left(x_{k-1}\right) \right|$$

Different partitions of the interval $[a, b]$ (that is, different choices of points of division $x_i$) yield, generally speaking, different sums. If the set of these sums is bounded above, we say that the function $f(x)$ is *of bounded variation* on the interval $[a, b]$. The least upper bound of these sums is called the *total variation* of the function $f(x)$ on the interval $[a, b]$.

**0.324** Suppose that a function $f(x)$ is piecewise-continuous on the interval $[a, b]$ and that in each interval of continuity it has a piecewise-continuous derivative. Then, at every point $x_0$ of the interval $[a, b]$, the Fourier series of the function $f(x)$ converges to $\frac{1}{2} \left[ f(x_0 + 0) + f(x_0 - 0) \right]$.

**0.325** A function $f(x)$ defined in the interval $(0, l)$ can be expanded in a cosine series of the form

1.  $$\frac{a_0}{2} + \sum_{k=1}^{\infty} a_k \cos \frac{k\pi x}{l},$$
    where
2.  $$a_k = \frac{2}{l} \int_{0}^{l} f(t) \cos \frac{k\pi t}{l} \, dt$$

**0.326** A function $f(x)$ defined in the interval $(0, l)$ can be expanded in a sine series of the form

1.  $$\sum_{k=1}^{\infty} b_k \sin \frac{k\pi x}{l},$$
    where
2.  $$b_k = \frac{2}{l} \int_{0}^{l} f(t) \sin \frac{k\pi t}{l} \, dt$$

The convergence tests for the series **0.325** 1 and **0.326** 1 are analogous to the convergence tests for the series **0.320** 1 (see **0.321**–**0.324**).

**0.327** The Fourier coefficients $a_k$ and $b_k$ (given by formulas **0.320** 2 and **0.320** 3) of an absolutely integrable function approach zero as $k \to \infty$.
If a function $f(x)$ is square-integrable on the interval $(-l, l)$, the equation of closure is satisfied:
$$\frac{a_0^2}{2} + \sum_{k=1}^{\infty} \left( a_k^2 + b_k^2 \right) = \frac{1}{l} \int_{-l}^{l} f^2(x) \, dx \quad \text{(A. M. Lyapunov)}$$
FI III 705

**0.328** Suppose that $f(x)$ and $\varphi(x)$ are two functions that are square-integrable on the interval $(-l, l)$ and that $a_k, b_k$ and $\alpha_k, \beta_k$ are their Fourier coefficients. For such functions, the generalized equation of closure (Parseval's equation) holds:
$$\frac{a_0 \alpha_0}{2} + \sum_{k=1}^{\infty} (a_k \alpha_k + b_k \beta_k) = \frac{1}{l} \int_{-l}^{l} f(x) \varphi(x) \, dx$$
FI III 709

For examples of Fourier series, see **1.44** and **1.45**.

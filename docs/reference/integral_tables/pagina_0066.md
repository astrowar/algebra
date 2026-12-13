# Power series
**17** ... **0.315**

**0.312** Power series may be integrated and differentiated termwise inside the circle of convergence; that is,

$$\begin{aligned}
\int_{\xi}^{x} \left\{ \sum_{k=0}^{\infty} a_k (x-\xi)^k \right\} dx &= \sum_{k=0}^{\infty} \frac{a_k}{k+1} (x-\xi)^{k+1}, \\
\frac{d}{dx} \left\{ \sum_{k=0}^{\infty} a_k (x-\xi)^k \right\} &= \sum_{k=1}^{\infty} k a_k (x-\xi)^{k-1}.
\end{aligned}$$

The radius of convergence of a series that is obtained from termwise integration or differentiation of another power series coincides with the radius of convergence of the original series.

**Operations on power series**

**0.313** Division of power series.

$$\frac{\displaystyle\sum_{k=0}^{\infty} b_k x^k}{\displaystyle\sum_{k=0}^{\infty} a_k x^k} = \frac{1}{a_0} \sum_{k=0}^{\infty} c_k x^k,$$

where

$$c_n + \frac{1}{a_0} \sum_{k=1}^{n} c_{n-k} a_k - b_n = 0,$$

or

$$c_n = \frac{(-1)^n}{a_0^n} \begin{bmatrix}
a_1 b_0 - a_0 b_1 & a_0 & 0 & \cdots & 0 \\
a_2 b_0 - a_0 b_2 & a_1 & a_0 & & 0 \\
a_3 b_0 - a_0 b_3 & a_2 & a_1 & & 0 \\
\vdots & \vdots & \vdots & \ddots & \\
a_{n-1} b_0 - a_0 b_{n-1} & a_{n-2} & a_{n-3} & \cdots & a_0 \\
a_n b_0 - a_0 b_n & a_{n-1} & a_{n-2} & \cdots & a_1
\end{bmatrix} \quad \text{AD (6360)}$$

**0.314** Power series raised to powers.

$$\left( \sum_{k=0}^{\infty} a_k x^k \right)^n = \sum_{k=0}^{\infty} c_k x^k,$$

where

$$c_0 = a_0^n, \quad c_m = \frac{1}{m a_0} \sum_{k=1}^{m} (kn - m + k) a_k c_{m-k} \quad \text{for } m \geq 1 \qquad [\text{$n$ is a natural number}] \quad \text{AD (6361)}$$

**0.315** The substitution of one series into another.

$$\begin{aligned}
\sum_{k=1}^{\infty} b_k y^k &= \sum_{k=1}^{\infty} c_k x^k \qquad y = \sum_{k=1}^{\infty} a_k x^k; \\
c_1 &= a_1 b_1, \quad c_2 = a_2 b_1 + a_1^2 b_2, \quad c_3 = a_3 b_1 + 2 a_1 a_2 b_2 + a_1^3 b_3, \\
c_4 &= a_4 b_1 + a_2^2 b_2 + 2 a_1 a_3 b_2 + 3 a_1^2 a_2 b_3 + a_1^4 b_4, \quad \ldots
\end{aligned} \quad \text{AD (6362)}$$

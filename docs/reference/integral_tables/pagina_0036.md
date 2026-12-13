# Use of the Tables
**xxxv** ...

This function satisfies the recurrence relation
$$\Psi(z) = \Psi(z-1) + \frac{1}{z-1}$$
and is defined by the series
$$\Psi(z) = -C + \sum_{n=0}^{\infty} \left( \frac{1}{n+1} - \frac{1}{z+n} \right).$$
The derivative $\Psi'(z)$ satisfies the recurrence relation
$$\Psi'(z+1) = \Psi'(z) - \frac{1}{z^2}$$
and is defined by the series
$$\Psi'(z) = \sum_{n=0}^{\infty} \frac{1}{(z+n)^2}.$$

**Exponential and Related Integrals**

The exponential integrals $E_n(z)$ have been defined by Schloemilch using the integral
$$E_n(z) = \int_1^{\infty} e^{-zt} t^{-n} \, dt \qquad (n = 0, 1, \ldots, \quad \operatorname{Re} z > 0).$$
They should not be confused with the Euler polynomials already mentioned. The function $E_1(z)$ is related to the exponential integral $\operatorname{Ei}(z)$ through the expressions
$$E_1(z) = -\operatorname{Ei}(-z) = \int_z^{\infty} e^{-t} t^{-1} \, dt$$
and
$$\operatorname{li}(z) = \int_0^{z} \frac{dt}{\ln t} = \operatorname{Ei}(\ln z) \qquad [z > 1].$$
The functions $E_n(z)$ satisfy the recurrence relations
$$E_n(z) = \frac{1}{n-1} \left\{ e^{-z} - z E_{n-1}(z) \right\} \qquad [n > 1]$$
and
$$E_n'(z) = -E_{n-1}(z)$$
with
$$E_0(z) = e^{-z}/z.$$
The function $E_n(z)$ has the asymptotic expansion
$$E_n(z) \sim \frac{e^{-z}}{z} \left\{ 1 - \frac{n}{z} + \frac{n(n+1)}{z^2} - \frac{n(n+1)(n+2)}{z^3} + \cdots \right\} \qquad \left[ |\arg z| < \frac{3\pi}{2} \right]$$
while for large $n$,
$$E_n(x) = \frac{e^{-x}}{x+n} \left\{ 1 + \frac{n}{(x+n)^2} + \frac{n(n-2x)}{(x+n)^4} + \frac{n\left(6x^2 - 8nx + n^2\right)}{(x+n)^6} + R(n,x) \right\},$$
where
$$-0.36 n^{-4} \le R(n,x) \le \left( 1 + \frac{1}{x+n-1} \right) n^{-4} \qquad [x > 0].$$
The sine and cosine integrals $\operatorname{si}(x)$ and $\operatorname{ci}(x)$ are related to the functions $\operatorname{Si}(x)$ and $\operatorname{Ci}(x)$ by the integrals
$$\operatorname{Si}(x) = \int_0^{x} \frac{\sin t}{t} \, dt = \operatorname{si}(x) + \frac{\pi}{2}$$
and

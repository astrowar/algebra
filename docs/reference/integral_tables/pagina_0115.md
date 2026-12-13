# Rational Functions
**66** ... **2.101**

18. $$\int \frac{f' \, dx}{q^2 f^2 - p^2} = \frac{1}{2pq} \ln \frac{qf - p}{qf + p}$$

19. $$\int \frac{f \, dx}{1 - f} = -x + \int \frac{dx}{1 - f}$$

20. $$\int \frac{f^2 \, dx}{f^2 - a^2} = \frac{1}{2} \int \frac{f \, dx}{f - a} + \frac{1}{2} \int \frac{f \, dx}{f + a}$$

21. $$\int \frac{f' \, dx}{\sqrt{a^2 - f^2}} = \arcsin \frac{f}{a}$$

22. $$\int \frac{f' \, dx}{a f^2 + b f} = \frac{1}{b} \ln \frac{f}{af + b}$$

23. $$\int \frac{f' \, dx}{f \sqrt{f^2 - a^2}} = \frac{1}{a} \operatorname{arcsec} \frac{f}{a}$$

24. $$\int \frac{(f' \varphi - f \varphi') \, dx}{f^2 + \varphi^2} = \arctan \frac{f}{\varphi}$$

25. $$\int \frac{(f' \varphi - f \varphi') \, dx}{f^2 - \varphi^2} = \frac{1}{2} \ln \frac{f - \varphi}{f + \varphi}$$

## 2.1 Rational Functions

### 2.10 General integration rules

**2.101** To integrate an arbitrary rational function $\frac{F(x)}{f(x)}$, where $F(x)$ and $f(x)$ are polynomials with no common factors, we first need to separate out the integral part $E(x)$ [where $E(x)$ is a polynomial], if there is an integral part, and then to integrate separately the integral part and the remainder; thus:

$$\int \frac{F(x) \, dx}{f(x)} = \int E(x) \, dx + \int \frac{\varphi(x)}{f(x)} \, dx.$$

Integration of the remainder, which is then a proper rational function (that is, one in which the degree of the numerator is less than the degree of the denominator) is based on the decomposition of the fraction into elementary fractions, the so-called *partial fractions*.

**2.102** If $a, b, c, \ldots, m$ are roots of the equation $f(x) = 0$ and if $\alpha, \beta, \gamma, \ldots, \mu$ are their corresponding multiplicities, so that $f(x) = (x - a)^\alpha (x - b)^\beta \ldots (x - m)^\mu$, then $\frac{\varphi(x)}{f(x)}$ can be decomposed into the following partial fractions:

$$\begin{aligned}
\frac{\varphi(x)}{f(x)} = \frac{A_\alpha}{(x - a)^\alpha} + \frac{A_{\alpha - 1}}{(x - a)^{\alpha - 1}} + \ldots + \frac{A_1}{x - a} + \frac{B_\beta}{(x - b)^\beta} + \frac{B_{\beta - 1}}{(x - b)^{\beta - 1}} + \ldots + \frac{B_1}{x - b} + \ldots \\
+ \frac{M_\mu}{(x - m)^\mu} + \frac{M_{\mu - 1}}{(x - m)^{\mu - 1}} + \ldots + \frac{M_1}{x - m},
\end{aligned}$$

where the numerators of the individual fractions are determined by the following formulas:

$$\begin{aligned}
A_{\alpha - k + 1} = \frac{\psi_1^{(k - 1)}(a)}{(k - 1)!}, \qquad B_{\beta - k + 1} = \frac{\psi_2^{(k - 1)}(b)}{(k - 1)!}, \qquad \ldots, \qquad M_{\mu - k + 1} = \frac{\psi_m^{(k - 1)}(m)}{(k - 1)!}, \\
\psi_1(x) = \frac{\varphi(x)(x - a)^\alpha}{f(x)}, \qquad \psi_2(x) = \frac{\varphi(x)(x - b)^\beta}{f(x)}, \qquad \ldots, \qquad \psi_m(x) = \frac{\varphi(x)(x - m)^\mu}{f(x)}
\end{aligned}$$

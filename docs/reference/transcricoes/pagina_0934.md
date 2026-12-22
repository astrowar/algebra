# The exponential integral function $\operatorname{Ei}(x)$
**885** ... **8.219**

**8.215**$^7$
$$\begin{aligned}
\operatorname{Ei}(z) &= \frac{e^z}{z} \left[ \sum_{k=0}^{n} \frac{k!}{z^k} + R_n(z) \right], \qquad |R_n(z)| = O\left(|z|^{-n-1}\right)\\
[z \to \infty, \quad |\operatorname{arg}(-z)| &\le \pi - \delta; \quad \delta > 0 \text{ small}], \qquad |R_n(z)| \le (n+1)!\,|z|^{-n-1} \quad [\operatorname{Re} z \le 0]
\end{aligned}$$

**8.216**$^7$
$$\operatorname{Ei}(nx) - \operatorname{Ei}(-nx) = e^{nx'} \left( \frac{1}{nx} + \frac{1}{n^2 x^2} + \frac{k_n}{n^3 x^3} \right),$$
where $x' = x \operatorname{sign} \operatorname{Re}(x)$, $\quad k_n = O(1)$, and $n \to \infty$ NT 39(15)

**8.217** Functional relations:

1. $$\begin{aligned}
e^{x'} \operatorname{Ei}(-x') - e^{-x'} \operatorname{Ei}(x') &= -2 \int_0^{\infty} \frac{x' \sin t}{t^2 + x^2}\, dt \qquad \text{NT 24(11)}\\
&= \frac{4}{\pi} \int_0^{\infty} \frac{x' \cos t}{t^2 + x^2} \ln t\, dt - 2 e^{-x'} \ln x' \qquad [x' = x \operatorname{sign} \operatorname{Re} x] \qquad \text{NT 27(9)}
\end{aligned}$$

2. $$\begin{aligned}
e^{x'} \operatorname{Ei}(-x') + e^{-x'} \operatorname{Ei}(x') &= -2 \int_0^{\infty} \frac{t \cos t}{t^2 + x^2}\, dt = 2 e^{-x'} \ln x' - \frac{4}{\pi} \int_0^{\infty} \frac{t \sin t}{t^2 + x^2} \ln t\, dt\\
[x' = x \operatorname{sign} \operatorname{Re} x] \qquad &\text{NT 24(10), NT 27(10)}
\end{aligned}$$

3. $$\begin{aligned}
\operatorname{Ei}(-x) - \operatorname{Ei}\left(-\frac{1}{x}\right) &= \frac{2}{\pi} \int_0^{\infty} \frac{\cos t}{t} \arctan \frac{t \left( x - \frac{1}{x} \right)}{1 + t^2}\, dt\\
[\operatorname{Re} x > 0] \qquad &\text{NT 25(14)}
\end{aligned}$$

4. $$\operatorname{Ei}(-\alpha x)\, \operatorname{Ei}(-\beta x) - \ln(\alpha \beta)\, \operatorname{Ei}[-(\alpha + \beta) x] = e^{-(\alpha+\beta)x} \int_0^{\infty} \frac{e^{-tx} \ln[(\alpha + t)(\beta + t)]}{t + \alpha + \beta}\, dt \qquad \text{NT 32(9)}$$

See also **3.723** 1 and 5, **3.742** 2 and 4, **3.824** 4, **4.573** 2.

- For a connection with a confluent hypergeometric function, see **9.237**.
- For integrals of the exponential integral function, see **5.21**, **5.22**, **5.23**, **6.22**, and **6.23**.

**8.218** Two numerical values:

1. $$\operatorname{Ei}(-1) = -0.219\,383\,934\,395\,520\,273\,665\ldots \qquad \text{NT 89}$$
2. $$\operatorname{Ei}(1) = 1.895\,117\,816\,355\,936\,755\,478\ldots \qquad \text{NT 89}$$

**8.219**$^*$ Definite integrals of exponential functions

1.* $$\int_0^{\infty} \operatorname{Ei}^2(x)\, e^{-2x}\, dx = \frac{\pi^2}{4}$$
2.* $$\int_0^{\infty} \operatorname{Ei}^2(-x)\, e^{2x}\, dx = \frac{\pi^2}{4}$$
3.* $$\int_0^{\infty} \operatorname{Ei}(x)\, \operatorname{Ei}(-x)\, dx = 0$$

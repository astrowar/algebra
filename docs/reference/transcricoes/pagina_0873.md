# Confluent Hypergeometric Functions
**824** ... **7.623**

3.. $$\begin{aligned}
\int_0^\infty x^{\nu-1} e^{-bx}\, M_{\lambda_1,\mu_1-\frac{1}{2}}\left(a_1 x\right) \ldots M_{\lambda_n,\mu_n-\frac{1}{2}}\left(a_n x\right)\, dx \\
= a_1^{\mu_1} \ldots a_n^{\mu_n} (b+A)^{-\nu-M} \Gamma(\nu+M) \\
\times F_A\left(\nu+M; \mu_1-\lambda_1, \ldots, \mu_n-\lambda_n; 2\mu_1, \ldots, 2\mu_n; \frac{a_1}{b+A}, \ldots, \frac{a_n}{b+A}\right), \\
M = \mu_1+\cdots+\mu_n, \qquad A = \frac{1}{2}\left(a_1+\cdots+a_n\right) \\
\left[\operatorname{Re}(\nu+M) > 0, \quad \operatorname{Re}\left(b \pm \frac{1}{2}a_1 \pm \cdots \pm \frac{1}{2}a_n\right) > 0\right] \quad \text{ET I 216(14)}
\end{aligned}$$

**7.623**

1.. $$\begin{aligned}
\int_0^\infty e^{-x} x^{c+n-1} (x+y)^{-1}\, {}_1F_1(a; c; x)\, dx = (-1)^n \Gamma(c) \Gamma(1-a) y^{c+n-1} \Psi(c-a, c; y) \\
\left[-\operatorname{Re} c < n < 1-\operatorname{Re} a, \quad n=0,1,2,\ldots, \quad |\arg y| < \pi\right] \quad \text{EH I 285(16)}
\end{aligned}$$

2.. $$\begin{aligned}
\int_0^t x^{-1} (t-x)^{k-1} e^{\frac{1}{2}(t-x)} M_{k,\mu}(x)\, dx = \frac{\Gamma(k)\, \Gamma(2\mu+1)}{\Gamma\left(k+\mu+\frac{1}{2}\right)} \pi^{\frac{1}{2}} t^{k-\frac{1}{2}} l_\mu\left(\frac{1}{2}t\right) \\
\left[\operatorname{Re} k > 0, \quad \operatorname{Re} \mu > -\frac{1}{2}\right] \quad \text{ET II 402(5)}
\end{aligned}$$

3.. $$\begin{aligned}
\int_0^t x^{k-1} (t-x)^{\lambda-1} e^{\frac{1}{2}(t-x)} M_{k+\lambda,\mu}(x)\, dx = \frac{\Gamma(\lambda)\, \Gamma\left(k+\mu+\frac{1}{2}\right) t^{k+\lambda-1}}{\Gamma\left(k+\lambda+\mu+\frac{1}{2}\right)} M_{k,\mu}(t) \\
\left[\operatorname{Re}(k+\mu) > -\frac{1}{2}, \quad \operatorname{Re} \lambda > 0\right] \quad \text{ET II 402(6)}
\end{aligned}$$

4.. $$\begin{aligned}
\int_0^t x^{-k-\lambda-1} (t-x)^{\lambda-1} e^{\frac{1}{2}x} W_{k,\mu}(x)\, dx = \frac{\Gamma(\lambda)\, \Gamma\left(\frac{1}{2}-k-\lambda+\mu\right) \Gamma\left(\frac{1}{2}-k-\lambda-\mu\right)}{t^{k+1}\, \Gamma\left(\frac{1}{2}-k+\mu\right) \Gamma\left(\frac{1}{2}-k-\mu\right)} W_{k+\lambda,\mu}(t) \\
\left[\operatorname{Re} \lambda > 0, \quad \operatorname{Re}(k+\lambda) < \frac{1}{2} - |\operatorname{Re} \mu|\right] \quad \text{ET II 405(21)}
\end{aligned}$$

5.. $$\begin{aligned}
\int_1^\infty (x-1)^{\mu-1} x^{\lambda-\frac{1}{2}} e^{\frac{1}{2}ax} W_{k,\lambda}(ax)\, dx = \frac{\Gamma(\mu)\, \Gamma\left(\frac{1}{2}-k-\lambda-\mu\right)}{\Gamma\left(\frac{1}{2}-k-\lambda\right)} a^{-\frac{1}{2}\mu} e^{\frac{1}{2}a} W_{k+\frac{1}{2}\mu, \lambda+\frac{1}{2}\mu}(a) \\
\left[|\arg(a)| < \frac{3}{2}\pi, \quad 0 < \operatorname{Re} \mu < \frac{1}{2} - \operatorname{Re}(k+\lambda)\right] \quad \text{ET II 211(72)a}
\end{aligned}$$

6.$^{11}$ $$\begin{aligned}
\int_1^\infty (x-1)^{\mu-1} x^{\mu-\frac{1}{2}} e^{-\frac{1}{2}ax} W_{2\mu+\frac{1}{2},\lambda}(ax)\, dx = \Gamma(\mu) e^{-\frac{1}{2}a} W_{\mu+\frac{1}{2},\lambda}(a) \\
\left[\operatorname{Re} \mu > 0, \quad \operatorname{Re} a > 0\right] \quad \text{ET II 211(74)a}
\end{aligned}$$

7.. $$\begin{aligned}
\int_1^\infty (x-1)^{\mu-1} x^{k-\mu-1} e^{-\frac{1}{2}ax} W_{k,\lambda}(ax)\, dx = \Gamma(\mu) e^{-\frac{1}{2}a} W_{k-\mu,\lambda}(a) \\
\left[\operatorname{Re} \mu > 0, \quad \operatorname{Re} a > 0\right] \quad \text{ET II 211(73)a}
\end{aligned}$$

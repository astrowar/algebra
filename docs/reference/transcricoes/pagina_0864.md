# Hypergeometric functions and exponentials
**815** ... **7.525**

6. $$\int_0^\infty x^{\beta-1} e^{-\mu x} \; {}_2F_2(-n, n+1; 1, \beta; x)\, dx = \Gamma(\beta)\mu^{-\beta} P_n\left(1 - \frac{2}{\mu}\right)$$
$$[\operatorname{Re} \mu > 0, \quad \operatorname{Re} \beta > 0] \quad \text{ET I 218(6)}$$

7. $$\int_0^\infty x^{\beta-1} e^{-\mu x} \; {}_2F_2\left(-n, n; \beta, \frac{1}{2}; x\right) dx = \Gamma(\beta)\mu^{-\beta} \cos\left[2n \arcsin\left(\frac{1}{\sqrt{\mu}}\right)\right]$$
$$[\operatorname{Re} \mu > 0, \quad \operatorname{Re} \beta > 0] \quad \text{ET I 218(7)}$$

8. $$\begin{aligned} \int_0^\infty x^{\rho_n - 1} e^{-\mu x} \; {}_mF_n\left(a_1, \ldots, a_m; \rho_1, \ldots, \rho_n; \lambda x\right) dx \\ = \Gamma(\rho_n)\mu^{-\rho_n} \; {}_mF_{n-1}\left(a_1, \ldots, a_m; \rho_1, \ldots, \rho_{n-1}; \frac{\lambda}{\mu}\right) \end{aligned}$$
$$[m \le n; \quad \operatorname{Re} \rho_n > 0, \quad \operatorname{Re} \mu > 0, \; \text{if } m < n; \operatorname{Re} \mu > \operatorname{Re} \lambda, \; \text{if } m = n] \quad \text{ET I 219(16)a}$$

9. $$\begin{aligned} \int_0^\infty x^{\sigma-1} e^{-\mu x} \; {}_mF_n\left(a_1, \ldots, a_m; \rho_1, \ldots, \rho_n; \lambda x\right) dx \\ = \Gamma(\sigma)\mu^{-\sigma} \; {}_{m+1}F_n\left(a_1, \ldots, a_m, \sigma; \rho_1, \ldots, \rho_n; \frac{\lambda}{\mu}\right) \end{aligned}$$
$$[m \le n, \quad \operatorname{Re} \sigma > 0, \quad \operatorname{Re} \mu > 0, \; \text{if } m < n; \operatorname{Re} \mu > \operatorname{Re} \lambda, \; \text{if } m = n] \quad \text{ET I 219(17)}$$

**7.523** $$\int_1^\infty (x-1)^{\mu-1} x^{-\mu-\frac{1}{2}} e^{-\frac{1}{2}ax} \; W_{2\mu+\frac{1}{2}, \lambda}(ax)\, dx = \Gamma(\mu) e^{-\frac{1}{2}a} W_{\mu+\frac{1}{2}, \lambda}(a)$$
$$[\operatorname{Re} \mu > 0, \quad \operatorname{Re} a > 0]$$

**7.524**
1. $$\int_0^\infty e^{-\lambda x} \; F\left(\alpha, \beta; \frac{1}{2}; -x^2\right) dx = \lambda^{\alpha+\beta-1} S_{1-\alpha-\beta, \alpha-\beta}(\lambda)$$
$$[\operatorname{Re} \lambda > 0] \quad \text{ET II 401(13)}$$

2. $$\int_0^\infty e^{-st} \; {}_pF_q\left(a_1, \ldots, a_p; b_1, \ldots, b_q; t^2\right) dx = s^{-1} \; {}_{p+2}F_q\left(a_1, \ldots, a_p, 1, \frac{1}{2}; b_1, \ldots, b_q; \frac{4}{s^2}\right)$$
$$[p < q] \quad \text{MO 176}$$

3. $$\int_0^\infty e^{-st} \; {}_0F_q\left(\frac{1}{q}, \frac{2}{q}, \ldots, \frac{q-1}{q}, 1; \frac{t^q}{q^q}\right) dt = s^{-1} \exp\left(s^{-q}\right) \quad \text{MO 176}$$

**7.525**
1. $$\begin{aligned} \int_0^\infty x^{\sigma-1} e^{-\mu x} \; {}_mF_n\left(a_1, \ldots, a_m; \rho_1, \ldots, \rho_n; (\lambda x)^k\right) dx \\ = \Gamma(\sigma)\mu^{-\sigma} \; {}_{m+k}F_n\left(a_1, \ldots, a_m, \frac{\sigma}{k}, \frac{\sigma+1}{k}, \ldots, \frac{\sigma+k-1}{k}; \rho_1, \ldots, \rho_n; \left(\frac{k\lambda}{\mu}\right)^k\right) \end{aligned}$$
$$\begin{bmatrix} m+k \le n+1, \quad \operatorname{Re} \sigma > 0; \quad \operatorname{Re} \mu > 0, \; \text{if } m+k \le n; \\ \operatorname{Re}\left(\mu + k\lambda e^{\frac{2\pi i}{k}}\right) > 0; \quad r = 0, 1, \ldots, k-1 \; \text{for } m+k = n+1 \end{bmatrix}$$
$$\text{ET I 220(19)}$$

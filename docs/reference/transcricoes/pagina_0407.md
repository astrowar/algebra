# Exponential Functions
**358** ... **3.422**

3. $$\int_{-\infty}^{\infty} \frac{x e^{-\mu x}\, dx}{(\beta + e^{-x})\,(\gamma + e^{-x})} = \frac{\pi \left(\beta^{\mu-1} \ln \beta - \gamma^{\mu-1} \ln \gamma\right)}{(\beta - \gamma) \sin \mu\pi} + \frac{\pi^2 \left(\beta^{\mu-1} - \gamma^{\mu-1}\right) \cos \mu\pi}{(\gamma - \beta) \sin^2 \mu\pi}$$
$$[|\arg \beta| < \pi, \quad |\arg \gamma| < \pi, \quad \beta \neq \gamma. \quad 0 < \operatorname{Re} \mu < 2] \quad \text{ET I 120(19)}$$

4. $$\int_{0}^{\infty} \left(e^{-px} - e^{-qx}\right)\left(e^{-rx} - e^{-sx}\right) e^{-x} \frac{dx}{x} = \ln \frac{(p+s+1)(q+r+1)}{(p+r+1)(q+s+1)}$$
$$[p+s > -1, \quad p+r > -1, \quad q > p] \quad (\text{cf. } \mathbf{4.267}\ 24) \quad \text{BI (89)(11)}$$

5. $$\begin{aligned} \int_{0}^{\infty} \left(1 - e^{-px}\right)\left(1 - e^{-qx}\right)\left(1 - e^{-rx}\right) e^{-x} \frac{dx}{x} &= (p+q+1)\ln(p+q+1) \\ &\quad + (p+r+1)\ln(p+r+1) + (q+r+1)\ln(q+r+1) \\ &\quad - (p+1)\ln(p+1) - (q+1)\ln(q+1) - (r+1)\ln(r+1) \\ &\quad - (p+q+r)\ln(p+q+r) \end{aligned}$$
$$[p > 0, \quad q > 0, \quad r > 0] \quad (\text{cf. } \mathbf{4.268}\ 3) \quad \text{BI (89)(14)}$$

**3.422** $$\int_{-\infty}^{\infty} \frac{x(x-a) e^{\mu x}\, dx}{(\beta - e^x)(1 - e^{-x})} = \frac{-\pi^2}{e^a - 1} \operatorname{cosec}^2 \mu\pi \left[(e^{\alpha\mu} + 1)\ln \mu - 2\pi \cot \mu\pi\, (e^{\alpha\mu} - 1)\right]$$
$$[a > 0, \quad |\arg \beta| < \pi, \quad |\operatorname{Re} \mu| < 1] \quad (\text{cf. } \mathbf{4.257}\ 5) \quad \text{BI (102)(8)a}$$

**3.423**

1. $$\int_{0}^{\infty} \frac{x^{\nu-1}}{(e^x - 1)^2}\, dx = \Gamma(\nu)\left[\zeta(\nu-1) - \zeta(\nu)\right] \quad [\operatorname{Re} \nu > 2] \quad \text{ET I 313(10)}$$

2.$^{6}$ $$\int_{0}^{\infty} \frac{x^{\nu-1} e^{-\mu x}}{(e^x - 1)^2}\, dx = \Gamma(\nu)\left[\zeta(\nu-1, \mu+2) - (\mu+1)\zeta(\nu, \mu+2)\right]$$
$$[\operatorname{Re} \mu > -2, \quad \operatorname{Re} \nu > 2] \quad \text{ET I 313(11)}$$

3.$^{8}$ $$\int_{0}^{\infty} \frac{x^q e^{-px}\, dx}{(1 - a e^{-px})^2} = \frac{\Gamma(q+1)}{a p^{q+1}} \sum_{k=1}^{\infty} \frac{a^k}{k^q} \quad [a < 1, \quad q > -1, \quad p > 0] \quad \text{BI (85)(13)}$$

4.$^{7}$ $$\int_{0}^{\infty} \frac{x^{\nu-1} e^{-\mu x}}{(1 - \beta e^{-x})^2}\, dx = \Gamma(\nu)\left[\Phi(\beta; \nu-1; \mu) - (\mu-1)\Phi(\beta; \nu; \mu)\right]$$
$$[\operatorname{Re} \nu > 0, \quad \operatorname{Re} \mu > 0, \quad |\arg(1-\beta)| < \pi] \quad (\text{cf. } \mathbf{9.550}) \quad \text{ET I 313(12)}$$

5. $$\int_{-\infty}^{\infty} \frac{x e^x\, dx}{(\beta + e^x)^2} = \frac{1}{\beta} \ln \beta \quad [|\arg \beta| < \pi] \quad (\text{cf. } \mathbf{4.231}\ 5)$$
$$\text{BI (101)(10)}$$

6.$^{*}$ $$\begin{aligned} \int_{0}^{t} x^5 \frac{e^{-x}}{(1 - e^{-x})^2}\, dx &= 120\,\zeta(5) - \sum_{k=1}^{\infty} \frac{e^{-kt}}{k^5}\left(y^5 + 5y^4 + 20y^3 + 60y^2 + 120y + 120\right) \\ &= 120\,\zeta(5) - \frac{t^5 e^{-t/2}}{2 \sinh(t/2)} - 5 \sum_{k=1}^{\infty} \frac{e^{-kt}}{k^5}\left(y^4 + 4y^3 + 12y^2 + 24y + 24\right) \end{aligned}$$
$$y = kt$$

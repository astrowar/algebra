# The incomplete gamma function
**657** ... **6.457**

## 6.45 The incomplete gamma function

**6.451**

1. $$\int_0^\infty e^{-\alpha x}\, \gamma(\beta, x)\, dx = \frac{1}{\alpha}\, \Gamma(\beta)(1+\alpha)^{-\beta} \qquad [\beta > 0] \qquad \text{MI 39}$$

2. $$\int_0^\infty e^{-\alpha x}\, \Gamma(\beta, x)\, dx = \frac{1}{\alpha}\, \Gamma(\beta)\left[1 - \frac{1}{(\alpha+1)^\beta}\right] \qquad [\beta > 0] \qquad \text{MI 39}$$

**6.452**

1. $$\begin{aligned} \int_0^\infty e^{-\mu x} \gamma\left(\nu, \frac{x^2}{8a^2}\right) dx &= \frac{1}{\mu} 2^{-\nu-1} \Gamma(2\nu) e^{(a\mu)^2} D_{-2\nu}(2a\mu) \\ &\qquad \left[|\arg a| < \frac{\pi}{4}, \quad \operatorname{Re} \nu > -\frac{1}{2}, \quad \operatorname{Re} \mu > 0\right] \end{aligned} \qquad \text{ET I 179(36)}$$

2. $$\int_0^\infty e^{-\mu x} \gamma\left(\frac{1}{4}, \frac{x^2}{8a^2}\right) dx = \frac{2^{\frac{3}{4}}\sqrt{a}}{\sqrt{\mu}} e^{(a\mu)^2} K_{\frac{1}{4}}(a^2\mu^2) \qquad \left[|\arg a| < \frac{\pi}{4}, \quad \operatorname{Re} \mu > 0\right] \qquad \text{ET I 179(35)}$$

**6.453** $$\int_0^\infty e^{-\mu x} \Gamma\left(\nu, \frac{a}{x}\right) dx = 2a^{\frac{1}{2}\nu} \mu^{\frac{1}{2}\nu-1} K_\nu(2\sqrt{\mu a}) \qquad \left[|\arg a| < \frac{\pi}{2}, \quad \operatorname{Re} \mu > 0\right] \qquad \text{ET I 179(32)}$$

**6.454** $$\begin{aligned} \int_0^\infty e^{-\beta x} \gamma\left(\nu, \alpha\sqrt{x}\right) dx &= 2^{-\frac{1}{2}\nu} \alpha^\nu \beta^{-\frac{1}{2}\nu-1} \Gamma(\nu) \exp\left(\frac{\alpha^2}{8\beta}\right) D_{-\nu}\left(\frac{\alpha}{\sqrt{2\beta}}\right) \\ &\qquad [\operatorname{Re} \beta > 0, \quad \operatorname{Re} \nu > 0] \end{aligned} \qquad \text{ET II 309(19), MI 39a}$$

**6.455**

1. $$\begin{aligned} \int_0^\infty x^{\mu-1} e^{-\beta x} \Gamma(\nu, \alpha x)\, dx &= \frac{\alpha^\nu \Gamma(\mu+\nu)}{\mu(\alpha+\beta)^{\mu+\nu}} \; {}_2F_1\left(1, \mu+\nu; \mu+1; \frac{\beta}{\alpha+\beta}\right) \\ &\qquad [\operatorname{Re}(\alpha+\beta) > 0, \quad \operatorname{Re} \mu > 0, \quad \operatorname{Re}(\mu+\nu) > 0] \end{aligned} \qquad \text{ET II 309(16)}$$

2. $$\begin{aligned} \int_0^\infty x^{\mu-1} e^{-\beta x} \gamma(\nu, \alpha x)\, dx &= \frac{\alpha^\nu \Gamma(\mu+\nu)}{\nu(\alpha+\beta)^{\mu+\nu}} \; {}_2F_1\left(1, \mu+\nu; \nu+1; \frac{\alpha}{\alpha+\beta}\right) \\ &\qquad [\operatorname{Re}(\alpha+\beta) > 0, \quad \operatorname{Re} \beta > 0, \quad \operatorname{Re}(\mu+\nu) > 0] \end{aligned} \qquad \text{ET II 308(15)}$$

**6.456**

1. $$\int_0^\infty e^{-\alpha x} (4x)^{\nu-\frac{1}{2}} \gamma\left(\nu, \frac{1}{4x}\right) dx = \sqrt{\pi}\, \frac{\gamma\left(2\nu, \sqrt{\alpha}\right)}{\alpha^{\nu+\frac{1}{2}}} \qquad \text{MI 39a}$$

2. $$\int_0^\infty e^{-\alpha x} (4x)^{\nu-\frac{1}{2}} \Gamma\left(\nu, \frac{1}{4x}\right) dx = \frac{\sqrt{\pi}\, \Gamma\left(2\nu, \sqrt{\alpha}\right)}{\alpha^{\nu+\frac{1}{2}}} \qquad \text{MI 39a}$$

**6.457**

1. $$\int_0^\infty e^{-\alpha x} \frac{(4x)^\nu}{\sqrt{x}} \gamma\left(\nu+1, \frac{1}{4x}\right) dx = \sqrt{\pi}\, \frac{\gamma\left(2\nu+1, \sqrt{\alpha}\right)}{\alpha^{\nu+\frac{1}{2}}} \qquad \text{MI 39}$$

2. $$\int_0^\infty e^{-\alpha x} \frac{(4x)^\nu}{\sqrt{x}} \Gamma\left(\nu+1, \frac{1}{4x}\right) dx = \sqrt{\pi}\, \frac{\Gamma\left(2\nu+1, \sqrt{\alpha}\right)}{\alpha^{\nu+\frac{1}{2}}} \qquad \text{MI 39}$$

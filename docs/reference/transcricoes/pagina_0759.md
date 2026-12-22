# Bessel Functions
**710** ... **6.646**

3.3 $$\int_{-1}^{1} \left(1-x^2\right)^{-1/2} e^{-ax}\, I_1\left(b\sqrt{1-x^2}\right)\, dx = \frac{2}{b}\left(\cosh\sqrt{a^2+b^2} - \cosh a\right)$$

$$[a > 0, \quad b > 0]$$

**6.646**

1. $$\int_{1}^{\infty} \left(\frac{x-1}{x+1}\right)^{\frac{1}{2}\nu} e^{-\alpha x}\, J_\nu\left(\beta\sqrt{x^2-1}\right)\, dx = \frac{\exp\left(-\sqrt{\alpha^2+\beta^2}\right)}{\sqrt{\alpha^2+\beta^2}} \left(\frac{\beta}{\alpha+\sqrt{\alpha^2+\beta^2}}\right)^{\nu}$$

$$[\operatorname{Re}\nu > -1] \quad \text{EF 89(52), MO 179}$$

2. $$\int_{1}^{\infty} \left(\frac{x-1}{x+1}\right)^{\frac{1}{2}\nu} e^{-\alpha x}\, I_\nu\left(\beta\sqrt{x^2-1}\right)\, dx = \frac{\exp\left(-\sqrt{\alpha^2-\beta^2}\right)}{\sqrt{\alpha^2-\beta^2}} \left(\frac{\beta}{\alpha+\sqrt{\alpha^2-\beta^2}}\right)^{\nu}$$

$$[\operatorname{Re}\nu > -1, \quad \alpha > \beta] \quad \text{MO 180}$$

3.7 $$\int_{b}^{\infty} e^{-pt} \left(\frac{t-b}{t+b}\right)^{\nu/2} K_\nu\left[a\left(t^2-b^2\right)^{1/2}\right]\, dt = \frac{\Gamma(\nu+1)}{2sa^\nu}\left[x^\nu e^{-bx}\,\Gamma(-\nu,bx) - y^\nu e^{bs}\,\Gamma(-\nu,by)\right]$$

where $x = p-s,\quad y = p+s,\quad s = (p^2-a^2)^{1/2}$ $$[\operatorname{Re}(p+a) > 0, \quad |\operatorname{Re}(\nu)| < 1].$$

ME 39a

**6.647**

1. $$\int_{0}^{\infty} x^{-\lambda-\frac{1}{2}}\, (\beta+x)^{\lambda-\frac{1}{2}}\, e^{-\alpha x}\, K_{2\mu}\left[\sqrt{x(\beta+x)}\right]\, dx$$
$$= \frac{1}{\beta} e^{\frac{1}{2}\alpha\beta}\, \Gamma\left(\frac{1}{2}-\lambda+\mu\right)\Gamma\left(\frac{1}{2}-\lambda-\mu\right)\, W_{\lambda,\mu}(z_1)\, W_{\lambda,\mu}(z_2)$$

$$z_1 = \tfrac{1}{2}\beta\left(\alpha+\sqrt{\alpha^2-1}\right), \quad z_2 = \tfrac{1}{2}\beta\left(\alpha-\sqrt{\alpha^2-1}\right)$$

$$[|\arg\beta| < \pi, \quad \operatorname{Re}\alpha > -1, \quad \operatorname{Re}\lambda + |\operatorname{Re}\mu| < \tfrac{1}{2}] \quad \text{ET II 377(37)}$$

2. $$\int_{0}^{\infty} (\alpha+x)^{-\frac{1}{2}}\, x^{-\frac{1}{2}}\, e^{-x\cosh t}\, K_\nu\left[\sqrt{x(\alpha+x)}\right]\, dx$$
$$= \frac{1}{2}\sec\left(\frac{\nu\pi}{2}\right) e^{\frac{1}{2}\alpha\cosh t}\, K_{\frac{1}{2}\nu}\left(\frac{1}{4}\alpha e^{t}\right) K_{\frac{1}{2}\nu}\left(\frac{1}{4}\alpha e^{-t}\right)$$

$$[-1 < \operatorname{Re}\nu < 1] \quad \text{ET II 377(36)}$$

3.11 $$\int_{0}^{\alpha} x^{\lambda-\frac{1}{2}} (\alpha-x)^{-\lambda-\frac{1}{2}} e^{-x\sinh t}\, I_{2\mu}\left[\sqrt{x(\alpha-x)}\right]\, dx$$
$$= e^{-(\alpha/2)\sinh t}\, \frac{2\,\Gamma\left(\frac{1}{2}+\lambda+\mu\right)\Gamma\left(\frac{1}{2}-\lambda+\mu\right)}{\alpha\left[\Gamma(2\mu+1)\right]^2}\, M_{\lambda,\mu}\left(\frac{1}{2}\alpha e^{t}\right) M_{-\lambda,\mu}\left(\frac{1}{2}\alpha e^{-t}\right)$$

$$[\operatorname{Re}\mu > |\operatorname{Re}\lambda| - \tfrac{1}{2}] \quad \text{ET II 377(32)}$$

**6.648** $$\int_{-\infty}^{\infty} e^{\varrho x}\left(\frac{\alpha+\beta e^x}{\alpha e^x+\beta}\right)^{\nu} K_{2\nu}\left[(\alpha^2+\beta^2+2\alpha\beta\cosh x)^{\frac{1}{2}}\right]\, dx = 2\, K_{\nu+\varrho}(\alpha)\, K_{\nu-\varrho}(\beta)$$

$$[\operatorname{Re}\alpha > 0, \quad \operatorname{Re}\beta > 0] \quad \text{ET II 379(45)}$$

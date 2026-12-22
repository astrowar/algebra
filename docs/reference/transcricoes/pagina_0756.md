# Bessel functions, exponentials, and powers
**707** ... **6.633**

8. $$\int_0^1 x^{n+1} e^{-\alpha x^2} I_n(2\alpha x)\, dx = \frac{1}{4\alpha} \left[ e^{\alpha} - e^{-\alpha} \sum_{r=-n}^{n} I_r(2\alpha) \right]$$
$$[n = 0, 1, \ldots] \quad \text{ET II 365(8)a}$$

9. $$\int_1^{\infty} x^{1-n} e^{-\alpha x^2} I_n(2\alpha x)\, dx = \frac{1}{4\alpha} \left[ e^{\alpha} - e^{-\alpha} \sum_{r=1-n}^{n-1} I_r(2\alpha) \right]$$
$$[n = 1, 2, \ldots] \quad \text{ET II 367(20)a}$$

10. $$\int_0^{\infty} e^{-x^2} x^{2n+\mu+1} J_{\mu}\left(2x\sqrt{z}\right)\, dx = \frac{n!}{2} e^{-z} z^{\frac{1}{2}\mu} L_n^{\mu}(z) \quad [n = 0, 1, \ldots; \quad n + \operatorname{Re} \mu > -1]$$
$$\text{BU 135(5)}$$

**6.632**
$$\int_0^{\infty} x^{-\frac{1}{2}} \exp\left[ -\left(x^2 + a^2 - 2ax \cos\varphi\right)^{\frac{1}{2}} \right] \left[x^2 + a^2 - 2ax \cos\varphi\right]^{-\frac{1}{2}} K_{\nu}(x)\, dx$$
$$= \pi a^{-\frac{1}{2}} \sec(\nu\pi) P_{\nu-\frac{1}{2}}\left(-\cos\varphi\right) K_{\nu}(a)$$
$$\left[|\arg a| + |\operatorname{Re} \varphi| < \pi, \quad |\operatorname{Re} \nu| < \frac{1}{2}\right] \quad \text{ET II 368(32)}$$

**6.633**

1. $$\int_0^{\infty} x^{\lambda+1} e^{-\alpha x^2} J_{\mu}(\beta x) J_{\nu}(\gamma x)\, dx = \frac{\beta^{\mu} \gamma^{\nu} \alpha^{-\frac{\mu+\nu+\lambda+2}{2}}}{2^{\nu+\mu+1} \Gamma(\nu+1)} \sum_{m=0}^{\infty} \frac{\Gamma\left(m + \frac{1}{2}\nu + \frac{1}{2}\mu + \frac{1}{2}\lambda + 1\right)}{m! \Gamma(m+\mu+1)} \left(-\frac{\beta^2}{4\alpha}\right)^m$$
$$\times F\left(-m, -\mu-m; \nu+1; \frac{\gamma^2}{\beta^2}\right)$$
$$[\operatorname{Re} \alpha > 0, \operatorname{Re}(\mu+\nu+\lambda) > -2, \beta > 0, \quad \gamma > 0] \quad \text{EH II 49(20)a, ET II 51(24)a}$$

2. $$\int_0^{\infty} e^{-\varrho^2 x^2} J_p(\alpha x) J_p(\beta x) x\, dx = \frac{1}{2\varrho^2} \exp\left(-\frac{\alpha^2+\beta^2}{4\varrho^2}\right) I_p\left(\frac{\alpha\beta}{2\varrho^2}\right)$$
$$\left[\operatorname{Re} p > -1, \quad |\arg \varrho| < \frac{\pi}{4}, \quad \alpha > 0, \quad \beta > 0\right] \quad \text{KU 146(16)a, WA 433(1)}$$

3. $$\int_0^{\infty} x^{2\nu+1} e^{-\alpha x^2} J_{\nu}(x) Y_{\nu}(x)\, dx = -\frac{1}{2\sqrt{\pi}} \alpha^{-\frac{3}{2}\nu-\frac{1}{2}} \exp\left(-\frac{1}{2\alpha}\right) W_{\frac{1}{2}\nu,\frac{1}{2}\nu}\left(\frac{1}{\alpha}\right)$$
$$\left[\operatorname{Re} \alpha > 0, \quad \operatorname{Re} \nu > -\frac{1}{2}\right] \quad \text{ET II 347(59)}$$

4. $$\int_0^{\infty} x e^{-\alpha x^2} I_{\nu}(\beta x) J_{\nu}(\gamma x)\, dx = \frac{1}{2\alpha} \exp\left(\frac{\beta^2-\gamma^2}{4\alpha}\right) J_{\nu}\left(\frac{\beta\gamma}{2\alpha}\right)$$
$$[\operatorname{Re} \alpha > 0, \quad \operatorname{Re} \nu > -1] \quad \text{ET II 63(1)}$$

5. $$\int_0^{\infty} x^{\lambda-1} e^{-\alpha x^2} J_{\mu}(\beta x) J_{\nu}(\beta x)\, dx$$
$$= 2^{-\nu-\mu-1} \alpha^{-\frac{1}{2}(\nu+\lambda+\mu)} \beta^{\nu+\mu} \frac{\Gamma\left(\frac{1}{2}\lambda + \frac{1}{2}\mu + \frac{1}{2}\nu\right)}{\Gamma(\mu+1)\Gamma(\nu+1)}$$
$$\times {}_3F_3\left[\frac{\nu}{2} + \frac{\mu}{2} + \frac{1}{2}, \frac{\nu}{2} + \frac{\mu}{2} + 1, \frac{\nu+\mu+\lambda}{2}; \mu+1, \nu+1, \mu+\nu+1; -\frac{\beta^2}{\alpha}\right]$$
$$[\operatorname{Re}(\nu+\lambda+\mu) > 0, \quad \operatorname{Re} \alpha > 0] \quad \text{WA 434, EH II 50(21)}$$

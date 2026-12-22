# Bessel Functions
**716** ... **6.669**

1.$^{10}$ $$\begin{aligned} \int_0^\infty e^{-\alpha x} \sinh(\beta x)\, J_0(\gamma x)\, dx &= (\alpha\beta)^{\frac{1}{2}} r_1^{-1} r_2^{-1}\, (r_2 - r_1)^{\frac{1}{2}}\, (r_2 + r_1)^{-\frac{1}{2}} \\ r_1 &= \sqrt{\gamma^2 + (\beta - \alpha)^2}, \quad r_2 = \sqrt{\gamma^2 + (\beta + \alpha)^2}, \quad [\operatorname{Re}\alpha > |\operatorname{Re}\beta|,\ \ \gamma > 0] \quad \text{ET II 12(52)} \end{aligned}$$

alternatively, with $a = \gamma$, $b = \beta$, $c = \alpha$,

$$\int_0^\infty e^{-cx} \sinh(bx)\, J_0(ax)\, dx = \frac{\ell_1}{\ell_2^2 - \ell_1^2}$$

$$[\operatorname{Re} c > |\operatorname{Re} b|,\ \ a > 0]$$

2.$^{10}$ $$\begin{aligned} \int_0^\infty e^{-\alpha x} \cosh(\beta x)\, J_0(\gamma x)\, dx &= (\alpha\beta)^{\frac{1}{2}} r_1^{-1} r_2^{-1}\, (r_2 - r_1)^{\frac{1}{2}}\, (r_2 + r_1)^{-\frac{1}{2}} \\ r_1 &= \sqrt{\gamma^2 + (\beta - \alpha)^2}, \quad r_2 = \sqrt{\gamma^2 + (\beta + \alpha)^2}, \quad [\operatorname{Re}\alpha > |\operatorname{Re}\beta|,\ \ \gamma > 0] \quad \text{ET II 12(54)} \end{aligned}$$

alternatively, with $a = \gamma$, $b = \beta$, $c = \alpha$,

$$\int_0^\infty e^{-cx} \cosh(bx)\, J_0(ax)\, dx = \frac{\ell_2}{\ell_2^2 - \ell_1^2}$$

$$[\operatorname{Re} c > |\operatorname{Re} b|,\ \ a > 0]$$

**6.669**

1. $$\begin{aligned} \int_0^\infty \left[\coth\left(\frac{1}{2}x\right)\right]^{2\lambda} e^{-\beta \cosh x}\, J_{2\mu}(\alpha \sinh x)\, dx &= \frac{\Gamma\left(\frac{1}{2} - \lambda + \mu\right)}{\alpha\, \Gamma(2\mu + 1)}\, M_{-\lambda,\mu}\left[(\alpha^2 + \beta^2)^{\frac{1}{2}} - \beta\right] \\ &\quad \times\; W_{\lambda,\mu}\left[(\alpha^2 + \beta^2)^{\frac{1}{2}} + \beta\right] \\ &\left[\operatorname{Re}\beta > |\operatorname{Re}\alpha|,\ \ \operatorname{Re}(\mu - \lambda) > -\frac{1}{2}\right] \quad \text{BU 86(5b)a, ET II 363(34)} \end{aligned}$$

2. $$\begin{aligned} \int_0^\infty \left[\coth\left(\frac{1}{2}x\right)\right]^{2\lambda} e^{-\beta \cosh x}\, Y_{2\mu}(\alpha \sinh x)\, dx \\ &= -\frac{\sec[(\mu + \lambda)\pi]}{\alpha}\, W_{\lambda,\mu}\left(\sqrt{\alpha^2 + \beta^2} + \beta\right) W_{-\lambda,\mu}\left(\sqrt{\alpha^2 + \beta^2} - \beta\right) \\ &\quad - \frac{\tan[(\mu + \lambda)\pi]\, \Gamma\left(\frac{1}{2} - \lambda + \mu\right)}{\alpha\, \Gamma(2\mu + 1)}\, W_{\lambda,\mu}\left(\sqrt{\alpha^2 + \beta^2} + \beta\right) M_{-\lambda,\mu}\left(\sqrt{\alpha^2 + \beta^2} - \beta\right) \\ &\left[\operatorname{Re}\beta > |\operatorname{Re}\alpha|,\ \ \operatorname{Re}\lambda < \frac{1}{2} - |\operatorname{Re}\mu|\right] \quad \text{ET II 363(35)} \end{aligned}$$

3. $$\begin{aligned} \int_0^\infty e^{-\frac{1}{2}(a_1 a_2) t \cosh x} \left[\coth\left(\frac{1}{2}x\right)\right]^{2\nu} K_{2\mu}\left(t\sqrt{a_1 a_2}\, \sinh x\right)\, dx \\ &= \frac{\Gamma\left(\frac{1}{2} + \mu - \nu\right) \Gamma\left(\frac{1}{2} - \mu - \nu\right)}{2t\sqrt{a_1 a_2}}\, W_{\nu,\mu}(a_1 t)\, W_{\nu,\mu}(a_2 t) \\ &\left[\operatorname{Re}\nu < \operatorname{Re}\frac{1 \pm 2\mu}{2}, \ \ \operatorname{Re}\left[t\left(\sqrt{a_1} + \sqrt{a_2}\right)^2\right] > 0\right] \quad \text{BU 85(4a)} \end{aligned}$$

4. $$\begin{aligned} \int_0^\infty e^{-\frac{1}{2}(a_1 a_2) t \cosh x} \left[\coth\left(\frac{x}{2}\right)\right]^{2\nu} I_{2\mu}\left(t\sqrt{a_1 a_2}\, \sinh x\right)\, dx &= \frac{\Gamma\left(\frac{1}{2} + \mu - \nu\right)}{t\sqrt{a_1 a_2}\, \Gamma(1 + 2\mu)}\, W_{\nu,\mu}(a_1 t)\, M_{\nu,\mu}(a_2 t) \\ &\left[\operatorname{Re}\left(\frac{1}{2} + \mu - \nu\right) > 0, \ \ \operatorname{Re}\mu > 0, \ \ a_1 > a_2\right] \quad \text{BU 86(5c)} \end{aligned}$$

5. $$\begin{aligned} \int_{-\infty}^\infty e^{2\nu s - \frac{x - y}{2} \tanh s}\, I_{2\mu}\left(\frac{\sqrt{xy}}{\cosh s}\right) \frac{ds}{\cosh s} &= \frac{\Gamma\left(\frac{1}{2} + \mu + \nu\right) \Gamma\left(\frac{1}{2} + \mu - \nu\right)}{\sqrt{xy}\, [\Gamma(1 + 2\mu)]^2}\, M_{\nu,\mu}(x)\, M_{-\nu,\mu}(y) \\ &\left[\operatorname{Re}\left(\pm\nu + \frac{1}{2} + \mu\right) > 0\right] \quad \text{BU 83(3a)a} \end{aligned}$$

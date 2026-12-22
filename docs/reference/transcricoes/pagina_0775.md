# Bessel Functions
**726** ... **6.684**

10. $$\int_0^{\frac{\pi}{2}} J_\mu\left(z \sin^2 \theta\right) J_\nu\left(z \cos^2 \theta\right) \sin^{2\mu+1} \theta \cos^{2\nu+1} \theta \, d\theta = \frac{\Gamma\left(\mu + \frac{1}{2}\right) \Gamma\left(\nu + \frac{1}{2}\right) J_{\mu+\nu+\frac{1}{2}}(z)}{2\sqrt{\pi}\, \Gamma(\mu+\nu+1)\sqrt{2z}}$$
$$\left[\operatorname{Re} \mu > -\frac{1}{2}, \quad \operatorname{Re} \nu > -\frac{1}{2}\right] \qquad \text{WA 417(1)}$$

**6.684**

1.$^8$ $$\int_0^{\pi} (\sin x)^{2\nu} \frac{J_\nu\left(\sqrt{\alpha^2 + \beta^2 - 2\alpha\beta \cos x}\right)}{\left(\sqrt{\alpha^2 + \beta^2 - 2\alpha\beta \cos x}\right)^\nu} \, dx = 2^\nu \sqrt{\pi}\, \Gamma\left(\nu + \frac{1}{2}\right) \frac{J_\nu(\alpha)}{\alpha^\nu} \frac{J_\nu(\beta)}{\beta^\nu}$$
$$\left[\operatorname{Re} \nu > -\frac{1}{2}\right] \qquad \text{ET II 362(27)}$$

2. $$\int_0^{\pi} (\sin x)^{2\nu} \frac{Y_\nu\left(\sqrt{\alpha^2 + \beta^2 - 2\alpha\beta \cos x}\right)}{\left(\sqrt{\alpha^2 + \beta^2 - 2\alpha\beta \cos x}\right)^\nu} \, dx = 2^\nu \sqrt{\pi}\, \Gamma\left(\nu + \frac{1}{2}\right) \frac{J_\nu(\alpha)}{\alpha^\nu} \frac{Y_\nu(\beta)}{\beta^\nu}$$
$$\left[|\alpha| < |\beta|, \quad \operatorname{Re} \nu > -\frac{1}{2}\right] \qquad \text{ET II 362(28)}$$

**6.685** $$\int_0^{\frac{\pi}{2}} \sec x \cos(2\lambda x)\, K_{2\mu}(a \sec x)\, dx = \frac{\pi}{2a}\, W_{\lambda,\mu}(a)\, W_{-\lambda,\mu}(a) \qquad [\operatorname{Re} a > 0] \qquad \text{ET II 378(41)}$$

**6.686**

1. $$\int_0^{\infty} \sin\left(ax^2\right) J_\nu(bx)\, dx = -\frac{\sqrt{\pi}}{2\sqrt{a}} \sin\left(\frac{b^2}{8a} - \frac{\nu+1}{4}\pi\right) J_{\frac{1}{2}\nu}\left(\frac{b^2}{8a}\right)$$
$$[a > 0, \, b > 0, \, \operatorname{Re} \nu > -3] \qquad \text{ET II 34(13)}$$

2. $$\int_0^{\infty} \cos\left(ax^2\right) J_\nu(bx)\, dx = \frac{\sqrt{\pi}}{2\sqrt{a}} \cos\left(\frac{b^2}{8a} - \frac{\nu+1}{4}\pi\right) J_{\frac{1}{2}\nu}\left(\frac{b^2}{8a}\right)$$
$$[a > 0, \quad b > 0, \quad \operatorname{Re} \nu > -1] \qquad \text{ET II 38(38)}$$

3. $$\begin{aligned} \int_0^{\infty} \sin\left(ax^2\right) Y_\nu(bx)\, dx \\ &= -\frac{\sqrt{\pi}}{4\sqrt{a}} \sec\left(\frac{\nu\pi}{2}\right) \\ &\quad \times \left[\cos\left(\frac{b^2}{8a} - \frac{3\nu+1}{4}\pi\right) J_{\frac{1}{2}\nu}\left(\frac{b^2}{8a}\right) - \sin\left(\frac{b^2}{8a} + \frac{\nu-1}{4}\pi\right) Y_{\frac{1}{2}\nu}\left(\frac{b^2}{8a}\right)\right] \end{aligned}$$
$$[a > 0, \quad b > 0, \quad -3 < \operatorname{Re} \nu < 3] \qquad \text{ET II 107(7)}$$

4. $$\begin{aligned} \int_0^{\infty} \cos\left(ax^2\right) Y_\nu(bx)\, dx \\ &= \frac{\sqrt{\pi}}{4\sqrt{a}} \sec\left(\frac{\nu\pi}{2}\right) \\ &\quad \times \left[\sin\left(\frac{b^2}{8a} - \frac{3\nu+1}{4}\pi\right) J_{\frac{1}{2}\nu}\left(\frac{b^2}{8a}\right) + \cos\left(\frac{b^2}{8a} + \frac{\nu-1}{4}\pi\right) Y_{\frac{1}{2}\nu}\left(\frac{b^2}{8a}\right)\right] \end{aligned}$$
$$[a > 0, \quad b > 0, \quad -1 < \operatorname{Re} \nu < 1] \qquad \text{ET II 107(8)}$$

5. $$\int_0^{\infty} \sin\left(ax^2\right) J_1(bx)\, dx = \frac{1}{b} \sin\frac{b^2}{4a} \qquad [a > 0, \quad b > 0] \qquad \text{ET II 19(16)}$$

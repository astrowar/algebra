# Confluent hypergeometric and trigonometric functions
**829** ... **7.644**

3. $$\int_0^\infty x^{\rho-1} \exp\left[\frac{1}{2}\left(\alpha^{-1}x + \beta x^{-1}\right)\right] W_{k,\mu}\left(\alpha^{-1}x\right) W_{\lambda,\nu}\left(\beta x^{-1}\right) dx$$
$$\begin{aligned} &= \beta^\rho\, G_{24}^{40}\left(\frac{\beta}{\alpha} \,\middle|\, \begin{matrix} 1-k, & 1-\lambda-\rho \\ \frac{1}{2}+\mu, & \frac{1}{2}-\mu, & \frac{1}{2}+\nu-\rho, & \frac{1}{2}-\nu-\rho \end{matrix}\right) \\ &\qquad [\operatorname{Re}\alpha > 0, \quad \operatorname{Re}\beta > 0] \quad \text{ET II 412(54)} \end{aligned}$$

**7.632** $$\int_0^\infty e^{-st}\left(e^t - 1\right)^{\mu-\frac{1}{2}} \exp\left(-\frac{1}{2}\lambda e^t\right) M_{k,\mu}\left(\lambda e^t - \lambda\right) dt$$
$$\begin{aligned} &= \frac{\Gamma(2\mu+1)\,\Gamma\left(\frac{1}{2}+k-\mu+s\right)}{\Gamma(s+1)}\, W_{-k-\frac{1}{2}s,\,\mu-\frac{1}{2}s}(\lambda) \\ &\qquad \left[\operatorname{Re}\mu > -\frac{1}{2}, \quad \operatorname{Re}s > \operatorname{Re}(\mu-k) - \frac{1}{2}\right] \quad \text{ET I 216(15)} \end{aligned}$$

**7.64** Combinations of confluent hypergeometric and trigonometric functions

**7.641** $$\int_0^\infty \cos(ax)\; {}_1F_1(\nu+1; 1; ix)\; {}_1F_1(\nu+1; 1; -ix)\; dx$$
$$\begin{aligned} &= -a^{-1}\sin(\nu\pi)\, P_\nu\left(2a^{-2}-1\right) \quad [0 < a < 1]; \\ &= 0 \quad [1 < a < \infty] \\ &\qquad [-1 < \operatorname{Re}\nu < 0] \quad \text{ET II 402(4)} \end{aligned}$$

**7.642**$^{11}$ $$\int_0^\infty \cos(2xy)\; {}_1F_1(a; c; -x^2)\; dx = \frac{1}{2}\pi^{\frac{1}{2}}\frac{\Gamma(c)}{\Gamma(a)}|y|^{2\alpha-1}e^{-y^2}\Psi\left(c-\frac{1}{2}, a+\frac{1}{2}; y^2\right) \quad \text{EH I 285(12)}$$

**7.643**

1. $$\int_0^\infty x^{4\nu}e^{-\frac{1}{2}x^2}\sin(bx)\; {}_1F_1\left(\frac{1}{2}-2\nu;\, 2\nu+1;\, \frac{1}{2}x^2\right) dx = \sqrt{\frac{\pi}{2}}\, b^{4\nu} c^{-\frac{1}{2}b^2}\; {}_1F_1\left(\frac{1}{2}-2\nu;\, 1+2\nu;\, \frac{1}{2}b^2\right)$$
$$[b > 0, \quad \operatorname{Re}\nu > -\tfrac{1}{4}] \quad \text{ET I 115(5)}$$

2. $$\int_0^\infty x^{2\nu-1}e^{-\frac{1}{4}x^2}\sin(bx)\; M_{3\nu,\nu}\left(\frac{1}{2}x^2\right) dx = \sqrt{\frac{\pi}{2}}\, b^{2\nu-1}e^{-\frac{1}{4}b^2}\; M_{3\nu,\nu}\left(\frac{1}{2}b^2\right)$$
$$[b > 0, \quad \operatorname{Re}\nu > -\tfrac{1}{4}] \quad \text{ET I 116(10)}$$

3. $$\int_0^\infty x^{-2\nu-1}e^{\frac{1}{4}x^2}\cos(bx)\; W_{3\nu,\nu}\left(\frac{1}{2}x^2\right) dx = \sqrt{\frac{\pi}{2}}\, b^{-2\nu-1}e^{\frac{1}{4}b^2}\; W_{3\nu,\nu}\left(\frac{1}{2}b^2\right)$$
$$[\operatorname{Re}\nu < \tfrac{1}{4}, \quad b > 0] \quad \text{ET I 61(7)}$$

4. $$\int_0^\infty x^{-2\nu}e^{\frac{1}{4}x^2}\sin(bx)\; W_{3\nu-1,\nu}\left(\frac{1}{2}x^2\right) dx = \sqrt{\frac{\pi}{2}}\, b^{-2\nu}e^{\frac{1}{4}b^2}\; W_{3\nu-1,\nu}\left(\frac{1}{2}b^2\right)$$
$$[\operatorname{Re}\nu < \tfrac{1}{2}, \quad b > 0] \quad \text{ET I 116(9)}$$

**7.644**

1.$^{11}$ $$\int_0^\infty x^{-\mu-\frac{1}{2}}e^{-\frac{1}{2}x}\sin\left(2ax^{\frac{1}{2}}\right) M_{k,\mu}(x)\; dx = \pi^{\frac{1}{2}}a^{k+\mu-1}\frac{\Gamma(3-2\mu)}{\Gamma\left(\frac{1}{2}+k+\mu\right)}\exp\left(-\frac{a^2}{2}\right) W_{\rho,\sigma}\left(a^2\right),$$
$$\begin{aligned} 2\rho &= k - 3\mu + 1, \qquad 2\sigma = k + \mu - 1 \qquad [a > 0, \quad \operatorname{Re}(k+\mu) > 0] \quad \text{ET II 403(10)} \end{aligned}$$

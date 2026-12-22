# Bessel and trigonometric functions and powers
**735** ... **6.721**

**6.717**
$$\int_{-\infty}^{\infty} \frac{\sin[a(x+\beta)]}{x^{\nu}(x+\beta)}\, J_{\nu+2n}(x)\, dx = \pi \beta^{-\nu} J_{\nu+2n}(\beta)$$
$$\left[1 \le a < \infty,\; n = 0, 1, 2, \ldots;\quad \operatorname{Re}\nu > -\frac{3}{2}\right] \quad \text{ET II 345(44)}$$

**6.718**
1. $$\int_{0}^{\infty} \frac{x^{\nu}}{x^2+\beta^2}\, \sin(\alpha x)\, J_{\nu}(\gamma x)\, dx = \beta^{\nu-1} \sinh(\alpha\beta)\, K_{\nu}(\beta\gamma)$$
$$\left[0 < \alpha \le \gamma,\quad \operatorname{Re}\beta > 0,\quad -1 < \operatorname{Re}\nu < \frac{3}{2}\right] \quad \text{ET II 33(8)}$$

2. $$\int_{0}^{\infty} \frac{x^{\nu+1}}{x^2+\beta^2}\, \cos(\alpha x)\, J_{\nu}(\gamma x)\, dx = \beta^{\nu} \cosh(\alpha\beta)\, K_{\nu}(\beta\gamma)$$
$$\left[0 < \alpha \le \gamma,\quad \operatorname{Re}\beta > 0,\quad -1 < \operatorname{Re}\nu < \frac{1}{2}\right] \quad \text{ET II 37(33)}$$

3. $$\int_{0}^{\infty} \frac{x^{1-\nu}}{x^2+\beta^2}\, \sin(\alpha x)\, J_{\nu}(\gamma x)\, dx = \frac{\pi}{2}\beta^{-\nu} e^{-\alpha\beta} I_{\nu}(\beta\gamma) \qquad \left[0 < \gamma \le \alpha,\quad \operatorname{Re}\beta > 0,\quad \operatorname{Re}\nu > -\frac{1}{2}\right]$$
$$\text{ET II 33(9)}$$

4. $$\int_{0}^{\infty} \frac{x^{-\nu}}{x^2+\beta^2}\, \cos(\alpha x)\, J_{\nu}(\gamma x)\, dx = \frac{\pi}{2}\beta^{-\nu-1} e^{-\alpha\beta} I_{\nu}(\beta\gamma)$$
$$\left[0 < \gamma \le \alpha,\; \operatorname{Re}\beta > 0,\; \operatorname{Re}\nu > -\frac{3}{2}\right] \quad \text{ET II 37(34)}$$

**6.719**
1.$^{6}$ $$\int_{0}^{\alpha} \frac{\sin(\beta x)}{\sqrt{\alpha^2 - x^2}}\, J_{\nu}(x)\, dx = \pi \sum_{n=0}^{\infty} (-1)^n J_{2n+1}(\alpha\beta)\, J_{\frac{1}{2}\nu+n+\frac{1}{2}}\left(\frac{1}{2}\alpha\right) J_{\frac{1}{2}\nu-n-\frac{1}{2}}\left(\frac{1}{2}\alpha\right)$$
$$\left[\operatorname{Re}\nu > -2\right] \quad \text{ET II 335(17)}$$

2. $$\int_{0}^{\alpha} \frac{\cos(\beta x)}{\sqrt{\alpha^2 - x^2}}\, J_{\nu}(x)\, dx = \frac{\pi}{2} J_{0}(\alpha\beta) \left[J_{\frac{1}{2}\nu}\left(\frac{1}{2}\alpha\right)\right]^2 + \pi \sum_{n=1}^{\infty} (-1)^n J_{2n}(\alpha\beta)\, J_{\frac{1}{2}\nu+n}\left(\frac{1}{2}\alpha\right) J_{\frac{1}{2}\nu-n}\left(\frac{1}{2}\alpha\right)$$
$$\left[\operatorname{Re}\nu > -1\right] \quad \text{ET II 336(27)}$$

**6.721**
1. $$\int_{0}^{\infty} \sqrt{x}\, J_{\frac{1}{4}}\left(a^2 x^2\right) \sin(bx)\, dx = 2^{-3/2} a^{-2} \sqrt{\pi b}\, J_{\frac{1}{4}}\left(\frac{b^2}{4a^2}\right)$$
$$\left[b > 0\right] \quad \text{ET I 108(1)}$$

2. $$\int_{0}^{\infty} \sqrt{x}\, J_{-\frac{1}{4}}\left(a^2 x^2\right) \cos(bx)\, dx = 2^{-3/2} a^{-2} \sqrt{\pi b}\, J_{-\frac{1}{4}}\left(\frac{b^2}{4a^2}\right)$$
$$\left[b > 0\right] \quad \text{ET I 51(1)}$$

3. $$\int_{0}^{\infty} \sqrt{x}\, Y_{\frac{1}{4}}\left(a^2 x^2\right) \sin(bx)\, dx = -2^{-3/2} \sqrt{\pi b}\, a^{-2}\, \mathbf{H}_{\frac{1}{4}}\left(\frac{b^2}{4a^2}\right) \quad \text{ET I 108(7)}$$

4. $$\int_{0}^{\infty} \sqrt{x}\, Y_{-\frac{1}{4}}\left(a^2 x^2\right) \cos(bx)\, dx = -2^{-3/2} \sqrt{\pi b}\, a^{-2}\, \mathbf{H}_{-\frac{1}{4}}\left(\frac{b^2}{4a^2}\right) \quad \text{ET I 52(7)}$$

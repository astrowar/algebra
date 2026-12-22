# Integration of Bessel functions
**751** ... **6.794**

3. $$\int_0^\infty \cosh(\varrho x)\, K_{ix+\nu}(a)\, K_{-ix+\nu}(a)\, dx = \frac{\pi}{2}\, K_{2\nu}\left[2a \cos\left(\frac{\varrho}{2}\right)\right]$$
$$[2|\arg a| + |\operatorname{Re}\varrho| < \pi] \quad \text{ET II 383(28)}$$

4. $$\int_{-\infty}^\infty \operatorname{sech}\left(\frac{\pi}{2} x\right) J_{ix}(a)\, dx = 2 \sin a$$
$$[a > 0] \quad \text{ET II 380(6)}$$

5. $$\int_{-\infty}^\infty \operatorname{cosech}\left(\frac{\pi}{2} x\right) J_{ix}(a)\, dx = -2i \cos a$$
$$[a > 0] \quad \text{ET II 380(7)}$$

6. $$\int_0^\infty \operatorname{sech}(\pi x) \left\{ [J_{ix}(a)]^2 + [Y_{ix}(a)]^2 \right\} dx = -Y_0(2a) - \mathbf{E}_0(2a)$$
$$[a > 0] \quad \text{ET II 380(12)}$$

7. $$\int_0^\infty x \sinh\left(\frac{\pi}{2} x\right) K_{ix}(a)\, dx = \frac{\pi a}{2}$$
$$[a > 0] \quad \text{ET II 382(20)}$$

8. $$\int_0^\infty x \tanh(\pi x)\, K_{ix}(\beta)\, K_{ix}(\alpha)\, dx = \frac{\pi}{2} \sqrt{\alpha\beta}\, \frac{\exp(-\beta - \alpha)}{\alpha + \beta}$$
$$[|\arg \beta| < \pi, \quad |\arg \alpha| < \pi] \quad \text{ET II 175(4)}$$

9. $$\int_0^\infty x \sinh(\pi x)\, K_{2ix}(\alpha)\, K_{ix}(\beta)\, dx = \frac{\pi^{3/2} \alpha}{2^{5/2} \sqrt{\beta}} \exp\left(-\beta - \frac{\alpha^2}{8\beta}\right)$$
$$\left[\beta > 0, \quad |\arg \alpha| < \frac{\pi}{4}\right] \quad \text{ET II 175(5)}$$

10. $$\begin{aligned} \int_0^\infty \frac{x \sinh(\pi x)}{x^2 + n^2}\, K_{ix}(\alpha)\, K_{ix}(\beta)\, dx &= \frac{\pi^2}{2}\, I_n(\beta)\, K_n(\alpha) \quad [0 < \beta < \alpha; \quad n = 0, 1, 2, \ldots] \\ &= \frac{\pi^2}{2}\, I_n(\alpha)\, K_n(\beta) \quad [0 < \alpha < \beta; \quad n = 0, 1, 2, \ldots] \end{aligned}$$
$$\text{ET II 176(8)}$$

11. $$\int_0^\infty x \sinh(\pi x)\, K_{ix}(\alpha)\, K_{ix}(\beta)\, K_{ix}(\gamma)\, dx = \frac{\pi^2}{4} \exp\left[-\frac{\gamma}{2}\left(\frac{\alpha}{\beta} + \frac{\beta}{\alpha} + \frac{\alpha\beta}{\gamma^2}\right)\right]$$
$$\left[|\arg \alpha| + |\arg \beta| < \frac{\pi}{2}, \quad \gamma > 0\right] \quad \text{ET II 176(9)}$$

12. $$\int_0^\infty x \sinh\left(\frac{\pi}{2} x\right) K_{\frac{1}{2}ix}(\alpha)\, K_{\frac{1}{2}ix}(\beta)\, K_{ix}(\gamma)\, dx = \frac{\pi^2 \gamma}{2\sqrt{\gamma^2 + 4\alpha\beta}} \exp\left[-\frac{(\alpha + \beta)\sqrt{\gamma^2 + 4\alpha\beta}}{2\sqrt{\alpha\beta}}\right]$$
$$[|\arg \alpha| + |\arg \beta| < \pi, \quad \gamma > 0] \quad \text{ET II 176(10)}$$

13. $$\begin{aligned} \int_0^\infty x \sinh(\pi x)\, K_{\frac{1}{2}ix+\lambda}(\alpha)\, K_{\frac{1}{2}ix-\lambda}(\alpha)\, K_{ix}(\gamma)\, dx &= 0 \quad [0 < \gamma < 2\alpha] \\ &= \frac{\pi^2 \gamma}{2^{2\lambda+1} \alpha^{2\lambda} z} \left[(\gamma + z)^{2\lambda} + (\gamma - z)^{2\lambda}\right] \\ z &= \sqrt{\gamma^2 - 4\alpha^2} \quad [0 < 2\alpha < \gamma] \end{aligned}$$
$$\text{ET II 176(11)}$$
